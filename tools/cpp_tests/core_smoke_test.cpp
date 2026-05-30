#include "useless_taper_core/engine.hpp"
#include "useless_taper_core/engine_controller.hpp"
#include "useless_taper_core/audio_file.hpp"

#include <cassert>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using useless_taper::Engine;
using useless_taper::ErrorCode;
using useless_taper::GridMode;
using useless_taper::AudioBlock;
using useless_taper::AnalogTapeModule;
using useless_taper::AnalogTapeModules;
using useless_taper::ConstAudioBlock;
using useless_taper::ControlCommand;
using useless_taper::ControlCommandType;
using useless_taper::LivePhaseAssignment;
using useless_taper::LivePhaseTarget;
using useless_taper::PhaseReturnMode;
using useless_taper::PhasePrintTarget;
using useless_taper::PhaseWaveform;
using useless_taper::ProjectData;
using useless_taper::RecordMode;
using useless_taper::TapeHeadPosition;
using useless_taper::TapePathContext;
using useless_taper::TapePathKind;
using useless_taper::TapeGrid;
using useless_taper::TrackMixer;
using useless_taper::loadAudioFileAsStereo;

namespace {

void expect(bool condition, const char* message) {
  if (!condition) {
    std::cerr << "failed: " << message << "\n";
    std::exit(1);
  }
}

void expectNear(float actual, float expected, const char* message) {
  if (std::fabs(actual - expected) > 0.00001f) {
    std::cerr << "failed: " << message << " expected " << expected << " got " << actual << "\n";
    std::exit(1);
  }
}

float maxRecordingPreviewPeak(const useless_taper::RecordingPreviewSnapshot& preview) {
  float peak = 0.0f;
  for (int i = 0; i < preview.waveformBinCount; ++i) {
    peak = std::max(peak, preview.waveform[static_cast<size_t>(i)]);
  }
  return peak;
}

ControlCommand controlCommand(ControlCommandType type) {
  ControlCommand command;
  command.type = type;
  return command;
}

ControlCommand controlCommandValue(ControlCommandType type, double value) {
  ControlCommand command = controlCommand(type);
  command.value = value;
  return command;
}

ControlCommand controlCommandTrackValue(ControlCommandType type, int track, double value) {
  ControlCommand command = controlCommandValue(type, value);
  command.track = track;
  return command;
}

ControlCommand controlCommandDirection(ControlCommandType type, int direction) {
  ControlCommand command = controlCommand(type);
  command.direction = direction;
  return command;
}

void expectBuffersNear(const useless_taper::StereoBuffer& actual,
                       const useless_taper::StereoBuffer& expected,
                       const char* message) {
  expect(actual.left.size() == expected.left.size(), message);
  expect(actual.right.size() == expected.right.size(), message);
  for (size_t i = 0; i < actual.left.size(); ++i) {
    expectNear(actual.left[i], expected.left[i], message);
    expectNear(actual.right[i], expected.right[i], message);
  }
}

void writeU16(std::ofstream& out, uint16_t value) {
  out.put(static_cast<char>(value & 0xffu));
  out.put(static_cast<char>((value >> 8u) & 0xffu));
}

void writeU32(std::ofstream& out, uint32_t value) {
  for (int shift = 0; shift < 32; shift += 8) {
    out.put(static_cast<char>((value >> shift) & 0xffu));
  }
}

void writeStereoPcm16Wav(const std::string& path, const std::vector<int16_t>& interleaved, int sampleRate) {
  expect(interleaved.size() % 2 == 0, "wav fixture must be stereo");
  std::ofstream out(path, std::ios::binary);
  expect(out.good(), "open wav fixture for writing");
  const uint32_t dataBytes = static_cast<uint32_t>(interleaved.size() * sizeof(int16_t));
  out.write("RIFF", 4);
  writeU32(out, 36u + dataBytes);
  out.write("WAVE", 4);
  out.write("fmt ", 4);
  writeU32(out, 16);
  writeU16(out, 1);
  writeU16(out, 2);
  writeU32(out, static_cast<uint32_t>(sampleRate));
  writeU32(out, static_cast<uint32_t>(sampleRate * 2 * sizeof(int16_t)));
  writeU16(out, static_cast<uint16_t>(2 * sizeof(int16_t)));
  writeU16(out, 16);
  out.write("data", 4);
  writeU32(out, dataBytes);
  for (const int16_t sample : interleaved) {
    writeU16(out, static_cast<uint16_t>(sample));
  }
}

int addSource(Engine& engine, int length, float offset = 0.0f) {
  std::vector<float> left(static_cast<size_t>(length));
  std::vector<float> right(static_cast<size_t>(length));
  for (int i = 0; i < length; ++i) {
    left[static_cast<size_t>(i)] = offset + static_cast<float>(i);
    right[static_cast<size_t>(i)] = -(offset + static_cast<float>(i));
  }
  int sourceId = 0;
  expect(engine.createSource(left, right, &sourceId).ok(), "create source");
  return sourceId;
}

int addConstantSource(Engine& engine, int length, float leftValue, float rightValue = 0.0f) {
  std::vector<float> left(static_cast<size_t>(length), leftValue);
  std::vector<float> right(static_cast<size_t>(length), rightValue);
  int sourceId = 0;
  expect(engine.createSource(left, right, &sourceId).ok(), "create constant source");
  return sourceId;
}

void testEmptySnapshot() {
  Engine engine;
  const auto snap = engine.snapshot();
  expect(snap.takes.empty(), "empty engine has no takes");
  expect(snap.transport.activeTrack == 0, "active track defaults to zero");
  expect(engine.tapeLengthSamples() == 48000 * 10 * 60, "default C++ tape length is ten minutes");
  const auto ui = engine.uiSnapshot();
  expect(ui.takeCount == 0, "empty ui snapshot has no takes");
  expect(!ui.clipboardValid, "empty ui snapshot has no clipboard");
}

void testCreateSourceAndTake() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 100);
  int takeId = 0;
  expect(engine.createTake(0, 10, 50, sourceId, 0, 50, &takeId).ok(), "create take");
  expect(takeId == 1, "first take id");
  expect(engine.snapshot().takes.size() == 1, "snapshot has take");
  expectNear(engine.readAt(0, 10)[0], 0.0f, "read take first sample left");
  expectNear(engine.readAt(0, 59)[0], 49.0f, "read take last sample left");
  expectNear(engine.readAt(0, 60)[0], 0.0f, "gap after take is silence");
}

void testRejectOverlap() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 100);
  int takeId = 0;
  expect(engine.createTake(0, 0, 50, sourceId, 0, 50, &takeId).ok(), "create base take");
  expect(engine.createTake(0, 25, 10, sourceId, 0, 10, &takeId).code == ErrorCode::OverlapDetected,
         "reject same-track overlap");
  expect(engine.createTake(1, 25, 10, sourceId, 0, 10, &takeId).ok(), "allow different-track overlap");
}

void testRenderMixAndMixer() {
  Engine engine(48000, 48000 * 60);
  const int sourceA = addSource(engine, 8);
  const int sourceB = addSource(engine, 8, 100.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 8, sourceA, 0, 8, &takeId).ok(), "track 0 take");
  expect(engine.createTake(1, 0, 8, sourceB, 0, 8, &takeId).ok(), "track 1 take");

  TrackMixer muted;
  muted.mute = true;
  expect(engine.setTrackMixer(1, muted).ok(), "mute track 1");

  const auto mix = engine.renderMix(0, 4);
  expectNear(mix.left[0], 0.0f, "mix sample 0 excludes muted track");
  expectNear(mix.left[3], 3.0f, "mix sample 3 excludes muted track");
}

void testSourceTapeTimeMapping() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 8);
  int takeId = 0;
  expect(engine.createTake(0, 0, 4, sourceId, 0, 8, &takeId).ok(), "create 2x source mapped take");
  expectNear(engine.readAt(0, 0)[0], 0.0f, "mapped sample 0");
  expectNear(engine.readAt(0, 1)[0], 2.0f, "mapped sample 1");
  expectNear(engine.readAt(0, 3)[0], 6.0f, "mapped sample 3");
}

void testTransportLoopWrap() {
  Engine engine(48000, 1000);
  expect(engine.seek(95).ok(), "seek");
  expect(engine.setLoop(90, 100, true).ok(), "set loop");
  expect(engine.transport().playheadSample == 95, "set loop preserves playhead inside loop");
  expect(engine.seek(95).ok(), "seek inside loop");
  expect(engine.advanceTransport(8).ok(), "advance with loop");
  expect(engine.transport().playheadSample == 93, "loop wraps playhead");
}

void testLoopClampDuringSetAndEdit() {
  Engine engine(48000, 1000);
  expect(engine.seek(40).ok(), "seek before loop");
  expect(engine.setLoop(100, 200, true).ok(), "set loop clamps before");
  expect(engine.transport().playheadSample == 100, "playhead before loop clamps to start");
  expect(engine.seek(260).ok(), "seek after loop");
  expect(engine.setLoop(100, 200, true).ok(), "set loop clamps after");
  expect(engine.transport().playheadSample == 200, "playhead after loop clamps to end");
  expect(engine.seek(150).ok(), "seek inside loop");
  expect(engine.beginLoopEdit(0, 300).ok(), "begin loop edit after playhead");
  expect(engine.transport().playheadSample == 300, "loop edit clamps inside new one-point region");
  expect(engine.updateLoopEdit(360).ok(), "extend loop edit");
  expect(engine.transport().playheadSample == 300, "loop edit preserves playhead inside");
  expect(engine.updateLoopEdit(120).ok(), "move edit before playhead");
  expect(engine.transport().playheadSample == 300, "loop edit preserves playhead inside reversed drag range");
  expect(engine.updateLoopEdit(260).ok(), "shrink edit below playhead");
  expect(engine.transport().playheadSample == 300, "loop edit preserves playhead on edited end");
}

void testActiveLoopBoundsManualPlayheadMovement() {
  Engine engine(48000, 1000);
  expect(engine.setLoop(100, 200, true).ok(), "set bounded loop");
  expect(engine.seek(40).ok(), "seek before bounded loop");
  expect(engine.transport().playheadSample == 100, "seek before loop clamps to start");
  expect(engine.seek(260).ok(), "seek after bounded loop");
  expect(engine.transport().playheadSample == 200, "seek after loop clamps to end");
  expect(engine.jumpByGridDivision(1, 1).ok(), "grid jump cannot leave loop end");
  expect(engine.transport().playheadSample == 200, "grid jump clamps to loop end");
  expect(engine.beginKeyboardShuttle(-1, 8.0).ok(), "bounded shuttle begin reverse");
  expect(engine.advanceKeyboardShuttle(100).ok(), "bounded shuttle reverse");
  expect(engine.transport().playheadSample == 100, "keyboard shuttle clamps to loop start");
  expect(engine.endKeyboardShuttle().ok(), "bounded shuttle end");

  expect(engine.setDualMode(true).ok(), "bounded machine dual");
  expect(engine.setMachineLoop('B', 300, 350, true).ok(), "bounded machine loop");
  expect(engine.seekMachine('B', 280).ok(), "machine seek before loop");
  expect(engine.dualTape().machines[1].playheadSample == 300, "machine seek clamps to start");
  expect(engine.seekMachine('B', 380).ok(), "machine seek after loop");
  expect(engine.dualTape().machines[1].playheadSample == 350, "machine seek clamps to end");
  expect(engine.setActiveTrack(2).ok(), "active machine track");
  expect(engine.beginKeyboardShuttle(-1, 8.0).ok(), "machine bounded shuttle begin reverse");
  expect(engine.advanceKeyboardShuttle(100).ok(), "machine bounded shuttle reverse");
  expect(engine.dualTape().machines[1].playheadSample == 300, "machine shuttle clamps to loop start");
  expect(engine.endKeyboardShuttle().ok(), "machine bounded shuttle end");
}

void testStopRewindsToActiveLoopStart() {
  Engine engine(48000, 1000);
  expect(engine.seek(400).ok(), "seek before loop");
  expect(engine.setLoop(120, 180, true).ok(), "set rewind loop");
  expect(engine.seek(150).ok(), "seek inside rewind loop");
  expect(engine.play().ok(), "play before loop stop");
  expect(engine.stop().ok(), "first stop only stops playback");
  expect(!engine.transport().isPlaying, "stop clears playback");
  expect(engine.transport().playheadSample == 150, "first stop preserves playhead");
  expect(engine.stop().ok(), "second stop rewinds to loop start");
  expect(engine.transport().playheadSample == 120, "second stop uses loop start as zero");
  expect(engine.setLoop(120, 180, false).ok(), "disable rewind loop");
  expect(engine.seek(150).ok(), "seek without loop");
  expect(engine.stop().ok(), "stop rewinds to tape start");
  expect(engine.transport().playheadSample == 0, "stop uses tape zero without loop");
}

void testDualTapeV0TransportSnapshotAndRender() {
  Engine engine(48000, 100);
  const int sourceA = addSource(engine, 20);
  const int sourceB = addSource(engine, 20, 100.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 20, sourceA, 0, 20, &takeId).ok(), "dual A take");
  expect(engine.createTake(2, 0, 20, sourceB, 0, 20, &takeId).ok(), "dual B take");

  expect(engine.setDualMode(true).ok(), "enable dual");
  expect(engine.seekMachine('A', 0).ok(), "seek A");
  expect(engine.seekMachine('B', 10).ok(), "seek B");
  expect(engine.setMachineSpeed('A', 2.0).ok(), "speed A");
  expect(engine.setMachineDirection('B', -1).ok(), "direction B");
  expect(engine.setMachinePlay('A', true).ok(), "play A");
  expect(engine.setMachinePlay('B', true).ok(), "play B");
  expect(engine.advanceDualTransport(3).ok(), "advance dual");

  const auto snap = engine.snapshot();
  expect(snap.dualTape.enabled, "dual snapshot enabled");
  expect(snap.dualTape.machines[0].playheadSample == 6, "A advanced by speed");
  expect(snap.dualTape.machines[1].playheadSample == 7, "B advanced reverse");

  const auto rendered = engine.renderDualMix(3);
  expectNear(rendered.left[0], 113.0f, "dual mix left 0");
  expectNear(rendered.left[1], 114.0f, "dual mix left 1");
  expectNear(rendered.left[2], 115.0f, "dual mix left 2");
  expectNear(rendered.right[0], -113.0f, "dual mix right 0");
}

void testDualTapeV0ProjectRestore() {
  Engine engine(48000, 100);
  expect(engine.setDualMode(true).ok(), "enable dual restore");
  expect(engine.setMachineLoop('A', 10, 20, true).ok(), "loop A restore");
  expect(engine.seekMachine('A', 12).ok(), "seek A restore");
  expect(engine.seekMachine('B', 40).ok(), "seek B restore");
  expect(engine.setMachineSpeed('B', 0.5).ok(), "speed B restore");
  expect(engine.setMachineDirection('B', -1).ok(), "direction B restore");

  const ProjectData project = engine.exportProject();
  Engine restored(48000, 100);
  expect(restored.restoreProject(project).ok(), "restore dual project");
  const auto snap = restored.snapshot();
  expect(snap.dualTape.enabled, "restored dual enabled");
  expect(snap.dualTape.machines[0].playheadSample == 12, "restored A playhead");
  expect(snap.dualTape.machines[0].loopEnabled, "restored A loop");
  expect(snap.dualTape.machines[1].playheadSample == 40, "restored B playhead");
  expectNear(static_cast<float>(snap.dualTape.machines[1].speed), 0.5f, "restored B speed");
  expect(snap.dualTape.machines[1].direction == -1, "restored B direction");

  const std::vector<uint8_t> bytes = engine.exportProjectBytes();
  Engine restoredBytes(48000, 100);
  expect(restoredBytes.restoreProjectBytes(bytes).ok(), "restore dual project bytes");
  const auto byteSnap = restoredBytes.snapshot();
  expect(byteSnap.dualTape.enabled, "byte restored dual enabled");
  expect(byteSnap.dualTape.machines[0].playheadSample == 12, "byte restored A playhead");
  expect(byteSnap.dualTape.machines[0].loopEnabled, "byte restored A loop");
  expect(byteSnap.dualTape.machines[1].playheadSample == 40, "byte restored B playhead");
  expectNear(static_cast<float>(byteSnap.dualTape.machines[1].speed), 0.5f, "byte restored B speed");
  expect(byteSnap.dualTape.machines[1].direction == -1, "byte restored B direction");
}

void testDualTapeV0PlaybackBlockMixesAndAdvancesPlayingMachines() {
  Engine engine(48000, 100);
  const int sourceA = addSource(engine, 20);
  const int sourceB = addSource(engine, 20, 100.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 20, sourceA, 0, 20, &takeId).ok(), "dual block A take");
  expect(engine.createTake(2, 0, 20, sourceB, 0, 20, &takeId).ok(), "dual block B take");
  expect(engine.setDualMode(true).ok(), "dual block enable");
  expect(engine.seekMachine('A', 0).ok(), "dual block seek A");
  expect(engine.seekMachine('B', 10).ok(), "dual block seek B");
  expect(engine.setMachinePlay('A', true).ok(), "dual block play A");
  expect(engine.setMachinePlay('B', false).ok(), "dual block stop B");

  std::vector<float> left(4, -1.0f);
  std::vector<float> right(4, -1.0f);
  expect(engine.processPlaybackBlock({left.data(), right.data(), 4}).ok(), "dual block process");
  expectNear(left[0], 0.0f, "dual block A only left 0");
  expectNear(left[3], 3.0f, "dual block A only left 3");
  auto snap = engine.snapshot();
  expect(snap.dualTape.machines[0].playheadSample == 4, "dual block advances A");
  expect(snap.dualTape.machines[1].playheadSample == 10, "dual block leaves stopped B");

  expect(engine.setMachinePlay('B', true).ok(), "dual block play B");
  expect(engine.processPlaybackBlock({left.data(), right.data(), 2}).ok(), "dual block process both");
  expectNear(left[0], 114.0f, "dual block A plus B left 0");
  snap = engine.snapshot();
  expect(snap.dualTape.machines[0].playheadSample == 6, "dual block advances A again");
  expect(snap.dualTape.machines[1].playheadSample == 12, "dual block advances B");
}

void testDualTapeGlobalTransportControlsBothMachines() {
  Engine engine(48000, 100);
  expect(engine.setDualMode(true).ok(), "dual global enable");
  expect(engine.setMachinePlay('A', false).ok(), "dual global A initially stopped");
  expect(engine.setMachinePlay('B', false).ok(), "dual global B initially stopped");
  expect(engine.play().ok(), "dual global play");
  auto snap = engine.snapshot();
  expect(snap.dualTape.machines[0].isPlaying, "dual global play starts A");
  expect(snap.dualTape.machines[1].isPlaying, "dual global play starts B");
  expect(engine.setTransportSpeed(2.0).ok(), "dual global speed");
  snap = engine.snapshot();
  expectNear(static_cast<float>(snap.dualTape.machines[0].speed), 2.0f, "dual global speed A");
  expectNear(static_cast<float>(snap.dualTape.machines[1].speed), 2.0f, "dual global speed B");
  expect(engine.setTransportDirection(-1).ok(), "dual global direction");
  snap = engine.snapshot();
  expect(snap.dualTape.machines[0].direction == -1, "dual global direction A");
  expect(snap.dualTape.machines[1].direction == -1, "dual global direction B");
  expect(engine.stop().ok(), "dual global stop");
  snap = engine.snapshot();
  expect(!snap.dualTape.machines[0].isPlaying, "dual global stop stops A");
  expect(!snap.dualTape.machines[1].isPlaying, "dual global stop stops B");
  expect(engine.seekMachine('A', 20).ok(), "dual global stop seek A");
  expect(engine.seekMachine('B', 30).ok(), "dual global stop seek B");
  expect(engine.stop().ok(), "dual global stop second press rewinds");
  snap = engine.snapshot();
  expect(snap.dualTape.machines[0].playheadSample == 0, "dual global stop rewinds A");
  expect(snap.dualTape.machines[1].playheadSample == 0, "dual global stop rewinds B");
}

void testDualTapeMachineStopRewindsStoppedMachine() {
  Engine engine(48000, 100);
  expect(engine.setDualMode(true).ok(), "dual machine stop enable");
  expect(engine.seekMachine('A', 25).ok(), "dual machine stop seek A");
  expect(engine.setMachinePlay('A', true).ok(), "dual machine stop play A");
  expect(engine.stopMachine('A').ok(), "dual machine stop first press");
  auto snap = engine.snapshot();
  expect(!snap.dualTape.machines[0].isPlaying, "dual machine stop stops A");
  expect(snap.dualTape.machines[0].playheadSample == 25, "dual machine stop first press keeps A playhead");
  expect(engine.stopMachine('A').ok(), "dual machine stop second press");
  snap = engine.snapshot();
  expect(snap.dualTape.machines[0].playheadSample == 0, "dual machine stop second press rewinds A");
}

void testDualTapeInheritsNormalTransportWhenEnabled() {
  Engine engine(48000, 100);
  expect(engine.setDualMode(true).ok(), "dual inherit initial enable");
  expect(engine.setTransportDirection(1).ok(), "dual inherit clear direction");
  expect(engine.setMachineDirection('A', 1).ok(), "dual inherit clear A");
  expect(engine.setMachineDirection('B', 1).ok(), "dual inherit clear B");
  expect(engine.setDualMode(false).ok(), "dual inherit disable");
  expect(engine.setTransportDirection(-1).ok(), "dual inherit normal reverse");
  expect(engine.setTransportSpeed(2.0).ok(), "dual inherit normal speed");
  expect(engine.setDualMode(true).ok(), "dual inherit enable again");
  const auto snap = engine.snapshot();
  expect(snap.dualTape.machines[0].direction == -1, "dual inherit reverse A");
  expect(snap.dualTape.machines[1].direction == -1, "dual inherit reverse B");
  expectNear(static_cast<float>(snap.dualTape.machines[0].speed), 2.0f, "dual inherit speed A");
  expectNear(static_cast<float>(snap.dualTape.machines[1].speed), 2.0f, "dual inherit speed B");
}

void testDualTapeReverseAndEditPlayheadUseMachineState() {
  Engine engine(100, 2000);
  expect(engine.setDualMode(true).ok(), "dual edit enable");
  expect(engine.setMachineDirection('B', -1).ok(), "dual local reverse B");
  expect(engine.setTransportDirection(-1).ok(), "dual global reverse on");
  auto snap = engine.snapshot();
  expect(snap.dualTape.machines[0].direction == -1, "dual global reverse A");
  expect(snap.dualTape.machines[1].direction == -1, "dual global reverse B");
  expect(engine.setTransportDirection(1).ok(), "dual global reverse off");
  snap = engine.snapshot();
  expect(snap.dualTape.machines[0].direction == 1, "dual global reverse off restores A");
  expect(snap.dualTape.machines[1].direction == -1, "dual local reverse B remains active");

  const int sourceId = addSource(engine, 200);
  int takeId = 0;
  expect(engine.createTake(2, 190, 100, sourceId, 0, 100, &takeId).ok(), "dual edit base take");
  TapeGrid grid;
  grid.bpm = 120.0;
  grid.mode = GridMode::Beat;
  expect(engine.setTapeGrid(0, grid).ok(), "dual edit grid");
  expect(engine.setActiveTrack(2).ok(), "dual edit active B track");
  expect(engine.seek(10).ok(), "dual edit global seek");
  expect(engine.seekMachine('B', 210).ok(), "dual edit seek B");
  expect(engine.seekMachine('A', 110).ok(), "dual edit seek A");
  expect(engine.jumpByGrid(1, GridMode::Beat).ok(), "dual edit jump by grid");
  snap = engine.snapshot();
  expect(engine.transport().playheadSample == 10, "dual edit leaves global playhead");
  expect(snap.dualTape.activeMachineId == 'A', "dual edit explicit machine seek remains visible");
  expect(snap.dualTape.machines[0].playheadSample == 110, "dual edit leaves A playhead");
  expect(snap.dualTape.machines[1].playheadSample == 250, "dual edit snaps active track machine playhead");

  expect(engine.selectTake(takeId).ok(), "dual edit select split take");
  int leftId = 0;
  int rightId = 0;
  expect(engine.splitSelectedAtPlayhead(&leftId, &rightId).ok(), "dual edit split at B playhead");
  snap = engine.snapshot();
  const useless_taper::TakeSnapshot* right = nullptr;
  for (const useless_taper::TakeSnapshot& take : snap.takes) {
    if (take.id == rightId) {
      right = &take;
      break;
    }
  }
  expect(right != nullptr && right->startSample == 250, "dual edit split uses active track machine playhead");

  expect(engine.selectTake(rightId).ok(), "dual edit select dropped take");
  expect(engine.liftSelectedTake().ok(), "dual edit lift");
  expect(engine.seek(5).ok(), "dual edit global phantom seek");
  expect(engine.seekMachine('A', 300).ok(), "dual edit visible A drop point");
  expect(engine.seekMachine('B', 300).ok(), "dual edit visible B drop point");
  int droppedId = 0;
  expect(engine.dropClipboardAtPlayhead(&droppedId).ok(), "dual edit drop at active machine playhead");
  snap = engine.snapshot();
  const useless_taper::TakeSnapshot* dropped = nullptr;
  for (const useless_taper::TakeSnapshot& take : snap.takes) {
    if (take.id == droppedId) {
      dropped = &take;
      break;
    }
  }
  expect(dropped != nullptr && dropped->track == 2 && dropped->startSample == 300, "dual edit drop uses active machine playhead");
  expect(snap.dualTape.machines[0].playheadSample == 300, "dual edit drop leaves A playhead");
  expect(snap.dualTape.machines[1].playheadSample == 340, "dual edit drop advances B playhead");
  expect(engine.transport().playheadSample == 5, "dual edit drop ignores global phantom");
}

