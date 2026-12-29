#!/usr/bin/env bash
# tools/test.sh            rule, pet, pixel, parser and board tests on this computer
# tools/test.sh firmware   builds and checks the device file (needs ESP-IDF 5.5.3)
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ "${1:-}" == firmware ]]; then
    dir=$(mktemp -d /tmp/tama-habit.XXXXXX); trap 'rm -rf -- "$dir"' EXIT
    SDKCONFIG_DEFAULTS="$PWD/sdkconfig.defaults" idf.py -B "$dir" -D "SDKCONFIG=$dir/sdkconfig" build
    idf.py -B "$dir" merge-bin -o "$dir/FoloToy-AI-Passport-full.bin"
    python3 tools/verify_firmware.py "$dir"
    python3 tools/archive_firmware.py create "$dir" --archive-root build/firmware
    install -m 0644 "$dir/FoloToy-AI-Passport-full.bin" build/
    exit
fi
dir=$(mktemp -d /tmp/tama-habit.XXXXXX); trap 'rm -rf -- "$dir"' EXIT
t() { local name=$1; shift; "${CC:-cc}" -std=c11 -Wall -Wextra -Werror "tests/$name.c" "$@" -o "$dir/$name"; "$dir/$name"; }
b=components/bsp
python3 tools/lang/words.py --check
command -v node > /dev/null && node tools/art/check.mjs
t test_bd_core -Imain main/bd_core.c main/bd_backup.c main/bd_own.c main/bd_lang.c main/assets/bd_words.c
t test_bd_pet -Imain main/bd_pet.c main/bd_art.c main/assets/bd_moves.c
t test_bd_games -Imain main/bd_games.c main/bd_core.c
t test_bd_pixels -Imain main/bd_pixels.c
t test_bd_portal -Imain main/bd_portal.c main/bd_core.c
t test_key_guard -Imain
t test_bsp_display_rounding -I$b/src $b/src/bsp_display_rounding.c
t test_bsp_display_capture -I$b/include $b/src/bsp_display_capture.c
t test_bsp_es8311_sleep_check -I$b/src $b/src/bsp_es8311_sleep_check.c
t test_bsp_battery -Itests/battery_stubs -Itests/bsp_stubs -I$b/include
t test_bsp_motion -Itests/battery_stubs -Itests/bsp_stubs -I$b/include $b/src/bsp_motion.c
t test_bsp_button -Itests/bsp_stubs -I$b/include
t test_bsp_lvgl_init -Itests/bsp_stubs -I$b/include $b/src/bsp_display_rounding.c $b/src/bsp_display_capture.c
t test_bsp_audio_recovery -Itests/audio_stubs -I$b/include -I$b/src $b/src/bsp_es8311_sleep_check.c
PYTHONDONTWRITEBYTECODE=1 python3 tests/test_verify_firmware.py
PYTHONDONTWRITEBYTECODE=1 python3 tests/test_archive_firmware.py
echo "Host tests: PASS"
