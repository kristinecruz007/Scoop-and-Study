#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
if ! command -v cmake >/dev/null 2>&1; then
  echo 'Install CMake first (https://cmake.org/download/), then run this file again.'
  echo 'If you use Homebrew, the command is: brew install cmake'
  read -r -p 'Press Return to close. ' _
  exit 1
fi
if ! xcrun --find clang++ >/dev/null 2>&1; then
  echo 'Install Apple Command Line Tools first: xcode-select --install'
  read -r -p 'Press Return to close. ' _
  exit 1
fi
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
open "build/ScoopAndStudy.app"
