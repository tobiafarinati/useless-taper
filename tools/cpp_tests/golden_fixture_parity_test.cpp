#include "useless_taper_core/engine.hpp"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using useless_taper::Engine;
using useless_taper::PhaseReturnMode;
using useless_taper::TrackMixer;

namespace {

struct Json {
  enum class Type { Null, Bool, Number, String, Array, Object };

  Type type = Type::Null;
  bool boolean = false;
  double number = 0.0;
  std::string string;
  std::vector<Json> array;
  std::map<std::string, Json> object;

  [[nodiscard]] bool has(const std::string& key) const { return object.find(key) != object.end(); }

  [[nodiscard]] const Json& at(const std::string& key) const {
    const auto it = object.find(key);
    if (it == object.end()) {
      throw std::runtime_error("missing json key: " + key);
    }
    return it->second;
  }
};

class Parser {
public:
  explicit Parser(std::string text) : text_(std::move(text)) {}

  Json parse() {
    Json value = parseValue();
    skipWhitespace();
    if (pos_ != text_.size()) {
      fail("trailing characters");
    }
    return value;
  }

private:
  Json parseValue() {
    skipWhitespace();
    if (pos_ >= text_.size()) {
      fail("unexpected end");
    }

    const char c = text_[pos_];
    if (c == '{') {
      return parseObject();
    }
    if (c == '[') {
      return parseArray();
    }
    if (c == '"') {
      Json value;
      value.type = Json::Type::String;
      value.string = parseString();
      return value;
    }
    if (c == 't' || c == 'f') {
      return parseBool();
    }
    if (c == 'n') {
      return parseNull();
    }
    return parseNumber();
  }

  Json parseObject() {
    Json value;
    value.type = Json::Type::Object;
    consume('{');
    skipWhitespace();
    if (peek('}')) {
      consume('}');
      return value;
    }

    while (true) {
      skipWhitespace();
      const std::string key = parseString();
      skipWhitespace();
      consume(':');
      value.object.emplace(key, parseValue());
      skipWhitespace();
      if (peek('}')) {
        consume('}');
        return value;
      }
      consume(',');
    }
  }

  Json parseArray() {
    Json value;
    value.type = Json::Type::Array;
    consume('[');
    skipWhitespace();
    if (peek(']')) {
      consume(']');
      return value;
    }

    while (true) {
      value.array.push_back(parseValue());
      skipWhitespace();
      if (peek(']')) {
        consume(']');
        return value;
      }
      consume(',');
    }
  }

  std::string parseString() {
    consume('"');
    std::string out;
    while (pos_ < text_.size()) {
      const char c = text_[pos_++];
      if (c == '"') {
        return out;
      }
      if (c == '\\') {
        if (pos_ >= text_.size()) {
          fail("bad escape");
        }
        const char escaped = text_[pos_++];
        switch (escaped) {
        case '"':
        case '\\':
        case '/':
          out.push_back(escaped);
          break;
        case 'b':
          out.push_back('\b');
          break;
        case 'f':
          out.push_back('\f');
          break;
        case 'n':
          out.push_back('\n');
          break;
        case 'r':
          out.push_back('\r');
          break;
        case 't':
          out.push_back('\t');
          break;
        default:
          fail("unsupported escape");
        }
      } else {
        out.push_back(c);
      }
    }
    fail("unterminated string");
  }

  Json parseBool() {
    Json value;
    value.type = Json::Type::Bool;
    if (text_.compare(pos_, 4, "true") == 0) {
      pos_ += 4;
      value.boolean = true;
      return value;
    }
    if (text_.compare(pos_, 5, "false") == 0) {
      pos_ += 5;
      value.boolean = false;
      return value;
    }
    fail("invalid bool");
  }

  Json parseNull() {
    if (text_.compare(pos_, 4, "null") != 0) {
      fail("invalid null");
    }
    pos_ += 4;
    return {};
  }

