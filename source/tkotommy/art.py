# TKO Tommy - an original boxing game for 1943 hardware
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

"""Original art for TKO Tommy, drawn in code: the arena, the opponent
Brutus Kane (front view) and the player's boxer Tommy (back view).

Boxers are built from body parts (capsules, ellipses, muscle shapes) posed
per frame and lit from the upper left by the renderer below, so every frame
of a boxer matches the others.  Images are lists of rows of
palette indices (0 = transparent), upright as seen on the screen."""

from PIL import Image, ImageDraw

# ---- palettes: 4-bit R, G, B ----
# Both boxers use the same layout: 1 outline, 2-6 skin (dark to light),
# 7-9 trunks, 10-12 gloves, 13-14 hair, 15 white.
SPR_PAL = {
    # group 0: Brutus Kane - auburn hair, purple trunks, red gloves (skin: YELLOW_SKINS below)
    0: [(0, 0, 0), (1, 1, 1), (5, 2, 1), (8, 4, 2), (11, 6, 3), (13, 9, 5), (15, 12, 8),
        (4, 1, 6), (7, 2, 11), (11, 6, 15), (6, 0, 1), (11, 1, 2), (15, 6, 5),
        (6, 2, 0), (11, 4, 1), (15, 15, 14)],
    # group 1: Brutus flashing when hit
    1: None,
    # group 2: Tommy - fair skin, feathered brown hair, red-and-white striped
    # trunks, red gloves taped white.  7-9 red, 10-12 white (shaded)
    2: [(0, 0, 0), (1, 1, 1), (7, 3, 2), (10, 6, 4), (13, 8, 6), (15, 11, 8), (15, 14, 11),
        (7, 0, 1), (12, 1, 2), (15, 6, 5), (8, 8, 10), (12, 12, 13), (15, 15, 15),
        (4, 2, 1), (9, 5, 2), (15, 15, 15)],
    # group 3: effects (stars, impact, sweat)
    3: [(0, 0, 0), (2, 1, 0), (15, 15, 15), (15, 15, 6), (15, 12, 2), (15, 7, 0), (13, 2, 1), (8, 12, 15),
        (4, 8, 15), (15, 15, 15), (15, 15, 15), (15, 15, 15), (15, 15, 15), (15, 15, 15), (15, 15, 15), (15, 15, 15)],
}

# background layer (the arena): 0 black, 1-3 far crowd, 4-6 red rope, 7-8 white rope,
# 9-10 blue rope, 11-13 canvas, 14 post, 15 spotlight
BG_PAL = [(0, 0, 0), (1, 1, 2), (2, 2, 4), (4, 3, 6), (6, 0, 1), (11, 1, 2), (15, 7, 6),
          (8, 8, 10), (15, 15, 15), (1, 2, 7), (3, 6, 13), (4, 5, 9), (6, 7, 12), (8, 10, 14),
          (9, 9, 10), (15, 14, 9)]

# the front of the crowd, on the second tile layer: palette 16-31
# 1 outline, 2-4 and 13 skin (with 5, darkest first: 5 2 3 4 13), 5 dark hair,
# 6 fair hair, 7-8 red, 9-10 blue, 11-12 green, 14-15 white (15 is also the
# camera flash)
CROWD_PAL = [(0, 0, 0), (1, 1, 2), (6, 3, 2), (10, 6, 4), (13, 9, 7), (3, 2, 1), (12, 9, 4),
             (7, 1, 1), (13, 4, 3), (2, 3, 8), (5, 8, 14), (1, 5, 2), (4, 10, 4), (15, 12, 10),
             (13, 13, 14), (15, 15, 15)]

CHR_PAL = {  # text colours: groups of 3 (pixel 1..3); pixel 0 is transparent
    0: [(15, 15, 15), (9, 9, 11), (0, 0, 0)],     # white
    1: [(15, 13, 2), (11, 8, 0), (0, 0, 0)],      # gold
    2: [(14, 2, 2), (8, 1, 1), (0, 0, 0)],        # red (bars)
    3: [(3, 13, 4), (1, 7, 2), (0, 0, 0)],        # green (bars)
    4: [(6, 10, 15), (3, 5, 10), (0, 0, 0)],      # blue
    5: [(5, 5, 6), (3, 3, 4), (0, 0, 0)],         # grey (empty bar)
}

OUT = 1
SKIN = [2, 3, 4, 5, 6]
TRUNKS = [7, 8, 9]
GLOVE = [10, 11, 12]
HAIR = [1, 13, 14]
TAPE = [9, 15]
WHITE = [15]

# ---- the renderer ----
# A figure is a list of parts drawn back to front.  Each part is a mask
# with a material (a ramp of palette indices, dark to light).  Its shading
# comes from a height map built from the distance to the part's edge (so a
# capsule shades like a cylinder and an ellipse like a dome), lit from the
# upper left and quantised to the ramp with a light 2x2 dither.  Where a
# part lies over an earlier one, the earlier one gets a dark contact line,
# which is what separates muscles and limbs; only the silhouette is outlined.
LIGHT = (-0.5, -0.62, 0.6)
_ln = sum(c * c for c in LIGHT) ** 0.5
LIGHT = tuple(c / _ln for c in LIGHT)
BAYER = ((0, 2), (3, 1))


def blank(w, h):
    return Image.new('P', (w, h), 0)


def capsule(d, a, b, r, fill):
    (x0, y0), (x1, y1) = a, b
    d.line([a, b], fill=fill, width=int(round(r * 2)))
    for x, y in (a, b):
        d.ellipse([x - r, y - r, x + r, y + r], fill=fill)


def _dist(m, w, h):
    """chamfer distance (in thirds of a pixel) from each inside pixel to the outside"""
    big = 1 << 20
    d = [[big if m[x, y] else 0 for x in range(w)] for y in range(h)]
    for y in range(h):
        for x in range(w):
            if d[y][x]:
                v = d[y][x]
                for dx, dy, c in ((-1, 0, 3), (-1, -1, 4), (0, -1, 3), (1, -1, 4)):
                    xx, yy = x + dx, y + dy
                    v = min(v, (d[yy][xx] if 0 <= xx < w and 0 <= yy < h else 0) + c)
                d[y][x] = v
    for y in range(h - 1, -1, -1):
        for x in range(w - 1, -1, -1):
            if d[y][x]:
                v = d[y][x]
                for dx, dy, c in ((1, 0, 3), (1, 1, 4), (0, 1, 3), (-1, 1, 4)):
                    xx, yy = x + dx, y + dy
                    v = min(v, (d[yy][xx] if 0 <= xx < w and 0 <= yy < h else 0) + c)
                d[y][x] = v
    return d


class ShiftDraw:
    """an ImageDraw that moves everything down by dy (room above a figure)"""

    def __init__(self, d, dy):
        self.d, self.dy = d, dy

    def _pts(self, xy):
        if xy and isinstance(xy[0], (tuple, list)):
            return [(x, y + self.dy) for x, y in xy]
        return [v + (self.dy if i % 2 else 0) for i, v in enumerate(xy)]

    def __getattr__(self, name):
        fn = getattr(self.d, name)
        return lambda xy, *a, **k: fn(self._pts(xy), *a, **k)


class Part:
    def __init__(self, w, h, ramp, draw, r=None, gloss=False, texture=None, flatten=1.0, oy=0, shadow=True):
        self.mask = Image.new('1', (w, h), 0)
        dr = ImageDraw.Draw(self.mask)
        draw(ShiftDraw(dr, oy) if oy else dr, 1)
        self.ramp, self.r, self.gloss, self.texture, self.flatten = ramp, r, gloss, texture, flatten
        self.shadow = shadow


_Part = Part        # tommy() wraps it to add headroom


