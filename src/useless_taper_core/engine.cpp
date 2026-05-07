#include "useless_taper_core/engine.hpp"

#include <algorithm>
#include <cmath>

namespace useless_taper {

namespace {

float clampPan(float value) {
  return std::max(-1.0f, std::min(1.0f, value));
}

std::array<float, kChannels> applyPan(float left, float right, float pan) {
  const float clamped = clampPan(pan);
  const float leftGain = clamped <= 0.0f ? 1.0f : 1.0f - clamped;
  const float rightGain = clamped >= 0.0f ? 1.0f : 1.0f + clamped;
  return {left * leftGain, right * rightGain};
}

} // namespace

Engine::Engine(int sampleRate, int64_t tapeLengthSamples)
    : sampleRate_(sampleRate), tapeLengthSamples_(tapeLengthSamples) {
  transport_.loopEndSample = tapeLengthSamples_;
}

Result Engine::createSource(const std::vector<float>& left, const std::vector<float>& right, int* sourceIdOut) {
  if (left.empty() || left.size() != right.size() || sourceIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  const int slot = freeSourceSlot();
  if (slot < 0) {
    return {ErrorCode::NoFreeSourceSlot};
  }

  const int64_t start = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), left.begin(), left.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), right.begin(), right.end());

  Source& source = sources_[slot];
  source.active = true;
  source.id = nextSourceId_++;
  source.startFrame = start;
  source.lengthFrames = static_cast<int64_t>(left.size());
  *sourceIdOut = source.id;
  return {};
}