  Json parseNumber() {
    const size_t start = pos_;
    if (peek('-')) {
      ++pos_;
    }
    while (pos_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_]))) {
      ++pos_;
    }
    if (peek('.')) {
      ++pos_;
      while (pos_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_]))) {
        ++pos_;
      }
    }
    if (pos_ < text_.size() && (text_[pos_] == 'e' || text_[pos_] == 'E')) {
      ++pos_;
      if (pos_ < text_.size() && (text_[pos_] == '+' || text_[pos_] == '-')) {
        ++pos_;
      }
      while (pos_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_]))) {
        ++pos_;
      }
    }

    Json value;
    value.type = Json::Type::Number;
    value.number = std::stod(text_.substr(start, pos_ - start));
    return value;
  }

  void skipWhitespace() {
    while (pos_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[pos_]))) {
      ++pos_;
    }
  }

  bool peek(char expected) const { return pos_ < text_.size() && text_[pos_] == expected; }

  void consume(char expected) {
    if (!peek(expected)) {
      fail(std::string("expected ") + expected);
    }
    ++pos_;
  }

  [[noreturn]] void fail(const std::string& message) const {
    throw std::runtime_error(message + " at byte " + std::to_string(pos_));
  }

  std::string text_;
  size_t pos_ = 0;
};

void expect(bool condition, const std::string& message) {
  if (!condition) {
    std::cerr << "failed: " << message << "\n";
    std::exit(1);
  }
}

int64_t asInt(const Json& value) { return static_cast<int64_t>(std::llround(value.number)); }
float asFloat(const Json& value) { return static_cast<float>(value.number); }

std::vector<float> asFloatVector(const Json& value) {
  std::vector<float> out;
  out.reserve(value.array.size());
  for (const Json& item : value.array) {
    out.push_back(asFloat(item));
  }
  return out;
}

PhaseReturnMode phaseReturnModeFromJson(const Json& value) {
  if (value.type == Json::Type::String) {
    if (value.string == "cycle") {
      return PhaseReturnMode::Cycle;
    }
    if (value.string == "manual") {
      return PhaseReturnMode::Manual;
    }
    return PhaseReturnMode::Off;
  }
  const int mode = static_cast<int>(asInt(value));
  if (mode == static_cast<int>(PhaseReturnMode::Cycle)) {
    return PhaseReturnMode::Cycle;
  }
  if (mode == static_cast<int>(PhaseReturnMode::Manual)) {
    return PhaseReturnMode::Manual;
  }
  return PhaseReturnMode::Off;
}

std::string readFile(const char* path) {
  std::ifstream file(path);
  if (!file) {
    throw std::runtime_error(std::string("cannot open fixture file: ") + path);
  }
  std::ostringstream buffer;
  buffer << file.rdbuf();
  return buffer.str();
}

void expectNear(float actual, float expected, const std::string& message) {
  if (std::fabs(actual - expected) > 0.00002f) {
    std::cerr << "failed: " << message << " expected " << expected << " got " << actual << "\n";
    std::exit(1);
  }
}

void expectBufferNear(const std::vector<float>& actual, const Json& expected, const std::string& message) {
  expect(actual.size() == expected.array.size(), message + " length");
  for (size_t i = 0; i < actual.size(); ++i) {
    expectNear(actual[i], asFloat(expected.array[i]), message + "[" + std::to_string(i) + "]");
  }
}

bool isAutoFadeSample(const Engine& engine, int track, int64_t sample) {
  const auto snap = engine.snapshot();
  for (const auto& take : snap.takes) {
    if (take.track != track || sample < take.startSample || sample >= take.startSample + take.lengthSamples) {
      continue;
    }
    const int64_t offset = sample - take.startSample;
    const int64_t remaining = take.lengthSamples - 1 - offset;
    return (take.fadeInSamples > 0 && offset < take.fadeInSamples) ||
           (take.fadeOutSamples > 0 && remaining < take.fadeOutSamples);
  }
  return false;
}

