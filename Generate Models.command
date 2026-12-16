#!/bin/sh
# Local asset workshop. Opening an existing library never rebuilds or overwrites it.
set -eu
cd -P "$(dirname "$0")"
PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
export PATH
blender=${BLENDER_BIN:-/Applications/Blender.app/Contents/MacOS/Blender}
if [ ! -x "$blender" ]; then
    blender="$(command -v blender || true)"
fi
if [ ! -x "$blender" ]; then
    printf '%s\n' 'Install Blender or set BLENDER_BIN to the Blender executable.' >&2
    exit 1
fi
case "${1:-props}" in
    props) file="art/models/Dead Current - District Props.blend" ;;
    characters) file="art/models/Dead Current - Characters.blend" ;;
    *) printf '%s\n' 'Choose props or characters.' >&2; exit 2 ;;
esac
if [ ! -f "$file" ]; then
    printf 'Missing local asset library %s\n' "$file" >&2
    exit 1
fi
exec "$blender" --disable-autoexec "$PWD/$file"