Result Engine::createTake(int track,
                          int64_t startSample,
                          int64_t lengthSamples,
                          int sourceId,
                          int64_t sourceStartSample,
                          int64_t sourceLengthSamples,
                          int* takeIdOut) {
  if (track < 0 || track >= kTracks || startSample < 0 || lengthSamples <= 0 || sourceStartSample < 0 ||
      sourceLengthSamples <= 0 || takeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  const Source* source = findSource(sourceId);
  if (source == nullptr) {
    return {ErrorCode::SourceNotFound};
  }
  if (sourceStartSample + sourceLengthSamples > source->lengthFrames) {
    return {ErrorCode::SourceRangeInvalid};
  }
  if (overlapsExistingTake(track, startSample, startSample + lengthSamples)) {
    return {ErrorCode::OverlapDetected};
  }

  const int slot = freeTakeSlot();
  if (slot < 0) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  Take& take = takes_[slot];
  take.active = true;
  take.id = nextTakeId_++;
  take.tapeId = transport_.activeTapeId;
  take.track = track;
  take.start = startSample;
  take.length = lengthSamples;
  take.sourceId = sourceId;
  take.sourceStart = sourceStartSample;
  take.sourceLength = sourceLengthSamples;
  *takeIdOut = take.id;
  return {};
}

Result Engine::seek(int64_t sample) {
  if (sample < 0) {
    return {ErrorCode::InvalidArgument};
  }
  transport_.playheadSample = std::min(sample, tapeLengthSamples_);
  return {};
}

Result Engine::play() {
  transport_.isPlaying = true;
  return {};
}

Result Engine::stop() {
  transport_.isPlaying = false;
  return {};
}

Result Engine::setActiveTrack(int track) {
  if (track < 0 || track >= kTracks) {
    return {ErrorCode::InvalidArgument};
  }
  transport_.activeTrack = track;
  transport_.selectedTakeId = 0;
  return {};
}

Result Engine::startRecord(int track, int64_t startSample) {
  if (track < 0 || track >= kTracks || startSample < 0 || startSample >= tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }
  if (recording_.active) {
    return {ErrorCode::InvalidState};
  }

  recording_.active = true;
  recording_.tapeId = transport_.activeTapeId;
  recording_.track = track;
  recording_.startSample = startSample;
  recording_.sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  recording_.frames = 0;
  transport_.isRecording = true;
  transport_.playheadSample = startSample;
  return {};
}

Result Engine::recordInputBlock(const ConstAudioBlock& input) {
  if (!recording_.active) {
    return {ErrorCode::InvalidState};
  }
  if (input.frames < 0 || (input.frames > 0 && input.left == nullptr)) {
    return {ErrorCode::InvalidArgument};
  }

  for (int64_t i = 0; i < input.frames; ++i) {
    const float left = input.left[i];
    const float right = input.right != nullptr ? input.right[i] : left;
    sourcePoolLeft_.push_back(left);
    sourcePoolRight_.push_back(right);
  }
  recording_.frames += input.frames;
  transport_.playheadSample = wrapOrClampPlayhead(recording_.startSample + recording_.frames);
  return {};
}

Result Engine::stopRecord(int* takeIdOut) {
  if (!recording_.active) {
    return {ErrorCode::InvalidState};
  }
  if (takeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  Recording rec = recording_;
  recording_ = {};
  transport_.isRecording = false;
  Transport beforeTransport = transport_;
  beforeTransport.playheadSample = rec.startSample;
  beforeTransport.selectedTakeId = 0;

  if (rec.frames <= 0) {
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
    return {ErrorCode::ZeroLengthTake};
  }

  const int sourceSlot = freeSourceSlot();
  if (sourceSlot < 0) {
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
    return {ErrorCode::NoFreeSourceSlot};
  }

  const bool loopRecording = transport_.loopEnabled && transport_.loopEndSample > transport_.loopStartSample;
  const int64_t loopStart = transport_.loopStartSample;
  const int64_t loopEnd = transport_.loopEndSample;
  const bool wrapsLoop = loopRecording && rec.startSample + rec.frames > loopEnd;
  const int64_t recordStart = wrapsLoop ? loopStart : rec.startSample;
  const int64_t recordEnd = wrapsLoop ? loopEnd : rec.startSample + rec.frames;
  const int64_t committedFrames = recordEnd - recordStart;
  if (committedFrames <= 0) {
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
    return {ErrorCode::ZeroLengthTake};
  }

  const StereoBuffer existingAudio = renderTrack(rec.track, recordStart, committedFrames);
  std::vector<float> printedLeft = existingAudio.left;
  std::vector<float> printedRight = existingAudio.right;
  for (int64_t i = 0; i < rec.frames; ++i) {
    const int64_t rawTimeline = rec.startSample + i;
    const int64_t timeline = loopRecording ? wrapOrClampPlayhead(rawTimeline) : rawTimeline;
    if (timeline < recordStart || timeline >= recordEnd) {
      continue;
    }
    const size_t inputFrame = static_cast<size_t>(rec.sourceStartFrame + i);
    const size_t outputFrame = static_cast<size_t>(timeline - recordStart);
    printedLeft[outputFrame] += sourcePoolLeft_[inputFrame];
    printedRight[outputFrame] += sourcePoolRight_[inputFrame];
  }
  for (int64_t i = 0; i < committedFrames; ++i) {
    const size_t frame = static_cast<size_t>(rec.sourceStartFrame + i);
    sourcePoolLeft_[frame] = printedLeft[static_cast<size_t>(i)];
    sourcePoolRight_[frame] = printedRight[static_cast<size_t>(i)];
  }
  sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame + committedFrames));
  sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame + committedFrames));

  UndoDelta delta;
  delta.beforeTransport = beforeTransport;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;

  auto addTakeBefore = [&](int takeId) -> int {
    if (delta.takeChangeCount >= static_cast<int>(delta.takeChanges.size())) {
      return -1;
    }
    const int index = delta.takeChangeCount++;
    delta.takeChanges[static_cast<size_t>(index)] = {takeId, captureTakeState(takeId), {}};
    return index;
  };

  auto addCreatedTake = [&](int takeId) -> int {
    if (delta.takeChangeCount >= static_cast<int>(delta.takeChanges.size())) {
      return -1;
    }
    const int index = delta.takeChangeCount++;
    delta.takeChanges[static_cast<size_t>(index)] = {takeId, {}, {}};
    return index;
  };

  struct PieceToCreate {
    int track = 0;
    int64_t start = 0;
    int64_t length = 0;
    int sourceId = 0;
    int64_t sourceStart = 0;
    int64_t sourceLength = 0;
    float gain = 1.0f;
    float pan = 0.0f;
    int64_t fadeIn = 0;
    int64_t fadeOut = 0;
  };

  std::array<PieceToCreate, 8> pieces;
  int pieceCount = 0;
  std::array<int, 8> originalChangeIndexes{};
  int originalChangeCount = 0;

  for (Take& take : takes_) {
    if (!take.active || take.tapeId != rec.tapeId || take.track != rec.track) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (!(recordStart < takeEnd && recordEnd > take.start)) {
      continue;
    }

    const int changeIndex = addTakeBefore(take.id);
    if (changeIndex < 0 || originalChangeCount >= static_cast<int>(originalChangeIndexes.size())) {
      sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
      sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
      return {ErrorCode::NoFreeTakeSlot};
    }
    originalChangeIndexes[static_cast<size_t>(originalChangeCount++)] = changeIndex;

    if (take.start < recordStart) {
      if (pieceCount >= static_cast<int>(pieces.size())) {
        sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
        sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int64_t leftLength = recordStart - take.start;
      const int64_t leftSourceLength =
          std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(take.sourceLength) *
                                                                static_cast<double>(leftLength) /
                                                                static_cast<double>(take.length))));
      pieces[static_cast<size_t>(pieceCount++)] = {take.track,
                                                   take.start,
                                                   leftLength,
                                                   take.sourceId,
                                                   take.sourceStart,
                                                   leftSourceLength,
                                                   take.gain,
                                                   take.pan,
                                                   take.fadeIn,
                                                   take.fadeOut};
    }

    if (takeEnd > recordEnd) {
      if (pieceCount >= static_cast<int>(pieces.size())) {
        sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
        sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int64_t tapeOffset = recordEnd - take.start;
      const int64_t rightStartOffset =
          std::max<int64_t>(0, static_cast<int64_t>(std::llround(static_cast<double>(take.sourceLength) *
                                                                static_cast<double>(tapeOffset) /
                                                                static_cast<double>(take.length))));
      const int64_t rightLength = takeEnd - recordEnd;
      const int64_t rightSourceLength = take.sourceLength - rightStartOffset;
      if (rightSourceLength > 0) {
        pieces[static_cast<size_t>(pieceCount++)] = {take.track,
                                                     recordEnd,
                                                     rightLength,
                                                     take.sourceId,
                                                     take.sourceStart + rightStartOffset,
                                                     rightSourceLength,
                                                     take.gain,
                                                     take.pan,
                                                     take.fadeIn,
                                                     take.fadeOut};
      }
    }

    take.active = false;
  }

  Source& source = sources_[sourceSlot];
  source.active = true;
  source.id = nextSourceId_++;
  source.startFrame = rec.sourceStartFrame;
  source.lengthFrames = committedFrames;
  delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
  delta.sourceChangeCount = 1;

  for (int i = 0; i < originalChangeCount; ++i) {
    const int changeIndex = originalChangeIndexes[static_cast<size_t>(i)];
    delta.takeChanges[static_cast<size_t>(changeIndex)].after =
        captureTakeState(delta.takeChanges[static_cast<size_t>(changeIndex)].id);
  }

  for (int i = 0; i < pieceCount; ++i) {
    const PieceToCreate& piece = pieces[static_cast<size_t>(i)];
    int pieceId = 0;
    const Result pieceCreated = createTake(piece.track,
                                           piece.start,
                                           piece.length,
                                           piece.sourceId,
                                           piece.sourceStart,
                                           piece.sourceLength,
                                           &pieceId);
    if (!pieceCreated.ok()) {
      applyDeltaBefore(delta);
      sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
      sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
      return pieceCreated;
    }
    Take* pieceTake = findTake(pieceId);
    if (pieceTake != nullptr) {
      pieceTake->gain = piece.gain;
      pieceTake->pan = piece.pan;
      pieceTake->fadeIn = piece.fadeIn;
      pieceTake->fadeOut = piece.fadeOut;
    }
    const int changeIndex = addCreatedTake(pieceId);
    if (changeIndex < 0) {
      applyDeltaBefore(delta);
      sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
      sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
      return {ErrorCode::NoFreeTakeSlot};
    }
    delta.takeChanges[static_cast<size_t>(changeIndex)].after = captureTakeState(pieceId);
  }

  const Result created = createTake(rec.track, recordStart, committedFrames, source.id, 0, committedFrames, takeIdOut);
  if (!created.ok()) {
    applyDeltaBefore(delta);
    source.active = false;
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
    return created;
  }

  transport_.selectedTakeId = *takeIdOut;
  transport_.activeTrack = rec.track;

  delta.afterTransport = transport_;
  const int newTakeChangeIndex = addCreatedTake(*takeIdOut);
  if (newTakeChangeIndex < 0) {
    applyDeltaBefore(delta);
    source.active = false;
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
    return {ErrorCode::NoFreeTakeSlot};
  }
  delta.takeChanges[static_cast<size_t>(newTakeChangeIndex)].after = captureTakeState(*takeIdOut);
  pushUndo(delta);
  return {};
}

