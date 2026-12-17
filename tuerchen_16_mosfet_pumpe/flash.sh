#!/bin/sh
# baut, flasht und öffnet den monitor: ./flash.sh
# die rustup-proxys müssen im PATH vor homebrew-rust (1.98) stehen, sonst ruft cargo das
# falsche rustc auf und rust-toolchain.toml (1.100.1) greift nicht
set -e
cd "$(dirname "$0")"
# nur macOS mit homebrew: rustup-proxys vor homebrew-rust stellen
if command -v brew >/dev/null 2>&1 && brew --prefix rustup >/dev/null 2>&1; then
  PATH="$(brew --prefix rustup)/bin:$PATH"
fi
export PATH
exec cargo run --release "$@"