void testDualTapeRecordingUsesMachineTransportAndLoop() {
  Engine engine(48000, 100);
  expect(engine.setDualMode(true).ok(), "dual record enable");
  expect(engine.seekMachine('A', 30).ok(), "dual record seek A");
  expect(engine.seekMachine('B', 60).ok(), "dual record seek B");
  float inputA[3] = {1.0f, 2.0f, 3.0f};
  int takeId = 0;
  expect(engine.startRecord(1, 0).ok(), "dual record start A ignores global sample");
  expect(engine.recordInputBlock({inputA, nullptr, 3}).ok(), "dual record input A");
  expect(engine.stopRecord(&takeId).ok(), "dual record stop A");
  auto snap = engine.snapshot();
  expect(snap.takes.size() == 1, "dual record A creates take");
  expect(snap.takes[0].track == 1, "dual record A track");
  expect(snap.takes[0].startSample == 30, "dual record A start");
  expect(snap.dualTape.machines[0].playheadSample == 33, "dual record advances A playhead");
  expect(snap.dualTape.machines[1].playheadSample == 60, "dual record leaves B playhead");
  auto renderedA = engine.renderTrack(1, 30, 3);
  expectNear(renderedA.left[0], 1.0f, "dual record A render 0");
  expectNear(renderedA.left[2], 3.0f, "dual record A render 2");

  expect(engine.setMachineLoop('B', 20, 24, true).ok(), "dual record loop B");
  expect(engine.seekMachine('B', 22).ok(), "dual record seek B loop");
  float inputB[4] = {4.0f, 5.0f, 6.0f, 7.0f};
  expect(engine.startRecord(3, 0).ok(), "dual record start B");
  expect(engine.recordInputBlock({inputB, nullptr, 4}).ok(), "dual record input B");
  expect(engine.stopRecord(&takeId).ok(), "dual record stop B");
  snap = engine.snapshot();
  expect(snap.dualTape.machines[1].playheadSample == 22, "dual record B wraps playhead");
  auto renderedB = engine.renderTrack(3, 20, 4);
  expectNear(renderedB.left[0], 6.0f, "dual record B loop render 20");
  expectNear(renderedB.left[1], 7.0f, "dual record B loop render 21");
  expectNear(renderedB.left[2], 4.0f, "dual record B loop render 22");
  expectNear(renderedB.left[3], 5.0f, "dual record B loop render 23");
}

void testDualTapeSyncResyncAndDrift() {
  Engine engine(48000, 100);
  expect(engine.setDualMode(true).ok(), "dual sync enable");
  expect(engine.seekMachine('A', 40).ok(), "dual sync seek A");
  expect(engine.seekMachine('B', 90).ok(), "dual sync seek B");
  expect(engine.syncMachine('B', 'A').ok(), "dual sync B to A");
  auto snap = engine.snapshot();
  expect(snap.dualTape.activeMachineId == 'B', "dual sync target becomes active");
  expect(snap.dualTape.machines[0].playheadSample == 40, "dual sync keeps source");
  expect(snap.dualTape.machines[1].playheadSample == 40, "dual sync aligns target");

  expect(engine.setMachinePlay('A', true).ok(), "dual resync play A");
  expect(engine.setMachinePlay('B', true).ok(), "dual resync play B");
  expect(engine.advanceDualTransport(5).ok(), "dual resync advance");
  expect(engine.seekMachine('A', 70).ok(), "dual resync move source");
  expect(engine.resyncMachine('B', 'A').ok(), "dual resync B to A");
  snap = engine.snapshot();
  expect(snap.dualTape.machines[0].playheadSample == 70, "dual resync source");
  expect(snap.dualTape.machines[1].playheadSample == 70, "dual resync target");

  expect(engine.setMachineDrift('B', 'A', 12).ok(), "dual drift set");
  snap = engine.snapshot();
  expect(snap.dualTape.driftEnabled, "dual drift enabled");
  expect(snap.dualTape.driftSourceMachineId == 'A', "dual drift source");
  expect(snap.dualTape.driftTargetMachineId == 'B', "dual drift target");
  expect(snap.dualTape.driftOffsetSamples == 12, "dual drift offset");
  expect(snap.dualTape.machines[1].playheadSample == 82, "dual drift moves target");

  const std::vector<uint8_t> bytes = engine.exportProjectBytes();
  Engine restored(48000, 100);
  expect(restored.restoreProjectBytes(bytes).ok(), "dual drift byte restore");
  snap = restored.snapshot();
  expect(snap.dualTape.driftEnabled, "dual drift restored enabled");
  expect(snap.dualTape.driftOffsetSamples == 12, "dual drift restored offset");
  expect(snap.dualTape.machines[1].playheadSample == 82, "dual drift restored target");

  expect(restored.clearMachineDrift().ok(), "dual drift clear");
  expect(!restored.snapshot().dualTape.driftEnabled, "dual drift cleared");

  Engine looped(48000, 100);
  expect(looped.setDualMode(true).ok(), "dual loop sync enable");
  expect(looped.setMachineLoop('B', 20, 30, true).ok(), "dual loop sync target loop");
  expect(looped.seekMachine('A', 77).ok(), "dual loop sync source");
  expect(looped.syncMachine('B', 'A').ok(), "dual loop sync");
  snap = looped.snapshot();
  expect(snap.dualTape.machines[1].playheadSample == 27, "dual loop sync wraps target into loop");
  expect(looped.setMachineDrift('B', 'A', 8).ok(), "dual loop drift");
  snap = looped.snapshot();
  expect(snap.dualTape.machines[1].playheadSample == 25, "dual loop drift wraps target into loop");
  expect(looped.setMachinePlay('A', true).ok(), "dual loop drift play A");
  expect(looped.setMachinePlay('B', true).ok(), "dual loop drift play B");
  expect(looped.advanceDualTransport(10).ok(), "dual loop drift advance independently");
  snap = looped.snapshot();
  expect(snap.dualTape.machines[0].playheadSample == 87, "dual loop drift source runs independently");
  expect(snap.dualTape.machines[1].playheadSample == 25, "dual loop drift target loops independently");

  Engine clamped(48000, 100);
  expect(clamped.setDualMode(true).ok(), "dual drift clamp enable");
  expect(clamped.seekMachine('A', 2).ok(), "dual drift clamp low source");
  expect(clamped.setMachineDrift('B', 'A', -10).ok(), "dual drift clamp low");
  snap = clamped.snapshot();
  expect(snap.dualTape.machines[0].playheadSample == 2, "dual drift keeps source at low edge");
  expect(snap.dualTape.machines[1].playheadSample == 0, "dual drift clamps target at low edge");
  expect(snap.dualTape.machines[1].startDelaySamples == 8, "dual drift stores delayed target start");
  expect(clamped.resyncMachine('B', 'A').ok(), "dual drift resync clears delay");
  snap = clamped.snapshot();
  expect(snap.dualTape.machines[1].startDelaySamples == 0, "dual resync clears target delay");
  expect(clamped.setMachineDrift('B', 'A', -10).ok(), "dual drift low after resync");
  expect(clamped.play().ok(), "dual drift global play");
  std::vector<float> left(9, -1.0f);
  std::vector<float> right(9, -1.0f);
  expect(clamped.processPlaybackBlock({left.data(), right.data(), 8}).ok(), "dual drift process consumes target start delay");
  snap = clamped.snapshot();
  expect(snap.dualTape.machines[0].playheadSample == 10, "dual drift source moves while target waits");
  expect(snap.dualTape.machines[1].playheadSample == 0, "dual drift target waits at tape start");
  expect(clamped.processPlaybackBlock({left.data(), right.data(), 1}).ok(), "dual drift process advances after delay");
  snap = clamped.snapshot();
  expect(snap.dualTape.machines[0].playheadSample == 11, "dual drift global play keeps shifted source");
  expect(snap.dualTape.machines[1].playheadSample == 1, "dual drift global play keeps shifted target");
  expect(clamped.seekMachine('A', 97).ok(), "dual drift clamp high source");
  expect(clamped.setMachineDrift('B', 'A', 10).ok(), "dual drift clamp high");
  snap = clamped.snapshot();
  expect(snap.dualTape.machines[0].playheadSample == 97, "dual drift keeps high-edge source");
  expect(snap.dualTape.machines[1].playheadSample == 99, "dual drift clamps target at high edge");
}

void testDualTapePhaseProcess() {
  auto engine = std::make_unique<Engine>(1000, 1000);
  expect(!engine->setPhaseEnabled(true).ok(), "phase rejects when dual mode is off");
  expect(engine->setDualMode(true).ok(), "phase enable dual");
  expect(engine->seekMachine('A', 100).ok(), "phase seek A");
  expect(engine->seekMachine('B', 100).ok(), "phase seek B");
  expect(engine->setPhaseProcess(true, 'A', 'B', 10, 100, 1, PhaseReturnMode::Off, 50).ok(), "phase configure");
  expect(engine->setMachinePlay('A', true).ok(), "phase play A");
  expect(engine->setMachinePlay('B', true).ok(), "phase play B");
  expect(engine->advanceDualTransport(150).ok(), "phase advance across cycle");
  auto snap = engine->snapshot();
  expect(snap.dualTape.phase.enabled, "phase snapshot enabled");
  expect(snap.dualTape.phase.elapsedSamples == 100, "phase elapsed clamps at cycle");
  expect(snap.dualTape.machines[0].playheadSample == 250, "phase A advances normally");
  expectNear(static_cast<float>(snap.dualTape.machines[1].playheadSample), 260.0f, "phase B slips then runs normal");

  auto returning = std::make_unique<Engine>(1000, 1000);
  expect(returning->setDualMode(true).ok(), "phase return dual");
  expect(returning->seekMachine('A', 100).ok(), "phase return seek A");
  expect(returning->seekMachine('B', 100).ok(), "phase return seek B");
  expect(returning->setPhaseProcess(true, 'A', 'B', 10, 100, 1, PhaseReturnMode::Cycle, 50).ok(), "phase return configure");
  expect(returning->setMachinePlay('A', true).ok(), "phase return play A");
  expect(returning->setMachinePlay('B', true).ok(), "phase return play B");
  expect(returning->advanceDualTransport(175).ok(), "phase return advance");
  snap = returning->snapshot();
  expect(snap.dualTape.machines[0].playheadSample == 275, "phase return A advances");
  expectNear(static_cast<float>(snap.dualTape.machines[1].playheadSample), 278.0f, "phase return cycles again");
  expect(!snap.dualTape.phase.returning, "phase return complete");
  expect(snap.dualTape.phase.elapsedSamples == 25, "phase return starts next cycle");

  auto resync = std::make_unique<Engine>(1000, 1000);
  expect(resync->setDualMode(true).ok(), "phase resync dual");
  expect(resync->seekMachine('A', 100).ok(), "phase resync seek A");
  expect(resync->seekMachine('B', 400).ok(), "phase resync seek B");
  expect(resync->setPhaseProcess(true, 'A', 'B', 10, 100, 1, PhaseReturnMode::Manual, 10).ok(), "phase resync configure");
  expect(resync->phaseReset().ok(), "phase reset");
  expect(resync->snapshot().dualTape.machines[1].playheadSample == 100, "phase reset aligns target");
  expect(resync->setMachinePlay('A', true).ok(), "phase resync play A");
  expect(resync->setMachinePlay('B', true).ok(), "phase resync play B");
  expect(resync->advanceDualTransport(50).ok(), "phase resync advance");
  expect(resync->phaseResync().ok(), "phase manual resync");
  expect(resync->advanceDualTransport(10).ok(), "phase manual return");
  snap = resync->snapshot();
  expect(snap.dualTape.machines[0].playheadSample == 160, "phase resync A position");
  expectNear(static_cast<float>(snap.dualTape.machines[1].playheadSample), 160.0f, "phase resync target returns");

  const auto bytes = resync->exportProjectBytes();
  auto restored = std::make_unique<Engine>(1000, 1000);
  expect(restored->restoreProjectBytes(bytes).ok(), "phase restore bytes");
  snap = restored->snapshot();
  expect(snap.dualTape.phase.enabled, "phase restored enabled");
  expect(snap.dualTape.phase.referenceMachineId == 'A', "phase restored reference");
  expect(snap.dualTape.phase.targetMachineId == 'B', "phase restored target");
  expect(snap.dualTape.phase.amountSamples == 10, "phase restored amount");
  expect(snap.dualTape.phase.cycleSamples == 100, "phase restored cycle");

  auto looped = std::make_unique<Engine>(1000, 1000);
  expect(looped->setDualMode(true).ok(), "phase loop dual");
  expect(looped->seekMachine('A', 100).ok(), "phase loop seek A");
  expect(looped->setMachineLoop('B', 100, 120, true).ok(), "phase loop B");
  expect(looped->seekMachine('B', 100).ok(), "phase loop seek B");
  expect(looped->setPhaseProcess(true, 'A', 'B', 5, 50, 1, PhaseReturnMode::Off, 10).ok(), "phase loop configure");
  expect(looped->setMachinePlay('A', true).ok(), "phase loop play A");
  expect(looped->setMachinePlay('B', true).ok(), "phase loop play B");
  expect(looped->advanceDualTransport(50).ok(), "phase loop advance");
  snap = looped->snapshot();
  expect(snap.dualTape.machines[0].playheadSample == 150, "phase loop A advances");
  expect(snap.dualTape.machines[1].playheadSample == 115, "phase loop wraps B");
}

void testDualTapePhasePrint() {
  Engine engine(1000, 100);
  const int sourceA = addSource(engine, 20);
  const int oldB = addConstantSource(engine, 8, 9.0f, 9.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 20, sourceA, 0, 20, &takeId).ok(), "phase print A source take");
  expect(engine.createTake(2, 0, 8, oldB, 0, 8, &takeId).ok(), "phase print B old take");
  expect(engine.setDualMode(true).ok(), "phase print enable dual");
  expect(engine.seekMachine('A', 0).ok(), "phase print seek A");
  expect(engine.seekMachine('B', 2).ok(), "phase print seek B");
  int printedId = 0;
  expect(engine
             .phasePrint('A',
                         'B',
                         2,
                         2,
                         0,
                         4,
                         PhaseWaveform::Triangle,
                         0.0,
                         2.0,
                         4,
                         1.0,
                         PhasePrintTarget::ReadOffset,
                         &printedId)
             .ok(),
         "phase print A to B");
  auto rendered = engine.renderTrack(2, 0, 8);
  const std::vector<float> expected{9.0f, 9.0f, 0.0f, 2.0f, 4.0f, 4.0f, 9.0f, 9.0f};
  for (size_t i = 0; i < expected.size(); ++i) {
    expectNear(rendered.left[i], expected[i], "phase print A to B rendered left");
  }
  expect(engine.snapshot().dualTape.machines[1].playheadSample == 6, "phase print advances destination machine");

  Engine inverse(1000, 100);
  const int sourceB = addSource(inverse, 20, 100.0f);
  const int oldA = addConstantSource(inverse, 6, -1.0f, -1.0f);
  expect(inverse.createTake(2, 0, 20, sourceB, 0, 20, &takeId).ok(), "phase print B source take");
  expect(inverse.createTake(0, 0, 6, oldA, 0, 6, &takeId).ok(), "phase print A old take");
  expect(inverse.setDualMode(true).ok(), "phase print inverse enable dual");
  expect(inverse.seekMachine('B', 0).ok(), "phase print seek B");
  expect(inverse.seekMachine('A', 1).ok(), "phase print seek A");
  expect(inverse
             .phasePrint('B',
                         'A',
                         0,
                         1,
                         0,
                         4,
                         PhaseWaveform::RampUp,
                         0.0,
                         3.0,
                         4,
                         1.0,
                         PhasePrintTarget::ReadOffset,
                         &printedId)
             .ok(),
         "phase print B to A");
  rendered = inverse.renderTrack(0, 0, 6);
  const std::vector<float> inverseExpected{-1.0f, 100.0f, 101.75f, 103.5f, 105.25f, -1.0f};
  for (size_t i = 0; i < inverseExpected.size(); ++i) {
    expectNear(rendered.left[i], inverseExpected[i], "phase print B to A rendered left");
  }
  expect(inverse.snapshot().dualTape.machines[0].playheadSample == 5, "phase print inverse advances destination");
  expect(inverse.undo().ok(), "phase print undo");
  rendered = inverse.renderTrack(0, 0, 6);
  for (float value : rendered.left) {
    expectNear(value, -1.0f, "phase print undo restores destination");
  }
  expect(inverse.snapshot().dualTape.machines[0].playheadSample == 1, "phase print undo restores destination machine");
  expect(inverse.redo().ok(), "phase print redo");
  rendered = inverse.renderTrack(0, 0, 6);
  for (size_t i = 0; i < inverseExpected.size(); ++i) {
    expectNear(rendered.left[i], inverseExpected[i], "phase print redo restores destination audio");
  }
  expect(inverse.snapshot().dualTape.machines[0].playheadSample == 5, "phase print redo restores destination machine");
  expect(inverse.setMachinePlay('A', true).ok(), "phase print restored machine can play");
  expect(inverse.advanceDualTransport(1).ok(), "phase print restored machine advances");
  expect(inverse.snapshot().dualTape.machines[0].playheadSample == 6,
         "phase print redo restores fractional playback position");

  auto speedTarget = std::make_unique<Engine>(1000, 100);
  const int speedSource = addSource(*speedTarget, 20);
  expect(speedTarget->createTake(0, 0, 20, speedSource, 0, 20, &takeId).ok(), "phase print read speed source take");
  expect(speedTarget->setDualMode(true).ok(), "phase print read speed enable dual");
  expect(speedTarget->seekMachine('A', 0).ok(), "phase print read speed seek A");
  expect(speedTarget->seekMachine('B', 0).ok(), "phase print read speed seek B");
  expect(speedTarget
             ->phasePrint('A',
                          'B',
                          2,
                          0,
                          0,
                          4,
                          PhaseWaveform::Triangle,
                          0.75,
                          1.25,
                          4,
                          1.0,
                          PhasePrintTarget::ReadSpeed,
                          &printedId)
             .ok(),
         "phase print read speed target");
  rendered = speedTarget->renderTrack(2, 0, 4);
  const std::vector<float> speedExpected{0.0f, 0.75f, 1.75f, 3.0f};
  for (size_t i = 0; i < speedExpected.size(); ++i) {
    expectNear(rendered.left[i], speedExpected[i], "phase print read speed rendered left");
  }
  expect(speedTarget
             ->beginPhasePrintPreview('A',
                                      'B',
                                      2,
                                      0,
                                      0,
                                      PhaseWaveform::Triangle,
                                      0.75,
                                      1.25,
                                      4,
                                      1.0,
                                      PhasePrintTarget::ReadSpeed)
             .ok(),
         "phase print preview begin");
  auto preview = speedTarget->uiSnapshot().phasePrintPreview;
  expect(preview.active, "phase print preview active");
  expectNear(static_cast<float>(preview.readSample), 0.0f, "phase print preview initial read");
  expectNear(static_cast<float>(preview.writeSample), 0.0f, "phase print preview initial write");
  expect(speedTarget->advancePhasePrintPreview(4).ok(), "phase print preview advance");
  preview = speedTarget->uiSnapshot().phasePrintPreview;
  expect(preview.elapsedSamples == 4, "phase print preview elapsed");
  expectNear(static_cast<float>(preview.readSample), 4.0f, "phase print preview read speed head");
  expectNear(static_cast<float>(preview.writeSample), 4.0f, "phase print preview write head");
  expect(speedTarget->updatePhasePrintPreview(PhaseWaveform::RampUp, 1.0, 2.0, 4, 1.0, PhasePrintTarget::ReadSpeed).ok(),
         "phase print preview update");
  preview = speedTarget->uiSnapshot().phasePrintPreview;
  expect(preview.waveform == PhaseWaveform::RampUp, "phase print preview waveform update");
  expect(speedTarget->clearPhasePrintPreview().ok(), "phase print preview clear");
  expect(!speedTarget->uiSnapshot().phasePrintPreview.active, "phase print preview cleared");
}

void testLivePhaseNormalTransportAndDualIsolation() {
  Engine freeRate(10, 100);
  expect(freeRate
             .setLivePhase(true,
                           LivePhaseAssignment::Normal,
                           LivePhaseTarget::ReadSpeed,
                           PhaseWaveform::Sine,
                           1.0,
                           1.0,
                           1,
                           useless_taper::LivePhaseState::SyncMode::Free,
                           4.0,
                           1.0)
             .ok(),
         "live phase free rate configure");
  expect(freeRate.snapshot().phase.cycleSamples == 25, "live phase free rate is cycles across tape");

  Engine normal(48000, 100);
  expect(normal.seek(10).ok(), "live phase normal seek");
  expect(normal.setLivePhase(true,
                             LivePhaseAssignment::Normal,
                             LivePhaseTarget::ReadSpeed,
                             PhaseWaveform::Square,
                             2.0,
                             2.0,
                             8,
                             useless_taper::LivePhaseState::SyncMode::Free,
                             0.125,
                             1.0)
             .ok(),
         "live phase normal configure");
  expect(normal.advanceTransport(5).ok(), "live phase normal advance");
  expect(normal.transport().playheadSample == 20, "live phase normal doubles playhead advance");
  expect(normal.setLivePhaseEnabled(false).ok(), "live phase disable");
  expect(normal.advanceTransport(5).ok(), "live phase disabled advance");
  expect(normal.transport().playheadSample == 25, "live phase disabled preserves playhead continuity");

  Engine dual(48000, 100);
  expect(dual.setDualMode(true).ok(), "live phase dual mode");
  expect(dual.seekMachine('A', 10).ok(), "live phase A seek");
  expect(dual.seekMachine('B', 10).ok(), "live phase B seek");
  expect(dual.setMachinePlay('A', true).ok(), "live phase play A");
  expect(dual.setMachinePlay('B', true).ok(), "live phase play B");
  expect(dual.setLivePhase(true,
                           LivePhaseAssignment::MachineA,
                           LivePhaseTarget::ReadSpeed,
                           PhaseWaveform::Square,
                           2.0,
                           2.0,
                           8,
                           useless_taper::LivePhaseState::SyncMode::Free,
                             0.125,
                             1.0)
             .ok(),
         "live phase A configure");
  expect(dual.advanceMachineTransport('A', 5).ok(), "live phase advance A");
  expect(dual.advanceMachineTransport('B', 5).ok(), "live phase advance B");
  auto snap = dual.snapshot();
  expect(snap.dualTape.machines[0].playheadSample == 20, "live phase affects A");
  expect(snap.dualTape.machines[1].playheadSample == 15, "live phase does not affect B");

  expect(dual.setLivePhase(true,
                           LivePhaseAssignment::Normal,
                           LivePhaseTarget::Drift,
                           PhaseWaveform::Square,
                           1.0,
                           1.0,
                           8,
                           useless_taper::LivePhaseState::SyncMode::Free,
                             10.0,
                             1.0)
             .ok(),
         "live phase drift coerces out of normal");
  expect(dual.snapshot().phase.target == LivePhaseTarget::ReadSpeed, "live phase normal target is speed only");
}

void testLivePhaseResampleCaptureAndProjectRoundTrip() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 24);
  int takeId = 0;
  expect(engine.createTake(0, 0, 24, sourceId, 0, 24, &takeId).ok(), "live phase resample source");
  expect(engine.setLivePhase(true,
                             LivePhaseAssignment::Normal,
                             LivePhaseTarget::ReadSpeed,
                             PhaseWaveform::Square,
                             2.0,
                             2.0,
                             8,
                             useless_taper::LivePhaseState::SyncMode::Free,
                             0.125,
                             1.0)
             .ok(),
         "live phase resample configure");
  expect(engine.beginResample(1).ok(), "live phase begin resample");
  expect(engine.toggleResampleSourceTrack(0).ok(), "live phase resample source track");
  expect(engine.setResampleReadHead(0.0).ok(), "live phase resample read head");
  expect(engine.advanceResample(4).ok(), "live phase advance resample");
  auto snap = engine.snapshot();
  expect(snap.resample.writeSample == 4.0, "live phase resample stable write head");
  expect(snap.resample.readSample == 8.0, "live phase resample modulated read head");
  expect(snap.resample.phaseAssigned, "live phase resample marks phase assignment");
  int resampledId = 0;
  expect(engine.commitResample(&resampledId).ok(), "live phase commit resample");
  const auto rendered = engine.renderTrack(1, 0, 4);
  expectNear(rendered.left[0], 0.0f, "live phase resample first sample");
  expectNear(rendered.left[1], 2.0f, "live phase resample second sample");
  expectNear(rendered.left[2], 4.0f, "live phase resample third sample");
  expectNear(rendered.left[3], 6.0f, "live phase resample fourth sample");

  const auto bytes = engine.exportProjectBytes();
  Engine restored;
  expect(restored.restoreProjectBytes(bytes).ok(), "live phase project restore");
  const auto restoredPhase = restored.snapshot().phase;
  expect(restoredPhase.enabled, "live phase restore enabled");
  expect(restoredPhase.assignment == LivePhaseAssignment::Normal, "live phase restore assignment");
  expect(restoredPhase.target == LivePhaseTarget::ReadSpeed, "live phase restore target");
  expect(restoredPhase.valueA == 2.0 && restoredPhase.valueB == 2.0, "live phase restore values");
}

void testAnalogTapeModulesSnapshotAndProjectRoundTrip() {
  Engine engine(48000, 128);
  expect(!engine.snapshot().analogTape.modules.color, "analog defaults color off");
  expect(!engine.snapshot().analogTape.modules.transportPhysics, "analog defaults transport off");
  expect(!engine.snapshot().analogTape.modules.wowFlutter, "analog defaults wow off");
  expect(!engine.snapshot().analogTape.modules.generationLoss, "analog defaults generation off");
  expect(!engine.snapshot().analogTape.modules.noiseWear, "analog defaults noise off");

  expect(engine.setAnalogTapeModule(AnalogTapeModule::Color, true).ok(), "analog color on");
  expect(engine.setAnalogTapeModule(AnalogTapeModule::TransportPhysics, true).ok(), "analog transport on");
  expect(engine.setAnalogTapeModule(AnalogTapeModule::WowFlutter, true).ok(), "analog wow on");
  expect(engine.setAnalogTapeModule(AnalogTapeModule::GenerationLoss, true).ok(), "analog generation on");
  expect(engine.setAnalogTapeModule(AnalogTapeModule::NoiseWear, true).ok(), "analog noise on");
  auto snap = engine.uiSnapshot();
  expect(snap.analogTape.modules.color, "analog ui color on");
  expect(snap.analogTape.modules.transportPhysics, "analog ui transport on");
  expect(snap.analogTape.modules.wowFlutter, "analog ui wow on");
  expect(snap.analogTape.modules.generationLoss, "analog ui generation on");
  expect(snap.analogTape.modules.noiseWear, "analog ui noise on");

  const auto bytes = engine.exportProjectBytes();
  Engine restored;
  expect(restored.restoreProjectBytes(bytes).ok(), "analog restore bytes");
  snap = restored.uiSnapshot();
  expect(snap.analogTape.modules.color, "analog restored color");
  expect(snap.analogTape.modules.transportPhysics, "analog restored transport");
  expect(snap.analogTape.modules.wowFlutter, "analog restored wow");
  expect(snap.analogTape.modules.generationLoss, "analog restored generation");
  expect(snap.analogTape.modules.noiseWear, "analog restored noise");
}

