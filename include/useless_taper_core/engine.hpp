#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace useless_taper {

constexpr int kTracks = 4;
constexpr int kChannels = 2;
constexpr int kMaxTapes = 8;
constexpr int kMaxTakes = 512;
constexpr int kMaxSources = 512;
constexpr int kUndoLevels = 7;
constexpr int kEventQueueSize = 128;
constexpr int kMaxRecordSegments = 512;
constexpr int kWaveformBins = 512;
constexpr int kMaxUndoTakeChanges = kMaxTakes;
constexpr int kProjectFormatVersion = 2;
constexpr int64_t kDefaultTapeLengthSeconds = 10 * 60;

enum class GridMode {
  Off = 0,
  Beat = 1,
  Bar = 2,
};

enum class TransferMode {
  None = 0,
  Bounce = 1,
  Resample = 2,
};

enum class ErrorCode {
  Ok,
  InvalidArgument,
  InvalidState,
  NoFreeSourceSlot,
  NoFreeTakeSlot,
  SourceNotFound,
  TakeNotFound,
  SourceRangeInvalid,
  OverlapDetected,
  ZeroLengthTake,
  InvalidSplit,
  ClipboardEmpty,
  JoinNotPossible,
  UndoEmpty,
  RedoEmpty,
};

struct Result {
  ErrorCode code = ErrorCode::Ok;

  [[nodiscard]] bool ok() const { return code == ErrorCode::Ok; }
};

struct Transport {
  bool isPlaying = false;
  bool isRecording = false;
  bool isArmed = false;
  int direction = 1;
  double desiredSpeed = 1.0;
  double targetSpeed = 1.0;
  double actualSpeed = 1.0;
  bool physicsEnabled = false;
  int64_t playheadSample = 0;
  int activeTrack = 0;
  int activeTapeId = 0;
  int selectedTakeId = 0;
  bool loopEnabled = false;
  int64_t loopStartSample = 0;
  int64_t loopEndSample = 0;
};

struct TrackMixer {
  float level = 1.0f;
  float pan = 0.0f;
  bool mute = false;
  bool solo = false;
};

struct TapeGrid {
  double bpm = 120.0;
  int beatsPerBar = 4;
  int beatUnit = 4;
  GridMode mode = GridMode::Off;
};

struct DualMachineState {
  char id = 'A';
  std::array<int, 2> tracks{0, 1};
  int64_t playheadSample = 0;
  bool isPlaying = false;
  int direction = 1;
  int localDirection = 1;
  double speed = 1.0;
  bool loopEnabled = false;
  int64_t loopStartSample = 0;
  int64_t loopEndSample = 0;
};

struct DualTapeState {
  bool enabled = false;
  int globalDirection = 1;
  char activeMachineId = 'A';
  std::array<DualMachineState, 2> machines{DualMachineState{'A', {0, 1}}, DualMachineState{'B', {2, 3}}};
};

struct TransferState {
  TransferMode mode = TransferMode::None;
  int targetTrack = 0;
  uint8_t sourceTrackMask = 0;
  int phase = 0;
};

struct TakeSnapshot {
  int id = 0;
  int tapeId = 0;
  int track = 0;
  int64_t startSample = 0;
  int64_t lengthSamples = 0;
  int sourceId = 0;
  int64_t sourceStartSample = 0;
  int64_t sourceLengthSamples = 0;
  float gain = 1.0f;
  float pan = 0.0f;
  int64_t fadeInSamples = 0;
  int64_t fadeOutSamples = 0;
  bool selected = false;
  std::array<float, kWaveformBins> waveform{};
  int waveformBinCount = kWaveformBins;
};

struct Snapshot {
  Transport transport;
  DualTapeState dualTape;
  TransferState transfer;
  std::array<TrackMixer, kTracks> mixer;
  TapeGrid grid;
  std::vector<TakeSnapshot> takes;
  bool canUndo = false;
  bool canRedo = false;
};

struct UiSnapshot {
  Transport transport;
  DualTapeState dualTape;
  TransferState transfer;
  std::array<TrackMixer, kTracks> mixer;
  TapeGrid grid;
  std::array<TakeSnapshot, kMaxTakes> takes;
  int takeCount = 0;
  bool recordingPreviewValid = false;
  int recordingPreviewTrack = 0;
  int64_t recordingPreviewStartSample = 0;
  int64_t recordingPreviewLengthSamples = 0;
  std::array<float, kWaveformBins> recordingPreviewWaveform{};
  int recordingPreviewWaveformBinCount = kWaveformBins;
  bool clipboardValid = false;
  int64_t clipboardLengthSamples = 0;
  bool canUndo = false;
  bool canRedo = false;
};

struct StereoBuffer {
  std::vector<float> left;
  std::vector<float> right;
};

struct ProjectSourceData {
  int id = 0;
  std::vector<float> left;
  std::vector<float> right;
};

