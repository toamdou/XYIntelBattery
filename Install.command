#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
pkg='Xingyao14-Battery-R48-Offline-1.0.zip'
[[ -f "$pkg" ]] || { echo "请将 $pkg 放在脚本旁，或直接双击解压后的 Install.command。"; exit 1; }
echo 'c9d106ff6a93a4e088293ce03584dbff8c325e017e26b9bd5e609b205b71f2b1  Xingyao14-Battery-R48-Offline-1.0.zip' | /usr/bin/shasum -a 256 -c -
dir=$(/usr/bin/mktemp -d)
trap 'rm -rf "$dir"' EXIT
/usr/bin/unzip -q "$pkg" -d "$dir"
/bin/bash "$dir/Xingyao14-Battery-R48-Offline-1.0/Install.command" "$@"
