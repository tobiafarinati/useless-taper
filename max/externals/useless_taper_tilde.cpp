#include "c74_msp.h"
#include "ext_buffer.h"
#include "useless_taper_core/audio_file.hpp"
#include "useless_taper_core/engine_controller.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace {

using namespace c74::max;
using Engine = useless_taper::EngineController;
using useless_taper::ControlCommand;
using useless_taper::ControlCommandType;
using useless_taper::ErrorCode;
using useless_taper::GridMode;
using useless_taper::AnalogTapeModule;
using useless_taper::LivePhaseAssignment;
using useless_taper::LivePhaseTarget;
using useless_taper::PhasePrintTarget;
using useless_taper::PhaseWaveform;
using useless_taper::TapeGrid;

constexpr int kPreviewPeakHistory = 32768;

struct State;

struct t_useless_taper {
  t_pxobject ob;
  State* state;
  void* snapshot_outlet;
  void* ui_clock;
};

struct RecordPreviewState {
  std::array<std::atomic<float>, useless_taper::kWaveformBins> waveform{};
  std::array<std::atomic<float>, kPreviewPeakHistory> historyPeak{};
  std::array<std::atomic<int64_t>, kPreviewPeakHistory> historyStart{};
  std::array<std::atomic<int64_t>, kPreviewPeakHistory> historyEnd{};
  std::atomic<int> cursor{0};
  std::atomic<int> historyCursor{0};
  std::atomic<int> valid{0};
  std::atomic<int> track{0};
  std::atomic<int64_t> start{0};
  std::atomic<int64_t> length{0};
  std::atomic<int64_t> frames{0};
};

struct ResampleRuntimeState {
  bool active = false;
  uint8_t sourceMask = 0;
  double position = 0.0;
  int direction = 1;
  double speed = 1.0;
};

struct PhasePrintUiState {
  char sourceMachineId = 'A';
  char destinationMachineId = 'B';
  PhaseWaveform waveform = PhaseWaveform::Triangle;
  double valueAMs = 0.75;
  double valueBMs = 1.25;
  double cycleMs = 8000.0;
  double depth = 1.0;
};

struct PhasePrintRuntimeState {
  bool active = false;
  char sourceMachineId = 'A';
  char destinationMachineId = 'B';
  int destinationTrack = 2;
  int64_t startSample = 0;
  int64_t sourceStartSample = 0;
  bool sourceWasPlaying = false;
  bool destinationWasPlaying = false;
  PhasePrintUiState view;
};

struct State {
  Engine engine;
  std::vector<float> input_left;
  std::vector<float> input_right;
  std::vector<float> output_left;
  std::vector<float> output_right;
  float record_peak = 0.0f;
  RecordPreviewState record_preview;
  ResampleRuntimeState resample;
  PhasePrintUiState phase_print_ui;
  PhasePrintRuntimeState phase_print;
  bool scrub_active = false;
  bool scrub_initialized = false;
  double scrub_position = 0.0;
  double scrub_target = 0.0;
  double scrub_velocity = 0.0;
  double scrub_gain = 0.0;
  double scrub_target_gain = 0.0;
  uint8_t scrub_source_mask = 0x0f;
  bool scrub_resume_transport = false;

  bool resample_scrub_active = false;
  double resample_scrub_restore_speed = 1.0;
  bool resample_capture_running = false;
  int current_grid_division = 16;
  int64_t audio_clock_frames = 0;
  int64_t last_scrub_clock_frames = 0;
};

t_class* s_useless_taper_class = nullptr;

void useless_taper_snapshot(t_useless_taper* x);
void useless_taper_ui_tick(t_useless_taper* x);
void useless_taper_record(t_useless_taper* x);
void useless_taper_stop(t_useless_taper* x);
void useless_taper_track(t_useless_taper* x, long track);

void post_result(t_useless_taper* x, const useless_taper::Result& result, const char* command) {
  if (!result.ok()) {
    object_error(reinterpret_cast<t_object*>(x), "%s failed: %s", command, useless_taper::errorCodeName(result.code));
  }
}

bool post_result_and_snapshot(t_useless_taper* x, const useless_taper::Result& result, const char* command) {
  post_result(x, result, command);
  if (!result.ok()) {
    return false;
  }
  useless_taper_snapshot(x);
  return true;
}

bool post_control_command_and_snapshot(t_useless_taper* x, const ControlCommand& command, const char* name) {
  return post_result_and_snapshot(x, x->state->engine.applyControlCommand(command), name);
}

ControlCommand control_command(ControlCommandType type) {
  ControlCommand command;
  command.type = type;
  return command;
}

ControlCommand control_command_value(ControlCommandType type, double value) {
  ControlCommand command = control_command(type);
  command.value = value;
  return command;
}

ControlCommand control_command_direction(ControlCommandType type, int direction) {
  ControlCommand command = control_command(type);
  command.direction = direction;
  return command;
}

ControlCommand control_command_track_value(ControlCommandType type, int track, double value) {
  ControlCommand command = control_command_value(type, value);
  command.track = track;
  return command;
}

template <typename OnSuccess>
bool post_result_then(t_useless_taper* x, const useless_taper::Result& result, const char* command, OnSuccess&& onSuccess) {
  post_result(x, result, command);
  if (!result.ok()) {
    return false;
  }
  onSuccess();
  return true;
}

void ensure_block_buffers(t_useless_taper* x, long frames) {
  const auto size = static_cast<size_t>(std::max<long>(0, frames));
  if (x->state->input_left.size() < size) {
    x->state->input_left.resize(size);
    x->state->input_right.resize(size);
    x->state->output_left.resize(size);
    x->state->output_right.resize(size);
  }
}

void reset_record_preview(t_useless_taper* x, int track, int64_t start);
int64_t record_preview_playhead(const t_useless_taper* x, int track);
void begin_transfer_prepare(t_useless_taper* x, useless_taper::TransferMode mode);
bool try_commit_record(t_useless_taper* x, const char* command);

int transfer_mode_number(useless_taper::TransferMode mode) {
  switch (mode) {
  case useless_taper::TransferMode::Bounce:
    return 1;
  case useless_taper::TransferMode::Resample:
    return 2;
  case useless_taper::TransferMode::None:
    return 0;
  }
  return 0;
}

const char* transfer_command_name(useless_taper::TransferMode mode) {
  return mode == useless_taper::TransferMode::Bounce ? "bounce" : "resample";
}

const char* phase_waveform_name(PhaseWaveform waveform) {
  switch (waveform) {
  case PhaseWaveform::Sine:
    return "sine";
  case PhaseWaveform::RampUp:
    return "ramp_up";
  case PhaseWaveform::RampDown:
    return "ramp_down";
  case PhaseWaveform::Square:
    return "square";
  case PhaseWaveform::Triangle:
  default:
    return "triangle";
  }
}

PhaseWaveform phase_waveform_from_symbol(t_symbol* waveform) {
  if (waveform == nullptr || waveform->s_name == nullptr) {
    return PhaseWaveform::Triangle;
  }
  if (std::strcmp(waveform->s_name, "sine") == 0) {
    return PhaseWaveform::Sine;
  }
  if (std::strcmp(waveform->s_name, "ramp_up") == 0 || std::strcmp(waveform->s_name, "ramp") == 0) {
    return PhaseWaveform::RampUp;
  }
  if (std::strcmp(waveform->s_name, "ramp_down") == 0) {
    return PhaseWaveform::RampDown;
  }
  if (std::strcmp(waveform->s_name, "square") == 0) {
    return PhaseWaveform::Square;
  }
  return PhaseWaveform::Triangle;
}

const char* live_phase_assignment_name(LivePhaseAssignment assignment) {
  switch (assignment) {
  case LivePhaseAssignment::MachineA:
    return "A";
  case LivePhaseAssignment::MachineB:
    return "B";
  case LivePhaseAssignment::Normal:
  default:
    return "normal";
  }
}

LivePhaseAssignment live_phase_assignment_from_symbol(t_symbol* assignment) {
  if (assignment != nullptr && assignment->s_name != nullptr) {
    if (std::strcmp(assignment->s_name, "A") == 0 || std::strcmp(assignment->s_name, "a") == 0) {
      return LivePhaseAssignment::MachineA;
    }
    if (std::strcmp(assignment->s_name, "B") == 0 || std::strcmp(assignment->s_name, "b") == 0) {
      return LivePhaseAssignment::MachineB;
    }
  }
  return LivePhaseAssignment::Normal;
}

const char* live_phase_target_name(LivePhaseTarget target) {
  switch (target) {
  case LivePhaseTarget::Drift:
    return "drift";
  case LivePhaseTarget::ReadSpeed:
  default:
    return "read_speed";
  }
}

LivePhaseTarget live_phase_target_from_symbol(t_symbol* target) {
  if (target != nullptr && target->s_name != nullptr) {
    if (std::strcmp(target->s_name, "drift") == 0 || std::strcmp(target->s_name, "read_offset") == 0) {
      return LivePhaseTarget::Drift;
    }
  }
  return LivePhaseTarget::ReadSpeed;
}

const char* live_phase_sync_name(useless_taper::LivePhaseState::SyncMode syncMode) {
  return syncMode == useless_taper::LivePhaseState::SyncMode::Loop ? "loop" : "free";
}

useless_taper::LivePhaseState::SyncMode live_phase_sync_from_symbol(t_symbol* syncMode) {
  if (syncMode != nullptr && syncMode->s_name != nullptr && std::strcmp(syncMode->s_name, "loop") == 0) {
    return useless_taper::LivePhaseState::SyncMode::Loop;
  }
  return useless_taper::LivePhaseState::SyncMode::Free;
}

int64_t live_phase_ms_to_samples(t_useless_taper* x, double ms) {
  if (!std::isfinite(ms)) {
    return 0;
  }
  return std::max<int64_t>(1, static_cast<int64_t>(std::llround((ms * static_cast<double>(x->state->engine.sampleRate())) / 1000.0)));
}

int64_t live_phase_free_cycle_samples(t_useless_taper* x, double cycles) {
  const double safeCycles = std::max(0.01, std::isfinite(cycles) ? cycles : 1.0);
  return std::max<int64_t>(
      1, static_cast<int64_t>(std::llround(static_cast<double>(x->state->engine.tapeLengthSamples()) / safeCycles)));
}

bool update_live_phase(t_useless_taper* x,
                       const char* command,
                       bool enabled,
                       LivePhaseAssignment assignment,
                       LivePhaseTarget target,
                       PhaseWaveform waveform,
                       double valueA,
                       double valueB,
                       double cycleMs,
                       useless_taper::LivePhaseState::SyncMode syncMode,
                       double rate,
                       double depth) {
  ControlCommand control;
  control.type = ControlCommandType::SetLivePhase;
  control.value = enabled ? 1.0 : 0.0;
  control.livePhaseAssignment = assignment;
  control.livePhaseTarget = target;
  control.phaseWaveform = waveform;
  control.valueA = valueA;
  control.valueB = valueB;
  control.cycleSamples = live_phase_ms_to_samples(x, cycleMs);
  control.phaseSyncMode = syncMode == useless_taper::LivePhaseState::SyncMode::Loop ? 1 : 0;
  control.rate = rate;
  control.depth = depth;
  return post_control_command_and_snapshot(x, control, command);
}

bool update_live_phase_from_state(t_useless_taper* x, const char* command, const useless_taper::LivePhaseState& phase) {
  const double cycleMs =
      (static_cast<double>(phase.cycleSamples) * 1000.0) / static_cast<double>(std::max<int>(1, x->state->engine.sampleRate()));
  return update_live_phase(x,
                           command,
                           phase.enabled,
                           phase.assignment,
                           phase.target,
                           phase.waveform,
                           phase.valueA,
                           phase.valueB,
                           cycleMs,
                           phase.syncMode,
                           phase.rate,
                           phase.depth);
}

void emit_live_phase_state(t_useless_taper* x, const useless_taper::UiSnapshot& snap) {
  t_atom atoms[11];
  const double cycleMs =
      (static_cast<double>(snap.phase.cycleSamples) * 1000.0) / static_cast<double>(std::max<int>(1, x->state->engine.sampleRate()));
  atom_setlong(&atoms[0], snap.phase.enabled ? 1 : 0);
  atom_setsym(&atoms[1], gensym(live_phase_assignment_name(snap.phase.assignment)));
  atom_setsym(&atoms[2], gensym(live_phase_target_name(snap.phase.target)));
  atom_setsym(&atoms[3], gensym(phase_waveform_name(snap.phase.waveform)));
  atom_setfloat(&atoms[4], snap.phase.valueA);
  atom_setfloat(&atoms[5], snap.phase.valueB);
  atom_setfloat(&atoms[6], cycleMs);
  atom_setfloat(&atoms[7], snap.phase.depth);
  atom_setlong(&atoms[8], static_cast<long>(snap.phase.cycleSamples));
  atom_setsym(&atoms[9], gensym(live_phase_sync_name(snap.phase.syncMode)));
  atom_setfloat(&atoms[10], snap.phase.rate);
  outlet_anything(x->snapshot_outlet, gensym("live_phase"), 11, atoms);
}

void emit_resample_runtime_state(t_useless_taper* x, const useless_taper::UiSnapshot& snap) {
  t_atom atoms[13];
  atom_setlong(&atoms[0], snap.resample.active ? 1 : 0);
  atom_setlong(&atoms[1], snap.resample.targetTrack);
  atom_setsym(&atoms[2], gensym(snap.resample.targetMachineId == 0 ? "none" : snap.resample.targetMachineId == 'B' ? "B" : "A"));
  atom_setlong(&atoms[3], snap.resample.sourceTrackMask);
  atom_setsym(&atoms[4], gensym(snap.resample.sourceMachineId == 0 ? "none" : snap.resample.sourceMachineId == 'B' ? "B" : "A"));
  atom_setfloat(&atoms[5], snap.resample.writeSample);
  atom_setfloat(&atoms[6], snap.resample.readSample);
  atom_setfloat(&atoms[7], snap.resample.readSpeed);
  atom_setlong(&atoms[8], snap.resample.readDirection);
  atom_setlong(&atoms[9], snap.resample.phaseAssigned ? 1 : 0);
  atom_setlong(&atoms[10], snap.resample.replaceOverlap ? 1 : 0);
  atom_setlong(&atoms[11], static_cast<long>(snap.resample.elapsedSamples));
  atom_setlong(&atoms[12], x->state->resample_capture_running ? 1 : 0);
  outlet_anything(x->snapshot_outlet, gensym("resample_runtime"), 13, atoms);
}

void emit_analog_tape_state(t_useless_taper* x, const useless_taper::UiSnapshot& snap) {
  t_atom atoms[7];
  atom_setlong(&atoms[0], snap.analogTape.modules.color ? 1 : 0);
  atom_setlong(&atoms[1], snap.analogTape.modules.transportPhysics ? 1 : 0);
  atom_setlong(&atoms[2], snap.analogTape.modules.wowFlutter ? 1 : 0);
  atom_setlong(&atoms[3], snap.analogTape.modules.generationLoss ? 1 : 0);
  atom_setlong(&atoms[4], snap.analogTape.modules.noiseWear ? 1 : 0);
  atom_setlong(&atoms[5], static_cast<long>(snap.analogTape.wowFlutterSeed));
  atom_setlong(&atoms[6], static_cast<long>(snap.analogTape.noiseWearSeed));
  outlet_anything(x->snapshot_outlet, gensym("analog_modules"), 7, atoms);
}

