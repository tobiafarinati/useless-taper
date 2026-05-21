#!/usr/bin/env bash
set -euo pipefail

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

cd "$root_dir"

node tools/run_useless_taper_engine_tests.js
node tools/run_useless_taper_input_adapter_tests.js
node tools/run_useless_taper_timeline_ui_sync_tests.js
node tools/run_useless_taper_fuzz_tests.js
node tools/export_useless_taper_golden_fixtures.js
bash tools/run_useless_taper_cpp_tests.sh

if [[ -d vendor/max-sdk ]]; then
  cmake -S max -B build/max -DMAX_SDK_PATH="$root_dir/vendor/max-sdk"
  cmake --build build/max
fi
