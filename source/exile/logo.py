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

"""Exile title logo: rounded, slanted capsule-stroke letters (original design),
rendered to a 3-colour pixel image and cut into 8x8 tiles.
Colours: 1 = main fill, 2 = outline/shade, 3 = highlight."""
from PIL import Image, ImageDraw
NOTICE = '; Exile - an original arcade game for Scramble hardware\n; Copyright (C) 2026 TomServo\n;\n; This program is free software: you can redistribute it and/or modify\n; it under the terms of the GNU General Public License as published by\n; the Free Software Foundation, either version 3 of the License, or\n; (at your option) any later version.\n;\n; This program is distributed in the hope that it will be useful,\n; but WITHOUT ANY WARRANTY; without even the implied warranty of\n; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the\n; GNU General Public License for more details.\n;\n; You should have received a copy of the GNU General Public License\n; along with this program.  If not, see <https://www.gnu.org/licenses/>.\n'
import numpy as np

LX, LY = 2, 3              # top-left tile on screen
S = 8                      # supersampling
W, H = 184, 40             # logo in pixels (23 x 5 tiles)
SKEW = 0.22                # italic slant
SW = 7.4                   # stroke width (px)
TOP, BOT = 6, 33           # letter cap / base line (px)


def letters():
    """Strokes per letter as polylines in px, before slant. Returns list of (strokes, advance)."""
    t, b, m = TOP, BOT, (TOP + BOT) / 2
    w = 26
    E = [[(w, t), (4, t), (4, b), (w, b)], [(4, m), (w - 4, m)]]
    X = [[(3, t), (w - 1, b)], [(w - 1, t), (3, b)]]
    I = [[(4, t), (4, b)]]
    L = [[(4, t), (4, b), (w - 2, b)]]
    return [(E, w + 10), (X, w + 9), (I, 16), (L, w + 8), (E, w + 6)]


def render():
    big = Image.new('L', (W * S, H * S), 0)
    d = ImageDraw.Draw(big)
    x0 = 9
    r = SW * S / 2
    for strokes, adv in letters():
        for pl in strokes:
            pts = []
            for (x, y) in pl:
                xx = x0 + x + SKEW * (BOT - y)
                pts.append((xx * S, y * S))
            d.line(pts, fill=255, width=int(SW * S), joint='curve')
            for p in pts:
                d.ellipse([p[0] - r, p[1] - r, p[0] + r, p[1] + r], fill=255)
        x0 += adv
    cov = np.asarray(big.resize((W, H), Image.BOX), np.float32) / 255
    inside = cov > 0.42
    # outline: inside pixels next to outside, plus a soft 1px halo where coverage is partial
    pad = np.pad(inside, 1)
    edge = inside & ~(pad[:-2, 1:-1] & pad[2:, 1:-1] & pad[1:-1, :-2] & pad[1:-1, 2:])
    out = np.zeros((H, W), np.uint8)
    out[inside] = 1
    # highlight band in the upper part of each stroke: pixels whose 2-up neighbour is still inside
    ys = np.arange(H)[:, None]
    up2 = np.zeros_like(inside); up2[2:] = inside[:-2]
    dn2 = np.zeros_like(inside); dn2[:-2] = inside[2:]
    hl = inside & ~edge & ((ys < TOP + 7) | ((ys > (TOP + BOT) / 2 - 3) & (ys < (TOP + BOT) / 2 + 0)))
    out[hl] = 3
    # lower shade: bottom rows of each stroke
    out[inside & ~edge & ~dn2] = 2
    out[edge] = 2
    # centre on the screen: the image starts at tile column LX, the screen centre is x = 112
    cols = np.where(out.any(0))[0]
    shift = int(round((112 - LX * 8) - (cols[0] + cols[-1] + 1) / 2))
    out = np.roll(out, shift, axis=1)
    return out


def tiles(img):
    """Cut into 8x8 tiles, dedupe. Returns (unique tile list, map rows of indexes)."""
    uniq, idx = [], {}
    rows = []
    for ty in range(H // 8):
        row = []
        for tx in range(W // 8):
            t = img[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8]
            if not t.any():
                row.append(-1); continue
            k = t.tobytes()
            if k not in idx:
                idx[k] = len(uniq); uniq.append(t.copy())
            row.append(idx[k])
        rows.append(row)
    return uniq, rows


if __name__ == '__main__':
    img = render()
    u, m = tiles(img)
    print('unique tiles', len(u))
    pal = {0: (0, 0, 0), 1: (255, 222, 0), 2: (255, 110, 0), 3: (255, 255, 200)}
    rgb = np.zeros((H, W, 3), np.uint8)
    for k, c in pal.items(): rgb[img == k] = c
    Image.fromarray(rgb).resize((W * 4, H * 4), Image.NEAREST).save('/tmp/logo.png')


# character codes free for the logo (0x10 is the board's blank code, so it is skipped)
POOL = [c for c in range(0x01, 0x20) if c != 0x10] + list(range(0x73, 0x80)) + list(range(0xd8, 0x100))


def build():
    img = render()
    u, m = tiles(img)
    assert len(u) <= len(POOL), len(u)
    codes = POOL[:len(u)]
    rows = [[0 if i < 0 else codes[i] for i in r] for r in m]
    return u, codes, rows


def write_inc(path='logomap.inc'):
    u, codes, rows = build()
    with open(path, 'w') as f:
        f.write(NOTICE)
        f.write('; generated by logo.py - title logo tile map, %d x %d\n' % (len(rows[0]), len(rows)))
        f.write('logomap:\n')
        for r in rows:
            f.write('        defb ' + ','.join('0x%02x' % c for c in r) + '\n')
