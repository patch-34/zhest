#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
if [[ "$(uname -s)" != Darwin ]]; then echo "Requires macOS."; exit 1; fi
exec > >(tee build.log) 2>&1
sw_vers
uname -m
if ! xcrun --sdk macosx --show-sdk-path; then echo "Run xcode-select --install"; exit 1; fi
xcrun clang++ --version
export PATH="/Applications/CMake.app/Contents/bin:/opt/homebrew/bin:/usr/local/bin:$PATH"
if ! command -v cmake; then echo "Install CMake 3.22+ from https://cmake.org/download/"; exit 1; fi
cmake --version
export CMAKE_BUILD_PARALLEL_LEVEL=3
cmake -S . -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --target CheckEngine
./build/CheckEngine
cmake --build build --target Zhest_AU Zhest_VST3
out="build/Zhest_artefacts/Release"
for f in "$out/AU/P34 ZHEST.component" "$out/VST3/P34 ZHEST.vst3"; do
  test -x "$f/Contents/MacOS/P34 ZHEST"
  /usr/bin/codesign --force --sign - --timestamp=none "$f"
  /usr/bin/codesign --verify --strict "$f"
done
echo "Build complete. Both plug-ins are in $out. Nothing has been installed."
if [[ -z "${CI:-}" ]]; then open "$out"; fi