void emit_phase_print_view(t_useless_taper* x) {
  const auto preview = x->state->engine.liveUiSnapshot().phasePrintPreview;
  const auto& view = preview.active ? x->state->phase_print.view : x->state->phase_print_ui;
  t_atom atoms[11];
  const double elapsedMs =
      preview.active ? (static_cast<double>(preview.elapsedSamples) * 1000.0) / std::max(1, x->state->engine.sampleRate()) : 0.0;
  atom_setsym(&atoms[0], gensym(view.sourceMachineId == 'B' ? "B" : "A"));
  atom_setsym(&atoms[1], gensym(view.destinationMachineId == 'A' ? "A" : "B"));
  atom_setsym(&atoms[2], gensym(phase_waveform_name(view.waveform)));
  atom_setfloat(&atoms[3], view.valueAMs);
  atom_setfloat(&atoms[4], view.valueBMs);
  atom_setfloat(&atoms[5], view.cycleMs);
  atom_setfloat(&atoms[6], view.depth);
  atom_setlong(&atoms[7], preview.active ? 1 : 0);
  atom_setfloat(&atoms[8], elapsedMs);
  atom_setfloat(&atoms[9], preview.readSample);
  atom_setfloat(&atoms[10], preview.writeSample);
  outlet_anything(x->snapshot_outlet, gensym("phase_print_view"), 11, atoms);
}

void emit_transfer_state(t_useless_taper* x) {
  const auto& transfer = x->state->engine.transfer();
  t_atom atoms[6];
  atom_setlong(&atoms[0], transfer_mode_number(transfer.mode));
  atom_setlong(&atoms[1], transfer.targetTrack);
  atom_setlong(&atoms[2], transfer.sourceTrackMask);
  atom_setlong(&atoms[3], static_cast<long>(transfer.phase));
  atom_setlong(&atoms[4], transfer.sourceTracksSelectable() ? 1 : 0);
  atom_setlong(&atoms[5], transfer.active() ? 1 : 0);
  outlet_anything(x->snapshot_outlet, gensym("transfer"), 6, atoms);
}

void emit_transport_state(t_useless_taper* x, const useless_taper::UiSnapshot& snap) {
  t_atom atoms[10];
  atom_setlong(&atoms[0], static_cast<long>(snap.transport.playheadSample));
  atom_setlong(&atoms[1], snap.transport.activeTrack);
  atom_setlong(&atoms[2], snap.transport.selectedTakeId);
  atom_setlong(&atoms[3], snap.transport.isPlaying ? 1 : 0);
  atom_setlong(&atoms[4], snap.transport.isRecording ? 1 : 0);
  atom_setlong(&atoms[5], snap.transport.direction);
  atom_setfloat(&atoms[6], snap.transport.actualSpeed);
  atom_setlong(&atoms[7], snap.takeCount);
  atom_setlong(&atoms[8], static_cast<long>(snap.transport.recordMode));
  atom_setfloat(&atoms[9], snap.transport.desiredSpeed);
  outlet_anything(x->snapshot_outlet, gensym("transport"), 10, atoms);
}

void emit_dual_state(t_useless_taper* x, const useless_taper::UiSnapshot& snap) {
  t_atom atoms[12];
  atom_setlong(&atoms[0], snap.dualTape.enabled ? 1 : 0);
  atom_setsym(&atoms[1], gensym(snap.dualTape.activeMachineId == 'B' ? "B" : "A"));
  outlet_anything(x->snapshot_outlet, gensym("dual"), 2, atoms);
  atom_setlong(&atoms[0], snap.dualTape.driftEnabled ? 1 : 0);
  atom_setsym(&atoms[1], gensym(snap.dualTape.driftSourceMachineId == 'B' ? "B" : "A"));
  atom_setsym(&atoms[2], gensym(snap.dualTape.driftTargetMachineId == 'A' ? "A" : "B"));
  atom_setlong(&atoms[3], static_cast<long>(snap.dualTape.driftOffsetSamples));
  atom_setfloat(&atoms[4],
                (static_cast<double>(snap.dualTape.driftOffsetSamples) * 1000.0) /
                    static_cast<double>(std::max<int>(1, x->state->engine.sampleRate())));
  outlet_anything(x->snapshot_outlet, gensym("dual_drift"), 5, atoms);
  for (const auto& machine : snap.dualTape.machines) {
    atom_setsym(&atoms[0], gensym(machine.id == 'A' ? "A" : "B"));
    atom_setlong(&atoms[1], static_cast<long>(machine.playheadSample));
    atom_setlong(&atoms[2], machine.isPlaying ? 1 : 0);
    atom_setlong(&atoms[3], machine.direction);
    atom_setfloat(&atoms[4], machine.speed);
    atom_setlong(&atoms[5], machine.loopEnabled ? 1 : 0);
    atom_setlong(&atoms[6], static_cast<long>(machine.loopStartSample));
    atom_setlong(&atoms[7], static_cast<long>(machine.loopEndSample));
    atom_setlong(&atoms[8], machine.tracks[0]);
    atom_setlong(&atoms[9], machine.tracks[1]);
    atom_setlong(&atoms[10], static_cast<long>(machine.startDelaySamples));
    outlet_anything(x->snapshot_outlet, gensym("machine"), 11, atoms);
  }
}

void emit_loop_state(t_useless_taper* x, const useless_taper::UiSnapshot& snap) {
  t_atom atoms[3];
  atom_setlong(&atoms[0], snap.transport.loopEnabled ? 1 : 0);
  atom_setlong(&atoms[1], static_cast<long>(snap.transport.loopStartSample));
  atom_setlong(&atoms[2], static_cast<long>(snap.transport.loopEndSample));
  outlet_anything(x->snapshot_outlet, gensym("loop"), 3, atoms);
}

void emit_recording_preview_state(t_useless_taper* x, const useless_taper::UiSnapshot& snap) {
  if (!snap.recordingPreview.valid && !x->state->record_preview.valid.load(std::memory_order_relaxed)) {
    return;
  }
  t_atom atoms[4 + useless_taper::kWaveformBins];
  if (snap.recordingPreview.valid && snap.transport.isRecording) {
    const int binCount = std::min(snap.recordingPreview.waveformBinCount, useless_taper::kWaveformBins);
    atom_setlong(&atoms[0], snap.recordingPreview.track);
    atom_setlong(&atoms[1], static_cast<long>(snap.recordingPreview.startSample));
    atom_setlong(&atoms[2], static_cast<long>(snap.recordingPreview.lengthSamples));
    atom_setlong(&atoms[3], binCount);
    for (int bin = 0; bin < binCount; ++bin) {
      atom_setfloat(&atoms[4 + bin], snap.recordingPreview.waveform[static_cast<size_t>(bin)]);
    }
    outlet_anything(x->snapshot_outlet, gensym("recording"), 4 + binCount, atoms);
    return;
  }
  if (!snap.resample.active) {
    return;
  }
  const int binCount = useless_taper::kWaveformBins;
  const int64_t previewFrames = std::max<int64_t>(1, x->state->record_preview.frames.load(std::memory_order_relaxed));
  std::array<float, useless_taper::kWaveformBins> peaks{};
  for (int slot = 0; slot < kPreviewPeakHistory; ++slot) {
    const int64_t blockEnd = x->state->record_preview.historyEnd[static_cast<size_t>(slot)].load(std::memory_order_acquire);
    if (blockEnd <= 0) {
      continue;
    }
    const int64_t blockStart = x->state->record_preview.historyStart[static_cast<size_t>(slot)].load(std::memory_order_relaxed);
    const float peak = x->state->record_preview.historyPeak[static_cast<size_t>(slot)].load(std::memory_order_relaxed);
    const int64_t startFrame = std::max<int64_t>(0, std::min(blockStart, previewFrames));
    const int64_t endFrame = std::max<int64_t>(0, std::min(blockEnd, previewFrames));
    if (endFrame <= startFrame) {
      continue;
    }
    const int binStart = static_cast<int>((startFrame * binCount) / previewFrames);
    const int binEnd = static_cast<int>(((endFrame * binCount) + previewFrames - 1) / previewFrames);
    for (int bin = std::max(0, binStart); bin < std::min(binCount, binEnd); ++bin) {
      peaks[static_cast<size_t>(bin)] = std::max(peaks[static_cast<size_t>(bin)], peak);
    }
  }
  atom_setlong(&atoms[0], x->state->record_preview.track.load(std::memory_order_relaxed));
  atom_setlong(&atoms[1], static_cast<long>(x->state->record_preview.start.load(std::memory_order_relaxed)));
  atom_setlong(&atoms[2], static_cast<long>(x->state->record_preview.length.load(std::memory_order_relaxed)));
  atom_setlong(&atoms[3], binCount);
  for (int bin = 0; bin < binCount; ++bin) {
    atom_setfloat(&atoms[4 + bin], peaks[static_cast<size_t>(bin)]);
  }
  outlet_anything(x->snapshot_outlet, gensym("recording"), 4 + binCount, atoms);
}

bool realtime_ui_active(const t_useless_taper* x) {
  if (x == nullptr || x->state == nullptr) {
    return false;
  }
  const auto& transport = x->state->engine.transport();
  if (transport.isPlaying || transport.motionActive || transport.isRecording || x->state->scrub_active ||
      x->state->engine.keyboardShuttle().active || x->state->resample.active ||
      x->state->engine.core().resample().active || x->state->phase_print.active) {
    return true;
  }
  const auto& dual = x->state->engine.dualTape();
  return dual.enabled &&
         (x->state->engine.dualTransportMotionActive() || dual.machines[0].isPlaying || dual.machines[1].isPlaying ||
          dual.phase.enabled);
}

void emit_realtime_ui_state(t_useless_taper* x) {
  const auto snap = x->state->engine.liveUiSnapshot();
  emit_transport_state(x, snap);
  emit_dual_state(x, snap);
  emit_live_phase_state(x, snap);
  emit_resample_runtime_state(x, snap);
  emit_analog_tape_state(x, snap);
  emit_phase_print_view(x);
  emit_loop_state(x, snap);
  emit_recording_preview_state(x, snap);
}

void clear_transfer_state(t_useless_taper* x) {
  x->state->engine.finishTransfer();
  emit_transfer_state(x);
}

void clear_resample_runtime(State* state) {
  state->resample = {};
}

void clear_record_runtime(State* state) {
  state->record_peak = 0.0f;
  clear_resample_runtime(state);
  state->resample_capture_running = false;
  state->resample_scrub_active = false;
  state->record_preview.valid.store(0, std::memory_order_relaxed);
}

bool is_record_busy(const State* state) {
  return state->engine.transport().isRecording || state->engine.liveUiSnapshot().resample.active || state->phase_print.active;
}

void restore_resample_transport(t_useless_taper* x, bool wasResampling, int direction, double speed) {
  if (!wasResampling) {
    return;
  }
  static_cast<void>(x->state->engine.setTransportDirection(direction));
  static_cast<void>(x->state->engine.setTransportSpeed(speed));
}

void begin_resample_runtime(t_useless_taper* x,
                            int targetTrack,
                            int64_t startSample,
                            uint8_t sourceMask,
                            const useless_taper::Transport& transport) {
  x->state->resample.sourceMask = sourceMask;
  x->state->resample.position = static_cast<double>(startSample);
  x->state->resample.direction = transport.direction;
  x->state->resample.speed = transport.actualSpeed;
  (void)targetTrack;
}

void update_record_preview_runtime(t_useless_taper* x, long sampleframes) {
  const int64_t blockFrames = static_cast<int64_t>(std::max<long>(0, sampleframes));
  const int64_t blockStartFrame = x->state->record_preview.frames.fetch_add(blockFrames, std::memory_order_relaxed);
  const int64_t blockEndFrame = blockStartFrame + blockFrames;
  const int64_t start = x->state->record_preview.start.load(std::memory_order_relaxed);
  const int preview_track = x->state->record_preview.track.load(std::memory_order_relaxed);
  const int64_t playhead = record_preview_playhead(x, preview_track);
  x->state->record_preview.length.store(std::max<int64_t>(1, std::max<int64_t>(std::abs(playhead - start) + 1, blockEndFrame)),
                                        std::memory_order_relaxed);

  float blockPeak = 0.0f;
  for (long i = 0; i < sampleframes; ++i) {
    blockPeak = std::max(blockPeak,
                         std::max(std::abs(x->state->input_left[static_cast<size_t>(i)]),
                                  std::abs(x->state->input_right[static_cast<size_t>(i)])));
  }

  const int historySlot = x->state->record_preview.historyCursor.fetch_add(1, std::memory_order_relaxed) % kPreviewPeakHistory;
  x->state->record_preview.historyEnd[static_cast<size_t>(historySlot)].store(0, std::memory_order_release);
  x->state->record_preview.historyStart[static_cast<size_t>(historySlot)].store(blockStartFrame, std::memory_order_relaxed);
  x->state->record_preview.historyPeak[static_cast<size_t>(historySlot)].store(std::min(1.0f, blockPeak),
                                                                               std::memory_order_relaxed);
  x->state->record_preview.historyEnd[static_cast<size_t>(historySlot)].store(blockEndFrame, std::memory_order_release);

  const int cursor = x->state->record_preview.cursor.fetch_add(1, std::memory_order_relaxed);
  const int bin = cursor % useless_taper::kWaveformBins;
  auto& peak = x->state->record_preview.waveform[static_cast<size_t>(bin)];
  const float previous = peak.load(std::memory_order_relaxed);
  peak.store(std::max(previous, std::min(1.0f, blockPeak)), std::memory_order_relaxed);
  if (cursor < useless_taper::kWaveformBins) {
    for (int fill = bin + 1; fill < useless_taper::kWaveformBins; ++fill) {
      auto& fillPeak = x->state->record_preview.waveform[static_cast<size_t>(fill)];
      const float fillPrevious = fillPeak.load(std::memory_order_relaxed);
      fillPeak.store(std::max(fillPrevious, std::min(1.0f, blockPeak)), std::memory_order_relaxed);
    }
  }
  x->state->record_preview.valid.store(1, std::memory_order_relaxed);
}

float transfer_probe_peak(const State* state) {
  const auto& transfer = state->engine.transfer();
  float probePeak = 0.0f;
  for (int i = 0; i < 64; ++i) {
    const auto sample = state->engine.readMixAtFromTracks(static_cast<double>(state->engine.transferStartSample() + i),
                                                          transfer.sourceTrackMask);
    probePeak = std::max(probePeak, std::max(std::abs(sample[0]), std::abs(sample[1])));
  }
  return probePeak;
}

bool prepare_transfer_confirmation(t_useless_taper* x, useless_taper::TransferMode mode, const char* name) {
  const auto& transfer = x->state->engine.transfer();
  if (x->state->resample.active && transfer.mode == mode) {
    static_cast<void>(try_commit_record(x, name));
    return false;
  }
  if (x->state->engine.transport().isRecording) {
    object_error(reinterpret_cast<t_object*>(x), "%s failed: already recording", name);
    return false;
  }
  if (transfer.mode != mode || transfer.phase == useless_taper::TransferPhase::Inactive) {
    begin_transfer_prepare(x, mode);
    return false;
  }
  if (transfer.sourceTrackMask == 0) {
    object_error(reinterpret_cast<t_object*>(x), "%s failed: choose at least one source track", name);
    return false;
  }
  static_cast<void>(x->state->engine.completeTransferSelection());
  emit_transfer_state(x);
  return true;
}