Result Engine::setLoop(int64_t startSample, int64_t endSample, bool enabled) {
  if (startSample < 0 || endSample <= startSample || endSample > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }
  transport_.loopStartSample = startSample;
  transport_.loopEndSample = endSample;
  transport_.loopEnabled = enabled;
  transport_.playheadSample = wrapOrClampPlayhead(transport_.playheadSample);
  return {};
}

Result Engine::setTrackMixer(int track, const TrackMixer& mixer) {
  if (track < 0 || track >= kTracks) {
    return {ErrorCode::InvalidArgument};
  }
  mixer_[track] = mixer;
  mixer_[track].pan = clampPan(mixer_[track].pan);
  return {};
}

Result Engine::advanceTransport(int64_t frames) {
  if (frames < 0) {
    return {ErrorCode::InvalidArgument};
  }
  const double delta = static_cast<double>(frames) * transport_.actualSpeed * static_cast<double>(transport_.direction);
  transport_.playheadSample = wrapOrClampPlayhead(transport_.playheadSample + static_cast<int64_t>(std::llround(delta)));
  return {};
}

Result Engine::processPlaybackBlock(const AudioBlock& output) {
  if (output.frames < 0 || (output.frames > 0 && (output.left == nullptr || output.right == nullptr))) {
    return {ErrorCode::InvalidArgument};
  }

  for (int64_t i = 0; i < output.frames; ++i) {
    if (!transport_.isPlaying) {
      output.left[i] = 0.0f;
      output.right[i] = 0.0f;
      continue;
    }

    const auto sample = readMixAt(transport_.playheadSample);
    output.left[i] = sample[0];
    output.right[i] = sample[1];

    const double delta = transport_.actualSpeed * static_cast<double>(transport_.direction);
    const int64_t next = transport_.playheadSample + static_cast<int64_t>(std::llround(delta));
    transport_.playheadSample = wrapOrClampPlayhead(next);
    if (!transport_.loopEnabled && (next <= 0 || next >= tapeLengthSamples_)) {
      transport_.isPlaying = false;
    }
  }

  return {};
}