void testSourceAnalogMetadataProjectRoundTrip() {
  Engine engine(48000, 128);
  const int sourceId = addSource(engine, 16, 4.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 16, sourceId, 0, 16, &takeId).ok(), "source analog take");
  ProjectData project = engine.exportProject();
  expect(project.sources.size() == 1, "source analog exported source");
  expect(project.sources[0].analog.generation == 0, "source analog default generation");
  expect(project.sources[0].analog.seed != 0, "source analog default seed");
  expect(project.sources[0].analog.analogFlags == 0, "source analog default flags");
  expect(project.sources[0].analog.recordedTapeSpeedIps == 15.0, "source analog default speed");

  project.sources[0].analog.generation = 3;
  project.sources[0].analog.seed = 12345;
  project.sources[0].analog.analogFlags = useless_taper::kSourcePrintedColor | useless_taper::kSourcePrintedGenerationLoss;
  project.sources[0].analog.recordedTapeSpeedIps = 7.5;
  Engine restored;
  expect(restored.restoreProject(project).ok(), "source analog restore project");
  const ProjectData restoredProject = restored.exportProject();
  expect(restoredProject.sources.size() == 1, "source analog restored source count");
  expect(restoredProject.sources[0].analog.generation == 3, "source analog restored generation");
  expect(restoredProject.sources[0].analog.seed == 12345, "source analog restored seed");
  expect((restoredProject.sources[0].analog.analogFlags & useless_taper::kSourcePrintedColor) != 0,
         "source analog restored color flag");
  expect((restoredProject.sources[0].analog.analogFlags & useless_taper::kSourcePrintedGenerationLoss) != 0,
         "source analog restored generation flag");
  expect(restoredProject.sources[0].analog.recordedTapeSpeedIps == 7.5, "source analog restored speed");

  const auto bytes = restored.exportProjectBytes();
  Engine restoredBytes;
  expect(restoredBytes.restoreProjectBytes(bytes).ok(), "source analog restore bytes");
  const ProjectData bytesProject = restoredBytes.exportProject();
  expect(bytesProject.sources[0].analog.generation == 3, "source analog bytes generation");
  expect(bytesProject.sources[0].analog.seed == 12345, "source analog bytes seed");
  expect(bytesProject.sources[0].analog.recordedTapeSpeedIps == 7.5, "source analog bytes speed");

  ProjectData invalid = project;
  invalid.sources[0].analog.generation = -1;
  expect(engine.restoreProject(invalid).code == ErrorCode::InvalidArgument, "source analog rejects negative generation");
  invalid = project;
  invalid.sources[0].analog.analogFlags = 0x80000000u;
  expect(engine.restoreProject(invalid).code == ErrorCode::InvalidArgument, "source analog rejects unknown flag");
}

void testSourceAnalogMetadataSeedAndLineagePolicy() {
  Engine first(48000, 128);
  Engine second(48000, 128);
  const int firstSource = addSource(first, 16, 1.0f);
  const int secondSource = addSource(second, 16, 1.0f);
  expect(firstSource == secondSource, "source analog deterministic setup id");
  ProjectData firstProject = first.exportProject();
  ProjectData secondProject = second.exportProject();
  expect(firstProject.sources.size() == 1, "source analog first source count");
  expect(secondProject.sources.size() == 1, "source analog second source count");
  expect(firstProject.sources[0].analog.seed != 0, "source analog seed is nonzero");
  expect(firstProject.sources[0].analog.seed == secondProject.sources[0].analog.seed,
         "source analog seed deterministic across equal external sources");

  int takeId = 0;
  expect(first.createTake(0, 0, 16, firstSource, 0, 16, &takeId).ok(), "source analog lineage base take");
  ProjectData lineageProject = first.exportProject();
  lineageProject.sources[0].analog.generation = 2;
  lineageProject.sources[0].analog.analogFlags = useless_taper::kSourcePrintedColor;
  Engine lineage;
  expect(lineage.restoreProject(lineageProject).ok(), "source analog lineage restore");
  int bouncedId = 0;
  expect(lineage.bounceToTrack(1, static_cast<uint8_t>(1u << 0), 0, 8, &bouncedId).ok(),
         "source analog lineage bounce");
  const ProjectData bouncedProject = lineage.exportProject();
  expect(bouncedProject.sources.size() == 2, "source analog lineage source count");
  const auto& bouncedSource = bouncedProject.sources[1];
  expect(bouncedSource.analog.generation == 2, "source analog lineage generation preserved");
  expect((bouncedSource.analog.analogFlags & useless_taper::kSourcePrintedColor) != 0,
         "source analog lineage flags preserved");
  expect((bouncedSource.analog.analogFlags & useless_taper::kSourcePrintedGenerationLoss) == 0,
         "source analog lineage does not invent printed generation flag before dsp");
  expect(bouncedSource.analog.seed != 0, "source analog bounce seed is nonzero");
}

void testAnalogTapeModulesDoNotChangeCleanAudioYet() {
  Engine clean(48000, 128);
  Engine analog(48000, 128);
  const int cleanSource = addSource(clean, 32, 1.0f);
  const int analogSource = addSource(analog, 32, 1.0f);
  int takeId = 0;
  expect(clean.createTake(0, 0, 32, cleanSource, 0, 32, &takeId).ok(), "analog clean take");
  expect(analog.createTake(0, 0, 32, analogSource, 0, 32, &takeId).ok(), "analog enabled take");
  AnalogTapeModules modules;
  modules.color = true;
  modules.transportPhysics = true;
  modules.wowFlutter = true;
  modules.generationLoss = true;
  modules.noiseWear = true;
  expect(analog.setAnalogTapeModules(modules).ok(), "analog all modules on no dsp");
  expectBuffersNear(analog.renderMix(0, 32), clean.renderMix(0, 32), "analog state does not change render before dsp");
}

void testTapePathContextHeadPositionIsNeutralBeforeDsp() {
  Engine engine(48000, 128);

  TapePathContext monitor;
  monitor.kind = TapePathKind::Monitor;
  monitor.captureTransport = true;
  monitor.seed = 42;
  const TapeHeadPosition monitorHead = engine.computeTapeHeadPosition(12.25, monitor, 0.5);
  expectNear(static_cast<float>(monitorHead.nominalPosition), 12.25f, "tape path monitor nominal");
  expectNear(static_cast<float>(monitorHead.physicalPosition), 12.25f, "tape path monitor physical is neutral");
  expectNear(static_cast<float>(monitorHead.speed), 0.5f, "tape path monitor speed");
  expectNear(static_cast<float>(monitorHead.transportOffset), 0.0f, "tape path monitor offset is neutral");

  TapePathContext print;
  print.kind = TapePathKind::Resample;
  print.commitColor = true;
  print.commitNoiseWear = true;
  print.commitGenerationLoss = true;
  print.generation = 2;
  print.seed = 99;
  print.targetTrack = 1;
  const TapeHeadPosition printHead = engine.computeTapeHeadPosition(88.75, print, 2.0);
  expectNear(static_cast<float>(printHead.physicalPosition), 88.75f, "tape path print physical is neutral");
  expectNear(static_cast<float>(printHead.speed), 2.0f, "tape path print speed");
}

void testAnalogTransportMotorModule() {
  useless_taper::analog::TransportMotor motor;
  motor.setRuntime(false, false, 0.0);
  motor.setMotorEnabled(true);
  const double startup = motor.advance(10, 1000, true, 2.0);
  expect(startup > 0.0 && startup < 2.0, "transport motor module ramps startup");
  expect(motor.motionActive(), "transport motor module startup activates motion");

  const double beforeRundown = std::abs(motor.physicalSpeed());
  motor.setMotorEnabled(false);
  static_cast<void>(motor.advance(40, 1000, true, 0.0));
  expect(std::abs(motor.physicalSpeed()) < beforeRundown, "transport motor module runs down");

  motor.setRuntime(true, true, 1.0);
  static_cast<void>(motor.advance(20, 1000, true, -1.0));
  expect(motor.physicalSpeed() > 0.0, "transport motor module reverse brakes before crossing zero");
  static_cast<void>(motor.advance(900, 1000, true, -1.0));
  expect(motor.physicalSpeed() < 0.0, "transport motor module reverse crosses zero");

  motor.stopImmediately();
  expect(!motor.motionActive() && !motor.motorEnabled(), "transport motor module immediate stop clears runtime");
  expectNear(static_cast<float>(motor.physicalSpeed()), 0.0f, "transport motor module immediate stop clears speed");
}

void testAnalogTransportPhysicsSlewsSpeed() {
  Engine engine(1000, 10000);
  expect(engine.setAnalogTapeModule(AnalogTapeModule::TransportPhysics, true).ok(), "transport physics on");
  expectNear(static_cast<float>(engine.transport().actualSpeed), 0.0f, "transport physics stopped speed");
  expect(engine.setTransportSpeed(2.0).ok(), "transport physics stores stopped varispeed");
  expectNear(static_cast<float>(engine.transport().desiredSpeed), 2.0f, "transport physics stopped varispeed setpoint");
  expectNear(static_cast<float>(engine.transport().targetSpeed), 0.0f, "transport physics stopped motor target");
  expectNear(static_cast<float>(engine.transport().actualSpeed), 0.0f, "transport physics stopped tape remains still");
  expect(!engine.transport().motionActive, "transport physics stopped tape has no motion");
  expect(engine.play().ok(), "transport physics play");
  expect(engine.advanceTransport(10).ok(), "transport physics start advance");
  expect(engine.transport().actualSpeed > 0.0, "transport physics ramps above zero");
  expect(engine.transport().actualSpeed < 2.0, "transport physics does not jump to target");
  const int64_t afterStart = engine.transport().playheadSample;
  expect(afterStart > 0 && afterStart < 20, "transport physics start moves by ramped average");

  expect(engine.setTransportSpeed(3.0).ok(), "transport physics varispeed target");
  const double beforeVarispeed = engine.transport().actualSpeed;
  expectNear(static_cast<float>(engine.transport().actualSpeed), static_cast<float>(beforeVarispeed),
             "transport physics varispeed does not jump");
  expect(engine.advanceTransport(20).ok(), "transport physics varispeed advance");
  expect(engine.transport().actualSpeed > beforeVarispeed, "transport physics varispeed slews upward");
  expect(engine.transport().actualSpeed < 3.0, "transport physics varispeed still below target");

  expect(engine.stop().ok(), "transport physics stop begins decay");
  expect(!engine.transport().isPlaying, "transport physics stop clears play latch immediately");
  expect(!engine.transport().motorEnabled, "transport physics stop disables motor immediately");
  expect(engine.transport().motionActive, "transport physics stop keeps tape rolling while decelerating");
  const double beforeStopAdvance = engine.transport().actualSpeed;
  expect(engine.advanceTransport(40).ok(), "transport physics stop decay advance");
  expect(engine.transport().actualSpeed < beforeStopAdvance, "transport physics stop decays");
  expect(engine.applyControlCommand({ControlCommandType::PlayStop}).ok(), "transport physics second stop rewinds rundown");
  expect(!engine.transport().motionActive, "transport physics second stop clears tape motion");
  expectNear(static_cast<float>(engine.transport().actualSpeed), 0.0f, "transport physics second stop speed");
  expect(engine.transport().playheadSample == 0, "transport physics second stop rewinds to zero");
}

void testAnalogTransportPhysicsReverseCrossesZero() {
  Engine engine(1000, 10000);
  expect(engine.seek(1000).ok(), "transport physics reverse seek");
  expect(engine.setAnalogTapeModule(AnalogTapeModule::TransportPhysics, true).ok(), "transport physics reverse on");
  expect(engine.play().ok(), "transport physics reverse play");
  expect(engine.advanceTransport(600).ok(), "transport physics reverse reaches forward speed");
  const int64_t beforeReverse = engine.transport().playheadSample;
  expect(engine.setTransportDirection(-1).ok(), "transport physics reverse direction");
  expect(engine.advanceTransport(20).ok(), "transport physics reverse brake first");
  const int64_t duringBrake = engine.transport().playheadSample;
  expect(duringBrake >= beforeReverse, "transport physics reverse keeps old direction while braking");
  expect(engine.advanceTransport(900).ok(), "transport physics reverse crosses zero");
  expect(engine.transport().playheadSample < duringBrake, "transport physics reverse eventually moves backward");
}

void testAnalogTransportPhysicsBypassesDuringRecordAndResample() {
  Engine engine(1000, 10000);
  expect(engine.setAnalogTapeModule(AnalogTapeModule::TransportPhysics, true).ok(), "record physics on");
  expect(engine.startRecord(0, 100).ok(), "record physics start");
  expectNear(static_cast<float>(engine.transport().actualSpeed), 1.0f, "record physics bypass snaps speed");

  std::array<float, 16> input{};
  input.fill(1.0f);
  expect(engine.recordInputBlock({input.data(), input.data(), static_cast<int64_t>(input.size())}).ok(),
         "record physics input block");
  int takeId = 0;
  expect(engine.stopRecord(&takeId).ok(), "record physics stop");
  expect(takeId > 0, "record physics captures without preroll");
  expectNear(static_cast<float>(engine.transport().actualSpeed), 0.0f, "record physics restores stopped physics");

  expect(engine.beginResample(1).ok(), "resample physics start");
  expectNear(static_cast<float>(engine.transport().actualSpeed), 1.0f, "resample physics bypass snaps speed");
  expect(engine.cancelResample().ok(), "resample physics cancel");
  expectNear(static_cast<float>(engine.transport().actualSpeed), 0.0f, "resample physics cancel restores physics");
}

void testAnalogTransportPhysicsDrivesDualMachineMotors() {
  Engine enabledWhileStopped(1000, 10000);
  expect(enabledWhileStopped.setTransportSpeed(2.0).ok(), "dual physics stopped varispeed target");
  expect(enabledWhileStopped.setAnalogTapeModule(AnalogTapeModule::TransportPhysics, true).ok(),
         "dual physics enable while normal stopped");
  expect(enabledWhileStopped.setDualMode(true).ok(), "dual physics enter dual while stopped");
  expectNear(static_cast<float>(enabledWhileStopped.dualTape().machines[0].speed), 2.0f,
             "dual physics A inherits desired varispeed instead of stopped actual speed");
  expectNear(static_cast<float>(enabledWhileStopped.dualTape().machines[1].speed), 2.0f,
             "dual physics B inherits desired varispeed instead of stopped actual speed");
  expect(enabledWhileStopped.play().ok(), "dual physics play after entering while stopped");
  std::array<float, 64> enabledLeft{};
  std::array<float, 64> enabledRight{};
  expect(enabledWhileStopped.processPlaybackBlock(
             {enabledLeft.data(), enabledRight.data(), static_cast<int64_t>(enabledLeft.size())})
             .ok(),
         "dual physics playback after entering while stopped");
  expect(enabledWhileStopped.dualTape().machines[0].playheadSample > 0,
         "dual physics A moves after entering while stopped");
  expect(enabledWhileStopped.dualTape().machines[1].playheadSample > 0,
         "dual physics B moves after entering while stopped");

  Engine engine(1000, 10000);
  expect(engine.seekMachine('A', 100).ok(), "dual physics seek A");
  expect(engine.seekMachine('B', 200).ok(), "dual physics seek B");
  expect(engine.setDualMode(true).ok(), "dual physics enable dual");
  expect(engine.setAnalogTapeModule(AnalogTapeModule::TransportPhysics, true).ok(), "dual physics on");
  expect(engine.play().ok(), "dual physics play");

  std::array<float, 64> left{};
  std::array<float, 64> right{};
  expect(engine.processPlaybackBlock({left.data(), right.data(), static_cast<int64_t>(left.size())}).ok(),
         "dual physics startup block");
  auto snap = engine.snapshot();
  expect(snap.dualTape.machines[0].playheadSample > 100 && snap.dualTape.machines[0].playheadSample < 164,
         "dual physics A ramps instead of jumping");
  expect(snap.dualTape.machines[1].playheadSample > 200 && snap.dualTape.machines[1].playheadSample < 264,
         "dual physics B ramps instead of jumping");

  expect(engine.stop().ok(), "dual physics first stop begins rundown");
  expect(!engine.dualTape().machines[0].isPlaying && !engine.dualTape().machines[1].isPlaying,
         "dual physics first stop clears play latches");
  expect(engine.dualTransportMotionActive(), "dual physics first stop keeps physical motion");
  const int64_t beforeRundown = engine.dualTape().machines[0].playheadSample;
  expect(engine.processPlaybackBlock({left.data(), right.data(), static_cast<int64_t>(left.size())}).ok(),
         "dual physics rundown block");
  expect(engine.dualTape().machines[0].playheadSample > beforeRundown, "dual physics rundown remains audible and advances");

  expect(engine.stop().ok(), "dual physics second stop rewinds rundown");
  expect(!engine.dualTransportMotionActive(), "dual physics second stop clears physical motion");
  expect(engine.dualTape().machines[0].playheadSample == 0 && engine.dualTape().machines[1].playheadSample == 0,
         "dual physics second stop rewinds both machines");

  Engine bypassed(1000, 10000);
  expect(bypassed.seekMachine('A', 100).ok(), "dual resample physics seek A");
  expect(bypassed.seekMachine('B', 200).ok(), "dual resample physics seek B");
  expect(bypassed.setDualMode(true).ok(), "dual resample physics enable dual");
  expect(bypassed.setAnalogTapeModule(AnalogTapeModule::TransportPhysics, true).ok(), "dual resample physics on");
  expect(bypassed.play().ok(), "dual resample physics play");
  expect(bypassed.beginResample(1).ok(), "dual resample physics begin");
  std::array<float, 4> bypassLeft{};
  std::array<float, 4> bypassRight{};
  expect(bypassed.processPlaybackBlock({bypassLeft.data(), bypassRight.data(), static_cast<int64_t>(bypassLeft.size())}).ok(),
         "dual resample physics bypass block");
  expect(bypassed.dualTape().machines[0].playheadSample == 104 && bypassed.dualTape().machines[1].playheadSample == 204,
         "dual resample physics bypass uses instant digital transport");
  expect(bypassed.cancelResample().ok(), "dual resample physics cancel");

  Engine reversing(1000, 10000);
  expect(reversing.seekMachine('A', 1000).ok(), "dual reverse physics seek A");
  expect(reversing.seekMachine('B', 2000).ok(), "dual reverse physics seek B");
  expect(reversing.setDualMode(true).ok(), "dual reverse physics enable dual");
  expect(reversing.setAnalogTapeModule(AnalogTapeModule::TransportPhysics, true).ok(), "dual reverse physics on");
  expect(reversing.play().ok(), "dual reverse physics play");
  std::array<float, 600> reverseLeft{};
  std::array<float, 600> reverseRight{};
  expect(reversing.processPlaybackBlock({reverseLeft.data(), reverseRight.data(), static_cast<int64_t>(reverseLeft.size())}).ok(),
         "dual reverse physics reaches forward speed");
  const int64_t beforeReverse = reversing.dualTape().machines[0].playheadSample;
  expect(reversing.setMachineDirection('A', -1).ok(), "dual reverse physics local direction");
  std::array<float, 20> brakeLeft{};
  std::array<float, 20> brakeRight{};
  expect(reversing.processPlaybackBlock({brakeLeft.data(), brakeRight.data(), static_cast<int64_t>(brakeLeft.size())}).ok(),
         "dual reverse physics brake block");
  const int64_t duringBrake = reversing.dualTape().machines[0].playheadSample;
  expect(duringBrake >= beforeReverse, "dual reverse physics keeps old direction while braking");
  std::array<float, 900> reverseCrossLeft{};
  std::array<float, 900> reverseCrossRight{};
  expect(reversing.processPlaybackBlock(
             {reverseCrossLeft.data(), reverseCrossRight.data(), static_cast<int64_t>(reverseCrossLeft.size())})
             .ok(),
         "dual reverse physics crosses zero");
  expect(reversing.dualTape().machines[0].playheadSample < duringBrake,
         "dual reverse physics eventually moves backward");
}

void testEngineControllerAnalogTapeCommands() {
  useless_taper::EngineController controller(48000, 128);
  expect(controller.setAnalogTapeModule(AnalogTapeModule::Color, true).ok(), "controller analog color");
  expect(controller.snapshot().analogTape.modules.color, "controller cached analog snapshot");
  expect(!controller.snapshot().analogTape.modules.wowFlutter, "controller cached analog wow default");

  ControlCommand command = controlCommandValue(ControlCommandType::SetAnalogTapeModule, 1.0);
  command.analogModule = AnalogTapeModule::WowFlutter;
  expect(controller.applyControlCommand(command).ok(), "controller analog control command");
  expect(controller.snapshot().analogTape.modules.wowFlutter, "controller analog control command snapshot");
}

void testPlaybackBlockMatchesRenderAndAdvances() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 16, 10.0f);
  int takeId = 0;
  expect(engine.createTake(0, 4, 8, sourceId, 0, 8, &takeId).ok(), "playback block take");
  expect(engine.seek(2).ok(), "seek playback block");
  const auto expected = engine.renderMix(2, 8);

  std::vector<float> left(8, -1.0f);
  std::vector<float> right(8, -1.0f);
  expect(engine.play().ok(), "play");
  expect(engine.processPlaybackBlock({left.data(), right.data(), 8}).ok(), "process playback block");

  for (size_t i = 0; i < left.size(); ++i) {
    expectNear(left[i], expected.left[i], "playback block left");
    expectNear(right[i], expected.right[i], "playback block right");
  }
  expect(engine.transport().playheadSample == 10, "playback block advances playhead");
}

void testPlaybackBlockStopsAtTapeEnd() {
  Engine engine(48000, 10);
  expect(engine.seek(8).ok(), "seek near end");
  expect(engine.play().ok(), "play near end");
  std::vector<float> left(4, -1.0f);
  std::vector<float> right(4, -1.0f);
  expect(engine.processPlaybackBlock({left.data(), right.data(), 4}).ok(), "process tape end");
  expect(engine.transport().playheadSample == 10, "clamps at end");
  expect(!engine.transport().isPlaying, "stops at end");
  expectNear(left[3], 0.0f, "silence after stop left");
  expectNear(right[3], 0.0f, "silence after stop right");
}

void testPlaybackBlockLoops() {
  Engine engine(48000, 100);
  expect(engine.seek(8).ok(), "seek loop block");
  expect(engine.setLoop(8, 12, true).ok(), "set loop block");
  expect(engine.play().ok(), "play loop block");
  std::vector<float> left(6, -1.0f);
  std::vector<float> right(6, -1.0f);
  expect(engine.processPlaybackBlock({left.data(), right.data(), 6}).ok(), "process loop block");
  expect(engine.transport().playheadSample == 10, "loop block wraps playhead");
  expect(engine.transport().isPlaying, "loop keeps playing");
}

void testPlaybackBlockSupportsContinuousVarispeed() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 10);
  int takeId = 0;
  expect(engine.createTake(0, 0, 10, sourceId, 0, 10, &takeId).ok(), "varispeed take");
  expect(engine.seek(0).ok(), "varispeed seek");
  expect(engine.setTransportSpeed(0.5).ok(), "set half speed");
  expect(engine.play().ok(), "play half speed");

  std::vector<float> left(4, -1.0f);
  std::vector<float> right(4, -1.0f);
  expect(engine.processPlaybackBlock({left.data(), right.data(), 4}).ok(), "process half speed");

  expectNear(left[0], 0.0f, "half speed sample 0");
  expectNear(left[1], 0.5f, "half speed interpolated sample 1");
  expectNear(left[2], 1.0f, "half speed sample 2");
  expectNear(left[3], 1.5f, "half speed interpolated sample 3");
  expect(engine.transport().playheadSample == 2, "half speed advances fractional position");
}

void testPlaybackBlockSupportsReverseTransport() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 10);
  int takeId = 0;
  expect(engine.createTake(0, 0, 10, sourceId, 0, 10, &takeId).ok(), "reverse take");
  expect(engine.seek(3).ok(), "reverse seek");
  expect(engine.setTransportDirection(-1).ok(), "set reverse");
  expect(engine.play().ok(), "play reverse");

  std::vector<float> left(4, -1.0f);
  std::vector<float> right(4, -1.0f);
  expect(engine.processPlaybackBlock({left.data(), right.data(), 4}).ok(), "process reverse");

  expectNear(left[0], 3.0f, "reverse sample 0");
  expectNear(left[1], 2.0f, "reverse sample 1");
  expectNear(left[2], 1.0f, "reverse sample 2");
  expectNear(left[3], 0.0f, "reverse sample 3");
  expect(engine.transport().playheadSample == 0, "reverse clamps at start");
  expect(!engine.transport().isPlaying, "reverse stops at tape start");
}

void testReversePlayFromTapeStartUsesContentEnd() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 10);
  int takeId = 0;
  expect(engine.createTake(0, 10, 4, sourceId, 0, 4, &takeId).ok(), "reverse content take");
  expect(engine.seek(0).ok(), "reverse content seek start");
  expect(engine.setTransportDirection(-1).ok(), "reverse content direction");
  expect(engine.play().ok(), "reverse content play");

  std::vector<float> left(4, -1.0f);
  std::vector<float> right(4, -1.0f);
  expect(engine.processPlaybackBlock({left.data(), right.data(), 4}).ok(), "process reverse from content end");

  expectNear(left[0], 3.0f, "reverse from content end sample 0");
  expectNear(left[1], 2.0f, "reverse from content end sample 1");
  expectNear(left[2], 1.0f, "reverse from content end sample 2");
  expectNear(left[3], 0.0f, "reverse from content end sample 3");
  expect(engine.transport().playheadSample == 9, "reverse from content end playhead");
}

void testRecordFirstTake() {
  Engine engine(48000, 48000 * 60);
  const float left[] = {0.1f, 0.2f, 0.3f};
  const float right[] = {0.4f, 0.5f, 0.6f};
  expect(engine.startRecord(0, 200).ok(), "start record");
  expect(engine.transport().isRecording, "transport is recording");
  expect(engine.transport().recordMode == RecordMode::Normal, "normal record mode");
  expect(engine.recordInputBlock({left, right, 3}).ok(), "record input block");
  int takeId = 0;
  expect(engine.stopRecord(&takeId).ok(), "stop record");
  expect(engine.transport().recordMode == RecordMode::Off, "record mode off after stop");
  expect(takeId == 1, "recorded first take id");
  expect(!engine.transport().isRecording, "transport recording off");
  const auto rendered = engine.renderTrack(0, 198, 7);
  expectNear(rendered.left[2], 0.1f, "record left 0");
  expectNear(rendered.left[4], 0.3f, "record left 2");
  expectNear(rendered.right[2], 0.4f, "record right 0");
  expectNear(rendered.right[4], 0.6f, "record right 2");
}

void testRecordMonitorRendersOtherTracksAtRecordSpeed() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 16);
  int takeId = 0;
  expect(engine.createTake(1, 10, 16, sourceId, 0, 16, &takeId).ok(), "record monitor source take");
  expect(engine.setTransportSpeed(2.0).ok(), "record monitor speed");
  expect(engine.startRecord(0, 10).ok(), "record monitor start");
  std::vector<float> left(4, 0.0f);
  std::vector<float> right(4, 0.0f);
  expect(engine.processRecordMonitorBlock({left.data(), right.data(), 4}).ok(), "record monitor block");
  expectNear(left[0], 0.0f, "record monitor first");
  expectNear(left[1], 2.0f, "record monitor follows speed");
  expectNear(left[2], 4.0f, "record monitor second speed step");
  expectNear(left[3], 6.0f, "record monitor third speed step");
  const float input[] = {1.0f, 1.0f, 1.0f, 1.0f};
  expect(engine.recordInputBlock({input, input, 4}).ok(), "record monitor input");
  expect(engine.stopRecord(&takeId).ok(), "record monitor stop");
}

