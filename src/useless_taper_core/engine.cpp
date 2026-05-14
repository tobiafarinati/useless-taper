#include "useless_taper_core/engine.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <utility>

namespace useless_taper {

namespace {

constexpr int64_t kAutoFadeSamples = 64;
constexpr std::array<uint8_t, 8> kProjectMagic{{'U', 'T', 'P', 'R', 'J', '0', '0', '1'}};
constexpr uint32_t kGridChunkMagic = 0x44524947u;
constexpr uint32_t kDualChunkMagic = 0x4455414cu;

float clampPan(float value) {
  return std::max(-1.0f, std::min(1.0f, value));
}

std::array<float, kChannels> applyPan(float left, float right, float pan) {
  const float clamped = clampPan(pan);
  const float leftGain = clamped <= 0.0f ? 1.0f : 1.0f - clamped;
  const float rightGain = clamped >= 0.0f ? 1.0f : 1.0f + clamped;
  return {left * leftGain, right * rightGain};
}

int64_t autoFadeForLength(int64_t length) {
  if (length < 16) {
    return 0;
  }
  return std::max<int64_t>(1, std::min<int64_t>(kAutoFadeSamples, length / 4));
}

float fadeGainForOffset(int64_t offset, int64_t length, int64_t fadeIn, int64_t fadeOut) {
  float gain = 1.0f;
  if (fadeIn > 0 && offset < fadeIn) {
    gain = std::min(gain, static_cast<float>(offset) / static_cast<float>(fadeIn));
  }
  const int64_t remaining = length - 1 - offset;
  if (fadeOut > 0 && remaining < fadeOut) {
    gain = std::min(gain, static_cast<float>(remaining) / static_cast<float>(fadeOut));
  }
  return std::max(0.0f, gain);
}

void writeU8(std::vector<uint8_t>& bytes, uint8_t value) {
  bytes.push_back(value);
}

void writeU32(std::vector<uint8_t>& bytes, uint32_t value) {
  for (int i = 0; i < 4; ++i) {
    bytes.push_back(static_cast<uint8_t>((value >> (i * 8)) & 0xffu));
  }
}

void writeU64(std::vector<uint8_t>& bytes, uint64_t value) {
  for (int i = 0; i < 8; ++i) {
    bytes.push_back(static_cast<uint8_t>((value >> (i * 8)) & 0xffu));
  }
}

void writeI32(std::vector<uint8_t>& bytes, int32_t value) {
  writeU32(bytes, static_cast<uint32_t>(value));
}

void writeI64(std::vector<uint8_t>& bytes, int64_t value) {
  writeU64(bytes, static_cast<uint64_t>(value));
}

void writeFloat(std::vector<uint8_t>& bytes, float value) {
  uint32_t bits = 0;
  static_assert(sizeof(bits) == sizeof(value), "float must be 32-bit");
  std::memcpy(&bits, &value, sizeof(bits));
  writeU32(bytes, bits);
}

void writeDouble(std::vector<uint8_t>& bytes, double value) {
  uint64_t bits = 0;
  static_assert(sizeof(bits) == sizeof(value), "double must be 64-bit");
  std::memcpy(&bits, &value, sizeof(bits));
  writeU64(bytes, bits);
}

struct ByteReader {
  const std::vector<uint8_t>& bytes;
  size_t offset = 0;

  [[nodiscard]] bool canRead(size_t count) const { return offset <= bytes.size() && count <= bytes.size() - offset; }

  bool readU8(uint8_t* value) {
    if (value == nullptr || !canRead(1)) {
      return false;
    }
    *value = bytes[offset++];
    return true;
  }

  bool readU32(uint32_t* value) {
    if (value == nullptr || !canRead(4)) {
      return false;
    }
    uint32_t out = 0;
    for (int i = 0; i < 4; ++i) {
      out |= static_cast<uint32_t>(bytes[offset++]) << (i * 8);
    }
    *value = out;
    return true;
  }

  bool readU64(uint64_t* value) {
    if (value == nullptr || !canRead(8)) {
      return false;
    }
    uint64_t out = 0;
    for (int i = 0; i < 8; ++i) {
      out |= static_cast<uint64_t>(bytes[offset++]) << (i * 8);
    }
    *value = out;
    return true;
  }

  bool readI32(int32_t* value) {
    uint32_t raw = 0;
    if (!readU32(&raw)) {
      return false;
    }
    *value = static_cast<int32_t>(raw);
    return true;
  }

  bool readI64(int64_t* value) {
    uint64_t raw = 0;
    if (!readU64(&raw)) {
      return false;
    }
    *value = static_cast<int64_t>(raw);
    return true;
  }

  bool readFloat(float* value) {
    uint32_t bits = 0;
    if (value == nullptr || !readU32(&bits)) {
      return false;
    }
    std::memcpy(value, &bits, sizeof(bits));
    return true;
  }

  bool readDouble(double* value) {
    uint64_t bits = 0;
    if (value == nullptr || !readU64(&bits)) {
      return false;
    }
    std::memcpy(value, &bits, sizeof(bits));
    return true;
  }
};

void writeTransport(std::vector<uint8_t>& bytes, const Transport& transport) {
  writeU8(bytes, transport.isPlaying ? 1 : 0);
  writeU8(bytes, transport.isRecording ? 1 : 0);
  writeU8(bytes, transport.isArmed ? 1 : 0);
  writeI32(bytes, transport.direction);
  writeDouble(bytes, transport.desiredSpeed);
  writeDouble(bytes, transport.targetSpeed);
  writeDouble(bytes, transport.actualSpeed);
  writeU8(bytes, transport.physicsEnabled ? 1 : 0);
  writeI64(bytes, transport.playheadSample);
  writeI32(bytes, transport.activeTrack);
  writeI32(bytes, transport.activeTapeId);
  writeI32(bytes, transport.selectedTakeId);
  writeU8(bytes, transport.loopEnabled ? 1 : 0);
  writeI64(bytes, transport.loopStartSample);
  writeI64(bytes, transport.loopEndSample);
}

bool readTransport(ByteReader& reader, Transport* transport) {
  if (transport == nullptr) {
    return false;
  }
  uint8_t isPlaying = 0;
  uint8_t isRecording = 0;
  uint8_t isArmed = 0;
  uint8_t physicsEnabled = 0;
  uint8_t loopEnabled = 0;
  int32_t direction = 0;
  int32_t activeTrack = 0;
  int32_t activeTapeId = 0;
  int32_t selectedTakeId = 0;
  if (!reader.readU8(&isPlaying) || !reader.readU8(&isRecording) || !reader.readU8(&isArmed) ||
      !reader.readI32(&direction) || !reader.readDouble(&transport->desiredSpeed) ||
      !reader.readDouble(&transport->targetSpeed) || !reader.readDouble(&transport->actualSpeed) ||
      !reader.readU8(&physicsEnabled) || !reader.readI64(&transport->playheadSample) ||
      !reader.readI32(&activeTrack) || !reader.readI32(&activeTapeId) || !reader.readI32(&selectedTakeId) ||
      !reader.readU8(&loopEnabled) || !reader.readI64(&transport->loopStartSample) ||
      !reader.readI64(&transport->loopEndSample)) {
    return false;
  }
  transport->isPlaying = isPlaying != 0;
  transport->isRecording = isRecording != 0;
  transport->isArmed = isArmed != 0;
  transport->direction = direction;
  transport->physicsEnabled = physicsEnabled != 0;
  transport->activeTrack = activeTrack;
  transport->activeTapeId = activeTapeId;
  transport->selectedTakeId = selectedTakeId;
  transport->loopEnabled = loopEnabled != 0;
  return true;
}

void writeMixer(std::vector<uint8_t>& bytes, const TrackMixer& mixer) {
  writeFloat(bytes, mixer.level);
  writeFloat(bytes, mixer.pan);
  writeU8(bytes, mixer.mute ? 1 : 0);
  writeU8(bytes, mixer.solo ? 1 : 0);
}

void writeGrid(std::vector<uint8_t>& bytes, const TapeGrid& grid) {
  writeDouble(bytes, grid.bpm);
  writeI32(bytes, grid.beatsPerBar);
  writeI32(bytes, grid.beatUnit);
  writeI32(bytes, static_cast<int32_t>(grid.mode));
}

bool readGrid(ByteReader& reader, TapeGrid* grid) {
  if (grid == nullptr) {
    return false;
  }
  int32_t beatsPerBar = 0;
  int32_t beatUnit = 0;
  int32_t mode = 0;
  if (!reader.readDouble(&grid->bpm) || !reader.readI32(&beatsPerBar) || !reader.readI32(&beatUnit) ||
      !reader.readI32(&mode)) {
    return false;
  }
  grid->beatsPerBar = beatsPerBar;
  grid->beatUnit = beatUnit;
  grid->mode = static_cast<GridMode>(mode);
  return true;
}

void writeDualTape(std::vector<uint8_t>& bytes, const DualTapeState& dualTape) {
  writeU8(bytes, dualTape.enabled ? 1 : 0);
  writeI32(bytes, dualTape.globalDirection);
  writeU8(bytes, static_cast<uint8_t>(dualTape.activeMachineId));
  for (const DualMachineState& machine : dualTape.machines) {
    writeU8(bytes, static_cast<uint8_t>(machine.id));
    writeI32(bytes, machine.tracks[0]);
    writeI32(bytes, machine.tracks[1]);
    writeI64(bytes, machine.playheadSample);
    writeU8(bytes, machine.isPlaying ? 1 : 0);
    writeI32(bytes, machine.direction);
    writeI32(bytes, machine.localDirection);
    writeDouble(bytes, machine.speed);
    writeU8(bytes, machine.loopEnabled ? 1 : 0);
    writeI64(bytes, machine.loopStartSample);
    writeI64(bytes, machine.loopEndSample);
  }
}

bool readDualTape(ByteReader& reader, int formatVersion, DualTapeState* dualTape) {
  if (dualTape == nullptr) {
    return false;
  }
  uint8_t enabled = 0;
  if (!reader.readU8(&enabled)) {
    return false;
  }
  dualTape->enabled = enabled != 0;
  if (formatVersion >= 2) {
    int32_t globalDirection = 0;
    if (!reader.readI32(&globalDirection)) {
      return false;
    }
    dualTape->globalDirection = globalDirection;
    uint8_t activeMachineId = 0;
    if (!reader.readU8(&activeMachineId)) {
      return false;
    }
    dualTape->activeMachineId = static_cast<char>(activeMachineId);
  } else {
    dualTape->globalDirection = 1;
    dualTape->activeMachineId = 'A';
  }
  for (DualMachineState& machine : dualTape->machines) {
    uint8_t id = 0;
    uint8_t playing = 0;
    uint8_t loopEnabled = 0;
    int32_t track0 = 0;
    int32_t track1 = 0;
    int32_t direction = 0;
    int32_t localDirection = 0;
    if (!reader.readU8(&id) || !reader.readI32(&track0) || !reader.readI32(&track1) ||
        !reader.readI64(&machine.playheadSample) || !reader.readU8(&playing) || !reader.readI32(&direction)) {
      return false;
    }
    if (formatVersion >= 2) {
      if (!reader.readI32(&localDirection)) {
        return false;
      }
    } else {
      localDirection = direction;
    }
    if (!reader.readDouble(&machine.speed) || !reader.readU8(&loopEnabled) ||
        !reader.readI64(&machine.loopStartSample) || !reader.readI64(&machine.loopEndSample)) {
      return false;
    }
    machine.id = static_cast<char>(id);
    machine.tracks = {track0, track1};
    machine.isPlaying = playing != 0;
    machine.direction = direction;
    machine.localDirection = localDirection;
    machine.loopEnabled = loopEnabled != 0;
  }
  return true;
}

bool validGrid(const TapeGrid& grid) {
  const int mode = static_cast<int>(grid.mode);
  return std::isfinite(grid.bpm) && grid.bpm > 0.0 && grid.beatsPerBar > 0 && grid.beatUnit > 0 &&
         mode >= static_cast<int>(GridMode::Off) && mode <= static_cast<int>(GridMode::Bar);
}

int snapGridDivision(int denominator) {
  if (denominator <= 1) {
    return 1;
  }
  if (denominator <= 2) {
    return 2;
  }
  if (denominator <= 4) {
    return 4;
  }
  if (denominator <= 8) {
    return 8;
  }
  if (denominator <= 16) {
    return 16;
  }
  if (denominator <= 32) {
    return 32;
  }
  return 64;
}

bool readMixer(ByteReader& reader, TrackMixer* mixer) {
  if (mixer == nullptr) {
    return false;
  }
  uint8_t mute = 0;
  uint8_t solo = 0;
  if (!reader.readFloat(&mixer->level) || !reader.readFloat(&mixer->pan) || !reader.readU8(&mute) ||
      !reader.readU8(&solo)) {
    return false;
  }
  mixer->mute = mute != 0;
  mixer->solo = solo != 0;
  return true;
}

} // namespace

Engine::Engine(int sampleRate, int64_t tapeLengthSamples)
    : sampleRate_(sampleRate),
      tapeLengthSamples_(tapeLengthSamples > 0 ? tapeLengthSamples
                                               : static_cast<int64_t>(sampleRate) * kDefaultTapeLengthSeconds) {
  dualTape_.machines[0].id = 'A';
  dualTape_.machines[0].tracks = {0, 1};
  dualTape_.machines[1].id = 'B';
  dualTape_.machines[1].tracks = {2, 3};
  dualPlaybackPosition_[0] = static_cast<double>(dualTape_.machines[0].playheadSample);
  dualPlaybackPosition_[1] = static_cast<double>(dualTape_.machines[1].playheadSample);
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
  syncPlaybackPositionToTransport();
  return {};
}

Result Engine::play() {
  if (dualTape_.enabled) {
    dualTape_.machines[0].isPlaying = true;
    dualTape_.machines[1].isPlaying = true;
    return {};
  }
  if (transport_.direction < 0 && transport_.playheadSample <= 0) {
    const int64_t contentEnd = activeTapeContentEnd();
    if (contentEnd > 0) {
      transport_.playheadSample = std::min(contentEnd - 1, tapeLengthSamples_);
    }
  }
  transport_.isPlaying = true;
  syncPlaybackPositionToTransport();
  return {};
}

Result Engine::stop() {
  if (dualTape_.enabled) {
    const bool anyPlaying = dualTape_.machines[0].isPlaying || dualTape_.machines[1].isPlaying;
    if (anyPlaying) {
      dualTape_.machines[0].isPlaying = false;
      dualTape_.machines[1].isPlaying = false;
    } else {
      static_cast<void>(seekMachine('A', 0));
      static_cast<void>(seekMachine('B', 0));
    }
    return {};
  }
  transport_.isPlaying = false;
  syncPlaybackPositionToTransport();
  return {};
}

Result Engine::setTransportDirection(int direction) {
  if (direction != -1 && direction != 1) {
    return {ErrorCode::InvalidArgument};
  }
  if (dualTape_.enabled) {
    dualTape_.globalDirection = direction;
    syncDualMachineDirections();
    transport_.direction = direction;
    if (recording_.active) {
      return startRecordingSegment();
    }
    return {};
  }
  transport_.direction = direction;
  if (recording_.active) {
    return startRecordingSegment();
  }
  return {};
}

Result Engine::setTransportSpeed(double speed) {
  if (!std::isfinite(speed) || speed <= 0.0 || speed > 8.0) {
    return {ErrorCode::InvalidArgument};
  }
  if (dualTape_.enabled) {
    dualTape_.machines[0].speed = speed;
    dualTape_.machines[1].speed = speed;
    transport_.desiredSpeed = speed;
    transport_.targetSpeed = speed;
    transport_.actualSpeed = speed;
    if (recording_.active) {
      return startRecordingSegment();
    }
    return {};
  }
  transport_.desiredSpeed = speed;
  transport_.targetSpeed = speed;
  transport_.actualSpeed = speed;
  if (recording_.active) {
    return startRecordingSegment();
  }
  return {};
}

Result Engine::setDualMode(bool enabled) {
  dualTape_.enabled = enabled;
  if (enabled) {
    dualTape_.globalDirection = transport_.direction;
    dualTape_.machines[0].speed = transport_.actualSpeed;
    dualTape_.machines[1].speed = transport_.actualSpeed;
    syncDualMachineDirections();
  }
  return {};
}

Result Engine::setMachinePlay(char machineId, bool playing) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr) {
    return {ErrorCode::InvalidArgument};
  }
  machine->isPlaying = playing;
  return {};
}

Result Engine::stopMachine(char machineId) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr) {
    return {ErrorCode::InvalidArgument};
  }
  if (machine->isPlaying) {
    machine->isPlaying = false;
    return {};
  }
  return seekMachine(machine->id, 0);
}

Result Engine::seekMachine(char machineId, int64_t sample) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || sample < 0) {
    return {ErrorCode::InvalidArgument};
  }
  dualTape_.activeMachineId = machine->id;
  machine->playheadSample = std::min<int64_t>(sample, tapeLengthSamples_ - 1);
  const int index = machine->id == 'A' ? 0 : 1;
  dualPlaybackPosition_[static_cast<size_t>(index)] = static_cast<double>(machine->playheadSample);
  return {};
}

Result Engine::setMachineSpeed(char machineId, double speed) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || !std::isfinite(speed) || speed <= 0.0 || speed > 8.0) {
    return {ErrorCode::InvalidArgument};
  }
  machine->speed = speed;
  return {};
}

Result Engine::setMachineDirection(char machineId, int direction) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || (direction != 1 && direction != -1)) {
    return {ErrorCode::InvalidArgument};
  }
  machine->localDirection = direction;
  syncDualMachineDirections();
  return {};
}

Result Engine::setMachineLoop(char machineId, int64_t startSample, int64_t endSample, bool enabled) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || startSample < 0 || endSample <= startSample || endSample > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }
  machine->loopStartSample = startSample;
  machine->loopEndSample = endSample;
  machine->loopEnabled = enabled;
  if (enabled && (machine->playheadSample < startSample || machine->playheadSample >= endSample)) {
    machine->playheadSample = startSample;
    const int index = machine->id == 'A' ? 0 : 1;
    dualPlaybackPosition_[static_cast<size_t>(index)] = static_cast<double>(machine->playheadSample);
  }
  return {};
}