void start_resample_recording_runtime(t_useless_taper* x,
                                      const useless_taper::Transport& transport,
                                      int targetTrack,
                                      uint8_t sourceTrackMask,
                                      int64_t startSample,
                                      float probePeak) {
  static_cast<void>(x->state->engine.stop());
  static_cast<void>(x->state->engine.seek(startSample));
  begin_resample_runtime(x, targetTrack, startSample, sourceTrackMask, transport);
  static_cast<void>(x->state->engine.setTransportDirection(1));
  static_cast<void>(x->state->engine.setTransportSpeed(1.0));

  const auto result = x->state->engine.startRecordReplacing(targetTrack, startSample);
  if (result.ok()) {
    x->state->resample.active = true;
    x->state->record_peak = 0.0f;
    reset_record_preview(x, targetTrack, startSample);
    emit_transfer_state(x);
    object_post(reinterpret_cast<t_object*>(x),
                "resample started target T%d sources 0x%X at %lld source peak %.4f",
                targetTrack + 1,
                sourceTrackMask,
                static_cast<long long>(startSample),
                probePeak);
  }
  post_result(x, result, "resample");
}

bool cancel_transfer_prepare(t_useless_taper* x) {
  const auto& transfer = x->state->engine.transfer();
  if (transfer.mode == useless_taper::TransferMode::None || transfer.phase == useless_taper::TransferPhase::Inactive ||
      transfer.phase == useless_taper::TransferPhase::RecordingResample) {
    return false;
  }
  clear_transfer_state(x);
  object_post(reinterpret_cast<t_object*>(x), "bounce/resample canceled");
  useless_taper_snapshot(x);
  return true;
}

void reset_record_preview(t_useless_taper* x, int track, int64_t start) {
  auto& preview = x->state->record_preview;
  preview.valid.store(0, std::memory_order_relaxed);
  preview.track.store(track, std::memory_order_relaxed);
  preview.start.store(start, std::memory_order_relaxed);
  preview.length.store(0, std::memory_order_relaxed);
  preview.frames.store(0, std::memory_order_relaxed);
  preview.cursor.store(0, std::memory_order_relaxed);
  preview.historyCursor.store(0, std::memory_order_relaxed);
  for (auto& peak : preview.waveform) {
    peak.store(0.0f, std::memory_order_relaxed);
  }
  for (int slot = 0; slot < kPreviewPeakHistory; ++slot) {
    preview.historyEnd[static_cast<size_t>(slot)].store(0, std::memory_order_relaxed);
    preview.historyStart[static_cast<size_t>(slot)].store(0, std::memory_order_relaxed);
    preview.historyPeak[static_cast<size_t>(slot)].store(0.0f, std::memory_order_relaxed);
  }
}

std::array<float, 2> read_mix_linear(const Engine& engine, double position, uint8_t sourceMask = 0x0f) {
  const int64_t sample0 = static_cast<int64_t>(std::floor(position));
  const int64_t sample1 = sample0 + 1;
  const double frac = position - static_cast<double>(sample0);
  const auto a = sourceMask == 0x0f ? engine.readMixAt(sample0) : engine.readMixAtFromTracks(sample0, sourceMask);
  const auto b = sourceMask == 0x0f ? engine.readMixAt(sample1) : engine.readMixAtFromTracks(sample1, sourceMask);
  return {a[0] + static_cast<float>((b[0] - a[0]) * frac), a[1] + static_cast<float>((b[1] - a[1]) * frac)};
}


void set_scrub_target(t_useless_taper* x, double target, uint8_t sourceMask) {
  if (!x->state->scrub_initialized || x->state->scrub_source_mask != sourceMask) {
    x->state->scrub_position = target;
    x->state->scrub_target = target;
    x->state->scrub_velocity = 0.0;
    x->state->scrub_gain = 0.0;
    x->state->scrub_target_gain = 0.0;
    x->state->scrub_initialized = true;
  } else {
    const double delta = target - x->state->scrub_target;
    const int64_t elapsedFrames = std::max<int64_t>(1, x->state->audio_clock_frames - x->state->last_scrub_clock_frames);
    if (std::abs(delta) >= 1.0) {
      const double velocity = delta / static_cast<double>(elapsedFrames);
      x->state->scrub_velocity = std::max(-16.0, std::min(16.0, velocity));
      x->state->scrub_target_gain = std::max(0.15, std::min(1.0, std::sqrt(std::abs(x->state->scrub_velocity)) * 0.55));
    }
    x->state->scrub_target = target;
  }
  x->state->scrub_source_mask = sourceMask;
  x->state->last_scrub_clock_frames = x->state->audio_clock_frames;
  x->state->scrub_active = true;
}

void advance_scrub_position(State* state) {
  const double remaining = state->scrub_target - state->scrub_position;
  if (std::abs(remaining) < std::abs(state->scrub_velocity)) {
    state->scrub_position = state->scrub_target;
    state->scrub_velocity = 0.0;
    state->scrub_target_gain = 0.0;
  } else {
    state->scrub_position += state->scrub_velocity;
  }
}

char scrub_machine_from_mask(uint8_t sourceMask) {
  if ((sourceMask & 0x03) != 0 && (sourceMask & 0x0c) == 0) {
    return 'A';
  }
  if ((sourceMask & 0x0c) != 0 && (sourceMask & 0x03) == 0) {
    return 'B';
  }
  return 0;
}

GridMode grid_mode_from_long(long value) {
  if (value == 2) {
    return GridMode::Bar;
  }
  if (value == 1) {
    return GridMode::Beat;
  }
  return GridMode::Off;
}

int grid_division_from_long(long value) {
  if (value <= 1) {
    return 1;
  }
  if (value <= 2) {
    return 2;
  }
  if (value <= 4) {
    return 4;
  }
  if (value <= 8) {
    return 8;
  }
  if (value <= 16) {
    return 16;
  }
  if (value <= 32) {
    return 32;
  }
  return 64;
}

char machine_id_from_symbol(t_symbol* machine) {
  if (machine == nullptr || machine->s_name == nullptr) {
    return '\0';
  }
  const char c = static_cast<char>(std::toupper(static_cast<unsigned char>(machine->s_name[0])));
  return c == 'A' || c == 'B' ? c : '\0';
}

int64_t ms_to_samples(const t_useless_taper* x, double milliseconds) {
  return static_cast<int64_t>(std::llround(milliseconds * static_cast<double>(x->state->engine.sampleRate()) / 1000.0));
}

bool atom_is_symbol(const t_atom& atom) {
  return atom.a_type == A_SYM && atom.a_w.w_sym != nullptr;
}

bool atom_is_number(const t_atom& atom) {
  return atom.a_type == A_LONG || atom.a_type == A_FLOAT;
}

double atom_number(const t_atom& atom, double fallback) {
  if (atom.a_type == A_LONG) {
    return static_cast<double>(atom.a_w.w_long);
  }
  if (atom.a_type == A_FLOAT) {
    return atom.a_w.w_float;
  }
  return fallback;
}

int destination_track_for_phase_print(const t_useless_taper* x, char destination) {
  const auto& transport = x->state->engine.transport();
  const int activeTrack = transport.activeTrack;
  if (destination == 'A') {
    return activeTrack < 2 ? activeTrack : 0;
  }
  return activeTrack >= 2 ? activeTrack : 2;
}

int64_t phase_print_start_sample(const t_useless_taper* x, char destination) {
  const auto& dual = x->state->engine.dualTape();
  const size_t index = static_cast<size_t>(destination == 'A' ? 0 : 1);
  const auto& machine = dual.machines[index];
  if (machine.loopEnabled && machine.loopEndSample > machine.loopStartSample) {
    return machine.loopStartSample;
  }
  return machine.playheadSample;
}

int64_t phase_print_source_start_sample(const t_useless_taper* x, char source) {
  const auto& dual = x->state->engine.dualTape();
  const size_t index = static_cast<size_t>(source == 'A' ? 0 : 1);
  return dual.machines[index].playheadSample;
}

int64_t normal_transport_rewind_sample(const t_useless_taper* x) {
  const auto& transport = x->state->engine.transport();
  return transport.loopEnabled && transport.loopEndSample > transport.loopStartSample ? transport.loopStartSample : 0;
}

void settle_record_transport_and_rewind(t_useless_taper* x) {
  if (!x->state->engine.dualTape().enabled) {
    const auto transport = x->state->engine.transport();
    if (transport.motorEnabled || transport.motionActive) {
      static_cast<void>(x->state->engine.stop());
    }
    if (x->state->engine.transport().motionActive) {
      static_cast<void>(x->state->engine.stop());
    }
  }
  static_cast<void>(x->state->engine.seek(normal_transport_rewind_sample(x)));
}

double clamped_normal_scrub_sample(const t_useless_taper* x, double sample) {
  const auto& transport = x->state->engine.transport();
  if (!transport.loopEnabled || transport.loopEndSample <= transport.loopStartSample) {
    return std::max(0.0, std::min(sample, static_cast<double>(x->state->engine.tapeLengthSamples())));
  }
  if (sample < static_cast<double>(transport.loopStartSample)) {
    return static_cast<double>(transport.loopStartSample);
  }
  if (sample > static_cast<double>(transport.loopEndSample)) {
    return static_cast<double>(transport.loopEndSample);
  }
  return sample;
}

double clamped_machine_scrub_sample(const t_useless_taper* x, char machineId, double sample) {
  const auto& dual = x->state->engine.dualTape();
  const auto& machine = dual.machines[static_cast<size_t>(machineId == 'B' ? 1 : 0)];
  if (!machine.loopEnabled || machine.loopEndSample <= machine.loopStartSample) {
    return std::max(0.0, std::min(sample, static_cast<double>(x->state->engine.tapeLengthSamples() - 1)));
  }
  if (sample < static_cast<double>(machine.loopStartSample)) {
    return static_cast<double>(machine.loopStartSample);
  }
  if (sample > static_cast<double>(machine.loopEndSample)) {
    return static_cast<double>(std::min<int64_t>(machine.loopEndSample, x->state->engine.tapeLengthSamples() - 1));
  }
  return sample;
}

bool try_commit_record(t_useless_taper* x, const char* command) {
  if (x->state->engine.liveUiSnapshot().resample.active) {
    int take_id = 0;
    const auto result = x->state->engine.commitResample(&take_id);
    post_result(x, result, command);
    if (result.ok()) {
      clear_record_runtime(x->state);
      object_post(reinterpret_cast<t_object*>(x), "resampled take %d", take_id);
      useless_taper_snapshot(x);
      return true;
    }
    return result.code != ErrorCode::InvalidState;
  }
  int take_id = 0;
  const bool was_resampling = x->state->resample.active;
  const int final_resample_direction = x->state->resample.direction;
  const double final_resample_speed = x->state->resample.speed;
  const auto result = x->state->engine.stopRecord(&take_id);
  if (result.code == ErrorCode::InvalidState) {
    return false;
  }
  if (result.code == ErrorCode::ZeroLengthTake) {
    settle_record_transport_and_rewind(x);
    clear_record_runtime(x->state);
    restore_resample_transport(x, was_resampling, final_resample_direction, final_resample_speed);
    object_post(reinterpret_cast<t_object*>(x), "record canceled: no audio captured");
    clear_transfer_state(x);
    useless_taper_snapshot(x);
    return true;
  }
  post_result(x, result, command);
  if (take_id > 0) {
    const float recordedPeak = x->state->record_peak;
    clear_record_runtime(x->state);
    restore_resample_transport(x, was_resampling, final_resample_direction, final_resample_speed);
    settle_record_transport_and_rewind(x);
    object_post(reinterpret_cast<t_object*>(x), "recorded take %d peak %.4f", take_id, recordedPeak);
    clear_transfer_state(x);
    useless_taper_snapshot(x);
  }
  return true;
}

int64_t record_preview_playhead(const t_useless_taper* x, int track) {
  const auto& resample = x->state->engine.core().resample();
  if (resample.active && track == resample.targetTrack) {
    return static_cast<int64_t>(std::llround(resample.writeSample));
  }
  const auto& dualTape = x->state->engine.dualTape();
  if (dualTape.enabled) {
    const size_t machineIndex = static_cast<size_t>(track < 2 ? 0 : 1);
    return dualTape.machines[machineIndex].playheadSample;
  }
  return x->state->engine.transport().playheadSample;
}

void useless_taper_play(t_useless_taper* x) {
  const auto result = x->state->engine.play();
  post_result(x, result, "play");
  if (result.ok()) {
    const auto snap = x->state->engine.uiSnapshot();
    object_post(reinterpret_cast<t_object*>(x),
                "play from %lld with %d takes",
                static_cast<long long>(snap.transport.playheadSample),
                snap.takeCount);
  }
}

void useless_taper_stop(t_useless_taper* x) {
  if (cancel_transfer_prepare(x)) {
    return;
  }
  if (try_commit_record(x, "stop")) {
    return;
  }
  if (x->state->engine.dualTape().enabled) {
    const auto result = x->state->engine.stop();
    static_cast<void>(post_result_and_snapshot(x, result, "stop"));
    return;
  }
  const auto transport = x->state->engine.transport();
  const auto& dualTape = x->state->engine.dualTape();
  if (dualTape.enabled) {
    const auto result = x->state->engine.stop();
    static_cast<void>(post_result_and_snapshot(x, result, "stop"));
    return;
  }
  if (transport.isPlaying || transport.motionActive) {
    static_cast<void>(post_result_and_snapshot(x, x->state->engine.stop(), "stop"));
    return;
  }
  const auto result = x->state->engine.seek(normal_transport_rewind_sample(x));
  post_result(x, result, "stop/rewind");
  if (result.ok()) {
    object_post(reinterpret_cast<t_object*>(x), "rewound to start");
  }
}

void useless_taper_reverse(t_useless_taper* x, long enabled) {
  if (x->state->engine.liveUiSnapshot().resample.active) {
    static_cast<void>(post_result_and_snapshot(x, x->state->engine.setResampleReadDirection(enabled != 0 ? -1 : 1), "reverse"));
    return;
  }
  static_cast<void>(post_control_command_and_snapshot(
      x, control_command_direction(ControlCommandType::SetTransportDirection, enabled != 0 ? -1 : 1), "reverse"));
}

void useless_taper_direction(t_useless_taper* x, long direction) {
  if (x->state->engine.liveUiSnapshot().resample.active) {
    static_cast<void>(
        post_result_and_snapshot(x, x->state->engine.setResampleReadDirection(static_cast<int>(direction)), "direction"));
    return;
  }
  static_cast<void>(post_control_command_and_snapshot(
      x, control_command_direction(ControlCommandType::SetTransportDirection, static_cast<int>(direction)), "direction"));
}

void useless_taper_speed(t_useless_taper* x, double speed) {
  const double transport_speed = speed == 0.0 ? 1.0 : speed;
  if (x->state->engine.liveUiSnapshot().resample.active) {
    static_cast<void>(post_result_and_snapshot(x, x->state->engine.setResampleReadSpeed(transport_speed), "speed"));
    return;
  }
  static_cast<void>(post_control_command_and_snapshot(
      x, control_command_value(ControlCommandType::SetTransportSpeed, transport_speed), "speed"));
}

void useless_taper_seek(t_useless_taper* x, long sample) {
  if (x->state->engine.liveUiSnapshot().resample.active) {
    post_result(x, x->state->engine.setResampleReadHead(static_cast<double>(sample)), "resample_read_seek");
    return;
  }
  ControlCommand command;
  command.type = ControlCommandType::SeekPlayhead;
  command.sample = sample;
  static_cast<void>(post_control_command_and_snapshot(x, command, "seek"));
}

