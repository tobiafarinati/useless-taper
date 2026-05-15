#!/usr/bin/env bash
set -euo pipefail

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
sdk_path="${MAX_SDK_PATH:-$root_dir/vendor/max-sdk}"

if [[ ! -d "$sdk_path/source/max-sdk-base" ]]; then
  echo "Max SDK not found at: $sdk_path" >&2
  echo "Clone it with: git clone --recursive https://github.com/Cycling74/max-sdk.git vendor/max-sdk" >&2
  exit 1
fi

cmake -S "$root_dir/max" -B "$root_dir/build/max" -DMAX_SDK_PATH="$sdk_path"
cmake --build "$root_dir/build/max"

if [[ "$(uname)" == "Darwin" ]]; then
  codesign --force --deep -s - "$root_dir/build/max/externals/useless.taper~.mxo" >/dev/null 2>&1 || true
  xattr -cr "$root_dir/build/max/externals/useless.taper~.mxo" >/dev/null 2>&1 || true
fi

rm -rf "$root_dir/max/externals/useless.taper~.mxo"
cp -R "$root_dir/build/max/externals/useless.taper~.mxo" "$root_dir/max/externals/useless.taper~.mxo"

if [[ "$(uname)" == "Darwin" ]]; then
  xattr -cr "$root_dir/max/externals/useless.taper~.mxo" >/dev/null 2>&1 || true
fi

echo "Built: $root_dir/build/max/externals/useless.taper~.mxo"
echo "Copied: $root_dir/max/externals/useless.taper~.mxo"
