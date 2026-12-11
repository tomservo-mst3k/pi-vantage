#!/bin/sh
# Build the portable browser version of Exile (web/exile.html).
# Needs clang with the wasm32 target, wasm-ld and python3.
# Usage (from web/): ./build_web.sh [path to Exile ROM folder, default ../source/exile/exile]
set -e
ROMS=${1:-../source/exile/exile}
EXP=""
for f in ex_rom_main ex_rom_snd ex_rom_gfx ex_rom_prom ex_framebuffer ex_audio ex_audio_len ex_mainmem ex_reset ex_set_input ex_frame; do
  EXP="$EXP -Wl,--export=$f"
done
clang --target=wasm32 -O2 -ffreestanding -nostdlib -Ishim -I../source/src \
  -Wl,--no-entry $EXP -Wl,--initial-memory=1048576 \
  -o exile.wasm exile_machine.c ../source/src/cz80.c shim/libc.c
python3 make_html.py exile.wasm "$ROMS" page_template.html exile.html
rm -f exile.wasm
echo "built exile.html"
