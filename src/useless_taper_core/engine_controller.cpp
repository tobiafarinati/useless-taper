#include "useless_taper_core/engine_controller.hpp"

namespace useless_taper {

EngineController::EngineController(int sampleRate, int64_t tapeLengthSamples)
    : engine_(sampleRate, tapeLengthSamples) {
  snapshot_ = engine_.snapshot();
  uiSnapshot_ = engine_.uiSnapshot();
}

Result EngineController::createSource(const std::vector<float>& left, const std::vector<float>& right, int* sourceIdOut) {
  return runMutation([this, &left, &right, sourceIdOut]() { return engine_.createSource(left, right, sourceIdOut); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::createTake(int track,
                                    int64_t startSample,
                                    int64_t lengthSamples,
                                    int sourceId,
                                    int64_t sourceStartSample,
                                    int64_t sourceLengthSamples,
                                    int* takeIdOut) {
  return runMutation(
      [this, track, startSample, lengthSamples, sourceId, sourceStartSample, sourceLengthSamples, takeIdOut]() {
        return engine_.createTake(track, startSample, lengthSamples, sourceId, sourceStartSample, sourceLengthSamples, takeIdOut);
      },
      EngineEventKind::SnapshotRefreshed);
}

Result EngineController::seek(int64_t sample) {
  return runMutation([this, sample]() { return engine_.seek(sample); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::applyControlCommand(const ControlCommand& command) {
  return runMutation([this, command]() { return engine_.applyControlCommand(command); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::play() {
  return runMutation([this]() { return engine_.play(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::stop() {
  return runMutation([this]() { return engine_.stop(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setTransportDirection(int direction) {
  return runMutation([this, direction]() { return engine_.setTransportDirection(direction); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setTransportSpeed(double speed) {
  return runMutation([this, speed]() { return engine_.setTransportSpeed(speed); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setDualMode(bool enabled) {
  return runMutation([this, enabled]() { return engine_.setDualMode(enabled); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setMachinePlay(char machineId, bool playing) {
  return runMutation([this, machineId, playing]() { return engine_.setMachinePlay(machineId, playing); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::stopMachine(char machineId) {
  return runMutation([this, machineId]() { return engine_.stopMachine(machineId); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::seekMachine(char machineId, int64_t sample) {
  return runMutation([this, machineId, sample]() { return engine_.seekMachine(machineId, sample); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::syncMachine(char targetMachineId, char sourceMachineId) {
  return runMutation([this, targetMachineId, sourceMachineId]() { return engine_.syncMachine(targetMachineId, sourceMachineId); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::resyncMachine(char targetMachineId, char sourceMachineId) {
  return runMutation([this, targetMachineId, sourceMachineId]() { return engine_.resyncMachine(targetMachineId, sourceMachineId); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setMachineDrift(char targetMachineId, char sourceMachineId, int64_t offsetSamples) {
  return runMutation(
      [this, targetMachineId, sourceMachineId, offsetSamples]() {
        return engine_.setMachineDrift(targetMachineId, sourceMachineId, offsetSamples);
      },
      EngineEventKind::SnapshotRefreshed);
}

Result EngineController::clearMachineDrift() {
  return runMutation([this]() { return engine_.clearMachineDrift(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setPhaseProcess(bool enabled,
                                         char referenceMachineId,
                                         char targetMachineId,
                                         int64_t amountSamples,
                                         int64_t cycleSamples,
                                         int direction,
                                         PhaseReturnMode returnMode,
                                         int64_t returnSamples) {
  return runMutation(
      [this, enabled, referenceMachineId, targetMachineId, amountSamples, cycleSamples, direction, returnMode, returnSamples]() {
        return engine_.setPhaseProcess(
            enabled, referenceMachineId, targetMachineId, amountSamples, cycleSamples, direction, returnMode, returnSamples);
      },
      EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setPhaseEnabled(bool enabled) {
  return runMutation([this, enabled]() { return engine_.setPhaseEnabled(enabled); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::phaseReset() {
  return runMutation([this]() { return engine_.phaseReset(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::phaseResync() {
  return runMutation([this]() { return engine_.phaseResync(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setLivePhase(bool enabled,
                                      LivePhaseAssignment assignment,
                                      LivePhaseTarget target,
                                      PhaseWaveform waveform,
                                      double valueA,
                                      double valueB,
                                      int64_t cycleSamples,
                                      LivePhaseState::SyncMode syncMode,
                                      double rate,
                                      double depth) {
  return runMutation(
      [this, enabled, assignment, target, waveform, valueA, valueB, cycleSamples, syncMode, rate, depth]() {
        return engine_.setLivePhase(enabled, assignment, target, waveform, valueA, valueB, cycleSamples, syncMode, rate, depth);
      },
      EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setLivePhaseEnabled(bool enabled) {
  return runMutation([this, enabled]() { return engine_.setLivePhaseEnabled(enabled); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setLivePhaseAssignment(LivePhaseAssignment assignment) {
  return runMutation([this, assignment]() { return engine_.setLivePhaseAssignment(assignment); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::resetLivePhase() {
  return runMutation([this]() { return engine_.resetLivePhase(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setAnalogTapeModule(AnalogTapeModule module, bool enabled) {
  return runMutation([this, module, enabled]() { return engine_.setAnalogTapeModule(module, enabled); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setAnalogTapeModules(const AnalogTapeModules& modules) {
  return runMutation([this, modules]() { return engine_.setAnalogTapeModules(modules); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setMachineSpeed(char machineId, double speed) {
  return runMutation([this, machineId, speed]() { return engine_.setMachineSpeed(machineId, speed); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setMachineDirection(char machineId, int direction) {
  return runMutation([this, machineId, direction]() { return engine_.setMachineDirection(machineId, direction); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setMachineLoop(char machineId, int64_t startSample, int64_t endSample, bool enabled) {
  return runMutation(
      [this, machineId, startSample, endSample, enabled]() { return engine_.setMachineLoop(machineId, startSample, endSample, enabled); },
      EngineEventKind::SnapshotRefreshed);
}

Result EngineController::toggleLoop() {
  return runMutation([this]() { return engine_.toggleLoop(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::toggleMachineLoop(char machineId) {
  return runMutation([this, machineId]() { return engine_.toggleMachineLoop(machineId); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::beginLoopEdit(int mode, int64_t sample) {
  return runMutation([this, mode, sample]() { return engine_.beginLoopEdit(mode, sample); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::beginMachineLoopEdit(char machineId, int mode, int64_t sample) {
  return runMutation([this, machineId, mode, sample]() { return engine_.beginMachineLoopEdit(machineId, mode, sample); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::updateLoopEdit(int64_t sample) {
  return runMutation([this, sample]() { return engine_.updateLoopEdit(sample); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::endLoopEdit() {
  return runMutation([this]() { return engine_.endLoopEdit(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setActiveTrack(int track) {
  return runMutation([this, track]() { return engine_.setActiveTrack(track); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::startRecord(int track, int64_t startSample) {
  return runMutation([this, track, startSample]() { return engine_.startRecord(track, startSample); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::startMuteRecord(int track, int64_t startSample) {
  return runMutation([this, track, startSample]() { return engine_.startMuteRecord(track, startSample); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::startRecordReplacing(int track, int64_t startSample) {
  return runMutation([this, track, startSample]() { return engine_.startRecordReplacing(track, startSample); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::stopRecord(int* takeIdOut) {
  return runMutation([this, takeIdOut]() { return engine_.stopRecord(takeIdOut); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setLoop(int64_t startSample, int64_t endSample, bool enabled) {
  return runMutation([this, startSample, endSample, enabled]() { return engine_.setLoop(startSample, endSample, enabled); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setTapeGrid(int tapeId, const TapeGrid& grid) {
  return runMutation([this, tapeId, &grid]() { return engine_.setTapeGrid(tapeId, grid); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::jumpByGridDivision(int steps, int denominator) {
  return runMutation([this, steps, denominator]() { return engine_.jumpByGridDivision(steps, denominator); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::beginKeyboardShuttle(int direction, double speed) {
  return runMutation([this, direction, speed]() { return engine_.beginKeyboardShuttle(direction, speed); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::advanceKeyboardShuttle(int64_t frames) {
  return runMutation([this, frames]() { return engine_.advanceKeyboardShuttle(frames); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::endKeyboardShuttle() {
  return runMutation([this]() { return engine_.endKeyboardShuttle(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::splitSelectedByGridDivision(int denominator) {
  return runMutation([this, denominator]() { return engine_.splitSelectedByGridDivision(denominator); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::selectTake(int takeId) {
  return runMutation([this, takeId]() { return engine_.selectTake(takeId); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::toggleTakeSelection(int takeId) {
  return runMutation([this, takeId]() { return engine_.toggleTakeSelection(takeId); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::toggleRegionUnderPlayhead() {
  return runMutation([this]() { return engine_.toggleRegionUnderPlayhead(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::clickTake(int takeId) {
  return runMutation([this, takeId]() { return engine_.clickTake(takeId); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::releaseTakeClick(int takeId, bool dragged) {
  return runMutation([this, takeId, dragged]() { return engine_.releaseTakeClick(takeId, dragged); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::splitSelectedAtPlayhead(int* leftTakeIdOut, int* rightTakeIdOut) {
  return runMutation([this, leftTakeIdOut, rightTakeIdOut]() { return engine_.splitSelectedAtPlayhead(leftTakeIdOut, rightTakeIdOut); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::liftSelectedTake() {
  return runMutation([this]() { return engine_.liftSelectedTake(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::dropClipboardAtPlayhead(int* takeIdOut) {
  return runMutation([this, takeIdOut]() { return engine_.dropClipboardAtPlayhead(takeIdOut); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::mergeDropClipboardAtPlayhead(int* takeIdOut) {
  return runMutation([this, takeIdOut]() { return engine_.mergeDropClipboardAtPlayhead(takeIdOut); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::phasePrint(char sourceMachineId,
                                    char destinationMachineId,
                                    int destinationTrack,
                                    int64_t startSample,
                                    int64_t sourceStartSample,
                                    int64_t lengthSamples,
                                    PhaseWaveform waveform,
                                    double valueAMs,
                                    double valueBMs,
                                    int64_t cycleSamples,
                                    double depth,
                                    PhasePrintTarget target,
                                    int* takeIdOut) {
  return runMutation(
      [this,
       sourceMachineId,
       destinationMachineId,
       destinationTrack,
       startSample,
       sourceStartSample,
       lengthSamples,
       waveform,
       valueAMs,
       valueBMs,
       cycleSamples,
       depth,
       target,
       takeIdOut]() {
        return engine_.phasePrint(sourceMachineId,
                                  destinationMachineId,
                                  destinationTrack,
                                  startSample,
                                  sourceStartSample,
                                  lengthSamples,
                                  waveform,
                                  valueAMs,
                                  valueBMs,
                                  cycleSamples,
                                  depth,
                                  target,
                                  takeIdOut);
      },
      EngineEventKind::SnapshotRefreshed);
}

Result EngineController::beginPhasePrintPreview(char sourceMachineId,
                                                char destinationMachineId,
                                                int destinationTrack,
                                                int64_t startSample,
                                                int64_t sourceStartSample,
                                                PhaseWaveform waveform,
                                                double valueA,
                                                double valueB,
                                                int64_t cycleSamples,
                                                double depth,
                                                PhasePrintTarget target) {
  return runMutation(
      [this,
       sourceMachineId,
       destinationMachineId,
       destinationTrack,
       startSample,
       sourceStartSample,
       waveform,
       valueA,
       valueB,
       cycleSamples,
       depth,
       target]() {
        return engine_.beginPhasePrintPreview(sourceMachineId,
                                              destinationMachineId,
                                              destinationTrack,
                                              startSample,
                                              sourceStartSample,
                                              waveform,
                                              valueA,
                                              valueB,
                                              cycleSamples,
                                              depth,
                                              target);
      },
      EngineEventKind::SnapshotRefreshed);
}

Result EngineController::updatePhasePrintPreview(PhaseWaveform waveform,
                                                 double valueA,
                                                 double valueB,
                                                 int64_t cycleSamples,
                                                 double depth,
                                                 PhasePrintTarget target) {
  return runMutation(
      [this, waveform, valueA, valueB, cycleSamples, depth, target]() {
        return engine_.updatePhasePrintPreview(waveform, valueA, valueB, cycleSamples, depth, target);
      },
      EngineEventKind::SnapshotRefreshed);
}

Result EngineController::advancePhasePrintPreview(int64_t frames) {
  return runMutation([this, frames]() { return engine_.advancePhasePrintPreview(frames); }, EngineEventKind::SnapshotRefreshed);
}

void EngineController::advancePhasePrintPreviewRealtime(int64_t frames) {
  static_cast<void>(engine_.advancePhasePrintPreview(frames));
}

Result EngineController::clearPhasePrintPreview() {
  return runMutation([this]() { return engine_.clearPhasePrintPreview(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::importAudioToTrack(const StereoBuffer& audio,
                                            int track,
                                            int64_t startSample,
                                            bool replaceOverlap,
                                            int* takeIdOut) {
  return runMutation(
      [this, &audio, track, startSample, replaceOverlap, takeIdOut]() {
        return engine_.importAudioToTrack(audio, track, startSample, replaceOverlap, takeIdOut);
      },
      EngineEventKind::SnapshotRefreshed);
}

Result EngineController::joinSelectedTake(int* takeIdOut) {
  return runMutation([this, takeIdOut]() { return engine_.joinSelectedTake(takeIdOut); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::reverseSelectedTake(int* takeIdOut) {
  return runMutation([this, takeIdOut]() { return engine_.reverseSelectedTake(takeIdOut); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::applyGainToSelectedTake(float gain, int* takeIdOut) {
  return runMutation([this, gain, takeIdOut]() { return engine_.applyGainToSelectedTake(gain, takeIdOut); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::normalizeSelectedTake(float targetPeak, int* takeIdOut, float* appliedGainOut, float* peakOut) {
  return runMutation(
      [this, targetPeak, takeIdOut, appliedGainOut, peakOut]() {
        return engine_.normalizeSelectedTake(targetPeak, takeIdOut, appliedGainOut, peakOut);
      },
      EngineEventKind::SnapshotRefreshed);
}

Result EngineController::beginSlideGesture() {
  return runMutation([this]() { return engine_.beginSlideGesture(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::slideSelection(int64_t deltaSamples) {
  return runMutation([this, deltaSamples]() { return engine_.slideSelection(deltaSamples); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::endSlideGesture() {
  return runMutation([this]() { return engine_.endSlideGesture(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::beginTransfer(TransferMode mode) {
  return runMutation([this, mode]() { return engine_.beginTransfer(mode); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::cancelTransfer() {
  return runMutation([this]() { return engine_.cancelTransfer(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::toggleTransferSourceTrack(int track) {
  return runMutation([this, track]() { return engine_.toggleTransferSourceTrack(track); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::completeTransferSelection() {
  return runMutation([this]() { return engine_.completeTransferSelection(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::completeBounceTransfer(int* takeIdOut) {
  return runMutation([this, takeIdOut]() { return engine_.completeBounceTransfer(takeIdOut); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::startResampleTransfer(int64_t* startSampleOut) {
  return runMutation([this, startSampleOut]() { return engine_.startResampleTransfer(startSampleOut); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::beginResample(int targetTrack, bool replaceOverlap) {
  return runMutation([this, targetTrack, replaceOverlap]() { return engine_.beginResample(targetTrack, replaceOverlap); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::toggleResampleSourceTrack(int track) {
  return runMutation([this, track]() { return engine_.toggleResampleSourceTrack(track); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setResampleReadHead(double sample) {
  return runMutation([this, sample]() { return engine_.setResampleReadHead(sample); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setResampleReadSpeed(double speed) {
  return runMutation([this, speed]() { return engine_.setResampleReadSpeed(speed); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setResampleReadDirection(int direction) {
  return runMutation([this, direction]() { return engine_.setResampleReadDirection(direction); },
                     EngineEventKind::SnapshotRefreshed);
}

Result EngineController::advanceResample(int64_t frames) {
  return runMutation([this, frames]() { return engine_.advanceResample(frames); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::commitResample(int* takeIdOut) {
  return runMutation([this, takeIdOut]() { return engine_.commitResample(takeIdOut); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::cancelResample() {
  return runMutation([this]() { return engine_.cancelResample(); }, EngineEventKind::SnapshotRefreshed);
}

void EngineController::finishTransfer() {
  engine_.finishTransfer();
  refreshSnapshots(EngineEventKind::SnapshotRefreshed);
}

Result EngineController::restoreProject(const ProjectData& project) {
  return runMutation([this, &project]() { return engine_.restoreProject(project); }, EngineEventKind::ProjectRestored);
}

Result EngineController::restoreProjectBytes(const std::vector<uint8_t>& bytes) {
  return runMutation([this, &bytes]() { return engine_.restoreProjectBytes(bytes); }, EngineEventKind::ProjectRestored);
}

ProjectData EngineController::exportProject() const {
  return engine_.exportProject();
}

std::vector<uint8_t> EngineController::exportProjectBytes() const {
  return engine_.exportProjectBytes();
}

Result EngineController::setTrackLevel(int track, float level) {
  return runMutation([this, track, level]() { return engine_.setTrackLevel(track, level); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setTrackPan(int track, float pan) {
  return runMutation([this, track, pan]() { return engine_.setTrackPan(track, pan); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setTrackMute(int track, bool mute) {
  return runMutation([this, track, mute]() { return engine_.setTrackMute(track, mute); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::setTrackSolo(int track, bool solo) {
  return runMutation([this, track, solo]() { return engine_.setTrackSolo(track, solo); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::undo() {
  return runMutation([this]() { return engine_.undo(); }, EngineEventKind::SnapshotRefreshed);
}

Result EngineController::redo() {
  return runMutation([this]() { return engine_.redo(); }, EngineEventKind::SnapshotRefreshed);
}

std::vector<EngineEvent> EngineController::drainEvents() {
  std::vector<EngineEvent> drained = std::move(events_);
  events_.clear();
  return drained;
}

void EngineController::refreshSnapshots(EngineEventKind eventKind) {
  snapshot_ = engine_.snapshot();
  uiSnapshot_ = engine_.uiSnapshot();
  events_.push_back(EngineEvent{eventKind});
}

} // namespace useless_taper
