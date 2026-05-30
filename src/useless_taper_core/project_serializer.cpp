#include "useless_taper_core/engine.hpp"
#include "useless_taper_core/project_serializer.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <utility>

namespace useless_taper {

namespace {

constexpr std::array<uint8_t, 8> kProjectMagic{{'U', 'T', 'P', 'R', 'J', '0', '0', '1'}};
constexpr uint32_t kGridChunkMagic = 0x44524947u;
constexpr uint32_t kDualChunkMagic = 0x4455414cu;
constexpr uint32_t kLivePhaseChunkMagic = 0x48504c56u;
constexpr uint32_t kAnalogTapeChunkMagic = 0x474c4e41u;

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
      !reader.readDouble(&transport->targetSpeed) || !reader.readDouble(&transport->actualSpeed)) {
    return false;
  }
  if (!reader.readU8(&physicsEnabled) || !reader.readI64(&transport->playheadSample) ||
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
  writeU8(bytes, dualTape.driftEnabled ? 1 : 0);
  writeU8(bytes, static_cast<uint8_t>(dualTape.driftSourceMachineId));
  writeU8(bytes, static_cast<uint8_t>(dualTape.driftTargetMachineId));
  writeI64(bytes, dualTape.driftOffsetSamples);
  writeU8(bytes, dualTape.phase.enabled ? 1 : 0);
  writeU8(bytes, static_cast<uint8_t>(dualTape.phase.referenceMachineId));
  writeU8(bytes, static_cast<uint8_t>(dualTape.phase.targetMachineId));
  writeI64(bytes, dualTape.phase.amountSamples);
  writeI64(bytes, dualTape.phase.cycleSamples);
  writeI32(bytes, dualTape.phase.direction);
  writeI32(bytes, static_cast<int32_t>(dualTape.phase.returnMode));
  writeI64(bytes, dualTape.phase.returnSamples);
  writeI64(bytes, dualTape.phase.elapsedSamples);
  writeU8(bytes, dualTape.phase.returning ? 1 : 0);
  writeI64(bytes, dualTape.phase.returnElapsedSamples);
  writeDouble(bytes, dualTape.phase.returnStartOffsetSamples);
  for (const DualMachineState& machine : dualTape.machines) {
    writeU8(bytes, static_cast<uint8_t>(machine.id));
    writeI32(bytes, machine.tracks[0]);
    writeI32(bytes, machine.tracks[1]);
    writeI64(bytes, machine.playheadSample);
    writeI64(bytes, machine.startDelaySamples);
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
  if (formatVersion >= 3) {
    uint8_t driftEnabled = 0;
    uint8_t driftSource = 0;
    uint8_t driftTarget = 0;
    if (!reader.readU8(&driftEnabled) || !reader.readU8(&driftSource) || !reader.readU8(&driftTarget) ||
        !reader.readI64(&dualTape->driftOffsetSamples)) {
      return false;
    }
    dualTape->driftEnabled = driftEnabled != 0;
    dualTape->driftSourceMachineId = static_cast<char>(driftSource);
    dualTape->driftTargetMachineId = static_cast<char>(driftTarget);
  } else {
    dualTape->driftEnabled = false;
    dualTape->driftSourceMachineId = 'A';
    dualTape->driftTargetMachineId = 'B';
    dualTape->driftOffsetSamples = 0;
  }
  if (formatVersion >= 5) {
    uint8_t phaseEnabled = 0;
    uint8_t phaseReference = 0;
    uint8_t phaseTarget = 0;
    int32_t phaseDirection = 0;
    int32_t phaseReturnMode = 0;
    uint8_t phaseReturning = 0;
    if (!reader.readU8(&phaseEnabled) || !reader.readU8(&phaseReference) || !reader.readU8(&phaseTarget) ||
        !reader.readI64(&dualTape->phase.amountSamples) || !reader.readI64(&dualTape->phase.cycleSamples) ||
        !reader.readI32(&phaseDirection) || !reader.readI32(&phaseReturnMode) ||
        !reader.readI64(&dualTape->phase.returnSamples) || !reader.readI64(&dualTape->phase.elapsedSamples) ||
        !reader.readU8(&phaseReturning) || !reader.readI64(&dualTape->phase.returnElapsedSamples) ||
        !reader.readDouble(&dualTape->phase.returnStartOffsetSamples)) {
      return false;
    }
    dualTape->phase.enabled = phaseEnabled != 0;
    dualTape->phase.referenceMachineId = static_cast<char>(phaseReference);
    dualTape->phase.targetMachineId = static_cast<char>(phaseTarget);
    dualTape->phase.direction = phaseDirection;
    dualTape->phase.returnMode = static_cast<PhaseReturnMode>(phaseReturnMode);
    dualTape->phase.returning = phaseReturning != 0;
  } else {
    dualTape->phase = {};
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
        !reader.readI64(&machine.playheadSample)) {
      return false;
    }
    if (formatVersion >= 4) {
      if (!reader.readI64(&machine.startDelaySamples)) {
        return false;
      }
    } else {
      machine.startDelaySamples = 0;
    }
    if (!reader.readU8(&playing) || !reader.readI32(&direction)) {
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

void writeLivePhase(std::vector<uint8_t>& bytes, const LivePhaseState& phase) {
  writeU8(bytes, phase.enabled ? 1 : 0);
  writeI32(bytes, static_cast<int32_t>(phase.assignment));
  writeI32(bytes, static_cast<int32_t>(phase.target));
  writeI32(bytes, static_cast<int32_t>(phase.waveform));
  writeDouble(bytes, phase.valueA);
  writeDouble(bytes, phase.valueB);
  writeI64(bytes, phase.cycleSamples);
  writeI32(bytes, static_cast<int32_t>(phase.syncMode));
  writeDouble(bytes, phase.rate);
  writeDouble(bytes, phase.depth);
}

bool readLivePhase(ByteReader& reader, LivePhaseState* phase) {
  if (phase == nullptr) {
    return false;
  }
  uint8_t enabled = 0;
  int32_t assignment = 0;
  int32_t target = 0;
  int32_t waveform = 0;
  int32_t syncMode = 0;
  if (!reader.readU8(&enabled) || !reader.readI32(&assignment) || !reader.readI32(&target) ||
      !reader.readI32(&waveform) || !reader.readDouble(&phase->valueA) || !reader.readDouble(&phase->valueB) ||
      !reader.readI64(&phase->cycleSamples) || !reader.readI32(&syncMode) || !reader.readDouble(&phase->rate) ||
      !reader.readDouble(&phase->depth)) {
    return false;
  }
  phase->enabled = enabled != 0;
  phase->assignment = static_cast<LivePhaseAssignment>(assignment);
  phase->target = static_cast<LivePhaseTarget>(target);
  phase->waveform = static_cast<PhaseWaveform>(waveform);
  phase->syncMode = static_cast<LivePhaseState::SyncMode>(syncMode);
  return true;
}

void writeAnalogTape(std::vector<uint8_t>& bytes, const AnalogTapeState& analogTape) {
  writeU8(bytes, analogTape.modules.color ? 1 : 0);
  writeU8(bytes, analogTape.modules.transportPhysics ? 1 : 0);
  writeU8(bytes, analogTape.modules.wowFlutter ? 1 : 0);
  writeU8(bytes, analogTape.modules.generationLoss ? 1 : 0);
  writeU8(bytes, analogTape.modules.noiseWear ? 1 : 0);
  writeU32(bytes, analogTape.wowFlutterSeed);
  writeU32(bytes, analogTape.noiseWearSeed);
}

bool readAnalogTape(ByteReader& reader, AnalogTapeState* analogTape) {
  if (analogTape == nullptr) {
    return false;
  }
  uint8_t color = 0;
  uint8_t transportPhysics = 0;
  uint8_t wowFlutter = 0;
  uint8_t generationLoss = 0;
  uint8_t noiseWear = 0;
  if (!reader.readU8(&color) || !reader.readU8(&transportPhysics) || !reader.readU8(&wowFlutter) ||
      !reader.readU8(&generationLoss) || !reader.readU8(&noiseWear) ||
      !reader.readU32(&analogTape->wowFlutterSeed) || !reader.readU32(&analogTape->noiseWearSeed)) {
    return false;
  }
  analogTape->modules.color = color != 0;
  analogTape->modules.transportPhysics = transportPhysics != 0;
  analogTape->modules.wowFlutter = wowFlutter != 0;
  analogTape->modules.generationLoss = generationLoss != 0;
  analogTape->modules.noiseWear = noiseWear != 0;
  return true;
}

void writeSourceAnalog(std::vector<uint8_t>& bytes, const SourceAnalogMetadata& analog) {
  writeI32(bytes, analog.generation);
  writeU32(bytes, analog.seed);
  writeU32(bytes, analog.analogFlags);
  writeDouble(bytes, analog.recordedTapeSpeedIps);
}

bool readSourceAnalog(ByteReader& reader, SourceAnalogMetadata* analog) {
  if (analog == nullptr) {
    return false;
  }
  int32_t generation = 0;
  if (!reader.readI32(&generation) || !reader.readU32(&analog->seed) || !reader.readU32(&analog->analogFlags) ||
      !reader.readDouble(&analog->recordedTapeSpeedIps)) {
    return false;
  }
  analog->generation = generation;
  return true;
}

bool validGrid(const TapeGrid& grid) {
  const int mode = static_cast<int>(grid.mode);
  return std::isfinite(grid.bpm) && grid.bpm > 0.0 && grid.beatsPerBar > 0 && grid.beatUnit > 0 &&
         mode >= static_cast<int>(GridMode::Off) && mode <= static_cast<int>(GridMode::Bar);
}

bool validLivePhase(const LivePhaseState& phase) {
  const int assignment = static_cast<int>(phase.assignment);
  const int target = static_cast<int>(phase.target);
  const int waveform = static_cast<int>(phase.waveform);
  const int syncMode = static_cast<int>(phase.syncMode);
  return assignment >= static_cast<int>(LivePhaseAssignment::Normal) &&
         assignment <= static_cast<int>(LivePhaseAssignment::MachineB) &&
         target >= static_cast<int>(LivePhaseTarget::Drift) &&
         target <= static_cast<int>(LivePhaseTarget::ReadSpeed) &&
         waveform >= static_cast<int>(PhaseWaveform::Triangle) &&
         waveform <= static_cast<int>(PhaseWaveform::Square) &&
         syncMode >= static_cast<int>(LivePhaseState::SyncMode::Free) &&
         syncMode <= static_cast<int>(LivePhaseState::SyncMode::Loop) &&
         std::isfinite(phase.valueA) && std::isfinite(phase.valueB) && phase.cycleSamples > 0 &&
         std::isfinite(phase.rate) && phase.rate > 0.0 &&
         std::isfinite(phase.depth) && phase.depth >= 0.0 && phase.depth <= 1.0;
}

bool validAnalogTape(const AnalogTapeState&) {
  return true;
}

bool validSourceAnalog(const SourceAnalogMetadata& analog) {
  constexpr uint32_t kKnownFlags = kSourcePrintedColor | kSourcePrintedNoise | kSourcePrintedWowFlutter | kSourcePrintedGenerationLoss;
  return analog.generation >= 0 && (analog.analogFlags & ~kKnownFlags) == 0u &&
         std::isfinite(analog.recordedTapeSpeedIps) && analog.recordedTapeSpeedIps > 0.0;
}

} // namespace

ProjectData Engine::exportProject() const {
  ProjectData project;
  project.formatVersion = kProjectFormatVersion;
  project.sampleRate = sampleRate_;
  project.tapeLengthSamples = tapeLengthSamples_;
  project.transport = transport_;
  project.transport.isPlaying = false;
  project.transport.isRecording = false;
  project.transport.recordMode = RecordMode::Off;
  project.dualTape = dualTape_;
  project.phase = phase_;
  project.analogTape = analogTape_;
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
    item.analog = source.analog;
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

std::vector<uint8_t> serializeProjectBytes(const ProjectData& project) {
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
  writeU32(bytes, kLivePhaseChunkMagic);
  writeLivePhase(bytes, project.phase);
  writeU32(bytes, kAnalogTapeChunkMagic);
  writeAnalogTape(bytes, project.analogTape);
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
    writeSourceAnalog(bytes, source.analog);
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

std::vector<uint8_t> Engine::exportProjectBytes() const {
  return serializeProjectBytes(exportProject());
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
  if (!validLivePhase(project.phase)) {
    return {ErrorCode::InvalidArgument};
  }
  if (!validAnalogTape(project.analogTape)) {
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
    if (source.id <= 0 || source.left.empty() || source.left.size() != source.right.size() ||
        !validSourceAnalog(source.analog)) {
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
  transport_.motorEnabled = false;
  transport_.motionActive = false;
  transport_.isRecording = false;
  transportPhysicsBypassed_ = false;
  transport_.recordMode = RecordMode::Off;
  dualTape_ = project.dualTape;
  phase_ = project.phase;
  analogTape_ = project.analogTape;
  syncTransportPhysicsState(analogTape_.modules.transportPhysics || transport_.physicsEnabled);
  syncDualMachineDirections();
  for (DualMachineState& machine : dualTape_.machines) {
    machine.isPlaying = false;
  }
  syncAllDualMotorRuntimes();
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
    source.analog = sourceData.analog;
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
    take.selected = takeData.selected || take.id == transport_.selectedTakeId;
  }

  nextSourceId_ = maxSourceId + 1;
  nextTakeId_ = maxTakeId + 1;
  syncPlaybackPositionToTransport();
  return {};
}

Result deserializeProjectBytes(const std::vector<uint8_t>& bytes, ProjectData* projectOut) {
  if (projectOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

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

  if (reader.offset != reader.bytes.size()) {
    const size_t beforeLivePhase = reader.offset;
    uint32_t chunkMagic = 0;
    if (!reader.readU32(&chunkMagic) || chunkMagic != kLivePhaseChunkMagic) {
      reader.offset = beforeLivePhase;
      project.phase = {};
    } else if (!readLivePhase(reader, &project.phase)) {
      return {ErrorCode::InvalidArgument};
    }
  }

  if (reader.offset != reader.bytes.size()) {
    const size_t beforeAnalogTape = reader.offset;
    uint32_t chunkMagic = 0;
    if (!reader.readU32(&chunkMagic) || chunkMagic != kAnalogTapeChunkMagic) {
      reader.offset = beforeAnalogTape;
      project.analogTape = {};
    } else if (!readAnalogTape(reader, &project.analogTape)) {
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
    if (project.formatVersion >= 7) {
      if (!readSourceAnalog(reader, &source.analog)) {
        return {ErrorCode::InvalidArgument};
      }
    } else {
      source.analog = {};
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

  *projectOut = std::move(project);
  return {};
}

Result Engine::restoreProjectBytes(const std::vector<uint8_t>& bytes) {
  ProjectData project;
  const Result decode = deserializeProjectBytes(bytes, &project);
  if (!decode.ok()) {
    return decode;
  }
  return restoreProject(project);
}

} // namespace useless_taper
