#!/usr/bin/env bash
set -euo pipefail

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="$root_dir/build/cpp_tests"

mkdir -p "$build_dir"

c++ -std=c++17 -Wall -Wextra -Werror \
  -I"$root_dir/include" \
  -I"$root_dir/vendor/miniaudio" \
  "$root_dir/src/useless_taper_core/audio_file.cpp" \
  "$root_dir/src/useless_taper_core/analog/tape_path.cpp" \
  "$root_dir/src/useless_taper_core/analog/transport_motor.cpp" \
  "$root_dir/src/useless_taper_core/engine.cpp" \
  "$root_dir/src/useless_taper_core/engine_controller.cpp" \
  "$root_dir/src/useless_taper_core/engine_transport.cpp" \
  "$root_dir/src/useless_taper_core/engine_loop.cpp" \
  "$root_dir/src/useless_taper_core/engine_edit.cpp" \
  "$root_dir/src/useless_taper_core/engine_record.cpp" \
  "$root_dir/src/useless_taper_core/engine_snapshot_builder.cpp" \
  "$root_dir/src/useless_taper_core/engine_transfer.cpp" \
  "$root_dir/src/useless_taper_core/project_serializer.cpp" \
  "$root_dir/tools/cpp_tests/core_smoke_test.cpp" \
  -o "$build_dir/core_smoke_test"

c++ -std=c++17 -Wall -Wextra -Werror \
  -I"$root_dir/include" \
  -I"$root_dir/vendor/miniaudio" \
  "$root_dir/src/useless_taper_core/audio_file.cpp" \
  "$root_dir/src/useless_taper_core/analog/tape_path.cpp" \
  "$root_dir/src/useless_taper_core/analog/transport_motor.cpp" \
  "$root_dir/src/useless_taper_core/engine.cpp" \
  "$root_dir/src/useless_taper_core/engine_controller.cpp" \
  "$root_dir/src/useless_taper_core/engine_transport.cpp" \
  "$root_dir/src/useless_taper_core/engine_loop.cpp" \
  "$root_dir/src/useless_taper_core/engine_edit.cpp" \
  "$root_dir/src/useless_taper_core/engine_record.cpp" \
  "$root_dir/src/useless_taper_core/engine_snapshot_builder.cpp" \
  "$root_dir/src/useless_taper_core/engine_transfer.cpp" \
  "$root_dir/src/useless_taper_core/project_serializer.cpp" \
  "$root_dir/tools/cpp_tests/golden_fixture_parity_test.cpp" \
  -o "$build_dir/golden_fixture_parity_test"

"$build_dir/core_smoke_test"
"$build_dir/golden_fixture_parity_test" "$root_dir/fixtures/useless_taper_core_golden.json"
