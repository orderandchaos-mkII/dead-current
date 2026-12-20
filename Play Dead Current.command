#!/bin/sh
set -eu
cd "$(dirname "$0")"
if [ -x ./build/raids/dead-current ]; then
    exec ./build/raids/dead-current "$@"
fi
exec ./play "$@"
