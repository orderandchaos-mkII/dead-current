#!/bin/sh
set -eu
cd "$(dirname "$0")"
if [ ! -x ./build/dead-current ]; then
    export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
    exec ./play "$@"
fi
exec ./build/dead-current "$@"
