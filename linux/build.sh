#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
OUT="$ROOT/kurocat"

echo "==> Building KuroCat for Linux (C++17 / GTK3 + Cairo + XInput2 + evdev)..."
# Release builds run inside Debian 10 (glibc 2.28 / GCC 8, see .github/workflows/build.yml) so the
# binary also starts on 统信 UOS 20 and 银河麒麟 V10, whose glibc is older than Ubuntu 22.04's.
g++ -std=c++17 -O2 -Wall -Wextra \
    "$ROOT/src/main.cpp" \
    -o "$OUT" \
    $(pkg-config --cflags --libs gtk+-3.0 cairo x11 xi gio-unix-2.0 sqlite3) \
    -lpthread -ldl

HELPER_OUT="$ROOT/kurocat-input-helper"
echo "==> Building KuroCat input helper..."
g++ -std=c++17 -O2 -Wall -Wextra \
    "$ROOT/helper/input_helper.cpp" \
    -o "$HELPER_OUT" \
    $(pkg-config --cflags --libs gio-unix-2.0 libudev)

strip "$OUT" || true
strip "$HELPER_OUT" || true

# Check both binaries against the glibc floor for 统信 UOS 20 / 麒麟 V10.
if command -v objdump >/dev/null 2>&1; then
    for KC_BIN in "$OUT" "$HELPER_OUT"; do
        KC_NEED="$(objdump -T "$KC_BIN" | grep -o 'GLIBC_[0-9][0-9.]*' | sort -uV | tail -1)"
        echo "==> $(basename "$KC_BIN") requires ${KC_NEED:-unknown}"
        if [ -n "${KUROCAT_MAX_GLIBC:-}" ] && [ -n "$KC_NEED" ] && \
           [ "$(printf '%s\n%s\n' "GLIBC_${KUROCAT_MAX_GLIBC}" "$KC_NEED" | sort -V | tail -1)" != "GLIBC_${KUROCAT_MAX_GLIBC}" ]; then
            echo "[ERROR] $KC_BIN requires $KC_NEED, newer than GLIBC_${KUROCAT_MAX_GLIBC}: old 统信/麒麟 systems could not run it." >&2
            exit 1
        fi
    done
fi
echo "==> Built successfully: $OUT ($(du -h "$OUT" | cut -f1))"
echo "==> Built successfully: $HELPER_OUT ($(du -h "$HELPER_OUT" | cut -f1))"
