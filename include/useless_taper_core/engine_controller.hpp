#pragma once

#include "useless_taper_core/engine.hpp"

#include <vector>

namespace useless_taper {

enum class EngineEventKind {
  SnapshotRefreshed,
  ProjectRestored,
};

struct EngineEvent {
  EngineEventKind kind = EngineEventKind::SnapshotRefreshed;
};

class EngineController {
public:
  explicit EngineController(int sampleRate = 48000, int64_t tapeLengthSamples = 0);

  [[nodiscard]] int sampleRate() const { return engine_.sampleRate(); }
  [[nodiscard]] int64_t tapeLengthSamples() const { return engine_.tapeLengthSamples(); }
  [[nodiscard]] const Transport& transport() const { return engine_.transport(); }
  [[nodiscard]] const DualTapeState& dualTape() const { return engine_.dualTape(); }
  [[nodiscard]] bool dualTransportMotionActive() const { return engine_.dualTransportMotionActive(); }
  [[nodiscard]] const AnalogTapeState& analogTape() const { return engine_.analogTape(); }
  [[nodiscard]] const TransferState& transfer() const { return engine_.transfer(); }
  [[nodiscard]] const KeyboardShuttleState& keyboardShuttle() const { return engine_.keyboardShuttle(); }
  [[nodiscard]] const Snapshot& snapshot() const { return snapshot_; }
  [[nodiscard]] const UiSnapshot& uiSnapshot() const { return uiSnapshot_; }
  [[nodiscard]] Snapshot liveSnapshot() const { return engine_.snapshot(); }
  [[nodiscard]] UiSnapshot liveUiSnapshot() const { return engine_.uiSnapshot(); }
  [[nodiscard]] const Engine& core() const { return engine_; }

