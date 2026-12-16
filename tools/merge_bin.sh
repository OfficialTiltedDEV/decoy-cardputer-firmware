#!/bin/sh
# Merges bootloader, partition table, boot_app0 and the app into one image
# that is flashed at offset 0x0 (what the web installer writes).
# Run after `pio run`. Usage: tools/merge_bin.sh [output.bin]
set -e
cd "$(dirname "$0")/.."
OUT=${1:-.pio/build/cardputer-adv/decoy-merged.bin}
B=.pio/build/cardputer-adv
PKG=${PLATFORMIO_CORE_DIR:-$HOME/.platformio}/packages
python3 "$PKG/tool-esptoolpy/esptool.py" --chip esp32s3 merge_bin -o "$OUT" \
  --flash_mode keep --flash_freq keep --flash_size 8MB \
  0x0     "$B/bootloader.bin" \
  0x8000  "$B/partitions.bin" \
  0xe000  "$PKG/framework-arduinoespressif32/tools/partitions/boot_app0.bin" \
  0x10000 "$B/firmware.bin"
echo "merged image: $OUT"
