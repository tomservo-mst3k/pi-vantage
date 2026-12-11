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

"""Render Exile's tunes to a WAV the way the AY-3-8910 plays them:
square tones at the chip's volume curve, hardware-envelope decay for plucks,
8x oversampled to avoid aliasing, then a gentle cabinet low-pass."""
import wave, struct, sys
src = open('sound.asm').read()
AYV = [0,0.0106,0.015,0.0222,0.032,0.0466,0.0665,0.108,0.1288,0.2062,0.2952,0.377,0.497,0.646,0.822,1.0]
CLK = 1789750; RATE = 44100; OS = 8; SPF = RATE / 60
def steps(label):
    blk = src[src.index(label + ':\n') + len(label) + 2:]
    out = []; lines = iter(blk.split('\n'))
    for l in lines:
        l = l.strip()
        if l == 'defb 0': break
        fr = int(l.split()[1]); per = int(next(lines).split()[1].split(',')[0]); vb = next(lines).split()[1].split(',')
        out.append((fr, per, int(vb[0]), int(vb[1])))
    return out
def render(name):
    voices = [steps(f'{name}_{v}') for v in range(3)]
    nfr = sum(s[0] for s in voices[0]) + 30
    n = int(nfr * SPF); buf = [0.0] * n
    # envelope: retriggered by voice 0 at each envelope step
    env = [0.0] * n; t = 0; t_env = None; ep = 1
    for fr, per, vol, dv in voices[0]:
        if vol == 0xff: t_env = int(t * SPF); ep = dv
        for i in range(int(t * SPF), min(n, int((t + fr) * SPF))):
            if t_env is not None:
                k = int((i - t_env) / RATE * CLK / (256 * ep))
                env[i] = AYV[max(0, 15 - k)]
        t += fr
    for v in voices:
        t = 0; ph = 0.0
        for fr, per, vol, dv in v:
            a, b = int(t * SPF), min(n, int((t + fr) * SPF))
            f = CLK / (16 * per) if per else 0
            for i in range(a, b):
                if vol == 0xff: amp = env[i]
                elif per: amp = AYV[max(0, min(15, (vol + dv * ((i - a) // int(SPF))) >> 4))]
                else: amp = 0
                s = 0.0
                for k in range(OS):
                    ph += f / (RATE * OS)
                    s += 1.0 if (ph % 1) < 0.5 else -1.0
                buf[i] += amp * 0.2 * s / OS
            t += fr
    y = 0.0; out = []
    for x in buf: y += 0.45 * (x - y); out.append(y)
    return out
data = []
for nm in ('m_start', 'm_clear'):
    data += render(nm) + [0.0] * int(RATE * 0.4)
w = wave.open(sys.argv[1] if len(sys.argv) > 1 else 'exile-tunes-preview.wav', 'wb')
w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
w.writeframes(b''.join(struct.pack('<h', int(max(-1, min(1, s)) * 30000)) for s in data)); w.close()
print(round(len(data) / RATE, 1), 'seconds')