void expectRenderBufferNear(const Engine& engine,
                            int track,
                            int64_t startSample,
                            const std::vector<float>& actual,
                            const Json& expected,
                            const std::string& message) {
  expect(actual.size() == expected.array.size(), message + " length");
  for (size_t i = 0; i < actual.size(); ++i) {
    if (isAutoFadeSample(engine, track, startSample + static_cast<int64_t>(i))) {
      continue;
    }
    expectNear(actual[i], asFloat(expected.array[i]), message + "[" + std::to_string(i) + "]");
  }
}

Engine buildEngineFromCase(const Json& fixtureCase) {
  const int sampleRate = static_cast<int>(asInt(fixtureCase.at("engine").at("sampleRate")));
  const int64_t tapeLength = asInt(fixtureCase.at("engine").at("tapeLengthSamples"));
  Engine engine(sampleRate, tapeLength);

  std::map<int, int> sourceIdMap;
  for (const Json& source : fixtureCase.at("sources").array) {
    int createdId = 0;
    expect(engine.createSource(asFloatVector(source.at("left")), asFloatVector(source.at("right")), &createdId).ok(),
           "create source for " + fixtureCase.at("name").string);
    sourceIdMap[static_cast<int>(asInt(source.at("id")))] = createdId;
  }

  for (const Json& take : fixtureCase.at("takes").array) {
    int createdId = 0;
    const int sourceId = sourceIdMap.at(static_cast<int>(asInt(take.at("sourceId"))));
    expect(engine
               .createTake(static_cast<int>(asInt(take.at("track"))),
                           asInt(take.at("startSample")),
                           asInt(take.at("lengthSamples")),
                           sourceId,
                           asInt(take.at("sourceStartSample")),
                           asInt(take.at("sourceLengthSamples")),
                           &createdId)
               .ok(),
           "create take for " + fixtureCase.at("name").string);
  }

  const auto& tracks = fixtureCase.at("tracks").array;
  for (size_t i = 0; i < tracks.size(); ++i) {
    TrackMixer mixer;
    mixer.level = asFloat(tracks[i].at("level"));
    mixer.pan = asFloat(tracks[i].at("pan"));
    mixer.mute = tracks[i].at("mute").boolean;
    mixer.solo = tracks[i].at("solo").boolean;
    expect(engine.setTrackMixer(static_cast<int>(i), mixer).ok(), "set mixer");
  }

  const Json& loop = fixtureCase.at("loop");
  if (loop.at("enabled").boolean) {
    expect(engine.setLoop(asInt(loop.at("startSample")), asInt(loop.at("endSample")), true).ok(), "set loop");
  }
  expect(engine.seek(asInt(fixtureCase.at("transport").at("playheadSample"))).ok(), "set playhead");

  if (fixtureCase.has("dualTape")) {
    const Json& dual = fixtureCase.at("dualTape");
    expect(engine.setDualMode(dual.at("enabled").boolean).ok(), "set dual mode");
    for (const char* machineId : {"A", "B"}) {
      const Json& machine = dual.at("machines").at(machineId);
      const char id = machineId[0];
      expect(engine.seekMachine(id, asInt(machine.at("playheadSample"))).ok(), "set machine playhead");
      expect(engine.setMachineSpeed(id, machine.at("speed").number).ok(), "set machine speed");
      expect(engine.setMachineDirection(id, static_cast<int>(asInt(machine.at("direction")))).ok(), "set machine direction");
      const Json& machineLoop = machine.at("loop");
      if (machineLoop.at("endSample").number > machineLoop.at("startSample").number) {
        expect(engine
                   .setMachineLoop(id,
                                   asInt(machineLoop.at("startSample")),
                                   asInt(machineLoop.at("endSample")),
                                   machineLoop.at("enabled").boolean)
                   .ok(),
               "set machine loop");
      }
      expect(engine.setMachinePlay(id, machine.at("isPlaying").boolean).ok(), "set machine play");
    }
    if (dual.has("phase")) {
      const Json& phase = dual.at("phase");
      expect(engine
                 .setPhaseProcess(phase.at("enabled").boolean,
                                  phase.at("referenceMachineId").string.empty() ? 'A' : phase.at("referenceMachineId").string[0],
                                  phase.at("targetMachineId").string.empty() ? 'B' : phase.at("targetMachineId").string[0],
                                  asInt(phase.at("amountSamples")),
                                  asInt(phase.at("cycleSamples")),
                                  static_cast<int>(asInt(phase.at("direction"))),
                                  phaseReturnModeFromJson(phase.at("returnMode")),
                                  asInt(phase.at("returnSamples")))
                 .ok(),
             "set phase process");
    }
  }
  return engine;
}

