#!/bin/bash
# Builds the SameBoy core as a library for the co-op, sound and film scripts.
# Usage: build.sh <folder with a checkout of github.com/libretro/SameBoy> [output folder]
set -e
C=$(cd "$1" && pwd); H=$(cd "$(dirname "$0")" && pwd); O=${2:-$H/../../build/sameboy}; mkdir -p "$O"; cd "$O"; echo '#define GB_VERSION "x"' > ver.h; rm -f ./*.o
D=(-std=gnu11 -O2 -fPIC -w -include ver.h -DGB_INTERNAL -DGB_DISABLE_TIMEKEEPING -DGB_DISABLE_REWIND -DGB_DISABLE_DEBUGGER -DGB_DISABLE_CHEATS -DNDEBUG "-I$C/Core" "-I$C")
for f in gb sgb apu memory mbc timing display symbol_hash camera sm83_cpu joypad save_state random rumble printer workboy; do cc "${D[@]}" -c "$C/Core/$f.c" -o $f.o; done
cc "${D[@]}" -c "$H/wrap.c" -o wrap.o
cc -shared -o libsb.dylib ./*.o
echo "export SAMEBOY_LIB='$(pwd)/libsb.dylib' SAMEBOY_BOOT='$C/BootROMs/prebuilt/cgb_boot.bin'"