Result Engine::selectTake(int takeId) {
  const Take* take = findTake(takeId);
  if (take == nullptr || take->tapeId != transport_.activeTapeId) {
    return {ErrorCode::TakeNotFound};
  }
  transport_.selectedTakeId = takeId;
  transport_.activeTrack = take->track;
  return {};
}

Result Engine::splitTakeAt(int takeId, int64_t splitSample, int* leftTakeIdOut, int* rightTakeIdOut) {
  if (leftTakeIdOut == nullptr || rightTakeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  Take* take = findTake(takeId);
  if (take == nullptr || take->tapeId != transport_.activeTapeId) {
    return {ErrorCode::TakeNotFound};
  }
  if (splitSample <= take->start || splitSample >= take->start + take->length) {
    return {ErrorCode::InvalidSplit};
  }

  const int slot = freeTakeSlot();
  if (slot < 0) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  const int64_t leftLength = splitSample - take->start;
  const int64_t rightLength = take->length - leftLength;
  const int64_t leftSourceLength =
      std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(take->sourceLength) *
                                                            static_cast<double>(leftLength) /
                                                            static_cast<double>(take->length))));
  const int64_t rightSourceLength = take->sourceLength - leftSourceLength;
  if (rightSourceLength <= 0) {
    return {ErrorCode::InvalidSplit};
  }

  const int leftId = take->id;
  const int rightId = nextTakeId_++;
  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.takeChanges[0] = {leftId, captureTakeState(leftId), {}};
  delta.takeChanges[1] = {rightId, {}, {}};
  delta.takeChangeCount = 2;

  take->length = leftLength;
  take->sourceLength = leftSourceLength;

  Take& right = takes_[slot];
  right = *take;
  right.id = rightId;
  right.start = splitSample;
  right.length = rightLength;
  right.sourceStart = take->sourceStart + leftSourceLength;
  right.sourceLength = rightSourceLength;

  *leftTakeIdOut = leftId;
  *rightTakeIdOut = rightId;
  transport_.selectedTakeId = rightId;
  delta.takeChanges[0].after = captureTakeState(leftId);
  delta.takeChanges[1].after = captureTakeState(rightId);
  delta.afterTransport = transport_;
  delta.afterClipboard = clipboard_;
  pushUndo(delta);
  return {};
}

Result Engine::splitSelectedAtPlayhead(int* leftTakeIdOut, int* rightTakeIdOut) {
  return splitTakeAt(transport_.selectedTakeId, transport_.playheadSample, leftTakeIdOut, rightTakeIdOut);
}