struct ProjectTakeData {
  int id = 0;
  int tapeId = 0;
  int track = 0;
  int64_t startSample = 0;
  int64_t lengthSamples = 0;
  int sourceId = 0;
  int64_t sourceStartSample = 0;
  int64_t sourceLengthSamples = 0;
  float gain = 1.0f;
  float pan = 0.0f;
  int64_t fadeInSamples = 0;
  int64_t fadeOutSamples = 0;
  bool selected = false;
};

struct ProjectData {
  int formatVersion = kProjectFormatVersion;
  int sampleRate = 48000;
  int64_t tapeLengthSamples = 48000 * kDefaultTapeLengthSeconds;
  Transport transport;
  DualTapeState dualTape;
  std::array<TrackMixer, kTracks> mixer;
  std::array<TapeGrid, kMaxTapes> grids;
  std::vector<ProjectSourceData> sources;
  std::vector<ProjectTakeData> takes;
};

struct AudioBlock {
  float* left = nullptr;
  float* right = nullptr;
  int64_t frames = 0;
};

struct ConstAudioBlock {
  const float* left = nullptr;
  const float* right = nullptr;
  int64_t frames = 0;
};

class Engine {
public:
  explicit Engine(int sampleRate = 48000, int64_t tapeLengthSamples = 0);

  [[nodiscard]] int sampleRate() const { return sampleRate_; }
  [[nodiscard]] int64_t tapeLengthSamples() const { return tapeLengthSamples_; }
  [[nodiscard]] const Transport& transport() const { return transport_; }
  [[nodiscard]] const DualTapeState& dualTape() const { return dualTape_; }
  [[nodiscard]] const TransferState& transfer() const { return transfer_; }

  Result createSource(const std::vector<float>& left, const std::vector<float>& right, int* sourceIdOut);
  Result createTake(int track,
                    int64_t startSample,
                    int64_t lengthSamples,
                    int sourceId,
                    int64_t sourceStartSample,
                    int64_t sourceLengthSamples,
                    int* takeIdOut);

  Result seek(int64_t sample);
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
  Result setMachineLoop(char machineId, int64_t startSample, int64_t endSample, bool enabled);
  Result toggleLoop();
  Result toggleMachineLoop(char machineId);
  Result beginLoopEdit(int mode, int64_t sample);
  Result beginMachineLoopEdit(char machineId, int mode, int64_t sample);
  Result updateLoopEdit(int64_t sample);
  Result endLoopEdit();
  Result advanceMachineTransport(char machineId, int64_t frames);
  Result advanceDualTransport(int64_t frames);
  Result setActiveTrack(int track);
  Result startRecord(int track, int64_t startSample);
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
  Result advanceTransport(int64_t frames);
  Result processPlaybackBlock(const AudioBlock& output);
  Result selectTake(int takeId);
  Result toggleTakeSelection(int takeId);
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
  };

  enum class LoopEditTarget {
    Main,
    Machine,
  };

  struct LoopEditState {
    bool active = false;
    LoopEditTarget target = LoopEditTarget::Main;
    char machineId = 'A';
    int mode = 0;
    int64_t anchorSample = 0;
    int64_t baseStart = 0;
    int64_t baseEnd = 0;
  };

  struct PendingTakeClick {
    bool active = false;
    int takeId = 0;
    bool togglesOff = false;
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
  [[nodiscard]] const DualMachineState* findMachine(char machineId) const;
  [[nodiscard]] DualMachineState* findMachine(char machineId);
  [[nodiscard]] const DualMachineState* activeEditMachine() const;
  [[nodiscard]] DualMachineState* activeEditMachine();
  [[nodiscard]] int64_t loopEditDefaultStartSample(char machineId) const;
  [[nodiscard]] int64_t editPlayheadSample() const;
  void setEditPlayheadSample(int64_t sample);
  void syncDualMachineDirections();
  void applyLoopEditSample(int64_t sample);
  void clearPendingTakeClick();
  [[nodiscard]] std::array<float, kWaveformBins> waveformForTake(const Take& take) const;
  [[nodiscard]] std::array<float, kWaveformBins> waveformForSourceRange(int64_t sourceStartFrame, int64_t frames) const;
  [[nodiscard]] int64_t activeTapeContentEnd() const;
  [[nodiscard]] int freeSourceSlot() const;
  [[nodiscard]] int freeTakeSlot() const;
  [[nodiscard]] int64_t wrapOrClampPlayhead(int64_t sample) const;
  [[nodiscard]] double wrapOrClampPlayhead(double sample) const;
  [[nodiscard]] double wrapOrClampMachinePlayhead(const DualMachineState& machine, double sample) const;
  [[nodiscard]] bool validDualTapeState(const DualTapeState& state) const;
  void syncPlaybackPositionToTransport();
  Result jumpByGridToStep(int steps, int64_t step);
  Result startRecordingSegment();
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
  TransferState transfer_;
  std::array<double, 2> dualPlaybackPosition_{0.0, 0.0};
  double playbackPosition_ = 0.0;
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
