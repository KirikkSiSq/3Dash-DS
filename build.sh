#!/bin/bash
# One-command build (Linux / macOS / WSL).  ./build.sh  ->  3Dash.nds
set -e
cd "$(dirname "$0")"
if ! command -v arm-none-eabi-gcc >/dev/null; then
  if command -v apt-get >/dev/null; then sudo apt-get update && sudo apt-get install -y gcc-arm-none-eabi libnewlib-arm-none-eabi python3 python3-pil make gcc
  elif command -v brew >/dev/null; then brew install arm-none-eabi-gcc python pillow make
  else echo "Install arm-none-eabi-gcc, python3 + Pillow and make (or use build-docker.sh)"; exit 1; fi
fi
make -j"$(nproc 2>/dev/null || sysctl -n hw.ncpu)"