Result Engine::liftSelectedTake() {
  Take* take = findTake(transport_.selectedTakeId);
  if (take == nullptr || take->tapeId != transport_.activeTapeId) {
    return {ErrorCode::TakeNotFound};
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.takeChanges[0] = {take->id, captureTakeState(take->id), {}};
  delta.takeChangeCount = 1;

  clipboard_.valid = true;
  clipboard_.track = take->track;
  clipboard_.length = take->length;
  clipboard_.sourceId = take->sourceId;
  clipboard_.sourceStart = take->sourceStart;
  clipboard_.sourceLength = take->sourceLength;
  clipboard_.gain = take->gain;
  clipboard_.pan = take->pan;
  clipboard_.fadeIn = take->fadeIn;
  clipboard_.fadeOut = take->fadeOut;

  take->active = false;
  transport_.selectedTakeId = 0;
  delta.takeChanges[0].after = captureTakeState(delta.takeChanges[0].id);
  delta.afterTransport = transport_;
  delta.afterClipboard = clipboard_;
  pushUndo(delta);
  return {};
}

Result Engine::dropClipboardAtPlayhead(int* takeIdOut) {
  if (takeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }
  if (!clipboard_.valid) {
    return {ErrorCode::ClipboardEmpty};
  }
  if (overlapsExistingTake(clipboard_.track, transport_.playheadSample, transport_.playheadSample + clipboard_.length)) {
    return {ErrorCode::OverlapDetected};
  }

  const int slot = freeTakeSlot();
  if (slot < 0) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  const int newTakeId = nextTakeId_++;
  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.afterClipboard = clipboard_;
  delta.beforeClipboard = clipboard_;
  delta.takeChanges[0] = {newTakeId, {}, {}};
  delta.takeChangeCount = 1;

  Take& take = takes_[slot];
  take.active = true;
  take.id = newTakeId;
  take.tapeId = transport_.activeTapeId;
  take.track = clipboard_.track;
  take.start = transport_.playheadSample;
  take.length = clipboard_.length;
  take.sourceId = clipboard_.sourceId;
  take.sourceStart = clipboard_.sourceStart;
  take.sourceLength = clipboard_.sourceLength;
  take.gain = clipboard_.gain;
  take.pan = clipboard_.pan;
  take.fadeIn = clipboard_.fadeIn;
  take.fadeOut = clipboard_.fadeOut;

  *takeIdOut = take.id;
  transport_.selectedTakeId = take.id;
  transport_.activeTrack = take.track;
  transport_.playheadSample = take.start + take.length;
  delta.takeChanges[0].after = captureTakeState(newTakeId);
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::joinSelectedTake(int* takeIdOut) {
  if (takeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  Take* selected = findTake(transport_.selectedTakeId);
  if (selected == nullptr || selected->tapeId != transport_.activeTapeId) {
    return {ErrorCode::TakeNotFound};
  }

  Take* left = findLeftAdjacent(*selected);
  Take* right = selected;
  if (left == nullptr) {
    left = selected;
    right = findRightAdjacent(*selected);
  }
  if (left == nullptr || right == nullptr || left == right) {
    return {ErrorCode::JoinNotPossible};
  }
  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  delta.takeChanges[0] = {left->id, captureTakeState(left->id), {}};
  delta.takeChanges[1] = {right->id, captureTakeState(right->id), {}};
  delta.takeChangeCount = 2;

  if (left->sourceId == right->sourceId && left->sourceStart + left->sourceLength == right->sourceStart) {
    left->length += right->length;
    left->sourceLength += right->sourceLength;
    right->active = false;
    *takeIdOut = left->id;
    transport_.selectedTakeId = left->id;
    transport_.activeTrack = left->track;
    delta.takeChanges[0].after = captureTakeState(left->id);
    delta.takeChanges[1].after = captureTakeState(right->id);
    delta.afterTransport = transport_;
    pushUndo(delta);
    return {};
  }

  const int sourceSlot = freeSourceSlot();
  const int takeSlot = freeTakeSlot();
  if (sourceSlot < 0) {
    return {ErrorCode::NoFreeSourceSlot};
  }
  if (takeSlot < 0) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  const int64_t start = left->start;
  const int64_t length = left->length + right->length;
  const StereoBuffer rendered = renderTrack(left->track, start, length);
  const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), rendered.left.begin(), rendered.left.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), rendered.right.begin(), rendered.right.end());

  Source& source = sources_[sourceSlot];
  source.active = true;
  source.id = nextSourceId_++;
  source.startFrame = sourceStartFrame;
  source.lengthFrames = length;
  delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
  delta.sourceChangeCount = 1;

  const int renderedTakeId = nextTakeId_++;
  left->active = false;
  right->active = false;

  Take& renderedTake = takes_[takeSlot];
  renderedTake.active = true;
  renderedTake.id = renderedTakeId;
  renderedTake.tapeId = transport_.activeTapeId;
  renderedTake.track = left->track;
  renderedTake.start = start;
  renderedTake.length = length;
  renderedTake.sourceId = source.id;
  renderedTake.sourceStart = 0;
  renderedTake.sourceLength = length;

  *takeIdOut = renderedTakeId;
  transport_.selectedTakeId = renderedTakeId;
  transport_.activeTrack = renderedTake.track;
  delta.takeChanges[0].after = captureTakeState(left->id);
  delta.takeChanges[1].after = captureTakeState(right->id);
  delta.takeChanges[2] = {renderedTakeId, {}, captureTakeState(renderedTakeId)};
  delta.takeChangeCount = 3;
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::undo() {
  if (undoDepth_ <= 0) {
    return {ErrorCode::UndoEmpty};
  }
  const UndoDelta delta = undoStack_[undoDepth_ - 1];
  --undoDepth_;
  applyDeltaBefore(delta);
  pushRedo(delta);
  return {};
}

Result Engine::redo() {
  if (redoDepth_ <= 0) {
    return {ErrorCode::RedoEmpty};
  }
  const UndoDelta delta = redoStack_[redoDepth_ - 1];
  --redoDepth_;
  applyDeltaAfter(delta);
  pushUndo(delta, false);
  return {};
}

std::array<float, kChannels> Engine::readAt(int track, int64_t timelineSample) const {
  if (track < 0 || track >= kTracks || timelineSample < 0) {
    return {0.0f, 0.0f};
  }

  const Take* take = findTakeAt(track, timelineSample);
  if (take == nullptr) {
    return {0.0f, 0.0f};
  }

  const Source* source = findSource(take->sourceId);
  if (source == nullptr) {
    return {0.0f, 0.0f};
  }

  const int64_t offsetOnTape = timelineSample - take->start;
  const double sourceRatio = static_cast<double>(take->sourceLength) / static_cast<double>(take->length);
  const double sourcePosition = static_cast<double>(take->sourceStart) + static_cast<double>(offsetOnTape) * sourceRatio;
  const int64_t sourceFrame0 = source->startFrame + static_cast<int64_t>(std::floor(sourcePosition));
  const int64_t sourceFrame1 = sourceFrame0 + 1;
  if (sourceFrame0 < source->startFrame || sourceFrame0 >= source->startFrame + source->lengthFrames) {
    return {0.0f, 0.0f};
  }

  const double frac = sourcePosition - std::floor(sourcePosition);
  const bool canInterpolate = sourceFrame1 < source->startFrame + source->lengthFrames;
  const float left0 = sourcePoolLeft_[sourceFrame0];
  const float right0 = sourcePoolRight_[sourceFrame0];
  const float left1 = canInterpolate ? sourcePoolLeft_[sourceFrame1] : left0;
  const float right1 = canInterpolate ? sourcePoolRight_[sourceFrame1] : right0;
  const float left = left0 + static_cast<float>((left1 - left0) * frac);
  const float right = right0 + static_cast<float>((right1 - right0) * frac);
  return applyPan(left * take->gain, right * take->gain, take->pan);
}

std::array<float, kChannels> Engine::readMixAt(int64_t timelineSample) const {
  std::array<float, kChannels> output{0.0f, 0.0f};
  const bool anySolo = std::any_of(mixer_.begin(), mixer_.end(), [](const TrackMixer& track) { return track.solo; });
  for (int track = 0; track < kTracks; ++track) {
    const TrackMixer& mix = mixer_[track];
    if (mix.mute || (anySolo && !mix.solo)) {
      continue;
    }

    const auto sample = readAt(track, timelineSample);
    const auto panned = applyPan(sample[0] * mix.level, sample[1] * mix.level, mix.pan);
    output[0] += panned[0];
    output[1] += panned[1];
  }
  return output;
}

StereoBuffer Engine::renderTrack(int track, int64_t startSample, int64_t lengthSamples) const {
  StereoBuffer output;
  if (lengthSamples <= 0) {
    return output;
  }

  output.left.resize(static_cast<size_t>(lengthSamples), 0.0f);
  output.right.resize(static_cast<size_t>(lengthSamples), 0.0f);
  for (int64_t i = 0; i < lengthSamples; ++i) {
    const auto sample = readAt(track, startSample + i);
    output.left[static_cast<size_t>(i)] = sample[0];
    output.right[static_cast<size_t>(i)] = sample[1];
  }
  return output;
}

StereoBuffer Engine::renderMix(int64_t startSample, int64_t lengthSamples) const {
  StereoBuffer output;
  if (lengthSamples <= 0) {
    return output;
  }

  output.left.resize(static_cast<size_t>(lengthSamples), 0.0f);
  output.right.resize(static_cast<size_t>(lengthSamples), 0.0f);

  for (int64_t i = 0; i < lengthSamples; ++i) {
    const auto sample = readMixAt(startSample + i);
    output.left[static_cast<size_t>(i)] = sample[0];
    output.right[static_cast<size_t>(i)] = sample[1];
  }

  return output;
}

Snapshot Engine::snapshot() const {
  Snapshot snap;
  snap.transport = transport_;
  snap.mixer = mixer_;
  snap.canUndo = undoDepth_ > 0;
  snap.canRedo = redoDepth_ > 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId) {
      continue;
    }
    snap.takes.push_back({take.id,
                          take.tapeId,
                          take.track,
                          take.start,
                          take.length,
                          take.sourceId,
                          take.sourceStart,
                          take.sourceLength,
                          take.gain,
                          take.pan,
                          take.fadeIn,
                          take.fadeOut});
  }

  std::sort(snap.takes.begin(), snap.takes.end(), [](const TakeSnapshot& a, const TakeSnapshot& b) {
    if (a.track != b.track) {
      return a.track < b.track;
    }
    if (a.startSample != b.startSample) {
      return a.startSample < b.startSample;
    }
    return a.id < b.id;
  });
  return snap;
}

