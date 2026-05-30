#pragma once

#include "useless_taper_core/analog/transport_motor.hpp"
#include "useless_taper_core/engine_constants.hpp"
#include "useless_taper_core/engine_snapshot_types.hpp"
#include "useless_taper_core/engine_types.hpp"
#include "useless_taper_core/project_data.hpp"

#include <array>
#include <utility>
#include <vector>

namespace useless_taper {

class Engine {
public:
  explicit Engine(int sampleRate = 48000, int64_t tapeLengthSamples = 0);

  [[nodiscard]] int sampleRate() const { return sampleRate_; }
  [[nodiscard]] int64_t tapeLengthSamples() const { return tapeLengthSamples_; }
  [[nodiscard]] const Transport& transport() const { return transport_; }
  [[nodiscard]] const DualTapeState& dualTape() const { return dualTape_; }
  [[nodiscard]] bool dualTransportMotionActive() const;
  [[nodiscard]] const LivePhaseState& phase() const { return phase_; }
  [[nodiscard]] const AnalogTapeState& analogTape() const { return analogTape_; }
  [[nodiscard]] const TransferState& transfer() const { return transfer_; }
  [[nodiscard]] const ResampleRuntimeState& resample() const { return resample_; }
  [[nodiscard]] const KeyboardShuttleState& keyboardShuttle() const { return keyboardShuttle_; }

  Result createSource(const std::vector<float>& left, const std::vector<float>& right, int* sourceIdOut);
  Result createTake(int track,
                    int64_t startSample,
                    int64_t lengthSamples,
                    int sourceId,
                    int64_t sourceStartSample,
                    int64_t sourceLengthSamples,
                    int* takeIdOut);

