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

"""Exile graphics + colour PROM for Scramble-type hardware (original artwork).
Writes 5f.k / 5h.k (2 bitplanes) and 82s123.6e (palette) into the output dir.
All images are authored upright as seen on the vertical monitor and converted
to the board's rotated layout: tile (gx,gy) -> screen (7-gy, gx);
sprite (gx,gy) -> screen (15-gy, gx)."""
import os, sys
from gfx import Gfx

g = Gfx()

def tile(code, rows, cmap):
    for sy in range(8):
        r = rows[sy] if sy < len(rows) else ''
        for sx in range(8):
            v = r[sx] if sx < len(r) else '.'
            g.charpix(code, sy, 7 - sx, cmap.get(v, 0))

def tile16(code, rows, cmap):          # 16x8 image across two tiles
    tile(code, [r[:8] for r in rows], cmap)
    tile(code + 1, [r[8:16] for r in rows], cmap)

def sprite(code, rows, cmap, ox=None, oy=None):
    h = len(rows); w = max(len(r) for r in rows)
    if ox is None: ox = (16 - w) // 2
    if oy is None: oy = (16 - h) // 2
    img = [['.'] * 16 for _ in range(16)]
    for y, r in enumerate(rows):
        for x, v in enumerate(r):
            if 0 <= x + ox < 16 and 0 <= y + oy < 16: img[y + oy][x + ox] = v
    for sy in range(16):
        for sx in range(16):
            g.sprpix(code, sy, 15 - sx, cmap.get(img[sy][sx], 0))

def pad16(rows):
    w = max(len(r) for r in rows); l = (16 - w) // 2
    return ['.' * l + r.ljust(w, '.') + '.' * (16 - w - l) for r in rows]

# ---------------- font (5x7, original) ----------------
FONT = {
 '0': [".###.","#...#","#..##","#.#.#","##..#","#...#",".###."],
 '1': ["..#..",".##..","..#..","..#..","..#..","..#..",".###."],
 '2': [".###.","#...#","....#","..##.",".#...","#....","#####"],
 '3': ["####.","....#","....#",".###.","....#","....#","####."],
 '4': ["...#.","..##.",".#.#.","#..#.","#####","...#.","...#."],
 '5': ["#####","#....","####.","....#","....#","#...#",".###."],
 '6': ["..##.",".#...","#....","####.","#...#","#...#",".###."],
 '7': ["#####","....#","...#.","..#..",".#...",".#...",".#..."],
 '8': [".###.","#...#","#...#",".###.","#...#","#...#",".###."],
 '9': [".###.","#...#","#...#",".####","....#","...#.",".##.."],
 'A': [".###.","#...#","#...#","#####","#...#","#...#","#...#"],
 'B': ["####.","#...#","#...#","####.","#...#","#...#","####."],
 'C': [".###.","#...#","#....","#....","#....","#...#",".###."],
 'D': ["####.","#...#","#...#","#...#","#...#","#...#","####."],
 'E': ["#####","#....","#....","####.","#....","#....","#####"],
 'F': ["#####","#....","#....","####.","#....","#....","#...."],
 'G': [".###.","#...#","#....","#.###","#...#","#...#",".####"],
 'H': ["#...#","#...#","#...#","#####","#...#","#...#","#...#"],
 'I': [".###.","..#..","..#..","..#..","..#..","..#..",".###."],
 'J': ["..###","...#.","...#.","...#.","#..#.","#..#.",".##.."],
 'K': ["#...#","#..#.","#.#..","##...","#.#..","#..#.","#...#"],
 'L': ["#....","#....","#....","#....","#....","#....","#####"],
 'M': ["#...#","##.##","#.#.#","#.#.#","#...#","#...#","#...#"],
 'N': ["#...#","##..#","#.#.#","#..##","#...#","#...#","#...#"],
 'O': [".###.","#...#","#...#","#...#","#...#","#...#",".###."],
 'P': ["####.","#...#","#...#","####.","#....","#....","#...."],
 'Q': [".###.","#...#","#...#","#...#","#.#.#","#..#.",".##.#"],
 'R': ["####.","#...#","#...#","####.","#.#..","#..#.","#...#"],
 'S': [".####","#....","#....",".###.","....#","....#","####."],
 'T': ["#####","..#..","..#..","..#..","..#..","..#..","..#.."],
 'U': ["#...#","#...#","#...#","#...#","#...#","#...#",".###."],
 'V': ["#...#","#...#","#...#","#...#","#...#",".#.#.","..#.."],
 'W': ["#...#","#...#","#...#","#.#.#","#.#.#","##.##","#...#"],
 'X': ["#...#","#...#",".#.#.","..#..",".#.#.","#...#","#...#"],
 'Y': ["#...#","#...#",".#.#.","..#..","..#..","..#..","..#.."],
 'Z': ["#####","....#","...#.","..#..",".#...","#....","#####"],
 '&': [".##..","#..#.","#.#..",".#...","#.#.#","#..#.",".##.#"],
 '!': ["..#..","..#..","..#..","..#..","..#..",".....","..#.."],
 '.': [".....",".....",".....",".....",".....",".##..",".##.."],
 '-': [".....",".....",".....",".###.",".....",".....","....."],
 '/': ["....#","...#.","...#.","..#..",".#...",".#...","#...."],
 ':': [".....",".##..",".##..",".....",".##..",".##..","....."],
 '(': ["...#.","..#..",".#...",".#...",".#...","..#..","...#."],
 ')': [".#...","..#..","...#.","...#.","...#.","..#..",".#..."],
 '+': [".....","..#..","..#..","#####","..#..","..#..","....."],
 '_': [".....",".....",".....",".....",".....",".....","#####"],
 'x': [".....",".....","#...#",".#.#.","..#..",".#.#.","#...#"],
}
for ch, rows in FONT.items():
    code = ord(ch) if ch != 'x' else 0x5c
    tile(code, ['.' + r for r in rows], {'#': 1})