void useless_taper_scrub(t_useless_taper* x, double sample) {
  const auto& resample = x->state->engine.core().resample();
  if (resample.active && x->state->resample_capture_running) {
    if (!x->state->resample_scrub_active) {
      x->state->resample_scrub_restore_speed = resample.readSpeed;
      static_cast<void>(x->state->engine.setResampleReadSpeedRealtime(0.0));
    }
    x->state->resample_scrub_active = true;
    static_cast<void>(x->state->engine.setResampleReadHeadRealtime(sample));
    set_scrub_target(x, sample, resample.sourceTrackMask);
    emit_realtime_ui_state(x);
    return;
  }
  if (!x->state->scrub_active) {
    x->state->scrub_resume_transport = !x->state->engine.dualTape().enabled && x->state->engine.transport().isPlaying;
    if (x->state->scrub_resume_transport) {
      static_cast<void>(x->state->engine.stop());
    }
  }
  const double clampedSample = clamped_normal_scrub_sample(x, sample);
  const auto result = x->state->engine.seek(static_cast<int64_t>(std::llround(clampedSample)));
  post_result(x, result, "scrub");
  if (!result.ok()) {
    if (x->state->scrub_resume_transport) {
      static_cast<void>(x->state->engine.play());
    }
    x->state->scrub_resume_transport = false;
    return;
  }
  set_scrub_target(x, clampedSample, 0x0f);
}

void useless_taper_scrub_end(t_useless_taper* x) {
  if (x->state->resample_scrub_active) {
    static_cast<void>(x->state->engine.setResampleReadSpeed(x->state->resample_scrub_restore_speed));
  }
  x->state->resample_scrub_active = false;
  x->state->resample_scrub_restore_speed = 1.0;
  if (x->state->scrub_active && !x->state->engine.core().resample().active) {
    const int64_t finalSample = static_cast<int64_t>(std::llround(x->state->scrub_target));
    if (x->state->engine.dualTape().enabled) {
      const char machine = scrub_machine_from_mask(x->state->scrub_source_mask);
      if (machine == 'A' || machine == 'B') {
        static_cast<void>(x->state->engine.seekMachine(machine, finalSample));
      }
    } else {
      static_cast<void>(x->state->engine.seek(finalSample));
    }
    if (x->state->scrub_resume_transport) {
      static_cast<void>(x->state->engine.play());
    }
  }
  x->state->scrub_active = false;
  x->state->scrub_resume_transport = false;
  x->state->scrub_initialized = false;
  x->state->scrub_velocity = 0.0;
  x->state->scrub_target_gain = 0.0;
}

void useless_taper_keyboard_shuttle(t_useless_taper* x, long direction, double speed) {
  const int shuttleDirection = direction < 0 ? -1 : 1;
  const double shuttleSpeed = speed > 0.0 ? speed : 1.0;
  ControlCommand command = control_command_value(ControlCommandType::BeginKeyboardShuttle, shuttleSpeed);
  command.direction = shuttleDirection;
  static_cast<void>(post_control_command_and_snapshot(x, command, "keyboard_shuttle"));
}

void useless_taper_keyboard_shuttle_end(t_useless_taper* x) {
  static_cast<void>(
      post_control_command_and_snapshot(x, control_command(ControlCommandType::EndKeyboardShuttle), "keyboard_shuttle_end"));
}

void useless_taper_loop(t_useless_taper* x, long enabled, long start, long end) {
  ControlCommand command;
  command.type = ControlCommandType::SetLoop;
  command.value = enabled != 0 ? 1.0 : 0.0;
  command.sample = start;
  command.endSample = end;
  static_cast<void>(post_control_command_and_snapshot(x, command, "loop"));
}

void useless_taper_loop_toggle(t_useless_taper* x) {
  static_cast<void>(post_control_command_and_snapshot(x, control_command(ControlCommandType::ToggleLoop), "loop_toggle"));
}

void useless_taper_loop_edit_begin(t_useless_taper* x, long mode, long sample) {
  const auto result = x->state->engine.beginLoopEdit(static_cast<int>(mode), sample);
  static_cast<void>(post_result_and_snapshot(x, result, "loop_edit_begin"));
}

void useless_taper_loop_edit_update(t_useless_taper* x, long sample) {
  const auto result = x->state->engine.updateLoopEdit(sample);
  static_cast<void>(post_result_and_snapshot(x, result, "loop_edit_update"));
}

void useless_taper_loop_edit_end(t_useless_taper* x) {
  const auto result = x->state->engine.endLoopEdit();
  static_cast<void>(post_result_and_snapshot(x, result, "loop_edit_end"));
}

void useless_taper_loop_nudge(t_useless_taper* x, t_symbol* target_symbol, long direction, long grid_denominator) {
  const std::string target = target_symbol != nullptr && target_symbol->s_name != nullptr ? target_symbol->s_name : "move";
  ControlCommand command;
  command.type = ControlCommandType::NudgeLoop;
  command.direction = direction < 0 ? -1 : 1;
  command.gridDenominator = static_cast<int>(grid_denominator);
  command.loopNudgeTarget = target == "start" ? useless_taper::LoopNudgeTarget::Start
                           : target == "end" ? useless_taper::LoopNudgeTarget::End
                                             : useless_taper::LoopNudgeTarget::Move;
  static_cast<void>(post_control_command_and_snapshot(x, command, "loop_nudge"));
}

void useless_taper_dual(t_useless_taper* x, long enabled) {
  static_cast<void>(
      post_control_command_and_snapshot(x, control_command_value(ControlCommandType::SetDualMode, enabled != 0 ? 1.0 : 0.0), "dual"));
}

void useless_taper_machine_play(t_useless_taper* x, t_symbol* machine_symbol, long playing) {
  const char machine = machine_id_from_symbol(machine_symbol);
  ControlCommand command;
  command.type = playing != 0 ? ControlCommandType::SetMachinePlay : ControlCommandType::StopMachine;
  command.machineId = machine;
  command.value = playing != 0 ? 1.0 : 0.0;
  static_cast<void>(post_control_command_and_snapshot(x, command, "machine_play"));
}

void useless_taper_machine_seek(t_useless_taper* x, t_symbol* machine_symbol, long sample) {
  const char machine = machine_id_from_symbol(machine_symbol);
  const double clampedSample = clamped_machine_scrub_sample(x, machine, static_cast<double>(sample));
  ControlCommand command;
  command.type = ControlCommandType::SeekMachine;
  command.machineId = machine;
  command.sample = static_cast<int64_t>(std::llround(clampedSample));
  const auto result = x->state->engine.applyControlCommand(command);
  static_cast<void>(post_result_then(x, result, "machine_seek", [=]() {
    const uint8_t sourceMask = machine == 'A' ? 0x03 : machine == 'B' ? 0x0c : 0x0f;
    set_scrub_target(x, clampedSample, sourceMask);
    useless_taper_snapshot(x);
  }));
}

void useless_taper_machine_speed(t_useless_taper* x, t_symbol* machine_symbol, double speed) {
  const char machine = machine_id_from_symbol(machine_symbol);
  const double resolvedSpeed = speed == 0.0 ? 1.0 : speed;
  const auto& resample = x->state->engine.core().resample();
  if (resample.active && resample.sourceMachineId == machine) {
    static_cast<void>(post_result_and_snapshot(x, x->state->engine.setResampleReadSpeed(resolvedSpeed), "machine_speed"));
    return;
  }
  ControlCommand command;
  command.type = ControlCommandType::SetMachineSpeed;
  command.machineId = machine;
  command.value = resolvedSpeed;
  static_cast<void>(post_control_command_and_snapshot(x, command, "machine_speed"));
}

void useless_taper_machine_direction(t_useless_taper* x, t_symbol* machine_symbol, long direction) {
  const char machine = machine_id_from_symbol(machine_symbol);
  const int resolvedDirection = static_cast<int>(direction);
  const auto& resample = x->state->engine.core().resample();
  if (resample.active && resample.sourceMachineId == machine) {
    static_cast<void>(post_result_and_snapshot(x, x->state->engine.setResampleReadDirection(resolvedDirection), "machine_direction"));
    return;
  }
  ControlCommand command;
  command.type = ControlCommandType::SetMachineDirection;
  command.machineId = machine;
  command.direction = resolvedDirection;
  static_cast<void>(post_control_command_and_snapshot(x, command, "machine_direction"));
}

void useless_taper_machine_reverse(t_useless_taper* x, t_symbol* machine_symbol, long enabled) {
  const char machine = machine_id_from_symbol(machine_symbol);
  const int direction = enabled != 0 ? -1 : 1;
  const auto& resample = x->state->engine.core().resample();
  if (resample.active && resample.sourceMachineId == machine) {
    static_cast<void>(post_result_and_snapshot(x, x->state->engine.setResampleReadDirection(direction), "machine_reverse"));
    return;
  }
  ControlCommand command;
  command.type = ControlCommandType::SetMachineDirection;
  command.machineId = machine;
  command.direction = direction;
  static_cast<void>(post_control_command_and_snapshot(x, command, "machine_reverse"));
}

void useless_taper_machine_sync(t_useless_taper* x, t_symbol* target_symbol, t_symbol* source_symbol) {
  ControlCommand command;
  command.type = ControlCommandType::SyncMachine;
  command.machineId = machine_id_from_symbol(target_symbol);
  command.sourceMachineId = machine_id_from_symbol(source_symbol);
  static_cast<void>(post_control_command_and_snapshot(x, command, "machine_sync"));
}

void useless_taper_machine_resync(t_useless_taper* x, t_symbol* target_symbol, t_symbol* source_symbol) {
  ControlCommand command;
  command.type = ControlCommandType::ResyncMachine;
  command.machineId = machine_id_from_symbol(target_symbol);
  command.sourceMachineId = machine_id_from_symbol(source_symbol);
  static_cast<void>(post_control_command_and_snapshot(x, command, "machine_resync"));
}

void useless_taper_machine_drift(t_useless_taper* x, t_symbol* target_symbol, t_symbol* source_symbol, long offset_samples) {
  ControlCommand command;
  command.type = ControlCommandType::SetMachineDrift;
  command.machineId = machine_id_from_symbol(target_symbol);
  command.sourceMachineId = machine_id_from_symbol(source_symbol);
  command.sample = static_cast<int64_t>(offset_samples);
  static_cast<void>(post_control_command_and_snapshot(x, command, "machine_drift"));
}

void useless_taper_machine_drift_ms(t_useless_taper* x, t_symbol* target_symbol, t_symbol* source_symbol, double offset_ms) {
  const auto offset_samples =
      static_cast<int64_t>(std::llround(offset_ms * static_cast<double>(x->state->engine.sampleRate()) / 1000.0));
  ControlCommand command;
  command.type = ControlCommandType::SetMachineDrift;
  command.machineId = machine_id_from_symbol(target_symbol);
  command.sourceMachineId = machine_id_from_symbol(source_symbol);
  command.sample = offset_samples;
  static_cast<void>(post_control_command_and_snapshot(x, command, "machine_drift_ms"));
}

void useless_taper_machine_drift_clear(t_useless_taper* x) {
  static_cast<void>(
      post_control_command_and_snapshot(x, control_command(ControlCommandType::ClearMachineDrift), "machine_drift_clear"));
}

