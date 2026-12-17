#!/bin/sh
# baut, flasht und öffnet den monitor: ./flash.sh
# die rustup-proxys müssen im PATH vor homebrew-rust (1.98) stehen, sonst ruft cargo das
# falsche rustc auf und rust-toolchain.toml (1.100.1) greift nicht
set -e
cd "$(dirname "$0")"
PATH="$(brew --prefix rustup)/bin:$PATH"
export PATH
exec cargo run --release "$@"