Result Engine::toggleLoop() {
  if (!transport_.loopEnabled || transport_.loopEndSample <= transport_.loopStartSample) {
    const int64_t startSample = loopEditDefaultStartSample('\0');
    const int64_t endSample = std::min<int64_t>(tapeLengthSamples_, startSample + sampleRate_);
    return setLoop(startSample, std::max(startSample + 1, endSample), true);
  }
  transport_.loopEnabled = false;
  return {};
}

Result Engine::toggleMachineLoop(char machineId) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr) {
    return {ErrorCode::InvalidArgument};
  }
  if (!machine->loopEnabled || machine->loopEndSample <= machine->loopStartSample) {
    const int64_t startSample = loopEditDefaultStartSample(machineId);
    const int64_t endSample = std::min<int64_t>(tapeLengthSamples_, startSample + sampleRate_);
    return setMachineLoop(machineId, startSample, std::max(startSample + 1, endSample), true);
  }
  machine->loopEnabled = false;
  return {};
}

Result Engine::beginLoopEdit(int mode, int64_t sample) {
  if (sample < 0) {
    return {ErrorCode::InvalidArgument};
  }
  loopEdit_.active = true;
  loopEdit_.target = LoopEditTarget::Main;
  loopEdit_.machineId = '\0';
  loopEdit_.mode = mode;
  loopEdit_.anchorSample = std::max<int64_t>(0, std::min<int64_t>(sample, tapeLengthSamples_));
  loopEdit_.baseStart = transport_.loopStartSample;
  loopEdit_.baseEnd = transport_.loopEndSample;
  applyLoopEditSample(loopEdit_.anchorSample);
  return {};
}

Result Engine::beginMachineLoopEdit(char machineId, int mode, int64_t sample) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || sample < 0) {
    return {ErrorCode::InvalidArgument};
  }
  loopEdit_.active = true;
  loopEdit_.target = LoopEditTarget::Machine;
  loopEdit_.machineId = machineId;
  loopEdit_.mode = mode;
  loopEdit_.anchorSample = std::max<int64_t>(0, std::min<int64_t>(sample, tapeLengthSamples_));
  loopEdit_.baseStart = machine->loopStartSample;
  loopEdit_.baseEnd = machine->loopEndSample;
  applyLoopEditSample(loopEdit_.anchorSample);
  return {};
}

Result Engine::updateLoopEdit(int64_t sample) {
  if (!loopEdit_.active || sample < 0) {
    return {ErrorCode::InvalidState};
  }
  applyLoopEditSample(sample);
  return {};
}

Result Engine::endLoopEdit() {
  if (!loopEdit_.active) {
    return {ErrorCode::InvalidState};
  }
  if (loopEdit_.target == LoopEditTarget::Machine) {
    DualMachineState* machine = findMachine(loopEdit_.machineId);
    if (machine != nullptr && machine->loopEndSample <= machine->loopStartSample) {
      machine->loopEnabled = false;
    }
  } else if (transport_.loopEndSample <= transport_.loopStartSample) {
    transport_.loopEnabled = false;
  }
  loopEdit_ = {};
  return {};
}

Result Engine::advanceMachineTransport(char machineId, int64_t frames) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || frames < 0) {
    return {ErrorCode::InvalidArgument};
  }
  if (!machine->isPlaying || frames == 0) {
    return {};
  }

  const int index = machine->id == 'A' ? 0 : 1;
  const double next = dualPlaybackPosition_[static_cast<size_t>(index)] +
                      static_cast<double>(frames) * machine->speed * static_cast<double>(machine->direction);
  const double wrapped = wrapOrClampMachinePlayhead(*machine, next);
  dualPlaybackPosition_[static_cast<size_t>(index)] = wrapped;
  machine->playheadSample = static_cast<int64_t>(std::llround(wrapped));
  if (!machine->loopEnabled && (next <= 0.0 || next >= static_cast<double>(tapeLengthSamples_ - 1))) {
    machine->isPlaying = false;
  }
  return {};
}

Result Engine::advanceDualTransport(int64_t frames) {
  if (frames < 0) {
    return {ErrorCode::InvalidArgument};
  }
  Result result = advanceMachineTransport('A', frames);
  if (!result.ok()) {
    return result;
  }
  return advanceMachineTransport('B', frames);
}

Result Engine::setActiveTrack(int track) {
  if (track < 0 || track >= kTracks) {
    return {ErrorCode::InvalidArgument};
  }
  clearPendingTakeClick();
  transport_.activeTrack = track;
  transport_.selectedTakeId = 0;
  clearTakeSelection();
  return {};
}

Result Engine::startRecord(int track, int64_t startSample) {
  const Result result = startRecordReplacing(track, startSample);
  if (result.ok()) {
    recording_.replaceExisting = false;
  }
  return result;
}

Result Engine::startRecordReplacing(int track, int64_t startSample) {
  if (track < 0 || track >= kTracks) {
    return {ErrorCode::InvalidArgument};
  }
  if (recording_.active) {
    return {ErrorCode::InvalidState};
  }
  DualMachineState* machine = nullptr;
  if (dualTape_.enabled) {
    machine = findMachine(track < 2 ? 'A' : 'B');
    if (machine == nullptr) {
      return {ErrorCode::InvalidState};
    }
    startSample = machine->playheadSample;
  }
  if (startSample < 0 || startSample >= tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }

  recording_.active = true;
  recording_.tapeId = transport_.activeTapeId;
  recording_.track = track;
  recording_.startSample = startSample;
  recording_.sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  recording_.frames = 0;
  recording_.direction = machine != nullptr ? machine->direction : transport_.direction;
  recording_.speed = machine != nullptr ? machine->speed : transport_.actualSpeed;
  recording_.machineId = machine != nullptr ? machine->id : 0;
  recording_.loopEnabled = machine != nullptr ? machine->loopEnabled : transport_.loopEnabled;
  recording_.loopStartSample = machine != nullptr ? machine->loopStartSample : transport_.loopStartSample;
  recording_.loopEndSample = machine != nullptr ? machine->loopEndSample : transport_.loopEndSample;
  recording_.replaceExisting = true;
  recording_.segmentCount = 1;
  recording_.segments[0] = {0, startSample, 0, recording_.direction, recording_.speed};
  transport_.isRecording = true;
  if (machine != nullptr) {
    machine->playheadSample = startSample;
    dualPlaybackPosition_[static_cast<size_t>(machine->id == 'A' ? 0 : 1)] = static_cast<double>(startSample);
  } else {
    transport_.playheadSample = startSample;
    syncPlaybackPositionToTransport();
  }
  return {};
}

Result Engine::recordInputBlock(const ConstAudioBlock& input) {
  if (!recording_.active) {
    return {ErrorCode::InvalidState};
  }
  if (input.frames < 0 || (input.frames > 0 && input.left == nullptr)) {
    return {ErrorCode::InvalidArgument};
  }
  if (input.frames == 0) {
    return {};
  }

  DualMachineState* machine = recording_.machineId != 0 ? findMachine(recording_.machineId) : nullptr;
  const int currentDirection = machine != nullptr ? machine->direction : transport_.direction;
  const double currentSpeed = machine != nullptr ? machine->speed : transport_.actualSpeed;
  if (recording_.segmentCount <= 0 ||
      recording_.segments[static_cast<size_t>(recording_.segmentCount - 1)].direction != currentDirection ||
      recording_.segments[static_cast<size_t>(recording_.segmentCount - 1)].speed != currentSpeed) {
    const Result segmentStarted = startRecordingSegment();
    if (!segmentStarted.ok()) {
      return segmentStarted;
    }
  }

  for (int64_t i = 0; i < input.frames; ++i) {
    const float left = input.left[i];
    const float right = input.right != nullptr ? input.right[i] : left;
    sourcePoolLeft_.push_back(left);
    sourcePoolRight_.push_back(right);
  }
  Recording::Segment& segment = recording_.segments[static_cast<size_t>(recording_.segmentCount - 1)];
  segment.frames += input.frames;
  recording_.frames += input.frames;
  const int64_t tapeAdvance =
      static_cast<int64_t>(std::llround(static_cast<double>(segment.frames) * segment.speed)) * segment.direction;
  if (machine != nullptr) {
    DualMachineState loopMachine = *machine;
    loopMachine.loopEnabled = recording_.loopEnabled;
    loopMachine.loopStartSample = recording_.loopStartSample;
    loopMachine.loopEndSample = recording_.loopEndSample;
    machine->playheadSample = static_cast<int64_t>(std::llround(wrapOrClampMachinePlayhead(loopMachine, segment.startSample + tapeAdvance)));
    dualPlaybackPosition_[static_cast<size_t>(machine->id == 'A' ? 0 : 1)] = static_cast<double>(machine->playheadSample);
  } else {
    transport_.playheadSample = wrapOrClampPlayhead(segment.startSample + tapeAdvance);
    syncPlaybackPositionToTransport();
  }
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

  int activeRecordSegmentCount = 0;
  for (int i = 0; i < rec.segmentCount; ++i) {
    if (rec.segments[static_cast<size_t>(i)].frames > 0) {
      ++activeRecordSegmentCount;
    }
  }

  if (activeRecordSegmentCount > 1) {
    UndoDelta delta;
    delta.beforeTransport = beforeTransport;
    delta.beforeClipboard = clipboard_;
    delta.afterClipboard = clipboard_;

    Source& source = sources_[sourceSlot];
    source.active = true;
    source.id = nextSourceId_++;
    source.startFrame = rec.sourceStartFrame;
    source.lengthFrames = rec.frames;

    int64_t flattenedStart = tapeLengthSamples_;
    int64_t flattenedEnd = 0;
    for (int segmentIndex = 0; segmentIndex < rec.segmentCount; ++segmentIndex) {
      const Recording::Segment& segment = rec.segments[static_cast<size_t>(segmentIndex)];
      if (segment.frames <= 0) {
        continue;
      }
      const int64_t timelineFrames =
          std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(segment.frames) * segment.speed)));
      int64_t start = segment.direction < 0 ? segment.startSample - timelineFrames + 1 : segment.startSample;
      int64_t end = segment.direction < 0 ? segment.startSample + 1 : segment.startSample + timelineFrames;
      start = std::max<int64_t>(0, start);
      end = std::min<int64_t>(tapeLengthSamples_, end);
      if (end <= start) {
        continue;
      }
      flattenedStart = std::min(flattenedStart, start);
      flattenedEnd = std::max(flattenedEnd, end);
    }

    const int64_t flattenedFrames = flattenedEnd - flattenedStart;
    if (flattenedFrames <= 0) {
      source.active = false;
      sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
      sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
      return {ErrorCode::ZeroLengthTake};
    }
    std::vector<float> recordedLeft(static_cast<size_t>(rec.frames), 0.0f);
    std::vector<float> recordedRight(static_cast<size_t>(rec.frames), 0.0f);
    for (int64_t i = 0; i < rec.frames; ++i) {
      recordedLeft[static_cast<size_t>(i)] = sourcePoolLeft_[static_cast<size_t>(rec.sourceStartFrame + i)];
      recordedRight[static_cast<size_t>(i)] = sourcePoolRight_[static_cast<size_t>(rec.sourceStartFrame + i)];
    }

    auto sampleRecorded = [](const std::vector<float>& samples, double sourcePosition) -> float {
      if (samples.empty()) {
        return 0.0f;
      }
      if (sourcePosition <= 0.0) {
        return samples.front();
      }
      const double last = static_cast<double>(samples.size() - 1);
      if (sourcePosition >= last) {
        return samples.back();
      }
      const int64_t index0 = static_cast<int64_t>(std::floor(sourcePosition));
      const int64_t index1 = index0 + 1;
      const double frac = sourcePosition - static_cast<double>(index0);
      const float a = samples[static_cast<size_t>(index0)];
      const float b = samples[static_cast<size_t>(index1)];
      return a + static_cast<float>((b - a) * frac);
    };

    std::vector<float> printedLeft(static_cast<size_t>(flattenedFrames), 0.0f);
    std::vector<float> printedRight(static_cast<size_t>(flattenedFrames), 0.0f);
    for (int64_t frame = 0; frame < flattenedFrames; ++frame) {
      const int64_t timeline = flattenedStart + frame;
      for (int segmentIndex = 0; segmentIndex < rec.segmentCount; ++segmentIndex) {
        const Recording::Segment& segment = rec.segments[static_cast<size_t>(segmentIndex)];
        if (segment.frames <= 0) {
          continue;
        }
        const int64_t timelineFrames =
            std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(segment.frames) * segment.speed)));
        const int64_t segmentStart = segment.direction < 0 ? segment.startSample - timelineFrames + 1 : segment.startSample;
        const int64_t segmentEnd = segment.direction < 0 ? segment.startSample + 1 : segment.startSample + timelineFrames;
        if (timeline < segmentStart || timeline >= segmentEnd) {
          continue;
        }
        const double sourcePosition = segment.direction < 0
                                          ? static_cast<double>(segment.sourceOffset) +
                                                (static_cast<double>(segment.startSample - timeline) / segment.speed)
                                          : static_cast<double>(segment.sourceOffset) +
                                                (static_cast<double>(timeline - segment.startSample) / segment.speed);
        printedLeft[static_cast<size_t>(frame)] = sampleRecorded(recordedLeft, sourcePosition);
        printedRight[static_cast<size_t>(frame)] = sampleRecorded(recordedRight, sourcePosition);
      }
    }
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame + flattenedFrames));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame + flattenedFrames));
    for (int64_t i = 0; i < flattenedFrames; ++i) {
      sourcePoolLeft_[static_cast<size_t>(rec.sourceStartFrame + i)] = printedLeft[static_cast<size_t>(i)];
      sourcePoolRight_[static_cast<size_t>(rec.sourceStartFrame + i)] = printedRight[static_cast<size_t>(i)];
    }
    source.lengthFrames = flattenedFrames;

    int takeId = 0;
    const Result created = createTake(rec.track, flattenedStart, flattenedFrames, source.id, 0, flattenedFrames, &takeId);
    if (!created.ok()) {
      source.active = false;
      sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
      sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
      return created;
    }
    delta.takeChanges[static_cast<size_t>(delta.takeChangeCount++)] = {takeId, {}, captureTakeState(takeId)};
    delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
    delta.sourceChangeCount = 1;

    if (Take* take = findTake(takeId)) {
      take->selected = true;
      delta.takeChanges[static_cast<size_t>(delta.takeChangeCount - 1)].after = captureTakeState(takeId);
    }
    transport_.selectedTakeId = takeId;
    transport_.activeTrack = rec.track;
    delta.afterTransport = transport_;
    *takeIdOut = takeId;
    pushUndo(delta);
    return {};
  }

  const bool loopRecording = rec.loopEnabled && rec.loopEndSample > rec.loopStartSample;
  const int64_t loopStart = rec.loopStartSample;
  const int64_t loopEnd = rec.loopEndSample;
  const int64_t timelineFrames =
      std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(rec.frames) * rec.speed)));
  const bool reverseRecording = rec.direction < 0;
  const bool wrapsLoop = loopRecording &&
                         (reverseRecording ? rec.startSample - timelineFrames + 1 < loopStart
                                           : rec.startSample + timelineFrames > loopEnd);
  int64_t recordStart = 0;
  int64_t recordEnd = 0;
  if (loopRecording && wrapsLoop) {
    recordStart = loopStart;
    recordEnd = loopEnd;
  } else if (reverseRecording) {
    recordStart = rec.startSample - timelineFrames + 1;
    recordEnd = rec.startSample + 1;
  } else {
    recordStart = rec.startSample;
    recordEnd = rec.startSample + timelineFrames;
  }
  recordStart = std::max<int64_t>(0, recordStart);
  recordEnd = std::min<int64_t>(tapeLengthSamples_, recordEnd);
  const int64_t committedFrames = recordEnd - recordStart;
  if (committedFrames <= 0) {
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
    return {ErrorCode::ZeroLengthTake};
  }

  bool overlapsRecordedRange = false;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != rec.tapeId || take.track != rec.track) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (recordStart < takeEnd && recordEnd > take.start) {
      overlapsRecordedRange = true;
      break;
    }
  }
  const bool printTimelineAudio = loopRecording || overlapsRecordedRange;
  int64_t committedSourceFrames = committedFrames;

  if (printTimelineAudio) {
    std::vector<float> printedLeft(static_cast<size_t>(committedFrames), 0.0f);
    std::vector<float> printedRight(static_cast<size_t>(committedFrames), 0.0f);
    if (!rec.replaceExisting) {
      const StereoBuffer existingAudio = renderTrack(rec.track, recordStart, committedFrames);
      printedLeft = existingAudio.left;
      printedRight = existingAudio.right;
    }
    for (int64_t i = 0; i < rec.frames; ++i) {
      const int64_t tapeAdvance =
          static_cast<int64_t>(std::llround(static_cast<double>(i) * rec.speed)) * rec.direction;
      const int64_t rawTimeline = rec.startSample + tapeAdvance;
      int64_t timeline = rawTimeline;
      if (loopRecording) {
        const int64_t loopLength = loopEnd - loopStart;
        int64_t offset = (rawTimeline - loopStart) % loopLength;
        if (offset < 0) {
          offset += loopLength;
        }
        timeline = loopStart + offset;
      }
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
  } else {
    committedSourceFrames =
        std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(committedFrames) *
                                                              static_cast<double>(rec.frames) /
                                                              static_cast<double>(timelineFrames))));
    committedSourceFrames = std::min<int64_t>(committedSourceFrames, rec.frames);
    std::vector<float> committedLeft(static_cast<size_t>(committedSourceFrames));
    std::vector<float> committedRight(static_cast<size_t>(committedSourceFrames));
    for (int64_t i = 0; i < committedSourceFrames; ++i) {
      const int64_t sourceOffset = reverseRecording ? committedSourceFrames - 1 - i : i;
      const size_t sourceFrame = static_cast<size_t>(rec.sourceStartFrame + sourceOffset);
      committedLeft[static_cast<size_t>(i)] = sourcePoolLeft_[sourceFrame];
      committedRight[static_cast<size_t>(i)] = sourcePoolRight_[sourceFrame];
    }
    for (int64_t i = 0; i < committedSourceFrames; ++i) {
      const size_t outputFrame = static_cast<size_t>(rec.sourceStartFrame + i);
      sourcePoolLeft_[outputFrame] = committedLeft[static_cast<size_t>(i)];
      sourcePoolRight_[outputFrame] = committedRight[static_cast<size_t>(i)];
    }
  }
  sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame + committedSourceFrames));
  sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame + committedSourceFrames));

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
  source.lengthFrames = committedSourceFrames;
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
      if (pieceTake->start + pieceTake->length == recordStart) {
        pieceTake->fadeOut = std::max(pieceTake->fadeOut, autoFadeForLength(pieceTake->length));
      }
      if (pieceTake->start == recordEnd) {
        pieceTake->fadeIn = std::max(pieceTake->fadeIn, autoFadeForLength(pieceTake->length));
      }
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

  const Result created =
      createTake(rec.track, recordStart, committedFrames, source.id, 0, committedSourceFrames, takeIdOut);
  if (!created.ok()) {
    applyDeltaBefore(delta);
    source.active = false;
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
    return created;
  }
  if (originalChangeCount > 0) {
    if (Take* take = findTake(*takeIdOut)) {
      const int64_t fade = autoFadeForLength(take->length);
      take->fadeIn = std::max(take->fadeIn, fade);
      take->fadeOut = std::max(take->fadeOut, fade);
    }
  }
  if (Take* take = findTake(*takeIdOut)) {
    take->selected = true;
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
  return {};
}

