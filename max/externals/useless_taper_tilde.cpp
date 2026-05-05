#include "c74_msp.h"
#include "useless_taper_core/engine.hpp"

#include <algorithm>
#include <vector>

namespace {

using namespace c74::max;
using useless_taper::Engine;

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

void useless_taper_play(t_useless_taper* x) {
  post_result(x, x->state->engine.play(), "play");
}

void useless_taper_stop(t_useless_taper* x) {
  post_result(x, x->state->engine.stop(), "stop");
}

void useless_taper_seek(t_useless_taper* x, long sample) {
  post_result(x, x->state->engine.seek(sample), "seek");
}

void useless_taper_loop(t_useless_taper* x, long enabled, long start, long end) {
  post_result(x, x->state->engine.setLoop(start, end, enabled != 0), "loop");
}

void useless_taper_record_start(t_useless_taper* x, long track, long sample) {
  post_result(x, x->state->engine.startRecord(static_cast<int>(track), sample), "record_start");
}

void useless_taper_record_stop(t_useless_taper* x) {
  int take_id = 0;
  post_result(x, x->state->engine.stopRecord(&take_id), "record_stop");
  if (take_id > 0) {
    object_post(reinterpret_cast<t_object*>(x), "recorded take %d", take_id);
  }
}

void useless_taper_split(t_useless_taper* x) {
  int left_id = 0;
  int right_id = 0;
  post_result(x, x->state->engine.splitSelectedAtPlayhead(&left_id, &right_id), "split");
}

void useless_taper_lift(t_useless_taper* x) {
  post_result(x, x->state->engine.liftSelectedTake(), "lift");
}

void useless_taper_drop(t_useless_taper* x) {
  int take_id = 0;
  post_result(x, x->state->engine.dropClipboardAtPlayhead(&take_id), "drop");
}

void useless_taper_join(t_useless_taper* x) {
  int take_id = 0;
  post_result(x, x->state->engine.joinSelectedTake(&take_id), "join");
}

void useless_taper_undo(t_useless_taper* x) {
  post_result(x, x->state->engine.undo(), "undo");
}

void useless_taper_redo(t_useless_taper* x) {
  post_result(x, x->state->engine.redo(), "redo");
}

void useless_taper_snapshot(t_useless_taper* x) {
  const auto snap = x->state->engine.uiSnapshot();

  t_atom atoms[8];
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
    outlet_anything(x->snapshot_outlet, gensym("take"), 8, atoms);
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
    }
    static_cast<void>(x->state->engine.recordInputBlock({x->state->input_left.data(),
                                                         x->state->input_right.data(),
                                                         static_cast<int64_t>(sampleframes)}));
  }

  static_cast<void>(x->state->engine.processPlaybackBlock({x->state->output_left.data(),
                                                           x->state->output_right.data(),
                                                           static_cast<int64_t>(sampleframes)}));

  for (long i = 0; i < sampleframes; ++i) {
    outs[0][i] = x->state->output_left[static_cast<size_t>(i)];
    outs[1][i] = x->state->output_right[static_cast<size_t>(i)];
  }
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
  class_addmethod(c, reinterpret_cast<method>(useless_taper_seek), "seek", A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_loop), "loop", A_LONG, A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_record_start), "record_start", A_LONG, A_LONG, 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_record_stop), "record_stop", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_split), "split", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_lift), "lift", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_drop), "drop", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_join), "join", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_undo), "undo", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_redo), "redo", 0);
  class_addmethod(c, reinterpret_cast<method>(useless_taper_snapshot), "snapshot", 0);

  class_dspinit(c);
  class_register(CLASS_BOX, c);
  s_useless_taper_class = c;
}
