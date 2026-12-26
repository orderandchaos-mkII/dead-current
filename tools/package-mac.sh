#!/bin/sh
# Bundle the development build for Finder on the local Apple silicon workstation.
# Third-party libraries stay in the same Homebrew prefix as the command-line game.
set -eu
build=$(cd "$1" && pwd)
# A capture harness can carry a desktop-looking filename but depend on
# ANGLE libraries relative to its working directory. Finder starts in /.
# Refuse that executable before touching an existing signed game.
links=$(otool -L "$build/dead-current")
if printf '%s\n' "$links" | grep -Eq '^[[:space:]]+(\./|.*lib(GLES[^/]*|EGL)\.dylib)' ||
    ! printf '%s\n' "$links" | grep -q '/OpenGL.framework/'; then
    echo "Expected the native OpenGL game. The offscreen capture executable cannot be packaged." >&2
    exit 1
fi
name='Dead Current'
info="$build/assets/Info.plist"
trial=${2:-OFF}
if [ "$trial" = ON ]; then
    name='Dead Current Districts'
    info="$(dirname "$0")/districts/Info.plist"
fi
bundle="$build/$name.app"
contents="$bundle/Contents"
mkdir -p "$contents/MacOS" "$contents/Resources/assets"
cp "$build/dead-current" "$contents/MacOS/dead-current"
cmake -DTRIAL="$trial" -DHIGHCROSS="${3:-ON}" -DBLACKPINE="${4:-${3:-ON}}" -DRUNTIME="$build/assets" -DSTAGE="$contents/Resources/assets" -P "$(dirname "$0")/runtime-assets.cmake"
plist="$contents/Info.plist"
cp "$info" "$plist"
plutil -insert CFBundleExecutable -string dead-current "$plist"
plutil -insert CFBundleDisplayName -string "$name" "$plist"
plutil -insert CFBundlePackageType -string APPL "$plist"
plutil -insert CFBundleShortVersionString -string 0.4.0 "$plist"
plutil -insert CFBundleVersion -string 4 "$plist"
plutil -insert NSHighResolutionCapable -bool YES "$plist"
plutil -lint "$plist"
codesign --force --sign - "$bundle"
codesign --verify --deep --strict "$bundle"
# Exercise dyld and SDL's bundle resource lookup without relying on PATH,
# DYLD overrides, an open display, a microphone or a player profile.
(cd / && env -i HOME="$HOME" PATH=/usr/bin:/bin "$contents/MacOS/dead-current" --voice-check)