class Figure:
    """xf: optional (base_w, base_h, sx, sy) - parts are drawn in a base_w x base_h
    space and scaled into this figure by sx, sy about the middle of the feet
    (base (base_w / 2, base_h) lands on (w / 2, h)), so one set of poses makes
    boxers of different sizes"""

    def __init__(self, w, h, xf=None):
        self.w, self.h = w, h
        self.xf = xf
        self.img = blank(w, h)
        self.level = [[-1] * w for _ in range(h)]
        self.ramp = [[None] * w for _ in range(h)]
        self.pid = [[0] * w for _ in range(h)]     # which part each pixel came from (1 up)
        self.nparts = 0

    def _map(self, x, y):
        bw, bh, sx, sy = self.xf
        return int(round(self.w / 2 + (x - bw / 2) * sx)), int(round(self.h - (bh - y) * sy))

    def add(self, part):
        w, h = self.w, self.h
        r = part.r
        if self.xf:
            bw, bh, sx, sy = self.xf
            # inverse: base x = bw/2 + (X - w/2) / sx, base y = bh - (h - Y) / sy
            data = (1 / sx, 0, bw / 2 - (w / 2) / sx, 0, 1 / sy, bh - h / sy)
            part.mask = part.mask.transform((w, h), Image.AFFINE, data, resample=Image.NEAREST)
            if r is not None:
                r = r * (sx + sy) / 2
        m = part.mask.load()
        dist = _dist(m, w, h)
        if r is None:
            r = max(max(row) for row in dist) / 3.0 or 1.0
        hm = [[0.0] * w for _ in range(h)]
        for y in range(h):
            for x in range(w):
                if dist[y][x]:
                    t = min(dist[y][x] / 3.0 / r, 1.0)
                    hm[y][x] = (1 - (1 - t) ** 2) ** 0.5 * r * part.flatten
        p = self.img.load()
        n = len(part.ramp)
        # contact shadow on whatever this part covers the edge of
        for y in range(h if part.shadow else 0):
            for x in range(w):
                if m[x, y] or self.level[y][x] < 0:
                    continue
                if any(0 <= x + dx < w and 0 <= y + dy < h and m[x + dx, y + dy]
                       for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                    rp = self.ramp[y][x]
                    lv = max(0, self.level[y][x] - (1 if rp is part.ramp else 2))
                    self.level[y][x] = lv
                    p[x, y] = rp[lv]
        for y in range(h):
            for x in range(w):
                if not m[x, y]:
                    continue
                gx = (hm[y][x + 1] if x + 1 < w else 0) - (hm[y][x - 1] if x > 0 else 0)
                gy = (hm[y + 1][x] if y + 1 < h else 0) - (hm[y - 1][x] if y > 0 else 0)
                nx, ny, nz = -gx / 2, -gy / 2, 1.0
                ln = (nx * nx + ny * ny + nz * nz) ** 0.5
                lam = max(0.0, (nx * LIGHT[0] + ny * LIGHT[1] + nz * LIGHT[2]) / ln)
                shade = 0.12 + 0.88 * lam
                if nx / ln > 0.45 and ny / ln > 0.2:          # bounce light on the far edge
                    shade += 0.1
                if part.texture:
                    shade += part.texture(x, y)
                v = shade * (n - 1) + (BAYER[y & 1][x & 1] - 1.5) * 0.1
                lv = max(0, min(n - 1, int(round(v))))
                if part.gloss and lam > 0.97 and n > 1:
                    lv = n - 1
                self.level[y][x] = lv
                self.ramp[y][x] = part.ramp
                self.pid[y][x] = self.nparts + 1
                p[x, y] = part.ramp[lv]
        self.nparts += 1

    def dot(self, pts, colour):
        p = self.img.load()
        if self.xf:
            pts = [self._map(x, y) for x, y in pts]
        for x, y in pts:
            if 0 <= x < self.w and 0 <= y < self.h:
                p[x, y] = colour

    def outline(self):
        w, h = self.w, self.h
        p = self.img.load()
        src = [[p[x, y] for x in range(w)] for y in range(h)]
        for y in range(h):
            for x in range(w):
                if src[y][x] == 0 and any(0 <= x + dx < w and 0 <= y + dy < h and src[y + dy][x + dx]
                                          for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                    p[x, y] = OUT

    def wire(self, line, inner, solid=()):
        """a wireframe: the silhouette in `line`, the edges between parts in
        `inner`, everything else see-through - except parts drawn in one of the
        `solid` ramps (gloves), which keep their shading"""
        w, h = self.w, self.h
        p = self.img.load()
        out = [[0] * w for _ in range(h)]
        for y in range(h):
            for x in range(w):
                me = self.pid[y][x]
                if me and any(self.ramp[y][x] is r for r in solid):
                    out[y][x] = p[x, y]
                    continue
                nb = [self.pid[y + dy][x + dx] if 0 <= x + dx < w and 0 <= y + dy < h else 0
                      for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))]
                if not me:
                    if any(nb):
                        out[y][x] = line                   # just outside the body
                elif not all(nb):
                    out[y][x] = line                       # and its edge: a two-pixel outline
                elif any(n and n != me and n > me for n in nb):
                    out[y][x] = inner                      # where a later part lies over this one
        return out

    def see_through(self, solid=()):
        """the figure half see-through: its outline and any part in a `solid`
        ramp (gloves) whole, everything else on a checkerboard, so what's
        behind shows between its pixels"""
        rows = self.rows()
        for y in range(self.h):
            for x in range(self.w):
                v = rows[y][x]
                if v and v != OUT and not any(self.ramp[y][x] is r for r in solid) and (x + y) & 1:
                    rows[y][x] = 0
        return rows

    def rows(self):
        self.outline()
        p = self.img.load()
        return [[p[x, y] for x in range(self.w)] for y in range(self.h)]


def hair_tex(x, y):
    return -0.28 if (x * 2 + y) % 5 == 0 else (0.12 if (x * 2 + y) % 5 == 2 else 0.0)


def to_rows(img):
    w, h = img.size
    p = img.load()
    return [[p[x, y] for x in range(w)] for y in range(h)]


def mirror(rows):
    return [list(reversed(r)) for r in rows]


# ---- the opponents (front view, 80 x 128 frames).  One body generator,
#      four builds; each has its own palette group with the same layout ----
BW, BH = 96, 192          # frames; the poses are drawn for an 80 x 176 body (head to boots), then scaled
BASE_W, BASE_H = 80, 176

OPPONENTS = [
    # 1: Brick Slabchest, "the Scrapyard Kid" - a wiry rookie with a blond crew cut and freckles
    dict(key='rusty', group=4, sx=0.8, sy=0.86, sw=16, ww=11, au=6.5, af=5.5, ad=7.5, leg=7, gl=0, hw=10, abs=1,
         hair='crew', freckles=True,
         pal=[(0, 0, 0), (1, 1, 1), (7, 3, 2), (10, 6, 4), (13, 9, 6), (15, 11, 8), (15, 14, 11),
              (1, 5, 2), (3, 9, 3), (8, 13, 6), (8, 3, 1), (12, 6, 2), (15, 10, 5),
              (10, 8, 2), (15, 13, 6), (15, 15, 14)]),
    # 2: Buck Rockgroin, "the Shark" - lean and quick, slicked black hair, a headband, teal trunks
    dict(key='mako', group=6, sx=0.9, sy=1.0, sw=18, ww=12, au=7.5, af=6, ad=8.5, leg=7.5, gl=0, hw=10, abs=3,
         hair='slick', headband=True, smirk=True,
         pal=[(0, 0, 0), (1, 1, 1), (5, 3, 1), (8, 5, 2), (11, 7, 4), (13, 10, 6), (15, 12, 9),
              (0, 5, 6), (1, 9, 10), (6, 13, 13), (1, 2, 7), (3, 5, 12), (8, 10, 15),
              (2, 2, 3), (5, 5, 7), (15, 15, 14)]),
    # 3: Angus Beefknuckle, "the Bruiser" - long-limbed, huge arms, an auburn mane, purple trunks
    dict(key='brutus', group=0, sw=19, ww=12, au=8.5, af=6.5, ad=9, leg=8, gl=1, hw=11, abs=3,
         hair='mane', pal=None),
    # 4: Ike "Ironside" Okafor, the champion - a heavyweight wall with a high-top fade, crimson trunks
    dict(key='ike', group=8, sx=1.2, sy=1.0, sw=22, ww=16, au=9.5, af=7.5, ad=10, leg=9, gl=2, hw=12, abs=2,
         hair='hightop', scar=True,
         pal=[(0, 0, 0), (0, 0, 0), (2, 1, 0), (4, 2, 1), (6, 4, 2), (9, 6, 3), (12, 9, 6),
              (8, 5, 0), (12, 9, 1), (15, 13, 5), (2, 2, 3), (4, 4, 6), (9, 9, 11),
              (2, 1, 1), (4, 3, 3), (15, 15, 14)]),
]
OPPONENTS[2]['pal'] = SPR_PAL[0]
for _o in OPPONENTS:
    SPR_PAL[_o['group']] = _o['pal']
# the hardware has 8 sprite palettes, so every opponent flashes with the same
# pale palette (colour group 1; groups 5, 7 and 9 point at it too)
SPR_PAL[1] = [(0, 0, 0), (4, 3, 3), (13, 10, 8), (14, 12, 10), (15, 13, 11), (15, 14, 12), (15, 15, 14),
              (12, 10, 14), (14, 12, 15), (15, 14, 15), (15, 9, 9), (15, 11, 11), (15, 14, 13),
              (13, 10, 8), (15, 13, 11), (15, 15, 15)]
# sprite colour group (the attribute's 4 bits) -> hardware palette 0-7
# colour group 12 is a spare look for the made-up opponents: black hair,
# red trunks, white gloves (skin: YELLOW_SKINS below)
SPR_PAL[12] = [(0, 0, 0), (1, 1, 1), (5, 3, 2), (8, 5, 3), (11, 7, 5), (13, 10, 7), (15, 12, 9),
               (7, 0, 0), (12, 2, 1), (15, 6, 3), (9, 7, 0), (13, 11, 1), (15, 15, 6),
               (2, 2, 2), (5, 5, 5), (15, 15, 14)]
