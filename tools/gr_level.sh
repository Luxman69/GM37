#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# GM-347: even out the presets' levels: render each at level 1 (gr_levels.txt aside), then write the levels that
# bring each to the same loudness (TARGET rms) into tools/gr_levels.txt and regenerate gr_patches.h.
set -e
cd "$(dirname "$0")/.."
TARGET=${TARGET:-0.09}
mkdir -p build/host build/gen
[ -f build/gen/felucca_font.h ] || python3 tools/gen_font.py build/gen/felucca_font.h >/dev/null
sh tools/gen_wavetable.sh
mv -f tools/gr_levels.txt build/host/gr_levels.old 2>/dev/null || true
python3 tools/gen_gr_patches.py
cc -O2 -std=c99 -DOM_HOST -Ifirmware/src/dsp -Ibuild/gen -o build/host/gr_level tools/gr_level.c \
    firmware/src/dsp/gm.c -lm
build/host/gr_level | python3 -c "
import sys
t = float(sys.argv[1])
print('# GM-347 preset levels (tools/gr_level.sh): program level')
for line in sys.stdin:
    p, r = line.split()
    r = float(r)
    lv = min(6.0, max(0.15, t / r)) if r > 1e-5 else 1.0
    print(p, '%.3f' % lv)
" "$TARGET" > tools/gr_levels.txt
python3 tools/gen_gr_patches.py