void useless_taper_phase_print(t_useless_taper* x, t_symbol*, long argc, t_atom* argv) {
  bool hasToggleValue = false;
  bool toggleWantsActive = true;
  int argOffset = 0;
  if (argc > 0 && argv != nullptr && atom_is_number(argv[0])) {
    hasToggleValue = true;
    toggleWantsActive = atom_number(argv[0], 0.0) != 0.0;
    argOffset = 1;
  }
  if (x->state->phase_print.active) {
    if (hasToggleValue && toggleWantsActive) {
      PhasePrintUiState view = x->state->phase_print.view;
      if (argc - argOffset >= 2 && argv != nullptr && atom_is_symbol(argv[argOffset]) && atom_is_symbol(argv[argOffset + 1])) {
        const char source = machine_id_from_symbol(argv[argOffset].a_w.w_sym);
        const char destination = machine_id_from_symbol(argv[argOffset + 1].a_w.w_sym);
        if (source == x->state->phase_print.sourceMachineId && destination == x->state->phase_print.destinationMachineId) {
          if (argc > argOffset + 2 && atom_is_symbol(argv[argOffset + 2])) {
            view.waveform = phase_waveform_from_symbol(argv[argOffset + 2].a_w.w_sym);
          }
          if (argc > argOffset + 3 && atom_is_number(argv[argOffset + 3])) {
            view.valueAMs = atom_number(argv[argOffset + 3], view.valueAMs);
          }
          if (argc > argOffset + 4 && atom_is_number(argv[argOffset + 4])) {
            view.valueBMs = atom_number(argv[argOffset + 4], view.valueBMs);
          }
          if (argc > argOffset + 5 && atom_is_number(argv[argOffset + 5])) {
            view.cycleMs = std::max(1.0, atom_number(argv[argOffset + 5], view.cycleMs));
          }
          if (argc > argOffset + 6 && atom_is_number(argv[argOffset + 6])) {
            view.depth = std::max(0.0, std::min(1.0, atom_number(argv[argOffset + 6], view.depth)));
          }
          x->state->phase_print.view = view;
          x->state->phase_print_ui = view;
          static_cast<void>(x->state->engine.updatePhasePrintPreview(view.waveform,
                                                                     view.valueAMs,
                                                                     view.valueBMs,
                                                                     std::max<int64_t>(1, ms_to_samples(x, view.cycleMs)),
                                                                     view.depth,
                                                                     PhasePrintTarget::ReadSpeed));
        }
      }
      emit_phase_print_view(x);
      return;
    }
    PhasePrintRuntimeState runtime = x->state->phase_print;
    const int64_t elapsedFrames =
        std::max<int64_t>(1, x->state->engine.liveUiSnapshot().phasePrintPreview.elapsedSamples);
    int64_t lengthSamples = elapsedFrames;
    if (runtime.startSample + lengthSamples > x->state->engine.tapeLengthSamples()) {
      lengthSamples = std::max<int64_t>(0, x->state->engine.tapeLengthSamples() - runtime.startSample);
    }
    const int64_t cycleSamples = std::max<int64_t>(1, ms_to_samples(x, runtime.view.cycleMs));
    int takeId = 0;
    const auto result = x->state->engine.phasePrint(runtime.sourceMachineId,
                                                   runtime.destinationMachineId,
                                                   runtime.destinationTrack,
                                                   runtime.startSample,
                                                   runtime.sourceStartSample,
                                                   lengthSamples,
                                                   runtime.view.waveform,
                                                   runtime.view.valueAMs,
                                                   runtime.view.valueBMs,
                                                   cycleSamples,
                                                   runtime.view.depth,
                                                   PhasePrintTarget::ReadSpeed,
                                                   &takeId);
    static_cast<void>(x->state->engine.setPhaseEnabled(false));
    static_cast<void>(x->state->engine.clearPhasePrintPreview());
    static_cast<void>(x->state->engine.setMachinePlay(runtime.sourceMachineId, runtime.sourceWasPlaying));
    static_cast<void>(x->state->engine.setMachinePlay(runtime.destinationMachineId, runtime.destinationWasPlaying));
    x->state->phase_print = {};
    static_cast<void>(post_result_then(x, result, "phase_print stop", [&]() {
      object_post(reinterpret_cast<t_object*>(x),
                  "phase print committed %c>%c take %d length %lld",
                  runtime.sourceMachineId,
                  runtime.destinationMachineId,
                  takeId,
                  static_cast<long long>(lengthSamples));
      useless_taper_snapshot(x);
    }));
    return;
  }
  if (hasToggleValue && !toggleWantsActive) {
    PhasePrintUiState view = x->state->phase_print_ui;
    if (argc - argOffset >= 2 && argv != nullptr && atom_is_symbol(argv[argOffset]) && atom_is_symbol(argv[argOffset + 1])) {
      const char source = machine_id_from_symbol(argv[argOffset].a_w.w_sym);
      const char destination = machine_id_from_symbol(argv[argOffset + 1].a_w.w_sym);
      if (source != '\0' && destination != '\0' && source != destination) {
        view.sourceMachineId = source;
        view.destinationMachineId = destination;
        if (argc > argOffset + 2 && atom_is_symbol(argv[argOffset + 2])) {
          view.waveform = phase_waveform_from_symbol(argv[argOffset + 2].a_w.w_sym);
        }
        if (argc > argOffset + 3 && atom_is_number(argv[argOffset + 3])) {
          view.valueAMs = atom_number(argv[argOffset + 3], view.valueAMs);
        }
        if (argc > argOffset + 4 && atom_is_number(argv[argOffset + 4])) {
          view.valueBMs = atom_number(argv[argOffset + 4], view.valueBMs);
        }
        if (argc > argOffset + 5 && atom_is_number(argv[argOffset + 5])) {
          view.cycleMs = std::max(1.0, atom_number(argv[argOffset + 5], view.cycleMs));
        }
        if (argc > argOffset + 6 && atom_is_number(argv[argOffset + 6])) {
          view.depth = std::max(0.0, std::min(1.0, atom_number(argv[argOffset + 6], view.depth)));
        }
        x->state->phase_print_ui = view;
      }
    }
    emit_phase_print_view(x);
    return;
  }
  if (is_record_busy(x->state)) {
    object_error(reinterpret_cast<t_object*>(x), "phase_print failed: stop recording first");
    return;
  }
  if (argc - argOffset < 2 || argv == nullptr || !atom_is_symbol(argv[argOffset]) || !atom_is_symbol(argv[argOffset + 1])) {
    object_error(reinterpret_cast<t_object*>(x),
                 "phase_print failed: expected source destination [waveform] [value_a_ms] [value_b_ms] [cycle_ms] [depth] [length_ms]");
    return;
  }

  const char source = machine_id_from_symbol(argv[argOffset].a_w.w_sym);
  const char destination = machine_id_from_symbol(argv[argOffset + 1].a_w.w_sym);
  if (source == '\0' || destination == '\0' || source == destination) {
    object_error(reinterpret_cast<t_object*>(x), "phase_print failed: source and destination must be A/B and different");
    return;
  }

  PhasePrintUiState view = x->state->phase_print_ui;
  view.sourceMachineId = source;
  view.destinationMachineId = destination;
  if (argc > argOffset + 2 && atom_is_symbol(argv[argOffset + 2])) {
    view.waveform = phase_waveform_from_symbol(argv[argOffset + 2].a_w.w_sym);
  }
  if (argc > argOffset + 3 && atom_is_number(argv[argOffset + 3])) {
    view.valueAMs = atom_number(argv[argOffset + 3], view.valueAMs);
  }
  if (argc > argOffset + 4 && atom_is_number(argv[argOffset + 4])) {
    view.valueBMs = atom_number(argv[argOffset + 4], view.valueBMs);
  }
  if (argc > argOffset + 5 && atom_is_number(argv[argOffset + 5])) {
    view.cycleMs = std::max(1.0, atom_number(argv[argOffset + 5], view.cycleMs));
  }
  if (argc > argOffset + 6 && atom_is_number(argv[argOffset + 6])) {
    view.depth = std::max(0.0, std::min(1.0, atom_number(argv[argOffset + 6], view.depth)));
  }
  int64_t startSample = phase_print_start_sample(x, destination);
  int64_t sourceStartSample = phase_print_source_start_sample(x, source);
  const int destinationTrack = destination_track_for_phase_print(x, destination);
  const auto& dual = x->state->engine.dualTape();
  if (!dual.enabled) {
    object_error(reinterpret_cast<t_object*>(x), "phase_print failed: enable Dual Tape Mode first");
    return;
  }
  const size_t sourceIndex = static_cast<size_t>(source == 'A' ? 0 : 1);
  const size_t destinationIndex = static_cast<size_t>(destination == 'A' ? 0 : 1);
  const bool sourceWasPlaying = dual.machines[sourceIndex].isPlaying;
  const bool destinationWasPlaying = dual.machines[destinationIndex].isPlaying;
  const auto result = x->state->engine.setPhaseEnabled(false);
  static_cast<void>(post_result_then(x, result, "phase_print start", [&]() {
    const int64_t cycleSamples = std::max<int64_t>(1, ms_to_samples(x, view.cycleMs));
    static_cast<void>(x->state->engine.beginPhasePrintPreview(source,
                                                             destination,
                                                             destinationTrack,
                                                             startSample,
                                                             sourceStartSample,
                                                             view.waveform,
                                                             view.valueAMs,
                                                             view.valueBMs,
                                                             cycleSamples,
                                                             view.depth,
                                                             PhasePrintTarget::ReadSpeed));
    x->state->phase_print_ui = view;
    x->state->phase_print.active = true;
    x->state->phase_print.sourceMachineId = source;
    x->state->phase_print.destinationMachineId = destination;
    x->state->phase_print.destinationTrack = destinationTrack;
    x->state->phase_print.startSample = startSample;
    x->state->phase_print.sourceStartSample = sourceStartSample;
    x->state->phase_print.sourceWasPlaying = sourceWasPlaying;
    x->state->phase_print.destinationWasPlaying = destinationWasPlaying;
    x->state->phase_print.view = view;
    object_post(reinterpret_cast<t_object*>(x),
                "phase print started %c>%c on T%d",
                source,
                destination,
                destinationTrack + 1);
    emit_phase_print_view(x);
    useless_taper_snapshot(x);
  }));
}

void useless_taper_machine_loop(t_useless_taper* x, t_symbol* machine_symbol, long enabled, long start, long end) {
  ControlCommand command;
  command.type = ControlCommandType::SetMachineLoop;
  command.machineId = machine_id_from_symbol(machine_symbol);
  command.value = enabled != 0 ? 1.0 : 0.0;
  command.sample = start;
  command.endSample = end;
  static_cast<void>(post_control_command_and_snapshot(x, command, "machine_loop"));
}

void useless_taper_machine_loop_toggle(t_useless_taper* x, t_symbol* machine_symbol) {
  ControlCommand command;
  command.type = ControlCommandType::ToggleMachineLoop;
  command.machineId = machine_id_from_symbol(machine_symbol);
  static_cast<void>(post_control_command_and_snapshot(x, command, "machine_loop_toggle"));
}

void useless_taper_machine_loop_edit_begin(t_useless_taper* x, t_symbol* machine_symbol, long mode, long sample) {
  const char machine = machine_id_from_symbol(machine_symbol);
  const auto result = x->state->engine.beginMachineLoopEdit(machine, static_cast<int>(mode), sample);
  post_result(x, result, "machine_loop_edit_begin");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_record(t_useless_taper* x) {
  if (try_commit_record(x, "record")) {
    return;
  }
  clear_transfer_state(x);
  const auto transport = x->state->engine.transport();
  const auto result = x->state->engine.startRecord(transport.activeTrack, transport.playheadSample);
  if (result.ok()) {
    x->state->record_peak = 0.0f;
    const int64_t previewStart = record_preview_playhead(x, transport.activeTrack);
    reset_record_preview(x, transport.activeTrack, previewStart);
  }
  post_result(x, result, "record");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_mute_record(t_useless_taper* x) {
  if (try_commit_record(x, "mute_record")) {
    return;
  }
  clear_transfer_state(x);
  const auto transport = x->state->engine.transport();
  const auto result = x->state->engine.startMuteRecord(transport.activeTrack, transport.playheadSample);
  if (result.ok()) {
    x->state->record_peak = 0.0f;
    const int activeTrack = x->state->engine.transport().activeTrack;
    const int64_t previewStart = record_preview_playhead(x, activeTrack);
    reset_record_preview(x, activeTrack, previewStart);
  }
  post_result(x, result, "mute_record");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_record_start(t_useless_taper* x, long track, long sample) {
  const auto result = x->state->engine.startRecord(static_cast<int>(track), sample);
  if (result.code == ErrorCode::InvalidState) {
    static_cast<void>(try_commit_record(x, "record_start"));
    return;
  }
  if (result.ok()) {
    x->state->record_peak = 0.0f;
    const int trackIndex = static_cast<int>(track);
    const int64_t previewStart = record_preview_playhead(x, trackIndex);
    reset_record_preview(x, trackIndex, previewStart);
  }
  post_result(x, result, "record_start");
}

void useless_taper_record_stop(t_useless_taper* x) {
  if (!try_commit_record(x, "record_stop")) {
    object_error(reinterpret_cast<t_object*>(x), "record_stop failed: %s", useless_taper::errorCodeName(ErrorCode::InvalidState));
  }
}

bool valid_file_symbol(t_useless_taper* x, t_symbol* path, const char* command) {
  if (path == nullptr || path->s_name == nullptr || path->s_name[0] == '\0') {
    object_error(reinterpret_cast<t_object*>(x), "%s failed: missing file path", command);
    return false;
  }
  return true;
}

bool split_max_path(t_useless_taper* x, t_symbol* path, const char* command, short* max_path, char* filename) {
  if (!valid_file_symbol(x, path, command) || max_path == nullptr || filename == nullptr) {
    return false;
  }
  filename[0] = '\0';
  *max_path = path_getdefault();
  const short err = path_frompathname(path->s_name, max_path, filename);
  if (err != 0 || filename[0] == '\0') {
    object_error(reinterpret_cast<t_object*>(x), "%s failed: invalid path %s (err %d)", command, path->s_name, err);
    return false;
  }
  return true;
}

bool native_path_from_symbol(t_useless_taper* x, t_symbol* path, const char* command, char* native_path) {
  short max_path = 0;
  char filename[MAX_PATH_CHARS];
  if (!split_max_path(x, path, command, &max_path, filename) || native_path == nullptr) {
    return false;
  }
  char absolute_path[MAX_PATH_CHARS];
  absolute_path[0] = '\0';
  const t_max_err abs_err = path_toabsolutesystempath(max_path, filename, absolute_path);
  if (abs_err != 0 || absolute_path[0] == '\0') {
    object_error(reinterpret_cast<t_object*>(x), "%s failed: cannot resolve %s (err %d)", command, path->s_name, static_cast<int>(abs_err));
    return false;
  }
  const short conform_err = path_nameconform(absolute_path, native_path, PATH_STYLE_NATIVE, PATH_TYPE_ABSOLUTE);
  if (conform_err != 0 || native_path[0] == '\0') {
    object_error(reinterpret_cast<t_object*>(x),
                 "%s failed: cannot conform %s (err %d)",
                 command,
                 absolute_path,
                 static_cast<int>(conform_err));
    return false;
  }
  return true;
}

std::string fallback_native_path_from_max_colon_path(const char* path) {
  if (path == nullptr) {
    return {};
  }
  const char* separator = std::strstr(path, ":/");
  if (separator == nullptr) {
    return {};
  }

  const std::string volume(path, static_cast<size_t>(separator - path));
  const std::string suffix(separator + 1);
  if (suffix.rfind("/Users/", 0) == 0 || suffix.rfind("/Applications/", 0) == 0 || suffix.rfind("/Library/", 0) == 0 ||
      suffix.rfind("/System/", 0) == 0 || suffix.rfind("/private/", 0) == 0 || suffix.rfind("/Volumes/", 0) == 0) {
    return suffix;
  }
  if (!volume.empty()) {
    return std::string("/Volumes/") + volume + suffix;
  }
  return {};
}

void useless_taper_save(t_useless_taper* x, t_symbol* path) {
  short max_path = 0;
  char filename[MAX_PATH_CHARS];
  if (!split_max_path(x, path, "save", &max_path, filename)) {
    return;
  }
  if (is_record_busy(x->state)) {
    object_error(reinterpret_cast<t_object*>(x), "save failed: stop recording first");
    return;
  }

  const std::vector<uint8_t> bytes = x->state->engine.exportProjectBytes();
  t_filehandle file = nullptr;
  const short create_err = path_createsysfile(filename, max_path, 'UTPR', &file);
  if (create_err != 0 || file == nullptr) {
    object_error(reinterpret_cast<t_object*>(x), "save failed: cannot create %s (err %d)", path->s_name, create_err);
    return;
  }

  t_ptr_size count = static_cast<t_ptr_size>(bytes.size());
  const t_max_err write_err = sysfile_write(file, &count, bytes.data());
  const t_max_err eof_err = sysfile_seteof(file, count);
  sysfile_close(file);
  if (write_err != 0 || eof_err != 0 || count != static_cast<t_ptr_size>(bytes.size())) {
    object_error(reinterpret_cast<t_object*>(x),
                 "save failed: cannot write %s (write err %d eof err %d)",
                 path->s_name,
                 static_cast<int>(write_err),
                 static_cast<int>(eof_err));
    return;
  }
  object_post(reinterpret_cast<t_object*>(x), "saved %zu bytes to %s", bytes.size(), path->s_name);
}

void useless_taper_load(t_useless_taper* x, t_symbol* path) {
  short max_path = 0;
  char filename[MAX_PATH_CHARS];
  if (!split_max_path(x, path, "load", &max_path, filename)) {
    return;
  }
  if (is_record_busy(x->state)) {
    object_error(reinterpret_cast<t_object*>(x), "load failed: stop recording first");
    return;
  }

  t_filehandle file = nullptr;
  const short open_err = path_opensysfile(filename, max_path, &file, READ_PERM);
  if (open_err != 0 || file == nullptr) {
    object_error(reinterpret_cast<t_object*>(x), "load failed: cannot open %s (err %d)", path->s_name, open_err);
    return;
  }

  t_ptr_size file_size = 0;
  t_max_err size_err = sysfile_geteof(file, &file_size);
  std::vector<uint8_t> bytes(static_cast<size_t>(std::max<t_ptr_size>(0, file_size)));
  t_ptr_size read_count = file_size;
  const t_max_err read_err = bytes.empty() ? 0 : sysfile_read(file, &read_count, bytes.data());
  sysfile_close(file);
  if (size_err != 0 || read_err != 0 || read_count != file_size) {
    object_error(reinterpret_cast<t_object*>(x),
                 "load failed: cannot read %s (size err %d read err %d)",
                 path->s_name,
                 static_cast<int>(size_err),
                 static_cast<int>(read_err));
    return;
  }

  const auto result = x->state->engine.restoreProjectBytes(bytes);
  post_result(x, result, "load");
  if (!result.ok()) {
    return;
  }
  clear_record_runtime(x->state);
  x->state->scrub_active = false;
  x->state->scrub_initialized = false;
  clear_transfer_state(x);
  object_post(reinterpret_cast<t_object*>(x), "loaded %zu bytes from %s", bytes.size(), path->s_name);
  useless_taper_snapshot(x);
}

void useless_taper_import_buffer(t_useless_taper* x, t_symbol* buffer_name) {
  if (buffer_name == nullptr || buffer_name == gensym("")) {
    object_error(reinterpret_cast<t_object*>(x), "import_buffer failed: missing buffer name");
    return;
  }
  if (is_record_busy(x->state)) {
    object_error(reinterpret_cast<t_object*>(x), "import_buffer failed: stop recording first");
    return;
  }

  t_buffer_ref* ref = buffer_ref_new(reinterpret_cast<t_object*>(x), buffer_name);
  if (ref == nullptr || !buffer_ref_exists(ref)) {
    if (ref != nullptr) {
      object_free(ref);
    }
    object_error(reinterpret_cast<t_object*>(x), "import_buffer failed: buffer~ %s not found", buffer_name->s_name);
    return;
  }

  t_buffer_obj* buffer = buffer_ref_getobject(ref);
  float* samples = buffer_locksamples(buffer);
  const long source_frames = static_cast<long>(buffer_getframecount(buffer));
  const long channels = static_cast<long>(buffer_getchannelcount(buffer));
  const double buffer_sample_rate = static_cast<double>(buffer_getsamplerate(buffer));
  const double engine_sample_rate = static_cast<double>(x->state->engine.sampleRate());
  if (samples == nullptr || source_frames <= 0 || channels <= 0) {
    if (samples != nullptr) {
      buffer_unlocksamples(buffer);
    }
    object_free(ref);
    object_error(reinterpret_cast<t_object*>(x), "import_buffer failed: buffer~ %s has no audio", buffer_name->s_name);
    return;
  }

  const double source_rate = buffer_sample_rate > 0.0 ? buffer_sample_rate : engine_sample_rate;
  const int64_t output_frames =
      std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(source_frames) * engine_sample_rate / source_rate)));
  useless_taper::StereoBuffer audio;
  audio.left.resize(static_cast<size_t>(output_frames), 0.0f);
  audio.right.resize(static_cast<size_t>(output_frames), 0.0f);

  for (int64_t frame = 0; frame < output_frames; ++frame) {
    const double source_position = static_cast<double>(frame) * source_rate / engine_sample_rate;
    const long frame0 = std::max<long>(0, std::min<long>(source_frames - 1, static_cast<long>(std::floor(source_position))));
    const long frame1 = std::max<long>(0, std::min<long>(source_frames - 1, frame0 + 1));
    const float frac = static_cast<float>(source_position - std::floor(source_position));
    const long base0 = frame0 * channels;
    const long base1 = frame1 * channels;
    const float left0 = samples[base0];
    const float left1 = samples[base1];
    const float right0 = channels > 1 ? samples[base0 + 1] : left0;
    const float right1 = channels > 1 ? samples[base1 + 1] : left1;
    audio.left[static_cast<size_t>(frame)] = left0 + (left1 - left0) * frac;
    audio.right[static_cast<size_t>(frame)] = right0 + (right1 - right0) * frac;
  }

  buffer_unlocksamples(buffer);
  object_free(ref);

  int take_id = 0;
  const auto transport = x->state->engine.transport();
  const auto result =
      x->state->engine.importAudioToTrack(audio, transport.activeTrack, transport.playheadSample, true, &take_id);
  post_result(x, result, "import_buffer");
  if (result.ok()) {
    object_post(reinterpret_cast<t_object*>(x),
                "imported buffer~ %s as take %d on T%d",
                buffer_name->s_name,
                take_id,
                transport.activeTrack + 1);
    useless_taper_snapshot(x);
  }
}

