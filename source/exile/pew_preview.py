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

"""Render Exile's "pew pew" sounds (attract volleys m_theme, m_chime; Keith's and Mick's throws) to a WAV,
stepping them exactly as the sound CPU does: period += dper and volume += dvol each frame."""
import wave, struct, sys, re
src = open('sound.asm').read()
AYV = [0,0.0106,0.015,0.0222,0.032,0.0466,0.0665,0.108,0.1288,0.2062,0.2952,0.377,0.497,0.646,0.822,1.0]
CLK = 1789750; RATE = 44100; OS = 8; SPF = RATE / 60
def steps(label):
    blk = [l for l in src[src.index('\n' + label + ':') + len(label) + 2:].split('\n') if l.strip()]
    out = []; i = 0
    while True:
        fr = int(blk[i].split()[1], 0)
        if fr == 0: return out
        per, dp = [int(x, 0) for x in blk[i + 1].split()[1].split(',')]
        vol, dv = [int(x, 0) for x in blk[i + 2].split()[1].split(',')[:2]]
        out.append((fr, per, dp - 65536 if dp > 32767 else dp, vol, dv)); i += 3
def render(label):
    out = []; ph = 0.0
    for fr, per, dp, vol, dv in steps(label):
        for f in range(fr):
            amp = AYV[(vol >> 4) & 15]
            fq = CLK / (16 * per) if per > 1 else 0
            for k in range(int(SPF)):
                acc = 0.0
                for o in range(OS):
                    ph = (ph + fq / (RATE * OS)) % 1.0
                    acc += amp if ph < 0.5 else -amp
                out.append(acc / OS * 0.6)
            per += dp; vol = max(0, min(0xf0, vol + dv))
    return out
pcm = []
for lab in ('m_theme_0', 'm_chime_0'):
    pcm += render(lab) + [0.0] * int(RATE * 0.8)
# in-game: Keith's light pews, then Mick's heavier ones (r52)
for lab, gap in (('e_throwk', 0.25), ('e_throwk', 0.25), ('e_throwk', 0.6), ('e_throw', 0.5), ('e_throw', 0.5)):
    pcm += render(lab) + [0.0] * int(RATE * gap)
# cabinet low-pass
y = 0.0; a = 0.5
for i, x in enumerate(pcm):
    y += a * (x - y); pcm[i] = y
w = wave.open(sys.argv[1] if len(sys.argv) > 1 else 'exile-attract-pew.wav', 'wb')
w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
w.writeframes(b''.join(struct.pack('<h', int(max(-1, min(1, x)) * 30000)) for x in pcm))
print('ok', len(pcm) / RATE, 's')