UiSnapshot Engine::uiSnapshot() const {
  UiSnapshot snap;
  snap.transport = transport_;
  snap.mixer = mixer_;
  snap.clipboardValid = clipboard_.valid;
  snap.clipboardLengthSamples = clipboard_.valid ? clipboard_.length : 0;
  snap.canUndo = undoDepth_ > 0;
  snap.canRedo = redoDepth_ > 0;

  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || snap.takeCount >= kMaxTakes) {
      continue;
    }
    snap.takes[static_cast<size_t>(snap.takeCount)] = {take.id,
                                                       take.tapeId,
                                                       take.track,
                                                       take.start,
                                                       take.length,
                                                       take.sourceId,
                                                       take.sourceStart,
                                                       take.sourceLength,
                                                       take.gain,
                                                       take.pan,
                                                       take.fadeIn,
                                                       take.fadeOut};
    ++snap.takeCount;
  }

  std::sort(snap.takes.begin(), snap.takes.begin() + snap.takeCount, [](const TakeSnapshot& a, const TakeSnapshot& b) {
    if (a.track != b.track) {
      return a.track < b.track;
    }
    if (a.startSample != b.startSample) {
      return a.startSample < b.startSample;
    }
    return a.id < b.id;
  });

  return snap;
}

const Engine::Source* Engine::findSource(int sourceId) const {
  for (const Source& source : sources_) {
    if (source.active && source.id == sourceId) {
      return &source;
    }
  }
  return nullptr;
}