void useless_taper_import_audio(t_useless_taper* x, t_symbol* path) {
  if (is_record_busy(x->state)) {
    object_error(reinterpret_cast<t_object*>(x), "import_audio failed: stop recording first");
    return;
  }

  char native_path[MAX_PATH_CHARS];
  native_path[0] = '\0';
  if (!native_path_from_symbol(x, path, "import_audio", native_path)) {
    return;
  }

  useless_taper::StereoBuffer audio;
  std::string decode_path = native_path;
  auto load_result = useless_taper::loadAudioFileAsStereo(decode_path, x->state->engine.sampleRate(), &audio);
  if (!load_result.ok()) {
    const std::string fallback_path = fallback_native_path_from_max_colon_path(path != nullptr ? path->s_name : nullptr);
    if (!fallback_path.empty() && fallback_path != decode_path) {
      decode_path = fallback_path;
      load_result = useless_taper::loadAudioFileAsStereo(decode_path, x->state->engine.sampleRate(), &audio);
    }
  }
  post_result(x, load_result, "import_audio decode");
  if (!load_result.ok()) {
    object_error(reinterpret_cast<t_object*>(x), "import_audio failed: unsupported or unreadable audio file %s", decode_path.c_str());
    return;
  }

  int take_id = 0;
  const auto transport = x->state->engine.transport();
  const auto import_result =
      x->state->engine.importAudioToTrack(audio, transport.activeTrack, transport.playheadSample, true, &take_id);
  post_result(x, import_result, "import_audio");
  if (import_result.ok()) {
    object_post(reinterpret_cast<t_object*>(x),
                "imported %lld frames as take %d on T%d",
                static_cast<long long>(audio.left.size()),
                take_id,
                transport.activeTrack + 1);
    useless_taper_snapshot(x);
  }
}

void useless_taper_request_waveform(t_useless_taper* x, long take_id, long start_sample, long length_samples, long bin_count) {
  const int bins = static_cast<int>(std::max<long>(1, std::min<long>(2048, bin_count)));
  std::vector<float> peaks;
  const auto result =
      x->state->engine.waveformForTakeView(static_cast<int>(take_id), start_sample, length_samples, bins, &peaks);
  if (!result.ok()) {
    return;
  }

  std::vector<t_atom> atoms(static_cast<size_t>(4 + bins));
  atom_setlong(&atoms[0], take_id);
  atom_setlong(&atoms[1], start_sample);
  atom_setlong(&atoms[2], length_samples);
  atom_setlong(&atoms[3], bins);
  for (int i = 0; i < bins; ++i) {
    atom_setfloat(&atoms[static_cast<size_t>(4 + i)], peaks[static_cast<size_t>(i)]);
  }
  outlet_anything(x->snapshot_outlet, gensym("waveform_view"), static_cast<short>(atoms.size()), atoms.data());
}

void begin_transfer_prepare(t_useless_taper* x, useless_taper::TransferMode mode) {
  const auto result = x->state->engine.beginTransfer(mode);
  post_result(x, result, transfer_command_name(mode));
  if (result.ok()) {
    emit_transfer_state(x);
  }
}

void confirm_bounce(t_useless_taper* x) {
  if (!x->state->engine.transferRangeValid()) {
    object_error(reinterpret_cast<t_object*>(x), "bounce failed: empty bounce range");
    return;
  }
  int take_id = 0;
  const auto result = x->state->engine.completeBounceTransfer(&take_id);
  static_cast<void>(post_result_then(x, result, "bounce", [&]() {
    object_post(reinterpret_cast<t_object*>(x), "bounced take %d", take_id);
    emit_transfer_state(x);
    useless_taper_snapshot(x);
  }));
}

void confirm_resample(t_useless_taper* x) {
  const auto transport = x->state->engine.transport();
  const auto& transfer = x->state->engine.transfer();
  const float probePeak = transfer_probe_peak(x->state);
  int64_t startSample = 0;
  const auto transferResult = x->state->engine.startResampleTransfer(&startSample);
  post_result(x, transferResult, "resample");
  if (!transferResult.ok()) {
    return;
  }
  start_resample_recording_runtime(x, transport, transfer.targetTrack, transfer.sourceTrackMask, startSample, probePeak);
}

void handle_transfer_button(t_useless_taper* x, useless_taper::TransferMode mode, const char* name) {
  if (!prepare_transfer_confirmation(x, mode, name)) {
    return;
  }
  if (mode == useless_taper::TransferMode::Bounce) {
    confirm_bounce(x);
  } else if (mode == useless_taper::TransferMode::Resample) {
    confirm_resample(x);
  }
}

void useless_taper_bounce(t_useless_taper* x) {
  handle_transfer_button(x, useless_taper::TransferMode::Bounce, "bounce");
}

void useless_taper_resample(t_useless_taper* x) {
  const auto snap = x->state->engine.liveUiSnapshot();
  if (snap.resample.active) {
    if (!x->state->resample_capture_running) {
      if (snap.resample.sourceTrackMask == 0) {
        object_error(reinterpret_cast<t_object*>(x), "resample failed: choose at least one source track");
        return;
      }
      x->state->resample_capture_running = true;
      reset_record_preview(x, snap.resample.targetTrack, static_cast<int64_t>(std::llround(snap.resample.writeSample)));
      object_post(reinterpret_cast<t_object*>(x), "resample capture started");
      useless_taper_snapshot(x);
      return;
    }
    int take_id = 0;
    const auto result = x->state->engine.commitResample(&take_id);
    static_cast<void>(post_result_then(x, result, "resample", [&]() {
      clear_record_runtime(x->state);
      object_post(reinterpret_cast<t_object*>(x), "resampled take %d", take_id);
      useless_taper_snapshot(x);
    }));
    return;
  }
  if (x->state->engine.transport().isRecording) {
    object_error(reinterpret_cast<t_object*>(x), "resample failed: already recording");
    return;
  }
  const int targetTrack = x->state->engine.transport().activeTrack;
  const auto result = x->state->engine.beginResample(targetTrack);
  static_cast<void>(post_result_then(x, result, "resample", [&]() {
    x->state->resample_capture_running = false;
    reset_record_preview(x, targetTrack, static_cast<int64_t>(std::llround(x->state->engine.core().resample().writeSample)));
    object_post(reinterpret_cast<t_object*>(x), "resample armed target T%d: choose source tracks", targetTrack + 1);
    useless_taper_snapshot(x);
  }));
}

void useless_taper_resample_source(t_useless_taper* x, long track, long enabled) {
  const int trackIndex = static_cast<int>(track);
  const auto snap = x->state->engine.liveUiSnapshot();
  if (!snap.resample.active) {
    object_error(reinterpret_cast<t_object*>(x), "resample_source failed: resample is not active");
    return;
  }
  if (trackIndex < 0 || trackIndex >= useless_taper::kTracks) {
    object_error(reinterpret_cast<t_object*>(x), "resample_source failed: invalid track");
    return;
  }
  const bool selected = (snap.resample.sourceTrackMask & (1u << trackIndex)) != 0;
  if (selected == (enabled != 0)) {
    useless_taper_snapshot(x);
    return;
  }
  static_cast<void>(post_result_and_snapshot(x, x->state->engine.toggleResampleSourceTrack(trackIndex), "resample_source"));
}

void useless_taper_resample_read_seek(t_useless_taper* x, double sample) {
  static_cast<void>(post_result_and_snapshot(x, x->state->engine.setResampleReadHead(sample), "resample_read_seek"));
}

void useless_taper_resample_read_speed(t_useless_taper* x, double speed) {
  static_cast<void>(post_result_and_snapshot(x, x->state->engine.setResampleReadSpeed(speed), "resample_read_speed"));
}

void useless_taper_resample_read_direction(t_useless_taper* x, long direction) {
  static_cast<void>(
      post_result_and_snapshot(x, x->state->engine.setResampleReadDirection(static_cast<int>(direction)), "resample_read_direction"));
}

void useless_taper_phase_enable(t_useless_taper* x, long enabled) {
  static_cast<void>(post_control_command_and_snapshot(
      x, control_command_value(ControlCommandType::SetLivePhaseEnabled, enabled != 0 ? 1.0 : 0.0), "phase_enable"));
}

void useless_taper_phase_assign(t_useless_taper* x, t_symbol* assignment) {
  ControlCommand command;
  command.type = ControlCommandType::SetLivePhaseAssignment;
  command.livePhaseAssignment = live_phase_assignment_from_symbol(assignment);
  static_cast<void>(post_control_command_and_snapshot(x, command, "phase_assign"));
}

void useless_taper_phase_waveform(t_useless_taper* x, t_symbol* waveform) {
  auto phase = x->state->engine.liveUiSnapshot().phase;
  phase.waveform = phase_waveform_from_symbol(waveform);
  static_cast<void>(update_live_phase_from_state(x, "phase_waveform", phase));
}

void useless_taper_phase_target(t_useless_taper* x, t_symbol* target) {
  auto phase = x->state->engine.liveUiSnapshot().phase;
  phase.target = live_phase_target_from_symbol(target);
  static_cast<void>(update_live_phase_from_state(x, "phase_target", phase));
}

void useless_taper_phase_value_a(t_useless_taper* x, double value) {
  auto phase = x->state->engine.liveUiSnapshot().phase;
  phase.valueA = value;
  static_cast<void>(update_live_phase_from_state(x, "phase_value_a", phase));
}

void useless_taper_phase_value_b(t_useless_taper* x, double value) {
  auto phase = x->state->engine.liveUiSnapshot().phase;
  phase.valueB = value;
  static_cast<void>(update_live_phase_from_state(x, "phase_value_b", phase));
}

void useless_taper_phase_cycle_ms(t_useless_taper* x, double cycleMs) {
  auto phase = x->state->engine.liveUiSnapshot().phase;
  const double currentCycleMs =
      (static_cast<double>(phase.cycleSamples) * 1000.0) / static_cast<double>(std::max<int>(1, x->state->engine.sampleRate()));
  static_cast<void>(update_live_phase(x,
                                      "phase_cycle_ms",
                                      phase.enabled,
                                      phase.assignment,
                                      phase.target,
                                      phase.waveform,
                                      phase.valueA,
                                      phase.valueB,
                                      std::isfinite(cycleMs) ? cycleMs : currentCycleMs,
                                      phase.syncMode,
                                      phase.rate,
                                      phase.depth));
}

void useless_taper_phase_sync(t_useless_taper* x, t_symbol* syncMode) {
  auto phase = x->state->engine.liveUiSnapshot().phase;
  phase.syncMode = live_phase_sync_from_symbol(syncMode);
  if (phase.syncMode == useless_taper::LivePhaseState::SyncMode::Free) {
    phase.cycleSamples = live_phase_free_cycle_samples(x, phase.rate);
  }
  static_cast<void>(update_live_phase_from_state(x, "phase_sync", phase));
}

void useless_taper_phase_rate(t_useless_taper* x, double rate) {
  auto phase = x->state->engine.liveUiSnapshot().phase;
  const double safeRate = std::isfinite(rate) ? rate : phase.rate;
  phase.rate = std::max(0.01, safeRate);
  if (phase.syncMode == useless_taper::LivePhaseState::SyncMode::Free) {
    phase.cycleSamples = live_phase_free_cycle_samples(x, phase.rate);
  }
  static_cast<void>(update_live_phase_from_state(x, "phase_rate", phase));
}

void useless_taper_phase_depth(t_useless_taper* x, double depth) {
  auto phase = x->state->engine.liveUiSnapshot().phase;
  phase.depth = depth;
  static_cast<void>(update_live_phase_from_state(x, "phase_depth", phase));
}

void useless_taper_analog_module(t_useless_taper* x, AnalogTapeModule module, long enabled, const char* command) {
  static_cast<void>(post_result_and_snapshot(x, x->state->engine.setAnalogTapeModule(module, enabled != 0), command));
}

void useless_taper_analog_color(t_useless_taper* x, long enabled) {
  useless_taper_analog_module(x, AnalogTapeModule::Color, enabled, "analog_color");
}

void useless_taper_analog_transport(t_useless_taper* x, long enabled) {
  useless_taper_analog_module(x, AnalogTapeModule::TransportPhysics, enabled, "analog_transport");
}

void useless_taper_analog_wow_flutter(t_useless_taper* x, long enabled) {
  useless_taper_analog_module(x, AnalogTapeModule::WowFlutter, enabled, "analog_wow_flutter");
}

void useless_taper_analog_generation(t_useless_taper* x, long enabled) {
  useless_taper_analog_module(x, AnalogTapeModule::GenerationLoss, enabled, "analog_generation");
}

void useless_taper_analog_noise_wear(t_useless_taper* x, long enabled) {
  useless_taper_analog_module(x, AnalogTapeModule::NoiseWear, enabled, "analog_noise_wear");
}

void useless_taper_split(t_useless_taper* x) {
  static_cast<void>(post_control_command_and_snapshot(x, control_command(ControlCommandType::Split), "split"));
}

void useless_taper_grid(t_useless_taper* x, double bpm, long beats_per_bar, long mode) {
  TapeGrid grid;
  grid.bpm = bpm;
  grid.beatsPerBar = static_cast<int>(beats_per_bar);
  grid.beatUnit = 4;
  grid.mode = grid_mode_from_long(mode);
  const int tapeId = x->state->engine.transport().activeTapeId;
  const auto result = x->state->engine.setTapeGrid(tapeId, grid);
  static_cast<void>(post_result_and_snapshot(x, result, "grid"));
}