Result Engine::beginTransfer(TransferMode mode) {
  if (mode == TransferMode::None || transport_.isRecording) {
    return {ErrorCode::InvalidState};
  }
  transfer_.mode = mode;
  transfer_.phase = 1;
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
  if (transfer_.mode == TransferMode::None || transfer_.phase <= 0 || transfer_.phase >= 3) {
    return {ErrorCode::InvalidState};
  }
  if (track < 0 || track >= kTracks || track == transfer_.targetTrack) {
    return {ErrorCode::InvalidArgument};
  }
  transfer_.sourceTrackMask ^= static_cast<uint8_t>(1u << track);
  transfer_.phase = transfer_.sourceTrackMask == 0 ? 1 : 2;
  return {};
}

Result Engine::completeTransferSelection() {
  if (transfer_.mode == TransferMode::None || transfer_.sourceTrackMask == 0) {
    return {ErrorCode::InvalidState};
  }
  transfer_.phase = 2;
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
  transfer_.phase = 3;
  *startSampleOut = startSample;
  return {};
}

void Engine::finishTransfer() {
  transfer_ = {};
  transfer_.targetTrack = transport_.activeTrack;
}

Result Engine::setTrackMixer(int track, const TrackMixer& mixer) {
  if (track < 0 || track >= kTracks) {
    return {ErrorCode::InvalidArgument};
  }
  if (!std::isfinite(mixer.level) || mixer.level < 0.0f || !std::isfinite(mixer.pan)) {
    return {ErrorCode::InvalidArgument};
  }
  mixer_[track] = mixer;
  mixer_[track].pan = clampPan(mixer_[track].pan);
  return {};
}

Result Engine::setTrackLevel(int track, float level) {
  if (track < 0 || track >= kTracks || !std::isfinite(level) || level < 0.0f) {
    return {ErrorCode::InvalidArgument};
  }
  mixer_[static_cast<size_t>(track)].level = level;
  return {};
}

Result Engine::setTrackPan(int track, float pan) {
  if (track < 0 || track >= kTracks || !std::isfinite(pan)) {
    return {ErrorCode::InvalidArgument};
  }
  mixer_[static_cast<size_t>(track)].pan = clampPan(pan);
  return {};
}

Result Engine::setTrackMute(int track, bool mute) {
  if (track < 0 || track >= kTracks) {
    return {ErrorCode::InvalidArgument};
  }
  mixer_[static_cast<size_t>(track)].mute = mute;
  return {};
}

Result Engine::setTrackSolo(int track, bool solo) {
  if (track < 0 || track >= kTracks) {
    return {ErrorCode::InvalidArgument};
  }
  mixer_[static_cast<size_t>(track)].solo = solo;
  return {};
}

Result Engine::setTapeGrid(int tapeId, const TapeGrid& grid) {
  if (tapeId < 0 || tapeId >= kMaxTapes || !validGrid(grid)) {
    return {ErrorCode::InvalidArgument};
  }
  grids_[static_cast<size_t>(tapeId)] = grid;
  return {};
}

int64_t Engine::gridStepSamples(GridMode mode) const {
  const TapeGrid& grid = grids_[static_cast<size_t>(transport_.activeTapeId)];
  const GridMode resolved = mode == GridMode::Off ? grid.mode : mode;
  if (resolved == GridMode::Off || grid.bpm <= 0.0) {
    return 0;
  }
  const double beatSamples = (static_cast<double>(sampleRate_) * 60.0) / grid.bpm;
  const double step = resolved == GridMode::Bar ? beatSamples * static_cast<double>(std::max(1, grid.beatsPerBar))
                                                : beatSamples;
  return std::max<int64_t>(1, static_cast<int64_t>(std::llround(step)));
}

int64_t Engine::gridDivisionStepSamples(int denominator) const {
  const TapeGrid& grid = grids_[static_cast<size_t>(transport_.activeTapeId)];
  if (denominator == 0) {
    return gridStepSamples(GridMode::Bar);
  }
  if (grid.bpm <= 0.0 || grid.beatUnit <= 0) {
    return 0;
  }
  const int snappedDenominator = snapGridDivision(denominator);
  const double beatSamples = (static_cast<double>(sampleRate_) * 60.0) / grid.bpm;
  const double wholeNoteSamples = beatSamples * static_cast<double>(grid.beatUnit);
  return std::max<int64_t>(1, static_cast<int64_t>(
                                  std::llround(wholeNoteSamples / static_cast<double>(snappedDenominator))));
}

Result Engine::jumpByGrid(int steps, GridMode mode) {
  const int64_t step = gridStepSamples(mode);
  return jumpByGridToStep(steps, step);
}

Result Engine::jumpByGridDivision(int steps, int denominator) {
  const int64_t step = gridDivisionStepSamples(denominator);
  return jumpByGridToStep(steps, step);
}

Result Engine::jumpByGridToStep(int steps, int64_t step) {
  if (step <= 0) {
    return {ErrorCode::InvalidState};
  }
  if (steps == 0) {
    return {};
  }
  const int64_t playhead = editPlayheadSample();
  int64_t target = playhead;
  if (steps > 0) {
    const int64_t currentLine = playhead / step;
    target = (currentLine + static_cast<int64_t>(steps)) * step;
  } else {
    const int64_t currentLine = (playhead + step - 1) / step;
    target = (currentLine + static_cast<int64_t>(steps)) * step;
  }
  setEditPlayheadSample(target);
  return {};
}

Result Engine::advanceTransport(int64_t frames) {
  if (frames < 0) {
    return {ErrorCode::InvalidArgument};
  }
  const double delta = static_cast<double>(frames) * transport_.actualSpeed * static_cast<double>(transport_.direction);
  playbackPosition_ = wrapOrClampPlayhead(playbackPosition_ + delta);
  transport_.playheadSample = static_cast<int64_t>(std::llround(playbackPosition_));
  return {};
}

Result Engine::processPlaybackBlock(const AudioBlock& output) {
  if (output.frames < 0 || (output.frames > 0 && (output.left == nullptr || output.right == nullptr))) {
    return {ErrorCode::InvalidArgument};
  }

  if (dualTape_.enabled) {
    for (int64_t i = 0; i < output.frames; ++i) {
      output.left[i] = 0.0f;
      output.right[i] = 0.0f;
      for (size_t machineIndex = 0; machineIndex < dualTape_.machines.size(); ++machineIndex) {
        DualMachineState& machine = dualTape_.machines[machineIndex];
        if (!machine.isPlaying) {
          continue;
        }
        uint8_t mask = 0;
        for (int track : machine.tracks) {
          if (track >= 0 && track < kTracks) {
            mask |= static_cast<uint8_t>(1u << track);
          }
        }
        const auto sample = readMixAtFromTracks(dualPlaybackPosition_[machineIndex], mask);
        output.left[i] += sample[0];
        output.right[i] += sample[1];

        const double next =
            dualPlaybackPosition_[machineIndex] + machine.speed * static_cast<double>(machine.direction);
        dualPlaybackPosition_[machineIndex] = wrapOrClampMachinePlayhead(machine, next);
        machine.playheadSample = static_cast<int64_t>(std::llround(dualPlaybackPosition_[machineIndex]));
        if (!machine.loopEnabled && (next <= 0.0 || next >= static_cast<double>(tapeLengthSamples_ - 1))) {
          machine.isPlaying = false;
        }
      }
    }
    return {};
  }

  for (int64_t i = 0; i < output.frames; ++i) {
    if (!transport_.isPlaying) {
      output.left[i] = 0.0f;
      output.right[i] = 0.0f;
      continue;
    }

    const auto sample = readMixAt(playbackPosition_);
    output.left[i] = sample[0];
    output.right[i] = sample[1];

    const double delta = transport_.actualSpeed * static_cast<double>(transport_.direction);
    const double next = playbackPosition_ + delta;
    playbackPosition_ = wrapOrClampPlayhead(next);
    transport_.playheadSample = static_cast<int64_t>(std::llround(playbackPosition_));
    if (!transport_.loopEnabled && (next <= 0.0 || next >= static_cast<double>(tapeLengthSamples_))) {
      transport_.isPlaying = false;
      syncPlaybackPositionToTransport();
    }
  }

  return {};
}

Result Engine::selectTake(int takeId) {
  const Take* take = findTake(takeId);
  if (take == nullptr || take->tapeId != transport_.activeTapeId) {
    return {ErrorCode::TakeNotFound};
  }
  clearPendingTakeClick();
  transport_.selectedTakeId = takeId;
  transport_.activeTrack = take->track;
  clearTakeSelection();
  Take* selected = findTake(takeId);
  if (selected != nullptr) {
    selected->selected = true;
  }
  return {};
}

Result Engine::toggleTakeSelection(int takeId) {
  Take* take = findTake(takeId);
  if (take == nullptr || take->tapeId != transport_.activeTapeId) {
    return {ErrorCode::TakeNotFound};
  }
  clearPendingTakeClick();

  take->selected = !take->selected;
  if (take->selected) {
    transport_.selectedTakeId = take->id;
    transport_.activeTrack = take->track;
    return {};
  }

  transport_.selectedTakeId = 0;
  for (const Take& existing : takes_) {
    if (existing.active && existing.tapeId == transport_.activeTapeId && existing.selected) {
      transport_.selectedTakeId = existing.id;
    }
  }
  transport_.activeTrack = take->track;
  return {};
}

Result Engine::clickTake(int takeId) {
  Take* take = findTake(takeId);
  if (take == nullptr || take->tapeId != transport_.activeTapeId) {
    return {ErrorCode::TakeNotFound};
  }
  pendingTakeClick_ = {true, takeId, take->selected || takeId == transport_.selectedTakeId};
  if (!pendingTakeClick_.togglesOff) {
    take->selected = true;
    transport_.selectedTakeId = take->id;
    transport_.activeTrack = take->track;
    if (dualTape_.enabled) {
      dualTape_.activeMachineId = take->track < 2 ? 'A' : 'B';
    }
    pendingTakeClick_ = {};
    return {};
  }
  transport_.selectedTakeId = take->id;
  transport_.activeTrack = take->track;
  if (dualTape_.enabled) {
    dualTape_.activeMachineId = take->track < 2 ? 'A' : 'B';
  }
  return {};
}

Result Engine::releaseTakeClick(int takeId, bool dragged) {
  if (!pendingTakeClick_.active || pendingTakeClick_.takeId != takeId) {
    return {};
  }
  const bool shouldToggleOff = pendingTakeClick_.togglesOff && !dragged;
  pendingTakeClick_ = {};
  if (!shouldToggleOff) {
    return {};
  }
  return toggleTakeSelection(takeId);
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
  const int64_t originalFadeOut = take->fadeOut;
  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.takeChanges[0] = {leftId, captureTakeState(leftId), {}};
  delta.takeChanges[1] = {rightId, {}, {}};
  delta.takeChangeCount = 2;

  take->length = leftLength;
  take->sourceLength = leftSourceLength;
  take->fadeOut = std::max(take->fadeOut, autoFadeForLength(take->length));
  take->selected = false;

  Take& right = takes_[slot];
  right = *take;
  right.id = rightId;
  right.start = splitSample;
  right.length = rightLength;
  right.sourceStart = take->sourceStart + leftSourceLength;
  right.sourceLength = rightSourceLength;
  right.fadeIn = autoFadeForLength(right.length);
  right.fadeOut = originalFadeOut;
  right.selected = true;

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
  return splitTakeAt(transport_.selectedTakeId, editPlayheadSample(), leftTakeIdOut, rightTakeIdOut);
}

Result Engine::splitSelectedByGrid(GridMode mode) {
  const TapeGrid& grid = grids_[static_cast<size_t>(transport_.activeTapeId)];
  if (mode == GridMode::Bar) {
    return splitSelectedByGridDivision(0);
  }
  if (mode == GridMode::Beat || (mode == GridMode::Off && grid.mode == GridMode::Beat)) {
    return splitSelectedByGridDivision(grid.beatUnit);
  }
  if (mode == GridMode::Off && grid.mode == GridMode::Bar) {
    return splitSelectedByGridDivision(0);
  }
  return {ErrorCode::InvalidState};
}

Result Engine::splitSelectedByGridDivision(int denominator) {
  const int64_t step = gridDivisionStepSamples(denominator);
  if (step <= 0) {
    return {ErrorCode::InvalidArgument};
  }

  std::vector<Take> selected;
  for (const Take& take : takes_) {
    if (take.active && take.tapeId == transport_.activeTapeId && take.selected) {
      selected.push_back(take);
    }
  }
  if (selected.empty()) {
    const Take* take = findTake(transport_.selectedTakeId);
    if (take != nullptr && take->active && take->tapeId == transport_.activeTapeId) {
      selected.push_back(*take);
    }
  }
  if (selected.empty()) {
    return {ErrorCode::TakeNotFound};
  }

  std::sort(selected.begin(), selected.end(), [](const Take& a, const Take& b) {
    if (a.start != b.start) {
      return a.start < b.start;
    }
    return a.id < b.id;
  });

  const int track = selected[0].track;
  for (const Take& take : selected) {
    if (take.track != track) {
      return {ErrorCode::InvalidArgument};
    }
  }

  std::vector<int64_t> points;
  for (const Take& take : selected) {
    const int64_t end = take.start + take.length;
    int64_t point = ((take.start + 1 + step - 1) / step) * step;
    while (point < end) {
      points.push_back(point);
      point += step;
    }
  }

  int splitCount = 0;
  int affectedCount = 0;
  for (const Take& take : selected) {
    int takeSplits = 0;
    const int64_t end = take.start + take.length;
    int64_t point = ((take.start + 1 + step - 1) / step) * step;
    while (point < end) {
      ++takeSplits;
      point += step;
    }
    if (takeSplits > 0) {
      ++affectedCount;
      splitCount += takeSplits;
    }
  }
  if (splitCount <= 0) {
    return {ErrorCode::InvalidSplit};
  }
  if (affectedCount + splitCount > static_cast<int>(UndoDelta{}.takeChanges.size())) {
    return {ErrorCode::InvalidArgument};
  }
  int freeSlots = 0;
  for (const Take& take : takes_) {
    if (!take.active) {
      ++freeSlots;
    }
  }
  if (freeSlots < splitCount) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  int changeIndex = 0;
  int lastTakeId = 0;

  for (const Take& original : selected) {
    std::vector<int64_t> boundaries;
    boundaries.push_back(original.start);
    const int64_t originalEnd = original.start + original.length;
    int64_t point = ((original.start + 1 + step - 1) / step) * step;
    while (point < originalEnd) {
      boundaries.push_back(point);
      point += step;
    }
    boundaries.push_back(originalEnd);
    if (boundaries.size() <= 2) {
      continue;
    }

    Take* take = findTake(original.id);
    if (take == nullptr || !take->active) {
      applyDeltaBefore(delta);
      return {ErrorCode::TakeNotFound};
    }

    delta.takeChanges[static_cast<size_t>(changeIndex)] = {original.id, captureTakeState(original.id), {}};
    ++changeIndex;

    for (size_t i = 0; i + 1 < boundaries.size(); ++i) {
      const int64_t segmentStart = boundaries[i];
      const int64_t segmentEnd = boundaries[i + 1];
      const int64_t segmentLength = segmentEnd - segmentStart;
      const int64_t sourceOffsetStart =
          std::max<int64_t>(0, static_cast<int64_t>(std::llround(static_cast<double>(original.sourceLength) *
                                                                static_cast<double>(segmentStart - original.start) /
                                                                static_cast<double>(original.length))));
      const int64_t sourceOffsetEnd =
          i + 2 == boundaries.size()
              ? original.sourceLength
              : std::max<int64_t>(sourceOffsetStart + 1,
                                  static_cast<int64_t>(std::llround(static_cast<double>(original.sourceLength) *
                                                                    static_cast<double>(segmentEnd - original.start) /
                                                                    static_cast<double>(original.length))));
      const int64_t sourceLength = sourceOffsetEnd - sourceOffsetStart;
      if (segmentLength <= 0 || sourceLength <= 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::InvalidSplit};
      }

      Take* target = nullptr;
      int targetId = original.id;
      if (i == 0) {
        target = take;
      } else {
        const int slot = freeTakeSlot();
        if (slot < 0) {
          applyDeltaBefore(delta);
          return {ErrorCode::NoFreeTakeSlot};
        }
        targetId = nextTakeId_++;
        target = &takes_[static_cast<size_t>(slot)];
        *target = original;
        target->id = targetId;
        delta.takeChanges[static_cast<size_t>(changeIndex)] = {targetId, {}, {}};
        ++changeIndex;
      }

      target->start = segmentStart;
      target->length = segmentLength;
      target->sourceStart = original.sourceStart + sourceOffsetStart;
      target->sourceLength = sourceLength;
      target->fadeIn = i == 0 ? original.fadeIn : autoFadeForLength(segmentLength);
      target->fadeOut = i + 2 == boundaries.size() ? original.fadeOut : autoFadeForLength(segmentLength);
      target->selected = true;
      lastTakeId = targetId;
    }

    for (int i = 0; i < changeIndex; ++i) {
      if (delta.takeChanges[static_cast<size_t>(i)].after.present) {
        continue;
      }
      delta.takeChanges[static_cast<size_t>(i)].after =
          captureTakeState(delta.takeChanges[static_cast<size_t>(i)].id);
    }
  }

  delta.takeChangeCount = changeIndex;
  if (lastTakeId > 0) {
    transport_.selectedTakeId = lastTakeId;
  }
  delta.afterTransport = transport_;
  delta.afterClipboard = clipboard_;
  pushUndo(delta);
  return {};
}

