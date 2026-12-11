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
"""Put the WebAssembly machine and Exile's ROM set into one self-contained HTML page."""
import base64, json, os, sys
wasm, romdir, template, out = sys.argv[1:5]
b = lambda p: base64.b64encode(open(p, 'rb').read()).decode()
r = lambda n: b(os.path.join(romdir, n))
roms = {
    'main': [r(n) for n in ['ex2d.bin', 'ex2e.bin', 'ex2f.bin', 'ex2h.bin', 'ex2j.bin', 'ex2l.bin', 'ex2m.bin', 'ex2p.bin']],
    'snd': [r(n) for n in ['ex5c.bin', 'ex5d.bin', 'ex5e.bin']],
    'gfx': [r(n) for n in ['ex5f.bin', 'ex5h.bin']],
    'prom': r('exile.clr'),
}
page = open(template).read().replace('@@WASM@@', b(wasm)).replace('@@ROMS@@', json.dumps(roms))
open(out, 'w').write(page)
