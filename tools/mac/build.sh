#!/usr/bin/env bash
# Builds JamFoundry on a Mac (Apple Silicon or Intel): app, tests and Ton Tuner with
# CMake and Ninja into build/, runs the unit tests and bundles dist/JamFoundry.app with
# resources and plugins. Needs the Xcode Command Line Tools (xcode-select --install),
# CMake and Ninja (brew install cmake ninja).
#
#   tools/mac/build.sh                 native architecture, everything
#   tools/mac/build.sh --universal     Apple Silicon and Intel in one app (as the release)
#   tools/mac/build.sh --no-tests      skip the unit tests
#   tools/mac/build.sh --no-plugins    skip downloading the third-party plugins
set -euo pipefail

root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
archs=""
tests=1
bundle_args=()
for arg in "$@"; do
    case "$arg" in
        --universal) archs="arm64;x86_64" ;;
        --no-tests) tests=0 ;;
        --no-plugins) bundle_args+=(--no-plugins) ;;
        *) echo "unknown option $arg" >&2; exit 2 ;;
    esac
done

for tool in cmake ninja clang++; do
    command -v "$tool" > /dev/null || { echo "$tool is missing (xcode-select --install; brew install cmake ninja)" >&2; exit 1; }
done
[ -f third_party/JUCE/CMakeLists.txt ] || git submodule update --init --recursive

configure=(-S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DJAMFOUNDRY_DEV_PLUGINS=OFF)
[ -n "$archs" ] && configure+=("-DCMAKE_OSX_ARCHITECTURES=$archs")
cmake "${configure[@]}"
cmake --build build --target JamFoundry JamFoundryTests TonTuner_VST3 TonTuner_AU --parallel

if [ "$tests" = 1 ]; then
    build/JamFoundryTests_artefacts/Release/JamFoundryTests
fi
tools/mac/bundle.sh build Release dist ${bundle_args[@]+"${bundle_args[@]}"}
echo "Start: open dist/JamFoundry.app"