void testMuteRecordRestoresPreviousMuteState() {
  Engine engine(48000, 100);
  expect(engine.setTrackMute(1, true).ok(), "pre mute track 2");
  expect(engine.seek(10).ok(), "mute record seek");
  expect(engine.setActiveTrack(0).ok(), "mute record active track");
  expect(engine.startMuteRecord(0, 10).ok(), "start mute record");
  auto snap = engine.uiSnapshot();
  expect(snap.transport.recordMode == RecordMode::Mute, "mute record mode");
  expect(!snap.mixer[0].mute, "mute record leaves active track audible");
  expect(snap.mixer[1].mute, "mute record keeps previously muted track muted during record");
  expect(snap.mixer[2].mute, "mute record temporarily mutes track 3");
  expect(snap.mixer[3].mute, "mute record temporarily mutes track 4");

  const float input[] = {1.0f, 1.0f, 1.0f, 1.0f};
  expect(engine.recordInputBlock({input, input, 4}).ok(), "mute record input");
  int takeId = 0;
  expect(engine.stopRecord(&takeId).ok(), "stop mute record");
  snap = engine.uiSnapshot();
  expect(snap.transport.recordMode == RecordMode::Off, "mute record mode off after stop");
  expect(!snap.mixer[0].mute, "mute record restores active track mute state");
  expect(snap.mixer[1].mute, "mute record restores pre-muted track");
  expect(!snap.mixer[2].mute, "mute record restores temporary track 3 mute");
  expect(!snap.mixer[3].mute, "mute record restores temporary track 4 mute");
}

void testSetActiveTrack() {
  Engine engine(48000, 48000 * 60);
  expect(engine.setActiveTrack(2).ok(), "set active track");
  expect(engine.transport().activeTrack == 2, "active track updates");
  expect(engine.setActiveTrack(4).code == ErrorCode::InvalidArgument, "reject invalid active track");
  expect(engine.transport().activeTrack == 2, "invalid active track keeps previous");
}

void testRecordMultipleBlocksAndMonoInput() {
  Engine engine(48000, 48000 * 60);
  const float a[] = {1.0f, 2.0f};
  const float b[] = {3.0f, 4.0f};
  expect(engine.startRecord(0, 10).ok(), "start multi block record");
  expect(engine.recordInputBlock({a, nullptr, 2}).ok(), "record mono block a");
  expect(engine.recordInputBlock({b, nullptr, 2}).ok(), "record mono block b");
  int takeId = 0;
  expect(engine.stopRecord(&takeId).ok(), "stop multi block record");
  const auto rendered = engine.renderTrack(0, 10, 4);
  for (int i = 0; i < 4; ++i) {
    expectNear(rendered.left[static_cast<size_t>(i)], static_cast<float>(i + 1), "record multi left");
    expectNear(rendered.right[static_cast<size_t>(i)], static_cast<float>(i + 1), "record multi right");
  }
}

void testRecordVectorBlocksPlayBackWithoutDiscontinuities() {
  Engine engine(48000, 4096);
  constexpr int kBlockFrames = 64;
  constexpr int kBlocks = 24;
  std::vector<float> input(static_cast<size_t>(kBlockFrames));
  std::vector<float> expected;
  expected.reserve(static_cast<size_t>(kBlockFrames * kBlocks));
  expect(engine.startRecord(0, 0).ok(), "start vector block record");
  for (int block = 0; block < kBlocks; ++block) {
    for (int i = 0; i < kBlockFrames; ++i) {
      const float sample = static_cast<float>((block * kBlockFrames + i) % 257) / 257.0f;
      input[static_cast<size_t>(i)] = sample;
      expected.push_back(sample);
    }
    expect(engine.recordInputBlock({input.data(), input.data(), kBlockFrames}).ok(), "record vector block");
  }
  int takeId = 0;
  expect(engine.stopRecord(&takeId).ok(), "stop vector block record");
  expect(engine.seek(0).ok(), "seek vector block playback");
  expect(engine.play().ok(), "play vector block recording");
  std::vector<float> left(expected.size(), 0.0f);
  std::vector<float> right(expected.size(), 0.0f);
  expect(engine.processPlaybackBlock({left.data(), right.data(), static_cast<int64_t>(left.size())}).ok(),
         "process vector block playback");
  for (size_t i = 0; i < expected.size(); ++i) {
    expectNear(left[i], expected[i], "vector block playback left");
    expectNear(right[i], expected[i], "vector block playback right");
  }
}

void testReverseRecordWritesBackwardOntoTimeline() {
  Engine engine(48000, 100);
  const float input[] = {1.0f, 2.0f, 3.0f, 4.0f};
  expect(engine.setTransportDirection(-1).ok(), "set reverse record direction");
  expect(engine.startRecord(0, 10).ok(), "start reverse record");
  expect(engine.recordInputBlock({input, nullptr, 4}).ok(), "reverse record input");
  int takeId = 0;
  expect(engine.stopRecord(&takeId).ok(), "stop reverse record");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 1, "reverse record creates one take");
  expect(snap.takes[0].startSample == 7 && snap.takes[0].lengthSamples == 4, "reverse record timeline span");
  const auto rendered = engine.renderTrack(0, 7, 4);
  expectNear(rendered.left[0], 4.0f, "reverse record first rendered sample");
  expectNear(rendered.left[3], 1.0f, "reverse record last rendered sample");
  expect(engine.seek(0).ok(), "seek before reverse record playback");
  expect(engine.play().ok(), "play reverse recording from content end");
  std::vector<float> playedLeft(4, 0.0f);
  std::vector<float> playedRight(4, 0.0f);
  expect(engine.processPlaybackBlock({playedLeft.data(), playedRight.data(), 4}).ok(), "process reverse recording");
  expectNear(playedLeft[0], 1.0f, "reverse-record reverse-playback first sample");
  expectNear(playedLeft[1], 2.0f, "reverse-record reverse-playback second sample");
  expectNear(playedLeft[3], 4.0f, "reverse-record reverse-playback last sample");
}

void testReverseRecordPreviewWaveformMatchesCommittedOrientation() {
  Engine engine(48000, 2000);
  std::vector<float> input(static_cast<size_t>(useless_taper::kWaveformBins), 0.0f);
  for (int i = 0; i < useless_taper::kWaveformBins; ++i) {
    input[static_cast<size_t>(i)] = static_cast<float>(i) / static_cast<float>(useless_taper::kWaveformBins - 1);
  }

  expect(engine.setTransportDirection(-1).ok(), "set reverse preview direction");
  expect(engine.startRecord(0, 1000).ok(), "start reverse preview record");
  expect(engine.recordInputBlock({input.data(), nullptr, static_cast<int64_t>(input.size())}).ok(),
         "reverse preview input");

  const auto preview = engine.uiSnapshot();
  expect(preview.recordingPreview.valid, "reverse preview valid");
  expect(preview.recordingPreview.startSample == 489, "reverse preview starts at committed edge");
  expect(preview.recordingPreview.lengthSamples == 512, "reverse preview spans committed take length");
  expectNear(preview.recordingPreview.waveform[0], 1.0f, "reverse preview first bin is final source end");
  expectNear(preview.recordingPreview.waveform[static_cast<size_t>(useless_taper::kWaveformBins - 1)], 0.0f,
             "reverse preview last bin is final source start");

  int takeId = 0;
  expect(engine.stopRecord(&takeId).ok(), "stop reverse preview record");
  const auto committed = engine.snapshot();
  expect(committed.takes.size() == 1, "reverse preview commit creates take");
  expectNear(committed.takes[0].waveform[0], 1.0f, "reverse committed first bin matches preview");
  expectNear(committed.takes[0].waveform[static_cast<size_t>(useless_taper::kWaveformBins - 1)], 0.0f,
             "reverse committed last bin matches preview");
}

void testReverseRecordClampsAtTapeStart() {
  Engine engine(48000, 100);
  const float input[] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f};
  expect(engine.setTransportDirection(-1).ok(), "set reverse clamp direction");
  expect(engine.startRecord(0, 2).ok(), "start reverse clamp record");
  expect(engine.recordInputBlock({input, nullptr, 5}).ok(), "reverse clamp input");
  int takeId = 0;
  expect(engine.stopRecord(&takeId).ok(), "stop reverse clamp record");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 1, "reverse clamp creates one take");
  expect(snap.takes[0].startSample == 0 && snap.takes[0].lengthSamples == 3, "reverse record clamps span");
  const auto rendered = engine.renderTrack(0, 0, 3);
  expectNear(rendered.left[0], 3.0f, "reverse clamp first sample");
  expectNear(rendered.left[2], 1.0f, "reverse clamp last sample");
}

void testVarispeedRecordUsesSourceTapeMapping() {
  Engine engine(48000, 100);
  const float input[] = {0.0f, 1.0f, 2.0f, 3.0f};
  expect(engine.setTransportSpeed(2.0).ok(), "set 2x record speed");
  expect(engine.startRecord(0, 10).ok(), "start 2x record");
  expect(engine.recordInputBlock({input, nullptr, 4}).ok(), "2x record input");
  int takeId = 0;
  expect(engine.stopRecord(&takeId).ok(), "stop 2x record");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 1, "2x record creates one take");
  expect(snap.takes[0].startSample == 10 && snap.takes[0].lengthSamples == 8, "2x record tape length");
  expect(snap.takes[0].sourceLengthSamples == 4, "2x record preserves source length");
  const auto normal = engine.renderTrack(0, 10, 8);
  expectNear(normal.left[1], 0.5f, "2x record normal-speed interpolated mapping");
  expectNear(normal.left[6], 3.0f, "2x record source end hold");
  expect(engine.seek(10).ok(), "seek standard playback after 2x record");
  expect(engine.setTransportSpeed(1.0).ok(), "set standard speed after 2x record");
  expect(engine.play().ok(), "play 2x recording at standard speed");
  std::vector<float> standardLeft(4, 0.0f);
  std::vector<float> standardRight(4, 0.0f);
  expect(engine.processPlaybackBlock({standardLeft.data(), standardRight.data(), 4}).ok(), "process 2x recording standard");
  expectNear(standardLeft[0], 0.0f, "2x record standard playback first sample");
  expectNear(standardLeft[1], 0.5f, "2x record standard playback slowed sample");
  expectNear(standardLeft[3], 1.5f, "2x record standard playback slower sample");
  expect(engine.seek(10).ok(), "seek 2x playback");
  expect(engine.setTransportSpeed(2.0).ok(), "restore 2x playback speed");
  expect(engine.play().ok(), "play 2x recording");
  std::vector<float> left(4, 0.0f);
  std::vector<float> right(4, 0.0f);
  expect(engine.processPlaybackBlock({left.data(), right.data(), 4}).ok(), "process 2x recording");
  expectNear(left[0], 0.0f, "2x playback first source sample");
  expectNear(left[1], 1.0f, "2x playback second source sample");
  expectNear(left[3], 3.0f, "2x playback last source sample");
}

void testHalfSpeedRecordUsesSourceTapeMapping() {
  Engine engine(48000, 100);
  const float input[] = {0.0f, 1.0f, 2.0f, 3.0f};
  expect(engine.setTransportSpeed(0.5).ok(), "set half-speed record speed");
  expect(engine.startRecord(0, 10).ok(), "start half-speed record");
  expect(engine.recordInputBlock({input, nullptr, 4}).ok(), "half-speed record input");
  int takeId = 0;
  expect(engine.stopRecord(&takeId).ok(), "stop half-speed record");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 1, "half-speed record creates one take");
  expect(snap.takes[0].startSample == 10 && snap.takes[0].lengthSamples == 2, "half-speed record tape length");
  expect(snap.takes[0].sourceLengthSamples == 4, "half-speed record preserves source length");
  expect(engine.seek(10).ok(), "seek half-speed playback");
  expect(engine.play().ok(), "play half-speed recording");
  std::vector<float> left(4, 0.0f);
  std::vector<float> right(4, 0.0f);
  expect(engine.processPlaybackBlock({left.data(), right.data(), 4}).ok(), "process half-speed recording");
  expectNear(left[0], 0.0f, "half-speed playback first source sample");
  expectNear(left[1], 1.0f, "half-speed playback second source sample");
  expectNear(left[3], 3.0f, "half-speed playback last source sample");
}

void testVarispeedRecordTracksSpeedChangesDuringRecording() {
  Engine engine(48000, 100);
  const float first[] = {1.0f, 2.0f};
  const float second[] = {3.0f, 4.0f};
  expect(engine.startRecord(0, 10).ok(), "start dynamic speed record");
  expect(engine.recordInputBlock({first, nullptr, 2}).ok(), "dynamic speed first block");
  expect(engine.setTransportSpeed(2.0).ok(), "change speed during record");
  expect(engine.recordInputBlock({second, nullptr, 2}).ok(), "dynamic speed second block");
  int takeId = 0;
  expect(engine.stopRecord(&takeId).ok(), "stop dynamic speed record");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 1, "dynamic speed creates one printed region");
  expect(snap.takes[0].startSample == 10 && snap.takes[0].lengthSamples == 6, "dynamic speed flattened span");
  const auto rendered = engine.renderTrack(0, 10, 6);
  expectNear(rendered.left[0], 1.0f, "dynamic speed first sample");
  expectNear(rendered.left[2], 3.0f, "dynamic speed changed segment first sample");
  expectNear(rendered.left[3], 3.5f, "dynamic speed changed segment interpolated sample");
  expectNear(rendered.left[4], 4.0f, "dynamic speed changed segment second source sample");
}

void testRecordDirectionCanChangeDuringRecording() {
  Engine engine(48000, 100);
  const float first[] = {1.0f, 2.0f};
  const float second[] = {3.0f, 4.0f};
  expect(engine.startRecord(0, 10).ok(), "start dynamic direction record");
  expect(engine.recordInputBlock({first, nullptr, 2}).ok(), "dynamic direction first block");
  expect(engine.setTransportDirection(-1).ok(), "change direction during record");
  expect(engine.recordInputBlock({second, nullptr, 2}).ok(), "dynamic direction second block");
  int takeId = 0;
  expect(engine.stopRecord(&takeId).ok(), "stop dynamic direction record");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 1, "overlapping direction change flattens printed range");
  expect(snap.takes[0].startSample == 10 && snap.takes[0].lengthSamples == 3, "dynamic direction flattened span");
  const auto rendered = engine.renderTrack(0, 10, 3);
  expectNear(rendered.left[0], 1.0f, "dynamic direction keeps first sample");
  expectNear(rendered.left[1], 4.0f, "dynamic direction reverse pass overwrites crossing sample");
  expectNear(rendered.left[2], 3.0f, "dynamic direction reverse pass writes current head sample");
}

void testRecordRejectsZeroLength() {
  Engine engine(48000, 48000 * 60);
  expect(engine.startRecord(0, 10).ok(), "start zero length record");
  int takeId = 0;
  expect(engine.stopRecord(&takeId).code == ErrorCode::ZeroLengthTake, "reject zero length record");
}

void testOverdubSplitsAndCommitsPrintedAudio() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 8);
  int takeId = 0;
  expect(engine.createTake(0, 20, 8, sourceId, 0, 8, &takeId).ok(), "base take for overdub");
  const float input[] = {100.0f, 100.0f, 100.0f};
  expect(engine.startRecord(0, 22).ok(), "start overlap record");
  expect(engine.recordInputBlock({input, input, 3}).ok(), "record overlap input");
  int overdubId = 0;
  expect(engine.stopRecord(&overdubId).ok(), "overdub commits");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 3, "overdub splits original into left overdub right");
  expect(snap.takes[0].startSample == 20 && snap.takes[0].lengthSamples == 2, "overdub left remainder");
  expect(snap.takes[1].startSample == 22 && snap.takes[1].lengthSamples == 3, "overdub printed span");
  expect(snap.takes[2].startSample == 25 && snap.takes[2].lengthSamples == 3, "overdub right remainder");
  const auto rendered = engine.renderTrack(0, 20, 8);
  expectNear(rendered.left[0], 0.0f, "overdub keeps left first");
  expectNear(rendered.left[1], 1.0f, "overdub keeps left second");
  expectNear(rendered.left[2], 102.0f, "overdub prints old plus input first");
  expectNear(rendered.left[4], 104.0f, "overdub prints old plus input last");
  expectNear(rendered.left[5], 5.0f, "overdub keeps right first");
  expectNear(rendered.left[7], 7.0f, "overdub keeps right last");
}

void testLiveOverdubPreviewShowsPrintedMixBeforeCommit() {
  Engine engine(48000, 100);
  const int sourceId = addConstantSource(engine, 8, 0.25f, 0.25f);
  int baseId = 0;
  expect(engine.createTake(0, 20, 8, sourceId, 0, 8, &baseId).ok(), "preview overdub base");
  const float input[] = {0.25f, 0.25f, 0.25f};
  expect(engine.startRecord(0, 22).ok(), "preview overdub start");
  expect(engine.recordInputBlock({input, input, 3}).ok(), "preview overdub input");

  const auto preview = engine.uiSnapshot();
  expect(preview.recordingPreview.valid, "preview overdub valid");
  expect(preview.recordingPreview.startSample == 22, "preview overdub starts at printed span");
  expect(preview.recordingPreview.lengthSamples >= 3, "preview overdub spans recorded area");
  expect(maxRecordingPreviewPeak(preview.recordingPreview) > 0.49f, "preview overdub includes existing plus input");
}

void testHalfSpeedOverdubPreservesContinuousSourceMapping() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 8);
  int takeId = 0;
  expect(engine.createTake(0, 10, 8, sourceId, 0, 8, &takeId).ok(), "half-speed overdub base take");
  const float input[] = {100.0f, 101.0f, 102.0f, 103.0f};
  expect(engine.setTransportSpeed(0.5).ok(), "half-speed overdub set speed");
  expect(engine.startRecord(0, 10).ok(), "half-speed overdub start");
  expect(engine.recordInputBlock({input, nullptr, 4}).ok(), "half-speed overdub input");
  int overdubId = 0;
  expect(engine.stopRecord(&overdubId).ok(), "half-speed overdub commit");
  const auto snap = engine.snapshot();
  const auto* overdub = [&]() -> const useless_taper::TakeSnapshot* {
    for (const auto& take : snap.takes) {
      if (take.id == overdubId) {
        return &take;
      }
    }
    return nullptr;
  }();
  expect(overdub != nullptr, "half-speed overdub take exists");
  expect(overdub->startSample == 10 && overdub->lengthSamples == 2, "half-speed overdub tape span");
  expect(overdub->sourceLengthSamples == 4, "half-speed overdub preserves recorded source rate");

  expect(engine.seek(10).ok(), "half-speed overdub seek");
  expect(engine.setTransportSpeed(0.5).ok(), "half-speed overdub playback speed");
  expect(engine.play().ok(), "half-speed overdub play");
  std::vector<float> left(4, 0.0f);
  std::vector<float> right(4, 0.0f);
  expect(engine.processPlaybackBlock({left.data(), right.data(), 4}).ok(), "half-speed overdub playback");
  expectNear(left[0], 100.0f, "half-speed overdub first source-domain sample");
  expectNear(left[1], 101.5f, "half-speed overdub second source-domain sample");
  expectNear(left[2], 103.0f, "half-speed overdub third source-domain sample");
  expectNear(left[3], 104.5f, "half-speed overdub fourth source-domain sample");
}

void testUndoRedoOverdub() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 8);
  int takeId = 0;
  expect(engine.createTake(0, 20, 8, sourceId, 0, 8, &takeId).ok(), "undo overdub base");
  const float input[] = {10.0f, 10.0f, 10.0f};
  expect(engine.startRecord(0, 22).ok(), "undo overdub start");
  expect(engine.recordInputBlock({input, input, 3}).ok(), "undo overdub input");
  int overdubId = 0;
  expect(engine.stopRecord(&overdubId).ok(), "undo overdub commit");
  expect(engine.snapshot().takes.size() == 3, "overdub before undo has three takes");
  expect(engine.undo().ok(), "undo overdub");
  auto snap = engine.snapshot();
  expect(snap.takes.size() == 1 && snap.takes[0].startSample == 20 && snap.takes[0].lengthSamples == 8,
         "undo overdub restores original take");
  const auto undoRendered = engine.renderTrack(0, 20, 8);
  expectNear(undoRendered.left[4], 4.0f, "undo overdub restores original audio");
  expect(engine.redo().ok(), "redo overdub");
  snap = engine.snapshot();
  expect(snap.takes.size() == 3, "redo overdub restores printed layout");
  const auto redoRendered = engine.renderTrack(0, 20, 8);
  expectNear(redoRendered.left[2], 12.0f, "redo overdub restores printed audio");
}

void testLoopRecordWrapCommitsAccumulatedPasses() {
  Engine engine(48000, 100);
  expect(engine.setLoop(10, 14, true).ok(), "set loop for loop record");
  const float input[] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f};
  expect(engine.startRecord(0, 12).ok(), "start loop record");
  expect(engine.recordInputBlock({input, input, 6}).ok(), "loop record input");
  int takeId = 0;
  expect(engine.stopRecord(&takeId).ok(), "stop loop record");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 1, "loop record creates one committed region");
  expect(snap.takes[0].startSample == 10 && snap.takes[0].lengthSamples == 4, "loop record prints loop range");
  const auto rendered = engine.renderTrack(0, 10, 4);
  expectNear(rendered.left[0], 3.0f, "loop record wrapped sample 10");
  expectNear(rendered.left[1], 4.0f, "loop record wrapped sample 11");
  expectNear(rendered.left[2], 6.0f, "loop record overdubbed sample 12");
  expectNear(rendered.left[3], 8.0f, "loop record overdubbed sample 13");
  expect(engine.transport().playheadSample == 10, "loop record playhead wraps");
}

void testLoopRecordPreviewAccumulatesAcrossWraps() {
  Engine engine(48000, 100);
  expect(engine.setLoop(10, 14, true).ok(), "set loop preview");
  const float firstPass[] = {0.25f};
  expect(engine.startRecord(0, 12).ok(), "start short loop preview record");
  expect(engine.recordInputBlock({firstPass, firstPass, 1}).ok(), "short loop preview input");
  auto preview = engine.uiSnapshot();
  expect(preview.recordingPreview.valid, "short loop preview valid");
  expect(preview.recordingPreview.startSample == 12, "short loop preview starts at record head");
  expect(preview.recordingPreview.lengthSamples == 1, "short loop preview only spans recorded portion");
  int shortTakeId = 0;
  expect(engine.stopRecord(&shortTakeId).ok(), "stop short loop preview record");

  const float input[] = {0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f};
  expect(engine.startRecord(0, 12).ok(), "start loop preview record");
  expect(engine.recordInputBlock({input, input, 6}).ok(), "loop preview input");

  preview = engine.uiSnapshot();
  expect(preview.recordingPreview.valid, "loop preview valid");
  expect(preview.recordingPreview.startSample == 10, "loop preview stays anchored to loop start");
  expect(preview.recordingPreview.lengthSamples == 4, "loop preview spans full loop");
  expect(maxRecordingPreviewPeak(preview.recordingPreview) > 0.49f, "loop preview sums repeated passes");
}

void testLoopRecordOverExistingMaterial() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 4, 10.0f);
  int baseId = 0;
  expect(engine.createTake(0, 10, 4, sourceId, 0, 4, &baseId).ok(), "loop overdub base");
  expect(engine.setLoop(10, 14, true).ok(), "set loop overdub loop");
  const float input[] = {1.0f, 1.0f, 1.0f, 1.0f};
  expect(engine.startRecord(0, 12).ok(), "start loop overdub");
  expect(engine.recordInputBlock({input, input, 4}).ok(), "loop overdub input");
  int takeId = 0;
  expect(engine.stopRecord(&takeId).ok(), "stop loop overdub");
  const auto rendered = engine.renderTrack(0, 10, 4);
  expectNear(rendered.left[0], 11.0f, "loop overdub adds at wrapped 10");
  expectNear(rendered.left[1], 12.0f, "loop overdub adds at wrapped 11");
  expectNear(rendered.left[2], 13.0f, "loop overdub adds at 12");
  expectNear(rendered.left[3], 14.0f, "loop overdub adds at 13");
  expect(engine.undo().ok(), "undo loop overdub");
  const auto undoRendered = engine.renderTrack(0, 10, 4);
  expectNear(undoRendered.left[0], 10.0f, "undo loop overdub restores base");
  expectNear(undoRendered.left[3], 13.0f, "undo loop overdub restores base end");
}

void testSplitSelectedTakeAtPlayhead() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 100, 10.0f);
  int takeId = 0;
  expect(engine.createTake(0, 20, 40, sourceId, 0, 40, &takeId).ok(), "create split base take");
  expect(engine.selectTake(takeId).ok(), "select split take");
  expect(engine.seek(35).ok(), "seek split point");
  int leftId = 0;
  int rightId = 0;
  expect(engine.splitSelectedAtPlayhead(&leftId, &rightId).ok(), "split selected take");
  expect(leftId == takeId, "split preserves left id");
  expect(rightId != 0, "split creates right id");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 2, "split creates two takes");
  expect(snap.takes[0].startSample == 20 && snap.takes[0].lengthSamples == 15, "split left range");
  expect(snap.takes[1].startSample == 35 && snap.takes[1].lengthSamples == 25, "split right range");
  const auto rendered = engine.renderTrack(0, 20, 40);
  expectNear(rendered.left[0], 10.0f, "split render first");
  expectNear(rendered.left[21], 31.0f, "split render after fade");
  expectNear(rendered.left[39], 49.0f, "split render last");
}