# ---------------- formation tiles (16x8 across two tiles) ----------------
DRONE_A = ["....GG....","...GwwG...","..GGwwGG..",".GG.GG.GG.","GG..GG..GG","G...yy...G","....yy...."]
DRONE_B = ["....GG....","...GwwG...","..GGwwGG..",".GGGGGGGG.","G...GG...G","....yy....","...y..y..."]
STING_A = [".....r.....","....rRr....","...rrRrr...",".r.rRyRr.r.","rr.rRRRr.rr","rrrrrRrrrrr",".rr..r..rr.","..r.....r.."]
STING_B = [".....r.....","....rRr....","r..rrRrr..r","rr.rRyRr.rr",".rrrRRRrrr.","...rrRrr...","..rr.r.rr..",".r.......r."]
WARD_A  = [".....yyy.....","....yyyyy....","...yyocoyy...","..yyoccooyy..",".yyyyyyyyyyy.","yoy.yoooy.yoy","yoy..yoy..yoy","y.....y.....y"]
WARD_B  = [".....yyy.....","....yyyyy....","...yyocoyy...","..yyoccooyy..",".yyyyyyyyyyy.",".oy.yoooy.yo.","..yy.yoy.yy..","....y...y...."]
CD = {'G': 1, 'w': 2, 'y': 3}
CS = {'r': 1, 'R': 2, 'y': 3}
CW = {'y': 1, 'o': 2, 'c': 3}
tile16(0x60, pad16(DRONE_A), CD); tile16(0x62, pad16(DRONE_B), CD)
tile16(0x64, pad16(STING_A), CS); tile16(0x66, pad16(STING_B), CS)
tile16(0x68, pad16(WARD_A), CW);  tile16(0x6a, pad16(WARD_B), CW)
EXT_A = ["....3..1.3......","..1..313..1.....",".3.13232231.3...","..12322223221...","..32322323213...","..1.32233.31.3..",".3..1.3..1......","......1....3...."]
EXT_B = [".1.....3.....1..","...3...1..3.....","1....1...1...3..","..3.......1.....","....1..3.....1..",".3.......1...3..","....3..1....1...","1........3......"]
CE = {'1': 1, '2': 2, '3': 3}
tile16(0x6c, EXT_A, CE); tile16(0x6e, EXT_B, CE)
tile(0x70, ["........","..1....1",".1.1..1.",".1.1..1.","11111111","1.1..1.1","..1..1..","........"], {'1': 1})   # life icon
tile(0x71, ["........",".222222.",".211112.","..2112..","..2112..","...22...","...22...","........"], {'1': 1, '2': 2})  # pick icon
tile(0x72, ["...11...","..1111..",".111111.","11111111","..1111..","..1111..","..1111..","........"], {'1': 1})   # r40: escape-tunnel arrow
# r48: title logo (rounded, slanted letters) - see logo.py
import logo
_u, _codes, _rows = logo.build()
for _t, _c in zip(_u, _codes):
    tile(_c, [''.join(str(v) for v in r) for r in _t], {'1': 1, '2': 2, '3': 3})

