#!/bin/sh
# Bundle the development build for Finder on the local Apple silicon workstation.
# Third-party libraries stay in the same Homebrew prefix as the command-line game.
set -eu
build="$1"
bundle="$build/Dead Current.app"
contents="$bundle/Contents"
mkdir -p "$contents/MacOS" "$contents/Resources/assets"
cp "$build/dead-current" "$contents/MacOS/dead-current"
cmake -DRUNTIME="$build/assets" -DSTAGE="$contents/Resources/assets" -P "$(dirname "$0")/runtime-assets.cmake"
plist="$contents/Info.plist"
cp "$build/assets/Info.plist" "$plist"
plutil -insert CFBundleExecutable -string dead-current "$plist"
plutil -insert CFBundleDisplayName -string 'Dead Current' "$plist"
plutil -insert CFBundlePackageType -string APPL "$plist"
plutil -insert CFBundleShortVersionString -string 0.3.0 "$plist"
plutil -insert CFBundleVersion -string 3 "$plist"
plutil -insert NSHighResolutionCapable -bool YES "$plist"
plutil -lint "$plist"
codesign --force --sign - "$bundle"
codesign --verify --strict "$bundle"