  [[nodiscard]] Result createSource(const std::vector<float>& left, const std::vector<float>& right, int* sourceIdOut);
  [[nodiscard]] Result createTake(int track,
                                  int64_t startSample,
                                  int64_t lengthSamples,
                                  int sourceId,
                                  int64_t sourceStartSample,
                                  int64_t sourceLengthSamples,
                                  int* takeIdOut);
  [[nodiscard]] Result seek(int64_t sample);
  [[nodiscard]] Result applyControlCommand(const ControlCommand& command);
  [[nodiscard]] Result play();
  [[nodiscard]] Result stop();
  [[nodiscard]] Result setTransportDirection(int direction);
  [[nodiscard]] Result setTransportSpeed(double speed);
  [[nodiscard]] Result setDualMode(bool enabled);
  [[nodiscard]] Result setMachinePlay(char machineId, bool playing);
  [[nodiscard]] Result stopMachine(char machineId);
  [[nodiscard]] Result seekMachine(char machineId, int64_t sample);
  [[nodiscard]] Result setMachineSpeed(char machineId, double speed);
  [[nodiscard]] Result setMachineDirection(char machineId, int direction);
  [[nodiscard]] Result syncMachine(char targetMachineId, char sourceMachineId);
  [[nodiscard]] Result resyncMachine(char targetMachineId, char sourceMachineId);
  [[nodiscard]] Result setMachineDrift(char targetMachineId, char sourceMachineId, int64_t offsetSamples);
  [[nodiscard]] Result clearMachineDrift();
  [[nodiscard]] Result setPhaseProcess(bool enabled,
                                       char referenceMachineId,
                                       char targetMachineId,
                                       int64_t amountSamples,
                                       int64_t cycleSamples,
                                       int direction,
                                       PhaseReturnMode returnMode,
                                       int64_t returnSamples);
  [[nodiscard]] Result setPhaseEnabled(bool enabled);
  [[nodiscard]] Result phaseReset();
  [[nodiscard]] Result phaseResync();
  [[nodiscard]] Result setLivePhase(bool enabled,
                                    LivePhaseAssignment assignment,
                                    LivePhaseTarget target,
                                    PhaseWaveform waveform,
                                    double valueA,
                                    double valueB,
                                    int64_t cycleSamples,
                                    LivePhaseState::SyncMode syncMode,
                                    double rate,
                                    double depth);
  [[nodiscard]] Result setLivePhaseEnabled(bool enabled);
  [[nodiscard]] Result setLivePhaseAssignment(LivePhaseAssignment assignment);
  [[nodiscard]] Result resetLivePhase();
  [[nodiscard]] Result setAnalogTapeModule(AnalogTapeModule module, bool enabled);
  [[nodiscard]] Result setAnalogTapeModules(const AnalogTapeModules& modules);
  [[nodiscard]] Result setMachineLoop(char machineId, int64_t startSample, int64_t endSample, bool enabled);
  [[nodiscard]] Result toggleLoop();
  [[nodiscard]] Result toggleMachineLoop(char machineId);
  [[nodiscard]] Result beginLoopEdit(int mode, int64_t sample);
  [[nodiscard]] Result beginMachineLoopEdit(char machineId, int mode, int64_t sample);
  [[nodiscard]] Result updateLoopEdit(int64_t sample);
  [[nodiscard]] Result endLoopEdit();
  [[nodiscard]] Result setActiveTrack(int track);
  [[nodiscard]] Result startRecord(int track, int64_t startSample);
  [[nodiscard]] Result startMuteRecord(int track, int64_t startSample);
  [[nodiscard]] Result startRecordReplacing(int track, int64_t startSample);
  [[nodiscard]] Result stopRecord(int* takeIdOut);
  [[nodiscard]] Result setLoop(int64_t startSample, int64_t endSample, bool enabled);
  [[nodiscard]] Result setTapeGrid(int tapeId, const TapeGrid& grid);
  [[nodiscard]] Result jumpByGridDivision(int steps, int denominator);
  [[nodiscard]] Result beginKeyboardShuttle(int direction, double speed = 1.0);
  [[nodiscard]] Result advanceKeyboardShuttle(int64_t frames);
  [[nodiscard]] Result advanceKeyboardShuttleRealtime(int64_t frames) { return engine_.advanceKeyboardShuttle(frames); }
  [[nodiscard]] Result endKeyboardShuttle();
  [[nodiscard]] std::array<float, kChannels> readKeyboardShuttleMonitor() const { return engine_.readKeyboardShuttleMonitor(); }
  [[nodiscard]] Result splitSelectedByGridDivision(int denominator);
  [[nodiscard]] Result selectTake(int takeId);
  [[nodiscard]] Result toggleTakeSelection(int takeId);
  [[nodiscard]] Result toggleRegionUnderPlayhead();
  [[nodiscard]] Result clickTake(int takeId);
  [[nodiscard]] Result releaseTakeClick(int takeId, bool dragged);
  [[nodiscard]] Result splitSelectedAtPlayhead(int* leftTakeIdOut, int* rightTakeIdOut);
  [[nodiscard]] Result liftSelectedTake();
  [[nodiscard]] Result dropClipboardAtPlayhead(int* takeIdOut);
  [[nodiscard]] Result mergeDropClipboardAtPlayhead(int* takeIdOut);
  [[nodiscard]] Result phasePrint(char sourceMachineId,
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
                                  int* takeIdOut);
  [[nodiscard]] Result beginPhasePrintPreview(char sourceMachineId,
                                              char destinationMachineId,
                                              int destinationTrack,
                                              int64_t startSample,
                                              int64_t sourceStartSample,
                                              PhaseWaveform waveform,
                                              double valueA,
                                              double valueB,
                                              int64_t cycleSamples,
                                              double depth,
                                              PhasePrintTarget target);
  [[nodiscard]] Result updatePhasePrintPreview(PhaseWaveform waveform,
                                               double valueA,
                                               double valueB,
                                               int64_t cycleSamples,
                                               double depth,
                                               PhasePrintTarget target);
  [[nodiscard]] Result advancePhasePrintPreview(int64_t frames);
  void advancePhasePrintPreviewRealtime(int64_t frames);
  [[nodiscard]] Result clearPhasePrintPreview();
  [[nodiscard]] Result importAudioToTrack(const StereoBuffer& audio,
                                          int track,
                                          int64_t startSample,
                                          bool replaceOverlap,
                                          int* takeIdOut);
  [[nodiscard]] Result joinSelectedTake(int* takeIdOut);
  [[nodiscard]] Result reverseSelectedTake(int* takeIdOut);
  [[nodiscard]] Result applyGainToSelectedTake(float gain, int* takeIdOut);
  [[nodiscard]] Result normalizeSelectedTake(float targetPeak,
                                             int* takeIdOut,
                                             float* appliedGainOut = nullptr,
                                             float* peakOut = nullptr);
  [[nodiscard]] Result beginSlideGesture();
  [[nodiscard]] Result slideSelection(int64_t deltaSamples);
  [[nodiscard]] Result endSlideGesture();
  [[nodiscard]] Result beginTransfer(TransferMode mode);
  [[nodiscard]] Result cancelTransfer();
  [[nodiscard]] Result toggleTransferSourceTrack(int track);
  [[nodiscard]] Result completeTransferSelection();
  [[nodiscard]] Result completeBounceTransfer(int* takeIdOut);
  [[nodiscard]] Result startResampleTransfer(int64_t* startSampleOut);
  [[nodiscard]] Result beginResample(int targetTrack, bool replaceOverlap = true);
  [[nodiscard]] Result toggleResampleSourceTrack(int track);
  [[nodiscard]] Result setResampleReadHead(double sample);
  [[nodiscard]] Result setResampleReadSpeed(double speed);
  [[nodiscard]] Result setResampleReadDirection(int direction);
  [[nodiscard]] Result setResampleReadHeadRealtime(double sample) { return engine_.setResampleReadHead(sample); }
  [[nodiscard]] Result setResampleReadSpeedRealtime(double speed) { return engine_.setResampleReadSpeed(speed); }
  [[nodiscard]] Result advanceResample(int64_t frames);
  [[nodiscard]] Result advanceResampleRealtime(int64_t frames) { return engine_.advanceResample(frames); }
  [[nodiscard]] Result commitResample(int* takeIdOut);
  [[nodiscard]] Result cancelResample();
  [[nodiscard]] std::array<float, kChannels> readActiveResampleSource() const { return engine_.readActiveResampleSource(); }
  void finishTransfer();
  [[nodiscard]] bool transferRangeValid() const { return engine_.transferRangeValid(); }
  [[nodiscard]] int64_t transferStartSample() const { return engine_.transferStartSample(); }
  [[nodiscard]] Result setTrackLevel(int track, float level);
  [[nodiscard]] Result setTrackPan(int track, float pan);
  [[nodiscard]] Result setTrackMute(int track, bool mute);
  [[nodiscard]] Result setTrackSolo(int track, bool solo);
  [[nodiscard]] Result undo();
  [[nodiscard]] Result redo();

