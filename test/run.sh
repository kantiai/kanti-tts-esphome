#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
d=$(mktemp -d "${TMPDIR:?}/kanti.XXXXXXXX")
trap 'rm -rf "$d"' EXIT
s=${KANTI_SRC:-arduino/KantiTTS/src}
if [ -e src/voice.c ]; then s=src; fi
cc=${CC:-cc}
opts=(-O2 -std=gnu99 -ffp-contract=off -fno-fast-math -fwrapv -fno-strict-aliasing '-DKT_WEIGHTS="kt_weights.h"' -I"$s")
"$cc" "${opts[@]}" -x c -Dkt_say=reference -Dkt_init=ref_init -Dkt_ids=ref_ids -Dkt_speed=ref_speed -c "$s/engine/kt.c.inc" -o "$d/ref.o"
"$cc" "${opts[@]}" -c "$s/engine/g2p.c" -o "$d/g2p.o"
for profile in ${PROFILES:-KANTI_FLASH KANTI_COMPACT KANTI_TEST_PSRAM}; do
  echo "$profile"
  "$cc" "${opts[@]}" -D"$profile" -c "$s/kanti.c" -o "$d/kanti.o"
  "$cc" "${opts[@]}" -D"$profile" -c "$s/voice.c" -o "$d/voice.o"
  size "$d/voice.o"
  "${CXX:-c++}" -std=c++14 -O2 -I"$s" "${1:-test/check.cpp}" "$d"/*.o -o "$d/check"
  "$d/check"
done
