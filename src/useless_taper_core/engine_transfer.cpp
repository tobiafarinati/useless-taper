#include "useless_taper_core/engine.hpp"

namespace useless_taper {

Result Engine::beginTransfer(TransferMode mode) {
  if (mode == TransferMode::None || transport_.isRecording) {
    return {ErrorCode::InvalidState};
  }
  transfer_.mode = mode;
  transfer_.phase = TransferPhase::SelectingSources;
  transfer_.targetTrack = transport_.activeTrack;
  transfer_.sourceTrackMask = 0;
  return {};
}

Result Engine::cancelTransfer() {
  transfer_ = {};
  transfer_.targetTrack = transport_.activeTrack;
  return {};
}

Result Engine::toggleTransferSourceTrack(int track) {
  if (transfer_.mode == TransferMode::None || transfer_.phase == TransferPhase::Inactive ||
      transfer_.phase == TransferPhase::RecordingResample) {
    return {ErrorCode::InvalidState};
  }
  if (track < 0 || track >= kTracks || track == transfer_.targetTrack) {
    return {ErrorCode::InvalidArgument};
  }
  transfer_.sourceTrackMask ^= static_cast<uint8_t>(1u << track);
  transfer_.phase =
      transfer_.sourceTrackMask == 0 ? TransferPhase::SelectingSources : TransferPhase::Ready;
  return {};
}

Result Engine::completeTransferSelection() {
  if (transfer_.mode == TransferMode::None || transfer_.sourceTrackMask == 0) {
    return {ErrorCode::InvalidState};
  }
  transfer_.phase = TransferPhase::Ready;
  return {};
}

Result Engine::completeBounceTransfer(int* takeIdOut) {
  if (takeIdOut == nullptr || transfer_.mode != TransferMode::Bounce || transfer_.sourceTrackMask == 0) {
    return {ErrorCode::InvalidState};
  }
  const int64_t startSample = transferStartSample();
  const int64_t lengthSamples = transferLengthSamples();
  if (lengthSamples <= 0) {
    return {ErrorCode::InvalidState};
  }
  const Result result = bounceToTrack(transfer_.targetTrack, transfer_.sourceTrackMask, startSample, lengthSamples, takeIdOut);
  if (result.ok()) {
    finishTransfer();
  }
  return result;
}

Result Engine::startResampleTransfer(int64_t* startSampleOut) {
  if (startSampleOut == nullptr || transfer_.mode != TransferMode::Resample || transfer_.sourceTrackMask == 0) {
    return {ErrorCode::InvalidState};
  }
  const int64_t startSample = transferStartSample();
  if (startSample < 0 || startSample >= tapeLengthSamples_) {
    return {ErrorCode::InvalidState};
  }
  transfer_.phase = TransferPhase::RecordingResample;
  *startSampleOut = startSample;
  return {};
}

void Engine::finishTransfer() {
  transfer_ = {};
  transfer_.targetTrack = transport_.activeTrack;
}

int64_t Engine::transferStartSample() const {
  if (transport_.loopEnabled && transport_.loopEndSample > transport_.loopStartSample) {
    return transport_.loopStartSample;
  }
  return editPlayheadSample();
}

int64_t Engine::transferLengthSamples() const {
  if (transport_.loopEnabled && transport_.loopEndSample > transport_.loopStartSample) {
    return transport_.loopEndSample - transport_.loopStartSample;
  }
  return contentEndSample() - transferStartSample();
}

bool Engine::transferRangeValid() const {
  return transferLengthSamples() > 0;
}

} // namespace useless_taper