void testGridMetadataJumpAndSplit() {
  Engine engine(100, 1000);
  TapeGrid grid;
  grid.bpm = 120.0;
  grid.beatsPerBar = 2;
  grid.mode = GridMode::Beat;
  expect(engine.setTapeGrid(0, grid).ok(), "set grid");
  expect(engine.gridStepSamples(GridMode::Beat) == 50, "beat grid step");
  expect(engine.gridStepSamples(GridMode::Bar) == 100, "bar grid step");
  expect(engine.gridDivisionStepSamples(8) == 25, "eighth-note grid division");
  expect(engine.gridDivisionStepSamples(7) == 25, "grid division snaps to allowed denominator");
  expect(engine.jumpByGrid(2, GridMode::Beat).ok(), "jump by beat");
  expect(engine.transport().playheadSample == 100, "jump beat position");
  expect(engine.seek(125).ok(), "seek between grid lines");
  expect(engine.jumpByGrid(1, GridMode::Beat).ok(), "snap forward by grid");
  expect(engine.transport().playheadSample == 150, "snap forward lands on next grid line");
  expect(engine.seek(125).ok(), "seek between grid lines again");
  expect(engine.jumpByGrid(-1, GridMode::Beat).ok(), "snap backward by grid");
  expect(engine.transport().playheadSample == 100, "snap backward lands on previous grid line");
  expect(engine.seek(62).ok(), "seek between division lines");
  expect(engine.jumpByGridDivision(1, 8).ok(), "snap forward by grid division");
  expect(engine.transport().playheadSample == 75, "snap forward lands on next division line");
  expect(engine.seek(62).ok(), "seek between division lines again");
  expect(engine.jumpByGridDivision(-1, 8).ok(), "snap backward by grid division");
  expect(engine.transport().playheadSample == 50, "snap backward lands on previous division line");

  expect(engine.setLoop(100, 200, true).ok(), "grid nudge set main loop");
  expect(engine.nudgeLoopByGridDivision(useless_taper::LoopNudgeTarget::Move, 1, 8).ok(), "grid nudge moves main loop");
  expect(engine.transport().loopStartSample == 125 && engine.transport().loopEndSample == 225,
         "grid nudge moves loop by division");
  expect(engine.nudgeLoopByGridDivision(useless_taper::LoopNudgeTarget::Start, -1, 8).ok(),
         "grid nudge moves main loop start");
  expect(engine.transport().loopStartSample == 100 && engine.transport().loopEndSample == 225,
         "grid nudge adjusts loop start by division");
  ControlCommand loopNudge = controlCommandDirection(ControlCommandType::NudgeLoop, -1);
  loopNudge.loopNudgeTarget = useless_taper::LoopNudgeTarget::End;
  loopNudge.gridDenominator = 8;
  expect(engine.applyControlCommand(loopNudge).ok(), "control command nudges loop end");
  expect(engine.transport().loopStartSample == 100 && engine.transport().loopEndSample == 200,
         "control command loop nudge end state");

  Engine dualEngine(100, 1000);
  expect(dualEngine.setTapeGrid(0, grid).ok(), "dual grid nudge set grid");
  expect(dualEngine.setLoop(20, 60, true).ok(), "dual grid nudge main loop");
  expect(dualEngine.setDualMode(true).ok(), "dual grid nudge enable");
  expect(dualEngine.setActiveTrack(3).ok(), "dual grid nudge select B track");
  expect(dualEngine.setMachineLoop('B', 200, 250, true).ok(), "dual grid nudge set B loop");
  expect(dualEngine.nudgeLoopByGridDivision(useless_taper::LoopNudgeTarget::Move, 1, 8).ok(),
         "dual grid nudge moves selected machine");
  auto dualSnap = dualEngine.snapshot();
  expect(dualSnap.dualTape.machines[1].loopStartSample == 225 &&
             dualSnap.dualTape.machines[1].loopEndSample == 275,
         "dual grid nudge moves selected machine loop");
  expect(dualSnap.transport.loopStartSample == 20 && dualSnap.transport.loopEndSample == 60,
         "dual grid nudge leaves main loop untouched");
  expect(dualEngine.nudgeLoopByGridDivision(useless_taper::LoopNudgeTarget::Start, 1, 8).ok(),
         "dual grid nudge moves selected machine start");
  dualSnap = dualEngine.snapshot();
  expect(dualSnap.dualTape.machines[1].loopStartSample == 250 &&
             dualSnap.dualTape.machines[1].loopEndSample == 275,
         "dual grid nudge resizes selected machine start");

  const int sourceId = addSource(engine, 200);
  int takeId = 0;
  expect(engine.createTake(0, 0, 200, sourceId, 0, 200, &takeId).ok(), "grid split base take");
  expect(engine.selectTake(takeId).ok(), "grid split select");
  expect(engine.splitSelectedByGridDivision(8).ok(), "split selected by eighth notes");
  const auto snap = engine.snapshot();
  expect(snap.grid.bpm == 120.0 && snap.grid.beatsPerBar == 2 && snap.grid.mode == GridMode::Beat, "snapshot has grid");
  expect(snap.takes.size() == 8, "grid split creates divided takes");
  expect(snap.takes[0].startSample == 0 && snap.takes[0].lengthSamples == 25 &&
             snap.takes[0].sourceStartSample == 0,
         "grid split left metadata");
  expect(snap.takes[4].startSample == 100 && snap.takes[4].lengthSamples == 25 &&
             snap.takes[4].sourceStartSample == 100,
         "grid split right metadata");
  const auto rendered = engine.renderTrack(0, 132, 10);
  for (size_t i = 0; i < rendered.left.size(); ++i) {
    expectNear(rendered.left[i], static_cast<float>(132 + i), "grid split preserves audio");
  }
  expect(engine.undo().ok(), "grid split undo");
  expect(engine.snapshot().takes.size() == 1, "grid split undo is one step");
}

void testKeyboardShuttleLivesInEngine() {
  Engine engine(100, 1000);
  expect(engine.seek(100).ok(), "keyboard shuttle seek");
  expect(engine.beginKeyboardShuttle(1, 1.0).ok(), "keyboard shuttle begin forward");
  expect(engine.keyboardShuttle().active, "keyboard shuttle active");
  expect(engine.readKeyboardShuttleMonitor()[0] == 0.0f, "keyboard shuttle monitor is readable");
  expect(engine.advanceKeyboardShuttle(25).ok(), "keyboard shuttle advances");
  expect(engine.transport().playheadSample == 125, "keyboard shuttle moves playhead at 1x");
  expect(engine.advanceKeyboardShuttle(25).ok(), "keyboard shuttle advances again");
  expect(engine.transport().playheadSample == 150, "keyboard shuttle accumulates from engine state");
  expect(engine.endKeyboardShuttle().ok(), "keyboard shuttle end");
  expect(!engine.keyboardShuttle().active, "keyboard shuttle inactive");

  expect(engine.beginKeyboardShuttle(-1, 2.0).ok(), "keyboard shuttle reverse begin");
  expect(engine.advanceKeyboardShuttle(10).ok(), "keyboard shuttle reverse advances");
  expect(engine.transport().playheadSample == 130, "keyboard shuttle reverse speed");
  expect(engine.endKeyboardShuttle().ok(), "keyboard shuttle reverse end");

  expect(engine.seek(100).ok(), "keyboard shuttle playing seek");
  expect(engine.play().ok(), "keyboard shuttle starts transport");
  expect(engine.beginKeyboardShuttle(1, 1.0).ok(), "keyboard shuttle begin while playing");
  expect(engine.transport().isPlaying, "keyboard shuttle preserves active playback");
  expect(engine.advanceKeyboardShuttle(10).ok(), "keyboard shuttle advances while playing");
  expect(engine.transport().isPlaying, "keyboard shuttle still playing after advance");
  expect(engine.endKeyboardShuttle().ok(), "keyboard shuttle playing end");
  expect(engine.stop().ok(), "keyboard shuttle playing stop");

  expect(engine.beginResample(1).ok(), "keyboard shuttle resample begin");
  expect(engine.setResampleReadHead(50.0).ok(), "keyboard shuttle resample read head");
  expect(engine.beginKeyboardShuttle(1, 1.0).ok(), "keyboard shuttle resample shuttle");
  expect(engine.advanceKeyboardShuttle(10).ok(), "keyboard shuttle moves resample read head");
  expect(engine.resample().readSample == 60.0, "keyboard shuttle resample read head advances");
  expect(engine.endKeyboardShuttle().ok(), "keyboard shuttle resample end");

  TapeGrid grid;
  grid.bpm = 120.0;
  grid.beatsPerBar = 2;
  expect(engine.setTapeGrid(0, grid).ok(), "keyboard shuttle grid set");
  expect(engine.seek(62).ok(), "keyboard shuttle grid seek");
  expect(engine.jumpByGridDivision(1, 8).ok(), "keyboard shuttle grid forward");
  expect(engine.transport().playheadSample == 75, "keyboard shift grid forward stays in engine");
}

void testControlCommandApiLivesInEngine() {
  Engine engine(100, 1000);
  std::vector<float> left(100, 0.5f);
  std::vector<float> right(100, 0.5f);
  int sourceId = 0;
  int takeId = 0;
  expect(engine.createSource(left, right, &sourceId).ok(), "control command create source");
  expect(engine.createTake(0, 10, 100, sourceId, 0, 100, &takeId).ok(), "control command create take");
  expect(engine.selectTake(takeId).ok(), "control command select take");
  expect(engine.seek(50).ok(), "control command seek");

  expect(engine.applyControlCommand({ControlCommandType::PlayStop}).ok(), "control command playstop play");
  expect(engine.transport().isPlaying, "control command starts playback");
  expect(engine.applyControlCommand({ControlCommandType::PlayStop}).ok(), "control command playstop stop");
  expect(!engine.transport().isPlaying, "control command stops playback");
  ControlCommand seekCommand = controlCommand(ControlCommandType::SeekPlayhead);
  seekCommand.sample = 24;
  expect(engine.applyControlCommand(seekCommand).ok(), "control command seek playhead");
  expect(engine.transport().playheadSample == 24, "control command seek playhead state");

  expect(engine.applyControlCommand({ControlCommandType::ToggleTransportDirection}).ok(), "control command reverse toggle");
  expect(engine.transport().direction == -1, "control command reverse direction");
  expect(engine.applyControlCommand(controlCommandValue(ControlCommandType::AdjustTransportSpeed, 0.25)).ok(),
         "control command speed adjust");
  expectNear(engine.transport().desiredSpeed, 1.25, "control command speed value");
  expect(engine.applyControlCommand(controlCommandValue(ControlCommandType::SetTransportSpeed, 1.0)).ok(),
         "control command speed reset");
  expect(engine.applyControlCommand(controlCommandValue(ControlCommandType::AdjustTransportSpeedSemitones, 1.0)).ok(),
         "control command semitone speed adjust");
  expectNear(engine.transport().desiredSpeed, std::pow(2.0, 1.0 / 12.0), "control command semitone speed value");
  expect(engine.applyControlCommand({ControlCommandType::ToggleLoop}).ok(), "control command loop toggle on");
  expect(engine.transport().loopEnabled, "control command loop enabled");
  expect(engine.applyControlCommand({ControlCommandType::ToggleLoop}).ok(), "control command loop toggle off");
  expect(!engine.transport().loopEnabled, "control command loop disabled");
  expect(engine.applyControlCommand({ControlCommandType::ToggleLoop}).ok(), "control command loop toggle restores previous");
  expect(engine.transport().loopEnabled && engine.transport().loopStartSample == 24 &&
             engine.transport().loopEndSample == 124,
         "control command loop restores previous range");
  expect(engine.applyControlCommand({ControlCommandType::ToggleLoop}).ok(), "control command loop toggle off again");
  expect(!engine.transport().loopEnabled, "control command loop disabled again");
  useless_taper::ControlCommand loopCommand;
  loopCommand.type = ControlCommandType::SetLoop;
  loopCommand.value = 1.0;
  loopCommand.sample = 20;
  loopCommand.endSample = 60;
  expect(engine.applyControlCommand(loopCommand).ok(), "control command set loop");
  expect(engine.transport().loopEnabled && engine.transport().loopStartSample == 20 &&
             engine.transport().loopEndSample == 60,
         "control command loop state");
  expect(engine.seek(62).ok(), "control command grid jump seek");
  expect(engine.transport().playheadSample == 60, "control command seek clamps to active loop");
  ControlCommand gridJump = controlCommandDirection(ControlCommandType::JumpByGridDivision, 1);
  gridJump.gridDenominator = 8;
  expect(engine.applyControlCommand(gridJump).ok(), "control command grid jump");
  expect(engine.transport().playheadSample == 60, "control command grid jump stays bounded by loop");
  ControlCommand shuttleCommand = controlCommandValue(ControlCommandType::BeginKeyboardShuttle, 2.0);
  shuttleCommand.direction = -1;
  expect(engine.applyControlCommand(shuttleCommand).ok(), "control command keyboard shuttle begin");
  expect(engine.keyboardShuttle().active && engine.keyboardShuttle().direction == -1, "control command shuttle active");
  expect(engine.applyControlCommand({ControlCommandType::EndKeyboardShuttle}).ok(), "control command keyboard shuttle end");
  expect(!engine.keyboardShuttle().active, "control command shuttle ended");

  expect(engine.applyControlCommand({ControlCommandType::SelectTrack, 1}).ok(), "control command select track");
  expect(engine.transport().activeTrack == 1, "control command active track");
  expect(engine.applyControlCommand(controlCommandTrackValue(ControlCommandType::SetTrackMute, 1, 1.0)).ok(),
         "control command mute set");
  expect(engine.snapshot().mixer[1].mute, "control command mixer mute set");
  expect(engine.applyControlCommand(controlCommandTrackValue(ControlCommandType::SetTrackMute, 1, 0.0)).ok(),
         "control command mute clear");
  expect(!engine.snapshot().mixer[1].mute, "control command mixer mute clear");
  expect(engine.applyControlCommand({ControlCommandType::ToggleTrackMute, 1}).ok(), "control command mute toggle");
  expect(engine.snapshot().mixer[1].mute, "control command mixer mute");
  expect(engine.applyControlCommand(controlCommandTrackValue(ControlCommandType::SetTrackSolo, 1, 1.0)).ok(),
         "control command solo set");
  expect(engine.snapshot().mixer[1].solo, "control command mixer solo set");
  expect(engine.applyControlCommand(controlCommandTrackValue(ControlCommandType::SetTrackPan, 1, -0.2)).ok(),
         "control command pan set");
  expectNear(engine.snapshot().mixer[1].pan, -0.2f, "control command pan set value");
  expect(engine.applyControlCommand(controlCommandTrackValue(ControlCommandType::AdjustTrackPan, 1, 0.2)).ok(),
         "control command pan adjust");
  expectNear(engine.snapshot().mixer[1].pan, 0.0f, "control command pan value");
  expect(engine.applyControlCommand(controlCommandTrackValue(ControlCommandType::SetTrackLevel, 1, 0.5)).ok(),
         "control command level set");
  expectNear(engine.snapshot().mixer[1].level, 0.5f, "control command level set value");
  expect(engine.applyControlCommand(controlCommandTrackValue(ControlCommandType::AdjustTrackLevel, 1, 0.25)).ok(),
         "control command level adjust");
  expectNear(engine.snapshot().mixer[1].level, 0.75f, "control command level adjust value");

  expect(engine.applyControlCommand(controlCommandValue(ControlCommandType::SetDualMode, 1.0)).ok(),
         "control command enable dual");
  expect(engine.dualTape().enabled, "control command dual enabled");
  useless_taper::ControlCommand machineCommand;
  machineCommand.type = ControlCommandType::SetMachinePlay;
  machineCommand.machineId = 'A';
  machineCommand.value = 1.0;
  expect(engine.applyControlCommand(machineCommand).ok(), "control command machine play");
  expect(engine.dualTape().machines[0].isPlaying, "control command machine playing");
  machineCommand = {};
  machineCommand.type = ControlCommandType::SeekMachine;
  machineCommand.machineId = 'B';
  machineCommand.sample = 42;
  expect(engine.applyControlCommand(machineCommand).ok(), "control command machine seek");
  expect(engine.dualTape().activeMachineId == 'B' && engine.dualTape().machines[1].playheadSample == 42,
         "control command machine seek state");
  machineCommand = {};
  machineCommand.type = ControlCommandType::SetMachineSpeed;
  machineCommand.machineId = 'B';
  machineCommand.value = 2.0;
  expect(engine.applyControlCommand(machineCommand).ok(), "control command machine speed");
  expectNear(static_cast<float>(engine.dualTape().machines[1].speed), 2.0f, "control command machine speed value");
  machineCommand = {};
  machineCommand.type = ControlCommandType::SetMachineDirection;
  machineCommand.machineId = 'B';
  machineCommand.direction = -1;
  expect(engine.applyControlCommand(machineCommand).ok(), "control command machine direction");
  expect(engine.dualTape().machines[1].localDirection == -1, "control command machine direction value");
  machineCommand = {};
  machineCommand.type = ControlCommandType::SetMachineLoop;
  machineCommand.machineId = 'B';
  machineCommand.value = 1.0;
  machineCommand.sample = 10;
  machineCommand.endSample = 50;
  expect(engine.applyControlCommand(machineCommand).ok(), "control command machine loop");
  expect(engine.dualTape().machines[1].loopEnabled && engine.dualTape().machines[1].loopStartSample == 10 &&
             engine.dualTape().machines[1].loopEndSample == 50,
         "control command machine loop state");
  machineCommand = {};
  machineCommand.type = ControlCommandType::ToggleMachineLoop;
  machineCommand.machineId = 'B';
  expect(engine.applyControlCommand(machineCommand).ok(), "control command machine loop toggle");
  expect(!engine.dualTape().machines[1].loopEnabled, "control command machine loop disabled");
  expect(engine.applyControlCommand(machineCommand).ok(), "control command machine loop toggle restores previous");
  expect(engine.dualTape().machines[1].loopEnabled && engine.dualTape().machines[1].loopStartSample == 10 &&
             engine.dualTape().machines[1].loopEndSample == 50,
         "control command machine loop restores previous range");
  expect(engine.applyControlCommand(machineCommand).ok(), "control command machine loop toggle off again");
  expect(!engine.dualTape().machines[1].loopEnabled, "control command machine loop disabled again");
  machineCommand = {};
  machineCommand.type = ControlCommandType::StopMachine;
  machineCommand.machineId = 'A';
  expect(engine.applyControlCommand(machineCommand).ok(), "control command machine stop");
  expect(!engine.dualTape().machines[0].isPlaying, "control command machine stopped");
  machineCommand = {};
  machineCommand.type = ControlCommandType::SyncMachine;
  machineCommand.machineId = 'A';
  machineCommand.sourceMachineId = 'B';
  expect(engine.applyControlCommand(machineCommand).ok(), "control command machine sync");
  expect(engine.dualTape().machines[0].playheadSample == engine.dualTape().machines[1].playheadSample,
         "control command machine sync state");
  expect(engine.seekMachine('B', 20).ok(), "control command drift source seek");
  machineCommand = {};
  machineCommand.type = ControlCommandType::SetMachineDrift;
  machineCommand.machineId = 'A';
  machineCommand.sourceMachineId = 'B';
  machineCommand.sample = 7;
  expect(engine.applyControlCommand(machineCommand).ok(), "control command machine drift");
  expect(engine.dualTape().driftEnabled && engine.dualTape().driftOffsetSamples == 7,
         "control command machine drift state");
  expect(engine.dualTape().machines[0].playheadSample == 27, "control command machine drift target");
  machineCommand = {};
  machineCommand.type = ControlCommandType::ClearMachineDrift;
  expect(engine.applyControlCommand(machineCommand).ok(), "control command machine drift clear");
  expect(!engine.dualTape().driftEnabled, "control command machine drift cleared");
  expect(engine.applyControlCommand({ControlCommandType::SetDualMode}).ok(), "control command disable dual");
  expect(!engine.dualTape().enabled, "control command dual disabled");
  useless_taper::ControlCommand phaseCommand;
  phaseCommand.type = ControlCommandType::SetLivePhase;
  phaseCommand.value = 1.0;
  phaseCommand.livePhaseAssignment = LivePhaseAssignment::Normal;
  phaseCommand.livePhaseTarget = LivePhaseTarget::ReadSpeed;
  phaseCommand.phaseWaveform = PhaseWaveform::Sine;
  phaseCommand.valueA = 0.75;
  phaseCommand.valueB = 1.25;
  phaseCommand.cycleSamples = 64;
  phaseCommand.phaseSyncMode = 1;
  phaseCommand.rate = 0.5;
  phaseCommand.depth = 0.4;
  expect(engine.applyControlCommand(phaseCommand).ok(), "control command live phase set");
  expect(engine.phase().enabled && engine.phase().waveform == PhaseWaveform::Sine, "control command live phase state");
  expectNear(static_cast<float>(engine.phase().depth), 0.4f, "control command live phase depth");
  expect(engine.applyControlCommand({ControlCommandType::SetLivePhaseEnabled}).ok(), "control command live phase disable");
  expect(!engine.phase().enabled, "control command live phase disabled");
  phaseCommand = {};
  phaseCommand.type = ControlCommandType::SetLivePhaseAssignment;
  phaseCommand.livePhaseAssignment = LivePhaseAssignment::MachineA;
  expect(engine.applyControlCommand(phaseCommand).ok(), "control command live phase assignment");
  expect(engine.phase().assignment == LivePhaseAssignment::MachineA, "control command live phase assignment state");

  expect(engine.applyControlCommand({ControlCommandType::SelectTake, 0, takeId}).ok(), "control command select take");
  expect(engine.transport().selectedTakeId == takeId, "control command select take state");
  expect(engine.applyControlCommand({ControlCommandType::ToggleTakeSelection, 0, takeId}).ok(),
         "control command toggle take off");
  expect(engine.transport().selectedTakeId == 0, "control command toggle take off state");
  expect(engine.applyControlCommand({ControlCommandType::ToggleTakeSelection, 0, takeId}).ok(),
         "control command toggle take on");
  expect(engine.transport().selectedTakeId == takeId, "control command toggle take on state");
  expect(engine.seek(50).ok(), "control command toggle under playhead seek");
  expect(engine.applyControlCommand({ControlCommandType::ToggleRegionUnderPlayhead}).ok(),
         "control command toggle region under playhead");
  expect(engine.transport().selectedTakeId == 0, "control command toggle under playhead deselects selected take");
  expect(engine.applyControlCommand({ControlCommandType::ToggleRegionUnderPlayhead}).ok(),
         "control command toggle region under playhead again");
  expect(engine.transport().selectedTakeId == takeId, "control command toggle under playhead selects take");
  expect(engine.applyControlCommand(controlCommandValue(ControlCommandType::ApplyGainRegion, 0.5)).ok(),
         "control command gain region");
  expectNear(engine.renderTrack(0, 50, 1).left[0], 0.25f, "control command gain region renders");
  expect(engine.applyControlCommand({ControlCommandType::Lift}).ok(), "control command lift");
  expect(engine.snapshot().takes.empty(), "control command lift removes take");
  expect(engine.applyControlCommand({ControlCommandType::Drop}).ok(), "control command drop");
  expect(engine.snapshot().takes.size() == 1, "control command drop restores take");
  expect(engine.applyControlCommand({ControlCommandType::Undo}).ok(), "control command undo");
  expect(engine.snapshot().takes.empty(), "control command undo removes dropped take");
  expect(engine.applyControlCommand({ControlCommandType::Redo}).ok(), "control command redo");
  expect(engine.snapshot().takes.size() == 1, "control command redo restores dropped take");

  expect(engine.applyControlCommand({ControlCommandType::SelectTrack, 2}).ok(), "control command record select track");
  expect(engine.seek(80).ok(), "control command record seek");
  expect(engine.applyControlCommand({ControlCommandType::ToggleRecord}).ok(), "control command record start");
  expect(engine.transport().isRecording, "control command recording active");
  const float input[4] = {0.25f, 0.5f, 0.75f, 1.0f};
  expect(engine.recordInputBlock({input, nullptr, 4}).ok(), "control command record input");
  expect(engine.applyControlCommand({ControlCommandType::ToggleRecord}).ok(), "control command record stop");
  const auto recordSnap = engine.snapshot();
  expect(!engine.transport().isRecording, "control command recording stopped");
  expect(recordSnap.takes.size() == 2, "control command record creates take");
  expect(recordSnap.takes[1].track == 2, "control command record uses active track");
}

void testLiftAndDropSelectedTake() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 16, 50.0f);
  int takeId = 0;
  expect(engine.createTake(0, 10, 8, sourceId, 0, 8, &takeId).ok(), "create lift base take");
  expect(engine.selectTake(takeId).ok(), "select lift take");
  expect(engine.liftSelectedTake().ok(), "lift selected take");
  expect(engine.snapshot().takes.empty(), "lift removes take");
  expect(engine.seek(30).ok(), "seek drop point");
  int droppedId = 0;
  expect(engine.dropClipboardAtPlayhead(&droppedId).ok(), "drop clipboard");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 1, "drop creates one take");
  expect(snap.takes[0].id == droppedId, "drop id in snapshot");
  expect(snap.takes[0].startSample == 30, "drop start");
  expect(engine.transport().playheadSample == 38, "drop advances playhead");
  const auto rendered = engine.renderTrack(0, 28, 12);
  expectNear(rendered.left[4], 52.0f, "drop render after fade in");
  expectNear(rendered.left[7], 55.0f, "drop render before fade out");
}

void testDropReplacesOverlap() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 32, 10.0f);
  int baseId = 0;
  int clipId = 0;
  expect(engine.createTake(0, 20, 8, sourceId, 0, 8, &baseId).ok(), "create drop overlap base");
  expect(engine.createTake(0, 40, 8, sourceId, 8, 8, &clipId).ok(), "create drop overlap clip");
  expect(engine.selectTake(clipId).ok(), "select clip");
  expect(engine.liftSelectedTake().ok(), "lift clip");
  expect(engine.seek(24).ok(), "seek overlapping drop");
  int droppedId = 0;
  expect(engine.dropClipboardAtPlayhead(&droppedId).ok(), "drop overlap replaces covered tape");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 2, "drop overlap keeps left remainder and dropped take");
  expect(snap.takes[0].startSample == 20 && snap.takes[0].lengthSamples == 4, "drop overlap left remainder");
  expect(snap.takes[1].id == droppedId && snap.takes[1].startSample == 24 && snap.takes[1].lengthSamples == 8, "drop overlap inserted take");
}

void testDropMiddleSplitsCoveredTake() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 32, 0.0f);
  int baseId = 0;
  int clipId = 0;
  expect(engine.createTake(0, 0, 10, sourceId, 0, 10, &baseId).ok(), "create drop split base");
  expect(engine.createTake(0, 20, 3, sourceId, 20, 3, &clipId).ok(), "create drop split clip");
  expect(engine.selectTake(clipId).ok(), "select split clip");
  expect(engine.liftSelectedTake().ok(), "lift split clip");
  expect(engine.seek(4).ok(), "seek split drop point");
  int droppedId = 0;
  expect(engine.dropClipboardAtPlayhead(&droppedId).ok(), "drop splits middle of covered take");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 3, "drop middle split creates left drop right");
  expect(snap.takes[0].startSample == 0 && snap.takes[0].lengthSamples == 4, "drop middle split left");
  expect(snap.takes[1].id == droppedId && snap.takes[1].startSample == 4 && snap.takes[1].lengthSamples == 3, "drop middle split dropped");
  expect(snap.takes[2].startSample == 7 && snap.takes[2].lengthSamples == 3, "drop middle split right");
}