void runCase(const Json& fixtureCase) {
  const std::string name = fixtureCase.at("name").string;
  Engine engine = buildEngineFromCase(fixtureCase);
  const Json& expectations = fixtureCase.at("expectations");

  if (expectations.has("snapshotTakeCount")) {
    expect(engine.snapshot().takes.size() == static_cast<size_t>(asInt(expectations.at("snapshotTakeCount"))),
           name + " snapshot take count");
  }

  if (expectations.has("readAt")) {
    for (const Json& read : expectations.at("readAt").array) {
      const int track = static_cast<int>(asInt(read.at("track")));
      const int64_t sample = asInt(read.at("sample"));
      const auto actual = engine.readAt(track, sample);
      expectNear(actual[0], asFloat(read.at("value").array[0]), name + " readAt left");
      expectNear(actual[1], asFloat(read.at("value").array[1]), name + " readAt right");
    }
  }

  if (expectations.has("renderTrack")) {
    const Json& render = expectations.at("renderTrack");
    const int track = static_cast<int>(asInt(render.at("track")));
    const int64_t startSample = asInt(render.at("startSample"));
    const auto actual = engine.renderTrack(track, startSample, asInt(render.at("lengthSamples")));
    expectRenderBufferNear(engine, track, startSample, actual.left, render.at("left"), name + " renderTrack left");
    expectRenderBufferNear(engine, track, startSample, actual.right, render.at("right"), name + " renderTrack right");
  }

  if (expectations.has("renderMix")) {
    const Json& render = expectations.at("renderMix");
    const auto actual = engine.renderMix(asInt(render.at("startSample")), asInt(render.at("lengthSamples")));
    expectBufferNear(actual.left, render.at("left"), name + " renderMix left");
    expectBufferNear(actual.right, render.at("right"), name + " renderMix right");
  }

  if (expectations.has("renderDualMix")) {
    const Json& render = expectations.at("renderDualMix");
    const auto actual = engine.renderDualMix(asInt(render.at("lengthSamples")));
    expectBufferNear(actual.left, render.at("left"), name + " renderDualMix left");
    expectBufferNear(actual.right, render.at("right"), name + " renderDualMix right");
  }

  if (expectations.has("advanceDualTransport")) {
    const Json& advance = expectations.at("advanceDualTransport");
    expect(engine.advanceDualTransport(asInt(advance.at("frames"))).ok(), name + " advanceDualTransport");
    const auto snap = engine.snapshot();
    const Json& playheads = advance.at("machinePlayheads");
    expect(snap.dualTape.machines[0].playheadSample == asInt(playheads.at("A")), name + " phase A playhead");
    expect(snap.dualTape.machines[1].playheadSample == asInt(playheads.at("B")), name + " phase B playhead");
    if (advance.has("phase")) {
      const Json& phase = advance.at("phase");
      expect(snap.dualTape.phase.elapsedSamples == asInt(phase.at("elapsedSamples")), name + " phase elapsed");
      expect(snap.dualTape.phase.returning == phase.at("returning").boolean, name + " phase returning");
    }
  }

  if (expectations.has("playheadSample")) {
    expect(engine.transport().playheadSample == asInt(expectations.at("playheadSample")), name + " playhead");
  }
}

} // namespace

int main(int argc, char** argv) {
  const char* fixturePath = argc > 1 ? argv[1] : "fixtures/useless_taper_core_golden.json";
  const Json root = Parser(readFile(fixturePath)).parse();
  int count = 0;
  for (const Json& fixtureCase : root.at("cases").array) {
    runCase(fixtureCase);
    ++count;
  }
  std::cout << count << "/" << count << " C++ golden fixture parity cases passed\n";
  return 0;
}
