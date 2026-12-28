#!/usr/bin/env bash
# Puts the website together in docs/, which GitHub Pages serves. Build the firmware and the browser version first.
set -euo pipefail
cd "$(dirname "$0")/.."
full=build/FoloToy-AI-Passport-full.bin
parts=build/firmware/$(sha256sum "$full" | cut -d' ' -f1)
out=${1:-docs}
mkdir -p "$out/install" "$out/fonts"
cp -r site/. "$out/"
cp build/sim/tama-habit.html "$out/play.html"
cp main/assets/JERSEY-OFL.txt main/assets/FUSION-PIXEL-OFL.txt "$out/fonts/"
cp "$parts/bootloader/bootloader.bin" "$parts/partition_table/partition-table.bin" "$out/install/"
cp "$parts/FoloToy-AI-Passport.bin" "$out/install/tama-habit.bin"
cp "$full" "$out/install/tama-habit-full.bin"
touch "$out/.nojekyll"
python3 - "$out/install" <<'PY'
# The installer writes three parts. Together they must be the full file, and none may touch the ticks.
import json, pathlib, sys
d = pathlib.Path(sys.argv[1]); full = (d / 'tama-habit-full.bin').read_bytes()
for p in json.loads((d / 'manifest.json').read_text())['builds'][0]['parts']:
    b, a = (d / p['path']).read_bytes(), p['offset']
    assert full[a:a + len(b)] == b, f"{p['path']} is not at {a:#x} in the full file"
    assert a + len(b) <= 0x9000 or a >= 0xf000, f"{p['path']} would overwrite the ticks"
print('website: OK')
PY
node -e 'const f = require("./site/fps.js"), a = require("assert"); a(f.crc("123456789") === "29B1"); a(f.payload("1234567").startsWith("00020101021126270012hk.com.hkicl02071234567"));'
