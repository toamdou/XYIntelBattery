#!/bin/zsh
set -eu
cd "${0:A:h}"
sudo /usr/bin/python3 -I install.py rollback