Result Engine::liftSelectedTake() {
  std::vector<Take*> selected;
  for (Take& candidate : takes_) {
    if (candidate.active && candidate.tapeId == transport_.activeTapeId && candidate.selected) {
      selected.push_back(&candidate);
    }
  }

  if (selected.empty()) {
    Take* take = findTake(transport_.selectedTakeId);
    if (take != nullptr && take->tapeId == transport_.activeTapeId) {
      selected.push_back(take);
    }
  }

  if (selected.empty()) {
    return {ErrorCode::TakeNotFound};
  }
  if (selected.size() > 8) {
    return {ErrorCode::InvalidArgument};
  }

  std::sort(selected.begin(), selected.end(), [](const Take* a, const Take* b) {
    if (a->start != b->start) {
      return a->start < b->start;
    }
    return a->id < b->id;
  });

  const int64_t baseStart = selected[0]->start;
  int64_t end = selected[0]->start + selected[0]->length;
  for (const Take* take : selected) {
    end = std::max(end, take->start + take->length);
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  for (size_t i = 0; i < selected.size(); ++i) {
    delta.takeChanges[i] = {selected[i]->id, captureTakeState(selected[i]->id), {}};
  }
  delta.takeChangeCount = static_cast<int>(selected.size());

  clipboard_.valid = true;
  clipboard_.track = selected[0]->track;
  clipboard_.length = end - baseStart;
  clipboard_.entryCount = static_cast<int>(selected.size());
  for (size_t i = 0; i < selected.size(); ++i) {
    const Take* take = selected[i];
    clipboard_.entries[i] = {take->start - baseStart,
                             take->length,
                             take->sourceId,
                             take->sourceStart,
                             take->sourceLength,
                             take->gain,
                             take->pan,
                             take->fadeIn,
                             take->fadeOut};
  }
  const Take* first = selected[0];
  clipboard_.sourceId = first->sourceId;
  clipboard_.sourceStart = first->sourceStart;
  clipboard_.sourceLength = first->sourceLength;
  clipboard_.gain = first->gain;
  clipboard_.pan = first->pan;
  clipboard_.fadeIn = first->fadeIn;
  clipboard_.fadeOut = first->fadeOut;

  for (Take* take : selected) {
    take->active = false;
    take->selected = false;
  }
  transport_.selectedTakeId = 0;
  for (size_t i = 0; i < selected.size(); ++i) {
    delta.takeChanges[i].after = captureTakeState(delta.takeChanges[i].id);
  }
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
  const int entryCount = clipboard_.entryCount > 0 ? clipboard_.entryCount : 1;
  const int targetTrack = transport_.activeTrack;
  if (entryCount > 8) {
    return {ErrorCode::InvalidArgument};
  }

  int affectedCount = 0;
  int splitCount = 0;
  const int64_t playhead = editPlayheadSample();
  for (int i = 0; i < entryCount; ++i) {
    const auto& entry = clipboard_.entryCount > 0 ? clipboard_.entries[static_cast<size_t>(i)] : clipboard_.entries[0];
    const int64_t start = playhead + (clipboard_.entryCount > 0 ? entry.offset : 0);
    const int64_t length = clipboard_.entryCount > 0 ? entry.length : clipboard_.length;
    const int64_t end = start + length;
    for (const Take& take : takes_) {
      if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
        continue;
      }
      const int64_t takeEnd = take.start + take.length;
      if (take.start >= end || takeEnd <= start) {
        continue;
      }
      ++affectedCount;
      if (start > take.start && end < takeEnd) {
        ++splitCount;
      }
    }
  }

  int freeSlots = 0;
  for (const Take& take : takes_) {
    if (!take.active) {
      ++freeSlots;
    }
  }
  if (freeSlots < entryCount + splitCount) {
    return {ErrorCode::NoFreeTakeSlot};
  }
  if (affectedCount + splitCount + entryCount > 8) {
    return {ErrorCode::InvalidArgument};
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.afterClipboard = clipboard_;
  delta.beforeClipboard = clipboard_;
  clearTakeSelection();
  int changeIndex = 0;

  for (int i = 0; i < entryCount; ++i) {
    const auto& entry = clipboard_.entryCount > 0 ? clipboard_.entries[static_cast<size_t>(i)] : clipboard_.entries[0];
    const int64_t replaceStart = playhead + (clipboard_.entryCount > 0 ? entry.offset : 0);
    const int64_t replaceLength = clipboard_.entryCount > 0 ? entry.length : clipboard_.length;
    const int64_t replaceEnd = replaceStart + replaceLength;

    for (Take& take : takes_) {
      if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
        continue;
      }
      const int64_t takeEnd = take.start + take.length;
      if (take.start >= replaceEnd || takeEnd <= replaceStart) {
        continue;
      }

      const int originalId = take.id;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {originalId, captureTakeState(originalId), {}};
      ++changeIndex;

      const int64_t cutStart = std::max(take.start, replaceStart);
      const int64_t cutEnd = std::min(takeEnd, replaceEnd);
      const int64_t leftLength = cutStart - take.start;
      const int64_t rightLength = takeEnd - cutEnd;
      const auto sourceOffsetFor = [](const Take& t, int64_t tapeOffset) {
        if (t.length <= 0 || tapeOffset <= 0) {
          return int64_t{0};
        }
        return std::max<int64_t>(0,
                                 std::min<int64_t>(t.sourceLength,
                                                   static_cast<int64_t>(std::llround(static_cast<double>(t.sourceLength) *
                                                                                     static_cast<double>(tapeOffset) /
                                                                                     static_cast<double>(t.length)))));
      };

      if (leftLength <= 0 && rightLength <= 0) {
        take.active = false;
        take.selected = false;
        delta.takeChanges[static_cast<size_t>(changeIndex - 1)].after = captureTakeState(originalId);
        continue;
      }

      if (leftLength <= 0) {
        const int64_t sourceOffset = sourceOffsetFor(take, cutEnd - take.start);
        take.start = cutEnd;
        take.length = rightLength;
        take.sourceStart += sourceOffset;
        take.sourceLength -= sourceOffset;
        take.fadeIn = std::max(take.fadeIn, autoFadeForLength(take.length));
        take.selected = false;
        delta.takeChanges[static_cast<size_t>(changeIndex - 1)].after = captureTakeState(originalId);
        continue;
      }

      if (rightLength <= 0) {
        take.length = leftLength;
        take.sourceLength = sourceOffsetFor(take, leftLength);
        take.fadeOut = std::max(take.fadeOut, autoFadeForLength(take.length));
        take.selected = false;
        delta.takeChanges[static_cast<size_t>(changeIndex - 1)].after = captureTakeState(originalId);
        continue;
      }

      const int64_t rightSourceOffset = sourceOffsetFor(take, cutEnd - take.start);
      const int64_t rightSourceLength = take.sourceLength - rightSourceOffset;
      const int64_t leftSourceLength = sourceOffsetFor(take, leftLength);
      const int rightSlot = freeTakeSlot();
      if (rightSlot < 0) {
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int rightId = nextTakeId_++;
      Take& right = takes_[static_cast<size_t>(rightSlot)];
      right = take;
      right.id = rightId;
      right.start = cutEnd;
      right.length = rightLength;
      right.sourceStart = take.sourceStart + rightSourceOffset;
      right.sourceLength = rightSourceLength;
      right.fadeIn = std::max(right.fadeIn, autoFadeForLength(right.length));
      right.selected = false;

      take.length = leftLength;
      take.sourceLength = leftSourceLength;
      take.fadeOut = std::max(take.fadeOut, autoFadeForLength(take.length));
      take.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex - 1)].after = captureTakeState(originalId);
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {rightId, {}, captureTakeState(rightId)};
      ++changeIndex;
    }
  }

  int firstTakeId = 0;
  for (int i = 0; i < entryCount; ++i) {
    const auto& entry = clipboard_.entryCount > 0 ? clipboard_.entries[static_cast<size_t>(i)] : clipboard_.entries[0];
    const int slot = freeTakeSlot();
    if (slot < 0) {
      return {ErrorCode::NoFreeTakeSlot};
    }

    const int newTakeId = nextTakeId_++;
    Take& take = takes_[slot];
    take.active = true;
    take.id = newTakeId;
    take.tapeId = transport_.activeTapeId;
    take.track = targetTrack;
    take.start = playhead + (clipboard_.entryCount > 0 ? entry.offset : 0);
    take.length = clipboard_.entryCount > 0 ? entry.length : clipboard_.length;
    take.sourceId = clipboard_.entryCount > 0 ? entry.sourceId : clipboard_.sourceId;
    take.sourceStart = clipboard_.entryCount > 0 ? entry.sourceStart : clipboard_.sourceStart;
    take.sourceLength = clipboard_.entryCount > 0 ? entry.sourceLength : clipboard_.sourceLength;
    take.gain = clipboard_.entryCount > 0 ? entry.gain : clipboard_.gain;
    take.pan = clipboard_.entryCount > 0 ? entry.pan : clipboard_.pan;
    take.fadeIn = clipboard_.entryCount > 0 ? entry.fadeIn : clipboard_.fadeIn;
    take.fadeOut = clipboard_.entryCount > 0 ? entry.fadeOut : clipboard_.fadeOut;
    const int64_t fade = autoFadeForLength(take.length);
    take.fadeIn = std::max(take.fadeIn, fade);
    take.fadeOut = std::max(take.fadeOut, fade);
    take.selected = true;

    if (firstTakeId == 0) {
      firstTakeId = take.id;
    }
    delta.takeChanges[static_cast<size_t>(changeIndex)] = {newTakeId, {}, captureTakeState(newTakeId)};
    ++changeIndex;
  }
  delta.takeChangeCount = changeIndex;

  *takeIdOut = firstTakeId;
  transport_.selectedTakeId = firstTakeId;
  transport_.activeTrack = targetTrack;
  setEditPlayheadSample(playhead + clipboard_.length);
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::mergeDropClipboardAtPlayhead(int* takeIdOut) {
  if (takeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }
  if (!clipboard_.valid || clipboard_.length <= 0) {
    return {ErrorCode::ClipboardEmpty};
  }

  const int entryCount = clipboard_.entryCount > 0 ? clipboard_.entryCount : 1;
  if (entryCount > 8) {
    return {ErrorCode::InvalidArgument};
  }

  const int targetTrack = transport_.activeTrack;
  const int64_t playhead = editPlayheadSample();
  const int64_t replaceStart = playhead;
  const int64_t replaceLength = clipboard_.length;
  const int64_t replaceEnd = replaceStart + replaceLength;
  if (replaceEnd > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }

  int affectedCount = 0;
  int preservedPieceCount = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start >= replaceEnd || takeEnd <= replaceStart) {
      continue;
    }
    ++affectedCount;
    const int64_t leftLength = std::max<int64_t>(0, std::min(takeEnd, replaceStart) - take.start);
    const int64_t rightLength = std::max<int64_t>(0, takeEnd - std::max(take.start, replaceEnd));
    if (leftLength > 0) {
      ++preservedPieceCount;
    }
    if (rightLength > 0) {
      ++preservedPieceCount;
    }
  }
  if (affectedCount + preservedPieceCount + 1 > 8) {
    return {ErrorCode::InvalidArgument};
  }

  const int sourceSlot = freeSourceSlot();
  if (sourceSlot < 0) {
    return {ErrorCode::NoFreeSourceSlot};
  }
  int freeSlots = 0;
  for (const Take& take : takes_) {
    if (!take.active) {
      ++freeSlots;
    }
  }
  if (freeSlots + affectedCount < preservedPieceCount + 1) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  std::array<Take, 8> affectedTakes{};
  int affectedIndex = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start >= replaceEnd || takeEnd <= replaceStart) {
      continue;
    }
    affectedTakes[static_cast<size_t>(affectedIndex++)] = take;
  }

  StereoBuffer existingAudio = renderTrack(targetTrack, replaceStart, replaceLength);
  std::vector<float> renderedLeft = existingAudio.left;
  std::vector<float> renderedRight = existingAudio.right;
  for (int i = 0; i < entryCount; ++i) {
    const auto& entry = clipboard_.entryCount > 0 ? clipboard_.entries[static_cast<size_t>(i)] : clipboard_.entries[0];
    const int64_t entryOffset = clipboard_.entryCount > 0 ? entry.offset : 0;
    const int64_t entryLength = clipboard_.entryCount > 0 ? entry.length : clipboard_.length;
    const Source* source = findSource(clipboard_.entryCount > 0 ? entry.sourceId : clipboard_.sourceId);
    if (source == nullptr || entryLength <= 0) {
      return {ErrorCode::SourceNotFound};
    }
    for (int64_t frame = 0; frame < entryLength; ++frame) {
      const int64_t outFrame = entryOffset + frame;
      if (outFrame < 0 || outFrame >= replaceLength) {
        continue;
      }
      const double sourceRatio = static_cast<double>(entry.sourceLength) / static_cast<double>(entryLength);
      const double sourcePosition = static_cast<double>(entry.sourceStart) + static_cast<double>(frame) * sourceRatio;
      const int64_t sourceFrame0 = source->startFrame + static_cast<int64_t>(std::floor(sourcePosition));
      const int64_t sourceFrame1 = sourceFrame0 + 1;
      if (sourceFrame0 < source->startFrame || sourceFrame0 >= source->startFrame + source->lengthFrames) {
        continue;
      }
      const double frac = sourcePosition - std::floor(sourcePosition);
      const bool canInterpolate = sourceFrame1 < source->startFrame + source->lengthFrames;
      const float left0 = sourcePoolLeft_[sourceFrame0];
      const float right0 = sourcePoolRight_[sourceFrame0];
      const float left1 = canInterpolate ? sourcePoolLeft_[sourceFrame1] : left0;
      const float right1 = canInterpolate ? sourcePoolRight_[sourceFrame1] : right0;
      const float fadeGain = fadeGainForOffset(frame, entryLength, entry.fadeIn, entry.fadeOut);
      const float left = (left0 + static_cast<float>((left1 - left0) * frac)) * fadeGain * entry.gain;
      const float right = (right0 + static_cast<float>((right1 - right0) * frac)) * fadeGain * entry.gain;
      const auto panned = applyPan(left, right, entry.pan);
      renderedLeft[static_cast<size_t>(outFrame)] += panned[0];
      renderedRight[static_cast<size_t>(outFrame)] += panned[1];
    }
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  clearTakeSelection();
  int changeIndex = 0;
  const auto sourceOffsetFor = [](const Take& t, int64_t tapeOffset) {
    if (t.length <= 0 || tapeOffset <= 0) {
      return int64_t{0};
    }
    return std::max<int64_t>(0,
                             std::min<int64_t>(t.sourceLength,
                                               static_cast<int64_t>(std::llround(static_cast<double>(t.sourceLength) *
                                                                                 static_cast<double>(tapeOffset) /
                                                                                 static_cast<double>(t.length)))));
  };

  for (int i = 0; i < affectedIndex; ++i) {
    const Take& original = affectedTakes[static_cast<size_t>(i)];
    Take* existing = findTake(original.id);
    if (existing == nullptr) {
      return {ErrorCode::TakeNotFound};
    }
    delta.takeChanges[static_cast<size_t>(changeIndex)] = {original.id, captureTakeState(original.id), {}};
    existing->active = false;
    existing->selected = false;
    delta.takeChanges[static_cast<size_t>(changeIndex)].after = captureTakeState(original.id);
    ++changeIndex;

    const int64_t takeEnd = original.start + original.length;
    const int64_t cutStart = std::max(original.start, replaceStart);
    const int64_t cutEnd = std::min(takeEnd, replaceEnd);
    const int64_t leftLength = cutStart - original.start;
    const int64_t rightLength = takeEnd - cutEnd;

    if (leftLength > 0) {
      const int leftSlot = freeTakeSlot();
      if (leftSlot < 0) {
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int leftId = nextTakeId_++;
      Take& left = takes_[static_cast<size_t>(leftSlot)];
      left = original;
      left.id = leftId;
      left.length = leftLength;
      left.sourceLength = sourceOffsetFor(original, leftLength);
      left.fadeOut = std::max(left.fadeOut, autoFadeForLength(left.length));
      left.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {leftId, {}, captureTakeState(leftId)};
      ++changeIndex;
    }

    if (rightLength > 0) {
      const int64_t rightSourceOffset = sourceOffsetFor(original, cutEnd - original.start);
      const int rightSlot = freeTakeSlot();
      if (rightSlot < 0) {
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int rightId = nextTakeId_++;
      Take& right = takes_[static_cast<size_t>(rightSlot)];
      right = original;
      right.id = rightId;
      right.start = cutEnd;
      right.length = rightLength;
      right.sourceStart = original.sourceStart + rightSourceOffset;
      right.sourceLength = original.sourceLength - rightSourceOffset;
      right.fadeIn = std::max(right.fadeIn, autoFadeForLength(right.length));
      right.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {rightId, {}, captureTakeState(rightId)};
      ++changeIndex;
    }
  }

  const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), renderedLeft.begin(), renderedLeft.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), renderedRight.begin(), renderedRight.end());
  Source& source = sources_[sourceSlot];
  source.active = true;
  source.id = nextSourceId_++;
  source.startFrame = sourceStartFrame;
  source.lengthFrames = replaceLength;
  delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
  delta.sourceChangeCount = 1;

  const int takeSlot = freeTakeSlot();
  if (takeSlot < 0) {
    return {ErrorCode::NoFreeTakeSlot};
  }
  const int mergedTakeId = nextTakeId_++;
  Take& merged = takes_[static_cast<size_t>(takeSlot)];
  merged.active = true;
  merged.id = mergedTakeId;
  merged.tapeId = transport_.activeTapeId;
  merged.track = targetTrack;
  merged.start = replaceStart;
  merged.length = replaceLength;
  merged.sourceId = source.id;
  merged.sourceStart = 0;
  merged.sourceLength = replaceLength;
  merged.fadeIn = autoFadeForLength(replaceLength);
  merged.fadeOut = autoFadeForLength(replaceLength);
  merged.selected = true;

  delta.takeChanges[static_cast<size_t>(changeIndex)] = {mergedTakeId, {}, captureTakeState(mergedTakeId)};
  ++changeIndex;
  delta.takeChangeCount = changeIndex;

  *takeIdOut = mergedTakeId;
  transport_.selectedTakeId = mergedTakeId;
  transport_.activeTrack = targetTrack;
  setEditPlayheadSample(playhead + replaceLength);
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::importAudioToTrack(const StereoBuffer& audio,
                                  int track,
                                  int64_t startSample,
                                  bool replaceOverlap,
                                  int* takeIdOut) {
  if (track < 0 || track >= kTracks || startSample < 0 || takeIdOut == nullptr || audio.left.empty() ||
      audio.left.size() != audio.right.size()) {
    return {ErrorCode::InvalidArgument};
  }

  const int64_t lengthSamples = static_cast<int64_t>(audio.left.size());
  const int64_t replaceEnd = startSample + lengthSamples;
  if (replaceEnd > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }

  int affectedCount = 0;
  int preservedPieceCount = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != track) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start >= replaceEnd || takeEnd <= startSample) {
      continue;
    }
    if (!replaceOverlap) {
      return {ErrorCode::OverlapDetected};
    }
    ++affectedCount;
    if (take.start < startSample) {
      ++preservedPieceCount;
    }
    if (takeEnd > replaceEnd) {
      ++preservedPieceCount;
    }
  }
  if (affectedCount + preservedPieceCount + 1 > static_cast<int>(UndoDelta{}.takeChanges.size())) {
    return {ErrorCode::InvalidArgument};
  }

  const int sourceSlot = freeSourceSlot();
  if (sourceSlot < 0) {
    return {ErrorCode::NoFreeSourceSlot};
  }
  int freeSlots = 0;
  for (const Take& take : takes_) {
    if (!take.active) {
      ++freeSlots;
    }
  }
  if (freeSlots + affectedCount < preservedPieceCount + 1) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  std::vector<Take> affectedTakes;
  affectedTakes.reserve(static_cast<size_t>(affectedCount));
  if (replaceOverlap) {
    for (const Take& take : takes_) {
      if (!take.active || take.tapeId != transport_.activeTapeId || take.track != track) {
        continue;
      }
      const int64_t takeEnd = take.start + take.length;
      if (take.start < replaceEnd && takeEnd > startSample) {
        affectedTakes.push_back(take);
      }
    }
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  clearTakeSelection();

  const auto sourceOffsetFor = [](const Take& t, int64_t tapeOffset) {
    if (t.length <= 0 || tapeOffset <= 0) {
      return int64_t{0};
    }
    return std::max<int64_t>(0,
                             std::min<int64_t>(t.sourceLength,
                                               static_cast<int64_t>(std::llround(static_cast<double>(t.sourceLength) *
                                                                                 static_cast<double>(tapeOffset) /
                                                                                 static_cast<double>(t.length)))));
  };

  int changeIndex = 0;
  for (const Take& original : affectedTakes) {
    Take* existing = findTake(original.id);
    if (existing == nullptr) {
      return {ErrorCode::TakeNotFound};
    }
    delta.takeChanges[static_cast<size_t>(changeIndex)] = {original.id, captureTakeState(original.id), {}};
    existing->active = false;
    existing->selected = false;
    delta.takeChanges[static_cast<size_t>(changeIndex)].after = captureTakeState(original.id);
    ++changeIndex;

    const int64_t takeEnd = original.start + original.length;
    const int64_t leftLength = std::max<int64_t>(0, startSample - original.start);
    const int64_t rightLength = std::max<int64_t>(0, takeEnd - replaceEnd);

    if (leftLength > 0) {
      const int leftSlot = freeTakeSlot();
      if (leftSlot < 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int leftId = nextTakeId_++;
      Take& left = takes_[static_cast<size_t>(leftSlot)];
      left = original;
      left.id = leftId;
      left.length = leftLength;
      left.sourceLength = sourceOffsetFor(original, leftLength);
      left.fadeOut = std::max(left.fadeOut, autoFadeForLength(left.length));
      left.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {leftId, {}, captureTakeState(leftId)};
      ++changeIndex;
    }

    if (rightLength > 0) {
      const int64_t rightSourceOffset = sourceOffsetFor(original, replaceEnd - original.start);
      const int rightSlot = freeTakeSlot();
      if (rightSlot < 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int rightId = nextTakeId_++;
      Take& right = takes_[static_cast<size_t>(rightSlot)];
      right = original;
      right.id = rightId;
      right.start = replaceEnd;
      right.length = rightLength;
      right.sourceStart = original.sourceStart + rightSourceOffset;
      right.sourceLength = original.sourceLength - rightSourceOffset;
      right.fadeIn = std::max(right.fadeIn, autoFadeForLength(right.length));
      right.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {rightId, {}, captureTakeState(rightId)};
      ++changeIndex;
    }
  }

  const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), audio.left.begin(), audio.left.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), audio.right.begin(), audio.right.end());
  Source& source = sources_[static_cast<size_t>(sourceSlot)];
  source.active = true;
  source.id = nextSourceId_++;
  source.startFrame = sourceStartFrame;
  source.lengthFrames = lengthSamples;
  delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
  delta.sourceChangeCount = 1;

  const int takeSlot = freeTakeSlot();
  if (takeSlot < 0) {
    source.active = false;
    sourcePoolLeft_.resize(static_cast<size_t>(sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(sourceStartFrame));
    applyDeltaBefore(delta);
    return {ErrorCode::NoFreeTakeSlot};
  }
  const int importedTakeId = nextTakeId_++;
  Take& imported = takes_[static_cast<size_t>(takeSlot)];
  imported.active = true;
  imported.id = importedTakeId;
  imported.tapeId = transport_.activeTapeId;
  imported.track = track;
  imported.start = startSample;
  imported.length = lengthSamples;
  imported.sourceId = source.id;
  imported.sourceStart = 0;
  imported.sourceLength = lengthSamples;
  imported.fadeIn = autoFadeForLength(lengthSamples);
  imported.fadeOut = autoFadeForLength(lengthSamples);
  imported.selected = true;
  delta.takeChanges[static_cast<size_t>(changeIndex)] = {importedTakeId, {}, captureTakeState(importedTakeId)};
  ++changeIndex;
  delta.takeChangeCount = changeIndex;

  *takeIdOut = importedTakeId;
  transport_.selectedTakeId = importedTakeId;
  transport_.activeTrack = track;
  transport_.playheadSample = replaceEnd;
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::bounceToTrack(int targetTrack,
                             uint8_t sourceTrackMask,
                             int64_t startSample,
                             int64_t lengthSamples,
                             int* takeIdOut) {
  if (targetTrack < 0 || targetTrack >= kTracks || startSample < 0 || lengthSamples <= 0 || takeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }
  if (startSample + lengthSamples > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }
  if ((sourceTrackMask & static_cast<uint8_t>(0x0f)) == 0) {
    return {ErrorCode::InvalidArgument};
  }

  int affectedCount = 0;
  int preservedPieceCount = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start >= startSample + lengthSamples || takeEnd <= startSample) {
      continue;
    }
    ++affectedCount;
    if (take.start < startSample) {
      ++preservedPieceCount;
    }
    if (takeEnd > startSample + lengthSamples) {
      ++preservedPieceCount;
    }
  }
  if (affectedCount + preservedPieceCount + 1 > static_cast<int>(UndoDelta{}.takeChanges.size())) {
    return {ErrorCode::InvalidArgument};
  }

  const int sourceSlot = freeSourceSlot();
  if (sourceSlot < 0) {
    return {ErrorCode::NoFreeSourceSlot};
  }
  int freeSlots = 0;
  for (const Take& take : takes_) {
    if (!take.active) {
      ++freeSlots;
    }
  }
  if (freeSlots + affectedCount < preservedPieceCount + 1) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  std::array<Take, 8> affectedTakes{};
  int affectedIndex = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start < startSample + lengthSamples && takeEnd > startSample) {
      affectedTakes[static_cast<size_t>(affectedIndex++)] = take;
    }
  }

  const StereoBuffer rendered = [&]() {
    StereoBuffer output;
    output.left.resize(static_cast<size_t>(lengthSamples), 0.0f);
    output.right.resize(static_cast<size_t>(lengthSamples), 0.0f);
    for (int64_t i = 0; i < lengthSamples; ++i) {
      const auto sample = readMixAtFromTracks(static_cast<double>(startSample + i), sourceTrackMask);
      output.left[static_cast<size_t>(i)] = sample[0];
      output.right[static_cast<size_t>(i)] = sample[1];
    }
    return output;
  }();

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  clearTakeSelection();

  const auto sourceOffsetFor = [](const Take& t, int64_t tapeOffset) {
    if (t.length <= 0 || tapeOffset <= 0) {
      return int64_t{0};
    }
    return std::max<int64_t>(0,
                             std::min<int64_t>(t.sourceLength,
                                               static_cast<int64_t>(std::llround(static_cast<double>(t.sourceLength) *
                                                                                 static_cast<double>(tapeOffset) /
                                                                                 static_cast<double>(t.length)))));
  };

  int changeIndex = 0;
  for (int i = 0; i < affectedIndex; ++i) {
    const Take& original = affectedTakes[static_cast<size_t>(i)];
    Take* existing = findTake(original.id);
    if (existing == nullptr) {
      return {ErrorCode::TakeNotFound};
    }
    delta.takeChanges[static_cast<size_t>(changeIndex)] = {original.id, captureTakeState(original.id), {}};
    existing->active = false;
    existing->selected = false;
    delta.takeChanges[static_cast<size_t>(changeIndex)].after = captureTakeState(original.id);
    ++changeIndex;

    const int64_t replaceEnd = startSample + lengthSamples;
    const int64_t takeEnd = original.start + original.length;
    const int64_t leftLength = std::max<int64_t>(0, startSample - original.start);
    const int64_t rightLength = std::max<int64_t>(0, takeEnd - replaceEnd);

    if (leftLength > 0) {
      const int leftSlot = freeTakeSlot();
      if (leftSlot < 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int leftId = nextTakeId_++;
      Take& left = takes_[static_cast<size_t>(leftSlot)];
      left = original;
      left.id = leftId;
      left.length = leftLength;
      left.sourceLength = sourceOffsetFor(original, leftLength);
      left.fadeOut = std::max(left.fadeOut, autoFadeForLength(left.length));
      left.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {leftId, {}, captureTakeState(leftId)};
      ++changeIndex;
    }

    if (rightLength > 0) {
      const int64_t rightSourceOffset = sourceOffsetFor(original, replaceEnd - original.start);
      const int rightSlot = freeTakeSlot();
      if (rightSlot < 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int rightId = nextTakeId_++;
      Take& right = takes_[static_cast<size_t>(rightSlot)];
      right = original;
      right.id = rightId;
      right.start = replaceEnd;
      right.length = rightLength;
      right.sourceStart = original.sourceStart + rightSourceOffset;
      right.sourceLength = original.sourceLength - rightSourceOffset;
      right.fadeIn = std::max(right.fadeIn, autoFadeForLength(right.length));
      right.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {rightId, {}, captureTakeState(rightId)};
      ++changeIndex;
    }
  }

  const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), rendered.left.begin(), rendered.left.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), rendered.right.begin(), rendered.right.end());
  Source& source = sources_[static_cast<size_t>(sourceSlot)];
  source.active = true;
  source.id = nextSourceId_++;
  source.startFrame = sourceStartFrame;
  source.lengthFrames = lengthSamples;
  delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
  delta.sourceChangeCount = 1;

  const int takeSlot = freeTakeSlot();
  if (takeSlot < 0) {
    source.active = false;
    sourcePoolLeft_.resize(static_cast<size_t>(sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(sourceStartFrame));
    applyDeltaBefore(delta);
    return {ErrorCode::NoFreeTakeSlot};
  }
  const int bouncedTakeId = nextTakeId_++;
  Take& bounced = takes_[static_cast<size_t>(takeSlot)];
  bounced.active = true;
  bounced.id = bouncedTakeId;
  bounced.tapeId = transport_.activeTapeId;
  bounced.track = targetTrack;
  bounced.start = startSample;
  bounced.length = lengthSamples;
  bounced.sourceId = source.id;
  bounced.sourceStart = 0;
  bounced.sourceLength = lengthSamples;
  bounced.fadeIn = autoFadeForLength(lengthSamples);
  bounced.fadeOut = autoFadeForLength(lengthSamples);
  bounced.selected = true;
  delta.takeChanges[static_cast<size_t>(changeIndex)] = {bouncedTakeId, {}, captureTakeState(bouncedTakeId)};
  ++changeIndex;
  delta.takeChangeCount = changeIndex;

  *takeIdOut = bouncedTakeId;
  transport_.selectedTakeId = bouncedTakeId;
  transport_.activeTrack = targetTrack;
  transport_.playheadSample = startSample + lengthSamples;
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::joinSelectedTake(int* takeIdOut) {
  if (takeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  std::vector<Take*> selected;
  for (Take& take : takes_) {
    if (take.active && take.tapeId == transport_.activeTapeId && take.selected) {
      selected.push_back(&take);
    }
  }
  if (selected.size() < 2) {
    return {ErrorCode::JoinNotPossible};
  }
  if (selected.size() > 7) {
    return {ErrorCode::InvalidArgument};
  }

  std::sort(selected.begin(), selected.end(), [](const Take* a, const Take* b) {
    if (a->start != b->start) {
      return a->start < b->start;
    }
    return a->id < b->id;
  });

  const int track = selected[0]->track;
  bool sourceContiguous = true;
  int64_t length = selected[0]->length;
  for (size_t i = 1; i < selected.size(); ++i) {
    if (selected[i]->track != track || selected[i - 1]->start + selected[i - 1]->length != selected[i]->start) {
      return {ErrorCode::JoinNotPossible};
    }
    if (selected[i - 1]->sourceId != selected[i]->sourceId ||
        selected[i - 1]->sourceStart + selected[i - 1]->sourceLength != selected[i]->sourceStart) {
      sourceContiguous = false;
    }
    length += selected[i]->length;
  }

  Take* left = selected[0];
  if (left == nullptr) {
    return {ErrorCode::JoinNotPossible};
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  for (size_t i = 0; i < selected.size(); ++i) {
    delta.takeChanges[i] = {selected[i]->id, captureTakeState(selected[i]->id), {}};
  }
  delta.takeChangeCount = static_cast<int>(selected.size());

  if (sourceContiguous) {
    left->length = length;
    for (size_t i = 1; i < selected.size(); ++i) {
      left->sourceLength += selected[i]->sourceLength;
      selected[i]->active = false;
      selected[i]->selected = false;
    }
    left->fadeOut = selected.back()->fadeOut;
    clearTakeSelection();
    left->selected = true;
    *takeIdOut = left->id;
    transport_.selectedTakeId = left->id;
    transport_.activeTrack = left->track;
    for (size_t i = 0; i < selected.size(); ++i) {
      delta.takeChanges[i].after = captureTakeState(delta.takeChanges[i].id);
    }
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
  for (Take* take : selected) {
    take->active = false;
    take->selected = false;
  }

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
  renderedTake.fadeIn = left->fadeIn;
  renderedTake.fadeOut = selected.back()->fadeOut;
  renderedTake.selected = true;

  *takeIdOut = renderedTakeId;
  transport_.selectedTakeId = renderedTakeId;
  transport_.activeTrack = renderedTake.track;
  for (size_t i = 0; i < selected.size(); ++i) {
    delta.takeChanges[i].after = captureTakeState(delta.takeChanges[i].id);
  }
  delta.takeChanges[selected.size()] = {renderedTakeId, {}, captureTakeState(renderedTakeId)};
  delta.takeChangeCount = static_cast<int>(selected.size() + 1);
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::reverseSelectedTake(int* takeIdOut) {
  if (takeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  std::vector<Take*> selected;
  for (Take& take : takes_) {
    if (take.active && take.tapeId == transport_.activeTapeId && take.selected) {
      selected.push_back(&take);
    }
  }
  if (selected.empty()) {
    Take* take = findTake(transport_.selectedTakeId);
    if (take != nullptr && take->tapeId == transport_.activeTapeId) {
      selected.push_back(take);
    }
  }
  if (selected.empty()) {
    return {ErrorCode::TakeNotFound};
  }

  std::sort(selected.begin(), selected.end(), [](const Take* a, const Take* b) {
    if (a->track != b->track) {
      return a->track < b->track;
    }
    if (a->start != b->start) {
      return a->start < b->start;
    }
    return a->id < b->id;
  });

  const int targetTrack = selected[0]->track;
  for (const Take* take : selected) {
    if (take->track != targetTrack) {
      return {ErrorCode::InvalidArgument};
    }
  }

  if (selected.size() > 1) {
    if (selected.size() * 2 > UndoDelta{}.takeChanges.size()) {
      return {ErrorCode::InvalidArgument};
    }
    const int sourceSlot = freeSourceSlot();
    if (sourceSlot < 0) {
      return {ErrorCode::NoFreeSourceSlot};
    }
    UndoDelta delta;
    delta.beforeTransport = transport_;
    delta.beforeClipboard = clipboard_;
    delta.afterClipboard = clipboard_;

    std::vector<float> renderedLeft;
    std::vector<float> renderedRight;
    std::vector<int64_t> sourceStarts(selected.size(), 0);
    std::vector<Take> originalTakes(selected.size());
    int changeIndex = 0;
    for (size_t i = 0; i < selected.size(); ++i) {
      const Take* take = selected[i];
      originalTakes[i] = *take;
      sourceStarts[i] = static_cast<int64_t>(renderedLeft.size());
      StereoBuffer rendered = renderTrack(take->track, take->start, take->length);
      std::reverse(rendered.left.begin(), rendered.left.end());
      std::reverse(rendered.right.begin(), rendered.right.end());
      renderedLeft.insert(renderedLeft.end(), rendered.left.begin(), rendered.left.end());
      renderedRight.insert(renderedRight.end(), rendered.right.begin(), rendered.right.end());
    }

    for (Take* take : selected) {
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {take->id, captureTakeState(take->id), {}};
      take->active = false;
      take->selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)].after = captureTakeState(delta.takeChanges[static_cast<size_t>(changeIndex)].id);
      ++changeIndex;
    }

    const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
    sourcePoolLeft_.insert(sourcePoolLeft_.end(), renderedLeft.begin(), renderedLeft.end());
    sourcePoolRight_.insert(sourcePoolRight_.end(), renderedRight.begin(), renderedRight.end());
    Source& source = sources_[static_cast<size_t>(sourceSlot)];
    source.active = true;
    source.id = nextSourceId_++;
    source.startFrame = sourceStartFrame;
    source.lengthFrames = static_cast<int64_t>(renderedLeft.size());
    delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
    delta.sourceChangeCount = 1;

    clearTakeSelection();
    int firstReversedId = 0;
    for (size_t i = 0; i < selected.size(); ++i) {
      const Take& original = originalTakes[i];
      const int takeSlot = freeTakeSlot();
      if (takeSlot < 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int reversedId = nextTakeId_++;
      Take& reversed = takes_[static_cast<size_t>(takeSlot)];
      reversed.active = true;
      reversed.id = reversedId;
      reversed.tapeId = transport_.activeTapeId;
      reversed.track = targetTrack;
      reversed.start = original.start;
      reversed.length = original.length;
      reversed.sourceId = source.id;
      reversed.sourceStart = sourceStarts[i];
      reversed.sourceLength = original.length;
      reversed.fadeIn = autoFadeForLength(reversed.length);
      reversed.fadeOut = autoFadeForLength(reversed.length);
      reversed.selected = true;
      if (firstReversedId == 0) {
        firstReversedId = reversedId;
      }
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {reversedId, {}, captureTakeState(reversedId)};
      ++changeIndex;
    }

    delta.takeChangeCount = changeIndex;
    *takeIdOut = firstReversedId;
    transport_.selectedTakeId = firstReversedId;
    transport_.activeTrack = targetTrack;
    delta.afterTransport = transport_;
    pushUndo(delta);
    return {};
  }

  int64_t start = selected[0]->start;
  int64_t end = selected[0]->start + selected[0]->length;
  for (const Take* take : selected) {
    start = std::min(start, take->start);
    end = std::max(end, take->start + take->length);
  }
  const int64_t length = end - start;
  if (length <= 0 || start < 0 || end > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }

  int affectedCount = 0;
  int preservedPieceCount = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start >= end || takeEnd <= start) {
      continue;
    }
    ++affectedCount;
    if (take.start < start) {
      ++preservedPieceCount;
    }
    if (takeEnd > end) {
      ++preservedPieceCount;
    }
  }
  if (affectedCount + preservedPieceCount + 1 > static_cast<int>(UndoDelta{}.takeChanges.size())) {
    return {ErrorCode::InvalidArgument};
  }

  const int sourceSlot = freeSourceSlot();
  if (sourceSlot < 0) {
    return {ErrorCode::NoFreeSourceSlot};
  }
  int freeSlots = 0;
  for (const Take& take : takes_) {
    if (!take.active) {
      ++freeSlots;
    }
  }
  if (freeSlots + affectedCount < preservedPieceCount + 1) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  std::array<Take, 8> affectedTakes{};
  int affectedIndex = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start < end && takeEnd > start) {
      affectedTakes[static_cast<size_t>(affectedIndex++)] = take;
    }
  }

  StereoBuffer rendered = renderTrack(targetTrack, start, length);
  std::reverse(rendered.left.begin(), rendered.left.end());
  std::reverse(rendered.right.begin(), rendered.right.end());

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  clearTakeSelection();

  const auto sourceOffsetFor = [](const Take& t, int64_t tapeOffset) {
    if (t.length <= 0 || tapeOffset <= 0) {
      return int64_t{0};
    }
    return std::max<int64_t>(0,
                             std::min<int64_t>(t.sourceLength,
                                               static_cast<int64_t>(std::llround(static_cast<double>(t.sourceLength) *
                                                                                 static_cast<double>(tapeOffset) /
                                                                                 static_cast<double>(t.length)))));
  };

  int changeIndex = 0;
  for (int i = 0; i < affectedIndex; ++i) {
    const Take& original = affectedTakes[static_cast<size_t>(i)];
    Take* existing = findTake(original.id);
    if (existing == nullptr) {
      return {ErrorCode::TakeNotFound};
    }
    delta.takeChanges[static_cast<size_t>(changeIndex)] = {original.id, captureTakeState(original.id), {}};
    existing->active = false;
    existing->selected = false;
    delta.takeChanges[static_cast<size_t>(changeIndex)].after = captureTakeState(original.id);
    ++changeIndex;

    const int64_t takeEnd = original.start + original.length;
    const int64_t leftLength = std::max<int64_t>(0, start - original.start);
    const int64_t rightLength = std::max<int64_t>(0, takeEnd - end);

    if (leftLength > 0) {
      const int leftSlot = freeTakeSlot();
      if (leftSlot < 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int leftId = nextTakeId_++;
      Take& left = takes_[static_cast<size_t>(leftSlot)];
      left = original;
      left.id = leftId;
      left.length = leftLength;
      left.sourceLength = sourceOffsetFor(original, leftLength);
      left.fadeOut = std::max(left.fadeOut, autoFadeForLength(left.length));
      left.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {leftId, {}, captureTakeState(leftId)};
      ++changeIndex;
    }

    if (rightLength > 0) {
      const int64_t rightSourceOffset = sourceOffsetFor(original, end - original.start);
      const int rightSlot = freeTakeSlot();
      if (rightSlot < 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int rightId = nextTakeId_++;
      Take& right = takes_[static_cast<size_t>(rightSlot)];
      right = original;
      right.id = rightId;
      right.start = end;
      right.length = rightLength;
      right.sourceStart = original.sourceStart + rightSourceOffset;
      right.sourceLength = original.sourceLength - rightSourceOffset;
      right.fadeIn = std::max(right.fadeIn, autoFadeForLength(right.length));
      right.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {rightId, {}, captureTakeState(rightId)};
      ++changeIndex;
    }
  }

  const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), rendered.left.begin(), rendered.left.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), rendered.right.begin(), rendered.right.end());
  Source& source = sources_[static_cast<size_t>(sourceSlot)];
  source.active = true;
  source.id = nextSourceId_++;
  source.startFrame = sourceStartFrame;
  source.lengthFrames = length;
  delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
  delta.sourceChangeCount = 1;

  const int takeSlot = freeTakeSlot();
  if (takeSlot < 0) {
    applyDeltaBefore(delta);
    return {ErrorCode::NoFreeTakeSlot};
  }
  const int reversedTakeId = nextTakeId_++;
  Take& reversed = takes_[static_cast<size_t>(takeSlot)];
  reversed.active = true;
  reversed.id = reversedTakeId;
  reversed.tapeId = transport_.activeTapeId;
  reversed.track = targetTrack;
  reversed.start = start;
  reversed.length = length;
  reversed.sourceId = source.id;
  reversed.sourceStart = 0;
  reversed.sourceLength = length;
  reversed.fadeIn = autoFadeForLength(length);
  reversed.fadeOut = autoFadeForLength(length);
  reversed.selected = true;

  delta.takeChanges[static_cast<size_t>(changeIndex)] = {reversedTakeId, {}, captureTakeState(reversedTakeId)};
  ++changeIndex;
  delta.takeChangeCount = changeIndex;

  *takeIdOut = reversedTakeId;
  transport_.selectedTakeId = reversedTakeId;
  transport_.activeTrack = targetTrack;
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::applyGainToSelectedTake(float gain, int* takeIdOut) {
  if (takeIdOut == nullptr || !std::isfinite(gain) || gain < 0.0f) {
    return {ErrorCode::InvalidArgument};
  }

  std::vector<Take*> selected;
  for (Take& take : takes_) {
    if (take.active && take.tapeId == transport_.activeTapeId && take.selected) {
      selected.push_back(&take);
    }
  }
  if (selected.empty()) {
    Take* take = findTake(transport_.selectedTakeId);
    if (take != nullptr && take->tapeId == transport_.activeTapeId) {
      selected.push_back(take);
    }
  }
  if (selected.empty()) {
    return {ErrorCode::TakeNotFound};
  }

  std::sort(selected.begin(), selected.end(), [](const Take* a, const Take* b) {
    if (a->track != b->track) {
      return a->track < b->track;
    }
    if (a->start != b->start) {
      return a->start < b->start;
    }
    return a->id < b->id;
  });

  const int targetTrack = selected[0]->track;
  int64_t start = selected[0]->start;
  int64_t end = selected[0]->start + selected[0]->length;
  for (const Take* take : selected) {
    if (take->track != targetTrack) {
      return {ErrorCode::InvalidArgument};
    }
    start = std::min(start, take->start);
    end = std::max(end, take->start + take->length);
  }

  const int64_t length = end - start;
  if (length <= 0 || start < 0 || end > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }

  int affectedCount = 0;
  int preservedPieceCount = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start >= end || takeEnd <= start) {
      continue;
    }
    ++affectedCount;
    if (take.start < start) {
      ++preservedPieceCount;
    }
    if (takeEnd > end) {
      ++preservedPieceCount;
    }
  }
  if (affectedCount + preservedPieceCount + 1 > static_cast<int>(UndoDelta{}.takeChanges.size())) {
    return {ErrorCode::InvalidArgument};
  }

  const int sourceSlot = freeSourceSlot();
  if (sourceSlot < 0) {
    return {ErrorCode::NoFreeSourceSlot};
  }
  int freeSlots = 0;
  for (const Take& take : takes_) {
    if (!take.active) {
      ++freeSlots;
    }
  }
  if (freeSlots + affectedCount < preservedPieceCount + 1) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  std::vector<Take> affectedTakes;
  affectedTakes.reserve(static_cast<size_t>(affectedCount));
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start < end && takeEnd > start) {
      affectedTakes.push_back(take);
    }
  }

  StereoBuffer rendered = renderTrack(targetTrack, start, length);
  for (float& sample : rendered.left) {
    sample *= gain;
  }
  for (float& sample : rendered.right) {
    sample *= gain;
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  clearTakeSelection();

  const auto sourceOffsetFor = [](const Take& t, int64_t tapeOffset) {
    if (t.length <= 0 || tapeOffset <= 0) {
      return int64_t{0};
    }
    return std::max<int64_t>(0,
                             std::min<int64_t>(t.sourceLength,
                                               static_cast<int64_t>(std::llround(static_cast<double>(t.sourceLength) *
                                                                                 static_cast<double>(tapeOffset) /
                                                                                 static_cast<double>(t.length)))));
  };

  int changeIndex = 0;
  for (const Take& original : affectedTakes) {
    Take* existing = findTake(original.id);
    if (existing == nullptr) {
      return {ErrorCode::TakeNotFound};
    }
    delta.takeChanges[static_cast<size_t>(changeIndex)] = {original.id, captureTakeState(original.id), {}};
    existing->active = false;
    existing->selected = false;
    delta.takeChanges[static_cast<size_t>(changeIndex)].after = captureTakeState(original.id);
    ++changeIndex;

    const int64_t takeEnd = original.start + original.length;
    const int64_t leftLength = std::max<int64_t>(0, start - original.start);
    const int64_t rightLength = std::max<int64_t>(0, takeEnd - end);

    if (leftLength > 0) {
      const int leftSlot = freeTakeSlot();
      if (leftSlot < 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int leftId = nextTakeId_++;
      Take& left = takes_[static_cast<size_t>(leftSlot)];
      left = original;
      left.id = leftId;
      left.length = leftLength;
      left.sourceLength = sourceOffsetFor(original, leftLength);
      left.fadeOut = std::max(left.fadeOut, autoFadeForLength(left.length));
      left.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {leftId, {}, captureTakeState(leftId)};
      ++changeIndex;
    }

    if (rightLength > 0) {
      const int64_t rightSourceOffset = sourceOffsetFor(original, end - original.start);
      const int rightSlot = freeTakeSlot();
      if (rightSlot < 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int rightId = nextTakeId_++;
      Take& right = takes_[static_cast<size_t>(rightSlot)];
      right = original;
      right.id = rightId;
      right.start = end;
      right.length = rightLength;
      right.sourceStart = original.sourceStart + rightSourceOffset;
      right.sourceLength = original.sourceLength - rightSourceOffset;
      right.fadeIn = std::max(right.fadeIn, autoFadeForLength(right.length));
      right.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {rightId, {}, captureTakeState(rightId)};
      ++changeIndex;
    }
  }

  const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), rendered.left.begin(), rendered.left.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), rendered.right.begin(), rendered.right.end());
  Source& source = sources_[static_cast<size_t>(sourceSlot)];
  source.active = true;
  source.id = nextSourceId_++;
  source.startFrame = sourceStartFrame;
  source.lengthFrames = length;
  delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
  delta.sourceChangeCount = 1;

  const int takeSlot = freeTakeSlot();
  if (takeSlot < 0) {
    applyDeltaBefore(delta);
    return {ErrorCode::NoFreeTakeSlot};
  }
  const int gainedTakeId = nextTakeId_++;
  Take& gained = takes_[static_cast<size_t>(takeSlot)];
  gained.active = true;
  gained.id = gainedTakeId;
  gained.tapeId = transport_.activeTapeId;
  gained.track = targetTrack;
  gained.start = start;
  gained.length = length;
  gained.sourceId = source.id;
  gained.sourceStart = 0;
  gained.sourceLength = length;
  gained.fadeIn = autoFadeForLength(length);
  gained.fadeOut = autoFadeForLength(length);
  gained.selected = true;

  delta.takeChanges[static_cast<size_t>(changeIndex)] = {gainedTakeId, {}, captureTakeState(gainedTakeId)};
  ++changeIndex;
  delta.takeChangeCount = changeIndex;

  *takeIdOut = gainedTakeId;
  transport_.selectedTakeId = gainedTakeId;
  transport_.activeTrack = targetTrack;
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::normalizeSelectedTake(float targetPeak, int* takeIdOut, float* appliedGainOut, float* peakOut) {
  if (takeIdOut == nullptr || !std::isfinite(targetPeak) || targetPeak <= 0.0f) {
    return {ErrorCode::InvalidArgument};
  }

  std::vector<const Take*> selected;
  for (const Take& take : takes_) {
    if (take.active && take.tapeId == transport_.activeTapeId && take.selected) {
      selected.push_back(&take);
    }
  }
  if (selected.empty()) {
    const Take* take = findTake(transport_.selectedTakeId);
    if (take != nullptr && take->tapeId == transport_.activeTapeId) {
      selected.push_back(take);
    }
  }
  if (selected.empty()) {
    return {ErrorCode::TakeNotFound};
  }

  const int targetTrack = selected[0]->track;
  int64_t start = selected[0]->start;
  int64_t end = selected[0]->start + selected[0]->length;
  for (const Take* take : selected) {
    if (take->track != targetTrack) {
      return {ErrorCode::InvalidArgument};
    }
    start = std::min(start, take->start);
    end = std::max(end, take->start + take->length);
  }

  const int64_t length = end - start;
  if (length <= 0 || start < 0 || end > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }

  const StereoBuffer rendered = renderTrack(targetTrack, start, length);
  float peak = 0.0f;
  for (size_t i = 0; i < rendered.left.size(); ++i) {
    peak = std::max(peak, std::abs(rendered.left[i]));
    peak = std::max(peak, std::abs(rendered.right[i]));
  }
  if (peak <= 0.0f) {
    return {ErrorCode::InvalidState};
  }

  const float gain = targetPeak / peak;
  const Result result = applyGainToSelectedTake(gain, takeIdOut);
  if (result.ok()) {
    if (appliedGainOut != nullptr) {
      *appliedGainOut = gain;
    }
    if (peakOut != nullptr) {
      *peakOut = peak;
    }
  }
  return result;
}