# every opponent is yellow-skinned, cartoon style (indices 2-6, dark to light);
# Rusty's hair goes rusty orange so it doesn't vanish against yellow skin
# each with his own hue, darkest to lightest
YELLOW_SKINS = {
    4: [(7, 4, 1), (11, 7, 2), (14, 10, 4), (15, 12, 7), (15, 14, 11)],   # Rusty: pale, peachy yellow
    6: [(8, 3, 0), (12, 5, 0), (15, 8, 1), (15, 10, 3), (15, 13, 8)],     # Mako: deep orange-gold
    0: [(7, 3, 0), (11, 6, 0), (14, 9, 1), (15, 11, 2), (15, 14, 8)],     # Brutus: warm cartoon yellow
    8: [(6, 2, 0), (9, 4, 0), (12, 6, 1), (14, 8, 2), (15, 11, 6)],       # Ike: dark amber
    12: [(7, 3, 1), (11, 6, 2), (14, 8, 3), (15, 10, 5), (15, 13, 9)],   # the spare look: sandy orange
}
for _g, _ramp in YELLOW_SKINS.items():
    SPR_PAL[_g] = SPR_PAL[_g][:2] + _ramp + SPR_PAL[_g][7:]
SPR_PAL[12] = SPR_PAL[12][:10] + [(8, 8, 9), (12, 12, 13), (15, 15, 15)] + SPR_PAL[12][13:]   # white gloves on the spare look
SPR_PAL[4] = SPR_PAL[4][:13] + [(9, 3, 0), (14, 6, 1)] + SPR_PAL[4][15:]
OPPONENTS[0]['pal'] = SPR_PAL[4]
# Ike's gold trunks would vanish against yellow skin: crimson instead
SPR_PAL[8] = SPR_PAL[8][:7] + [(7, 0, 1), (12, 1, 2), (15, 6, 5)] + SPR_PAL[8][10:]
OPPONENTS[3]['pal'] = SPR_PAL[8]
SPR_PALETTE_OF = {0: 0, 1: 1, 2: 2, 3: 3, 4: 4, 5: 1, 6: 5, 7: 1, 8: 6, 9: 1, 12: 7, 13: 1}


