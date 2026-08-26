#!/usr/bin/env bash
# build.sh — Linux cross-build of the Phase 1 winmm proxy (32-bit).
# Quick compile check / CI. Always final-test on Windows.
set -euo pipefail
cd "$(dirname "$0")"

if ! command -v i686-w64-mingw32-gcc >/dev/null; then
    echo "ERROR: i686-w64-mingw32-gcc not found. On Debian/Ubuntu: sudo apt install mingw-w64" >&2
    exit 1
fi

# keep winmm.def in sync with export_list.inc when python is available
if command -v python3 >/dev/null; then
    python3 src/tools/gen_def.py || exit 1
elif [ ! -f winmm.def ]; then
    echo "ERROR: no winmm.def and no python3 to generate it" >&2
    exit 1
fi

mkdir -p build
i686-w64-mingw32-gcc -shared -O2 -Wall -Wextra -s -static \
    -o build/winmm.dll \
    src/main.c src/logger.c src/config.c winmm.def \
    -Isrc

echo "OK: build/winmm.dll"
file build/winmm.dll || true

# verify the export table count matches winmm.def
got=$(i686-w64-mingw32-objdump -p build/winmm.dll | grep -A2 "^Number in:" | grep "Export Address Table" | awk '{print $NF}')
want=$(grep -c ' = cojvr_fwd_' winmm.def)
if [ "$((16#$got))" -eq "$want" ]; then
    echo "exports: $want/$want OK"
else
    echo "ERROR: export table has $((16#$got)) entries, winmm.def wants $want" >&2
    exit 1
fi
