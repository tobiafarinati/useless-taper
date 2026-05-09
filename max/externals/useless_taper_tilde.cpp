#include "c74_msp.h"
#include "useless_taper_core/engine.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace {

using namespace c74::max;
using useless_taper::Engine;
using useless_taper::ErrorCode;

struct State;

struct t_useless_taper {
  t_pxobject ob;
  State* state;
  void* snapshot_outlet;
};

struct State {
  Engine engine;
  std::vector<float> input_left;
  std::vector<float> input_right;
  std::vector<float> output_left;
  std::vector<float> output_right;
  float record_peak = 0.0f;
  std::array<std::atomic<float>, useless_taper::kWaveformBins> record_preview_waveform{};
  std::atomic<int> record_preview_cursor{0};
  std::atomic<int> record_preview_valid{0};
  std::atomic<int> record_preview_track{0};
  std::atomic<int64_t> record_preview_start{0};
  std::atomic<int64_t> record_preview_length{0};
  std::atomic<int64_t> record_preview_frames{0};
  bool scrub_active = false;
  bool scrub_initialized = false;
  double scrub_position = 0.0;
  double scrub_target = 0.0;
  double scrub_velocity = 0.0;
  double scrub_gain = 0.0;
  double scrub_target_gain = 0.0;
  int64_t audio_clock_frames = 0;
  int64_t last_scrub_clock_frames = 0;
};

t_class* s_useless_taper_class = nullptr;