Engine::Take* Engine::findTake(int takeId) {
  for (Take& take : takes_) {
    if (take.active && take.id == takeId) {
      return &take;
    }
  }
  return nullptr;
}

const Engine::Take* Engine::findTake(int takeId) const {
  for (const Take& take : takes_) {
    if (take.active && take.id == takeId) {
      return &take;
    }
  }
  return nullptr;
}

const Engine::Take* Engine::findTakeAt(int track, int64_t timelineSample) const {
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != track) {
      continue;
    }
    if (timelineSample >= take.start && timelineSample < take.start + take.length) {
      return &take;
    }
  }
  return nullptr;
}

Engine::Take* Engine::findLeftAdjacent(const Take& take) {
  for (Take& candidate : takes_) {
    if (!candidate.active || candidate.tapeId != take.tapeId || candidate.track != take.track || candidate.id == take.id) {
      continue;
    }
    if (candidate.start + candidate.length == take.start) {
      return &candidate;
    }
  }
  return nullptr;
}

Engine::Take* Engine::findRightAdjacent(const Take& take) {
  for (Take& candidate : takes_) {
    if (!candidate.active || candidate.tapeId != take.tapeId || candidate.track != take.track || candidate.id == take.id) {
      continue;
    }
    if (take.start + take.length == candidate.start) {
      return &candidate;
    }
  }
  return nullptr;
}

bool Engine::overlapsExistingTake(int track, int64_t startSample, int64_t endSample) const {
  return overlapsExistingTakeExcept(0, track, startSample, endSample);
}

bool Engine::overlapsExistingTakeExcept(int excludedTakeId, int track, int64_t startSample, int64_t endSample) const {
  for (const Take& take : takes_) {
    if (!take.active || take.id == excludedTakeId || take.tapeId != transport_.activeTapeId || take.track != track) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (startSample < takeEnd && endSample > take.start) {
      return true;
    }
  }
  return false;
}

int Engine::freeSourceSlot() const {
  for (int i = 0; i < kMaxSources; ++i) {
    if (!sources_[i].active) {
      return i;
    }
  }
  return -1;
}

int Engine::freeTakeSlot() const {
  for (int i = 0; i < kMaxTakes; ++i) {
    if (!takes_[i].active) {
      return i;
    }
  }
  return -1;
}

int64_t Engine::wrapOrClampPlayhead(int64_t sample) const {
  if (transport_.loopEnabled) {
    const int64_t loopStart = transport_.loopStartSample;
    const int64_t loopEnd = transport_.loopEndSample;
    const int64_t loopLength = loopEnd - loopStart;
    if (loopLength > 0) {
      while (sample >= loopEnd) {
        sample -= loopLength;
      }
      while (sample < loopStart) {
        sample += loopLength;
      }
      return sample;
    }
  }

  return std::max<int64_t>(0, std::min(sample, tapeLengthSamples_));
}

Engine::TakeState Engine::captureTakeState(int takeId) const {
  TakeState state;
  const Take* take = findTake(takeId);
  if (take != nullptr) {
    state.present = true;
    state.take = *take;
  }
  return state;
}