void testDropPreservesSourceMappingOnSplitRemainders() {
  Engine engine(48000, 48000 * 60);
  const int targetSource = addSource(engine, 64, 100.0f);
  const int clipSource = addSource(engine, 16, 200.0f);
  int targetId = 0;
  int clipId = 0;
  expect(engine.createTake(0, 0, 20, targetSource, 0, 40, &targetId).ok(), "drop mapping target varispeed");
  expect(engine.createTake(0, 40, 6, clipSource, 0, 6, &clipId).ok(), "drop mapping clip");
  expect(engine.selectTake(clipId).ok(), "drop mapping select clip");
  expect(engine.liftSelectedTake().ok(), "drop mapping lift clip");
  expect(engine.seek(8).ok(), "drop mapping seek");
  int droppedId = 0;
  expect(engine.dropClipboardAtPlayhead(&droppedId).ok(), "drop mapping drop");

  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 3, "drop mapping keeps left drop right");
  expect(snap.takes[0].startSample == 0 && snap.takes[0].lengthSamples == 8 &&
             snap.takes[0].sourceStartSample == 0 && snap.takes[0].sourceLengthSamples == 16,
         "drop mapping left metadata");
  expect(snap.takes[1].id == droppedId && snap.takes[1].startSample == 8 && snap.takes[1].lengthSamples == 6,
         "drop mapping inserted metadata");
  expect(snap.takes[2].startSample == 14 && snap.takes[2].lengthSamples == 6 &&
             snap.takes[2].sourceStartSample == 28 && snap.takes[2].sourceLengthSamples == 12,
         "drop mapping right metadata");

  expectNear(engine.renderTrack(0, 6, 1).left[0], 112.0f, "drop mapping left audio");
  expectNear(engine.renderTrack(0, 10, 1).left[0], 202.0f, "drop mapping inserted audio");
  expectNear(engine.renderTrack(0, 16, 1).left[0], 132.0f, "drop mapping right audio");
}

void testMultiEntryDropPreservesSourceMappingAcrossGaps() {
  Engine engine(48000, 48000 * 60);
  const int targetSource = addSource(engine, 80, 100.0f);
  const int clipSource = addSource(engine, 32, 200.0f);
  int targetId = 0;
  int clipA = 0;
  int clipB = 0;
  expect(engine.createTake(0, 0, 24, targetSource, 0, 48, &targetId).ok(), "multi drop mapping target");
  expect(engine.createTake(0, 40, 4, clipSource, 0, 4, &clipA).ok(), "multi drop mapping clip a");
  expect(engine.createTake(0, 48, 4, clipSource, 8, 4, &clipB).ok(), "multi drop mapping clip b");
  expect(engine.toggleTakeSelection(clipA).ok(), "multi drop mapping select a");
  expect(engine.toggleTakeSelection(clipB).ok(), "multi drop mapping select b");
  expect(engine.liftSelectedTake().ok(), "multi drop mapping lift");
  expect(engine.seek(4).ok(), "multi drop mapping seek");
  int droppedId = 0;
  expect(engine.dropClipboardAtPlayhead(&droppedId).ok(), "multi drop mapping drop");

  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 4, "multi drop mapping preserves separate clipboard entries");
  expect(snap.takes[0].startSample == 0 && snap.takes[0].lengthSamples == 4 &&
             snap.takes[0].sourceStartSample == 0 && snap.takes[0].sourceLengthSamples == 8,
         "multi drop mapping left metadata");
  expect(snap.takes[1].id == droppedId && snap.takes[1].startSample == 4 && snap.takes[1].lengthSamples == 4 &&
             snap.takes[1].sourceStartSample == 0 && snap.takes[1].sourceLengthSamples == 4,
         "multi drop mapping first clipboard entry metadata");
  expect(snap.takes[2].startSample == 12 && snap.takes[2].lengthSamples == 4 &&
             snap.takes[2].sourceStartSample == 8 && snap.takes[2].sourceLengthSamples == 4,
         "multi drop mapping second clipboard entry metadata");
  expect(snap.takes[3].startSample == 16 && snap.takes[3].lengthSamples == 8 &&
             snap.takes[3].sourceStartSample == 32 && snap.takes[3].sourceLengthSamples == 16,
         "multi drop mapping right metadata");

  expectNear(engine.renderTrack(0, 2, 1).left[0], 104.0f, "multi drop mapping left audio");
  expectNear(engine.renderTrack(0, 6, 1).left[0], 202.0f, "multi drop mapping first dropped audio");
  expectNear(engine.renderTrack(0, 10, 1).left[0], 0.0f, "multi drop mapping gap is cleared");
  expectNear(engine.renderTrack(0, 14, 1).left[0], 210.0f, "multi drop mapping second dropped audio");
  expectNear(engine.renderTrack(0, 22, 1).left[0], 144.0f, "multi drop mapping right audio");
}

void testAutoFadesOnEditedEdges() {
  Engine engine(48000, 48000 * 60);
  std::vector<float> left(256, 1.0f);
  std::vector<float> right(256, 1.0f);
  int sourceId = 0;
  int takeId = 0;
  expect(engine.createSource(left, right, &sourceId).ok(), "fade source");
  expect(engine.createTake(0, 0, 128, sourceId, 0, 128, &takeId).ok(), "fade base take");
  expect(engine.selectTake(takeId).ok(), "fade select");
  expect(engine.seek(64).ok(), "fade split point");
  int leftId = 0;
  int rightId = 0;
  expect(engine.splitSelectedAtPlayhead(&leftId, &rightId).ok(), "fade split");
  const auto snap = engine.snapshot();
  expect(snap.takes[0].fadeOutSamples > 0, "split left fade out");
  expect(snap.takes[1].fadeInSamples > 0, "split right fade in");
  expect(engine.renderTrack(0, 0, 1).left[0] == 1.0f, "outer edge unchanged");
  expect(engine.renderTrack(0, 63, 1).left[0] == 0.0f, "split left ends faded");
  expect(engine.renderTrack(0, 64, 1).left[0] == 0.0f, "split right starts faded");
}

void testDropUsesActiveTrack() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 16, 20.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 8, sourceId, 0, 8, &takeId).ok(), "create cross-track drop source take");
  expect(engine.selectTake(takeId).ok(), "select cross-track drop take");
  expect(engine.liftSelectedTake().ok(), "lift cross-track drop take");
  expect(engine.setActiveTrack(2).ok(), "set cross-track drop target");
  expect(engine.seek(12).ok(), "seek cross-track drop point");
  int droppedId = 0;
  expect(engine.dropClipboardAtPlayhead(&droppedId).ok(), "drop on active target track");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 1, "cross-track drop creates one take");
  expect(snap.takes[0].track == 2, "drop uses active track");
  expect(engine.renderTrack(0, 12, 8).left[0] == 0.0f, "original track remains empty after cross-track drop");
  expectNear(engine.renderTrack(2, 14, 1).left[0], 22.0f, "target track renders dropped audio after fade");
}

void testMultiSelectionLiftAndDrop() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 32, 30.0f);
  int takeA = 0;
  int takeB = 0;
  expect(engine.createTake(0, 0, 4, sourceId, 0, 4, &takeA).ok(), "multi lift take a");
  expect(engine.createTake(0, 8, 4, sourceId, 8, 4, &takeB).ok(), "multi lift take b");
  expect(engine.toggleTakeSelection(takeA).ok(), "multi lift select a");
  expect(engine.toggleTakeSelection(takeB).ok(), "multi lift select b");
  expect(engine.liftSelectedTake().ok(), "multi lift selected takes");
  expect(engine.snapshot().takes.empty(), "multi lift removes all selected takes");
  auto ui = engine.uiSnapshot();
  expect(ui.clipboardValid && ui.clipboardLengthSamples == 12, "multi lift clipboard preserves range length");

  expect(engine.setActiveTrack(2).ok(), "multi drop target track");
  expect(engine.seek(20).ok(), "multi drop point");
  int droppedId = 0;
  expect(engine.dropClipboardAtPlayhead(&droppedId).ok(), "multi drop selected range");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 2, "multi drop creates separate takes");
  expect(snap.takes[0].id == droppedId && snap.takes[0].track == 2 && snap.takes[0].startSample == 20 &&
             snap.takes[0].lengthSamples == 4,
         "multi drop first position");
  expect(snap.takes[1].track == 2 && snap.takes[1].startSample == 28 && snap.takes[1].lengthSamples == 4,
         "multi drop second position");
  expectNear(engine.renderTrack(2, 26, 1).left[0], 0.0f, "multi drop preserves gap as silence");
  expect(engine.transport().playheadSample == 32, "multi drop advances to range end");
}

void testMergeDropRendersClipboardToActiveTrack() {
  Engine engine(48000, 48000 * 60);
  std::vector<float> left(32, 0.0f);
  std::vector<float> right(32, 0.0f);
  for (int i = 0; i < 32; ++i) {
    left[static_cast<size_t>(i)] = static_cast<float>(i);
    right[static_cast<size_t>(i)] = static_cast<float>(i);
  }
  int sourceId = 0;
  int targetSourceId = 0;
  int takeA = 0;
  int takeB = 0;
  int targetTake = 0;
  expect(engine.createSource(left, right, &sourceId).ok(), "merge drop source");
  std::vector<float> targetLeft(24, 0.0f);
  std::vector<float> targetRight(24, 0.0f);
  for (int i = 0; i < 24; ++i) {
    targetLeft[static_cast<size_t>(i)] = 100.0f + static_cast<float>(i);
    targetRight[static_cast<size_t>(i)] = 100.0f + static_cast<float>(i);
  }
  expect(engine.createSource(targetLeft, targetRight, &targetSourceId).ok(), "merge drop target source");
  expect(engine.createTake(0, 0, 4, sourceId, 0, 4, &takeA).ok(), "merge drop take a");
  expect(engine.createTake(1, 8, 4, sourceId, 8, 4, &takeB).ok(), "merge drop take b");
  expect(engine.createTake(3, 20, 12, targetSourceId, 4, 12, &targetTake).ok(), "merge drop target bed");
  expect(engine.toggleTakeSelection(takeA).ok(), "merge drop select a");
  expect(engine.toggleTakeSelection(takeB).ok(), "merge drop select b");
  expect(engine.liftSelectedTake().ok(), "merge drop lift");
  expect(engine.setActiveTrack(3).ok(), "merge drop active track");
  expect(engine.seek(20).ok(), "merge drop playhead");
  int mergedId = 0;
  expect(engine.mergeDropClipboardAtPlayhead(&mergedId).ok(), "merge drop command");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 1, "merge drop creates one mixed take");
  expect(snap.takes[0].id == mergedId && snap.takes[0].track == 3, "merge drop target");
  expect(snap.takes[0].startSample == 20 && snap.takes[0].lengthSamples == 12, "merge drop preserves clipboard span");
  expect(engine.transport().playheadSample == 32, "merge drop advances playhead");
  const auto rendered = engine.renderTrack(3, 20, 12);
  expectNear(rendered.left[2], 108.0f, "merge drop overdubs first segment");
  expectNear(rendered.left[6], 110.0f, "merge drop keeps target speed in clipboard gap");
  expectNear(rendered.left[10], 124.0f, "merge drop overdubs second segment");
}

void testMergeDropPreservesTargetSpeedAroundPrintedSpan() {
  Engine engine(48000, 48000 * 60);
  const int clipSource = addSource(engine, 8, 1.0f);
  const int targetSource = addSource(engine, 64, 100.0f);
  int clipTake = 0;
  int targetTake = 0;
  expect(engine.createTake(0, 0, 8, clipSource, 0, 8, &clipTake).ok(), "merge speed clip take");
  expect(engine.createTake(3, 20, 40, targetSource, 10, 40, &targetTake).ok(), "merge speed target take");
  expect(engine.toggleTakeSelection(clipTake).ok(), "merge speed select clip");
  expect(engine.liftSelectedTake().ok(), "merge speed lift");
  expect(engine.setActiveTrack(3).ok(), "merge speed active track");
  expect(engine.seek(30).ok(), "merge speed playhead");
  int mergedId = 0;
  expect(engine.mergeDropClipboardAtPlayhead(&mergedId).ok(), "merge speed command");

  expectNear(engine.renderTrack(3, 28, 1).left[0], 118.0f, "merge speed left piece before printed span");
  expectNear(engine.renderTrack(3, 34, 1).left[0], 129.0f, "merge speed printed target plus clipboard");
  expectNear(engine.renderTrack(3, 44, 1).left[0], 134.0f, "merge speed right piece after printed span");
}

void testBounceToTrackUsesSelectedSourcesAndReplacesTarget() {
  Engine engine(48000, 100);
  const int sourceA = addSource(engine, 8, 1.0f);
  const int sourceB = addSource(engine, 8, 10.0f);
  const int sourceTarget = addSource(engine, 8, 100.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 8, sourceA, 0, 8, &takeId).ok(), "bounce source track 0");
  expect(engine.createTake(1, 0, 8, sourceB, 0, 8, &takeId).ok(), "bounce source track 1");
  expect(engine.createTake(2, 2, 4, sourceTarget, 0, 4, &takeId).ok(), "bounce target original");

  int bouncedId = 0;
  expect(engine.bounceToTrack(2, static_cast<uint8_t>((1 << 0) | (1 << 1)), 0, 8, &bouncedId).ok(), "bounce to target");
  const auto rendered = engine.renderTrack(2, 0, 8);
  expectNear(rendered.left[2], 1.0f + 2.0f + 10.0f + 2.0f, "bounce selected sources");
  expectNear(rendered.left[6], 1.0f + 6.0f + 10.0f + 6.0f, "bounce selected source later");

  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 3, "bounce replaces target with one region while preserving sources");
  expect(snap.transport.activeTrack == 2, "bounce keeps target active");
  expect(engine.undo().ok(), "undo bounce");
  const auto undoRendered = engine.renderTrack(2, 0, 8);
  expectNear(undoRendered.left[2], 100.0f, "undo bounce restores target");
}

void testResampleRuntimePrintsIndependentReadHead() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 20);
  int takeId = 0;
  expect(engine.createTake(0, 0, 20, sourceId, 0, 20, &takeId).ok(), "resample source take");
  expect(engine.seek(10).ok(), "resample seek target");
  expect(engine.beginResample(2).ok(), "begin resample");
  expect(engine.toggleResampleSourceTrack(0).ok(), "resample source track");
  expect(engine.setResampleReadHead(0.0).ok(), "resample read head");
  expect(engine.setResampleReadSpeed(2.0).ok(), "resample read speed");
  expect(engine.advanceResample(4).ok(), "advance resample");
  auto snap = engine.snapshot();
  expectNear(static_cast<float>(snap.resample.writeSample), 14.0f, "resample write head advances 1x");
  expectNear(static_cast<float>(snap.resample.readSample), 8.0f, "resample read head follows speed");
  int resampledId = 0;
  expect(engine.commitResample(&resampledId).ok(), "commit resample");
  const auto rendered = engine.renderTrack(2, 10, 4);
  expectNear(rendered.left[0], 0.0f, "resample first printed sample");
  expectNear(rendered.left[1], 2.0f, "resample speed second sample");
  expectNear(rendered.left[2], 4.0f, "resample speed third sample");
  expectNear(rendered.left[3], 6.0f, "resample speed fourth sample");
  expect(!engine.snapshot().resample.active, "resample inactive after commit");
}

void testResampleReverseSeekAndUndoPreserveTargetEdges() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 20);
  const int oldTarget = addSource(engine, 12, 100.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 20, sourceId, 0, 20, &takeId).ok(), "resample reverse source take");
  expect(engine.createTake(2, 8, 12, oldTarget, 0, 12, &takeId).ok(), "resample old target");
  expect(engine.seek(10).ok(), "resample reverse target start");
  expect(engine.beginResample(2).ok(), "begin reverse resample");
  expect(engine.toggleResampleSourceTrack(0).ok(), "reverse resample source");
  expect(engine.setResampleReadHead(8.0).ok(), "reverse resample read head");
  expect(engine.setResampleReadDirection(-1).ok(), "reverse resample direction");
  expect(engine.advanceResample(4).ok(), "advance reverse resample");
  int resampledId = 0;
  expect(engine.commitResample(&resampledId).ok(), "commit reverse resample");

  const auto rendered = engine.renderTrack(2, 8, 8);
  expectNear(rendered.left[0], 100.0f, "resample keeps left target edge");
  expectNear(rendered.left[1], 101.0f, "resample keeps second left edge");
  expectNear(rendered.left[2], 8.0f, "resample reverse first printed");
  expectNear(rendered.left[3], 7.0f, "resample reverse second printed");
  expectNear(rendered.left[4], 6.0f, "resample reverse third printed");
  expectNear(rendered.left[5], 5.0f, "resample reverse fourth printed");
  expectNear(rendered.left[6], 106.0f, "resample keeps right edge");
  expectNear(rendered.left[7], 107.0f, "resample keeps second right edge");

  expect(engine.undo().ok(), "undo resample");
  const auto undoRendered = engine.renderTrack(2, 8, 8);
  expectNear(undoRendered.left[0], 100.0f, "undo resample target restored first");
  expectNear(undoRendered.left[4], 104.0f, "undo resample target restored middle");
  expectNear(undoRendered.left[7], 107.0f, "undo resample target restored end");
  expect(engine.redo().ok(), "redo resample");
  const auto redoRendered = engine.renderTrack(2, 10, 4);
  expectNear(redoRendered.left[0], 8.0f, "redo resample printed first");
  expectNear(redoRendered.left[3], 5.0f, "redo resample printed last");
}

void testDualMachineResampleRoutingRules() {
  Engine engine(48000, 100);
  const int sourceA = addSource(engine, 40);
  const int sourceB = addSource(engine, 8, 200.0f);
  const int oldA = addSource(engine, 10, 50.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 40, sourceA, 0, 40, &takeId).ok(), "dual resample source A");
  expect(engine.createTake(2, 0, 8, sourceB, 0, 8, &takeId).ok(), "dual resample source B");
  expect(engine.createTake(1, 5, 10, oldA, 0, 10, &takeId).ok(), "dual resample old A target");
  expect(engine.setDualMode(true).ok(), "dual resample dual mode");
  expect(engine.seekMachine('A', 7).ok(), "dual resample target A seek");
  expect(engine.seekMachine('B', 0).ok(), "dual resample source B seek");
  expect(engine.beginResample(1).ok(), "dual begin resample A target");
  expect(engine.snapshot().resample.targetMachineId == 'A', "dual resample target machine from track");
  expect(engine.toggleResampleSourceTrack(2).ok(), "dual resample source B");
  expect(engine.toggleResampleSourceTrack(0).code == ErrorCode::InvalidState, "dual resample rejects mixed sources");
  expect(engine.advanceResample(4).ok(), "dual advance B to A");
  int resampledId = 0;
  expect(engine.commitResample(&resampledId).ok(), "dual commit B to A");
  const auto rendered = engine.renderTrack(1, 5, 8);
  expectNear(rendered.left[0], 50.0f, "dual resample keeps target left edge");
  expectNear(rendered.left[1], 51.0f, "dual resample keeps target second edge");
  expectNear(rendered.left[2], 200.0f, "dual resample prints B first");
  expectNear(rendered.left[5], 203.0f, "dual resample prints B last");
  expectNear(rendered.left[6], 56.0f, "dual resample keeps right edge");
  expect(engine.snapshot().dualTape.activeMachineId == 'A', "dual resample activates target machine");
  expect(engine.snapshot().dualTape.machines[0].playheadSample == 11, "dual resample advances target write head");
}

void testImportAudioToTrackCreatesTakeAndReplacesOverlap() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 8, 9.0f);
  int takeId = 0;
  expect(engine.createTake(0, 10, 8, sourceId, 0, 8, &takeId).ok(), "import base take");

  useless_taper::StereoBuffer audio;
  audio.left = {1.0f, 2.0f, 3.0f};
  audio.right = {4.0f, 5.0f, 6.0f};
  int importedId = 0;
  expect(engine.importAudioToTrack(audio, 0, 12, true, &importedId).ok(), "import audio replaces overlap");
  expect(importedId > 0, "import returns take id");

  const auto rendered = engine.renderTrack(0, 10, 8);
  const useless_taper::StereoBuffer expected{{9.0f, 10.0f, 1.0f, 2.0f, 3.0f, 14.0f, 15.0f, 16.0f},
                                             {-9.0f, -10.0f, 4.0f, 5.0f, 6.0f, -14.0f, -15.0f, -16.0f}};
  expectBuffersNear(rendered, expected, "import replaces only covered span");
  expect(engine.transport().selectedTakeId == 0, "import leaves take unselected");
  expect(engine.transport().playheadSample == 15, "import advances playhead to end");

  expect(engine.undo().ok(), "undo import");
  const auto restored = engine.renderTrack(0, 10, 8);
  const useless_taper::StereoBuffer restoredExpected{{9.0f, 10.0f, 11.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f},
                                                    {-9.0f, -10.0f, -11.0f, -12.0f, -13.0f, -14.0f, -15.0f, -16.0f}};
  expectBuffersNear(restored, restoredExpected, "undo import restores original audio");
}

void testImportAudioToTrackCanRefuseOverlap() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 4, 3.0f);
  int takeId = 0;
  expect(engine.createTake(1, 20, 4, sourceId, 0, 4, &takeId).ok(), "import refuse base take");

  useless_taper::StereoBuffer audio;
  audio.left = {1.0f, 2.0f};
  audio.right = {1.0f, 2.0f};
  int importedId = 0;
  expect(engine.importAudioToTrack(audio, 1, 22, false, &importedId).code == ErrorCode::OverlapDetected,
         "import can refuse overlap");
  expect(importedId == 0, "failed import leaves id unset");
  const auto rendered = engine.renderTrack(1, 20, 4);
  const useless_taper::StereoBuffer expected{{3.0f, 4.0f, 5.0f, 6.0f}, {-3.0f, -4.0f, -5.0f, -6.0f}};
  expectBuffersNear(rendered, expected, "failed import leaves tape unchanged");
}

void testImportAudioToTrackUsesTenMinuteDefaultTape() {
  Engine engine;
  useless_taper::StereoBuffer audio;
  audio.left.resize(static_cast<size_t>(48000 * 8 * 60), 0.0f);
  audio.right.resize(audio.left.size(), 0.0f);

  int importedId = 0;
  expect(engine.importAudioToTrack(audio, 0, 0, true, &importedId).ok(), "eight minute import fits ten minute default tape");

  audio.left.resize(static_cast<size_t>(48000 * 11 * 60), 0.0f);
  audio.right.resize(audio.left.size(), 0.0f);
  importedId = 0;
  expect(engine.importAudioToTrack(audio, 0, 0, true, &importedId).code == ErrorCode::InvalidArgument,
         "eleven minute import exceeds ten minute default tape");
}

void testWaveformForTakeViewUsesVisibleRangeAndBinCount() {
  Engine engine(48000, 100);
  std::vector<float> left(100, 0.0f);
  std::vector<float> right(100, 0.0f);
  left[20] = 0.25f;
  left[50] = 0.75f;
  right[70] = -1.0f;
  int sourceId = 0;
  expect(engine.createSource(left, right, &sourceId).ok(), "waveform view source");
  int takeId = 0;
  expect(engine.createTake(0, 0, 100, sourceId, 0, 100, &takeId).ok(), "waveform view take");

  std::vector<float> peaks;
  expect(engine.waveformForTakeView(takeId, 40, 40, 4, &peaks).ok(), "waveform view request");
  expect(peaks.size() == 4, "waveform view bin count");
  expectNear(peaks[0], 0.0f, "waveform view first empty bin");
  expectNear(peaks[1], 0.75f, "waveform view visible middle peak");
  expectNear(peaks[3], 1.0f, "waveform view visible right peak");
}

void testLoadAudioFileAsStereoReadsWav() {
  const std::string path = "build/cpp_tests/import_fixture.wav";
  writeStereoPcm16Wav(path, {0, 32767, 16384, -16384, -32768, 0, 8192, -8192}, 48000);

  useless_taper::StereoBuffer audio;
  expect(loadAudioFileAsStereo(path, 48000, &audio).ok(), "load wav through portable audio loader");
  expect(audio.left.size() == 4, "loaded wav frame count");
  expect(audio.right.size() == 4, "loaded wav right count");
  expectNear(audio.left[0], 0.0f, "wav left first");
  expectNear(audio.right[0], 32767.0f / 32768.0f, "wav right first");
  expectNear(audio.left[1], 16384.0f / 32768.0f, "wav left second");
  expectNear(audio.right[1], -16384.0f / 32768.0f, "wav right second");
}

void testLoadAudioFileAsStereoRejectsMissingFile() {
  useless_taper::StereoBuffer audio;
  expect(loadAudioFileAsStereo("build/cpp_tests/does_not_exist.wav", 48000, &audio).code == ErrorCode::InvalidArgument,
         "missing audio file is rejected");
  expect(audio.left.empty() && audio.right.empty(), "failed load keeps output empty");
}

void testResampleReplaceRecordDoesNotAddOldTarget() {
  Engine engine(48000, 100);
  const int sourceTarget = addSource(engine, 8, 100.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 8, sourceTarget, 0, 8, &takeId).ok(), "resample target original");

  const float input[] = {1.0f, 2.0f, 3.0f, 4.0f};
  expect(engine.startRecordReplacing(0, 2).ok(), "start replacing record");
  expect(engine.recordInputBlock({input, input, 4}).ok(), "replacing record input");
  int printedId = 0;
  expect(engine.stopRecord(&printedId).ok(), "stop replacing record");

  const auto rendered = engine.renderTrack(0, 0, 8);
  expectNear(rendered.left[0], 100.0f, "replace keeps left edge");
  expectNear(rendered.left[2], 1.0f, "replace does not add old target");
  expectNear(rendered.left[5], 4.0f, "replace region last");
  expectNear(rendered.left[6], 106.0f, "replace keeps right edge");
}

void testToggleTakeSelectionAccumulatesAcrossTracks() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 32, 0.0f);
  int takeA = 0;
  int takeB = 0;
  int takeC = 0;
  expect(engine.createTake(1, 0, 4, sourceId, 0, 4, &takeA).ok(), "multi select take a");
  expect(engine.createTake(1, 8, 4, sourceId, 4, 4, &takeB).ok(), "multi select take b");
  expect(engine.createTake(2, 0, 4, sourceId, 8, 4, &takeC).ok(), "multi select take c");

  expect(engine.toggleTakeSelection(takeA).ok(), "toggle select a");
  expect(engine.toggleTakeSelection(takeB).ok(), "toggle add b");
  auto ui = engine.uiSnapshot();
  int selectedOnTrackOne = 0;
  for (int i = 0; i < ui.takeCount; ++i) {
    if (ui.takes[static_cast<size_t>(i)].track == 1 && ui.takes[static_cast<size_t>(i)].selected) {
      ++selectedOnTrackOne;
    }
  }
  expect(selectedOnTrackOne == 2, "same-track selections accumulate");

  expect(engine.toggleTakeSelection(takeC).ok(), "toggle different track accumulates");
  ui = engine.uiSnapshot();
  int selectedTotal = 0;
  for (int i = 0; i < ui.takeCount; ++i) {
    if (ui.takes[static_cast<size_t>(i)].selected) {
      ++selectedTotal;
    }
  }
  expect(selectedTotal == 3, "different-track selection stays cumulative");
}

