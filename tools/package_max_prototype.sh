#!/usr/bin/env bash
set -euo pipefail

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
dist_dir="$root_dir/dist"
package_name="UselessTaper"
package_dir="$dist_dir/$package_name"
zip_path="$dist_dir/${package_name}-prototype.zip"
readme_path="$root_dir/dist/README_PROTOTYPE.txt"

required_paths=(
  "$root_dir/max/package-info.json"
  "$root_dir/max/patchers/useless_taper_ui_v0.maxpat"
  "$root_dir/max/patchers/useless_taper_timeline.js"
  "$root_dir/max/patchers/useless_taper_mixer_adapter.js"
  "$root_dir/max/patchers/useless_taper_input_adapter.js"
  "$root_dir/max/patchers/useless_taper_grid_division.js"
  "$readme_path"
)

for required_path in "${required_paths[@]}"; do
  if [[ ! -e "$required_path" ]]; then
    echo "Required packaging asset is missing: $required_path" >&2
    exit 1
  fi
done

"$root_dir/tools/build_max_external.sh"

external_path="$root_dir/max/externals/useless.taper~.mxo"
if [[ ! -d "$external_path" ]]; then
  echo "Built external is missing: $external_path" >&2
  exit 1
fi

rm -rf "$package_dir" "$zip_path"
mkdir -p "$package_dir/externals" "$package_dir/patchers"

cp "$root_dir/max/package-info.json" "$package_dir/package-info.json"
cp -R "$external_path" "$package_dir/externals/"
cp "$root_dir/max/patchers/useless_taper_ui_v0.maxpat" "$package_dir/patchers/"
cp "$root_dir/max/patchers/useless_taper_timeline.js" "$package_dir/patchers/"
cp "$root_dir/max/patchers/useless_taper_mixer_adapter.js" "$package_dir/patchers/"
cp "$root_dir/max/patchers/useless_taper_input_adapter.js" "$package_dir/patchers/"
cp "$root_dir/max/patchers/useless_taper_grid_division.js" "$package_dir/patchers/"
cp "$readme_path" "$package_dir/README.txt"

if [[ "$(uname)" == "Darwin" ]]; then
  xattr -cr "$package_dir" >/dev/null 2>&1 || true
fi

(
  cd "$dist_dir"
  ditto -c -k --norsrc --noextattr --noqtn --noacl --keepParent "$package_name" "$zip_path"
)

echo "Packaged prototype:"
echo "$zip_path"
