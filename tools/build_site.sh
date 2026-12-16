#!/bin/sh
# Assembles the web installer into a static folder (default: _site).
# Run after `pio run`. Needs python3 and npm.
#   tools/build_site.sh [out_dir]
set -e
cd "$(dirname "$0")/.."
OUT=${1:-_site}
EWT_VERSION=10.5.2   # esp-web-tools, vendored so the page needs no CDN

rm -rf "$OUT"
mkdir -p "$OUT/firmware" "$OUT/vendor/esp-web-tools"
cp -R site/. "$OUT/"

# 1. firmware: one merged image flashed at 0x0
tools/merge_bin.sh "$OUT/firmware/decoy.bin"

# 2. manifest (version comes from include/config.h)
VERSION=$(sed -n 's/^#define FW_VERSION *"\(.*\)".*/\1/p' include/config.h)
python3 - "$OUT" "$VERSION" <<'PY'
import json, os, sys, datetime
out, version = sys.argv[1], sys.argv[2]
size = os.path.getsize(os.path.join(out, "firmware/decoy.bin"))
manifest = {
    "name": "Decoy",
    "version": version,
    "new_install_prompt_erase": True,
    "builds": [{"chipFamily": "ESP32-S3", "parts": [{"path": "firmware/decoy.bin", "offset": 0}]}],
    "size": size,
    "built": datetime.date.today().isoformat(),
}
json.dump(manifest, open(os.path.join(out, "manifest.json"), "w"), indent=2)
print("manifest:", version, size, "bytes")
PY

# 3. ESP Web Tools from npm (npm pack runs no install scripts)
TMP=$(mktemp -d)
(cd "$TMP" && npm pack "esp-web-tools@$EWT_VERSION" --silent >/dev/null)
tar -xzf "$TMP/esp-web-tools-$EWT_VERSION.tgz" -C "$TMP"
cp "$TMP"/package/dist/web/*.js "$OUT/vendor/esp-web-tools/"
cp "$TMP"/package/LICENSE* "$OUT/vendor/esp-web-tools/" 2>/dev/null || true
rm -rf "$TMP"
echo "site ready: $OUT"