  Result seek(int64_t sample);
  Result applyControlCommand(const ControlCommand& command);
  Result play();
  Result stop();
  Result setTransportDirection(int direction);
  Result setTransportSpeed(double speed);
  Result setDualMode(bool enabled);
  Result setMachinePlay(char machineId, bool playing);
  Result stopMachine(char machineId);
  Result seekMachine(char machineId, int64_t sample);
  Result setMachineSpeed(char machineId, double speed);
  Result setMachineDirection(char machineId, int direction);
  Result syncMachine(char targetMachineId, char sourceMachineId);
  Result resyncMachine(char targetMachineId, char sourceMachineId);
  Result setMachineDrift(char targetMachineId, char sourceMachineId, int64_t offsetSamples);
  Result clearMachineDrift();
  Result setPhaseProcess(bool enabled,
                         char referenceMachineId,
                         char targetMachineId,
                         int64_t amountSamples,
                         int64_t cycleSamples,
                         int direction,
                         PhaseReturnMode returnMode,
                         int64_t returnSamples);
  Result setPhaseEnabled(bool enabled);
  Result phaseReset();
  Result phaseResync();
  Result setLivePhase(bool enabled,
                      LivePhaseAssignment assignment,
                      LivePhaseTarget target,
                      PhaseWaveform waveform,
                      double valueA,
                      double valueB,
                      int64_t cycleSamples,
                      LivePhaseState::SyncMode syncMode,
                      double rate,
                      double depth);
  Result setLivePhaseEnabled(bool enabled);
  Result setLivePhaseAssignment(LivePhaseAssignment assignment);
  Result resetLivePhase();
  Result setAnalogTapeModule(AnalogTapeModule module, bool enabled);
  Result setAnalogTapeModules(const AnalogTapeModules& modules);
  Result setMachineLoop(char machineId, int64_t startSample, int64_t endSample, bool enabled);
  Result toggleLoop();
  Result toggleMachineLoop(char machineId);
  Result nudgeLoopByGridDivision(LoopNudgeTarget target, int direction, int denominator);
  Result beginLoopEdit(int mode, int64_t sample);
  Result beginMachineLoopEdit(char machineId, int mode, int64_t sample);
  Result updateLoopEdit(int64_t sample);
  Result endLoopEdit();
  Result advanceMachineTransport(char machineId, int64_t frames);
  Result advanceDualTransport(int64_t frames);
  Result setActiveTrack(int track);
  Result startRecord(int track, int64_t startSample);
  Result startMuteRecord(int track, int64_t startSample);
  Result startRecordReplacing(int track, int64_t startSample);
  Result recordInputBlock(const ConstAudioBlock& input);
  Result stopRecord(int* takeIdOut);
  Result setLoop(int64_t startSample, int64_t endSample, bool enabled);
  Result setTrackMixer(int track, const TrackMixer& mixer);
  Result setTrackLevel(int track, float level);
  Result setTrackPan(int track, float pan);
  Result setTrackMute(int track, bool mute);
  Result setTrackSolo(int track, bool solo);
  Result setTapeGrid(int tapeId, const TapeGrid& grid);
  [[nodiscard]] int64_t gridStepSamples(GridMode mode = GridMode::Off) const;
  [[nodiscard]] int64_t gridDivisionStepSamples(int denominator) const;
  Result jumpByGrid(int steps, GridMode mode = GridMode::Off);
  Result jumpByGridDivision(int steps, int denominator);
  Result beginKeyboardShuttle(int direction, double speed = 1.0);
  Result advanceKeyboardShuttle(int64_t frames);
  Result endKeyboardShuttle();
  [[nodiscard]] std::array<float, kChannels> readKeyboardShuttleMonitor() const;
  Result advanceTransport(int64_t frames);
  Result processPlaybackBlock(const AudioBlock& output);
  Result processRecordMonitorBlock(const AudioBlock& output) const;
  Result selectTake(int takeId);
  Result toggleTakeSelection(int takeId);
  Result toggleRegionUnderPlayhead();
  Result splitTakeAt(int takeId, int64_t splitSample, int* leftTakeIdOut, int* rightTakeIdOut);
  Result splitSelectedAtPlayhead(int* leftTakeIdOut, int* rightTakeIdOut);
  Result splitSelectedByGrid(GridMode mode = GridMode::Off);
  Result splitSelectedByGridDivision(int denominator);
  Result clickTake(int takeId);
  Result releaseTakeClick(int takeId, bool dragged);
  Result liftSelectedTake();
  Result dropClipboardAtPlayhead(int* takeIdOut);
  Result mergeDropClipboardAtPlayhead(int* takeIdOut);
  Result importAudioToTrack(const StereoBuffer& audio,
                            int track,
                            int64_t startSample,
                            bool replaceOverlap,
                            int* takeIdOut);
  Result bounceToTrack(int targetTrack, uint8_t sourceTrackMask, int64_t startSample, int64_t lengthSamples, int* takeIdOut);
  Result beginResample(int targetTrack, bool replaceOverlap = true);
  Result toggleResampleSourceTrack(int track);
  Result setResampleReadHead(double sample);
  Result setResampleReadSpeed(double speed);
  Result setResampleReadDirection(int direction);
  Result advanceResample(int64_t frames);
  Result commitResample(int* takeIdOut);
  Result cancelResample();
  [[nodiscard]] std::array<float, kChannels> readActiveResampleSource() const;
  Result phasePrint(char sourceMachineId,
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
  Result beginPhasePrintPreview(char sourceMachineId,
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
  Result updatePhasePrintPreview(PhaseWaveform waveform,
                                 double valueA,
                                 double valueB,
                                 int64_t cycleSamples,
                                 double depth,
                                 PhasePrintTarget target);
  Result advancePhasePrintPreview(int64_t frames);
  Result clearPhasePrintPreview();
  Result joinSelectedTake(int* takeIdOut);
  Result reverseSelectedTake(int* takeIdOut);
  Result applyGainToSelectedTake(float gain, int* takeIdOut);
  Result normalizeSelectedTake(float targetPeak, int* takeIdOut, float* appliedGainOut = nullptr, float* peakOut = nullptr);
  Result beginSlideGesture();
  Result slideSelection(int64_t deltaSamples);
  Result endSlideGesture();
  Result beginTransfer(TransferMode mode);
  Result cancelTransfer();
  Result toggleTransferSourceTrack(int track);
  Result completeTransferSelection();
  Result completeBounceTransfer(int* takeIdOut);
  Result startResampleTransfer(int64_t* startSampleOut);
  void finishTransfer();
  [[nodiscard]] int64_t transferStartSample() const;
  [[nodiscard]] int64_t transferLengthSamples() const;
  [[nodiscard]] bool transferRangeValid() const;
  Result undo();
  Result redo();

  [[nodiscard]] std::array<float, kChannels> readAt(int track, int64_t timelineSample) const;
  [[nodiscard]] std::array<float, kChannels> readMixAt(int64_t timelineSample) const;
  [[nodiscard]] std::array<float, kChannels> readMixAtFromTracks(double timelineSample, uint8_t sourceTrackMask) const;
  [[nodiscard]] TapeHeadPosition computeTapeHeadPosition(double nominalPosition,
                                                         const TapePathContext& context,
                                                         double speed) const;
  [[nodiscard]] StereoBuffer renderTrack(int track, int64_t startSample, int64_t lengthSamples) const;
  [[nodiscard]] StereoBuffer renderMix(int64_t startSample, int64_t lengthSamples) const;
  [[nodiscard]] StereoBuffer renderMachineMix(char machineId, int64_t lengthSamples) const;
  [[nodiscard]] StereoBuffer renderDualMix(int64_t lengthSamples) const;
  Result waveformForTakeView(int takeId,
                             int64_t viewStartSample,
                             int64_t viewLengthSamples,
                             int binCount,
                             std::vector<float>* peaksOut) const;
  [[nodiscard]] int64_t contentEndSample() const;
  [[nodiscard]] Snapshot snapshot() const;
  [[nodiscard]] UiSnapshot uiSnapshot() const;
  [[nodiscard]] ProjectData exportProject() const;
  [[nodiscard]] std::vector<uint8_t> exportProjectBytes() const;
  Result restoreProject(const ProjectData& project);
  Result restoreProjectBytes(const std::vector<uint8_t>& bytes);

private:
  struct Source {
    bool active = false;
    int id = 0;
    int64_t startFrame = 0;
    int64_t lengthFrames = 0;
    SourceAnalogMetadata analog;
  };

  struct Take {
    bool active = false;
    int id = 0;
    int tapeId = 0;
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
    bool selected = false;
  };

  struct Recording {
    struct Segment {
      int64_t sourceOffset = 0;
      int64_t startSample = 0;
      int64_t frames = 0;
      int direction = 1;
      double speed = 1.0;
    };

    bool active = false;
    int tapeId = 0;
    int track = 0;
    int64_t startSample = 0;
    int64_t sourceStartFrame = 0;
    int64_t frames = 0;
    int direction = 1;
    double speed = 1.0;
    char machineId = 0;
    bool loopEnabled = false;
    int64_t loopStartSample = 0;
    int64_t loopEndSample = 0;
    bool replaceExisting = false;
    bool muteRecord = false;
    std::array<bool, kTracks> muteRecordRestore{};
    int segmentCount = 0;
    std::array<Segment, kMaxRecordSegments> segments;
  };

  struct ClipboardTake {
    struct Entry {
      int64_t offset = 0;
      int64_t length = 0;
      int sourceId = 0;
      int64_t sourceStart = 0;
      int64_t sourceLength = 0;
      float gain = 1.0f;
      float pan = 0.0f;
      int64_t fadeIn = 0;
      int64_t fadeOut = 0;
    };

    bool valid = false;
    int track = 0;
    int64_t length = 0;
    int entryCount = 0;
    std::array<Entry, 8> entries;
    int sourceId = 0;
    int64_t sourceStart = 0;
    int64_t sourceLength = 0;
    float gain = 1.0f;
    float pan = 0.0f;
    int64_t fadeIn = 0;
    int64_t fadeOut = 0;
  };

  struct TakeState {
    bool present = false;
    Take take;
  };

  struct SourceState {
    bool present = false;
    Source source;
  };

  struct TakeChange {
    int id = 0;
    TakeState before;
    TakeState after;
  };

  struct SourceChange {
    int id = 0;
    SourceState before;
    SourceState after;
  };

  struct UndoDelta {
    std::array<TakeChange, kMaxUndoTakeChanges> takeChanges;
    int takeChangeCount = 0;
    std::array<SourceChange, 2> sourceChanges;
    int sourceChangeCount = 0;
    Transport beforeTransport;
    Transport afterTransport;
    ClipboardTake beforeClipboard;
    ClipboardTake afterClipboard;
    bool hasDualTapeChange = false;
    DualTapeState beforeDualTape;
    DualTapeState afterDualTape;
  };

  enum class LoopEditTarget {
    Main,
    Machine,
  };

  enum class LoopEditMode {
    Create = 0,
    Move = 1,
    ResizeStart = 2,
    ResizeEnd = 3,
  };

  struct LoopEditState {
    bool active = false;
    LoopEditTarget target = LoopEditTarget::Main;
    char machineId = 'A';
    LoopEditMode mode = LoopEditMode::Create;
    int64_t anchorSample = 0;
    int64_t baseStart = 0;
    int64_t baseEnd = 0;
  };

  enum class PendingTakeClickAction {
    None = 0,
    ToggleOffOnRelease = 1,
  };

  enum class SourceAnalogOperation {
    ExternalSource = 0,
    Recording = 1,
    Import = 2,
    Bounce = 3,
    Resample = 4,
    RenderEdit = 5,
  };

  struct PendingTakeClick {
    int takeId = 0;
    PendingTakeClickAction action = PendingTakeClickAction::None;

    [[nodiscard]] bool active() const { return action != PendingTakeClickAction::None; }
  };

  [[nodiscard]] const Source* findSource(int sourceId) const;
  [[nodiscard]] Take* findTake(int takeId);
  [[nodiscard]] const Take* findTake(int takeId) const;
  [[nodiscard]] const Take* findTakeAt(int track, int64_t timelineSample) const;
  [[nodiscard]] Take* findLeftAdjacent(const Take& take);
  [[nodiscard]] Take* findRightAdjacent(const Take& take);
  [[nodiscard]] bool overlapsExistingTake(int track, int64_t startSample, int64_t endSample) const;
  [[nodiscard]] bool overlapsExistingTakeExcept(int excludedTakeId, int track, int64_t startSample, int64_t endSample) const;
  [[nodiscard]] std::array<float, kChannels> readAtInterpolated(int track, double timelineSample) const;
  [[nodiscard]] std::array<float, kChannels> readMixAt(double timelineSample) const;
  [[nodiscard]] std::array<float, kChannels> readMachineAt(char machineId, double timelineSample) const;
  [[nodiscard]] TapePathContext makeMonitorTapePathContext() const;
  [[nodiscard]] TapePathContext makeRecordMonitorTapePathContext() const;
  [[nodiscard]] TapePathContext makeResampleTapePathContext() const;
  [[nodiscard]] const DualMachineState* findMachine(char machineId) const;
  [[nodiscard]] DualMachineState* findMachine(char machineId);
  [[nodiscard]] const DualMachineState* activeEditMachine() const;
  [[nodiscard]] DualMachineState* activeEditMachine();
  [[nodiscard]] int64_t loopEditDefaultStartSample(char machineId) const;
  [[nodiscard]] int64_t editPlayheadSample() const;
  void setEditPlayheadSample(int64_t sample);
  void syncDualMachineDirections();
  void applyLoopEditSample(int64_t sample);
  void clampMainPlayheadToLoop();
  void clampMachinePlayheadToLoop(DualMachineState& machine);
  void clearPendingTakeClick();
  [[nodiscard]] bool transportPhysicsActive() const;
  void setTransportPhysicsBypassed(bool bypassed);
  void syncTransportPhysicsState(bool enabled);
  [[nodiscard]] double advanceTransportPhysicalSpeed(int64_t frames);
  void syncDualMotorRuntime(size_t machineIndex);
  void syncAllDualMotorRuntimes();
  [[nodiscard]] double advanceDualMotorPhysicalSpeed(size_t machineIndex, int64_t frames);
  [[nodiscard]] bool anyDualMotorMotionActive() const;
  [[nodiscard]] std::array<float, kWaveformBins> waveformForTake(const Take& take) const;
  [[nodiscard]] std::array<float, kWaveformBins> waveformForSourceRange(int64_t sourceStartFrame, int64_t frames) const;
  [[nodiscard]] int64_t activeTapeContentEnd() const;
  [[nodiscard]] int freeSourceSlot() const;
  [[nodiscard]] int freeTakeSlot() const;
  [[nodiscard]] int64_t wrapOrClampPlayhead(int64_t sample) const;
  [[nodiscard]] double wrapOrClampPlayhead(double sample) const;
  [[nodiscard]] double wrapOrClampMachinePlayhead(const DualMachineState& machine, double sample) const;
  [[nodiscard]] bool validDualTapeState(const DualTapeState& state) const;
  [[nodiscard]] std::pair<int64_t, double> phaseSegmentForMachine(const DualMachineState& machine, int64_t maxFrames);
  [[nodiscard]] double livePhaseReadSpeedMultiplier(LivePhaseAssignment assignment, double positionSample) const;
  [[nodiscard]] int64_t livePhaseCycleSamples(LivePhaseAssignment assignment) const;
  [[nodiscard]] double livePhaseOriginSample(LivePhaseAssignment assignment) const;
  [[nodiscard]] SourceAnalogMetadata makeSourceAnalogMetadata(SourceAnalogOperation operation,
                                                              int targetTrack,
                                                              int64_t startSample,
                                                              int64_t lengthSamples,
                                                              uint8_t sourceTrackMask,
                                                              double recordedTapeSpeedIps = 15.0) const;
  [[nodiscard]] double phasePrintPreviewModValue(const PhasePrintPreviewState& preview, int64_t sampleOffset) const;
  [[nodiscard]] double phasePrintPreviewReadSample(const PhasePrintPreviewState& preview, int64_t elapsedSamples) const;
  [[nodiscard]] char machineIdForTrack(int track) const;
  [[nodiscard]] bool resampleSourcesStayOnOneMachine(uint8_t sourceTrackMask, char* machineIdOut = nullptr) const;
  [[nodiscard]] std::array<float, kChannels> readResampleSourceAt(double timelineSample) const;
  [[nodiscard]] double advanceResampleReadSample(double sample) const;
  void refreshPhasePrintPreviewHeads();
  void syncPlaybackPositionToTransport();
  Result jumpByGridToStep(int steps, int64_t step);
  Result startRecordingSegment();
  void reserveRealtimeRecordCapacity();
  void restoreMuteRecord(const Recording& recording);
  [[nodiscard]] TakeState captureTakeState(int takeId) const;
  [[nodiscard]] SourceState captureSourceState(int sourceId) const;
  void applyTakeState(const TakeState& state, int takeId);
  void applySourceState(const SourceState& state, int sourceId);
  void pushUndo(const UndoDelta& delta, bool clearRedoStack = true);
  void pushRedo(const UndoDelta& delta);
  void applyDeltaBefore(const UndoDelta& delta);
  void applyDeltaAfter(const UndoDelta& delta);
  void clearRedo();
  void clearTakeSelection();
  [[nodiscard]] bool canMergeSlideDelta(const UndoDelta& previous, const UndoDelta& next) const;

  int sampleRate_ = 48000;
  int64_t tapeLengthSamples_ = 0;
  Transport transport_;
  DualTapeState dualTape_;
  LivePhaseState phase_;
  AnalogTapeState analogTape_;
  bool transportPhysicsBypassed_ = false;
  PhasePrintPreviewState phasePrintPreview_;
  ResampleRuntimeState resample_;
  KeyboardShuttleState keyboardShuttle_;
  Transport resampleBeforeTransport_;
  DualTapeState resampleBeforeDualTape_;
  std::vector<float> resampleLeft_;
  std::vector<float> resampleRight_;
  TransferState transfer_;
  std::array<double, 2> dualPlaybackPosition_{0.0, 0.0};
  std::array<analog::TransportMotor, 2> dualMotors_;
  double playbackPosition_ = 0.0;
  analog::TransportMotor transportMotor_;
  Recording recording_;
  LoopEditState loopEdit_;
  PendingTakeClick pendingTakeClick_;
  ClipboardTake clipboard_;
  std::array<TrackMixer, kTracks> mixer_;
  std::array<TapeGrid, kMaxTapes> grids_;
  std::array<Source, kMaxSources> sources_;
  std::array<Take, kMaxTakes> takes_;
  std::vector<float> sourcePoolLeft_;
  std::vector<float> sourcePoolRight_;
  std::array<UndoDelta, kUndoLevels> undoStack_;
  int undoDepth_ = 0;
  std::array<UndoDelta, kUndoLevels> redoStack_;
  int redoDepth_ = 0;
  bool slideGestureActive_ = false;
  int slideGestureUndoIndex_ = -1;
  int nextSourceId_ = 1;
  int nextTakeId_ = 1;
};

const char* errorCodeName(ErrorCode code);

} // namespace useless_taper
