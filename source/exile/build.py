#!/usr/bin/env python3
# Exile - an original arcade game for Scramble hardware
# Copyright (C) 2026 TomServo
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

"""Build the Exile ROM set: main code ex2d..ex2p, sound ex5c..ex5e, gfx ex5f/ex5h, colour PROM."""
import os, subprocess, sys
d = sys.argv[1] if len(sys.argv) > 1 else 'exile'
os.makedirs(d, exist_ok=True)
import logo; logo.write_inc()
import cutgen; cutgen.build()
for src, out in (('exile.asm', 'main.bin'), ('sound.asm', 'snd.bin')):
    r = subprocess.run(['z80asm', '-o', out, src], capture_output=True, text=True)
    if r.returncode or 'error' in r.stderr:
        print(r.stderr); sys.exit(1)
code = open('main.bin', 'rb').read()
assert len(code) <= 0x4000, len(code)
code = code.ljust(0x4000, b'\xff')
for i, n in enumerate(["ex2d", "ex2e", "ex2f", "ex2h", "ex2j", "ex2l", "ex2m", "ex2p"]):
    open(f'{d}/{n}.bin', 'wb').write(code[i * 0x800:(i + 1) * 0x800])
snd = open('snd.bin', 'rb').read()
assert len(snd) <= 0x1800
snd = snd.ljust(0x1800, b'\xff')
for i, n in enumerate(["ex5c", "ex5d", "ex5e"]):
    open(f'{d}/{n}.bin', 'wb').write(snd[i * 0x800:(i + 1) * 0x800])
subprocess.run([sys.executable, 'build_gfx.py', d], check=True, capture_output=True)
os.replace(f'{d}/5f.k', f'{d}/ex5f.bin')
os.replace(f'{d}/5h.k', f'{d}/ex5h.bin')
os.replace(f'{d}/82s123.6e', f'{d}/exile.clr')
print('built', d, '- main', len(open('main.bin', 'rb').read()), 'bytes, sound', len(open('snd.bin', 'rb').read()), 'bytes')
