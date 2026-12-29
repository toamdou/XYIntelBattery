#!/bin/zsh
cd "${0:A:h}"
./xybattery --check
ioreg -rc XYIntelBattery -d1 -w0 | grep KeysSubmitted
ioreg -rc IOPMrootDomain -d1 -w0 | grep 'Supported Features' | grep -o '"VAC-T"=[^,}]*' || echo '尚未发现 VAC-T'
pmset -g | grep -i VACT || echo '未发现 VACTDisabled'
pmset -g batt
system_profiler SPPowerDataType | grep -Ei 'Condition:|Capacity|Cycle Count:|状况：|状态：|容量：|循环计数：'
launchctl print system/local.xingyao.battery 2>/dev/null | grep 'state = ' | head -1
open 'x-apple.systempreferences:com.apple.Battery-Settings.extension'