# ---------------- sprites (codes 32..63 -> chars 0x80..0xff) ----------------
# 0.2: Keith and Mick are two fighters, noses down (they fire toward the bottom):
# Keith a twin-cannon interceptor with forward-swept wings, Mick a small arrowhead.
# Drawn nose up here and flipped, so the rows read the way the ships point in play.
KEITH = ["....r...r....","....w...w....","....w.c.w....","....wwcww....","...wwwwwww...","w..wwwwwww..w","ww.wrwwwrw.ww",".wwwwwwwwwww.","..wwwwwwwww..","...ww.w.ww...","...r..w..r...","......r......"][::-1]
MICK  = [".....c.....","....wcw....","....www....","...wwrww...","..wwwrwww..",".wwwwwwwww.","ww.wwwww.ww","w...rwr...w",".....r....."][::-1]
CP = {'r': 1, 'c': 2, 'w': 3}
sprite(32, KEITH, CP); sprite(33, MICK, CP)
sprite(34, DRONE_A, CD); sprite(35, DRONE_B, CD)
sprite(36, STING_A, CS); sprite(37, STING_B, CS)
sprite(38, WARD_A, CW); sprite(39, WARD_B, CW)
GREN = ["..33..","..1...",".1111.","121121","112211","121121",".1111."]
sprite(40, GREN, {'1': 1, '2': 2, '3': 3})
PICK_A = ["2222222","2111112",".21112.",".21112.","..212..","...2..."]
PICK_B = ["...2...","..212..","..212..","..212..","..212..","...2..."]
CK = {'1': 1, '2': 2}
sprite(41, PICK_A, CK); sprite(42, PICK_B, CK)
EXP1 = ["......1.........","..1....3...1....","....3..1..3.....","...1.32223.1....",".3..322223..3...","...3223322.1....","1..322333223..1.","...12233332.3...","..3.22333221....",".1..322322.3....","...3.2222..1..3.","..1..3.1.3......","....1...3...1...",".3....1.........","......3....1....","................"]
EXP2 = ["1.......3......1","...3.......1....",".1....1.3....3..","....3......1....","..1...3..1....3.","3....1....3.....","...1....3....1..",".3...3......3...","......1..3......","1..3......1...3.","....1..3.......1",".3.......1..3...","...3..1.....1...","1.....3...1.....","...1.......3..1.","................"]
EXP3 = ["................","................","................","................","......3.1.......",".....1323......","....3222231.....","....1233321.....","....3223221.....",".....12321......","......3.1.......","................","................","................","................","................"]
sprite(43, EXP1, CE); sprite(44, EXP2, CE); sprite(45, EXP3, CE)

# Crossfire Hurricane (r61): a hurricane seen from above - three curling arms of cloud
# round a glowing red eye. Frame 2 is the storm turned 30 degrees; the game also shows
# both frames turned half way round (flip bits), so it spins in four steps.
import math
def hound(first):
    theta = 0.0 if first else math.radians(30)
    W = H = 32
    im = [['.'] * W for _ in range(H)]
    cx = cy = 15.5
    for y in range(H):
        for x in range(W):
            dx, dy = x - cx, y - cy
            r = math.hypot(dx, dy); a = math.atan2(dy, dx)
            if r > 15.6: continue
            f = ((3 * (a - theta) - 3.8 * math.log(max(r, 1.0))) % (2 * math.pi)) / (2 * math.pi)
            if r < 2.6: c = '3'                       # the eye
            elif r < 4.4: c = '2'                     # eyewall
            elif f < 0.47: c = '2' if r < 9.5 else '1'   # bright arms, darker as they trail out
            elif r < 8.5: c = '1'
            elif f < 0.72 and r < 14.2: c = '1'
            else: c = '.'
            im[y][x] = c
    return [''.join(r) for r in im]
CH = {'1': 1, '2': 2, '3': 3}
for base, eyes in ((46, True), (50, False)):
    im = hound(eyes)
    for i, (qx, qy) in enumerate(((0, 0), (16, 0), (0, 16), (16, 16))):
        sprite(base + i, [r[qx:qx + 16] for r in im[qy:qy + 16]], CH, 0, 0)

# ---------------- colour PROM ----------------
def rgb(r, gg, b): return (b << 6) | (gg << 3) | r
PAL = [
 [0, rgb(7,1,0), rgb(2,6,3), rgb(7,7,3)],   # 0 Keith & Mick (red, cyan, white) / bullets
 [0, rgb(1,7,0), rgb(7,7,3), rgb(7,7,0)],   # 1 drone
 [0, rgb(7,1,0), rgb(7,4,1), rgb(7,7,0)],   # 2 stinger / red text
 [0, rgb(7,6,0), rgb(7,3,0), rgb(2,6,3)],   # 3 warden
 [0, rgb(3,3,2), rgb(6,6,3), rgb(7,0,0)],   # 4 Crossfire Hurricane (r54: storm grey, white, red eyes)
 [0, rgb(7,7,3), rgb(2,6,3), rgb(7,0,0)],   # 5 white text
 [0, rgb(7,7,0), rgb(7,3,0), rgb(7,7,3)],   # 6 yellow text / explosions / pick
 [0, rgb(5,5,2), rgb(1,4,0), rgb(7,0,0)],   # 7 grenade
]
prom = bytes(c for p in PAL for c in p)

if __name__ == '__main__':
    d = sys.argv[1]; os.makedirs(d, exist_ok=True)
    g.save(d)
    open(os.path.join(d, '82s123.6e'), 'wb').write(prom)
    print('gfx ok')
