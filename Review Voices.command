#!/bin/sh
set -eu
cd "$(dirname "$0")"
deck="$PWD/captures/local/audio/field/dialogue/review/index.html"
if [ ! -r "$deck" ] || [ ! -r "${deck%/*}/catalogue.js" ]; then
    echo "The private review deck is missing. See VOICES.md for the local recording workflow."
    exit 1
fi
case "$(uname -s)" in
  Darwin) exec open "$deck" ;;
  *) exec xdg-open "$deck" ;;
esac