Result Engine::beginSlideGesture() {
  slideGestureActive_ = true;
  slideGestureUndoIndex_ = -1;
  return {};
}

Result Engine::slideSelection(int64_t deltaSamples) {
  std::vector<Take*> selected;
  for (Take& take : takes_) {
    if (take.active && take.tapeId == transport_.activeTapeId && take.selected) {
      selected.push_back(&take);
    }
  }
  if (selected.empty()) {
    return {ErrorCode::TakeNotFound};
  }
  if (selected.size() > 8) {
    return {ErrorCode::InvalidArgument};
  }

  int64_t minDelta = std::numeric_limits<int64_t>::min();
  int64_t maxDelta = std::numeric_limits<int64_t>::max();
  for (const Take* take : selected) {
    int64_t takeMinDelta = -take->start;
    int64_t takeMaxDelta = tapeLengthSamples_ - (take->start + take->length);
    for (const Take& blocker : takes_) {
      if (!blocker.active || blocker.tapeId != transport_.activeTapeId || blocker.track != take->track || blocker.selected ||
          blocker.id == take->id) {
        continue;
      }
      const int64_t blockerEnd = blocker.start + blocker.length;
      if (blockerEnd <= take->start) {
        takeMinDelta = std::max(takeMinDelta, blockerEnd - take->start);
      } else if (blocker.start >= take->start + take->length) {
        takeMaxDelta = std::min(takeMaxDelta, blocker.start - (take->start + take->length));
      }
    }
    minDelta = std::max(minDelta, takeMinDelta);
    maxDelta = std::min(maxDelta, takeMaxDelta);
  }

  const int64_t clampedDelta = std::max(minDelta, std::min(maxDelta, deltaSamples));
  if (clampedDelta == 0) {
    return {};
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  for (size_t i = 0; i < selected.size(); ++i) {
    delta.takeChanges[i] = {selected[i]->id, captureTakeState(selected[i]->id), {}};
  }
  delta.takeChangeCount = static_cast<int>(selected.size());

  for (Take* take : selected) {
    take->start += clampedDelta;
  }
  for (size_t i = 0; i < selected.size(); ++i) {
    delta.takeChanges[i].after = captureTakeState(delta.takeChanges[i].id);
  }
  delta.afterTransport = transport_;

  if (slideGestureActive_ && slideGestureUndoIndex_ >= 0 && slideGestureUndoIndex_ < undoDepth_ &&
      canMergeSlideDelta(undoStack_[static_cast<size_t>(slideGestureUndoIndex_)], delta)) {
    UndoDelta& previous = undoStack_[static_cast<size_t>(slideGestureUndoIndex_)];
    for (int i = 0; i < delta.takeChangeCount; ++i) {
      previous.takeChanges[static_cast<size_t>(i)].after = delta.takeChanges[static_cast<size_t>(i)].after;
    }
    previous.afterTransport = delta.afterTransport;
    previous.afterClipboard = delta.afterClipboard;
    clearRedo();
    return {};
  }

  pushUndo(delta);
  if (slideGestureActive_) {
    slideGestureUndoIndex_ = undoDepth_ - 1;
  }
  return {};
}

Result Engine::endSlideGesture() {
  slideGestureActive_ = false;
  slideGestureUndoIndex_ = -1;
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
  const float fadeGain = fadeGainForOffset(offsetOnTape, take->length, take->fadeIn, take->fadeOut);
  const float left = (left0 + static_cast<float>((left1 - left0) * frac)) * fadeGain;
  const float right = (right0 + static_cast<float>((right1 - right0) * frac)) * fadeGain;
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

std::array<float, kChannels> Engine::readAtInterpolated(int track, double timelineSample) const {
  if (track < 0 || track >= kTracks || !std::isfinite(timelineSample) || timelineSample < 0.0) {
    return {0.0f, 0.0f};
  }

  const Take* take = nullptr;
  for (const Take& candidate : takes_) {
    if (!candidate.active || candidate.tapeId != transport_.activeTapeId || candidate.track != track) {
      continue;
    }
    const double start = static_cast<double>(candidate.start);
    const double end = static_cast<double>(candidate.start + candidate.length);
    if (timelineSample >= start && timelineSample < end) {
      take = &candidate;
      break;
    }
  }
  if (take == nullptr) {
    return {0.0f, 0.0f};
  }

  const Source* source = findSource(take->sourceId);
  if (source == nullptr) {
    return {0.0f, 0.0f};
  }

  const double offsetOnTape = timelineSample - static_cast<double>(take->start);
  const double sourceRatio = static_cast<double>(take->sourceLength) / static_cast<double>(take->length);
  const double sourcePosition = static_cast<double>(take->sourceStart) + offsetOnTape * sourceRatio;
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
  const int64_t fadeOffset = static_cast<int64_t>(std::floor(offsetOnTape));
  const float fadeGain = fadeGainForOffset(fadeOffset, take->length, take->fadeIn, take->fadeOut);
  const float left = (left0 + static_cast<float>((left1 - left0) * frac)) * fadeGain;
  const float right = (right0 + static_cast<float>((right1 - right0) * frac)) * fadeGain;
  return applyPan(left * take->gain, right * take->gain, take->pan);
}

std::array<float, kChannels> Engine::readMixAt(double timelineSample) const {
  return readMixAtFromTracks(timelineSample, 0x0f);
}

std::array<float, kChannels> Engine::readMixAtFromTracks(double timelineSample, uint8_t sourceTrackMask) const {
  if (!std::isfinite(timelineSample) || timelineSample < 0.0) {
    return {0.0f, 0.0f};
  }

  std::array<float, kChannels> output{0.0f, 0.0f};
  for (int track = 0; track < kTracks; ++track) {
    if ((sourceTrackMask & static_cast<uint8_t>(1u << track)) == 0) {
      continue;
    }
    const TrackMixer& mix = mixer_[track];
    if (mix.mute) {
      continue;
    }

    const auto sample = readAtInterpolated(track, timelineSample);
    const auto panned = applyPan(sample[0] * mix.level, sample[1] * mix.level, mix.pan);
    output[0] += panned[0];
    output[1] += panned[1];
  }
  return output;
}

std::array<float, kWaveformBins> Engine::waveformForTake(const Take& take) const {
  const Source* source = findSource(take.sourceId);
  if (source == nullptr) {
    return {};
  }
  return waveformForSourceRange(source->startFrame + take.sourceStart, take.sourceLength);
}

std::array<float, kWaveformBins> Engine::waveformForSourceRange(int64_t sourceStartFrame, int64_t frames) const {
  std::array<float, kWaveformBins> peaks{};
  if (frames <= 0 || sourceStartFrame < 0 || sourceStartFrame >= static_cast<int64_t>(sourcePoolLeft_.size())) {
    return peaks;
  }

  const int64_t availableFrames =
      std::min<int64_t>(frames, static_cast<int64_t>(sourcePoolLeft_.size()) - sourceStartFrame);
  if (availableFrames <= 0) {
    return peaks;
  }

  for (int bin = 0; bin < kWaveformBins; ++bin) {
    const int64_t binStart = (availableFrames * bin) / kWaveformBins;
    int64_t binEnd = (availableFrames * (bin + 1)) / kWaveformBins;
    if (binEnd <= binStart) {
      binEnd = std::min<int64_t>(availableFrames, binStart + 1);
    }
    const int64_t span = std::max<int64_t>(1, binEnd - binStart);
    const int64_t stride = std::max<int64_t>(1, span / 24);
    float peak = 0.0f;
    for (int64_t offset = binStart; offset < binEnd; offset += stride) {
      const size_t frame = static_cast<size_t>(sourceStartFrame + offset);
      const float left = frame < sourcePoolLeft_.size() ? std::abs(sourcePoolLeft_[frame]) : 0.0f;
      const float right = frame < sourcePoolRight_.size() ? std::abs(sourcePoolRight_[frame]) : left;
      peak = std::max(peak, std::max(left, right));
    }
    peaks[static_cast<size_t>(bin)] = std::min(1.0f, peak);
  }
  return peaks;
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

StereoBuffer Engine::renderMachineMix(char machineId, int64_t lengthSamples) const {
  StereoBuffer output;
  const DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || lengthSamples <= 0) {
    return output;
  }

  output.left.resize(static_cast<size_t>(lengthSamples), 0.0f);
  output.right.resize(static_cast<size_t>(lengthSamples), 0.0f);

  uint8_t mask = 0;
  for (int track : machine->tracks) {
    if (track >= 0 && track < kTracks) {
      mask |= static_cast<uint8_t>(1u << track);
    }
  }

  for (int64_t i = 0; i < lengthSamples; ++i) {
    const double rawPosition = static_cast<double>(machine->playheadSample) +
                               static_cast<double>(i) * machine->speed * static_cast<double>(machine->direction);
    const double position = wrapOrClampMachinePlayhead(*machine, rawPosition);
    const auto sample = readMixAtFromTracks(position, mask);
    output.left[static_cast<size_t>(i)] = sample[0];
    output.right[static_cast<size_t>(i)] = sample[1];
  }

  return output;
}

StereoBuffer Engine::renderDualMix(int64_t lengthSamples) const {
  StereoBuffer output;
  if (lengthSamples <= 0) {
    return output;
  }

  output.left.resize(static_cast<size_t>(lengthSamples), 0.0f);
  output.right.resize(static_cast<size_t>(lengthSamples), 0.0f);
  for (const char machineId : {'A', 'B'}) {
    const StereoBuffer machine = renderMachineMix(machineId, lengthSamples);
    for (int64_t i = 0; i < lengthSamples; ++i) {
      output.left[static_cast<size_t>(i)] += machine.left[static_cast<size_t>(i)];
      output.right[static_cast<size_t>(i)] += machine.right[static_cast<size_t>(i)];
    }
  }
  return output;
}

Result Engine::waveformForTakeView(int takeId,
                                   int64_t viewStartSample,
                                   int64_t viewLengthSamples,
                                   int binCount,
                                   std::vector<float>* peaksOut) const {
  if (takeId <= 0 || viewStartSample < 0 || viewLengthSamples <= 0 || binCount <= 0 || binCount > 2048 ||
      peaksOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  const Take* take = findTake(takeId);
  if (take == nullptr || !take->active || take->tapeId != transport_.activeTapeId) {
    return {ErrorCode::TakeNotFound};
  }
  const Source* source = findSource(take->sourceId);
  if (source == nullptr) {
    return {ErrorCode::SourceNotFound};
  }

  peaksOut->assign(static_cast<size_t>(binCount), 0.0f);
  const int64_t viewEndSample = viewStartSample + viewLengthSamples;
  const int64_t takeEnd = take->start + take->length;
  if (viewEndSample <= take->start || viewStartSample >= takeEnd) {
    return {};
  }

  const auto sourceOffsetFor = [](const Take& t, int64_t tapeOffset) {
    if (t.length <= 0 || tapeOffset <= 0) {
      return int64_t{0};
    }
    return std::max<int64_t>(0,
                             std::min<int64_t>(t.sourceLength,
                                               static_cast<int64_t>(std::llround(static_cast<double>(t.sourceLength) *
                                                                                 static_cast<double>(tapeOffset) /
                                                                                 static_cast<double>(t.length)))));
  };

  for (int bin = 0; bin < binCount; ++bin) {
    const int64_t binStart = viewStartSample + (viewLengthSamples * bin) / binCount;
    const int64_t rawBinEnd = viewStartSample + (viewLengthSamples * (bin + 1)) / binCount;
    const int64_t binEnd = rawBinEnd > binStart ? rawBinEnd : binStart + 1;
    const int64_t overlapStart = std::max<int64_t>(binStart, take->start);
    const int64_t overlapEnd = std::min<int64_t>(binEnd, takeEnd);
    if (overlapEnd <= overlapStart) {
      continue;
    }

    const int64_t sourceStartOffset = sourceOffsetFor(*take, overlapStart - take->start);
    const int64_t sourceEndOffset = std::max<int64_t>(sourceStartOffset + 1, sourceOffsetFor(*take, overlapEnd - take->start));
    const int64_t sourceStartFrame = source->startFrame + take->sourceStart + sourceStartOffset;
    const int64_t sourceEndFrame =
        std::min<int64_t>(source->startFrame + take->sourceStart + take->sourceLength,
                          source->startFrame + take->sourceStart + sourceEndOffset);
    const int64_t span = std::max<int64_t>(1, sourceEndFrame - sourceStartFrame);
    const int64_t stride = std::max<int64_t>(1, span / 32);

    float peak = 0.0f;
    for (int64_t frame = sourceStartFrame; frame < sourceEndFrame; frame += stride) {
      if (frame < 0 || frame >= static_cast<int64_t>(sourcePoolLeft_.size())) {
        continue;
      }
      const size_t index = static_cast<size_t>(frame);
      const float left = std::abs(sourcePoolLeft_[index]);
      const float right = index < sourcePoolRight_.size() ? std::abs(sourcePoolRight_[index]) : left;
      peak = std::max(peak, std::max(left, right));
    }
    (*peaksOut)[static_cast<size_t>(bin)] = std::min(1.0f, peak);
  }

  return {};
}

int64_t Engine::contentEndSample() const {
  return activeTapeContentEnd();
}

Snapshot Engine::snapshot() const {
  Snapshot snap;
  snap.transport = transport_;
  snap.dualTape = dualTape_;
  snap.transfer = transfer_;
  snap.mixer = mixer_;
  snap.grid = grids_[static_cast<size_t>(transport_.activeTapeId)];
  snap.canUndo = undoDepth_ > 0;
  snap.canRedo = redoDepth_ > 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId) {
      continue;
    }
    TakeSnapshot item{take.id,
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
                      take.fadeOut,
                      take.selected};
    if (!recording_.active) {
      item.waveform = waveformForTake(take);
    }
    snap.takes.push_back(item);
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
  snap.dualTape = dualTape_;
  snap.transfer = transfer_;
  snap.mixer = mixer_;
  snap.grid = grids_[static_cast<size_t>(transport_.activeTapeId)];
  snap.clipboardValid = clipboard_.valid;
  snap.clipboardLengthSamples = clipboard_.valid ? clipboard_.length : 0;
  snap.canUndo = undoDepth_ > 0;
  snap.canRedo = redoDepth_ > 0;

  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || snap.takeCount >= kMaxTakes) {
      continue;
    }
    TakeSnapshot item{take.id,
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
                      take.fadeOut,
                      take.selected};
    item.waveform = waveformForTake(take);
    snap.takes[static_cast<size_t>(snap.takeCount)] = item;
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

  if (recording_.active && recording_.frames > 0) {
    snap.recordingPreviewValid = true;
    snap.recordingPreviewTrack = recording_.track;
    const DualMachineState* previewMachine = recording_.machineId != 0 ? findMachine(recording_.machineId) : nullptr;
    const int64_t previewPlayhead = previewMachine != nullptr ? previewMachine->playheadSample : transport_.playheadSample;
    snap.recordingPreviewStartSample = std::min(recording_.startSample, previewPlayhead);
    snap.recordingPreviewLengthSamples =
        std::max<int64_t>(1, std::abs(previewPlayhead - recording_.startSample) + 1);
    snap.recordingPreviewWaveform = waveformForSourceRange(recording_.sourceStartFrame, recording_.frames);
    if (recording_.direction < 0) {
      std::reverse(snap.recordingPreviewWaveform.begin(), snap.recordingPreviewWaveform.end());
    }
    snap.recordingPreviewWaveformBinCount = kWaveformBins;
  }

  return snap;
}

ProjectData Engine::exportProject() const {
  ProjectData project;
  project.formatVersion = kProjectFormatVersion;
  project.sampleRate = sampleRate_;
  project.tapeLengthSamples = tapeLengthSamples_;
  project.transport = transport_;
  project.transport.isPlaying = false;
  project.transport.isRecording = false;
  project.dualTape = dualTape_;
  for (DualMachineState& machine : project.dualTape.machines) {
    machine.isPlaying = false;
  }
  project.mixer = mixer_;
  project.grids = grids_;

  for (const Source& source : sources_) {
    if (!source.active) {
      continue;
    }
    ProjectSourceData item;
    item.id = source.id;
    const auto begin = static_cast<size_t>(source.startFrame);
    const auto end = static_cast<size_t>(source.startFrame + source.lengthFrames);
    item.left.assign(sourcePoolLeft_.begin() + static_cast<std::ptrdiff_t>(begin),
                     sourcePoolLeft_.begin() + static_cast<std::ptrdiff_t>(end));
    item.right.assign(sourcePoolRight_.begin() + static_cast<std::ptrdiff_t>(begin),
                      sourcePoolRight_.begin() + static_cast<std::ptrdiff_t>(end));
    project.sources.push_back(item);
  }

  for (const Take& take : takes_) {
    if (!take.active) {
      continue;
    }
    project.takes.push_back(ProjectTakeData{take.id,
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
                                            take.fadeOut,
                                            take.selected});
  }

  return project;
}

std::vector<uint8_t> Engine::exportProjectBytes() const {
  const ProjectData project = exportProject();
  std::vector<uint8_t> bytes;
  bytes.reserve(128 + project.sources.size() * 32 + project.takes.size() * 64);
  bytes.insert(bytes.end(), kProjectMagic.begin(), kProjectMagic.end());
  writeI32(bytes, project.formatVersion);
  writeI32(bytes, project.sampleRate);
  writeI64(bytes, project.tapeLengthSamples);
  writeTransport(bytes, project.transport);
  for (const TrackMixer& track : project.mixer) {
    writeMixer(bytes, track);
  }
  writeU32(bytes, kGridChunkMagic);
  for (const TapeGrid& grid : project.grids) {
    writeGrid(bytes, grid);
  }
  writeU32(bytes, kDualChunkMagic);
  writeDualTape(bytes, project.dualTape);
  writeU32(bytes, static_cast<uint32_t>(project.sources.size()));
  for (const ProjectSourceData& source : project.sources) {
    writeI32(bytes, source.id);
    writeU64(bytes, static_cast<uint64_t>(source.left.size()));
    for (float sample : source.left) {
      writeFloat(bytes, sample);
    }
    for (float sample : source.right) {
      writeFloat(bytes, sample);
    }
  }
  writeU32(bytes, static_cast<uint32_t>(project.takes.size()));
  for (const ProjectTakeData& take : project.takes) {
    writeI32(bytes, take.id);
    writeI32(bytes, take.tapeId);
    writeI32(bytes, take.track);
    writeI64(bytes, take.startSample);
    writeI64(bytes, take.lengthSamples);
    writeI32(bytes, take.sourceId);
    writeI64(bytes, take.sourceStartSample);
    writeI64(bytes, take.sourceLengthSamples);
    writeFloat(bytes, take.gain);
    writeFloat(bytes, take.pan);
    writeI64(bytes, take.fadeInSamples);
    writeI64(bytes, take.fadeOutSamples);
    writeU8(bytes, take.selected ? 1 : 0);
  }
  return bytes;
}

Result Engine::restoreProject(const ProjectData& project) {
  if (recording_.active) {
    return {ErrorCode::InvalidState};
  }
  if (project.formatVersion <= 0 || project.formatVersion > kProjectFormatVersion || project.sampleRate <= 0 ||
      project.tapeLengthSamples <= 0 ||
      project.sources.size() > static_cast<size_t>(kMaxSources) ||
      project.takes.size() > static_cast<size_t>(kMaxTakes)) {
    return {ErrorCode::InvalidArgument};
  }
  if (project.transport.isRecording || (project.transport.direction != 1 && project.transport.direction != -1) ||
      !std::isfinite(project.transport.desiredSpeed) || !std::isfinite(project.transport.targetSpeed) ||
      !std::isfinite(project.transport.actualSpeed) || project.transport.playheadSample < 0 ||
      project.transport.playheadSample > project.tapeLengthSamples || project.transport.activeTrack < 0 ||
      project.transport.activeTrack >= kTracks || project.transport.activeTapeId < 0 ||
      project.transport.activeTapeId >= kMaxTapes) {
    return {ErrorCode::InvalidArgument};
  }
  if (project.transport.loopEnabled &&
      (project.transport.loopStartSample < 0 || project.transport.loopEndSample <= project.transport.loopStartSample ||
       project.transport.loopEndSample > project.tapeLengthSamples)) {
    return {ErrorCode::InvalidArgument};
  }
  if (!validDualTapeState(project.dualTape)) {
    return {ErrorCode::InvalidArgument};
  }

  for (const TrackMixer& track : project.mixer) {
    if (!std::isfinite(track.level) || !std::isfinite(track.pan) || track.pan < -1.0f || track.pan > 1.0f) {
      return {ErrorCode::InvalidArgument};
    }
  }
  for (const TapeGrid& grid : project.grids) {
    if (!validGrid(grid)) {
      return {ErrorCode::InvalidArgument};
    }
  }

  int maxSourceId = 0;
  for (size_t i = 0; i < project.sources.size(); ++i) {
    const ProjectSourceData& source = project.sources[i];
    if (source.id <= 0 || source.left.empty() || source.left.size() != source.right.size()) {
      return {ErrorCode::InvalidArgument};
    }
    for (size_t j = i + 1; j < project.sources.size(); ++j) {
      if (project.sources[j].id == source.id) {
        return {ErrorCode::InvalidArgument};
      }
    }
    maxSourceId = std::max(maxSourceId, source.id);
  }

  int maxTakeId = 0;
  bool selectedTakeFound = project.transport.selectedTakeId == 0;
  for (size_t i = 0; i < project.takes.size(); ++i) {
    const ProjectTakeData& take = project.takes[i];
    if (take.id <= 0 || take.tapeId < 0 || take.tapeId >= kMaxTapes || take.track < 0 || take.track >= kTracks ||
        take.startSample < 0 || take.lengthSamples <= 0 || take.startSample > project.tapeLengthSamples - take.lengthSamples ||
        take.sourceStartSample < 0 || take.sourceLengthSamples <= 0 || take.fadeInSamples < 0 ||
        take.fadeOutSamples < 0 || !std::isfinite(take.gain) || !std::isfinite(take.pan) || take.pan < -1.0f ||
        take.pan > 1.0f) {
      return {ErrorCode::InvalidArgument};
    }
    const ProjectSourceData* source = nullptr;
    for (const ProjectSourceData& candidate : project.sources) {
      if (candidate.id == take.sourceId) {
        source = &candidate;
        break;
      }
    }
    if (source == nullptr) {
      return {ErrorCode::SourceNotFound};
    }
    const auto sourceLength = static_cast<int64_t>(source->left.size());
    if (take.sourceStartSample > sourceLength - take.sourceLengthSamples) {
      return {ErrorCode::SourceRangeInvalid};
    }
    for (size_t j = i + 1; j < project.takes.size(); ++j) {
      const ProjectTakeData& other = project.takes[j];
      if (other.id == take.id) {
        return {ErrorCode::InvalidArgument};
      }
      if (other.tapeId == take.tapeId && other.track == take.track) {
        const int64_t takeEnd = take.startSample + take.lengthSamples;
        const int64_t otherEnd = other.startSample + other.lengthSamples;
        if (take.startSample < otherEnd && other.startSample < takeEnd) {
          return {ErrorCode::OverlapDetected};
        }
      }
    }
    if (take.id == project.transport.selectedTakeId) {
      selectedTakeFound = true;
    }
    maxTakeId = std::max(maxTakeId, take.id);
  }
  if (!selectedTakeFound) {
    return {ErrorCode::TakeNotFound};
  }

  sampleRate_ = project.sampleRate;
  tapeLengthSamples_ = project.tapeLengthSamples;
  transport_ = project.transport;
  transport_.isPlaying = false;
  transport_.isRecording = false;
  dualTape_ = project.dualTape;
  syncDualMachineDirections();
  for (DualMachineState& machine : dualTape_.machines) {
    machine.isPlaying = false;
  }
  dualPlaybackPosition_[0] = static_cast<double>(dualTape_.machines[0].playheadSample);
  dualPlaybackPosition_[1] = static_cast<double>(dualTape_.machines[1].playheadSample);
  mixer_ = project.mixer;
  grids_ = project.grids;
  recording_ = {};
  clipboard_ = {};
  sources_ = {};
  takes_ = {};
  sourcePoolLeft_.clear();
  sourcePoolRight_.clear();
  undoStack_ = {};
  undoDepth_ = 0;
  redoStack_ = {};
  redoDepth_ = 0;
  slideGestureActive_ = false;
  slideGestureUndoIndex_ = -1;

  for (size_t i = 0; i < project.sources.size(); ++i) {
    const ProjectSourceData& sourceData = project.sources[i];
    Source& source = sources_[i];
    source.active = true;
    source.id = sourceData.id;
    source.startFrame = static_cast<int64_t>(sourcePoolLeft_.size());
    source.lengthFrames = static_cast<int64_t>(sourceData.left.size());
    sourcePoolLeft_.insert(sourcePoolLeft_.end(), sourceData.left.begin(), sourceData.left.end());
    sourcePoolRight_.insert(sourcePoolRight_.end(), sourceData.right.begin(), sourceData.right.end());
  }

  for (size_t i = 0; i < project.takes.size(); ++i) {
    const ProjectTakeData& takeData = project.takes[i];
    Take& take = takes_[i];
    take.active = true;
    take.id = takeData.id;
    take.tapeId = takeData.tapeId;
    take.track = takeData.track;
    take.start = takeData.startSample;
    take.length = takeData.lengthSamples;
    take.sourceId = takeData.sourceId;
    take.sourceStart = takeData.sourceStartSample;
    take.sourceLength = takeData.sourceLengthSamples;
    take.gain = takeData.gain;
    take.pan = takeData.pan;
    take.fadeIn = takeData.fadeInSamples;
    take.fadeOut = takeData.fadeOutSamples;
    take.selected = takeData.selected;
  }

  nextSourceId_ = maxSourceId + 1;
  nextTakeId_ = maxTakeId + 1;
  syncPlaybackPositionToTransport();
  return {};
}

Result Engine::restoreProjectBytes(const std::vector<uint8_t>& bytes) {
  ByteReader reader{bytes};
  for (uint8_t expected : kProjectMagic) {
    uint8_t actual = 0;
    if (!reader.readU8(&actual) || actual != expected) {
      return {ErrorCode::InvalidArgument};
    }
  }

  ProjectData project;
  int32_t formatVersion = 0;
  int32_t sampleRate = 0;
  if (!reader.readI32(&formatVersion) || !reader.readI32(&sampleRate) || !reader.readI64(&project.tapeLengthSamples)) {
    return {ErrorCode::InvalidArgument};
  }
  project.formatVersion = formatVersion;
  project.sampleRate = sampleRate;
  if (!readTransport(reader, &project.transport)) {
    return {ErrorCode::InvalidArgument};
  }
  for (TrackMixer& track : project.mixer) {
    if (!readMixer(reader, &track)) {
      return {ErrorCode::InvalidArgument};
    }
  }
  for (TapeGrid& grid : project.grids) {
    grid = {};
  }
  if (reader.offset != reader.bytes.size()) {
    const size_t beforeGrids = reader.offset;
    uint32_t chunkMagic = 0;
    if (!reader.readU32(&chunkMagic) || chunkMagic != kGridChunkMagic) {
      reader.offset = beforeGrids;
      project.grids = {};
    } else {
      bool gridsRead = true;
      for (TapeGrid& grid : project.grids) {
        if (!readGrid(reader, &grid)) {
          gridsRead = false;
          break;
        }
      }
      if (!gridsRead) {
        return {ErrorCode::InvalidArgument};
      }
    }
  }

  if (reader.offset != reader.bytes.size()) {
    const size_t beforeDual = reader.offset;
    uint32_t chunkMagic = 0;
    if (!reader.readU32(&chunkMagic) || chunkMagic != kDualChunkMagic) {
      reader.offset = beforeDual;
    } else if (!readDualTape(reader, project.formatVersion, &project.dualTape)) {
      return {ErrorCode::InvalidArgument};
    }
  }

  uint32_t sourceCount = 0;
  if (!reader.readU32(&sourceCount) || sourceCount > static_cast<uint32_t>(kMaxSources)) {
    return {ErrorCode::InvalidArgument};
  }
  project.sources.reserve(sourceCount);
  for (uint32_t i = 0; i < sourceCount; ++i) {
    ProjectSourceData source;
    int32_t sourceId = 0;
    uint64_t frameCount = 0;
    if (!reader.readI32(&sourceId) || !reader.readU64(&frameCount) ||
        frameCount > static_cast<uint64_t>(reader.bytes.size() / (sizeof(float) * 2))) {
      return {ErrorCode::InvalidArgument};
    }
    source.id = sourceId;
    source.left.resize(static_cast<size_t>(frameCount));
    source.right.resize(static_cast<size_t>(frameCount));
    for (float& sample : source.left) {
      if (!reader.readFloat(&sample)) {
        return {ErrorCode::InvalidArgument};
      }
    }
    for (float& sample : source.right) {
      if (!reader.readFloat(&sample)) {
        return {ErrorCode::InvalidArgument};
      }
    }
    project.sources.push_back(std::move(source));
  }

  uint32_t takeCount = 0;
  if (!reader.readU32(&takeCount) || takeCount > static_cast<uint32_t>(kMaxTakes)) {
    return {ErrorCode::InvalidArgument};
  }
  project.takes.reserve(takeCount);
  for (uint32_t i = 0; i < takeCount; ++i) {
    ProjectTakeData take;
    int32_t id = 0;
    int32_t tapeId = 0;
    int32_t track = 0;
    int32_t sourceId = 0;
    uint8_t selected = 0;
    if (!reader.readI32(&id) || !reader.readI32(&tapeId) || !reader.readI32(&track) ||
        !reader.readI64(&take.startSample) || !reader.readI64(&take.lengthSamples) ||
        !reader.readI32(&sourceId) || !reader.readI64(&take.sourceStartSample) ||
        !reader.readI64(&take.sourceLengthSamples) || !reader.readFloat(&take.gain) ||
        !reader.readFloat(&take.pan) || !reader.readI64(&take.fadeInSamples) ||
        !reader.readI64(&take.fadeOutSamples) || !reader.readU8(&selected)) {
      return {ErrorCode::InvalidArgument};
    }
    take.id = id;
    take.tapeId = tapeId;
    take.track = track;
    take.sourceId = sourceId;
    take.selected = selected != 0;
    project.takes.push_back(take);
  }

  if (reader.offset != reader.bytes.size()) {
    return {ErrorCode::InvalidArgument};
  }
  return restoreProject(project);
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

const DualMachineState* Engine::findMachine(char machineId) const {
  const char id = static_cast<char>(std::toupper(static_cast<unsigned char>(machineId)));
  for (const DualMachineState& machine : dualTape_.machines) {
    if (machine.id == id) {
      return &machine;
    }
  }
  return nullptr;
}

DualMachineState* Engine::findMachine(char machineId) {
  const char id = static_cast<char>(std::toupper(static_cast<unsigned char>(machineId)));
  for (DualMachineState& machine : dualTape_.machines) {
    if (machine.id == id) {
      return &machine;
    }
  }
  return nullptr;
}

const DualMachineState* Engine::activeEditMachine() const {
  if (!dualTape_.enabled) {
    return nullptr;
  }
  const DualMachineState* machine = findMachine(dualTape_.activeMachineId);
  return machine != nullptr ? machine : findMachine(transport_.activeTrack < 2 ? 'A' : 'B');
}

DualMachineState* Engine::activeEditMachine() {
  if (!dualTape_.enabled) {
    return nullptr;
  }
  DualMachineState* machine = findMachine(dualTape_.activeMachineId);
  return machine != nullptr ? machine : findMachine(transport_.activeTrack < 2 ? 'A' : 'B');
}

int64_t Engine::loopEditDefaultStartSample(char machineId) const {
  if (machineId == 'A' || machineId == 'B') {
    const DualMachineState* machine = findMachine(machineId);
    if (machine != nullptr) {
      return std::max<int64_t>(0, std::min<int64_t>(machine->playheadSample, tapeLengthSamples_ - 1));
    }
  }
  return std::max<int64_t>(0, std::min<int64_t>(editPlayheadSample(), tapeLengthSamples_ - 1));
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

int64_t Engine::editPlayheadSample() const {
  const DualMachineState* machine = activeEditMachine();
  return machine != nullptr ? machine->playheadSample : transport_.playheadSample;
}

void Engine::setEditPlayheadSample(int64_t sample) {
  const int64_t clamped = std::max<int64_t>(0, std::min<int64_t>(sample, tapeLengthSamples_));
  DualMachineState* machine = activeEditMachine();
  if (machine != nullptr) {
    machine->playheadSample = std::min<int64_t>(clamped, tapeLengthSamples_ - 1);
    dualPlaybackPosition_[static_cast<size_t>(machine->id == 'A' ? 0 : 1)] = static_cast<double>(machine->playheadSample);
    return;
  }
  transport_.playheadSample = clamped;
  syncPlaybackPositionToTransport();
}

void Engine::syncDualMachineDirections() {
  const bool globalReverse = dualTape_.globalDirection < 0;
  for (DualMachineState& machine : dualTape_.machines) {
    machine.direction = (globalReverse || machine.localDirection < 0) ? -1 : 1;
  }
}

void Engine::applyLoopEditSample(int64_t sample) {
  const int64_t clampedSample = std::max<int64_t>(0, std::min<int64_t>(sample, tapeLengthSamples_));
  int64_t* start = &transport_.loopStartSample;
  int64_t* end = &transport_.loopEndSample;
  bool* enabled = &transport_.loopEnabled;
  if (loopEdit_.target == LoopEditTarget::Machine) {
    if (DualMachineState* machine = findMachine(loopEdit_.machineId)) {
      start = &machine->loopStartSample;
      end = &machine->loopEndSample;
      enabled = &machine->loopEnabled;
    }
  }

  if (loopEdit_.mode == 1) {
    const int64_t delta = clampedSample - loopEdit_.anchorSample;
    const int64_t length = std::max<int64_t>(1, loopEdit_.baseEnd - loopEdit_.baseStart);
    *start = std::max<int64_t>(0, std::min<int64_t>(tapeLengthSamples_ - length, loopEdit_.baseStart + delta));
    *end = *start + length;
  } else if (loopEdit_.mode == 2) {
    *start = std::max<int64_t>(0, std::min<int64_t>(clampedSample, loopEdit_.baseEnd - 1));
    *end = loopEdit_.baseEnd;
  } else if (loopEdit_.mode == 3) {
    *start = loopEdit_.baseStart;
    *end = std::min<int64_t>(tapeLengthSamples_, std::max<int64_t>(clampedSample, loopEdit_.baseStart + 1));
  } else {
    *start = std::min(loopEdit_.anchorSample, clampedSample);
    *end = std::max(loopEdit_.anchorSample, clampedSample);
    if (*end <= *start) {
      *end = std::min<int64_t>(tapeLengthSamples_, *start + 1);
    }
  }
  *enabled = *end > *start;
}

void Engine::clearPendingTakeClick() {
  pendingTakeClick_ = {};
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

int64_t Engine::activeTapeContentEnd() const {
  int64_t end = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId) {
      continue;
    }
    end = std::max(end, take.start + take.length);
  }
  return end;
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

double Engine::wrapOrClampPlayhead(double sample) const {
  if (transport_.loopEnabled) {
    const double loopStart = static_cast<double>(transport_.loopStartSample);
    const double loopEnd = static_cast<double>(transport_.loopEndSample);
    const double loopLength = loopEnd - loopStart;
    if (loopLength > 0.0) {
      while (sample >= loopEnd) {
        sample -= loopLength;
      }
      while (sample < loopStart) {
        sample += loopLength;
      }
      return sample;
    }
  }

  return std::max(0.0, std::min(sample, static_cast<double>(tapeLengthSamples_)));
}

double Engine::wrapOrClampMachinePlayhead(const DualMachineState& machine, double sample) const {
  if (machine.loopEnabled) {
    const double loopStart = static_cast<double>(machine.loopStartSample);
    const double loopEnd = static_cast<double>(machine.loopEndSample);
    const double loopLength = loopEnd - loopStart;
    if (loopLength > 0.0) {
      while (sample >= loopEnd) {
        sample -= loopLength;
      }
      while (sample < loopStart) {
        sample += loopLength;
      }
      return sample;
    }
  }
  return std::max(0.0, std::min(sample, static_cast<double>(tapeLengthSamples_ - 1)));
}

bool Engine::validDualTapeState(const DualTapeState& state) const {
  if (state.globalDirection != 1 && state.globalDirection != -1) {
    return false;
  }
  if (state.activeMachineId != 'A' && state.activeMachineId != 'B') {
    return false;
  }
  for (const DualMachineState& machine : state.machines) {
    if ((machine.id != 'A' && machine.id != 'B') || machine.playheadSample < 0 ||
        machine.playheadSample >= tapeLengthSamples_ || (machine.direction != 1 && machine.direction != -1) ||
        (machine.localDirection != 1 && machine.localDirection != -1) || !std::isfinite(machine.speed) ||
        machine.speed <= 0.0 || machine.speed > 8.0) {
      return false;
    }
    if (machine.loopEnabled &&
        (machine.loopStartSample < 0 || machine.loopEndSample <= machine.loopStartSample ||
         machine.loopEndSample > tapeLengthSamples_)) {
      return false;
    }
  }
  return state.machines[0].tracks == std::array<int, 2>{0, 1} &&
         state.machines[1].tracks == std::array<int, 2>{2, 3};
}

void Engine::syncPlaybackPositionToTransport() {
  playbackPosition_ = static_cast<double>(transport_.playheadSample);
}

Result Engine::startRecordingSegment() {
  if (!recording_.active) {
    return {ErrorCode::InvalidState};
  }
  const DualMachineState* machine = recording_.machineId != 0 ? findMachine(recording_.machineId) : nullptr;
  const int64_t playhead = machine != nullptr ? machine->playheadSample : transport_.playheadSample;
  const int direction = machine != nullptr ? machine->direction : transport_.direction;
  const double speed = machine != nullptr ? machine->speed : transport_.actualSpeed;
  if (recording_.segmentCount > 0) {
    const Recording::Segment& current = recording_.segments[static_cast<size_t>(recording_.segmentCount - 1)];
    if (current.frames <= 0) {
      recording_.segments[static_cast<size_t>(recording_.segmentCount - 1)] = {
          recording_.frames, playhead, 0, direction, speed};
      recording_.direction = direction;
      recording_.speed = speed;
      return {};
    }
  }
  if (recording_.segmentCount >= kMaxRecordSegments) {
    return {ErrorCode::InvalidState};
  }
  recording_.segments[static_cast<size_t>(recording_.segmentCount++)] = {
      recording_.frames, playhead, 0, direction, speed};
  recording_.direction = direction;
  recording_.speed = speed;
  return {};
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
  syncPlaybackPositionToTransport();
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
  syncPlaybackPositionToTransport();
  clipboard_ = delta.afterClipboard;
}

void Engine::clearRedo() {
  redoDepth_ = 0;
}

bool Engine::canMergeSlideDelta(const UndoDelta& previous, const UndoDelta& next) const {
  if (previous.takeChangeCount != next.takeChangeCount || previous.sourceChangeCount != 0 || next.sourceChangeCount != 0) {
    return false;
  }
  for (int i = 0; i < next.takeChangeCount; ++i) {
    const TakeChange& a = previous.takeChanges[static_cast<size_t>(i)];
    const TakeChange& b = next.takeChanges[static_cast<size_t>(i)];
    if (a.id != b.id || !a.after.present || !b.before.present) {
      return false;
    }
    const Take& after = a.after.take;
    const Take& before = b.before.take;
    if (after.id != before.id || after.tapeId != before.tapeId || after.track != before.track ||
        after.start != before.start || after.length != before.length || after.sourceId != before.sourceId ||
        after.sourceStart != before.sourceStart || after.sourceLength != before.sourceLength ||
        after.selected != before.selected) {
      return false;
    }
  }
  return true;
}

void Engine::clearTakeSelection() {
  for (Take& take : takes_) {
    if (take.active && take.tapeId == transport_.activeTapeId) {
      take.selected = false;
    }
  }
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
