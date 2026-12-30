#!/bin/bash
set -euo pipefail
export PATH=/usr/bin:/bin:/usr/sbin:/sbin
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
curl --proto '=https' --proto-redir '=https' --retry 2 -fsSL 'https://github.com/toamdou/XYIntelBattery/releases/download/1.0/Xingyao14-Battery-1.0.zip' -o "$dir/package.zip"
echo 'a40e45bc36e7e67cffb37d73e6f73a322ef9884888e5c3570f972f2eff25b56a  package.zip' | (cd "$dir" && shasum -a 256 -c -)
unzip -q "$dir/package.zip" -d "$dir"
bash "$dir/Xingyao14-Battery-1.0/Install.command" "$@"
