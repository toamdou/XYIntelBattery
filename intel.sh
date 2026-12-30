#!/bin/sh
set -eu
cd "$(dirname "$0")"
out=build/XYIntelBattery.kext
mkdir -p "$out/Contents/MacOS"
: "${SDK:=deps/MacKernelSDK}" "${LILU:=deps/Lilu}" "${VSMC:=deps/VirtualSMC}" "${OCVALIDATE:=deps/ocvalidate}"
set -- -arch x86_64 -mmacosx-version-min=11.0 -mkernel -fno-builtin -fno-common -nostdinc -I"$SDK/Headers" -DKERNEL -DKERNEL_PRIVATE -DDRIVER_PRIVATE -DAPPLE -DNeXT -Os -Wall
sed 's/XYBatteryProbe/XYIntelBattery/g' kmod.c | clang "$@" -x c -c - -o build/intel_kmod.o
clang++ "$@" -std=c++17 -fapple-kext -fno-rtti -fno-exceptions -DPRODUCT_NAME=XYIntelBattery -DMODULE_VERSION=1.0.0 -I"$LILU/Lilu" -I"$VSMC" -c XYIntelBattery.cpp -o build/intel.o
clang++ "$@" -std=c++17 -fapple-kext -fno-rtti -fno-exceptions -DPRODUCT_NAME=XYIntelBattery -DMODULE_VERSION=1.0.0 -I"$LILU/Lilu" -c lilu.cpp -o build/lilu.o
clang++ -arch x86_64 -mmacosx-version-min=11.0 -nostdlib -Xlinker -kext build/intel_kmod.o build/intel.o build/lilu.o -L"$SDK/Library/x86_64" -lkmod -lcc_kext -o "$out/Contents/MacOS/XYIntelBattery"
python3 - <<'PY'
import plistlib
from pathlib import Path
p=plistlib.loads(Path('Info.plist').read_bytes().replace(b'XYBatteryProbe', b'XYIntelBattery'))
p['IOKitPersonalities']['XYIntelBattery'].update(IOProviderClass='IOResources',IOResourceMatch='IOKit',IOProbeScore=10000)
p['OSBundleLibraries'].update({'as.vit9696.VirtualSMC':'1.3.9','as.vit9696.Lilu':'1.7.3','com.apple.kpi.bsd':'19.0'})
Path('build/XYIntelBattery.kext/Contents/Info.plist').write_bytes(plistlib.dumps(p))
PY
codesign --force --sign - "$out"
codesign --verify --strict "$out"
clang -arch x86_64 -mmacosx-version-min=12.0 -Wall -Werror -Os -fobjc-arc bridge.c obc.m -framework Foundation -framework IOKit -framework CoreFoundation -o build/xybattery
codesign --force --sign - build/xybattery
