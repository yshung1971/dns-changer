#!/usr/bin/env bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

BUILD_DATE="$(date '+%Y-%m-%d')"

ZIG_BIN="$HOME/.local/bin/zig"
if ! command -v "$ZIG_BIN" &> /dev/null; then
    if command -v zig &> /dev/null; then
        ZIG_BIN="zig"
    else
        echo "Error: zig compiler not found. Please ensure it is in ~/.local/bin/zig or PATH."
        exit 1
    fi
fi

echo "[1/2] Compiling Windows resource (manifest & metadata)..."
"$ZIG_BIN" rc /:output-format coff res/resource.rc res/resource.obj

echo "[2/2] Cross-compiling Windows PE executable (x86_64-windows)..."
"$ZIG_BIN" cc -target x86_64-windows \
    -O2 -s -Wl,--subsystem,windows \
    -DDNS_CHANGER_BUILD_DATE="\"$BUILD_DATE\"" \
    src/main.c src/about.c src/config.c src/dns_engine.c src/tray.c res/resource.obj \
    -lcomctl32 -liphlpapi -lws2_32 -luser32 -lshell32 -lgdi32 -ladvapi32 -lkernel32 \
    -o dns-changer.exe

echo "Build successful! Target: dns-changer.exe"
ls -lh dns-changer.exe