void testSlideSelectionClampsAtNeighboringRegions() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 64, 0.0f);
  int moving = 0;
  int blocker = 0;
  expect(engine.createTake(0, 0, 4, sourceId, 0, 4, &moving).ok(), "slide moving take");
  expect(engine.createTake(0, 10, 4, sourceId, 10, 4, &blocker).ok(), "slide blocker take");
  expect(engine.toggleTakeSelection(moving).ok(), "select moving take");
  expect(engine.seek(2).ok(), "set playhead before slide");
  expect(engine.slideSelection(20).ok(), "slide clamps right");
  auto snap = engine.snapshot();
  expect(snap.takes[0].id == moving && snap.takes[0].startSample == 6, "slide stops at right blocker");
  expect(engine.transport().playheadSample == 2, "slide does not move playhead");
  expect(engine.slideSelection(-20).ok(), "slide clamps left");
  snap = engine.snapshot();
  expect(snap.takes[0].id == moving && snap.takes[0].startSample == 0, "slide stops at tape start");
}

void testSlideGestureUndoRestoresOriginalPosition() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 64, 0.0f);
  int moving = 0;
  expect(engine.createTake(0, 20, 10, sourceId, 0, 10, &moving).ok(), "slide gesture moving take");
  expect(engine.toggleTakeSelection(moving).ok(), "select slide gesture take");
  expect(engine.seek(5).ok(), "slide gesture playhead");
  expect(engine.beginSlideGesture().ok(), "begin slide gesture");
  expect(engine.slideSelection(3).ok(), "slide gesture first step");
  expect(engine.slideSelection(4).ok(), "slide gesture second step");
  expect(engine.slideSelection(-2).ok(), "slide gesture third step");
  expect(engine.endSlideGesture().ok(), "end slide gesture");
  auto snap = engine.snapshot();
  expect(snap.takes[0].startSample == 25, "slide gesture applies all movement");
  expect(engine.transport().playheadSample == 5, "slide gesture leaves playhead stable");
  expect(engine.undo().ok(), "undo slide gesture");
  snap = engine.snapshot();
  expect(snap.takes[0].startSample == 20, "undo slide gesture restores original start");
  expect(engine.transport().playheadSample == 5, "undo slide gesture keeps playhead stable");
}

void testSlideSelectionSupportsMultitrackSelection() {
  Engine engine(48000, 200);
  const int sourceId = addSource(engine, 64, 0.0f);
  int takeA = 0;
  int takeB = 0;
  int blocker = 0;
  expect(engine.createTake(0, 20, 6, sourceId, 0, 6, &takeA).ok(), "multitrack slide take A");
  expect(engine.createTake(2, 40, 6, sourceId, 10, 6, &takeB).ok(), "multitrack slide take B");
  expect(engine.createTake(2, 55, 6, sourceId, 20, 6, &blocker).ok(), "multitrack slide blocker");
  expect(engine.toggleTakeSelection(takeA).ok(), "multitrack slide select A");
  expect(engine.toggleTakeSelection(takeB).ok(), "multitrack slide select B");
  expect(engine.beginSlideGesture().ok(), "multitrack slide begin");
  expect(engine.slideSelection(20).ok(), "multitrack slide move");
  expect(engine.endSlideGesture().ok(), "multitrack slide end");
  const auto snap = engine.snapshot();
  const useless_taper::TakeSnapshot* movedA = nullptr;
  const useless_taper::TakeSnapshot* movedB = nullptr;
  for (const auto& take : snap.takes) {
    if (take.id == takeA) {
      movedA = &take;
    } else if (take.id == takeB) {
      movedB = &take;
    }
  }
  expect(movedA != nullptr && movedA->startSample == 29, "multitrack slide moves A by shared clamped delta");
  expect(movedB != nullptr && movedB->startSample == 49, "multitrack slide moves B by shared clamped delta");
  expect(engine.undo().ok(), "multitrack slide undo");
  const auto undone = engine.snapshot();
  const useless_taper::TakeSnapshot* undoA = nullptr;
  const useless_taper::TakeSnapshot* undoB = nullptr;
  for (const auto& take : undone.takes) {
    if (take.id == takeA) {
      undoA = &take;
    } else if (take.id == takeB) {
      undoB = &take;
    }
  }
  expect(undoA != nullptr && undoA->startSample == 20, "multitrack slide undo restores A");
  expect(undoB != nullptr && undoB->startSample == 40, "multitrack slide undo restores B");
}

void testJoinSourceContiguousAdjacentTakes() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 32, 100.0f);
  int leftId = 0;
  int rightId = 0;
  expect(engine.createTake(0, 10, 8, sourceId, 0, 8, &leftId).ok(), "join left take");
  expect(engine.createTake(0, 18, 8, sourceId, 8, 8, &rightId).ok(), "join right take");
  expect(engine.toggleTakeSelection(leftId).ok(), "single join selection");
  int rejectedId = 0;
  expect(engine.joinSelectedTake(&rejectedId).code == ErrorCode::JoinNotPossible, "join needs at least two selected takes");
  expect(engine.toggleTakeSelection(leftId).ok(), "clear single join selection");
  expect(engine.toggleTakeSelection(leftId).ok(), "select left join take");
  expect(engine.toggleTakeSelection(rightId).ok(), "select right join take");
  int joinedId = 0;
  expect(engine.joinSelectedTake(&joinedId).ok(), "join selected adjacent takes");
  expect(joinedId == leftId, "join keeps left id");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 1, "join leaves one take");
  expect(snap.takes[0].startSample == 10 && snap.takes[0].lengthSamples == 16, "join range");
  const auto rendered = engine.renderTrack(0, 10, 16);
  expectNear(rendered.left[0], 100.0f, "join render first");
  expectNear(rendered.left[15], 115.0f, "join render last");
}

void testJoinRendersNonContiguousSource() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 32, 100.0f);
  int leftId = 0;
  int rightId = 0;
  expect(engine.createTake(0, 10, 8, sourceId, 0, 8, &leftId).ok(), "rendered join left take");
  expect(engine.createTake(0, 18, 8, sourceId, 12, 8, &rightId).ok(), "rendered join right take");
  expect(engine.toggleTakeSelection(leftId).ok(), "select rendered join left take");
  expect(engine.toggleTakeSelection(rightId).ok(), "select rendered join right take");
  int joinedId = 0;
  expect(engine.joinSelectedTake(&joinedId).ok(), "rendered join succeeds");
  auto snap = engine.snapshot();
  expect(snap.takes.size() == 1, "rendered join leaves one take");
  expect(snap.takes[0].id == joinedId, "rendered join creates new take");
  expect(snap.takes[0].startSample == 10 && snap.takes[0].lengthSamples == 16, "rendered join range");
  const auto rendered = engine.renderTrack(0, 10, 16);
  expectNear(rendered.left[0], 100.0f, "rendered join first left");
  expectNear(rendered.left[7], 107.0f, "rendered join left end");
  expectNear(rendered.left[8], 112.0f, "rendered join right start");
  expectNear(rendered.left[15], 119.0f, "rendered join right end");
  expect(engine.undo().ok(), "undo rendered join");
  snap = engine.snapshot();
  expect(snap.takes.size() == 2, "undo rendered join restores two takes");
  expect(engine.redo().ok(), "redo rendered join");
  expect(engine.snapshot().takes.size() == 1, "redo rendered join restores one take");
}

void testReverseSelectedTakeRendersUndoRedo() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 16, 0.0f);
  int takeId = 0;
  expect(engine.createTake(0, 10, 8, sourceId, 0, 8, &takeId).ok(), "reverse selected base take");
  expect(engine.selectTake(takeId).ok(), "reverse selected select");
  int reversedId = 0;
  expect(engine.reverseSelectedTake(&reversedId).ok(), "reverse selected take");
  expect(reversedId > takeId, "reverse selected creates rendered take");
  const auto reversed = engine.renderTrack(0, 10, 8);
  for (int i = 0; i < 8; ++i) {
    expectNear(reversed.left[static_cast<size_t>(i)], static_cast<float>(7 - i), "reverse selected left");
    expectNear(reversed.right[static_cast<size_t>(i)], -static_cast<float>(7 - i), "reverse selected right");
  }
  expect(engine.snapshot().takes.size() == 1, "reverse selected leaves one take");
  expect(engine.undo().ok(), "undo reverse selected");
  const auto undoRendered = engine.renderTrack(0, 10, 8);
  for (int i = 0; i < 8; ++i) {
    expectNear(undoRendered.left[static_cast<size_t>(i)], static_cast<float>(i), "undo reverse selected left");
  }
  expect(engine.redo().ok(), "redo reverse selected");
  const auto redoRendered = engine.renderTrack(0, 10, 8);
  expectNear(redoRendered.left[0], 7.0f, "redo reverse selected first");
  expectNear(redoRendered.left[7], 0.0f, "redo reverse selected last");
}

void testReverseSelectedTakeRendersVarispeedMapping() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 16, 0.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 4, sourceId, 0, 8, &takeId).ok(), "reverse varispeed base");
  expect(engine.selectTake(takeId).ok(), "reverse varispeed select");
  int reversedId = 0;
  expect(engine.reverseSelectedTake(&reversedId).ok(), "reverse varispeed selected");
  const auto rendered = engine.renderTrack(0, 0, 4);
  expectNear(rendered.left[0], 6.0f, "reverse varispeed sample 0");
  expectNear(rendered.left[1], 4.0f, "reverse varispeed sample 1");
  expectNear(rendered.left[2], 2.0f, "reverse varispeed sample 2");
  expectNear(rendered.left[3], 0.0f, "reverse varispeed sample 3");
}

void testReverseSelectedTakeUsesTransportSelectedTakeFallback() {
  Engine engine(48000, 100);
  const float input[] = {1.0f, 2.0f, 3.0f, 4.0f};
  expect(engine.startRecord(0, 10).ok(), "reverse recorded fallback start");
  expect(engine.recordInputBlock({input, input, 4}).ok(), "reverse recorded fallback input");
  int recordedId = 0;
  expect(engine.stopRecord(&recordedId).ok(), "reverse recorded fallback stop");
  expect(engine.transport().selectedTakeId == 0, "recording leaves take unselected");
  expect(engine.selectTake(recordedId).ok(), "select recorded take before reverse");
  int reversedId = 0;
  expect(engine.reverseSelectedTake(&reversedId).ok(), "reverse uses selectedTakeId fallback");
  const auto rendered = engine.renderTrack(0, 10, 4);
  expectNear(rendered.left[0], 4.0f, "reverse recorded fallback sample 0");
  expectNear(rendered.left[3], 1.0f, "reverse recorded fallback sample 3");
}

void testReverseSelectedTakesKeepsRegionsSeparate() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 32, 0.0f);
  int takeA = 0;
  int takeB = 0;
  expect(engine.createTake(0, 0, 4, sourceId, 0, 4, &takeA).ok(), "reverse separate take a");
  expect(engine.createTake(0, 8, 4, sourceId, 8, 4, &takeB).ok(), "reverse separate take b");
  expect(engine.toggleTakeSelection(takeA).ok(), "reverse separate select a");
  expect(engine.toggleTakeSelection(takeB).ok(), "reverse separate select b");
  int reversedId = 0;
  expect(engine.reverseSelectedTake(&reversedId).ok(), "reverse separate selected takes");
  const auto snap = engine.snapshot();
  expect(snap.takes.size() == 2, "reverse separate keeps two regions");
  expect(snap.takes[0].startSample == 0 && snap.takes[0].lengthSamples == 4, "reverse separate first region");
  expect(snap.takes[1].startSample == 8 && snap.takes[1].lengthSamples == 4, "reverse separate second region");
  const auto rendered = engine.renderTrack(0, 0, 12);
  expectNear(rendered.left[0], 3.0f, "reverse separate first sample");
  expectNear(rendered.left[3], 0.0f, "reverse separate first end");
  expectNear(rendered.left[4], 0.0f, "reverse separate gap start");
  expectNear(rendered.left[7], 0.0f, "reverse separate gap end");
  expectNear(rendered.left[8], 11.0f, "reverse separate second sample");
  expectNear(rendered.left[11], 8.0f, "reverse separate second end");
  expect(engine.undo().ok(), "undo reverse separate");
  expect(engine.snapshot().takes.size() == 2, "undo reverse separate restores two");
  const auto undoRendered = engine.renderTrack(0, 0, 12);
  expectNear(undoRendered.left[0], 0.0f, "undo reverse separate first");
  expectNear(undoRendered.left[8], 8.0f, "undo reverse separate second");
}

void testReverseManyGridSplitRegionsDoesNotOverflow() {
  Engine engine(100, 1000);
  TapeGrid grid;
  grid.bpm = 120.0;
  grid.beatsPerBar = 4;
  grid.mode = GridMode::Beat;
  expect(engine.setTapeGrid(0, grid).ok(), "reverse many set grid");
  const int sourceId = addSource(engine, 192, 0.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 192, sourceId, 0, 192, &takeId).ok(), "reverse many base take");
  expect(engine.selectTake(takeId).ok(), "reverse many select base");
  expect(engine.splitSelectedByGridDivision(32).ok(), "reverse many split 32nds");
  expect(engine.snapshot().takes.size() == 32, "reverse many split creates 32 regions");

  int reversedId = 0;
  expect(engine.reverseSelectedTake(&reversedId).ok(), "reverse many selected regions");
  expect(engine.snapshot().takes.size() == 32, "reverse many keeps region count");
  expect(engine.undo().ok(), "undo reverse many");
  expect(engine.snapshot().takes.size() == 32, "undo reverse many restores split regions");
}

void testReverseSelectedTakeRejectsMultitrackSelection() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 16, 0.0f);
  int takeA = 0;
  int takeB = 0;
  expect(engine.createTake(0, 0, 4, sourceId, 0, 4, &takeA).ok(), "reverse multitrack take a");
  expect(engine.createTake(1, 0, 4, sourceId, 4, 4, &takeB).ok(), "reverse multitrack take b");
  expect(engine.toggleTakeSelection(takeA).ok(), "reverse multitrack select a");
  expect(engine.toggleTakeSelection(takeB).ok(), "reverse multitrack select b");
  const auto before = engine.renderMix(0, 8);
  int reversedId = 0;
  expect(engine.reverseSelectedTake(&reversedId).code == ErrorCode::InvalidArgument, "reverse rejects multitrack");
  expectBuffersNear(engine.renderMix(0, 8), before, "reverse multitrack keeps audio");
}

void testTrackMixerConvenienceSettersValidateAndRender() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 8, 10.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 4, sourceId, 0, 4, &takeId).ok(), "mixer setters take");

  expect(engine.setTrackLevel(0, 0.5f).ok(), "set track level");
  expect(engine.setTrackPan(0, 1.5f).ok(), "set track pan clamps");
  const auto panned = engine.renderMix(0, 1);
  expectNear(panned.left[0], 0.0f, "track pan hard right left");
  expectNear(panned.right[0], -5.0f, "track pan hard right right");

  expect(engine.setTrackMute(0, true).ok(), "set track mute");
  expectNear(engine.renderMix(0, 1).right[0], 0.0f, "muted track is silent");
  expect(engine.setTrackMute(0, false).ok(), "unset track mute");
  expect(engine.setTrackSolo(1, true).ok(), "set other track solo");
  expectNear(engine.renderMix(0, 1).right[0], 0.0f, "non-soloed track is silent");

  TrackMixer invalid;
  invalid.level = -1.0f;
  expect(engine.setTrackMixer(0, invalid).code == ErrorCode::InvalidArgument, "reject negative mixer level");
  expect(engine.setTrackLevel(0, -0.1f).code == ErrorCode::InvalidArgument, "reject negative track level");
}

void testApplyGainToSelectedTakeRendersUndoRedo() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 16, 0.0f);
  int takeId = 0;
  expect(engine.createTake(0, 10, 8, sourceId, 0, 8, &takeId).ok(), "gain selected base take");
  expect(engine.selectTake(takeId).ok(), "gain selected select");

  int gainedId = 0;
  expect(engine.applyGainToSelectedTake(2.0f, &gainedId).ok(), "apply selected gain");
  expect(gainedId > takeId, "gain creates rendered take");
  const auto gained = engine.renderTrack(0, 10, 8);
  expectNear(gained.left[0], 0.0f, "gain selected first");
  expectNear(gained.left[7], 14.0f, "gain selected last");
  expectNear(gained.right[7], -14.0f, "gain selected right");
  expect(engine.snapshot().takes.size() == 1, "gain selected leaves one take");

  expect(engine.undo().ok(), "undo selected gain");
  const auto undone = engine.renderTrack(0, 10, 8);
  expectNear(undone.left[7], 7.0f, "undo selected gain restores audio");
  expect(engine.redo().ok(), "redo selected gain");
  expectNear(engine.renderTrack(0, 10, 8).left[7], 14.0f, "redo selected gain reapplies audio");
}

void testNormalizeSelectedTakeRendersTargetPeak() {
  Engine engine(48000, 100);
  std::vector<float> left{0.1f, -0.25f, 0.5f, -0.2f};
  std::vector<float> right{-0.2f, 0.3f, -0.4f, 0.1f};
  int sourceId = 0;
  expect(engine.createSource(left, right, &sourceId).ok(), "normalize source");
  int takeId = 0;
  expect(engine.createTake(0, 4, 4, sourceId, 0, 4, &takeId).ok(), "normalize take");
  expect(engine.selectTake(takeId).ok(), "normalize select");

  int normalizedId = 0;
  float appliedGain = 0.0f;
  float peak = 0.0f;
  expect(engine.normalizeSelectedTake(1.0f, &normalizedId, &appliedGain, &peak).ok(), "normalize selected take");
  expectNear(peak, 0.5f, "normalize reports peak");
  expectNear(appliedGain, 2.0f, "normalize reports gain");
  const auto normalized = engine.renderTrack(0, 4, 4);
  expectNear(normalized.left[2], 1.0f, "normalize reaches target peak");
  expectNear(normalized.right[2], -0.8f, "normalize scales right channel");
  expect(engine.undo().ok(), "undo normalize");
  expectNear(engine.renderTrack(0, 4, 4).left[2], 0.5f, "undo normalize restores audio");
}

void testNormalizeSelectedTakeRejectsSilence() {
  Engine engine(48000, 100);
  std::vector<float> silence(4, 0.0f);
  int sourceId = 0;
  expect(engine.createSource(silence, silence, &sourceId).ok(), "silent normalize source");
  int takeId = 0;
  expect(engine.createTake(0, 0, 4, sourceId, 0, 4, &takeId).ok(), "silent normalize take");
  expect(engine.selectTake(takeId).ok(), "silent normalize select");
  int normalizedId = 0;
  expect(engine.normalizeSelectedTake(1.0f, &normalizedId).code == ErrorCode::InvalidState, "normalize rejects silence");
  expect(engine.snapshot().takes.size() == 1, "failed normalize keeps take");
}

void testUndoRedoRecordFirstTake() {
  Engine engine(48000, 48000 * 60);
  const float input[] = {1.0f, 2.0f, 3.0f};
  expect(engine.startRecord(0, 10).ok(), "undo record start");
  expect(engine.recordInputBlock({input, input, 3}).ok(), "undo record input");
  int takeId = 0;
  expect(engine.stopRecord(&takeId).ok(), "undo record stop");
  expect(engine.snapshot().takes.size() == 1, "record creates take before undo");
  expect(engine.undo().ok(), "undo record");
  expect(engine.snapshot().takes.empty(), "undo record removes take");
  expect(engine.renderTrack(0, 10, 3).left[0] == 0.0f, "undo record removes audio from timeline");
  expect(engine.redo().ok(), "redo record");
  expect(engine.snapshot().takes.size() == 1, "redo record restores take");
  const auto rendered = engine.renderTrack(0, 10, 3);
  expectNear(rendered.left[2], 3.0f, "redo record restores audio");
}

void testUndoRedoSplit() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 20, 10.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 10, sourceId, 0, 10, &takeId).ok(), "undo split base");
  expect(engine.selectTake(takeId).ok(), "undo split select");
  expect(engine.seek(4).ok(), "undo split seek");
  int leftId = 0;
  int rightId = 0;
  expect(engine.splitSelectedAtPlayhead(&leftId, &rightId).ok(), "split before undo");
  expect(engine.snapshot().takes.size() == 2, "split before undo creates two");
  expect(engine.undo().ok(), "undo split");
  auto snap = engine.snapshot();
  expect(snap.takes.size() == 1 && snap.takes[0].lengthSamples == 10, "undo split restores one take");
  expect(engine.redo().ok(), "redo split");
  snap = engine.snapshot();
  expect(snap.takes.size() == 2, "redo split restores two takes");
}

void testUndoRedoLiftDropAndJoin() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 32, 100.0f);
  int leftId = 0;
  int rightId = 0;
  expect(engine.createTake(0, 0, 8, sourceId, 0, 8, &leftId).ok(), "undo join left");
  expect(engine.createTake(0, 8, 8, sourceId, 8, 8, &rightId).ok(), "undo join right");

  expect(engine.toggleTakeSelection(leftId).ok(), "select left for join undo");
  expect(engine.toggleTakeSelection(rightId).ok(), "select right for join undo");
  int joinedId = 0;
  expect(engine.joinSelectedTake(&joinedId).ok(), "join before undo");
  expect(engine.snapshot().takes.size() == 1, "join before undo leaves one");
  expect(engine.undo().ok(), "undo join");
  expect(engine.snapshot().takes.size() == 2, "undo join restores two");
  expect(engine.redo().ok(), "redo join");
  expect(engine.snapshot().takes.size() == 1, "redo join leaves one");

  expect(engine.selectTake(joinedId).ok(), "select joined for lift");
  expect(engine.liftSelectedTake().ok(), "lift before undo");
  expect(engine.snapshot().takes.empty(), "lift removes take before undo");
  expect(engine.undo().ok(), "undo lift");
  expect(engine.snapshot().takes.size() == 1, "undo lift restores take");

  expect(engine.selectTake(joinedId).ok(), "select joined for drop");
  expect(engine.liftSelectedTake().ok(), "lift before drop");
  expect(engine.seek(20).ok(), "seek drop undo");
  int droppedId = 0;
  expect(engine.dropClipboardAtPlayhead(&droppedId).ok(), "drop before undo");
  expect(engine.snapshot().takes.size() == 1, "drop creates one take before undo");
  expect(engine.undo().ok(), "undo drop");
  expect(engine.snapshot().takes.empty(), "undo drop removes dropped take and returns to lifted state");
  expect(engine.redo().ok(), "redo drop");
  expect(engine.snapshot().takes.size() == 1, "redo drop restores dropped take");
}

void testRedoInvalidatedByNewDelta() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 32, 0.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 12, sourceId, 0, 12, &takeId).ok(), "redo invalid base");
  expect(engine.selectTake(takeId).ok(), "redo invalid select");
  expect(engine.seek(4).ok(), "redo invalid split seek");
  int leftId = 0;
  int rightId = 0;
  expect(engine.splitSelectedAtPlayhead(&leftId, &rightId).ok(), "redo invalid split");
  expect(engine.undo().ok(), "undo before redo invalidation");
  expect(engine.snapshot().canRedo, "can redo before new delta");
  expect(engine.selectTake(takeId).ok(), "redo invalid select again");
  expect(engine.liftSelectedTake().ok(), "new delta clears redo");
  expect(!engine.snapshot().canRedo, "new delta invalidates redo");
  expect(engine.redo().code == ErrorCode::RedoEmpty, "redo empty after invalidation");
}

void testLoopEditingAndTakeClickBehaviorLiveInEngine() {
  Engine engine(100, 1000);
  expect(engine.seek(120).ok(), "loop engine seek");
  expect(engine.toggleLoop().ok(), "loop engine toggle on");
  auto snap = engine.snapshot();
  expect(snap.transport.loopEnabled, "loop engine enabled");
  expect(snap.transport.loopStartSample == 120 && snap.transport.loopEndSample == 220, "loop engine default range");

  expect(engine.beginLoopEdit(0, 180).ok(), "loop engine begin new");
  expect(engine.updateLoopEdit(260).ok(), "loop engine update new");
  expect(engine.endLoopEdit().ok(), "loop engine end new");
  snap = engine.snapshot();
  expect(snap.transport.loopStartSample == 180 && snap.transport.loopEndSample == 260, "loop engine stores new range");

  expect(engine.beginLoopEdit(1, 200).ok(), "loop engine begin move");
  expect(engine.updateLoopEdit(260).ok(), "loop engine update move");
  expect(engine.endLoopEdit().ok(), "loop engine end move");
  snap = engine.snapshot();
  expect(snap.transport.loopStartSample == 240 && snap.transport.loopEndSample == 320, "loop engine moves range by delta");

  expect(engine.setDualMode(true).ok(), "take click dual enable");
  const int sourceId = addSource(engine, 32, 1.0f);
  int takeA = 0;
  int takeB = 0;
  expect(engine.createTake(0, 0, 8, sourceId, 0, 8, &takeA).ok(), "take click create A");
  expect(engine.createTake(2, 40, 8, sourceId, 8, 8, &takeB).ok(), "take click create B");
  expect(engine.clickTake(takeB).ok(), "take click select B");
  snap = engine.snapshot();
  expect(snap.transport.selectedTakeId == takeB, "take click selects take");
  expect(snap.transport.activeTrack == 2, "take click updates active track");
  expect(snap.dualTape.activeMachineId == 'B', "take click updates active machine");

  expect(engine.releaseTakeClick(takeB, false).ok(), "take click release keeps new selection");
  expect(engine.clickTake(takeB).ok(), "take click on selected take prepares toggle off");
  expect(engine.releaseTakeClick(takeB, false).ok(), "take click release toggles off");
  snap = engine.snapshot();
  expect(snap.transport.selectedTakeId == 0, "take release deselects selected take");
  expect(snap.transport.activeTrack == 2, "take release preserves track focus");
}

void testTransferStateLivesInEngine() {
  Engine engine(100, 1000);
  const int sourceA = addSource(engine, 16, 1.0f);
  const int sourceB = addSource(engine, 16, 10.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 8, sourceA, 0, 8, &takeId).ok(), "transfer source A");
  expect(engine.createTake(1, 0, 8, sourceB, 0, 8, &takeId).ok(), "transfer source B");
  expect(engine.setActiveTrack(2).ok(), "transfer target track");
  expect(engine.seek(3).ok(), "transfer seek");

  expect(engine.beginTransfer(useless_taper::TransferMode::Bounce).ok(), "transfer begin bounce");
  expect(engine.toggleTransferSourceTrack(0).ok(), "transfer source 0");
  expect(engine.toggleTransferSourceTrack(1).ok(), "transfer source 1");
  auto ui = engine.uiSnapshot();
  expect(ui.transfer.mode == useless_taper::TransferMode::Bounce, "transfer snapshot mode");
  expect(ui.transfer.targetTrack == 2, "transfer snapshot target");
  expect(ui.transfer.sourceTrackMask == static_cast<uint8_t>((1 << 0) | (1 << 1)), "transfer snapshot mask");
  expect(ui.transfer.phase == useless_taper::TransferPhase::Ready, "transfer snapshot phase when sources chosen");
  expect(engine.transferStartSample() == 3, "transfer uses engine playhead for start");

  int bouncedId = 0;
  expect(engine.completeBounceTransfer(&bouncedId).ok(), "transfer bounce complete");
  ui = engine.uiSnapshot();
  expect(ui.transfer.mode == useless_taper::TransferMode::None &&
             ui.transfer.phase == useless_taper::TransferPhase::Inactive,
         "transfer clears after bounce");
  expect(bouncedId > 0, "transfer bounce returns take id");

  expect(engine.beginTransfer(useless_taper::TransferMode::Resample).ok(), "transfer begin resample");
  expect(engine.toggleTransferSourceTrack(0).ok(), "transfer resample source");
  int64_t startSample = -1;
  expect(engine.startResampleTransfer(&startSample).ok(), "transfer start resample");
  ui = engine.uiSnapshot();
  expect(ui.transfer.mode == useless_taper::TransferMode::Resample &&
             ui.transfer.phase == useless_taper::TransferPhase::RecordingResample,
         "transfer enters resample armed phase");
  expect(startSample == engine.transferStartSample(), "transfer resample start matches engine range");
  engine.finishTransfer();
}

