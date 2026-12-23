#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../../.."
mkdir -p build/first-light
# shellcheck disable=SC2046
"${CXX:-c++}" -std=c++17 -O3 -Wall -Wextra -pthread tools/reel/first-light/print.cpp \
    $(pkg-config --cflags --libs cairo libjpeg freetype2) -o build/first-light/print
