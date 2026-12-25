#!/bin/zsh
cd "$(dirname "$0")"
echo "Pillars Lab: http://127.0.0.1:8836/"
python3 -m http.server 8836 --bind 127.0.0.1
