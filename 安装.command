#!/bin/zsh
set -eu
cd "${0:A:h}"
echo '将备份 OpenCore 配置，安装实验版电池插件并允许 PanelBridge 写入 80% 限充策略。不会自动重启。'
sudo /usr/bin/python3 -I install.py install