def boxer(o, pose):
    """o: an OPPONENTS entry.  pose: head (dx, dy), lean, crouch, face,
    arms: [(shoulder, elbow, glove, gsize, front)] drawn for Brutus's build"""
    W, H = BASE_W, BASE_H
    f = Figure(BW, BH, (BASE_W, BASE_H, o.get('sx', 1.0), o.get('sy', 1.0)))
    cx = 40 + pose.get('lean', 0)
    cr = pose.get('crouch', 0)
    hx, hy = pose.get('head', (0, 0))
    sh = 38 + cr                     # shoulder line
    hcx, hcy = cx + hx, 21 + cr + hy  # centre of the head
    sw, ww, hw = o['sw'], o['ww'], o['hw']
    spread = (sw - 19) * 0.6          # shoulders sit wider or narrower than Brutus's

    def arm(s, el, gl, gs):
        side = -1 if s[0] < 40 else 1
        s = (s[0] - side * 3 + side * spread, s[1])
        el = (el[0] + side * spread * 0.5, el[1])
        gw, gh = gs[0] + o['gl'], gs[1] + o['gl']
        mid = ((s[0] * 3 + el[0] * 2) / 5, (s[1] * 3 + el[1] * 2) / 5)
        cuff = ((gl[0] * 2 + el[0]) / 3, (gl[1] * 2 + el[1]) / 3)
        au, af, ad = o['au'], o['af'], o['ad']
        bulge = [] if o.get('female') else [Part(W, H, SKIN, lambda d, c: d.ellipse([mid[0] - au + 1.5, mid[1] - au + 2.5,
                                                         mid[0] + au - 1.5, mid[1] + au - 2.5], fill=c), r=au - 2.5)]
        return [Part(W, H, SKIN, lambda d, c: capsule(d, s, el, au, c), r=au)] + bulge + [
                Part(W, H, SKIN, lambda d, c: capsule(d, el, cuff, af, c), r=af),
                Part(W, H, SKIN, lambda d, c: d.ellipse([s[0] - ad - 1, s[1] - ad, s[0] + ad + 1, s[1] + ad], fill=c), r=ad),
                Part(W, H, GLOVE[:2], lambda d, c: capsule(d, cuff, ((gl[0] * 3 + el[0]) / 4, (gl[1] * 3 + el[1]) / 4), af - 0.5, c), r=af),
                Part(W, H, GLOVE, lambda d, c: d.ellipse([gl[0] - gw, gl[1] - gh, gl[0] + gw, gl[1] + gh], fill=c), gloss=True)]

    back, front = [], []
    for a in pose['arms']:
        (front if a[4] else back).append(arm(*a[:4]))
    hair = o['hair']
    if hair == 'mane':                # falls behind his neck and shoulders
        f.add(Part(W, H, HAIR, lambda d, c: (d.ellipse([hcx - 16, hcy - 18, hcx + 16, hcy + 6], fill=c),
                                             d.polygon([(hcx - 16, hcy - 6), (hcx + 16, hcy - 6), (hcx + 19, hcy + 18),
                                                        (hcx + 10, hcy + 14), (hcx - 10, hcy + 14), (hcx - 19, hcy + 18)],
                                                       fill=c)), r=7, texture=hair_tex))
    elif hair == 'slick':             # a short tail behind the neck
        f.add(Part(W, H, HAIR, lambda d, c: (d.ellipse([hcx - 12, hcy - 16, hcx + 12, hcy + 4], fill=c),
                                             capsule(d, (hcx + 9, hcy + 2), (hcx + 13, hcy + 14), 3, c)), r=5, texture=hair_tex))
    elif hair == 'pony':              # a long ponytail swinging out behind her shoulder
        f.add(Part(W, H, HAIR, lambda d, c: (d.ellipse([hcx - 11, hcy - 16, hcx + 11, hcy + 4], fill=c),
                                             capsule(d, (hcx + 6, hcy - 10), (hcx + 14, hcy + 4), 4, c),
                                             capsule(d, (hcx + 14, hcy + 4), (hcx + 15, hcy + 26), 3.5, c),
                                             capsule(d, (hcx + 15, hcy + 26), (hcx + 13, hcy + 36), 2, c)),
                   r=5, gloss=True, texture=hair_tex))
    for a in back:
        for pt in a:
            f.add(pt)
    # legs, trunks and waistband
    # legs: hips go with the body, knees and feet stay planted (so the lower
    # legs are the same in most frames); boots in his trunks' colour, white socks
    lg = o['leg']
    # seen from across the ring the legs are foreshortened, so the boots land just
    # above the bottom of the screen even when he steps in close: the bottom 34 lines of the frame stay empty
    boot = 176 - 34 / o.get("sy", 1.0)
    fl = (boot - 100) / 76
    lk = lambda y: 100 + (y - 100) * fl
    for sd in (-1, 1):
        hip = (cx + sd * (ww - 4), 100 + cr)
        knee = (40 + sd * (ww - 2), lk(138))
        ankle = (40 + sd * (ww - 1), lk(162))
        f.add(Part(W, H, SKIN, lambda d, c, a=ankle, k=knee: capsule(d, k, a, lg - 1.5, c), r=lg - 1.5))
        f.add(Part(W, H, SKIN, lambda d, c, hp=hip, k=knee: capsule(d, hp, k, lg, c), r=lg))
        f.add(Part(W, H, TAPE, lambda d, c, a=ankle: d.rounded_rectangle([a[0] - lg + 1, a[1] - 3, a[0] + lg - 1, a[1] + 2], 2, fill=c), r=3))
        f.add(Part(W, H, TRUNKS, lambda d, c, a=ankle, sd=sd: d.rounded_rectangle(
            [a[0] - lg + 1 + min(0, sd * 3), a[1] + 2, a[0] + lg - 1 + max(0, sd * 3), lk(175)], 3, fill=c), r=4))
    # torso: lats, waist, then chest and abs on top
    f.add(Part(W, H, SKIN, lambda d, c: d.polygon([(cx - sw, sh - 2), (cx + sw, sh - 2), (cx + sw - 1, sh + 14),
                                                    (cx + ww, sh + 30), (cx + ww, 86 + cr), (cx - ww, 86 + cr),
                                                    (cx - ww, sh + 30), (cx - sw + 1, sh + 14)], fill=c), r=12))
    f.add(Part(W, H, SKIN, lambda d, c: d.polygon([(cx - hw + 3 + hx // 2, hcy + 4), (cx + hw - 3 + hx // 2, hcy + 4),
                                                    (cx + sw - 2, sh + 1), (cx - sw + 2, sh + 1)], fill=c), r=6))   # neck, traps
    pw = sw - 2
    bu = o.get('bust', 0)             # how much fuller her chest is than the standard build
    if o.get('female'):               # an athletic woman: a sports top in her trunks' colour, shaped to her
        for sd in (-1, 1):
            f.add(Part(W, H, SKIN, lambda d, c, sd=sd: d.ellipse(
                [min(cx + sd, cx + sd * (pw - 1 + bu)), sh + 2 - bu // 2, max(cx + sd, cx + sd * (pw - 1 + bu)), sh + 16 + bu], fill=c), r=6 + bu))
        for sd in (-1, 1):
            f.add(Part(W, H, TRUNKS, lambda d, c, sd=sd: d.ellipse(
                [min(cx, cx + sd * (pw + bu)), sh + 3 - bu // 2, max(cx, cx + sd * (pw + bu)), sh + 17 + bu], fill=c),
                r=6 + bu, shadow=False))
        f.add(Part(W, H, TRUNKS, lambda d, c: (capsule(d, (cx - pw + 3, sh + 6), (cx - sw + 5, sh - 1), 1.5, c),
                                               capsule(d, (cx + pw - 3, sh + 6), (cx + sw - 5, sh - 1), 1.5, c)),
                   r=2, shadow=False))
        f.dot([(cx, sh + 9 + i) for i in range(0, 4 + bu)], 7)
        f.add(Part(W, H, TAPE, lambda d, c: d.rectangle([cx - pw + 1, sh + 15 + bu, cx + pw - 1, sh + 17 + bu], fill=c), r=2, shadow=False))
    else:
        for sd in (-1, 1):
            f.add(Part(W, H, SKIN, lambda d, c, sd=sd: d.rounded_rectangle(
                [min(cx + sd, cx + sd * pw), sh + 1, max(cx + sd, cx + sd * pw), sh + 15], 5, fill=c), r=6))
    if o.get('female'):
        f.dot([(cx, sh + 21 + bu + i) for i in range(0, 18 - bu, 2)], 3)
        f.dot([(cx - 6, sh + 24 + i) for i in range(0, 12, 3)] + [(cx + 6, sh + 24 + i) for i in range(0, 12, 3)], 4)
        f.dot([(cx, sh + 40), (cx, sh + 41)], 2)
    for row in range(0 if o.get('female') else o['abs']):
        for sd in (-1, 1):
            y0 = sh + 19 + row * 8
            f.add(Part(W, H, SKIN, lambda d, c, sd=sd, y0=y0: d.rounded_rectangle(
                [min(cx + sd, cx + sd * 8), y0, max(cx + sd, cx + sd * 8), y0 + 6], 2, fill=c), r=3))
    # trunks: over the body, from the navel to mid-thigh, a little flared,
    # with a waistband on top - drawn over the belly so nothing shows above them
    tw = ww + 3
    f.add(Part(W, H, TRUNKS, lambda d, c: d.polygon([(cx - tw, 82 + cr), (cx + tw, 82 + cr), (cx + tw + 3, 117 + cr),
                                                      (cx + 2, 117 + cr), (cx, 112 + cr), (cx - 2, 117 + cr),
                                                      (cx - tw - 3, 117 + cr)], fill=c), r=9, shadow=False))
    f.add(Part(W, H, TAPE, lambda d, c: d.rounded_rectangle([cx - tw - 1, 80 + cr, cx + tw + 1, 86 + cr], 2, fill=c),
               r=3, shadow=False))
    if o['abs'] < 2:                  # a skinny kid: ribs instead of a six-pack
        for i in range(3):
            for sd in (-1, 1):
                y0 = sh + 18 + i * 5
                f.dot([(cx + sd * (4 + j), y0 + j // 3) for j in range(7)], 3)
    # head: skull and jaw, ears, brow ridge, nose
    if o.get('female'):               # an oval face, a pointed chin
        f.add(Part(W, H, SKIN, lambda d, c: (d.ellipse([hcx - hw, hcy - 14, hcx + hw, hcy + 8], fill=c),
                                             d.polygon([(hcx - hw + 1, hcy), (hcx + hw - 1, hcy), (hcx + 2, hcy + 13),
                                                        (hcx - 2, hcy + 13)], fill=c)), r=8))
    else:
        f.add(Part(W, H, SKIN, lambda d, c: (d.ellipse([hcx - hw, hcy - 14, hcx + hw, hcy + 9], fill=c),
                                             d.polygon([(hcx - hw, hcy - 1), (hcx + hw, hcy - 1), (hcx + hw - 2, hcy + 10),
                                                        (hcx + 4, hcy + 14), (hcx - 4, hcy + 14), (hcx - hw + 2, hcy + 10)], fill=c)), r=9))
        for sd in (-1, 1):
            f.add(Part(W, H, SKIN, lambda d, c, sd=sd: d.ellipse([hcx + sd * hw - 2, hcy - 4, hcx + sd * hw + 2, hcy + 3], fill=c), r=2))
        f.add(Part(W, H, SKIN, lambda d, c: capsule(d, (hcx - 8, hcy - 5), (hcx + 8, hcy - 5), 2.2, c), r=2.2))
    f.add(Part(W, H, SKIN, lambda d, c: d.polygon([(hcx - 1, hcy - 4), (hcx + 1, hcy - 4), (hcx + 3, hcy + 4),
                                                    (hcx - 3, hcy + 4)], fill=c), r=2))
    # hair on top
    if hair == 'mane':                # swept back, a widow's peak
        f.add(Part(W, H, HAIR, lambda d, c: (d.chord([hcx - 12, hcy - 18, hcx + 12, hcy - 2], 180, 360, fill=c),
                                             d.polygon([(hcx - 12, hcy - 10), (hcx - 6, hcy - 10), (hcx, hcy - 7),
                                                        (hcx + 6, hcy - 10), (hcx + 12, hcy - 10), (hcx + 12, hcy - 9),
                                                        (hcx - 12, hcy - 9)], fill=c)), r=5, texture=hair_tex))
    elif hair == 'crew':              # short and bristly
        f.add(Part(W, H, HAIR, lambda d, c: (d.chord([hcx - hw, hcy - 17, hcx + hw, hcy - 3], 180, 360, fill=c),
                                             d.rectangle([hcx - hw + 1, hcy - 11, hcx + hw - 1, hcy - 9], fill=c)),
                   r=3, texture=lambda x, y: -0.3 if (x + y) % 3 == 0 else 0.1))
    elif hair == 'slick':             # combed straight back, shiny
        f.add(Part(W, H, HAIR, lambda d, c: d.chord([hcx - hw - 1, hcy - 17, hcx + hw + 1, hcy - 1], 180, 360, fill=c),
                   r=6, gloss=True, texture=lambda x, y: -0.25 if (x - y) % 4 == 0 else 0.0))
    elif hair == 'hightop':           # a tall flat-top fade
        f.add(Part(W, H, HAIR, lambda d, c: (d.rounded_rectangle([hcx - hw + 1, max(1, hcy - 24), hcx + hw - 1, hcy - 8], 3, fill=c),
                                             d.chord([hcx - hw, hcy - 16, hcx + hw, hcy - 4], 180, 360, fill=c)),
                   r=5, texture=lambda x, y: -0.2 if (x * 3 + y) % 7 == 0 else 0.0))
    if o.get('female'):
        for sd in (-1, 1):
            f.add(Part(W, H, HAIR, lambda d, c, sd=sd: capsule(d, (hcx + sd * (hw - 1), hcy - 10), (hcx + sd * (hw + 1), hcy + 6),
                                                               2.5 if hair == 'mane' else 1.8, c), r=2, texture=hair_tex))
    if o.get('headband'):
        f.add(Part(W, H, TRUNKS, lambda d, c: d.rectangle([hcx - hw - 1, hcy - 10, hcx + hw + 1, hcy - 7], fill=c), r=2))
    for a in front:
        for pt in a:
            f.add(pt)
    # the face
    face = pose.get('face', 'mean')
    f.dot([(hcx + i, hcy - 3) for i in (-7, -6, -5, -4, 4, 5, 6, 7)], 2)        # eye sockets
    if face == 'hurt':
        for sd in (-1, 1):
            f.dot([(hcx + sd * 4, hcy - 2), (hcx + sd * 5, hcy - 3), (hcx + sd * 6, hcy - 2), (hcx + sd * 7, hcy - 3)], OUT)
            f.dot([(hcx + sd * 4, hcy - 6), (hcx + sd * 5, hcy - 6), (hcx + sd * 6, hcy - 7), (hcx + sd * 7, hcy - 7)], 13)
        f.dot([(hcx + i, hcy + 8) for i in range(-2, 3)] + [(hcx + i, hcy + 9) for i in range(-3, 4)] +
              [(hcx + i, hcy + 10) for i in range(-2, 3)], OUT)
        f.dot([(hcx - 1, hcy + 9), (hcx, hcy + 9)], 11)
    else:
        for sd in (-1, 1):
            f.dot([(hcx + sd * 4, hcy - 2), (hcx + sd * 5, hcy - 2), (hcx + sd * 6, hcy - 2)], 15)
            f.dot([(hcx + sd * 5, hcy - 2)], OUT if face != 'glint' else 12)
            if o.get('female'):
                f.dot([(hcx + sd * 4, hcy - 6), (hcx + sd * 5, hcy - 7), (hcx + sd * 6, hcy - 7)], 13)
            else:
                f.dot([(hcx + sd * 3, hcy - 5), (hcx + sd * 4, hcy - 6), (hcx + sd * 5, hcy - 6), (hcx + sd * 6, hcy - 7),
                       (hcx + sd * 7, hcy - 7)], 13)
        if o.get('female'):           # lashes
            f.dot([(hcx + sd * 7, hcy - 3) for sd in (-1, 1)] + [(hcx + sd * 8, hcy - 4) for sd in (-1, 1)], OUT)
        if o.get('female') and face != 'grin':   # red lips
            f.dot([(hcx + i, hcy + 8) for i in range(-3, 4)], 11)
            f.dot([(hcx + i, hcy + 9) for i in range(-2, 3)], 10)
            f.dot([(hcx - 1, hcy + 8)], 12)
        elif face == 'grin':
            f.dot([(hcx + i, hcy + 8) for i in range(-3, 4)], 15)
            f.dot([(hcx + i, hcy + 9) for i in range(-3, 4)] + [(hcx - 4, hcy + 7), (hcx + 4, hcy + 7)], OUT)
        elif o.get('smirk'):
            f.dot([(hcx + i, hcy + 8) for i in range(-3, 3)] + [(hcx + 3, hcy + 7), (hcx + 4, hcy + 6)], OUT)
            f.dot([(hcx + i, hcy + 9) for i in range(-2, 2)], 5)
        else:
            f.dot([(hcx + i, hcy + 8) for i in range(-3, 4)], OUT)
            f.dot([(hcx + i, hcy + 9) for i in range(-2, 3)], 5)
    if o.get('freckles'):
        f.dot([(hcx - 6, hcy + 2), (hcx - 4, hcy + 3), (hcx - 7, hcy + 4), (hcx + 5, hcy + 2), (hcx + 7, hcy + 3),
               (hcx + 4, hcy + 4)], 3)
    if o.get('scar'):
        f.dot([(hcx + 6, hcy - 9), (hcx + 7, hcy - 8), (hcx + 7, hcy - 7), (hcx + 8, hcy - 6)], 6)
    f.dot([(hcx - 2, hcy + 4), (hcx + 2, hcy + 4)] if not o.get('female') else [(hcx - 1, hcy + 4), (hcx + 1, hcy + 4)], OUT)   # nostrils
    if not o.get('female'):
        f.dot([(hcx + i, hcy + 13) for i in range(-3, 4)], 3)                 # under the chin
    return f.rows()


def brutus(pose):
    return boxer(OPPONENTS[2], pose)


OPP_POSES = {
    # guard up: gloves by the chin
    'guard': dict(arms=[((18, 40), (12, 64), (28, 42), (8, 7), True), ((62, 40), (68, 64), (52, 42), (8, 7), True)]),
    # guard down: gloves at the belly
    'low': dict(arms=[((18, 40), (10, 64), (27, 77), (8, 7), True), ((62, 40), (70, 64), (53, 77), (8, 7), True)], face='grin'),
    # tell for a hook from his right (screen left): arm cocked back, eyes glint
    'tellhook': dict(lean=4, head=(3, 1), face='glint',
                     arms=[((20, 40), (6, 52), (9, 30), (9, 8), False), ((64, 40), (70, 62), (54, 44), (8, 7), True)]),
    # the hook: glove swings across, big, at the camera
    'hook': dict(lean=-6, head=(-5, 2),
                 arms=[((14, 40), (24, 52), (46, 52), (14, 13), True), ((58, 40), (66, 64), (56, 74), (8, 7), True)]),
    # tell for the uppercut: crouched, right glove low by the hip
    'tellupper': dict(crouch=6, head=(0, 2), face='glint',
                      arms=[((18, 46), (10, 72), (20, 94), (9, 8), True), ((62, 46), (68, 66), (52, 50), (8, 7), True)]),
    # the uppercut: glove driving up the middle, big
    'upper': dict(crouch=-2, head=(0, -2),
                  arms=[((18, 36), (30, 62), (40, 40), (15, 14), True), ((62, 36), (68, 60), (54, 52), (8, 7), True)]),
    # quick jab: left glove straight out, big and central
    'jab': dict(head=(-2, 0), arms=[((18, 40), (12, 64), (28, 44), (8, 7), True), ((62, 40), (54, 56), (42, 52), (13, 12), True)]),
    # hit in the face: head snapped to the side, gloves flung
    'hitface': dict(lean=5, head=(7, -3), face='hurt',
                    arms=[((22, 40), (8, 58), (8, 72), (8, 7), True), ((66, 40), (75, 56), (73, 72), (8, 7), True)]),
    # hit in the body: doubled forward
    'hitbody': dict(crouch=8, head=(0, 6), face='hurt',
                    arms=[((18, 48), (14, 72), (30, 84), (8, 7), True), ((62, 48), (68, 72), (50, 84), (8, 7), True)]),
    # dizzy: arms hanging
    'dizzy': dict(lean=-3, head=(-4, 3), face='hurt',
                  arms=[((18, 40), (10, 66), (14, 92), (8, 7), True), ((62, 40), (70, 66), (66, 92), (8, 7), True)]),
    # out cold (drawn standing, laid flat for the canvas): arms splayed, limp
    'out': dict(head=(0, 0), face='hurt',
                arms=[((18, 40), (9, 58), (8, 76), (8, 7), True), ((62, 40), (71, 58), (72, 76), (8, 7), True)]),
    # showing off, or the winner: arms raised
    'cheer': dict(head=(0, -1), face='grin',
                  arms=[((18, 40), (7, 24), (10, 9), (8, 7), True), ((62, 40), (73, 24), (70, 9), (8, 7), True)]),
}
BRUTUS_POSES = OPP_POSES
# the order the game's frame tables use (tkotommy.asm FX_ constants)
OPP_FRAME_ORDER = ['guard', 'low', 'tellhook', 'tellhookL', 'hook', 'hookL', 'tellupper', 'upper', 'jab',
                   'hitface', 'hitbody', 'dizzy', 'cheer', 'down']


DOWN_W, DOWN_H = 144, 96       # full-size rotated fighting figure


def boxer_down(o):
    """Rotate the unscaled fighting figure onto the canvas."""
    rows = boxer(o, OPP_POSES['out'])
    rows = [list(r) for r in zip(*rows)][::-1]
    ys = [y for y, r in enumerate(rows) if any(r)]
    xs = [x for x in range(len(rows[0])) if any(r[x] for r in rows)]
    rows = [r[xs[0]:xs[-1]+1] for r in rows[ys[0]:ys[-1]+1]]
    h, w = len(rows), len(rows[0])
    assert h <= DOWN_H and w <= DOWN_W
    out = [[0]*DOWN_W for _ in range(DOWN_H)]
    ox, oy = (DOWN_W-w)//2, DOWN_H-h
    for y, row in enumerate(rows):
        out[oy+y][ox:ox+w] = row
    return out


def brutus_down():
    return boxer_down(OPPONENTS[2])


# ---- Tommy: the player's boxer, seen from behind: short brown hair, blue
#      trunks with a white waistband, gold gloves ----
TOMMY_SCALE = 0.6
TBASE_W, TBASE_H, TBASE_UP = 48, 185, 60   # drawing space: body 48 x 125, plus 60 above for long punches
TW, TH = 32, 112          # frames: head to boots, scaled down


T_RED = [7, 8, 9]
T_GLOVE = [7, 8, 9]     # the same reds, but its own list: the wireframe keeps only the gloves solid
T_WHITE = [10, 11, 12]
T_HAIR = [1, 13, 14]
TW_LINE, TW_INNER = 12, 11       # the wireframe's two greens (palette group 2)


def tommy(pose):
    """Tommy, small like the arcade heroes of his day, seen from behind. Drawn
    for a 48 x 125 body with 60 pixels of headroom for punches that reach far
    up, then scaled to TOMMY_SCALE"""
    W, H = TBASE_W, TBASE_H

    def Part(w, h, ramp, draw, **kw):
        return _Part(w, h, ramp, draw, oy=TBASE_UP, **kw)
    f = Figure(TW, TH, (TBASE_W, TBASE_H, TOMMY_SCALE, TOMMY_SCALE))
    cx = 24 + pose.get('lean', 0)
    cy = pose.get('crouch', 0)
    hx = pose.get('headx', 0)
    back, front = [], []

    def arm(s, el, gl, gs):
        gw, gh = gs
        return [Part(W, H, SKIN, lambda d, c: capsule(d, s, el, 5.5, c), r=5.5),
                Part(W, H, SKIN, lambda d, c: capsule(d, el, gl, 4.5, c), r=4.5),
                Part(W, H, SKIN, lambda d, c: d.ellipse([s[0] - 6, s[1] - 6, s[0] + 6, s[1] + 6], fill=c), r=6),
                Part(W, H, T_WHITE, lambda d, c: capsule(d, ((el[0] + gl[0] * 2) / 3, (el[1] + gl[1] * 2) / 3),
                                                          ((el[0] + gl[0] * 4) / 5, (el[1] + gl[1] * 4) / 5), 4.5, c), r=4),
                Part(W, H, T_GLOVE, lambda d, c: d.ellipse([gl[0] - gw, gl[1] - gh, gl[0] + gw, gl[1] + gh], fill=c), gloss=True)]

    for a in pose['arms']:
        (front if a[4] else back).append(arm(*a[:4]))
    for a in back:
        for pt in a:
            f.add(pt)
    for sd in (-1, 1):                                # legs: knees and feet planted
        hip, knee, ankle = (cx + sd * 7, 60 + cy), (24 + sd * 9, 92), (24 + sd * 9, 114)
        f.add(Part(W, H, SKIN, lambda d, c, k=knee, a=ankle: capsule(d, k, a, 4.5, c), r=4.5))
        f.add(Part(W, H, SKIN, lambda d, c, hp=hip, k=knee: capsule(d, hp, k, 6, c), r=6))
        f.add(Part(W, H, T_WHITE, lambda d, c, a=ankle: d.rounded_rectangle([a[0] - 5, a[1] - 2, a[0] + 5, 125], 3, fill=c), r=4))
    f.add(Part(W, H, T_WHITE, lambda d, c: d.rounded_rectangle([cx - 14, 50 + cy, cx + 14, 69 + cy], 4, fill=c), r=8))
    for sx0 in (-12, 9):                          # white stripes
        f.add(Part(W, H, T_RED, lambda d, c, sx0=sx0: d.rectangle([cx + sx0, 54 + cy, cx + sx0 + 3, 68 + cy], fill=c),
                   r=5, flatten=0.6))
    f.add(Part(W, H, T_WHITE, lambda d, c: d.rounded_rectangle([cx - 14, 49 + cy, cx + 14, 54 + cy], 2, fill=c), r=3))
    f.add(Part(W, H, T_RED, lambda d, c: d.rectangle([cx - 14, 51 + cy, cx + 14, 51 + cy], fill=c), r=1))
    # back: two halves meet at the spine; shoulder blades and traps on top
    for s in (-1, 1):
        f.add(Part(W, H, SKIN, lambda d, c, s=s: d.polygon([(cx, 20 + cy), (cx + s * 16, 20 + cy), (cx + s * 18, 26 + cy),
                                                             (cx + s * 12, 44 + cy), (cx + s * 11, 51 + cy), (cx, 51 + cy)],
                                                            fill=c), r=8))
    for s in (-1, 1):
        f.add(Part(W, H, SKIN, lambda d, c, s=s: d.ellipse([cx + s * 9 - 6, 24 + cy, cx + s * 9 + 6, 37 + cy], fill=c), r=5))
    f.add(Part(W, H, SKIN, lambda d, c: d.polygon([(cx - 5 + hx, 12 + cy), (cx + 5 + hx, 12 + cy), (cx + 14, 22 + cy),
                                                    (cx - 14, 22 + cy)], fill=c), r=5))
    for s in (-1, 1):
        f.add(Part(W, H, SKIN, lambda d, c, s=s: d.ellipse([cx + s * 9 + hx - 2, 7 + cy, cx + s * 9 + hx + 2, 14 + cy], fill=c), r=2))
    # feathered hair: full, over the ears, flicking out at the collar
    f.add(Part(W, H, T_HAIR, lambda d, c: (d.ellipse([cx - 11 + hx, 0 + cy, cx + 11 + hx, 19 + cy], fill=c),
                                           d.polygon([(cx - 11 + hx, 10 + cy), (cx + 11 + hx, 10 + cy), (cx + 10 + hx, 17 + cy),
                                                      (cx + 6 + hx, 18 + cy), (cx + hx, 17 + cy), (cx - 6 + hx, 18 + cy),
                                                      (cx - 10 + hx, 17 + cy)], fill=c)),
               r=7, texture=lambda x, y: -0.3 if (x * 2 - y) % 5 == 0 else (0.12 if (x * 2 - y) % 5 == 2 else 0.0)))
    for sd in (-1, 1):
        for yy in (116, 120):
            f.add(Part(W, H, T_HAIR, lambda d, c, sd=sd, yy=yy: d.rectangle([24+sd*9-3, yy, 24+sd*9+3, yy+1], fill=c), shadow=False))
    for a in front:
        for pt in a:
            f.add(pt)
    return f.rows()


TOMMY_POSES = {
    'idle': dict(arms=[((8, 24), (3, 37), (10, 22), (7, 6), True), ((40, 24), (45, 37), (38, 22), (7, 6), True)]),
    'leanL': dict(lean=-6, headx=-2, arms=[((2, 24), (0, 37), (6, 22), (7, 6), True), ((34, 24), (39, 37), (32, 20), (7, 6), True)]),
    'duck': dict(crouch=12, arms=[((8, 36), (3, 49), (12, 36), (7, 6), True), ((40, 36), (45, 49), (36, 36), (7, 6), True)]),
    # punches reach right up: to the face, a long straight arm over his head
    'punchLhigh': dict(lean=3, headx=1, arms=[((9, 24), (14, -10), (18, -46), (9, 8), True), ((40, 24), (45, 37), (38, 22), (7, 6), True)]),
    # to the body, up past his head
    'punchLbody': dict(lean=3, arms=[((9, 24), (14, 2), (18, -18), (9, 8), True), ((40, 24), (45, 37), (38, 22), (7, 6), True)]),
    'hit': dict(crouch=4, headx=0, arms=[((8, 28), (2, 41), (4, 51), (7, 6), True), ((40, 28), (46, 41), (44, 51), (7, 6), True)]),
}


def tommy_frames():
    f = {k: tommy(v) for k, v in TOMMY_POSES.items()}
    f['leanR'] = mirror(f['leanL'])
    f['punchRhigh'] = mirror(f['punchLhigh'])
    f['punchRbody'] = mirror(f['punchLbody'])
    return f


def opponent_frames(o):
    f = {k: boxer(o, v) for k, v in OPP_POSES.items()}
    f['tellhookL'] = mirror(f['tellhook'])
    f['hookL'] = mirror(f['hook'])
    f['down'] = boxer_down(o)
    return f


def brutus_frames():
    return opponent_frames(OPPONENTS[2])


# ---- effects: the punch impact burst (32 x 32), a dizzy star (16 x 16), and
#      the spark of a blocked punch (16 x 16) ----
def effects():
    import math
    out = {}
    img = blank(32, 32)
    d = ImageDraw.Draw(img)
    pts = []
    for i in range(16):
        a = i * math.pi / 8
        r = 15 if i % 2 == 0 else 7
        pts.append((16 + r * math.cos(a), 16 + r * math.sin(a)))
    d.polygon(pts, fill=5, outline=6)
    pts2 = [(16 + (p[0] - 16) * 0.6, 16 + (p[1] - 16) * 0.6) for p in pts]
    d.polygon(pts2, fill=4)
    d.ellipse([12, 12, 20, 20], fill=3)
    d.ellipse([14, 14, 18, 18], fill=2)
    out['pow'] = to_rows(img)
    img = blank(16, 16)
    d = ImageDraw.Draw(img)
    pts = []
    for i in range(10):
        a = -math.pi / 2 + i * math.pi / 5
        r = 7 if i % 2 == 0 else 3
        pts.append((8 + r * math.cos(a), 8 + r * math.sin(a)))
    d.polygon(pts, fill=3, outline=4)
    out['star'] = to_rows(img)
    img = blank(16, 16)
    d = ImageDraw.Draw(img)
    for a, b in (((8, 1), (8, 15)), ((1, 8), (15, 8)), ((3, 3), (13, 13)), ((13, 3), (3, 13))):
        d.line([a, b], fill=7)
    d.ellipse([5, 5, 11, 11], fill=8)
    d.ellipse([7, 7, 9, 9], fill=2)
    out['block'] = to_rows(img)
    return out


# ---- the arena and the crowd ----
CROWD_TOP, CROWD_BOTTOM = 32, 104        # the band the front of the crowd fills


# spectators' skin, two tones each, darkest to fairest
CROWD_SKINS = [[5, 2], [2, 3], [3, 4], [4, 13]]


def _fan(shirt, hair, pose, skin, w=26, h=44):
    """one spectator in the front rows: head, shoulders and arms (back view of the ring, so facing us)"""
    f = Figure(w, h)
    cx, hy = w // 2, 14 + pose.get('dy', 0)
    arms = pose.get('arms', 'down')
    def limb(a, b, r=2.6):
        f.add(Part(w, h, skin if arms != 'sleeve' else shirt, lambda d, c: capsule(d, a, b, r, c), r=r))
    up = {'up': ((-8, -6), (-10, -18)), 'pump': ((-8, -6), (-9, -19)), 'clap': ((-6, 6), (-1, 4)),
          'apart': ((-8, 7), (-5, 3)), 'down': None, 'wave': ((-9, -4), (-13, -15))}
    ra = {'up': ((8, -6), (10, -18)), 'pump': None, 'clap': ((6, 6), (1, 4)), 'apart': ((8, 7), (5, 3)),
          'down': None, 'wave': ((9, -2), (12, -11))}
    sh = hy + 9
    f.add(Part(w, h, shirt, lambda d, c: d.rounded_rectangle([cx - 10, sh, cx + 10, h + 6], 6, fill=c), r=7))
    f.add(Part(w, h, skin, lambda d, c: d.rectangle([cx - 2, hy + 4, cx + 2, sh + 1], fill=c), r=2))
    f.add(Part(w, h, skin, lambda d, c: d.ellipse([cx - 5, hy - 6, cx + 5, hy + 6], fill=c), r=5))
    f.add(Part(w, h, hair, lambda d, c: d.chord([cx - 6, hy - 7, cx + 6, hy + 3], 180, 360, fill=c), r=3))
    for side, tab in ((-1, up), (1, ra)):
        a = tab[arms] if arms in tab else None
        if a:
            el = (cx + a[0][0], sh + a[0][1])
            hd = (cx + a[1][0], sh + a[1][1])
            limb((cx + side * 8, sh + 3), el, 3)
            limb(el, hd, 2.5)
            f.add(Part(w, h, skin, lambda d, c, hd=hd: d.ellipse([hd[0] - 2, hd[1] - 2, hd[0] + 2, hd[1] + 2], fill=c), r=2))
    # eyes and mouth
    f.dot([(cx - 2, hy), (cx + 2, hy)], 1)
    if pose.get('shout'):
        f.dot([(cx - 1, hy + 3), (cx, hy + 3), (cx + 1, hy + 3), (cx, hy + 4)], 1)
    else:
        f.dot([(cx - 1, hy + 3), (cx, hy + 3), (cx + 1, hy + 3)], 1)
    return f.rows()


def crowd_frames(full=False):
    """the front of the crowd, 4 frames (224 x 256, transparent outside the band):
    0-1 watching (heads bob, a few claps), 2-3 on their feet cheering. full=True
    adds the rows behind, up to the top of the screen, for the screens that have
    no scoreboard there (bout cards, initials, the championship)"""
    import random
    shirts = [[7, 8], [9, 10], [11, 12], [14, 15], [7, 8], [9, 10]]
    hairs = [[1, 5], [5, 6], [1, 5], [14, 15]]
    rows = []
    rnd = random.Random(11)
    bands = ((44, 21), (60, 23))
    if full:
        rnd2 = random.Random(7)
        for row, (y0, step) in enumerate(((14, 19), (29, 20))):      # further back: drawn first, behind
            x = -6 + row * 9 + rnd2.randint(0, 4)
            while x < 224:
                rows.append(dict(x=x, y=y0, shirt=rnd2.choice(shirts), hair=rnd2.choice(hairs),
                                 mood=rnd2.random(), phase=rnd2.randint(0, 1), skin=rnd2.choice(CROWD_SKINS)))
                x += step + rnd2.randint(-2, 3)
    top = 0 if full else CROWD_TOP
    for row, (y0, step) in enumerate(bands):
        x = -10 + row * 11 + rnd.randint(0, 4)
        while x < 224:
            rows.append(dict(x=x, y=y0, shirt=rnd.choice(shirts), hair=rnd.choice(hairs),
                             mood=rnd.random(), phase=rnd.randint(0, 1), skin=rnd.choice(CROWD_SKINS)))
            x += step + rnd.randint(-2, 3)
    frames = []
    for k in range(4):
        img = [[0] * 224 for _ in range(256)]
        for p in rows:
            m, ph = p['mood'], (p['phase'] + k) & 1
            if k < 2:
                pose = dict(arms=('clap' if ph else 'apart') if m < 0.25 else 'down', dy=ph if m > 0.6 else 0)
            else:
                pose = dict(arms=('up' if m < 0.4 else 'pump' if m < 0.7 else 'wave') if ph or m < 0.5 else 'clap',
                            dy=-3 if ph else -1, shout=True)
            fan = _fan(p['shirt'], p['hair'], pose, p['skin'])
            for yy, r in enumerate(fan):
                for xx, v in enumerate(r):
                    X, Y = p['x'] + xx, p['y'] + yy - 14
                    if v and 0 <= X < 224 and top <= Y < CROWD_BOTTOM:
                        img[Y][X] = v
        # camera flashes in the cheering frames
        if k >= 2:
            fr = random.Random(100 + k)
            for _ in range(5):
                X, Y = fr.randint(8, 215), fr.randint(40, 70)
                for dx, dy in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1)):
                    img[Y + dy][X + dx] = 15
        frames.append(img)
    return frames


def shaded(pic):
    """a crowd frame with dark dithered bands where text screens put their
    words (bout cards, initials, the championship): the top rows, the middle
    and the bottom, fading in and out at their edges"""
    out = [r[:] for r in pic]
    for y0, y1 in ((28, 86), (98, 142), (202, 242)):
        for y in range(y0, y1):
            edge = min(y - y0, y1 - 1 - y)
            lvl = 1 if edge < 3 else 2 if edge < 6 else 3        # quarters of a 2x2 pattern
            for x in range(len(out[y])):
                if BAYER[y & 1][x & 1] < lvl:
                    out[y][x] = 1
    return out


# ---- the title logo: "T.K.O. TOMMY" over a "CHAMPIONSHIP BOUT!" ribbon, drawn
#      on the crowd's tile layer (palette 32-47), two frames for the sparkle ----
# 1 black, 2 navy shadow, 3-5 reds, 6-7 orange and amber, 8-9 yellows, 10 white,
# 11-12 ribbon, 13-14 starburst, 15 steel blue
LOGO_PAL = [(0, 0, 0), (0, 0, 0), (1, 1, 4), (6, 0, 0), (11, 1, 1), (15, 3, 1), (15, 7, 0), (15, 10, 1),
            (15, 13, 3), (15, 15, 9), (15, 15, 15), (14, 11, 1), (9, 5, 0), (15, 14, 6), (15, 9, 2), (6, 8, 14)]

_BIG = {  # athletic block letters on a 7 x 9 grid
    'T': ['#######', '#######', '..###..', '..###..', '..###..', '..###..', '..###..', '..###..', '..###..'],
    'K': ['###..##', '###.###', '######.', '#####..', '####...', '#####..', '######.', '###.###', '###..##'],
    'O': ['.#####.', '###.###', '##...##', '##...##', '##...##', '##...##', '##...##', '###.###', '.#####.'],
    'M': ['##...##', '###.###', '#######', '##.#.##', '##...##', '##...##', '##...##', '##...##', '##...##'],
    'Y': ['##...##', '##...##', '###.###', '.#####.', '..###..', '..###..', '..###..', '..###..', '..###..'],
    '.': ['...', '...', '...', '...', '...', '...', '...', '###', '###'],
}


def _word(text, cell, gap):
    """the mask of a word in block letters: a list of rows of 0/1"""
    cols = []
    for i, ch in enumerate(text):
        g = _BIG[ch]
        for gx in range(len(g[0])):
            col = []
            for gy in range(9):
                col += [1 if g[gy][gx] == '#' else 0] * cell
            cols += [col] * cell
        if i < len(text) - 1:
            cols += [[0] * (9 * cell)] * gap
    return [[cols[x][y] for x in range(len(cols))] for y in range(9 * cell)]


def logo_frames():
    import math
    W, H = 224, 256
    frames = []
    for k in range(2):
        img = Image.new('P', (W, H), 0)
        p = img.load()
        d = ImageDraw.Draw(img)
        # the top of the screen (the scoreboard's strip in a bout): the arena's
        # dark roof, spotlight beams fanning down, a few glints
        for y in range(0, 34):
            for x in range(W):
                lvl = 3 if y < 26 else 2 if y < 30 else 1       # fades into the crowd below
                if BAYER[y & 1][x & 1] < lvl:
                    p[x, y] = 2
                else:
                    p[x, y] = 1 if y < 26 else 0
        for bx, slope in ((30, 1.6), (112, 0.0), (194, -1.6)):
            for y in range(0, 34):
                half = 3 + y // 5
                cxl = bx + slope * y
                for x in range(int(cxl - half), int(cxl + half) + 1):
                    if 0 <= x < W and (BAYER[y & 1][x & 1] < (2 if abs(x - cxl) < half / 2 else 1)):
                        p[x, y] = 15
            d.ellipse([bx - 4, -2, bx + 4, 3], fill=9)
        for gx, gy in ((70, 6), (150, 12), (100, 3), (180, 8)) if k == 0 else ((60, 10), (130, 5), (170, 14), (88, 9)):
            p[gx, gy] = 10
        # starburst behind the T
        cxb, cyb = 40, 52
        pts = []
        for i in range(24):
            a = i * math.pi / 12 + k * 0.13
            r = 34 if i % 2 == 0 else 15
            pts.append((cxb + r * math.cos(a), cyb + r * math.sin(a) * 0.8))
        d.polygon(pts, fill=14)
        d.polygon([(cxb + (x - cxb) * 0.6, cyb + (y - cyb) * 0.6) for x, y in pts], fill=13)

        def stamp(mask, ox, oy, shear, grad):
            h, w = len(mask), len(mask[0])
            m = {}
            for y in range(h):
                for x in range(w):
                    if mask[y][x]:
                        m[(ox + x + int((h - y) * shear), oy + y)] = y / (h - 1)
            def ring(src, rad):
                out = set()
                for (x, y) in src:
                    for dx in range(-rad, rad + 1):
                        for dy in range(-rad, rad + 1):
                            if abs(dx) + abs(dy) <= rad and (x + dx, y + dy) not in src:
                                out.add((x + dx, y + dy))
                return out
            core = set(m)
            dark = ring(core, 1)
            gold = ring(core | dark, 1)
            black = ring(core | dark | gold, 1)
            shadow = {(x + 3, y + 3) for (x, y) in core | dark | gold | black}
            for (x, y) in shadow:
                if 0 <= x < W and 0 <= y < H and p[x, y] in (0, 13, 14):
                    p[x, y] = 2
            for col, pts_ in ((1, black), (8, gold), (3, dark)):
                for (x, y) in pts_:
                    if 0 <= x < W and 0 <= y < H:
                        p[x, y] = col
            for (x, y), t in m.items():
                if not (0 <= x < W and 0 <= y < H):
                    continue
                v = t + (BAYER[y & 1][x & 1] - 1.5) * 0.06
                # top: yellow into orange, a white sheen line, then reds down to dark
                c = grad[min(len(grad) - 1, int(v * len(grad)))]
                if (x, y - 1) not in m and t < 0.35:
                    c = 10 if grad is BIG_GRAD else 9
                p[x, y] = c

        # the lower half dims toward the bottom, a dithered shade, so the
        # instructions sit on a calm background
        for y in range(136, H):
            for x in range(W):
                lvl = min(3, (y - 136) // 6)            # 0..3 quarters of a 2x2 pattern
                if lvl and BAYER[y & 1][x & 1] < lvl:
                    p[x, y] = 2
        tko = _word('T.K.O.', 4, 3)
        tommy = _word('TOMMY', 5, 3)
        stamp(tko, (W - len(tko[0])) // 2 - 6, 26, 0.22, BIG_GRAD)
        stamp(tommy, (W - len(tommy[0])) // 2 - 8, 68, 0.22, BIG_GRAD)
        # the ribbon, slanted ends
        y0, y1 = 120, 133
        d.polygon([(30, y0), (198, y0 - 4), (192, y1 - 4), (24, y1)], fill=11)
        d.line([(30, y0), (198, y0 - 4)], fill=9)
        d.line([(24, y1), (192, y1 - 4)], fill=12)
        d.polygon([(24, y1), (30, y0), (18, y0 + 3), (12, y1 + 3)], fill=12)
        d.polygon([(198, y0 - 4), (192, y1 - 4), (204, y1 - 1), (210, y0 - 1)], fill=12)
        # CHAMPIONSHIP BOUT! in the game's font, dark red, leaning with the ribbon
        from font import FONT
        text = 'CHAMPIONSHIP BOUT!'
        x = 112 - (len(text) * 9) // 2 + 2
        for i, ch in enumerate(text):
            if ch == ' ':
                continue
            g = FONT[ch]
            for gy, row in enumerate(g):
                for gx, v in enumerate(row):
                    if v == '#':
                        X = x + i * 9 + gx
                        Y = y0 + 3 + gy - (X - 24) * 4 // 174
                        p[X, Y] = 3
                        if p[X + 1, Y] == 11:
                            p[X + 1, Y] = 12
        # sparkles: four-point glints, in different places each frame
        for sx, sy in ((14, 22), (200, 30), (186, 106), (12, 106)) if k == 0 else ((206, 20), (24, 84), (196, 82), (60, 8)):
            for i in range(-4, 5):
                for X, Y, c in ((sx + i, sy, 10 if abs(i) < 2 else 9), (sx, sy + i, 10 if abs(i) < 2 else 9)):
                    if 0 <= X < W and 0 <= Y < H and abs(i) < 4:
                        p[X, Y] = c
        frames.append([[p[x, y] for x in range(W)] for y in range(H)])
    return frames


BIG_GRAD = [9, 8, 7, 6, 5, 5, 4, 4, 3]


def arena():
    """the static layer, 224 x 256: HUD strip, the far crowd in the dark, ropes, posts, canvas"""
    import random
    W, H = 224, 256
    img = Image.new('P', (W, H), 0)
    d = ImageDraw.Draw(img)
    rnd = random.Random(7)
    # far crowd: small dim heads and shoulders, a little lighter toward the ring
    for y, ramp in ((36, (1, 2)), (46, (1, 2, 3)), (56, (2, 3))):
        x = rnd.randint(-6, 0)
        while x < W + 8:
            w = rnd.randint(9, 12)
            d.rounded_rectangle([x, y + 7, x + w, y + 30], 4, fill=ramp[0])
            d.ellipse([x + w // 2 - 3, y, x + w // 2 + 3, y + 7], fill=ramp[-1])
            d.point([(x + w // 2 - 2, y + 1), (x + w // 2 - 1, y + 1)], fill=min(3, ramp[-1] + 1))
            x += w + rnd.randint(0, 2)
    # spotlights in the rafters
    for x in (30, 112, 194):
        d.ellipse([x - 4, 33, x + 4, 37], fill=15)
        d.point([(x - 6, 35), (x + 6, 35)], fill=3)
    # the dark barrier behind the ring
    d.rectangle([0, CROWD_BOTTOM, W, 134], fill=0)
    # ropes: red, white, blue, each lit on top
    for y, ramp in ((108, (4, 5, 6)), (117, (7, 7, 8)), (126, (9, 10, 10))):
        d.line([(0, y), (W, y)], fill=ramp[2])
        d.line([(0, y + 1), (W, y + 1)], fill=ramp[1])
        d.line([(0, y + 2), (W, y + 2)], fill=ramp[0])
        d.line([(0, y + 3), (W, y + 3)], fill=1)
    # corner posts with padded turnbuckles
    for x in (10, 206):
        d.rectangle([x, 98, x + 7, 136], fill=14)
        d.line([(x, 98), (x, 136)], fill=8)
        d.line([(x + 7, 98), (x + 7, 136)], fill=7)
        for y in (106, 115, 124):
            d.rounded_rectangle([x - 2, y, x + 9, y + 6], 2, fill=5)
            d.line([(x - 1, y + 1), (x + 7, y + 1)], fill=6)
        d.rectangle([x - 1, 95, x + 8, 98], fill=8)
    # canvas: apron edge, then lighter under the lights, with a dithered falloff
    d.rectangle([0, 134, W, 139], fill=11)
    d.line([(0, 134), (W, 134)], fill=12)
    p = img.load()
    for y in range(140, H):
        for x in range(W):
            # distance from the pool of light in the middle of the ring
            dx, dy = (x - 112) / 120.0, (y - 200) / 70.0
            v = 2.2 - (dx * dx + dy * dy) * 1.2 + (BAYER[y & 1][x & 1] - 1.5) * 0.3
            p[x, y] = 11 if v < 0.9 else 12 if v < 1.6 else 13
    # the ring's logo on the canvas: a ring of stars
    for i in range(9):
        x = 48 + i * 16
        d.point([(x, 166), (x - 1, 167), (x + 1, 167), (x, 168)], fill=8)
    # HUD strip
    d.rectangle([0, 0, W, 31], fill=0)
    d.line([(0, 31), (W, 31)], fill=3)
    return [[p[x, y] for x in range(W)] for y in range(H)]


def preview(path, bframe='guard', tframe='idle', scale=3, crowd=0):
    """the scene as the game shows it, for checking the art"""
    def rgb(c):
        return tuple(v * 17 for v in c)
    W, H = 224, 256
    out = Image.new('RGB', (W, H))
    po = out.load()
    for y, r in enumerate(arena()):
        for x, v in enumerate(r):
            po[x, y] = rgb(BG_PAL[v])
    for y, r in enumerate(crowd_frames()[crowd]):
        for x, v in enumerate(r):
            if v:
                po[x, y] = rgb(CROWD_PAL[v])
    bf, tf = brutus_frames(), tommy_frames()
    def stamp(rows, ox, oy, pal):
        for y, r in enumerate(rows):
            for x, v in enumerate(r):
                if v and 0 <= ox + x < W and 0 <= oy + y < H:
                    po[ox + x, oy + y] = rgb(pal[v])
    b = bf[bframe]
    stamp(b, 72 if bframe != 'down' else 40, 64 if bframe != 'down' else 134, SPR_PAL[0])
    stamp(tf[tframe], 88, 176, SPR_PAL[2])
    out.resize((W * scale, H * scale), Image.NEAREST).save(path)


if __name__ == '__main__':
    import sys
    preview(sys.argv[1] if len(sys.argv) > 1 else 'preview.png')