  [[nodiscard]] Result recordInputBlock(const ConstAudioBlock& input) { return engine_.recordInputBlock(input); }
  [[nodiscard]] Result processPlaybackBlock(const AudioBlock& output) { return engine_.processPlaybackBlock(output); }
  [[nodiscard]] Result processRecordMonitorBlock(const AudioBlock& output) const { return engine_.processRecordMonitorBlock(output); }
  [[nodiscard]] std::array<float, kChannels> readMixAt(int64_t timelineSample) const { return engine_.readMixAt(timelineSample); }
  [[nodiscard]] std::array<float, kChannels> readMixAtFromTracks(double timelineSample, uint8_t sourceTrackMask) const {
    return engine_.readMixAtFromTracks(timelineSample, sourceTrackMask);
  }
  [[nodiscard]] Result waveformForTakeView(int takeId,
                                           int64_t viewStartSample,
                                           int64_t viewLengthSamples,
                                           int binCount,
                                           std::vector<float>* peaksOut) const {
    return engine_.waveformForTakeView(takeId, viewStartSample, viewLengthSamples, binCount, peaksOut);
  }

  [[nodiscard]] Result restoreProject(const ProjectData& project);
  [[nodiscard]] Result restoreProjectBytes(const std::vector<uint8_t>& bytes);

  [[nodiscard]] ProjectData exportProject() const;
  [[nodiscard]] std::vector<uint8_t> exportProjectBytes() const;
  [[nodiscard]] std::vector<EngineEvent> drainEvents();

private:
  template <typename Command>
  Result runMutation(Command&& command, EngineEventKind eventKind) {
    const Result result = command();
    if (result.ok()) {
      refreshSnapshots(eventKind);
    }
    return result;
  }

  void refreshSnapshots(EngineEventKind eventKind);

  Engine engine_;
  Snapshot snapshot_{};
  UiSnapshot uiSnapshot_{};
  std::vector<EngineEvent> events_{};
};

} // namespace useless_taper
