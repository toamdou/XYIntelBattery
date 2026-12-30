#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
pkg='Xingyao14-Battery-R39-Offline-1.0.zip'
[[ -f "$pkg" ]] || { echo "请将 $pkg 放在脚本旁，或直接双击解压后的 Install.command。"; exit 1; }
echo 'ca449f45ecc709a101d3c80d588b5ac748ebfae825b4e30b79bf7c884e018e76  Xingyao14-Battery-R39-Offline-1.0.zip' | /usr/bin/shasum -a 256 -c -
dir=$(/usr/bin/mktemp -d)
trap 'rm -rf "$dir"' EXIT
/usr/bin/unzip -q "$pkg" -d "$dir"
/bin/bash "$dir/Xingyao14-Battery-R39-Offline-1.0/Install.command" "$@"