Engine::SourceState Engine::captureSourceState(int sourceId) const {
  SourceState state;
  const Source* source = findSource(sourceId);
  if (source != nullptr) {
    state.present = true;
    state.source = *source;
  }
  return state;
}

void Engine::applyTakeState(const TakeState& state, int takeId) {
  Take* existing = findTake(takeId);
  if (!state.present) {
    if (existing != nullptr) {
      existing->active = false;
    }
    return;
  }

  if (existing != nullptr) {
    *existing = state.take;
    return;
  }

  const int slot = freeTakeSlot();
  if (slot >= 0) {
    takes_[slot] = state.take;
  }
}

void Engine::applySourceState(const SourceState& state, int sourceId) {
  Source* existing = nullptr;
  for (Source& source : sources_) {
    if (source.active && source.id == sourceId) {
      existing = &source;
      break;
    }
  }

  if (!state.present) {
    if (existing != nullptr) {
      existing->active = false;
    }
    return;
  }

  if (existing != nullptr) {
    *existing = state.source;
    return;
  }

  const int slot = freeSourceSlot();
  if (slot >= 0) {
    sources_[slot] = state.source;
  }
}

void Engine::pushUndo(const UndoDelta& delta, bool clearRedoStack) {
  if (undoDepth_ == kUndoLevels) {
    for (int i = 1; i < kUndoLevels; ++i) {
      undoStack_[i - 1] = undoStack_[i];
    }
    undoStack_[kUndoLevels - 1] = delta;
  } else {
    undoStack_[undoDepth_] = delta;
    ++undoDepth_;
  }
  if (clearRedoStack) {
    clearRedo();
  }
}

void Engine::pushRedo(const UndoDelta& delta) {
  if (redoDepth_ == kUndoLevels) {
    for (int i = 1; i < kUndoLevels; ++i) {
      redoStack_[i - 1] = redoStack_[i];
    }
    redoStack_[kUndoLevels - 1] = delta;
  } else {
    redoStack_[redoDepth_] = delta;
    ++redoDepth_;
  }
}

void Engine::applyDeltaBefore(const UndoDelta& delta) {
  for (int i = delta.sourceChangeCount - 1; i >= 0; --i) {
    applySourceState(delta.sourceChanges[static_cast<size_t>(i)].before, delta.sourceChanges[static_cast<size_t>(i)].id);
  }
  for (int i = delta.takeChangeCount - 1; i >= 0; --i) {
    applyTakeState(delta.takeChanges[static_cast<size_t>(i)].before, delta.takeChanges[static_cast<size_t>(i)].id);
  }
  transport_ = delta.beforeTransport;
  clipboard_ = delta.beforeClipboard;
}

void Engine::applyDeltaAfter(const UndoDelta& delta) {
  for (int i = 0; i < delta.sourceChangeCount; ++i) {
    applySourceState(delta.sourceChanges[static_cast<size_t>(i)].after, delta.sourceChanges[static_cast<size_t>(i)].id);
  }
  for (int i = 0; i < delta.takeChangeCount; ++i) {
    applyTakeState(delta.takeChanges[static_cast<size_t>(i)].after, delta.takeChanges[static_cast<size_t>(i)].id);
  }
  transport_ = delta.afterTransport;
  clipboard_ = delta.afterClipboard;
}

void Engine::clearRedo() {
  redoDepth_ = 0;
}

const char* errorCodeName(ErrorCode code) {
  switch (code) {
  case ErrorCode::Ok:
    return "Ok";
  case ErrorCode::InvalidArgument:
    return "InvalidArgument";
  case ErrorCode::InvalidState:
    return "InvalidState";
  case ErrorCode::NoFreeSourceSlot:
    return "NoFreeSourceSlot";
  case ErrorCode::NoFreeTakeSlot:
    return "NoFreeTakeSlot";
  case ErrorCode::SourceNotFound:
    return "SourceNotFound";
  case ErrorCode::TakeNotFound:
    return "TakeNotFound";
  case ErrorCode::SourceRangeInvalid:
    return "SourceRangeInvalid";
  case ErrorCode::OverlapDetected:
    return "OverlapDetected";
  case ErrorCode::ZeroLengthTake:
    return "ZeroLengthTake";
  case ErrorCode::InvalidSplit:
    return "InvalidSplit";
  case ErrorCode::ClipboardEmpty:
    return "ClipboardEmpty";
  case ErrorCode::JoinNotPossible:
    return "JoinNotPossible";
  case ErrorCode::UndoEmpty:
    return "UndoEmpty";
  case ErrorCode::RedoEmpty:
    return "RedoEmpty";
  }
  return "Unknown";
}

} // namespace useless_taper
