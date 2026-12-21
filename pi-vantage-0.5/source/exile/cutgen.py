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

"""Exile intermissions (r53): three short acts played after waves 2, 4, 6, ... (then repeating).
Each actor follows a path described here as a function of the frame number. This script turns the
paths into compact movement segments for the Z80 player (`docut` in exile.asm), simulating the
Z80's exact fixed-point arithmetic so the actors land where intended. Writes cutscenes.inc.

Coordinates are sprite coordinates: x = the sprite's byte-0 value (screen x + 16, so 0 is just off the
left edge and 240+ just off the right), y = screen y of the sprite's top."""
NOTICE = '; Exile - an original arcade game for Scramble hardware\n; Copyright (C) 2026 TomServo\n;\n; This program is free software: you can redistribute it and/or modify\n; it under the terms of the GNU General Public License as published by\n; the Free Software Foundation, either version 3 of the License, or\n; (at your option) any later version.\n;\n; This program is distributed in the hope that it will be useful,\n; but WITHOUT ANY WARRANTY; without even the implied warranty of\n; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the\n; GNU General Public License for more details.\n;\n; You should have received a copy of the GNU General Public License\n; along with this program.  If not, see <https://www.gnu.org/licenses/>.\n'
import math

STEP = 4                    # sample the path every 4 frames
SINGLE, PAIR, HOUND = 0, 1, 2
HIDDEN, EXPLODE = 1, 2
DRONE, STINGER, WARDEN, PICK, GRENADE = (34, 35, 1), (36, 37, 2), (38, 39, 3), (41, 42, 6), (40, 40, 7)


def lin(t, t0, t1, a, b):
    if t <= t0: return a
    if t >= t1: return b
    return a + (b - a) * (t - t0) / (t1 - t0)


class Actor:
    def __init__(self, kind, slot, look, path):
        self.kind, self.slot, self.path = kind, slot, path   # path(t) -> (x, y, flags)
        self.codes = look[:2] if look else (0, 0)
        self.color = look[2] if look else 0


def segments(path, length):
    """Simulate the Z80: positions are 8.8 fixed point; each frame pos += sext(v) * 8 (v = 1/32 px)."""
    x0, y0, _ = path(0)
    X, Y = int(round(x0)) << 8, int(round(y0)) << 8
    segs = []
    for t in range(0, length, STEP):
        tx, ty, fl = path(t + STEP)
        vx = max(-127, min(127, round((tx * 256 - X) / (8 * STEP))))
        vy = max(-127, min(127, round((ty * 256 - Y) / (8 * STEP))))
        _, _, fl = path(t)
        if fl & HIDDEN:      # hidden: jump straight to where it reappears is not possible, so keep moving
            pass
        for _ in range(STEP):
            X = (X + vx * 8) & 0xffff
            Y = (Y + vy * 8) & 0xffff
        if segs and segs[-1][1:] == [vx, vy, fl] and segs[-1][0] + STEP <= 255:
            segs[-1][0] += STEP
        else:
            segs.append([STEP, vx, vy, fl])
    return (int(round(x0)), int(round(y0))), segs


# ---------------------------------------------------------------- act 1: ON THE RUN
# A stinger chases Keith & Mick right to left across the screen; then the tables turn:
# it flees left to right with the pair after it, and Mick's grenade gets it.
def act1():
    L = 560
    Y = 132
    def pair(t):
        if t < 30: return 250, Y, HIDDEN
        if t < 190: return lin(t, 30, 190, 250, 0), Y, 0
        if t < 300: return 0, Y, HIDDEN
        return lin(t, 300, 470, 0, 255), Y, 0 if t < 465 else HIDDEN
    def sting(t):
        if t < 60: return 255, Y, HIDDEN
        if t < 205: return lin(t, 60, 205, 255, 0), Y, 0
        if t < 260: return 0, Y, HIDDEN
        if t < 400: return lin(t, 260, 400, 0, 222), Y, 0
        if t < 424: return 222, Y, EXPLODE
        return 222, Y, HIDDEN
    def gren(t):
        if t < 384: return 140, Y + 4, HIDDEN
        if t < 400: return lin(t, 384, 400, 145, 218), Y + 4, 0
        return 218, Y + 4, HIDDEN
    actors = [Actor(PAIR, 0, None, pair), Actor(SINGLE, 2, STINGER, sting), Actor(SINGLE, 3, GRENADE, gren)]
    events = [(0, 'msg', ('ACT 1', 'ON THE RUN')), (60, 'snd', 11), (262, 'snd', 11), (384, 'snd', 1), (400, 'snd', 2)]
    return L, actors, events