void testUiSnapshotIsRenderReadyAndBounded() {
  Engine engine(48000, 48000 * 60);
  const int sourceId = addSource(engine, 32, 10.0f);
  int takeA = 0;
  int takeB = 0;
  expect(engine.createTake(1, 20, 4, sourceId, 0, 4, &takeA).ok(), "ui snapshot take a");
  expect(engine.createTake(0, 10, 4, sourceId, 4, 4, &takeB).ok(), "ui snapshot take b");

  auto ui = engine.uiSnapshot();
  expect(ui.takeCount == 2, "ui snapshot take count");
  expect(ui.takes[0].id == takeB, "ui snapshot sorted by track");
  expect(ui.takes[1].id == takeA, "ui snapshot sorted second take");
  expect(!ui.canUndo && !ui.canRedo, "manual createTake smoke setup is not undo command path");

  expect(engine.selectTake(takeB).ok(), "ui snapshot select");
  expect(engine.liftSelectedTake().ok(), "ui snapshot lift");
  ui = engine.uiSnapshot();
  expect(ui.clipboardValid, "ui snapshot clipboard valid");
  expect(ui.clipboardLengthSamples == 4, "ui snapshot clipboard length");
  expect(ui.canUndo, "ui snapshot can undo after lift");
  expect(engine.undo().ok(), "ui snapshot undo");
  ui = engine.uiSnapshot();
  expect(!ui.canUndo && ui.canRedo, "ui snapshot undo/redo flags");
}

void testUiSnapshotTransferFlagsTrackUiPhases() {
  Engine engine(100, 1000);
  const int sourceA = addSource(engine, 16, 1.0f);
  const int sourceB = addSource(engine, 16, 2.0f);
  int takeId = 0;
  expect(engine.createTake(0, 0, 8, sourceA, 0, 8, &takeId).ok(), "transfer flags source A");
  expect(engine.createTake(1, 0, 8, sourceB, 0, 8, &takeId).ok(), "transfer flags source B");
  expect(engine.setActiveTrack(2).ok(), "transfer flags target track");

  auto ui = engine.uiSnapshot();
  expect(!ui.transfer.active(), "transfer flags inactive snapshot");
  expect(!ui.transfer.sourceTracksSelectable(), "transfer flags inactive not selectable");

  expect(engine.beginTransfer(useless_taper::TransferMode::Resample).ok(), "transfer flags begin");
  ui = engine.uiSnapshot();
  expect(ui.transfer.active(), "transfer flags selecting is active");
  expect(ui.transfer.sourceTracksSelectable(), "transfer flags selecting allows sources");

  expect(engine.toggleTransferSourceTrack(0).ok(), "transfer flags choose source");
  ui = engine.uiSnapshot();
  expect(ui.transfer.phase == useless_taper::TransferPhase::Ready, "transfer flags ready phase");
  expect(ui.transfer.active(), "transfer flags ready is active");
  expect(ui.transfer.sourceTracksSelectable(), "transfer flags ready still selectable");

  int64_t startSample = -1;
  expect(engine.startResampleTransfer(&startSample).ok(), "transfer flags start resample");
  ui = engine.uiSnapshot();
  expect(ui.transfer.phase == useless_taper::TransferPhase::RecordingResample, "transfer flags recording phase");
  expect(ui.transfer.active(), "transfer flags recording is active");
  expect(!ui.transfer.sourceTracksSelectable(), "transfer flags recording locks sources");

  engine.finishTransfer();
  ui = engine.uiSnapshot();
  expect(!ui.transfer.active(), "transfer flags cleared active");
  expect(!ui.transfer.sourceTracksSelectable(), "transfer flags cleared selectability");
}

void testUiSnapshotPromotesPrimarySelectedTakeForRendering() {
  Engine engine(48000, 48000);
  const int sourceId = addSource(engine, 32, 1.0f);
  int takeId = 0;
  expect(engine.createTake(0, 100, 8, sourceId, 0, 8, &takeId).ok(), "selected render create take");

  ProjectData project = engine.exportProject();
  expect(project.takes.size() == 1, "selected render exported one take");
  project.transport.selectedTakeId = takeId;
  project.takes[0].selected = false;
  expect(engine.restoreProject(project).ok(), "selected render restore mismatched selection");

  const auto ui = engine.uiSnapshot();
  expect(ui.takeCount == 1, "selected render ui take count");
  expect(ui.transport.selectedTakeId == takeId, "selected render transport selected take");
  expect(ui.takes[0].id == takeId, "selected render ui take id");
  expect(ui.takes[0].selected, "selected render ui snapshot promotes primary selection");
}

void testEngineControllerCachesSnapshotsAndEvents() {
  useless_taper::EngineController controller(100, 1000);
  expect(controller.snapshot().transport.activeTrack == 0, "controller starts with cached snapshot");
  expect(controller.uiSnapshot().transport.activeTrack == 0, "controller starts with cached ui snapshot");
  expect(controller.drainEvents().empty(), "controller starts with no queued events");

  std::vector<float> sourceLeft(16, 1.0f);
  std::vector<float> sourceRight(16, 1.0f);
  int sourceId = 0;
  expect(controller.createSource(sourceLeft, sourceRight, &sourceId).ok(), "controller create source");
  int takeId = 0;
  expect(controller.createTake(1, 12, 8, sourceId, 0, 8, &takeId).ok(), "controller create take");
  auto events = controller.drainEvents();
  expect(events.size() == 2 && events[0].kind == useless_taper::EngineEventKind::SnapshotRefreshed &&
             events[1].kind == useless_taper::EngineEventKind::SnapshotRefreshed,
         "controller emits snapshot refresh after create take");
  expect(controller.uiSnapshot().takeCount == 1, "controller caches ui take after create");

  expect(controller.setActiveTrack(2).ok(), "controller set active track");
  expect(controller.beginTransfer(useless_taper::TransferMode::Resample).ok(), "controller begin transfer");
  expect(controller.toggleTransferSourceTrack(1).ok(), "controller toggle transfer source");
  expect(controller.uiSnapshot().transfer.active(), "controller caches active transfer");
  expect(controller.uiSnapshot().transfer.sourceTracksSelectable(), "controller caches selectable transfer");

  ProjectData project = controller.exportProject();
  project.transport.activeTrack = 3;
  expect(controller.restoreProject(project).ok(), "controller restore project");
  events = controller.drainEvents();
  expect(!events.empty() && events.back().kind == useless_taper::EngineEventKind::ProjectRestored,
         "controller emits project restored event");
  expect(controller.snapshot().transport.activeTrack == 3, "controller refreshes snapshot after restore");
}

void testEngineControllerAppliesControlCommands() {
  useless_taper::EngineController controller(100, 1000);
  std::vector<float> sourceLeft(16, 1.0f);
  std::vector<float> sourceRight(16, 1.0f);
  int sourceId = 0;
  int takeId = 0;
  expect(controller.createSource(sourceLeft, sourceRight, &sourceId).ok(), "controller command create source");
  expect(controller.createTake(0, 4, 8, sourceId, 0, 8, &takeId).ok(), "controller command create take");
  expect(controller.seek(8).ok(), "controller command seek");

  expect(controller.applyControlCommand({ControlCommandType::PlayStop}).ok(), "controller command playstop");
  expect(controller.snapshot().transport.isPlaying, "controller command caches play state");
  expect(controller.applyControlCommand({ControlCommandType::PlayStop}).ok(), "controller command stop");
  expect(!controller.snapshot().transport.isPlaying, "controller command caches stop state");
  ControlCommand seekCommand = controlCommand(ControlCommandType::SeekPlayhead);
  seekCommand.sample = 12;
  expect(controller.applyControlCommand(seekCommand).ok(), "controller command seek playhead");
  expect(controller.snapshot().transport.playheadSample == 12, "controller command caches seek playhead");

  expect(controller.applyControlCommand({ControlCommandType::ToggleTransportDirection}).ok(), "controller command reverse");
  expect(controller.snapshot().transport.direction == -1, "controller command caches direction");
  expect(controller.applyControlCommand({ControlCommandType::SelectTrack, 1}).ok(), "controller command select track");
  expect(controller.uiSnapshot().transport.activeTrack == 1, "controller command caches ui active track");
  ControlCommand controllerShuttle = controlCommandValue(ControlCommandType::BeginKeyboardShuttle, 2.0);
  controllerShuttle.direction = 1;
  expect(controller.applyControlCommand(controllerShuttle).ok(), "controller command shuttle begin");
  expect(controller.keyboardShuttle().active, "controller command exposes shuttle state");
  expect(controller.applyControlCommand({ControlCommandType::EndKeyboardShuttle}).ok(), "controller command shuttle end");
  expect(!controller.keyboardShuttle().active, "controller command ends shuttle");
  useless_taper::ControlCommand loopCommand;
  loopCommand.type = ControlCommandType::SetLoop;
  loopCommand.value = 1.0;
  loopCommand.sample = 8;
  loopCommand.endSample = 40;
  expect(controller.applyControlCommand(loopCommand).ok(), "controller command set loop");
  expect(controller.snapshot().transport.loopEnabled && controller.snapshot().transport.loopStartSample == 8,
         "controller command caches loop");

  expect(controller.applyControlCommand(controlCommandValue(ControlCommandType::SetDualMode, 1.0)).ok(),
         "controller command enable dual");
  useless_taper::ControlCommand machineCommand;
  machineCommand.type = ControlCommandType::SeekMachine;
  machineCommand.machineId = 'B';
  machineCommand.sample = 64;
  expect(controller.applyControlCommand(machineCommand).ok(), "controller command machine seek");
  expect(controller.uiSnapshot().dualTape.machines[1].playheadSample == 64, "controller command caches machine seek");
  machineCommand = {};
  machineCommand.type = ControlCommandType::SetMachineSpeed;
  machineCommand.machineId = 'B';
  machineCommand.value = 1.5;
  expect(controller.applyControlCommand(machineCommand).ok(), "controller command machine speed");
  expectNear(static_cast<float>(controller.snapshot().dualTape.machines[1].speed), 1.5f,
             "controller command caches machine speed");
  machineCommand = {};
  machineCommand.type = ControlCommandType::SetMachineLoop;
  machineCommand.machineId = 'B';
  machineCommand.value = 1.0;
  machineCommand.sample = 16;
  machineCommand.endSample = 80;
  expect(controller.applyControlCommand(machineCommand).ok(), "controller command machine loop");
  expect(controller.snapshot().dualTape.machines[1].loopEnabled &&
             controller.snapshot().dualTape.machines[1].loopStartSample == 16,
         "controller command caches machine loop");
  machineCommand = {};
  machineCommand.type = ControlCommandType::SetMachineDrift;
  machineCommand.machineId = 'A';
  machineCommand.sourceMachineId = 'B';
  machineCommand.sample = 4;
  expect(controller.applyControlCommand(machineCommand).ok(), "controller command machine drift");
  expect(controller.snapshot().dualTape.driftEnabled, "controller command caches machine drift");
  expect(controller.applyControlCommand({ControlCommandType::ClearMachineDrift}).ok(),
         "controller command machine drift clear");
  expect(!controller.snapshot().dualTape.driftEnabled, "controller command caches machine drift clear");
  expect(controller.applyControlCommand({ControlCommandType::SetDualMode}).ok(), "controller command disable dual");
  useless_taper::ControlCommand phaseCommand;
  phaseCommand.type = ControlCommandType::SetLivePhase;
  phaseCommand.value = 1.0;
  phaseCommand.livePhaseAssignment = LivePhaseAssignment::Normal;
  phaseCommand.livePhaseTarget = LivePhaseTarget::ReadSpeed;
  phaseCommand.phaseWaveform = PhaseWaveform::Triangle;
  phaseCommand.valueA = 0.9;
  phaseCommand.valueB = 1.1;
  phaseCommand.cycleSamples = 32;
  phaseCommand.phaseSyncMode = 1;
  phaseCommand.rate = 0.25;
  phaseCommand.depth = 0.5;
  expect(controller.applyControlCommand(phaseCommand).ok(), "controller command live phase set");
  expect(controller.uiSnapshot().phase.enabled, "controller command caches live phase enabled");
  expectNear(static_cast<float>(controller.uiSnapshot().phase.depth), 0.5f, "controller command caches live phase depth");

  ControlCommand selectCommand = controlCommand(ControlCommandType::SelectTake);
  selectCommand.takeId = takeId;
  expect(controller.applyControlCommand(selectCommand).ok(), "controller command select take");
  expect(controller.seek(8).ok(), "controller command split seek");
  expect(controller.applyControlCommand({ControlCommandType::Split}).ok(), "controller command split");
  expect(controller.snapshot().takes.size() == 2, "controller command split cached takes");
}

void testEngineControllerProvidesLiveRealtimeSnapshots() {
  useless_taper::EngineController controller(100, 1000);
  std::vector<float> sourceLeft(32, 1.0f);
  std::vector<float> sourceRight(32, 1.0f);
  int sourceId = 0;
  int takeId = 0;
  expect(controller.createSource(sourceLeft, sourceRight, &sourceId).ok(), "controller live create source");
  expect(controller.createTake(0, 0, 32, sourceId, 0, 32, &takeId).ok(), "controller live create take");
  expect(controller.play().ok(), "controller live play");
  expect(controller.uiSnapshot().transport.playheadSample == 0, "controller live cached starts at zero");

  std::array<float, 8> outLeft{};
  std::array<float, 8> outRight{};
  expect(controller.processPlaybackBlock({outLeft.data(), outRight.data(), static_cast<int64_t>(outLeft.size())}).ok(),
         "controller live process block");
  expect(controller.uiSnapshot().transport.playheadSample == 0, "controller live cached snapshot remains event-based");
  expect(controller.liveUiSnapshot().transport.playheadSample == 8, "controller live snapshot sees realtime playhead");
}

void testProjectExportRestoreRoundTrip() {
  Engine engine(44100, 200);
  const int sourceA = addSource(engine, 64, 10.0f);
  const int sourceB = addSource(engine, 64, 100.0f);
  int takeA = 0;
  int takeB = 0;
  expect(engine.createTake(0, 10, 16, sourceA, 2, 32, &takeA).ok(), "project take a");
  expect(engine.createTake(1, 20, 10, sourceB, 4, 10, &takeB).ok(), "project take b");
  expect(engine.selectTake(takeB).ok(), "project select");
  expect(engine.setLoop(12, 48, true).ok(), "project loop");
  expect(engine.seek(24).ok(), "project seek");
  expect(engine.setTransportDirection(-1).ok(), "project direction");
  expect(engine.setTransportSpeed(0.75).ok(), "project speed");
  TrackMixer mixer;
  mixer.level = 0.5f;
  mixer.pan = 0.25f;
  expect(engine.setTrackMixer(1, mixer).ok(), "project mixer");
  TapeGrid grid;
  grid.bpm = 90.0;
  grid.beatsPerBar = 3;
  grid.mode = GridMode::Bar;
  expect(engine.setTapeGrid(0, grid).ok(), "project grid");

  const auto expected = engine.renderMix(0, 64);
  ProjectData project = engine.exportProject();
  project.transport.isPlaying = true;

  Engine restored;
  expect(restored.restoreProject(project).ok(), "restore exported project");
  expect(restored.sampleRate() == 44100, "restored sample rate");
  expect(restored.tapeLengthSamples() == 200, "restored tape length");
  expect(restored.transport().playheadSample == 24, "restored playhead");
  expect(restored.transport().activeTrack == 1, "restored active track");
  expect(restored.transport().selectedTakeId == takeB, "restored selected take id");
  expect(restored.transport().loopEnabled, "restored loop enabled");
  expect(restored.snapshot().grid.bpm == 90.0 && restored.snapshot().grid.beatsPerBar == 3 &&
             restored.snapshot().grid.mode == GridMode::Bar,
         "restored grid");
  expect(!restored.transport().isPlaying && !restored.transport().isRecording, "restored durable transport is stopped");
  expectBuffersNear(restored.renderMix(0, 64), expected, "restored render matches");

  const int sourceC = addSource(restored, 8, 200.0f);
  int takeC = 0;
  expect(restored.createTake(2, 60, 4, sourceC, 0, 4, &takeC).ok(), "restored can create new take");
  expect(takeC > takeB, "restored advances next take id");
}

void testProjectRestoreRejectsInvalidWithoutMutation() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 16, 1.0f);
  int takeId = 0;
  expect(engine.createTake(0, 5, 8, sourceId, 0, 8, &takeId).ok(), "invalid restore base take");
  expect(engine.seek(12).ok(), "invalid restore base seek");

  const auto before = engine.renderMix(0, 24);
  const auto beforeSnap = engine.snapshot();
  ProjectData project = engine.exportProject();
  project.takes[0].sourceId = 999;

  expect(engine.restoreProject(project).code == ErrorCode::SourceNotFound, "restore rejects missing source");
  expect(engine.sampleRate() == 48000, "invalid restore keeps sample rate");
  expect(engine.tapeLengthSamples() == 100, "invalid restore keeps tape length");
  expect(engine.transport().playheadSample == beforeSnap.transport.playheadSample, "invalid restore keeps playhead");
  expect(engine.snapshot().takes.size() == beforeSnap.takes.size(), "invalid restore keeps takes");
  expectBuffersNear(engine.renderMix(0, 24), before, "invalid restore keeps audio");
}

void testProjectBytesExportRestoreRoundTrip() {
  Engine engine(48000, 120);
  const int sourceId = addSource(engine, 24, 30.0f);
  int takeId = 0;
  expect(engine.createTake(0, 10, 12, sourceId, 4, 12, &takeId).ok(), "bytes project take");
  expect(engine.selectTake(takeId).ok(), "bytes project select");
  expect(engine.seek(18).ok(), "bytes project seek");
  const auto expected = engine.renderMix(0, 40);

  const std::vector<uint8_t> bytes = engine.exportProjectBytes();
  expect(!bytes.empty(), "bytes project non-empty");

  Engine restored;
  expect(restored.restoreProjectBytes(bytes).ok(), "restore project bytes");
  expect(restored.transport().playheadSample == 18, "bytes restored playhead");
  expect(restored.transport().selectedTakeId == takeId, "bytes restored selected take");
  expectBuffersNear(restored.renderMix(0, 40), expected, "bytes restored render matches");
}

void testProjectBytesRejectsCorruptWithoutMutation() {
  Engine engine(48000, 100);
  const int sourceId = addSource(engine, 16, 2.0f);
  int takeId = 0;
  expect(engine.createTake(0, 8, 8, sourceId, 0, 8, &takeId).ok(), "corrupt bytes base take");
  const auto before = engine.renderMix(0, 24);

  std::vector<uint8_t> bytes = engine.exportProjectBytes();
  bytes[0] = 0;
  expect(engine.restoreProjectBytes(bytes).code == ErrorCode::InvalidArgument, "reject corrupt project magic");
  expectBuffersNear(engine.renderMix(0, 24), before, "corrupt magic keeps audio");

  bytes = engine.exportProjectBytes();
  bytes.pop_back();
  expect(engine.restoreProjectBytes(bytes).code == ErrorCode::InvalidArgument, "reject truncated project bytes");
  expectBuffersNear(engine.renderMix(0, 24), before, "truncated project keeps audio");
}

} // namespace

int main() {
  testEmptySnapshot();
  testCreateSourceAndTake();
  testRejectOverlap();
  testRenderMixAndMixer();
  testSourceTapeTimeMapping();
  testTransportLoopWrap();
  testLoopClampDuringSetAndEdit();
  testActiveLoopBoundsManualPlayheadMovement();
  testStopRewindsToActiveLoopStart();
  testDualTapeV0TransportSnapshotAndRender();
  testDualTapeV0ProjectRestore();
  testDualTapeV0PlaybackBlockMixesAndAdvancesPlayingMachines();
  testDualTapeGlobalTransportControlsBothMachines();
  testDualTapeMachineStopRewindsStoppedMachine();
  testDualTapeInheritsNormalTransportWhenEnabled();
  testDualTapeReverseAndEditPlayheadUseMachineState();
  testDualTapeRecordingUsesMachineTransportAndLoop();
  testDualTapeSyncResyncAndDrift();
  testDualTapePhaseProcess();
  testDualTapePhasePrint();
  testLivePhaseNormalTransportAndDualIsolation();
  testLivePhaseResampleCaptureAndProjectRoundTrip();
  testAnalogTapeModulesSnapshotAndProjectRoundTrip();
  testSourceAnalogMetadataProjectRoundTrip();
  testSourceAnalogMetadataSeedAndLineagePolicy();
  testAnalogTapeModulesDoNotChangeCleanAudioYet();
  testTapePathContextHeadPositionIsNeutralBeforeDsp();
  testAnalogTransportMotorModule();
  testAnalogTransportPhysicsSlewsSpeed();
  testAnalogTransportPhysicsReverseCrossesZero();
  testAnalogTransportPhysicsBypassesDuringRecordAndResample();
  testAnalogTransportPhysicsDrivesDualMachineMotors();
  testEngineControllerAnalogTapeCommands();
  testPlaybackBlockMatchesRenderAndAdvances();
  testPlaybackBlockStopsAtTapeEnd();
  testPlaybackBlockLoops();
  testPlaybackBlockSupportsContinuousVarispeed();
  testPlaybackBlockSupportsReverseTransport();
  testReversePlayFromTapeStartUsesContentEnd();
  testRecordFirstTake();
  testRecordMonitorRendersOtherTracksAtRecordSpeed();
  testMuteRecordRestoresPreviousMuteState();
  testSetActiveTrack();
  testRecordMultipleBlocksAndMonoInput();
  testRecordVectorBlocksPlayBackWithoutDiscontinuities();
  testReverseRecordWritesBackwardOntoTimeline();
  testReverseRecordPreviewWaveformMatchesCommittedOrientation();
  testReverseRecordClampsAtTapeStart();
  testVarispeedRecordUsesSourceTapeMapping();
  testHalfSpeedRecordUsesSourceTapeMapping();
  testVarispeedRecordTracksSpeedChangesDuringRecording();
  testRecordDirectionCanChangeDuringRecording();
  testRecordRejectsZeroLength();
  testOverdubSplitsAndCommitsPrintedAudio();
  testLiveOverdubPreviewShowsPrintedMixBeforeCommit();
  testHalfSpeedOverdubPreservesContinuousSourceMapping();
  testSplitSelectedTakeAtPlayhead();
  testGridMetadataJumpAndSplit();
  testKeyboardShuttleLivesInEngine();
  testControlCommandApiLivesInEngine();
  testLiftAndDropSelectedTake();
  testDropReplacesOverlap();
  testDropMiddleSplitsCoveredTake();
  testDropPreservesSourceMappingOnSplitRemainders();
  testMultiEntryDropPreservesSourceMappingAcrossGaps();
  testAutoFadesOnEditedEdges();
  testDropUsesActiveTrack();
  testMultiSelectionLiftAndDrop();
  testMergeDropRendersClipboardToActiveTrack();
  testMergeDropPreservesTargetSpeedAroundPrintedSpan();
  testBounceToTrackUsesSelectedSourcesAndReplacesTarget();
  testResampleRuntimePrintsIndependentReadHead();
  testResampleReverseSeekAndUndoPreserveTargetEdges();
  testDualMachineResampleRoutingRules();
  testImportAudioToTrackCreatesTakeAndReplacesOverlap();
  testImportAudioToTrackCanRefuseOverlap();
  testImportAudioToTrackUsesTenMinuteDefaultTape();
  testWaveformForTakeViewUsesVisibleRangeAndBinCount();
  testLoadAudioFileAsStereoReadsWav();
  testLoadAudioFileAsStereoRejectsMissingFile();
  testResampleReplaceRecordDoesNotAddOldTarget();
  testToggleTakeSelectionAccumulatesAcrossTracks();
  testSlideSelectionClampsAtNeighboringRegions();
  testSlideGestureUndoRestoresOriginalPosition();
  testSlideSelectionSupportsMultitrackSelection();
  testJoinSourceContiguousAdjacentTakes();
  testJoinRendersNonContiguousSource();
  testReverseSelectedTakeRendersUndoRedo();
  testReverseSelectedTakeRendersVarispeedMapping();
  testReverseSelectedTakeUsesTransportSelectedTakeFallback();
  testReverseSelectedTakesKeepsRegionsSeparate();
  testReverseManyGridSplitRegionsDoesNotOverflow();
  testReverseSelectedTakeRejectsMultitrackSelection();
  testTrackMixerConvenienceSettersValidateAndRender();
  testApplyGainToSelectedTakeRendersUndoRedo();
  testNormalizeSelectedTakeRendersTargetPeak();
  testNormalizeSelectedTakeRejectsSilence();
  testUndoRedoRecordFirstTake();
  testUndoRedoOverdub();
  testLoopRecordWrapCommitsAccumulatedPasses();
  testLoopRecordPreviewAccumulatesAcrossWraps();
  testLoopRecordOverExistingMaterial();
  testUndoRedoSplit();
  testUndoRedoLiftDropAndJoin();
  testRedoInvalidatedByNewDelta();
  testLoopEditingAndTakeClickBehaviorLiveInEngine();
  testTransferStateLivesInEngine();
  testUiSnapshotIsRenderReadyAndBounded();
  testUiSnapshotTransferFlagsTrackUiPhases();
  testUiSnapshotPromotesPrimarySelectedTakeForRendering();
  testEngineControllerCachesSnapshotsAndEvents();
  testEngineControllerAppliesControlCommands();
  testEngineControllerProvidesLiveRealtimeSnapshots();
  testProjectExportRestoreRoundTrip();
  testProjectRestoreRejectsInvalidWithoutMutation();
  testProjectBytesExportRestoreRoundTrip();
  testProjectBytesRejectsCorruptWithoutMutation();
  std::cout << "110/110 C++ core smoke tests passed\n";
  return 0;
}
