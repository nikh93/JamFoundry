#!/usr/bin/env bash
# Turns a macOS build into the app Mac users get: JamFoundry.app with the resources
# (Contents/Resources/resources), the read-me and licences, Ton Tuner and the bundled
# third-party plugins (Contents/PlugIns), signed ad hoc so it starts on Apple Silicon.
#
#   tools/mac/bundle.sh [build folder] [configuration] [output folder] [--no-plugins]
#
# Defaults: build Release dist. Afterwards <output>/JamFoundry.app is complete and
# <output>/Ton Tuner.component is the tuner as an Audio Unit (Logic Pro, GarageBand).
set -euo pipefail

root="$(cd "$(dirname "$0")/../.." && pwd)"
build="${1:-build}"
config="${2:-Release}"
out="${3:-dist}"
plugins=1
for arg in "$@"; do [ "$arg" = "--no-plugins" ] && plugins=0; done

cd "$root"
app_src="$build/JamFoundry_artefacts/$config/JamFoundry.app"
[ -d "$app_src" ] || { echo "No $app_src - build the JamFoundry target first (tools/mac/build.sh)." >&2; exit 1; }

mkdir -p "$out"
app="$out/JamFoundry.app"
rm -rf "$app"
ditto "$app_src" "$app"

contents="$app/Contents"
res="$contents/Resources"
plug="$contents/PlugIns"
mkdir -p "$res/licenses" "$plug"

# The shipped models, IRs, drum and guitar samples (AppPaths::packageFolder).
ditto resources "$res/resources"
cp docs/Arrangement.md "$res/resources/Handbuch.md"   # the handbook the tutorials and the MCP tool help open
cp packaging/LIESMICH.txt packaging/LIESMICH-Mac.txt "$res/"

# Licences of the code inside the app.
cp third_party/rubberband/COPYING "$res/licenses/RubberBand-GPL.txt"
cp third_party/setBfree/COPYING "$res/licenses/setBfree-GPL.txt"
cp third_party/NeuralAmpModelerCore/LICENSE "$res/licenses/NeuralAmpModelerCore-MIT.txt"
cp third_party/JUCE/LICENSE.md "$res/licenses/JUCE-LICENSE.md"
cp packaging/licenses/* "$res/licenses/"
cp LICENSE "$res/licenses/JamFoundry-GPL-3.0.txt"

# Our own tuner: VST3 for the app (and other hosts), the AU next to the app.
tuner="$build/TonTuner_artefacts/$config"
if [ -d "$tuner/VST3/Ton Tuner.vst3" ]; then
    ditto "$tuner/VST3/Ton Tuner.vst3" "$plug/Ton Tuner.vst3"
else
    echo "WARNING: Ton Tuner.vst3 not built (target TonTuner_VST3)" >&2
fi
if [ -d "$tuner/AU/Ton Tuner.component" ]; then
    rm -rf "$out/Ton Tuner.component"
    ditto "$tuner/AU/Ton Tuner.component" "$out/Ton Tuner.component"
fi

# Mac plugins kept in the repository (those the makers do not offer as a plain download).
if [ -d packaging/plugins/macos ]; then
    find packaging/plugins/macos -mindepth 1 -maxdepth 1 -name '*.vst3' -print0 | while IFS= read -r -d '' bundle; do
        ditto "$bundle" "$plug/$(basename "$bundle")"
    done
fi

# The same third-party plugins as on Windows and Linux, in their Mac builds.
if [ "$plugins" = 1 ]; then
    tools/mac/fetch-plugins.sh "$plug" "$res/licenses"
fi

# Signing: every plugin needs a signature of its own (the makers' stays when it is valid),
# then the app is signed ad hoc as a whole. Without a signature Apple Silicon refuses to start
# it; ad hoc means "unknown developer" for Gatekeeper (see LIESMICH-Mac.txt).
sign() { codesign --force --sign - --timestamp=none "$1"; }
for bundle in "$plug"/*.vst3 "$out/Ton Tuner.component"; do
    [ -e "$bundle" ] || continue
    if ! codesign --verify --strict "$bundle" 2>/dev/null; then
        sign "$bundle"
    fi
done
sign "$app"
codesign --verify --strict --verbose=1 "$app"

echo "Bundled: $app"
echo "  resources: $(du -sh "$res/resources" | cut -f1)"
echo "  plugins:   $(ls "$plug" | tr '\n' ' ')"
