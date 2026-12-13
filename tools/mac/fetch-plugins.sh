#!/usr/bin/env bash
# Downloads the macOS builds of the plugins the Windows and Linux packages carry, at the
# versions pinned below, and copies their .vst3 bundles into a folder (the app bundle's
# Contents/PlugIns). Licence texts go into a second folder.
#
#   tools/mac/fetch-plugins.sh <plugin folder> <licence folder>
#
# The makers publish their Mac builds as .zip, .dmg or .pkg; all three are unpacked here
# without installing anything. A plugin that cannot be fetched is reported and left out:
# the app runs without it (the "Atmo-Hall" falls back to the built-in reverb).
# Set GITHUB_TOKEN to avoid the GitHub API's rate limit for anonymous requests.
set -euo pipefail

BYOD="${BYOD:-1.3.0}"
DRAGONFLY="${DRAGONFLY:-3.2.10}"
TONE3000="${TONE3000:-v0.0.12}"

dest="${1:?plugin folder}"
licenses="${2:?licence folder}"
mkdir -p "$dest" "$licenses"
dest="$(cd "$dest" && pwd)"
licenses="$(cd "$licenses" && pwd)"
work="$(mktemp -d)"
trap 'for m in "$work"/mnt-*; do [ -d "$m" ] && hdiutil detach -quiet "$m" 2>/dev/null || true; done; rm -rf "$work"' EXIT

fetched=()
missing=()

warn() { if [ -n "${GITHUB_ACTIONS:-}" ]; then echo "::warning title=Mac plugins::$*"; else echo "WARNING: $*" >&2; fi; }

curl_get() {
    if [ -n "${GITHUB_TOKEN:-}" ]; then
        curl -sSfL --retry 3 -H "Authorization: Bearer $GITHUB_TOKEN" "$@"
    else
        curl -sSfL --retry 3 "$@"
    fi
}

# The download URL of the first asset of a GitHub release whose name matches a regex.
asset_url() { # repo tag regex
    curl_get "https://api.github.com/repos/$1/releases/tags/$2" | python3 -c '
import json, re, sys
pattern = re.compile(sys.argv[1], re.IGNORECASE)
for asset in json.load(sys.stdin).get("assets", []):
    if pattern.search(asset["name"]):
        print(asset["browser_download_url"])
        break
' "$3"
}

# Unpacks a .zip, .dmg, .pkg or tarball into a folder, and any .pkg found inside it too.
unpack() { # file folder
    local file="$1" into="$2"
    mkdir -p "$into"
    case "$file" in
        *.zip) ditto -x -k "$file" "$into" ;;
        *.dmg)
            local mount="$work/mnt-$RANDOM"
            mkdir -p "$mount"
            hdiutil attach -quiet -nobrowse -readonly -noautoopen -mountpoint "$mount" "$file"
            ditto "$mount" "$into/dmg"
            hdiutil detach -quiet "$mount" ;;
        *.pkg) pkgutil --expand-full "$file" "$into/pkg" ;;
        *.tar.gz|*.tgz|*.tar.xz) tar xf "$file" -C "$into" ;;
        *) return 1 ;;
    esac
    local inner
    while IFS= read -r inner; do
        pkgutil --expand-full "$inner" "$inner.expanded" || true
    done < <(find "$into" -name '*.pkg' -not -path '*.expanded*' -prune 2>/dev/null)
}

# Downloads a release asset, unpacks it and copies the named .vst3 bundles.
fetch() { # label repo tag asset-regex bundle...
    local label="$1" repo="$2" tag="$3" pattern="$4"
    shift 4
    local url
    url="$(asset_url "$repo" "$tag" "$pattern" || true)"
    if [ -z "$url" ]; then
        warn "$label $tag: no macOS download in the release of $repo"
        missing+=("$label")
        return 0
    fi
    local file="$work/$(basename "$url")"
    if ! curl_get -o "$file" "$url" || ! unpack "$file" "$work/$label"; then
        warn "$label: download or unpacking failed ($url)"
        missing+=("$label")
        return 0
    fi
    local bundle found
    for bundle in "$@"; do
        found="$(find "$work/$label" -type d -name "$bundle" -prune 2>/dev/null | head -n 1)"
        if [ -z "$found" ]; then
            warn "$label: $bundle not found in $(basename "$url")"
            missing+=("$bundle")
            continue
        fi
        rm -rf "$dest/$bundle"
        ditto "$found" "$dest/$bundle"
        local binary archs
        binary="$(find "$dest/$bundle/Contents/MacOS" -maxdepth 1 -type f 2>/dev/null | head -n 1)"
        archs="$( [ -n "$binary" ] && lipo -archs "$binary" 2>/dev/null || echo '?')"
        fetched+=("$bundle ($archs)")
    done
}

# BYOD (GPL-3): amps, pedals and cabinets from ChowDSP.
fetch BYOD Chowdhury-DSP/BYOD "v$BYOD" '(mac|osx|macos).*\.(dmg|pkg|zip)$' BYOD.vst3

# Dragonfly Reverb (GPL-3): Hall, Room, Plate and Early Reflections.
fetch Dragonfly michaelwillis/dragonfly-reverb "$DRAGONFLY" '(mac|osx|macos|darwin).*\.(zip|dmg|pkg|tar\.(gz|xz))$' \
    DragonflyHallReverb.vst3 DragonflyRoomReverb.vst3 DragonflyPlateReverb.vst3 DragonflyEarlyReflections.vst3
curl_get -o "$licenses/DragonflyReverb-GPL3.txt" "https://raw.githubusercontent.com/michaelwillis/dragonfly-reverb/$DRAGONFLY/LICENSE" || warn "Dragonfly licence not downloaded"

# TONE3000 (MIT): the official NAM plugin with the TONE3000 tone library.
fetch TONE3000 tone-3000/tone3000-plugin "$TONE3000" '(mac|osx|macos|darwin|universal).*\.(zip|dmg|pkg|tar\.gz)$' TONE3000.vst3
curl_get -o "$licenses/TONE3000-MIT.txt" "https://raw.githubusercontent.com/tone-3000/tone3000-plugin/$TONE3000/LICENSE" || warn "TONE3000 licence not downloaded"

echo "Mac plugins: ${fetched[*]:-none}"
if [ ${#missing[@]} -gt 0 ]; then
    warn "not bundled: ${missing[*]}"
fi
if [ -n "${GITHUB_ACTIONS:-}" ]; then
    echo "::notice title=Mac plugins::${fetched[*]:-none}"
fi
