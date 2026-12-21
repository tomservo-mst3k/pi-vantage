# Exile in a web browser

`exile.html` is Exile as one self-contained page. Download it and open it in any modern browser, online or off; nothing else is needed.

## Playing

| Action | Keyboard | Gamepad | Touch |
|---|---|---|---|
| Move | Arrows or WASD | Stick or d-pad | D-pad |
| Keith's grenade | Z or Space | A | KEITH |
| Mick's grenade | X | B | MICK |
| Guitar pick | Z + X together | A + B | Both |
| Start | Enter or 1 | Start | START |
| Pause / sound / full screen | P / M / F | | Buttons under the screen |

Click INSERT COIN (or press any game key) to start the sound, then press Start.

## How it works

- **The real game:** the page runs Exile's actual ROM set, the same one pi-VAntAGE runs on the Pi.
- **The board:** `exile_machine.c` is a small Scramble-type board, compiled to WebAssembly. Its two Z80s use pi-VAntAGE's C Z80 core (`../source/src/cz80.c`). Video, inputs and timing follow pi-VAntAGE's Scramble driver as used for Exile, and two AY-3-8910 sound chips are emulated in the same file.
- **Checked against pi-VAntAGE:** `test_native.c` runs the same machine natively and compares every frame with frames dumped by the pi-VAntAGE emulator (`vantage exile -headless -dump 1`). Two minutes of attract mode matched pixel for pixel, apart from 6 pixels in one frame, and so did 46 seconds of scripted play.

## Building

```sh
cd source/exile && python3 build.py exile   # Exile's ROM set
cd ../../web && ./build_web.sh              # web/exile.html
```

`build_web.sh` needs clang with the wasm32 target, wasm-ld and python3; no Emscripten. `make_html.py` puts the WebAssembly and the ROM set into `page_template.html`.

## Licences

- **Exile's ROM set**, embedded in the page, is GPL-3.0-or-later, © 2026 TomServo (`COPYING`).
- **The player:** the page, `exile_machine.c` and the build files are part of pi-VAntAGE and stay under the VAntAGE licence (`../VANTAGE.DOC`), like the emulator, since they compile in its Z80 core: free for non-commercial use, with source.
