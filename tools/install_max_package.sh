#!/usr/bin/env bash
set -euo pipefail

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
package_dir="$HOME/Documents/Max 9/Packages/UselessTaper"
package_parent="$(dirname "$package_dir")"

"$root_dir/tools/build_max_external.sh"

mkdir -p "$package_parent"

if [[ -e "$package_dir" && ! -L "$package_dir" ]]; then
  rm -rf "$package_dir"
fi
ln -sfn "$root_dir/max" "$package_dir"

echo "Installed Max package:"
echo "$package_dir -> $root_dir/max"
echo
echo "Open this patch in Max:"
echo "$root_dir/max/patchers/useless_taper_ui_v0.maxpat"
