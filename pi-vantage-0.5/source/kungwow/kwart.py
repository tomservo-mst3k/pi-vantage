# Kung Wow - an original kung-fu fighting game for 1943 hardware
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

"""Everything Kung Wow draws: fighters (hero faces right; opponents are mirrored),
effects, the six backdrops and the title picture, and the palettes."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'tkotommy'))
from PIL import Image, ImageDraw
import fighters as F
import scenes as S
from font import FONT

# ---- the cast: fighter 0 is Chosen Two, 1-12 the ladder ----
FIGHTERS = []                  # (name, style, weapon, sprite colour group)
PALS = {}                      # sprite colour group -> 16 colours
_names = [c[0] for c in F.CAST]
for k, (name, st, wp, pal) in enumerate(F.CAST):
    group = 0 if k == 0 else k + 1         # groups 2-7 for Limp Lo .. Evil Debbie
    FIGHTERS.append((name, st, wp, group))
    PALS[group] = pal
for name, st, wp, base in F.EXTRA:
    FIGHTERS.append((name, st, wp, base))
NAMES = [f[0] for f in FIGHTERS]
FRAME_ORDER = F.FRAME_ORDER


def mirror(rows):
    return [r[::-1] for r in rows]


def fighter_frames(k):
    name, st, wp, group = FIGHTERS[k]
    fr = F.all_frames(st, wp)
    if k == 0:
        return {n: fr[n] for n in FRAME_ORDER}
    return {n: mirror(fr[n]) for n in FRAME_ORDER}


# ---- effects: small pictures in colour group 1 ----
FX_PAL = [(0, 0, 0), (15, 15, 15), (15, 14, 4), (15, 9, 2), (13, 2, 1), (8, 1, 1), (10, 10, 11), (14, 14, 15),
          (5, 12, 15), (2, 5, 13), (4, 13, 5), (1, 1, 2), (9, 6, 3), (11, 4, 13), (15, 8, 10), (6, 6, 7)]
PALS[1] = FX_PAL


def _img(w, h):
    return Image.new('P', (w, h), 0)


def _rows(im):
    w, h = im.size
    p = im.load()
    return [[p[x, y] for x in range(w)] for y in range(h)]


def effects():
    fx = {}
    # hit sparks: three sizes of a starburst
    for n, r in enumerate((4, 7, 10)):
        im = _img(32, 32)
        d = ImageDraw.Draw(im)
        c = 16
        for a in range(0, 360, 45):
            import math
            ca, sa = math.cos(math.radians(a)), math.sin(math.radians(a))
            r2 = r if a % 90 == 0 else r * 0.7
            d.line([(c + ca * 2, c + sa * 2), (c + ca * r2, c + sa * r2)], fill=3, width=3)
            d.line([(c + ca * 2, c + sa * 2), (c + ca * (r2 - 1), c + sa * (r2 - 1))], fill=1, width=1)
        d.ellipse([c - 2, c - 2, c + 2, c + 2], fill=2)
        fx['SPARK%d' % n] = _rows(im)
    # a dart flying left
    im = _img(16, 16)
    d = ImageDraw.Draw(im)
    d.line([(2, 8), (13, 8)], fill=6, width=1)
    d.polygon([(0, 8), (4, 6), (4, 10)], fill=7)
    d.polygon([(12, 5), (15, 8), (12, 11), (11, 8)], fill=4)
    fx['DART'] = _rows(im)
    # a throwing star, two turns
    for n in range(2):
        im = _img(16, 16)
        d = ImageDraw.Draw(im)
        if n == 0:
            pts = [(8, 0), (10, 6), (15, 8), (10, 10), (8, 15), (6, 10), (0, 8), (6, 6)]
        else:
            pts = [(2, 2), (7, 5), (13, 2), (10, 8), (13, 13), (8, 10), (2, 13), (5, 8)]
        d.polygon(pts, fill=7, outline=11)
        d.ellipse([6, 6, 9, 9], fill=6, outline=11)
        fx['STAR%d' % n] = _rows(im)
    # shockwave ring: a tall flat ellipse moving along the floor
    im = _img(16, 16)
    d = ImageDraw.Draw(im)
    d.ellipse([3, 0, 14, 15], outline=8, width=2)
    d.ellipse([6, 4, 11, 11], outline=1, width=1)
    fx['RING'] = _rows(im)
    # a gust of wind
    im = _img(16, 16)
    d = ImageDraw.Draw(im)
    for y, x0 in ((3, 2), (8, 0), (13, 4)):
        d.line([(x0, y), (x0 + 11, y)], fill=7, width=1)
        d.line([(x0 + 11, y), (x0 + 14, y - 2)], fill=7, width=1)
    fx['GUST'] = _rows(im)
    # smoke
    for n in range(2):
        im = _img(32, 32)
        d = ImageDraw.Draw(im)
        for cx, cy, r in ((16, 16, 11 - 3 * n), (9, 20, 7), (23, 21, 7), (14, 10, 6), (21, 12, 5)):
            d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=6 if n == 0 else 15, outline=11)
        d.ellipse([12, 11, 18, 17], fill=7)
        fx['SMOKE%d' % n] = _rows(im)
    # a puff of dust
    im = _img(16, 16)
    d = ImageDraw.Draw(im)
    for cx, cy, r in ((5, 11, 4), (10, 10, 5), (8, 6, 3)):
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=7, outline=6)
    fx['DUST'] = _rows(im)
    # little stars spinning round a dazed head
    for n in range(2):
        im = _img(32, 16)
        d = ImageDraw.Draw(im)
        for k in range(3):
            x = 4 + k * 10 + (4 if n else 0)
            d.polygon([(x, 2), (x + 2, 6), (x + 6, 6), (x + 3, 9), (x + 4, 13), (x, 10), (x - 4, 13), (x - 3, 9), (x - 6, 6), (x - 2, 6)],
                      fill=2, outline=3)
        fx['DIZZY%d' % n] = _rows(im)
    # a dart-sized flash for a block of damage on the floor? (not needed) -- a stomp crack
    im = _img(32, 16)
    d = ImageDraw.Draw(im)
    d.line([(0, 14), (8, 8), (14, 12), (22, 5), (31, 9)], fill=11, width=2)
    d.line([(8, 8), (12, 2)], fill=11, width=1)
    fx['CRACK'] = _rows(im)
    return fx


# ---- scenes: the picture's indices go 1..15 (0 is see-through on this layer) ----
def squeeze(im, pal, name):
    px = im.load()
    used = sorted({px[x, y] for x in range(S.W) for y in range(S.H)})
    if len(used) > 15:                       # merge the two closest colours
        best = None
        for i, a in enumerate(used):
            for b in used[i + 1:]:
                d = sum((u - v) ** 2 for u, v in zip(pal[a], pal[b]))
                if best is None or d < best[0]:
                    best = (d, a, b)
        _, a, b = best
        merge = {b: a}
        used = [u for u in used if u != b]
    else:
        merge = {}
    new = {u: i + 1 for i, u in enumerate(used)}
    rows = [[new[merge.get(px[x, y], px[x, y])] for x in range(S.W)] for y in range(S.H)]
    out = [(0, 0, 0)] + [pal[u] for u in used] + [(0, 0, 0)] * (15 - len(used))
    return rows, out


def scene_pictures():
    out = []
    for fn in S.SCENES:
        im, pal = fn()
        out.append(squeeze(im, pal, fn.__name__))
    return out


# ---- the title picture ----
def title_picture():
    pal = [(0, 0, 0), (2, 0, 5), (5, 1, 8), (9, 2, 9), (13, 5, 8), (15, 10, 6), (4, 1, 6), (2, 0, 3),
           (12, 2, 2), (15, 15, 9), (15, 11, 2), (13, 6, 0), (6, 0, 0), (15, 15, 15), (15, 7, 3)]
    im = Image.new('P', (S.W, S.H), 0)
    p = im.load()
    S.sky(im, 0, 256, [1, 2, 3, 4, 5])
    d = ImageDraw.Draw(im)
    d.ellipse([70, 160, 154, 244], fill=14)
    d.ellipse([84, 174, 140, 230], fill=10)
    S.ridge(im, 205, 20, 31, 6, None, step=9)
    S.ridge(im, 225, 12, 32, 7, None, step=11)
    S.pagoda(d, 112, 232, 5, 54, 8, 12, 11)
    # the logo: two lines of big block letters, gold with a dark red outline
    def letters(text, y0, scale):
        gap = scale
        wtxt = sum(5 * scale + gap for _ in text) - gap
        x = (S.W - wtxt) // 2
        for ch in text:
            g = FONT[ch]
            for gy, row in enumerate(g):
                for gx, c in enumerate(row):
                    if c == '#':
                        for yy in range(scale):
                            for xx in range(scale):
                                X, Y = x + gx * scale + xx, y0 + gy * scale + yy
                                # a three-tone ramp down the letter
                                t = (gy * scale + yy) / (7 * scale)
                                p[X, Y] = 9 if t < 0.35 else (10 if t < 0.7 else 11)
            x += 5 * scale + gap
    layer = Image.new('P', (S.W, S.H), 0)
    save = im
    letters('KUNG', 22, 8)
    letters('WOW', 86, 8)
    # outline: any empty pixel next to a gold one, twice, and a drop shadow
    q = im.load()
    gold = {9, 10, 11}
    def grow(src, mark):
        pts = []
        for y in range(S.H):
            for x in range(S.W):
                if q[x, y] in mark:
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (-1, -1), (1, -1), (-1, 1)):
                        X, Y = x + dx, y + dy
                        if 0 <= X < S.W and 0 <= Y < 100 + 60 and q[X, Y] not in gold and q[X, Y] != 12:
                            pts.append((X, Y))
        for X, Y in pts:
            q[X, Y] = 12
    grow(im, gold)
    grow(im, gold | {12})
    return squeeze_title(im, pal)


def squeeze_title(im, pal):
    px = im.load()
    return [[max(1, px[x, y]) for x in range(S.W)] for y in range(S.H)], pal


# ---- colour tables ----
CHR_PAL = {  # text colours: groups of 3 (pixel 1..3); pixel 0 is transparent
    0: [(15, 15, 15), (9, 9, 11), (0, 0, 0)],     # white
    1: [(15, 13, 2), (11, 8, 0), (0, 0, 0)],      # gold
    2: [(14, 2, 2), (5, 5, 6), (0, 0, 0)],        # red full bar, empty is grey
    3: [(3, 13, 4), (5, 5, 6), (0, 0, 0)],        # green full bar
    4: [(6, 10, 15), (3, 5, 10), (0, 0, 0)],      # blue
}
SCENE_BLOCK = [1, 2, 3, 4, 6, 7]     # scene k's colours: palette entries 16 * block ..; the title uses block 0
TITLE_BLOCK = 0


def preview(path):
    """the whole cast on one sheet, for a look"""
    sc = 2
    img = Image.new('RGB', (16 * 64 * sc // 2, 13 * 64 * sc // 2), (50, 60, 80))
    for k in range(13):
        fr = fighter_frames(k)
        pal = PALS[FIGHTERS[k][3]]
        for n, name in enumerate(FRAME_ORDER):
            for y in range(64):
                for x in range(64):
                    v = fr[name][y][x]
                    if v:
                        c = pal[v]
                        img.putpixel((n * 64 + x, k * 64 + y), (c[0] * 17, c[1] * 17, c[2] * 17))
    img.save(path)


if __name__ == '__main__':
    preview('/tmp/allcast.png')
    rows, pal = title_picture()
    im = Image.new('RGB', (S.W, S.H))
    for y in range(S.H):
        for x in range(S.W):
            c = pal[rows[y][x] % len(pal)]
            im.putpixel((x, y), (c[0] * 17, c[1] * 17, c[2] * 17))
    im.save('/tmp/title.png')
