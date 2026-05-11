#!/usr/bin/env bash
set -euo pipefail

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
dist_dir="$root_dir/dist"
package_name="UselessTaper"
package_dir="$dist_dir/$package_name"
zip_path="$dist_dir/${package_name}-prototype.zip"

"$root_dir/tools/build_max_external.sh"

rm -rf "$package_dir" "$zip_path"
mkdir -p "$package_dir/externals" "$package_dir/patchers"

cp "$root_dir/max/package-info.json" "$package_dir/package-info.json"
cp -R "$root_dir/max/externals/useless.taper~.mxo" "$package_dir/externals/"
cp "$root_dir/max/patchers/useless_taper_ui_v0.maxpat" "$package_dir/patchers/"
cp "$root_dir/max/patchers/useless_taper_timeline.js" "$package_dir/patchers/"
cp "$root_dir/max/patchers/useless_taper_grid_division.js" "$package_dir/patchers/"
cp "$root_dir/dist/README_PROTOTYPE.txt" "$package_dir/README.txt"

(
  cd "$dist_dir"
  ditto -c -k --sequesterRsrc --keepParent "$package_name" "$zip_path"
)

echo "Packaged prototype:"
echo "$zip_path"