# ---------------------------------------------------------------- act 2: THE PICK
# Three fighters chase the pair left to right. Keith drops a guitar pick; the fighters forget
# all about Keith & Mick and swarm round it until it fades, then wander off.
def act2():
    L = 600
    Y = 112
    PX, PY = 112, 150             # where the pick settles
    T_DROP = 114
    def pair(t):
        if t < 20: return 0, Y, HIDDEN
        return lin(t, 20, 232, 0, 255), Y, 0 if t < 228 else HIDDEN
    def pick(t):
        if t < T_DROP: return PX, Y, HIDDEN
        if t < 460: return PX, lin(t, T_DROP, 170, Y + 4, PY), 0
        return PX, PY, HIDDEN
    def diver(i):
        t_in = 50 + 22 * i
        ang0 = i * 2 * math.pi / 3
        def p(t):
            if t < t_in: return 0, Y, HIDDEN
            cx = (t - t_in) * 1.35
            t_turn = 150 + 15 * i
            sx, sy = PX + 22 * math.cos(ang0), PY + 18 * math.sin(ang0)
            if t < t_turn: return cx, Y + 6 * math.sin(t / 9 + i), 0
            x_turn = (t_turn - t_in) * 1.35
            if t < 215: return lin(t, t_turn, 215, x_turn, sx), lin(t, t_turn, 215, Y, sy), 0
            if t < 460:
                a = ang0 + (t - 215) * 2 * math.pi / 64
                return PX + 22 * math.cos(a), PY + 18 * math.sin(a), 0
            a = ang0 + (460 - 215) * 2 * math.pi / 64
            x1, y1 = PX + 22 * math.cos(a), PY + 18 * math.sin(a)
            y = y1 + (t - 460) * 1.2
            return x1 + (t - 460) * (0.6 - 0.6 * i), min(y, 236), 0 if y < 232 else HIDDEN
        return p
    actors = [Actor(PAIR, 0, None, pair), Actor(SINGLE, 2, PICK, pick),
              Actor(SINGLE, 3, DRONE, diver(0)), Actor(SINGLE, 4, STINGER, diver(1)), Actor(SINGLE, 5, WARDEN, diver(2))]
    events = [(0, 'msg', ('ACT 2', 'THE PICK')), (50, 'snd', 11), (T_DROP, 'snd', 4), (215, 'snd', 15),
              (460, 'snd', 11)]
    return L, actors, events


# ---------------------------------------------------------------- act 3: CROSSFIRE HURRICANE
# The Hurricane rolls in after the pair, stops in the middle and looks about. The pair sneak
# back across the top behind it; it spots them and chases them off the screen.
def act3():
    L = 620
    Y = 150
    def pair(t):
        if t < 20: return 250, Y, HIDDEN
        if t < 170: return lin(t, 20, 170, 250, 0), Y, 0
        if t < 290: return 0, 70, HIDDEN
        return lin(t, 290, 420, 0, 255), 70, 0 if t < 416 else HIDDEN
    def hound(t):
        if t < 70: return 250, Y - 12, HIDDEN
        if t < 230: return lin(t, 70, 230, 250, 96), Y - 12, 0
        if t < 360: return 96 + 6 * math.sin((t - 230) / 14), Y - 12, 0     # looks about
        x = lin(t, 360, 560, 96, 250)
        y = lin(t, 360, 460, Y - 12, 58)
        return x, y, 0 if t < 552 else HIDDEN
    actors = [Actor(PAIR, 0, None, pair), Actor(HOUND, 2, None, hound)]
    events = [(0, 'msg', ('ACT 3', 'CROSSFIRE HURRICANE')), (70, 'snd', 7), (360, 'snd', 7)]
    return L, actors, events


def build():
    out = ['; generated by cutgen.py - intermissions (r53)', 'cutacts: defw cut_a1,cut_a2,cut_a3']
    strings = {}
    for n, act in enumerate((act1, act2, act3), 1):
        L, actors, events = act()
        p = f'cut_a{n}'
        out.append(f'{p}: defw {L},{p}_ev')
        for k, a in enumerate(actors):
            (x0, y0), segs = segments(a.path, L)
            out.append(f'        defb {a.kind},{a.slot},{a.color},{a.codes[0]},{a.codes[1]},{x0 & 255},{y0 & 255}')
            out.append(f'        defw {p}_s{k}')
        out.append('        defb 0xff')
        for k, a in enumerate(actors):
            (x0, y0), segs = segments(a.path, L)
            out.append(f'{p}_s{k}:')
            for fr, vx, vy, fl in segs:
                out.append(f'        defb {fr},{vx},{vy},{fl}')
            out.append('        defb 0')
        out.append(f'{p}_ev:')
        for i, (t, kind, arg) in enumerate(events):
            if kind == 'snd':
                out.append(f'        defw {t}')
                out.append(f'        defb 1,{arg},0,0')
            else:
                lab = f'{p}_m{i}'
                out.append(f'        defw {t}')
                out.append(f'        defb 2,0')
                out.append(f'        defw {lab}')
                strings[lab] = arg
        out.append('        defw 0xffff')
        out.append('        defb 0xff,0,0,0')
    for lab, (a, b) in strings.items():
        out.append(f'{lab}: defw {lab}a,{lab}b')
        out.append(f'{lab}a: defb "{a}",0')
        out.append(f'{lab}b: defb "{b}",0')
    open('cutscenes.inc', 'w').write(NOTICE + '; generated by cutgen.py\n' + '\n'.join(out) + '\n')
    return out


if __name__ == '__main__':
    o = build()
    print('cutscenes.inc', sum(1 for l in o if 'defb' in l or 'defw' in l), 'data lines')