void useless_taper_jump_grid(t_useless_taper* x, long steps, long mode) {
  (void)mode;
  ControlCommand command = control_command_direction(ControlCommandType::JumpByGridDivision, static_cast<int>(steps));
  command.gridDenominator = x->state->current_grid_division;
  static_cast<void>(post_control_command_and_snapshot(x, command, "jump_grid"));
}

void useless_taper_grid_division(t_useless_taper* x, long denominator) {
  x->state->current_grid_division = grid_division_from_long(denominator);
}

void useless_taper_split_grid(t_useless_taper* x, long denominator) {
  x->state->current_grid_division = grid_division_from_long(denominator);
  ControlCommand command;
  command.type = ControlCommandType::GridCut;
  command.gridDenominator = x->state->current_grid_division;
  static_cast<void>(post_control_command_and_snapshot(x, command, "split_grid"));
}

void useless_taper_lift(t_useless_taper* x) {
  static_cast<void>(post_control_command_and_snapshot(x, control_command(ControlCommandType::Lift), "lift"));
}

void useless_taper_drop(t_useless_taper* x) {
  static_cast<void>(post_control_command_and_snapshot(x, control_command(ControlCommandType::Drop), "drop"));
}

void useless_taper_merge_drop(t_useless_taper* x) {
  static_cast<void>(post_control_command_and_snapshot(x, control_command(ControlCommandType::MergeDrop), "merge_drop"));
}

void useless_taper_join(t_useless_taper* x) {
  static_cast<void>(post_control_command_and_snapshot(x, control_command(ControlCommandType::Join), "join"));
}

void useless_taper_reverse_region(t_useless_taper* x) {
  static_cast<void>(post_control_command_and_snapshot(x, control_command(ControlCommandType::ReverseRegion), "reverse_region"));
}

void useless_taper_normalize_region(t_useless_taper* x, double target_peak) {
  const double target = target_peak > 0.0 ? target_peak : 1.0;
  static_cast<void>(
      post_control_command_and_snapshot(x, control_command_value(ControlCommandType::NormalizeRegion, target), "normalize_region"));
}

void useless_taper_gain_region(t_useless_taper* x, double gain) {
  static_cast<void>(
      post_control_command_and_snapshot(x, control_command_value(ControlCommandType::ApplyGainRegion, gain), "gain_region"));
}

void useless_taper_track_level(t_useless_taper* x, long track, double level) {
  static_cast<void>(post_control_command_and_snapshot(
      x, control_command_track_value(ControlCommandType::SetTrackLevel, static_cast<int>(track), level), "track_level"));
}

void useless_taper_track_pan(t_useless_taper* x, long track, double pan) {
  static_cast<void>(post_control_command_and_snapshot(
      x, control_command_track_value(ControlCommandType::SetTrackPan, static_cast<int>(track), pan), "track_pan"));
}

void useless_taper_track_mute(t_useless_taper* x, long track, long mute) {
  static_cast<void>(post_control_command_and_snapshot(
      x, control_command_track_value(ControlCommandType::SetTrackMute, static_cast<int>(track), mute != 0 ? 1.0 : 0.0), "track_mute"));
}

void useless_taper_track_solo(t_useless_taper* x, long track, long solo) {
  static_cast<void>(post_control_command_and_snapshot(
      x, control_command_track_value(ControlCommandType::SetTrackSolo, static_cast<int>(track), solo != 0 ? 1.0 : 0.0), "track_solo"));
}

void useless_taper_slide_begin(t_useless_taper* x) {
  post_result(x, x->state->engine.beginSlideGesture(), "slide_begin");
}

void useless_taper_slide(t_useless_taper* x, long delta) {
  const auto result = x->state->engine.slideSelection(delta);
  if (result.code == ErrorCode::TakeNotFound) {
    static_cast<void>(x->state->engine.endSlideGesture());
    useless_taper_snapshot(x);
    return;
  }
  static_cast<void>(post_result_and_snapshot(x, result, "slide"));
}

void useless_taper_slide_end(t_useless_taper* x) {
  post_result(x, x->state->engine.endSlideGesture(), "slide_end");
}

void useless_taper_undo(t_useless_taper* x) {
  static_cast<void>(post_control_command_and_snapshot(x, control_command(ControlCommandType::Undo), "undo"));
}

void useless_taper_redo(t_useless_taper* x) {
  static_cast<void>(post_control_command_and_snapshot(x, control_command(ControlCommandType::Redo), "redo"));
}

void useless_taper_select(t_useless_taper* x, long take_id) {
  ControlCommand command;
  command.type = ControlCommandType::SelectTake;
  command.takeId = static_cast<int>(take_id);
  static_cast<void>(post_control_command_and_snapshot(x, command, "select"));
}

void useless_taper_select_toggle(t_useless_taper* x, long take_id) {
  ControlCommand command;
  command.type = ControlCommandType::ToggleTakeSelection;
  command.takeId = static_cast<int>(take_id);
  static_cast<void>(post_control_command_and_snapshot(x, command, "select_toggle"));
}

void useless_taper_toggle_region_under_playhead(t_useless_taper* x) {
  static_cast<void>(
      post_control_command_and_snapshot(x, control_command(ControlCommandType::ToggleRegionUnderPlayhead), "toggle_region_under_playhead"));
}

long atom_long_at(long argc, t_atom* argv, long index, long fallback = 0) {
  if (index < 0 || index >= argc) {
    return fallback;
  }
  return atom_getlong(argv + index);
}

double atom_double_at(long argc, t_atom* argv, long index, double fallback = 0.0) {
  if (index < 0 || index >= argc) {
    return fallback;
  }
  return atom_getfloat(argv + index);
}

void useless_taper_control_command(t_useless_taper* x, t_symbol*, long argc, t_atom* argv) {
  if (argc < 1) {
    object_error(reinterpret_cast<t_object*>(x), "control_command failed: missing command type");
    return;
  }

  t_symbol* type_symbol = atom_getsym(argv);
  const char* type = type_symbol != nullptr && type_symbol->s_name != nullptr ? type_symbol->s_name : "";

  if (std::strcmp(type, "transport.play_stop") == 0) {
    const auto& dual = x->state->engine.dualTape();
    const bool shouldStop = dual.enabled
                                ? x->state->engine.dualTransportMotionActive()
                                : x->state->engine.transport().isPlaying || x->state->engine.transport().motionActive ||
                                      x->state->engine.transport().isRecording;
    if (shouldStop) {
      useless_taper_stop(x);
      return;
    }
    static_cast<void>(post_control_command_and_snapshot(x, control_command(ControlCommandType::Play), type));
    return;
  }
  if (std::strcmp(type, "transport.record_toggle") == 0) {
    useless_taper_record(x);
    return;
  }
  if (std::strcmp(type, "transport.mute_record_toggle") == 0) {
    useless_taper_mute_record(x);
    return;
  }
  if (std::strcmp(type, "transport.reverse_toggle") == 0) {
    if (x->state->engine.liveUiSnapshot().resample.active) {
      const int nextDirection = x->state->engine.core().resample().readDirection < 0 ? 1 : -1;
      static_cast<void>(
          post_result_and_snapshot(x, x->state->engine.setResampleReadDirection(nextDirection), type));
      return;
    }
    static_cast<void>(post_control_command_and_snapshot(x, control_command(ControlCommandType::ToggleTransportDirection), type));
    return;
  }
  if (std::strcmp(type, "transport.speed_adjust") == 0) {
    const double direction = atom_double_at(argc, argv, 1, 0.0) < 0.0 ? -1.0 : 1.0;
    const double step = std::max(0.0, atom_double_at(argc, argv, 2, 0.125));
    if (x->state->engine.liveUiSnapshot().resample.active) {
      const double current = x->state->engine.core().resample().readSpeed;
      static_cast<void>(post_result_and_snapshot(
          x, x->state->engine.setResampleReadSpeed(std::max(0.0, current + direction * step)), type));
      return;
    }
    static_cast<void>(post_control_command_and_snapshot(
        x, control_command_value(ControlCommandType::AdjustTransportSpeed, direction * step), type));
    return;
  }
  if (std::strcmp(type, "transport.speed_semitone") == 0) {
    const double direction = atom_double_at(argc, argv, 1, 0.0) < 0.0 ? -1.0 : 1.0;
    if (x->state->engine.liveUiSnapshot().resample.active) {
      const double current = x->state->engine.core().resample().readSpeed;
      const double ratio = std::pow(2.0, direction / 12.0);
      static_cast<void>(
          post_result_and_snapshot(x, x->state->engine.setResampleReadSpeed(std::max(0.0, current * ratio)), type));
      return;
    }
    static_cast<void>(post_control_command_and_snapshot(
        x, control_command_value(ControlCommandType::AdjustTransportSpeedSemitones, direction), type));
    return;
  }
  if (std::strcmp(type, "navigation.grid_jump") == 0) {
    ControlCommand command;
    command.type = ControlCommandType::JumpByGridDivision;
    command.direction = atom_long_at(argc, argv, 1, 0) < 0 ? -1 : 1;
    command.gridDenominator = grid_division_from_long(atom_long_at(argc, argv, 2, x->state->current_grid_division));
    x->state->current_grid_division = command.gridDenominator;
    static_cast<void>(post_control_command_and_snapshot(x, command, type));
    return;
  }
  if (std::strcmp(type, "navigation.keyboard_shuttle_begin") == 0) {
    ControlCommand command;
    command.type = ControlCommandType::BeginKeyboardShuttle;
    command.direction = atom_long_at(argc, argv, 1, 0) < 0 ? -1 : 1;
    command.value = std::max(0.0, atom_double_at(argc, argv, 2, 1.0));
    static_cast<void>(post_control_command_and_snapshot(x, command, type));
    return;
  }
  if (std::strcmp(type, "navigation.keyboard_shuttle_end") == 0) {
    static_cast<void>(post_control_command_and_snapshot(x, control_command(ControlCommandType::EndKeyboardShuttle), type));
    return;
  }
  if (std::strcmp(type, "track.select") == 0) {
    useless_taper_track(x, atom_long_at(argc, argv, 1, 0));
    return;
  }
  if (std::strcmp(type, "track.pan_adjust") == 0) {
    ControlCommand command;
    command.type = ControlCommandType::AdjustTrackPan;
    command.track = static_cast<int>(atom_long_at(argc, argv, 1, 0));
    command.value = atom_double_at(argc, argv, 2, 0.0);
    static_cast<void>(post_control_command_and_snapshot(x, command, type));
    return;
  }
  if (std::strcmp(type, "track.level_adjust") == 0) {
    ControlCommand command;
    command.type = ControlCommandType::AdjustTrackLevel;
    command.track = static_cast<int>(atom_long_at(argc, argv, 1, 0));
    command.value = atom_double_at(argc, argv, 2, 0.0);
    static_cast<void>(post_control_command_and_snapshot(x, command, type));
    return;
  }
  if (std::strcmp(type, "track.mute_toggle") == 0 || std::strcmp(type, "track.solo_toggle") == 0) {
    ControlCommand command;
    command.type = std::strcmp(type, "track.mute_toggle") == 0 ? ControlCommandType::ToggleTrackMute
                                                               : ControlCommandType::ToggleTrackSolo;
    command.track = static_cast<int>(atom_long_at(argc, argv, 1, 0));
    static_cast<void>(post_control_command_and_snapshot(x, command, type));
    return;
  }
  if (std::strcmp(type, "edit.split") == 0) {
    static_cast<void>(post_control_command_and_snapshot(x, control_command(ControlCommandType::Split), type));
    return;
  }
  if (std::strcmp(type, "edit.split_grid") == 0) {
    ControlCommand command;
    command.type = ControlCommandType::GridCut;
    command.gridDenominator = grid_division_from_long(atom_long_at(argc, argv, 1, x->state->current_grid_division));
    x->state->current_grid_division = command.gridDenominator;
    static_cast<void>(post_control_command_and_snapshot(x, command, type));
    return;
  }
  if (std::strcmp(type, "edit.lift") == 0 || std::strcmp(type, "edit.drop") == 0 ||
      std::strcmp(type, "edit.merge_drop") == 0 || std::strcmp(type, "edit.join") == 0 ||
      std::strcmp(type, "edit.reverse_region") == 0 || std::strcmp(type, "selection.toggle_region_under_playhead") == 0) {
    ControlCommand command;
    if (std::strcmp(type, "edit.lift") == 0) {
      command.type = ControlCommandType::Lift;
    } else if (std::strcmp(type, "edit.drop") == 0) {
      command.type = ControlCommandType::Drop;
    } else if (std::strcmp(type, "edit.merge_drop") == 0) {
      command.type = ControlCommandType::MergeDrop;
    } else if (std::strcmp(type, "edit.join") == 0) {
      command.type = ControlCommandType::Join;
    } else if (std::strcmp(type, "edit.reverse_region") == 0) {
      command.type = ControlCommandType::ReverseRegion;
    } else {
      command.type = ControlCommandType::ToggleRegionUnderPlayhead;
    }
    static_cast<void>(post_control_command_and_snapshot(x, command, type));
    return;
  }
  if (std::strcmp(type, "edit.normalize_region") == 0) {
    ControlCommand command;
    command.type = ControlCommandType::NormalizeRegion;
    command.value = atom_double_at(argc, argv, 1, 1.0);
    static_cast<void>(post_control_command_and_snapshot(x, command, type));
    return;
  }
  if (std::strcmp(type, "edit.gain_region") == 0) {
    ControlCommand command;
    command.type = ControlCommandType::ApplyGainRegion;
    command.value = atom_double_at(argc, argv, 1, 1.0);
    static_cast<void>(post_control_command_and_snapshot(x, command, type));
    return;
  }
  if (std::strcmp(type, "loop.toggle") == 0) {
    static_cast<void>(post_control_command_and_snapshot(x, control_command(ControlCommandType::ToggleLoop), type));
    return;
  }
  if (std::strcmp(type, "edit.undo") == 0 || std::strcmp(type, "edit.redo") == 0) {
    static_cast<void>(post_control_command_and_snapshot(
        x, control_command(std::strcmp(type, "edit.undo") == 0 ? ControlCommandType::Undo : ControlCommandType::Redo), type));
    return;
  }

  object_error(reinterpret_cast<t_object*>(x), "control_command failed: unknown command '%s'", type);
}

void useless_taper_take_click(t_useless_taper* x, long take_id) {
  const auto result = x->state->engine.clickTake(static_cast<int>(take_id));
  static_cast<void>(post_result_and_snapshot(x, result, "take_click"));
}

void useless_taper_take_release(t_useless_taper* x, long take_id, long dragged) {
  const auto result = x->state->engine.releaseTakeClick(static_cast<int>(take_id), dragged != 0);
  static_cast<void>(post_result_and_snapshot(x, result, "take_release"));
}

void useless_taper_track(t_useless_taper* x, long track) {
  const int trackIndex = static_cast<int>(track);
  const auto snap = x->state->engine.liveUiSnapshot();
  if (snap.resample.active) {
    if (trackIndex < 0 || trackIndex >= useless_taper::kTracks) {
      object_error(reinterpret_cast<t_object*>(x), "resample source failed: invalid track");
      return;
    }
    if (trackIndex == snap.resample.targetTrack) {
      object_post(reinterpret_cast<t_object*>(x), "target track is excluded from resample sources");
      emit_resample_runtime_state(x, snap);
      return;
    }
    post_result(x, x->state->engine.toggleResampleSourceTrack(trackIndex), "resample source");
    useless_taper_snapshot(x);
    return;
  }
  const auto& transfer = x->state->engine.transfer();
  if (transfer.mode != useless_taper::TransferMode::None && transfer.phase != useless_taper::TransferPhase::Inactive &&
      transfer.phase != useless_taper::TransferPhase::RecordingResample) {
    if (trackIndex < 0 || trackIndex >= useless_taper::kTracks) {
      object_error(reinterpret_cast<t_object*>(x), "source track failed: invalid track");
      return;
    }
    if (trackIndex == transfer.targetTrack) {
      object_post(reinterpret_cast<t_object*>(x), "target track is excluded from bounce/resample sources");
      emit_transfer_state(x);
      return;
    }
    post_result(x, x->state->engine.toggleTransferSourceTrack(trackIndex), "source track");
    useless_taper_snapshot(x);
    return;
  }
  post_result(x, x->state->engine.setActiveTrack(static_cast<int>(track)), "track");
  useless_taper_snapshot(x);
}

