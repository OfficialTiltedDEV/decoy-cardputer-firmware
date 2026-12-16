#!/bin/sh
# Builds and runs the PC preview. Needs g++ and SDL2 headers (libsdl2-dev),
# and the M5GFX copy PlatformIO downloads (run `pio run` once first).
set -e
cd "$(dirname "$0")"
G=../../.pio/libdeps/cardputer-adv/M5GFX/src
OUT=${OUT:-out}
mkdir -p "$OUT" obj
FLAGS="-O1 -std=gnu++17 -DLGFX_SDL -Ishim -I$G $(sdl2-config --cflags) -w"
for f in $G/lgfx/v1/*.cpp; do
  o=obj/$(echo "$f" | tr '/.' '__').o
  [ -f "$o" ] || g++ $FLAGS -c "$f" -o "$o"
done
for f in $(find $G/lgfx -name "*.c"); do
  o=obj/$(basename "$f").o
  [ -f "$o" ] || gcc -O1 -w -I$G -c "$f" -o "$o"
done
g++ $FLAGS -c ../../src/ui.cpp -o obj/ui.o
g++ $FLAGS -c ../../src/launcher.cpp -o obj/launcher.o
g++ $FLAGS -c preview.cpp -o obj/preview.o
g++ obj/*.o $(sdl2-config --libs) -lpthread -o obj/preview
cd "$OUT" && ../obj/preview
