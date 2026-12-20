#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export PATH="$HOME/.cargo/bin:/opt/homebrew/bin:/usr/local/bin:$PATH"
STUDIO="tools/studio-rs"
BIN="$STUDIO/target/release/dead-current-studio"

# Rebuild after a source or shader edit, including changes to included WGSL.
if [[ ! -x "$BIN" ]] || [[ -n "$(find "$STUDIO/src" "$STUDIO/assets/raids" "$STUDIO/Cargo.toml" "$STUDIO/Cargo.lock" -type f -newer "$BIN" -print -quit)" ]]; then
  if command -v cargo >/dev/null 2>&1; then
    echo "Building Dead Current World Studio…"
    cargo build --release --locked --manifest-path "$STUDIO/Cargo.toml"
  elif [[ ! -x "$BIN" ]]; then
    echo "World Studio needs Cargo to build the first time." >&2
    exit 1
  else
    echo "Cargo unavailable. Opening the last compiled version of World Studio." >&2
  fi
fi
exec "$BIN" "$@"