void useless_taper_snapshot(t_useless_taper* x) {
  const auto snap = x->state->engine.liveUiSnapshot();

  t_atom atoms[4 + useless_taper::kWaveformBins];
  outlet_anything(x->snapshot_outlet, gensym("snapshot_begin"), 0, nullptr);
  emit_transport_state(x, snap);
  emit_dual_state(x, snap);
  emit_live_phase_state(x, snap);
  emit_resample_runtime_state(x, snap);
  emit_analog_tape_state(x, snap);
  emit_phase_print_view(x);

  atom_setfloat(&atoms[0], snap.grid.bpm);
  atom_setlong(&atoms[1], snap.grid.beatsPerBar);
  atom_setlong(&atoms[2], snap.grid.beatUnit);
  atom_setlong(&atoms[3], static_cast<long>(snap.grid.mode));
  outlet_anything(x->snapshot_outlet, gensym("grid"), 4, atoms);

  emit_loop_state(x, snap);

  atom_setlong(&atoms[0], snap.canUndo ? 1 : 0);
  atom_setlong(&atoms[1], snap.canRedo ? 1 : 0);
  outlet_anything(x->snapshot_outlet, gensym("undo"), 2, atoms);

  atom_setlong(&atoms[0], snap.clipboardValid ? 1 : 0);
  atom_setlong(&atoms[1], static_cast<long>(snap.clipboardLengthSamples));
  outlet_anything(x->snapshot_outlet, gensym("clipboard"), 2, atoms);

  for (int track = 0; track < useless_taper::kTracks; ++track) {
    const auto& mixer = snap.mixer[static_cast<size_t>(track)];
    atom_setlong(&atoms[0], track);
    atom_setfloat(&atoms[1], mixer.level);
    atom_setfloat(&atoms[2], mixer.pan);
    atom_setlong(&atoms[3], mixer.mute ? 1 : 0);
    atom_setlong(&atoms[4], mixer.solo ? 1 : 0);
    outlet_anything(x->snapshot_outlet, gensym("mixer"), 5, atoms);
  }

  emit_transfer_state(x);

  for (int i = 0; i < snap.takeCount; ++i) {
    const auto& take = snap.takes[static_cast<size_t>(i)];
    atom_setlong(&atoms[0], take.id);
    atom_setlong(&atoms[1], take.tapeId);
    atom_setlong(&atoms[2], take.track);
    atom_setlong(&atoms[3], static_cast<long>(take.startSample));
    atom_setlong(&atoms[4], static_cast<long>(take.lengthSamples));
    atom_setlong(&atoms[5], take.sourceId);
    atom_setlong(&atoms[6], static_cast<long>(take.sourceStartSample));
    atom_setlong(&atoms[7], static_cast<long>(take.sourceLengthSamples));
    atom_setlong(&atoms[8], take.selected ? 1 : 0);
    outlet_anything(x->snapshot_outlet, gensym("take"), 9, atoms);

    atom_setlong(&atoms[0], take.id);
    atom_setlong(&atoms[1], take.waveformBinCount);
    for (int bin = 0; bin < take.waveformBinCount && bin < useless_taper::kWaveformBins; ++bin) {
      atom_setfloat(&atoms[2 + bin], take.waveform[static_cast<size_t>(bin)]);
    }
    outlet_anything(x->snapshot_outlet, gensym("waveform"), 2 + take.waveformBinCount, atoms);
  }

  emit_recording_preview_state(x, snap);

  outlet_anything(x->snapshot_outlet, gensym("snapshot_done"), 0, nullptr);
}

void useless_taper_ui_tick(t_useless_taper* x) {
  if (realtime_ui_active(x)) {
    emit_realtime_ui_state(x);
  }
  if (x != nullptr && x->ui_clock != nullptr) {
    clock_fdelay(x->ui_clock, 33.0);
  }
}

void useless_taper_perform64(t_useless_taper* x,
                             t_object*,
                             double** ins,
                             long numins,
                             double** outs,
                             long numouts,
                             long sampleframes,
                             long,
                             void*) {
  if (numouts < 2 || outs == nullptr || outs[0] == nullptr || outs[1] == nullptr) {
    return;
  }

  ensure_block_buffers(x, sampleframes);

  bool resampleActive = x->state->engine.core().resample().active;
  if (resampleActive && x->state->resample_capture_running) {
    for (long i = 0; i < sampleframes; ++i) {
      if (x->state->resample_scrub_active && x->state->scrub_active) {
        advance_scrub_position(x->state);
        static_cast<void>(x->state->engine.setResampleReadHeadRealtime(x->state->scrub_position));
      } else if (x->state->engine.keyboardShuttle().active) {
        static_cast<void>(x->state->engine.advanceKeyboardShuttleRealtime(1));
      }
      const auto sample = x->state->engine.readActiveResampleSource();
      x->state->input_left[static_cast<size_t>(i)] = sample[0];
      x->state->input_right[static_cast<size_t>(i)] = sample[1];
      x->state->output_left[static_cast<size_t>(i)] = sample[0];
      x->state->output_right[static_cast<size_t>(i)] = sample[1];
      x->state->record_peak =
          std::max(x->state->record_peak, std::max(std::abs(sample[0]), std::abs(sample[1])));
      const auto advance = x->state->engine.advanceResampleRealtime(1);
      if (!advance.ok()) {
        x->state->output_left[static_cast<size_t>(i)] = 0.0f;
        x->state->output_right[static_cast<size_t>(i)] = 0.0f;
      }
    }
    update_record_preview_runtime(x, sampleframes);
  } else if (x->state->engine.transport().isRecording) {
    static_cast<void>(x->state->engine.processRecordMonitorBlock({x->state->output_left.data(),
                                                                   x->state->output_right.data(),
                                                                   static_cast<int64_t>(sampleframes)}));
    const bool hasInput = numins > 0 && ins != nullptr && ins[0] != nullptr;
    for (long i = 0; i < sampleframes; ++i) {
      x->state->input_left[static_cast<size_t>(i)] = hasInput ? static_cast<float>(ins[0][i]) : 0.0f;
      x->state->input_right[static_cast<size_t>(i)] =
          hasInput && numins > 1 && ins[1] != nullptr ? static_cast<float>(ins[1][i])
                                                       : x->state->input_left[static_cast<size_t>(i)];
      x->state->record_peak =
          std::max(x->state->record_peak,
                   std::max(std::abs(x->state->input_left[static_cast<size_t>(i)]),
                            std::abs(x->state->input_right[static_cast<size_t>(i)])));
    }
    static_cast<void>(x->state->engine.recordInputBlock({x->state->input_left.data(),
                                                         x->state->input_right.data(),
                                                         static_cast<int64_t>(sampleframes)}));
    update_record_preview_runtime(x, sampleframes);
  }

  resampleActive = x->state->engine.core().resample().active;
  const bool scrubOverlayActive = x->state->scrub_active && !x->state->resample_scrub_active;
  if (resampleActive && x->state->resample_capture_running) {
    // Resample monitoring was written above from the selected internal source tracks.
  } else if (x->state->engine.transport().isRecording) {
    // Record monitoring was written above from all non-armed tracks.
  } else if (x->state->engine.keyboardShuttle().active) {
    for (long i = 0; i < sampleframes; ++i) {
      const auto sample = x->state->engine.readKeyboardShuttleMonitor();
      x->state->output_left[static_cast<size_t>(i)] = sample[0];
      x->state->output_right[static_cast<size_t>(i)] = sample[1];
      static_cast<void>(x->state->engine.advanceKeyboardShuttleRealtime(1));
    }
  } else if (scrubOverlayActive) {
    std::fill(x->state->output_left.begin(), x->state->output_left.begin() + sampleframes, 0.0f);
    std::fill(x->state->output_right.begin(), x->state->output_right.begin() + sampleframes, 0.0f);
  } else {
    // Always let the main transport render normally. Scrub is mixed below as an overlay.
    // If the transport is stopped, processPlaybackBlock outputs silence; if it is playing,
    // scrub must not accidentally mute the whole engine.
    static_cast<void>(x->state->engine.processPlaybackBlock({x->state->output_left.data(),
                                                             x->state->output_right.data(),
                                                             static_cast<int64_t>(sampleframes)}));
  }

  for (long i = 0; i < sampleframes; ++i) {
    float left = x->state->output_left[static_cast<size_t>(i)];
    float right = x->state->output_right[static_cast<size_t>(i)];
    if (scrubOverlayActive) {
      advance_scrub_position(x->state);
      const double gainSmoothing = x->state->scrub_target_gain > x->state->scrub_gain ? 0.01 : 0.003;
      x->state->scrub_gain += (x->state->scrub_target_gain - x->state->scrub_gain) * gainSmoothing;
      const auto directSample = read_mix_linear(x->state->engine, x->state->scrub_position, x->state->scrub_source_mask);
      const float gain = static_cast<float>(x->state->scrub_gain);
      left += directSample[0] * gain;
      right += directSample[1] * gain;
    }
    outs[0][i] = left;
    outs[1][i] = right;
  }
  x->state->audio_clock_frames += static_cast<int64_t>(sampleframes);
  if (x->state->phase_print.active) {
    x->state->engine.advancePhasePrintPreviewRealtime(static_cast<int64_t>(sampleframes));
  }
}

void useless_taper_dsp64(t_useless_taper* x, t_object* dsp64, short*, double, long maxvectorsize, long) {
  ensure_block_buffers(x, maxvectorsize);
  object_method(dsp64, gensym("dsp_add64"), x, useless_taper_perform64, 0, nullptr);
}

void useless_taper_free(t_useless_taper* x) {
  if (x->ui_clock != nullptr) {
    object_free(x->ui_clock);
    x->ui_clock = nullptr;
  }
  dsp_free(reinterpret_cast<t_pxobject*>(x));
  delete x->state;
  x->state = nullptr;
}

void* useless_taper_new(t_symbol*, long, t_atom*) {
  auto* x = static_cast<t_useless_taper*>(object_alloc(s_useless_taper_class));
  if (x == nullptr) {
    return nullptr;
  }

  x->state = nullptr;
  x->snapshot_outlet = nullptr;
  x->ui_clock = nullptr;
  dsp_setup(reinterpret_cast<t_pxobject*>(x), 2);
  x->snapshot_outlet = outlet_new(x, nullptr);
  outlet_new(x, "signal");
  outlet_new(x, "signal");
  x->state = new State();
  x->ui_clock = clock_new(x, reinterpret_cast<method>(useless_taper_ui_tick));
  clock_fdelay(x->ui_clock, 33.0);
  return x;
}

} // namespace

extern "C" void ext_main(void*) {
  t_class* c = class_new("useless.taper~",
                         reinterpret_cast<method>(useless_taper_new),
                         reinterpret_cast<method>(useless_taper_free),
                         sizeof(t_useless_taper),
                         nullptr,
                         A_GIMME,
                         0);

  class_addmethod(c, reinterpret_cast<method>(useless_taper_dsp64), "dsp64", A_CANT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_control_command), "control_command", A_GIMME, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_play), "play", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_stop), "stop", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_reverse), "reverse", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_direction), "direction", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_speed), "speed", A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_seek), "seek", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_scrub), "scrub", A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_scrub_end), "scrub_end", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_keyboard_shuttle), "keyboard_shuttle", A_LONG, A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_keyboard_shuttle_end), "keyboard_shuttle_end", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_loop), "loop", A_LONG, A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_loop_toggle), "loop_toggle", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_loop_edit_begin), "loop_edit_begin", A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_loop_edit_update), "loop_edit_update", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_loop_edit_end), "loop_edit_end", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_loop_nudge), "loop_nudge", A_SYM, A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_dual), "dual", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_machine_play), "machine_play", A_SYM, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_machine_seek), "machine_seek", A_SYM, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_machine_speed), "machine_speed", A_SYM, A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_machine_direction), "machine_direction", A_SYM, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_machine_reverse), "machine_reverse", A_SYM, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_machine_sync), "machine_sync", A_SYM, A_SYM, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_machine_resync), "machine_resync", A_SYM, A_SYM, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_machine_drift), "machine_drift", A_SYM, A_SYM, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_machine_drift_ms), "machine_drift_ms", A_SYM, A_SYM, A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_machine_drift_clear), "machine_drift_clear", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_phase_print), "phase_print", A_GIMME, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_machine_loop), "machine_loop", A_SYM, A_LONG, A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_machine_loop_toggle), "machine_loop_toggle", A_SYM, 0);
  class_addmethod(c,
                  reinterpret_cast<method>(useless_taper_machine_loop_edit_begin),
                  "machine_loop_edit_begin",
                  A_SYM,
                  A_LONG,
                  A_LONG,
                  0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_record), "record", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_mute_record), "mute_record", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_record_start), "record_start", A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_record_stop), "record_stop", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_save), "save", A_SYM, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_load), "load", A_SYM, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_import_audio), "import_audio", A_SYM, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_import_buffer), "import_buffer", A_SYM, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_request_waveform), "request_waveform", A_LONG, A_LONG, A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_bounce), "bounce", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_resample), "resample", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_resample_source), "resample_source", A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_resample_read_seek), "resample_read_seek", A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_resample_read_speed), "resample_read_speed", A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_resample_read_direction), "resample_read_direction", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_phase_enable), "phase_enable", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_phase_assign), "phase_assign", A_SYM, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_phase_target), "phase_target", A_SYM, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_phase_waveform), "phase_waveform", A_SYM, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_phase_value_a), "phase_value_a", A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_phase_value_b), "phase_value_b", A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_phase_cycle_ms), "phase_cycle_ms", A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_phase_sync), "phase_sync", A_SYM, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_phase_rate), "phase_rate", A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_phase_depth), "phase_depth", A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_analog_color), "analog_color", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_analog_transport), "analog_transport", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_analog_wow_flutter), "analog_wow_flutter", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_analog_generation), "analog_generation", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_analog_noise_wear), "analog_noise_wear", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_split), "split", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_grid), "grid", A_FLOAT, A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_jump_grid), "jump_grid", A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_grid_division), "grid_division", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_split_grid), "split_grid", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_lift), "lift", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_drop), "drop", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_merge_drop), "merge_drop", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_join), "join", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_reverse_region), "reverse_region", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_normalize_region), "normalize_region", A_DEFFLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_gain_region), "gain_region", A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_track_level), "track_level", A_LONG, A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_track_pan), "track_pan", A_LONG, A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_track_mute), "track_mute", A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_track_solo), "track_solo", A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_slide_begin), "slide_begin", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_slide), "slide", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_slide_end), "slide_end", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_undo), "undo", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_redo), "redo", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_take_click), "take_click", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_take_release), "take_release", A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_select), "select", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_select_toggle), "select_toggle", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_toggle_region_under_playhead),
                  "toggle_region_under_playhead",
                  0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_track), "track", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_snapshot), "snapshot", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_snapshot), "refresh", 0);

  class_dspinit(c);
  class_register(CLASS_BOX, c);
  s_useless_taper_class = c;
}