void post_result(t_useless_taper* x, const useless_taper::Result& result, const char* command) {
  if (!result.ok()) {
    object_error(reinterpret_cast<t_object*>(x), "%s failed: %s", command, useless_taper::errorCodeName(result.code));
  }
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

void useless_taper_snapshot(t_useless_taper* x);

void reset_record_preview(t_useless_taper* x, int track, int64_t start) {
  x->state->record_preview_valid.store(0, std::memory_order_relaxed);
  x->state->record_preview_track.store(track, std::memory_order_relaxed);
  x->state->record_preview_start.store(start, std::memory_order_relaxed);
  x->state->record_preview_length.store(0, std::memory_order_relaxed);
  x->state->record_preview_frames.store(0, std::memory_order_relaxed);
  x->state->record_preview_cursor.store(0, std::memory_order_relaxed);
  for (auto& peak : x->state->record_preview_waveform) {
    peak.store(0.0f, std::memory_order_relaxed);
  }
}

std::array<float, 2> read_mix_linear(const Engine& engine, double position) {
  const int64_t sample0 = static_cast<int64_t>(std::floor(position));
  const int64_t sample1 = sample0 + 1;
  const double frac = position - static_cast<double>(sample0);
  const auto a = engine.readMixAt(sample0);
  const auto b = engine.readMixAt(sample1);
  return {a[0] + static_cast<float>((b[0] - a[0]) * frac), a[1] + static_cast<float>((b[1] - a[1]) * frac)};
}

bool try_commit_record(t_useless_taper* x, const char* command) {
  int take_id = 0;
  const auto result = x->state->engine.stopRecord(&take_id);
  if (result.code == ErrorCode::InvalidState) {
    return false;
  }
  if (result.code == ErrorCode::ZeroLengthTake) {
    static_cast<void>(x->state->engine.seek(0));
    x->state->record_peak = 0.0f;
    x->state->record_preview_valid.store(0, std::memory_order_relaxed);
    object_post(reinterpret_cast<t_object*>(x), "record canceled: no audio captured");
    useless_taper_snapshot(x);
    return true;
  }
  post_result(x, result, command);
  if (take_id > 0) {
    x->state->record_preview_valid.store(0, std::memory_order_relaxed);
    post_result(x, x->state->engine.seek(0), "record rewind");
    object_post(reinterpret_cast<t_object*>(x), "recorded take %d peak %.4f", take_id, x->state->record_peak);
    useless_taper_snapshot(x);
  }
  return true;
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
  if (try_commit_record(x, "stop")) {
    return;
  }
  const auto transport = x->state->engine.transport();
  if (transport.isPlaying) {
    post_result(x, x->state->engine.stop(), "stop");
    return;
  }
  const auto result = x->state->engine.seek(0);
  post_result(x, result, "stop/rewind");
  if (result.ok()) {
    object_post(reinterpret_cast<t_object*>(x), "rewound to start");
  }
}

void useless_taper_reverse(t_useless_taper* x, long enabled) {
  const auto result = x->state->engine.setTransportDirection(enabled != 0 ? -1 : 1);
  post_result(x, result, "reverse");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_direction(t_useless_taper* x, long direction) {
  const auto result = x->state->engine.setTransportDirection(static_cast<int>(direction));
  post_result(x, result, "direction");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_speed(t_useless_taper* x, double speed) {
  const double transport_speed = speed == 0.0 ? 1.0 : speed;
  const auto result = x->state->engine.setTransportSpeed(transport_speed);
  post_result(x, result, "speed");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_seek(t_useless_taper* x, long sample) {
  post_result(x, x->state->engine.seek(sample), "seek");
}

void useless_taper_scrub(t_useless_taper* x, long sample) {
  const auto result = x->state->engine.seek(sample);
  post_result(x, result, "scrub");
  if (!result.ok()) {
    return;
  }
  const double target = static_cast<double>(sample);
  if (!x->state->scrub_initialized) {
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
  x->state->last_scrub_clock_frames = x->state->audio_clock_frames;
  x->state->scrub_active = true;
}

void useless_taper_scrub_end(t_useless_taper* x) {
  x->state->scrub_active = false;
  x->state->scrub_initialized = false;
  x->state->scrub_velocity = 0.0;
  x->state->scrub_target_gain = 0.0;
}

void useless_taper_loop(t_useless_taper* x, long enabled, long start, long end) {
  const auto result = x->state->engine.setLoop(start, end, enabled != 0);
  post_result(x, result, "loop");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_record(t_useless_taper* x) {
  if (try_commit_record(x, "record")) {
    return;
  }
  const auto transport = x->state->engine.transport();
  const auto result = x->state->engine.startRecord(transport.activeTrack, transport.playheadSample);
  if (result.ok()) {
    x->state->record_peak = 0.0f;
    reset_record_preview(x, transport.activeTrack, transport.playheadSample);
  }
  post_result(x, result, "record");
}

void useless_taper_record_start(t_useless_taper* x, long track, long sample) {
  const auto result = x->state->engine.startRecord(static_cast<int>(track), sample);
  if (result.code == ErrorCode::InvalidState) {
    static_cast<void>(try_commit_record(x, "record_start"));
    return;
  }
  if (result.ok()) {
    x->state->record_peak = 0.0f;
    reset_record_preview(x, static_cast<int>(track), sample);
  }
  post_result(x, result, "record_start");
}

void useless_taper_record_stop(t_useless_taper* x) {
  if (!try_commit_record(x, "record_stop")) {
    object_error(reinterpret_cast<t_object*>(x), "record_stop failed: %s", useless_taper::errorCodeName(ErrorCode::InvalidState));
  }
}

void useless_taper_split(t_useless_taper* x) {
  int left_id = 0;
  int right_id = 0;
  const auto result = x->state->engine.splitSelectedAtPlayhead(&left_id, &right_id);
  post_result(x, result, "split");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_lift(t_useless_taper* x) {
  const auto result = x->state->engine.liftSelectedTake();
  post_result(x, result, "lift");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_drop(t_useless_taper* x) {
  int take_id = 0;
  const auto result = x->state->engine.dropClipboardAtPlayhead(&take_id);
  post_result(x, result, "drop");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_merge_drop(t_useless_taper* x) {
  int take_id = 0;
  const auto result = x->state->engine.mergeDropClipboardAtPlayhead(&take_id);
  post_result(x, result, "merge_drop");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_join(t_useless_taper* x) {
  int take_id = 0;
  const auto result = x->state->engine.joinSelectedTake(&take_id);
  post_result(x, result, "join");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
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
  post_result(x, result, "slide");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_slide_end(t_useless_taper* x) {
  post_result(x, x->state->engine.endSlideGesture(), "slide_end");
}

void useless_taper_undo(t_useless_taper* x) {
  const auto result = x->state->engine.undo();
  post_result(x, result, "undo");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_redo(t_useless_taper* x) {
  const auto result = x->state->engine.redo();
  post_result(x, result, "redo");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_select(t_useless_taper* x, long take_id) {
  const auto result = x->state->engine.selectTake(static_cast<int>(take_id));
  post_result(x, result, "select");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_select_toggle(t_useless_taper* x, long take_id) {
  const auto result = x->state->engine.toggleTakeSelection(static_cast<int>(take_id));
  post_result(x, result, "select_toggle");
  if (result.ok()) {
    useless_taper_snapshot(x);
  }
}

void useless_taper_track(t_useless_taper* x, long track) {
  post_result(x, x->state->engine.setActiveTrack(static_cast<int>(track)), "track");
  useless_taper_snapshot(x);
}

void useless_taper_snapshot(t_useless_taper* x) {
  const auto snap = x->state->engine.uiSnapshot();

  t_atom atoms[4 + useless_taper::kWaveformBins];
  atom_setlong(&atoms[0], static_cast<long>(snap.transport.playheadSample));
  atom_setlong(&atoms[1], snap.transport.activeTrack);
  atom_setlong(&atoms[2], snap.transport.selectedTakeId);
  atom_setlong(&atoms[3], snap.transport.isPlaying ? 1 : 0);
  atom_setlong(&atoms[4], snap.transport.isRecording ? 1 : 0);
  atom_setlong(&atoms[5], snap.transport.direction);
  atom_setfloat(&atoms[6], snap.transport.actualSpeed);
  atom_setlong(&atoms[7], snap.takeCount);
  outlet_anything(x->snapshot_outlet, gensym("transport"), 8, atoms);

  atom_setlong(&atoms[0], snap.transport.loopEnabled ? 1 : 0);
  atom_setlong(&atoms[1], static_cast<long>(snap.transport.loopStartSample));
  atom_setlong(&atoms[2], static_cast<long>(snap.transport.loopEndSample));
  outlet_anything(x->snapshot_outlet, gensym("loop"), 3, atoms);

  atom_setlong(&atoms[0], snap.canUndo ? 1 : 0);
  atom_setlong(&atoms[1], snap.canRedo ? 1 : 0);
  outlet_anything(x->snapshot_outlet, gensym("undo"), 2, atoms);

  atom_setlong(&atoms[0], snap.clipboardValid ? 1 : 0);
  atom_setlong(&atoms[1], static_cast<long>(snap.clipboardLengthSamples));
  outlet_anything(x->snapshot_outlet, gensym("clipboard"), 2, atoms);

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

  if (x->state->record_preview_valid.load(std::memory_order_relaxed) != 0 && snap.transport.isRecording) {
    atom_setlong(&atoms[0], x->state->record_preview_track.load(std::memory_order_relaxed));
    atom_setlong(&atoms[1], static_cast<long>(x->state->record_preview_start.load(std::memory_order_relaxed)));
    atom_setlong(&atoms[2], static_cast<long>(x->state->record_preview_length.load(std::memory_order_relaxed)));
    atom_setlong(&atoms[3], useless_taper::kWaveformBins);
    for (int bin = 0; bin < useless_taper::kWaveformBins; ++bin) {
      atom_setfloat(&atoms[4 + bin], x->state->record_preview_waveform[static_cast<size_t>(bin)].load(std::memory_order_relaxed));
    }
    outlet_anything(x->snapshot_outlet, gensym("recording"), 4 + useless_taper::kWaveformBins, atoms);
  }

  outlet_anything(x->snapshot_outlet, gensym("snapshot_done"), 0, nullptr);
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

  if (x->state->engine.transport().isRecording && numins > 0 && ins != nullptr && ins[0] != nullptr) {
    for (long i = 0; i < sampleframes; ++i) {
      x->state->input_left[static_cast<size_t>(i)] = static_cast<float>(ins[0][i]);
      x->state->input_right[static_cast<size_t>(i)] =
          numins > 1 && ins[1] != nullptr ? static_cast<float>(ins[1][i]) : x->state->input_left[static_cast<size_t>(i)];
      x->state->record_peak =
          std::max(x->state->record_peak,
                   std::max(std::abs(x->state->input_left[static_cast<size_t>(i)]),
                            std::abs(x->state->input_right[static_cast<size_t>(i)])));
    }
    static_cast<void>(x->state->engine.recordInputBlock({x->state->input_left.data(),
                                                         x->state->input_right.data(),
                                                         static_cast<int64_t>(sampleframes)}));
    static_cast<void>(x->state->record_preview_frames.fetch_add(static_cast<int64_t>(sampleframes), std::memory_order_relaxed));
    const int64_t start = x->state->record_preview_start.load(std::memory_order_relaxed);
    const int64_t playhead = x->state->engine.transport().playheadSample;
    x->state->record_preview_length.store(std::max<int64_t>(1, std::abs(playhead - start) + 1), std::memory_order_relaxed);
    float blockPeak = 0.0f;
    for (long i = 0; i < sampleframes; ++i) {
      blockPeak = std::max(blockPeak,
                           std::max(std::abs(x->state->input_left[static_cast<size_t>(i)]),
                                    std::abs(x->state->input_right[static_cast<size_t>(i)])));
    }
    const int cursor = x->state->record_preview_cursor.fetch_add(1, std::memory_order_relaxed);
    const int bin = cursor % useless_taper::kWaveformBins;
    x->state->record_preview_waveform[static_cast<size_t>(bin)].store(std::min(1.0f, blockPeak), std::memory_order_relaxed);
    if (cursor < useless_taper::kWaveformBins) {
      for (int fill = bin + 1; fill < useless_taper::kWaveformBins; ++fill) {
        x->state->record_preview_waveform[static_cast<size_t>(fill)].store(std::min(1.0f, blockPeak), std::memory_order_relaxed);
      }
    }
    x->state->record_preview_valid.store(1, std::memory_order_relaxed);
  }

  const bool scrub_active = x->state->scrub_active;
  if (scrub_active) {
    std::fill(x->state->output_left.begin(), x->state->output_left.begin() + sampleframes, 0.0f);
    std::fill(x->state->output_right.begin(), x->state->output_right.begin() + sampleframes, 0.0f);
  } else {
    static_cast<void>(x->state->engine.processPlaybackBlock({x->state->output_left.data(),
                                                             x->state->output_right.data(),
                                                             static_cast<int64_t>(sampleframes)}));
  }

  for (long i = 0; i < sampleframes; ++i) {
    float left = x->state->output_left[static_cast<size_t>(i)];
    float right = x->state->output_right[static_cast<size_t>(i)];
    if (x->state->scrub_active) {
      const double remaining = x->state->scrub_target - x->state->scrub_position;
      if (std::abs(remaining) < std::abs(x->state->scrub_velocity)) {
        x->state->scrub_position = x->state->scrub_target;
        x->state->scrub_velocity = 0.0;
        x->state->scrub_target_gain = 0.0;
      } else {
        x->state->scrub_position += x->state->scrub_velocity;
      }

      const double gainSmoothing = x->state->scrub_target_gain > x->state->scrub_gain ? 0.01 : 0.003;
      x->state->scrub_gain += (x->state->scrub_target_gain - x->state->scrub_gain) * gainSmoothing;
      const auto sample = read_mix_linear(x->state->engine, x->state->scrub_position);
      const float gain = static_cast<float>(x->state->scrub_gain);
      left += sample[0] * gain;
      right += sample[1] * gain;
    }
    outs[0][i] = left;
    outs[1][i] = right;
  }
  x->state->audio_clock_frames += static_cast<int64_t>(sampleframes);
}

void useless_taper_dsp64(t_useless_taper* x, t_object* dsp64, short*, double, long, long) {
  object_method(dsp64, gensym("dsp_add64"), x, useless_taper_perform64, 0, nullptr);
}

void useless_taper_free(t_useless_taper* x) {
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
  dsp_setup(reinterpret_cast<t_pxobject*>(x), 2);
  x->snapshot_outlet = outlet_new(x, nullptr);
  outlet_new(x, "signal");
  outlet_new(x, "signal");
  x->state = new State();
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
  class_addmethod(c, reinterpret_cast<method>(useless_taper_play), "play", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_stop), "stop", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_reverse), "reverse", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_direction), "direction", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_speed), "speed", A_FLOAT, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_seek), "seek", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_scrub), "scrub", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_scrub_end), "scrub_end", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_loop), "loop", A_LONG, A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_record), "record", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_record_start), "record_start", A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_record_stop), "record_stop", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_split), "split", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_lift), "lift", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_drop), "drop", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_merge_drop), "merge_drop", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_join), "join", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_slide_begin), "slide_begin", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_slide), "slide", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_slide_end), "slide_end", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_undo), "undo", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_redo), "redo", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_select), "select", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_select_toggle), "select_toggle", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_track), "track", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_snapshot), "snapshot", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_snapshot), "refresh", 0);

  class_dspinit(c);
  class_register(CLASS_BOX, c);
  s_useless_taper_class = c;
}
