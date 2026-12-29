#!/bin/bash
# Standalone universal build. Never change the user's development build or install anything.
set -euo pipefail
cd "$(dirname "$0")"
[[ $(uname -s) == Darwin ]]
export PATH="/Applications/CMake.app/Contents/bin:/opt/homebrew/bin:/usr/local/bin:$PATH"
cmake -S . -B build-universal -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 -DCMAKE_OSX_ARCHITECTURES='x86_64;arm64'
cmake --build build-universal -j 3 --target CheckEngine
build-universal/CheckEngine
cmake --build build-universal -j 3 --target Zhest_AU Zhest_VST3
out=build-universal/Zhest_artefacts/Release
for bundle in "$out/AU/P34 ZHEST.component" "$out/VST3/P34 ZHEST.vst3"; do
    lipo -verify_arch x86_64 arm64 "$bundle/Contents/MacOS/P34 ZHEST"
    # A local ad hoc code seal is needed on Apple silicon. No Developer ID.
    codesign --force --sign - --timestamp=none "$bundle"
    codesign --verify --all-architectures --strict "$bundle"
done
