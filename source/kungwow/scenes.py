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

"""The backdrops: six scenes of 224 x 256 pixels, each with its own 16 colours.
Colour 0 is the top of the sky; the fighters stand on the ground line GROUND."""
import random
from PIL import Image, ImageDraw

W, H = 224, 256
GROUND = 212
BAYER4 = ((0, 8, 2, 10), (12, 4, 14, 6), (3, 11, 1, 9), (15, 7, 13, 5))


def canvas():
    return Image.new('P', (W, H), 0)


def sky(im, y0, y1, ramp):
    """a vertical gradient between rows y0..y1 over the colour indices in ramp, with an ordered dither"""
    p = im.load()
    n = len(ramp)
    for y in range(y0, y1):
        t = (y - y0) / max(1, y1 - y0 - 1) * (n - 1)
        k = int(t)
        f = t - k
        for x in range(W):
            use = k + (1 if f * 16 > BAYER4[y & 3][x & 3] and k + 1 < n else 0)
            p[x, y] = ramp[use]


def ridge(im, base, amp, seed, col, shade=None, rough=3, step=6):
    """a mountain range: a jagged skyline from base +/- amp, filled down"""
    rnd = random.Random(seed)
    pts, x = [], -10
    y = base
    while x < W + 20:
        y = max(base - amp, min(base + amp // 2, y + rnd.randint(-amp // 2, amp // 2)))
        pts.append((x, y))
        x += rnd.randint(step, step * 3)
    poly = pts + [(W + 20, H), (-10, H)]
    d = ImageDraw.Draw(im)
    d.polygon(poly, fill=col)
    if shade is not None:
        for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
            if y1 > y0:                     # the lit side faces the sun: shade the other
                d.polygon([(x0, y0), (x1, y1), (x1, y1 + 14), (x0, y0 + 14)], fill=shade)


def dither_fill(im, box, a, b, density=8):
    p = im.load()
    x0, y0, x1, y1 = box
    for y in range(y0, y1):
        for x in range(x0, x1):
            p[x, y] = b if BAYER4[y & 3][x & 3] < density else a


def ground(im, top, pal_main, pal_dark, pal_light, tiles=True):
    d = ImageDraw.Draw(im)
    d.rectangle([0, top, W, H], fill=pal_main)
    if tiles:
        for y in range(top, H, 12):
            d.line([(0, y), (W, y)], fill=pal_dark)
        for row, y in enumerate(range(top, H, 12)):
            for x in range((row % 2) * 16, W, 32):
                d.line([(x, y), (x, y + 12)], fill=pal_dark)
        d.line([(0, top), (W, top)], fill=pal_light)


def pagoda(d, cx, base, tiers, w, roof, wall, trim):
    y = base
    for i in range(tiers):
        tw = w - i * 8
        d.rectangle([cx - tw // 2 + 3, y - 12, cx + tw // 2 - 3, y], fill=wall)
        d.rectangle([cx - 2, y - 10, cx + 2, y - 2], fill=trim)
        d.polygon([(cx - tw // 2 - 8, y - 10), (cx - tw // 2 + 2, y - 18), (cx + tw // 2 - 2, y - 18), (cx + tw // 2 + 8, y - 10)], fill=roof)
        y -= 18
    d.line([(cx, y), (cx, y - 12)], fill=trim)


# ---- the six scenes: each returns (image, palette of 16 RGB 4-bit triples) ----
def scene_temple():
    # dusk over the mountains, a temple on the ridge
    pal = [(2, 1, 6), (4, 2, 9), (8, 3, 11), (12, 5, 10), (15, 9, 9), (15, 12, 7), (15, 15, 10),
           (3, 2, 7), (5, 4, 9), (8, 6, 11), (6, 5, 5), (10, 8, 7), (14, 11, 9), (1, 1, 3), (11, 2, 2), (15, 8, 3)]
    im = canvas()
    sky(im, 0, 150, [0, 1, 2, 3, 4, 5])
    d = ImageDraw.Draw(im)
    d.ellipse([128, 76, 176, 124], fill=6)
    d.ellipse([134, 82, 170, 118], fill=5)
    ridge(im, 120, 22, 4, 9, 8, step=8)
    ridge(im, 140, 18, 9, 8, 7, step=7)
    pagoda(d, 52, 142, 4, 44, 14, 12, 15)
    ridge(im, 164, 10, 12, 7, 13, step=9)
    d.rectangle([0, 178, W, GROUND], fill=7)
    for x in range(6, W, 22):                         # a low stone wall
        d.rectangle([x, 176, x + 16, GROUND - 6], fill=10)
        d.line([(x, 176), (x + 16, 176)], fill=11)
    ground(im, GROUND, 10, 13, 11)
    return im, pal


def scene_bamboo():
    pal = [(5, 11, 9), (7, 13, 10), (10, 14, 11), (13, 15, 12), (2, 7, 3), (3, 9, 4), (5, 11, 5),
           (8, 13, 6), (1, 4, 2), (12, 11, 6), (8, 6, 3), (5, 3, 2), (3, 2, 1), (14, 14, 13), (10, 12, 8), (1, 2, 1)]
    im = canvas()
    sky(im, 0, 150, [0, 1, 2, 3])
    d = ImageDraw.Draw(im)
    rnd = random.Random(3)
    for layer, (cols, wd) in enumerate((([4, 5], 5), ([5, 6], 7), ([6, 7], 9))):
        for x in range(-4, W, 26 - layer * 6):
            xx = x + rnd.randint(-5, 5)
            d.rectangle([xx, 0, xx + wd, GROUND], fill=cols[0])
            d.rectangle([xx + 1, 0, xx + 2, GROUND], fill=cols[1])
            for y in range(rnd.randint(10, 30), GROUND, rnd.randint(26, 40)):
                d.rectangle([xx - 1, y, xx + wd + 1, y + 2], fill=8)
                d.polygon([(xx + wd, y), (xx + wd + 18, y - 7), (xx + wd + 14, y - 1)], fill=cols[1])
    dither_fill(im, (0, 0, W, 8), 4, 0, 6)
    d.rectangle([0, 190, W, GROUND], fill=8)
    ground(im, GROUND, 11, 12, 10, tiles=False)
    for x in range(0, W, 14):                         # a trodden dirt floor with stones
        d.rectangle([x + 3, GROUND + 14 + (x % 9) * 2, x + 8, GROUND + 17 + (x % 9) * 2], fill=14)
    return im, pal


def scene_dojo():
    pal = [(2, 1, 1), (5, 2, 1), (9, 3, 2), (13, 5, 3), (15, 8, 4), (15, 12, 8), (15, 14, 12),
           (6, 3, 1), (9, 5, 2), (12, 8, 4), (4, 4, 5), (8, 8, 9), (13, 12, 6), (15, 15, 15), (14, 2, 2), (1, 1, 1)]
    im = canvas()
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, W, 170], fill=1)
    for x in range(0, W, 56):                         # paper screens
        d.rectangle([x + 6, 28, x + 50, 168], fill=6)
        d.rectangle([x + 6, 28, x + 50, 168], outline=7)
        for gx in range(x + 6, x + 51, 11):
            d.line([(gx, 28), (gx, 168)], fill=7)
        for gy in range(28, 169, 28):
            d.line([(x + 6, gy), (x + 50, gy)], fill=7)
    d.rectangle([0, 0, W, 28], fill=2)
    for x in range(0, W, 12):
        d.rectangle([x, 26, x + 6, 32], fill=3)
    d.rectangle([0, 168, W, 176], fill=2)
    for x in (4, 108, 212):                           # red pillars
        d.rectangle([x - 8, 0, x + 8, GROUND], fill=14)
        d.rectangle([x - 8, 0, x - 5, GROUND], fill=2)
        d.rectangle([x + 5, 0, x + 8, GROUND], fill=2)
    for lx in (56, 160):                              # lanterns
        d.line([(lx, 28), (lx, 52)], fill=0)
        d.ellipse([lx - 11, 52, lx + 11, 82], fill=14)
        d.ellipse([lx - 6, 56, lx + 4, 76], fill=4)
        d.rectangle([lx - 8, 50, lx + 8, 53], fill=7)
    d.rectangle([0, 176, W, GROUND], fill=8)
    d.rectangle([0, GROUND, W, H], fill=9)
    for y in range(GROUND, H, 10):
        d.line([(0, y), (W, y)], fill=7)
    for x in range(0, W, 38):
        d.line([(x, GROUND), (x - 8, H)], fill=7)
    d.line([(0, GROUND), (W, GROUND)], fill=12)
    return im, pal


def scene_wall():
    pal = [(2, 3, 9), (4, 5, 11), (8, 7, 12), (12, 9, 11), (15, 12, 9), (15, 14, 6), (4, 4, 6),
           (6, 6, 8), (9, 9, 11), (12, 12, 13), (3, 3, 4), (13, 7, 2), (15, 13, 8), (1, 1, 3), (8, 3, 2), (15, 15, 14)]
    im = canvas()
    sky(im, 0, 140, [0, 1, 2, 3, 4, 5])
    d = ImageDraw.Draw(im)
    d.ellipse([20, 100, 60, 140], fill=5)
    ridge(im, 126, 20, 21, 6, 10, step=7)
    # the wall climbs a hill from left to right, with watch towers
    for k in range(0, 8):
        x0 = k * 30 - 4
        y0 = 152 - k * 4
        d.rectangle([x0, y0, x0 + 30, 186], fill=8)
        d.rectangle([x0, y0, x0 + 30, y0 + 3], fill=9)
        for mx in range(x0 + 2, x0 + 30, 9):
            d.rectangle([mx, y0 - 5, mx + 5, y0], fill=9)
            d.rectangle([mx + 3, y0 - 5, mx + 5, y0], fill=8)
    for tx in (30, 158):
        ty = 152 - (tx // 30) * 4
        d.rectangle([tx - 15, ty - 36, tx + 15, 186], fill=7)
        d.rectangle([tx - 17, ty - 40, tx + 17, ty - 34], fill=9)
        d.rectangle([tx - 7, ty - 26, tx + 7, ty - 8], fill=10)
        d.polygon([(tx - 22, ty - 40), (tx, ty - 58), (tx + 22, ty - 40)], fill=14)
        d.rectangle([tx - 3, ty - 24, tx + 3, ty - 12], fill=11)
    d.rectangle([0, 186, W, GROUND], fill=6)
    ground(im, GROUND, 7, 10, 9)
    return im, pal


def scene_falls():
    pal = [(7, 11, 14), (10, 13, 15), (13, 15, 15), (15, 15, 15), (5, 6, 7), (8, 9, 10), (11, 12, 12),
           (3, 4, 4), (2, 8, 4), (4, 11, 6), (3, 6, 10), (6, 9, 13), (10, 13, 15), (6, 4, 3), (9, 7, 5), (1, 2, 2)]
    im = canvas()
    sky(im, 0, 100, [0, 1, 2])
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 58, 180], fill=5)              # cliffs left and right
    d.rectangle([166, 0, W, 180], fill=5)
    rnd = random.Random(5)
    for _ in range(90):
        x = rnd.choice((rnd.randint(0, 58), rnd.randint(166, W)))
        y = rnd.randint(0, 178)
        d.line([(x, y), (x + rnd.randint(-8, 8), y + rnd.randint(4, 12))], fill=rnd.choice((4, 6, 7)))
    for x in (0, 40, 166, 200):
        d.rectangle([x, 70 + (x % 7) * 5, x + 20, 80 + (x % 7) * 5], fill=9)
    d.rectangle([84, 0, 140, 150], fill=11)           # the falls
    for x in range(88, 140, 7):
        d.line([(x, 0), (x + 1, 150)], fill=12)
        d.line([(x + 3, 0), (x + 3, 150)], fill=3)
    d.rectangle([60, 0, 84, 150], fill=4)
    d.rectangle([140, 0, 166, 150], fill=4)
    dither_fill(im, (60, 130, 166, 168), 11, 3, 6)    # spray at the foot
    d.ellipse([64, 142, 160, 190], fill=10)
    dither_fill(im, (64, 150, 160, 186), 10, 11, 5)
    d.rectangle([0, 180, W, GROUND], fill=5)
    ground(im, GROUND, 13, 7, 14, tiles=False)
    for x in range(0, W, 24):
        d.polygon([(x, GROUND + 12), (x + 8, GROUND + 4), (x + 18, GROUND + 14), (x + 6, GROUND + 18)], fill=14)
    return im, pal


def scene_lanterns():
    pal = [(0, 0, 3), (1, 1, 5), (2, 2, 7), (4, 3, 9), (14, 14, 12), (15, 15, 15), (3, 2, 4),
           (5, 4, 6), (8, 6, 7), (12, 3, 2), (15, 8, 3), (15, 13, 6), (2, 1, 2), (9, 2, 2), (6, 6, 9), (1, 1, 1)]
    im = canvas()
    sky(im, 0, 120, [0, 1, 2, 3])
    d = ImageDraw.Draw(im)
    rnd = random.Random(8)
    for _ in range(40):
        d.point((rnd.randint(0, W - 1), rnd.randint(0, 80)), fill=4)
    d.ellipse([150, 20, 190, 60], fill=4)
    d.ellipse([160, 24, 194, 58], fill=2)              # a bite out of it: a crescent
    # tiled roofs
    for ox, oy, ww in ((-10, 126, 120), (96, 112, 140)):
        d.polygon([(ox, oy + 30), (ox + 14, oy), (ox + ww - 14, oy), (ox + ww, oy + 30)], fill=9)
        for y in range(oy + 4, oy + 30, 6):
            d.line([(ox + 8, y), (ox + ww - 8, y)], fill=13)
        d.rectangle([ox + 10, oy + 30, ox + ww - 10, 186], fill=6)
        for wx in range(ox + 22, ox + ww - 22, 32):
            d.rectangle([wx, oy + 44, wx + 14, oy + 66], fill=11)
    # strings of lanterns
    for y0 in (34, 52):
        d.line([(0, y0), (W, y0 + 14)], fill=8)
        for x in range(8, W, 28):
            yy = y0 + int(x * 14 / W)
            d.ellipse([x - 7, yy, x + 7, yy + 18], fill=10)
            d.ellipse([x - 3, yy + 3, x + 3, yy + 13], fill=11)
    d.rectangle([0, 186, W, GROUND], fill=7)
    ground(im, GROUND, 14, 7, 8)
    return im, pal


SCENES = [scene_temple, scene_bamboo, scene_dojo, scene_wall, scene_falls, scene_lanterns]
SCENE_NAMES = ['MOUNTAIN TEMPLE', 'BAMBOO GROVE', 'THE DOJO', 'THE GREAT WALL', 'THUNDER FALLS', 'LANTERN COURT']


def preview(path, scale=2):
    out = Image.new('RGB', (W * 3 * scale // 2 + 10, H * 2 * scale // 2 + 10), (40, 40, 40))
    for k, fn in enumerate(SCENES):
        im, pal = fn()
        rgb = Image.new('RGB', im.size)
        px, pp = rgb.load(), im.load()
        for y in range(H):
            for x in range(W):
                c = pal[pp[x, y]]
                px[x, y] = (c[0] * 17, c[1] * 17, c[2] * 17)
        rgb = rgb.resize((W * scale // 2, H * scale // 2), Image.NEAREST)
        out.paste(rgb, ((k % 3) * (W * scale // 2 + 5), (k // 3) * (H * scale // 2 + 5)))
    out.save(path)


if __name__ == '__main__':
    preview('/tmp/scenes.png', 2)
