#!/usr/bin/env bash
set -eux -o pipefail -o posix

cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_STANDARD=23 \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=on

ln -sf build/compile_commands.json compile_commands.json

cmake --build build -j

cmake --install build --prefix build/stage
