#!/bin/bash
# Builds HIVEBREAK. Usage: ./build.sh [assets]   ("assets" also regenerates art + music data)
set -e
cd "$(dirname "$0")"
GBDK_SRC="${GBDK_HOME:-$HOME/Library/Application Support/modretro-chromatic/toolchain/.local/gbdk}"
mkdir -p build/obj build/gen
ln -sfn "$GBDK_SRC" build/gbdk                      # lcc dislikes the space in "Application Support"
LCC=build/gbdk/bin/lcc
PY="${PYTHON:-python3}"
if [ "$1" = assets ] || [ ! -f build/gen/gfx.h ]; then $PY tools/gen_gfx.py & $PY tools/gen_music.py & $PY tools/gen_pics.py & wait; fi
N=3000; [ "$1" = release ] && { N=25000; rm -f build/obj/{enemy,draw,player,room,boss,main}.o; }      # release: slow, thorough optimiser
CF="-Wa-l -Wl-m -Wl-j -Isrc -Ibuild/gen -Wf--max-allocs-per-node$N -Wf--opt-code-speed"
pids=(); for f in src/*.c build/gen/*.c; do o=build/obj/$(basename "${f%.c}").o
  if [ ! -f "$o" ] || [ "$f" -nt "$o" ] || [ src/game.h -nt "$o" ] || [ build/gen/gfx.h -nt "$o" ] || { [ "$(basename $f)" = sound.c ] && [ build/gen/music.h -nt "$o" ]; }; then $LCC $CF -c -o "$o" "$f" & pids+=($!); fi; done
for p in "${pids[@]}"; do wait $p || exit 1; done
$LCC -Wl-m -Wl-j -Wm-yt0x1B -Wm-yoA -Wm-ya1 -Wm-yC -Wm-yS -Wm-yn"HIVEBREAK" -Wl-b_DATA=0xc200 -o build/hivebreak.gbc build/obj/*.o
mkdir -p dist && cp build/hivebreak.gbc dist/Hivebreak.gbc
ls -la dist/Hivebreak.gbc
