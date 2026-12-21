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

"""Side-view fighters for Kung Wow, drawn in code with the same shaded-parts
renderer as TKO Tommy.  Every fighter faces right in a 64 x 64 frame (the
feet on row 60); a pose is a handful of joint positions, so the hero and all
the opponents share one skeleton and differ in clothes, hair, build and the
weapon they carry.  Palette layout in every colour group:
  1 outline, 2-6 skin (dark to light), 7-9 clothes, 10-12 trim, 13-14 hair, 15 highlight."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'tkotommy'))
from PIL import Image, ImageDraw
from art import Part, Figure, capsule, hair_tex, to_rows, OUT

W = H = 64
SKIN = [2, 3, 4, 5, 6]
CLOTH = [7, 8, 9]
TRIM = [10, 11, 12]
HAIR = [1, 13, 14]
METAL = [10, 11, 12]


def rgb(*v):
    return tuple(v)


# skin tones: tan, fair, brown, pale-green (a ghost of a master), ruddy
SKINS = {
    'tan':   [(5, 2, 1), (8, 4, 2), (11, 6, 3), (13, 9, 5), (15, 12, 8)],
    'fair':  [(7, 3, 2), (10, 6, 4), (13, 8, 6), (15, 11, 8), (15, 14, 11)],
    'brown': [(3, 1, 0), (5, 3, 1), (8, 5, 2), (10, 7, 4), (13, 10, 6)],
    'ruddy': [(7, 2, 1), (10, 4, 3), (13, 7, 4), (15, 10, 7), (15, 13, 10)],
}


def group(skin, cloth, trim, hair):
    """16 colours for one fighter"""
    p = [(0, 0, 0), (1, 1, 1)] + SKINS[skin] + list(cloth) + list(trim) + list(hair) + [(15, 15, 14)]
    assert len(p) == 16, len(p)
    return p


# ---- poses: joint positions in the 64 x 64 frame, facing right.
# head, sh (shoulders), hip; arms (elbow, hand) back then front; legs (knee, foot) back then front
POSES = {
    'stand':  dict(head=(30, 14), sh=(29, 23), hip=(27, 37), ba=((24, 30), (28, 25)), fa=((34, 31), (39, 27)),
                   bl=((23, 48), (19, 58)), fl=((32, 48), (37, 58))),
    'walk1':  dict(head=(30, 14), sh=(29, 23), hip=(27, 37), ba=((24, 30), (28, 25)), fa=((34, 31), (39, 27)),
                   bl=((20, 47), (14, 56)), fl=((34, 46), (41, 57))),
    'walk2':  dict(head=(30, 14), sh=(29, 23), hip=(27, 37), ba=((24, 30), (28, 25)), fa=((34, 31), (39, 27)),
                   bl=((27, 49), (25, 58)), fl=((29, 49), (31, 58))),
    'jump':   dict(head=(29, 9), sh=(28, 18), hip=(27, 31), ba=((23, 24), (27, 19)), fa=((34, 24), (38, 19)),
                   bl=((21, 38), (17, 45)), fl=((33, 38), (36, 46))),
    'duck':   dict(head=(31, 31), sh=(29, 38), hip=(25, 49), ba=((24, 44), (28, 40)), fa=((34, 45), (39, 41)),
                   bl=((20, 54), (14, 59)), fl=((34, 52), (38, 59))),
    'punchH': dict(head=(30, 14), sh=(29, 23), hip=(27, 37), ba=((24, 30), (28, 25)), fa=((38, 20), (48, 15)),
                   bl=((23, 48), (19, 58)), fl=((32, 48), (37, 58))),
    'punchM': dict(head=(30, 14), sh=(29, 23), hip=(27, 37), ba=((24, 30), (28, 25)), fa=((39, 29), (50, 30)),
                   bl=((23, 48), (19, 58)), fl=((32, 48), (37, 58))),
    'punchL': dict(head=(32, 30), sh=(30, 37), hip=(25, 49), ba=((24, 44), (28, 41)), fa=((40, 45), (51, 52)),
                   bl=((20, 54), (14, 59)), fl=((34, 52), (38, 59))),
    'kickM':  dict(head=(27, 14), sh=(27, 23), hip=(26, 37), ba=((22, 30), (26, 26)), fa=((31, 29), (35, 25)),
                   bl=((26, 48), (24, 58)), fl=((38, 40), (51, 41))),
    'kickH':  dict(head=(24, 15), sh=(25, 24), hip=(25, 38), ba=((20, 31), (24, 26)), fa=((30, 29), (34, 26)),
                   bl=((25, 49), (24, 58)), fl=((37, 31), (50, 22))),
    'kickL':  dict(head=(27, 29), sh=(26, 37), hip=(24, 49), ba=((22, 43), (26, 40)), fa=((31, 43), (36, 41)),
                   bl=((20, 54), (14, 59)), fl=((38, 54), (53, 58))),
    'fly':    dict(head=(26, 10), sh=(26, 19), hip=(25, 31), ba=((21, 25), (25, 20)), fa=((31, 25), (35, 21)),
                   bl=((21, 39), (17, 44)), fl=((37, 33), (51, 36))),
    'hit':    dict(head=(23, 14), sh=(25, 23), hip=(27, 37), ba=((21, 29), (25, 24)), fa=((28, 31), (31, 27)),
                   bl=((24, 48), (21, 58)), fl=((32, 48), (35, 58))),
    'dizzy':  dict(head=(28, 16), sh=(28, 25), hip=(27, 38), ba=((22, 32), (24, 40)), fa=((34, 32), (35, 41)),
                   bl=((24, 49), (21, 58)), fl=((32, 49), (35, 58))),
    'win':    dict(head=(30, 14), sh=(29, 23), hip=(27, 37), ba=((22, 17), (20, 8)), fa=((36, 17), (38, 8)),
                   bl=((23, 48), (19, 58)), fl=((32, 48), (37, 58))),
}
# lying down: drawn on its own (a body along the ground)
DOWN = dict(head=(10, 54), sh=(18, 55), hip=(32, 56), ba=((22, 50), (26, 52)), fa=((24, 59), (30, 59)),
            bl=((42, 54), (52, 57)), fl=((44, 58), (56, 59)))


def lim(a, b, r):
    def draw(d, v, a=a, b=b, r=r):
        capsule(d, a, b, r, 1)
    return draw


def fighter(pose, st, weapon=None, wpose=None):
    """one frame as rows of palette indices; st is a style dict"""
    P = pose
    f = Figure(W, H)
    build = st.get('build', 1.0)
    rl, ra = 4.6 * build, 3.2 * build
    # back arm, back leg
    f.add(Part(W, H, SKIN, lim(P['ba'][0], P['ba'][1], ra), r=ra))
    f.add(Part(W, H, st.get('sleeve', CLOTH), lim(P['ba'][0], P['sh'], ra + 0.6), r=ra + 0.6) if st.get('sleeves', True) else
          Part(W, H, SKIN, lim(P['ba'][0], P['sh'], ra), r=ra))
    f.add(Part(W, H, CLOTH, lim(P['hip'], P['bl'][0], rl), r=rl))
    f.add(Part(W, H, st.get('shin', CLOTH), lim(P['bl'][0], P['bl'][1], rl - 0.8), r=rl - 0.8))
    f.add(Part(W, H, SKIN, lim(P['bl'][1], (P['bl'][1][0] + 3, P['bl'][1][1] + 1), 2.2), r=2.2))
    # torso: the robe
    tr = 7.0 * build
    f.add(Part(W, H, CLOTH, lim(P['hip'], P['sh'], tr), r=tr))
    if st.get('bare'):
        f.add(Part(W, H, SKIN, lim((P['hip'][0] + 1, P['hip'][1] - 6), (P['sh'][0] + 1, P['sh'][1] + 2), tr - 2), r=tr - 2))
    # head
    hx2, hy2 = P['head']
    f.add(Part(W, H, SKIN, lambda d, v: d.ellipse([hx2 - 5, hy2 - 6, hx2 + 5, hy2 + 5], fill=1), r=5.0))
    hs = st.get('hair', 'bun')
    if hs == 'bun':
        f.add(Part(W, H, HAIR, lambda d, v: d.ellipse([hx2 - 5, hy2 - 7, hx2 + 5, hy2 - 3], fill=1), r=2.2, texture=hair_tex))
        f.add(Part(W, H, HAIR, lambda d, v: d.ellipse([hx2 - 4, hy2 - 11, hx2 + 1, hy2 - 6], fill=1), r=2.5))
    elif hs == 'band':
        f.add(Part(W, H, HAIR, lambda d, v: d.ellipse([hx2 - 5, hy2 - 7, hx2 + 5, hy2 - 1], fill=1), r=3.0, texture=hair_tex))
        f.add(Part(W, H, TRIM, lambda d, v: d.rectangle([hx2 - 5, hy2 - 3, hx2 + 5, hy2 - 1], fill=1), r=1.2))
        f.add(Part(W, H, TRIM, lambda d, v: d.polygon([(hx2 - 5, hy2 - 3), (hx2 - 11, hy2 - 1), (hx2 - 9, hy2 + 2), (hx2 - 5, hy2 - 1)], fill=1), r=1.2))
    elif hs == 'bald':
        pass
    elif hs == 'long':
        f.add(Part(W, H, HAIR, lambda d, v: d.ellipse([hx2 - 6, hy2 - 7, hx2 + 5, hy2 + 1], fill=1), r=3.0, texture=hair_tex))
        f.add(Part(W, H, HAIR, lambda d, v: d.polygon([(hx2 - 6, hy2 - 3), (hx2 - 8, hy2 + 14), (hx2 - 2, hy2 + 14), (hx2 - 1, hy2 - 2)], fill=1), r=2.5, texture=hair_tex))
    elif hs == 'hat':
        f.add(Part(W, H, TRIM, lambda d, v: d.polygon([(hx2 - 11, hy2 - 3), (hx2, hy2 - 12), (hx2 + 11, hy2 - 3)], fill=1), r=3.0))
    # front leg, front arm
    f.add(Part(W, H, CLOTH, lim(P['hip'], P['fl'][0], rl), r=rl))
    f.add(Part(W, H, st.get('shin', CLOTH), lim(P['fl'][0], P['fl'][1], rl - 0.8), r=rl - 0.8))
    f.add(Part(W, H, SKIN, lim(P['fl'][1], (P['fl'][1][0] + 3, P['fl'][1][1] + 1), 2.2), r=2.2))
    hx, hy = P['hip']
    sx, sy = P['sh']
    bx, by = hx + (sx - hx) * 0.12, hy + (sy - hy) * 0.12
    f.add(Part(W, H, TRIM, lim((bx - 6, by + 0.6), (bx + 6, by - 0.6), 2.2), r=2.2))
    f.add(Part(W, H, SKIN, lim(P['fa'][0], P['fa'][1], ra), r=ra))
    f.add(Part(W, H, st.get('sleeve', CLOTH) if st.get('sleeves', True) else SKIN, lim(P['fa'][0], P['sh'], ra + 0.6), r=ra + 0.6))
    hxy = P['fa'][1]
    f.add(Part(W, H, SKIN, lambda d, v: d.ellipse([hxy[0] - 2.5, hxy[1] - 2.5, hxy[0] + 2.5, hxy[1] + 2.5], fill=1), r=2.5))
    if weapon:
        weapon(f, P)
    # a face: an eye and a brow
    f.dot([(hx2 + 3, hy2 - 1)], 1)
    f.dot([(hx2 + 2, hy2 - 3), (hx2 + 3, hy2 - 3), (hx2 + 4, hy2 - 3)], 1)
    return f.rows()


# ---- weapons (drawn in the front hand) ----
def staff(f, P):
    x, y = P['fa'][1]
    f.add(Part(W, H, METAL, lambda d, v: d.line([(x - 10, y + 4), (min(x + 14, 62), y - 4)], fill=1, width=3), r=1.5))


def axe(f, P):
    # a long-hafted battle axe: haft through the fist, a broad blade at the top
    x, y = P['fa'][1]
    def draw(d, v):
        d.line([(x - 6, y + 6), (min(x + 8, 62), y - 10)], fill=1, width=2)
        d.polygon([(min(x + 5, 60), y - 14), (min(x + 15, 62), y - 12), (min(x + 14, 62), y - 4), (min(x + 6, 60), y - 7)], fill=1)
    f.add(Part(W, H, METAL, draw, r=2.0))


def sword(f, P):
    x, y = P['fa'][1]
    f.add(Part(W, H, [15, 15, 15], lambda d, v: d.polygon([(x, y - 1), (min(x + 19, 62), y - 2), (min(x + 19, 62), y + 1), (x, y + 1)], fill=1), r=1.2))
    f.add(Part(W, H, TRIM, lambda d, v: d.rectangle([x - 1, y - 3, x + 1, y + 3], fill=1), r=1.2))


def fan(f, P):
    # a war fan held at the fist: ribs spreading from the hand
    x, y = P['fa'][1]
    def draw(d, v):
        d.pieslice([x - 8, y - 14, x + 12, y + 6], 290, 350, fill=1)
        d.line([(x, y), (x + 9, y - 8)], fill=1, width=1)
    f.add(Part(W, H, TRIM, draw, r=3.0))


def chain(f, P):
    x, y = P['fa'][1]
    f.add(Part(W, H, METAL, lambda d, v: (d.line([(x, y), (min(x + 10, 62), y + 5)], fill=1, width=2),
                                          d.ellipse([min(x + 9, 60) - 2, y + 3, min(x + 9, 60) + 3, y + 8], fill=1)), r=1.5))


def nunchaku(f, P):
    x, y = P['fa'][1]
    f.add(Part(W, H, METAL, lambda d, v: (d.line([(x, y), (x + 5, y - 6)], fill=1, width=3),
                                          d.line([(x + 5, y - 6), (min(x + 12, 62), y - 1)], fill=1, width=3)), r=1.5))


WEAPONS = {'none': None, 'staff': staff, 'axe': axe, 'sword': sword, 'fan': fan, 'chain': chain, 'nunchaku': nunchaku}

# pose names per game frame, in the order the Z80 uses (see kungwow.asm FR_ constants)
FRAME_ORDER = ['stand', 'walk1', 'walk2', 'jump', 'duck', 'punchH', 'punchM', 'punchL', 'kickM', 'kickH', 'kickL', 'fly',
               'hit', 'dizzy', 'down', 'win']


def all_frames(st, weapon='none'):
    w = WEAPONS[weapon]
    out = {}
    for name in FRAME_ORDER:
        if name == 'down':
            out[name] = fighter_down(st)
        else:
            use = w if name in ('punchH', 'punchM', 'punchL', 'stand', 'walk1', 'walk2') else None
            out[name] = fighter(POSES[name], st, use)
    return out


def fighter_down(st):
    return fighter(DOWN, st)


HERO = dict(skin='tan', hair='bun', build=1.0)


# ---- the cast: style, weapon, and the colours of each fighter's palette group ----
def pal(skin, cloth, trim, hair):
    return group(skin, cloth, trim, hair)


WHITE_GI = [(9, 9, 11), (13, 13, 15), (15, 15, 15)]
RED = [(7, 0, 1), (12, 1, 2), (15, 6, 5)]
CAST = [
    # name, style, weapon, palette
    ('Chosen Two', dict(skin='tan', hair='bun'), 'none', pal('tan', WHITE_GI, RED, [(3, 1, 0), (5, 3, 1)])),
    ('Limp Lo', dict(skin='brown', hair='bald', build=1.1, bare=True), 'staff', pal('brown', [(8, 5, 1), (11, 8, 3), (14, 11, 6)], [(3, 6, 1), (5, 9, 2), (8, 12, 4)], [(2, 1, 0), (4, 2, 1)])),
    ('Kow Toe',  dict(skin='tan', hair='band'), 'nunchaku', pal('tan', [(2, 2, 5), (4, 4, 9), (7, 7, 13)], [(13, 1, 1), (15, 4, 3), (15, 8, 6)], [(1, 1, 1), (3, 2, 2)])),
    ('Wee Wee',  dict(skin='fair', hair='long', build=0.9), 'none', pal('fair', [(10, 2, 8), (14, 5, 12), (15, 9, 15)], [(15, 12, 2), (15, 14, 6), (15, 15, 12)], [(1, 1, 1), (2, 1, 2)])),
    ('Wing Zho', dict(skin='tan', hair='hat'), 'sword', pal('tan', [(11, 6, 0), (14, 9, 2), (15, 12, 6)], [(12, 1, 1), (15, 4, 3), (15, 8, 6)], [(2, 1, 0), (3, 2, 1)])),
    ('Iron Klaw', dict(skin='ruddy', hair='bald', build=1.35, bare=True), 'axe', pal('ruddy', [(3, 3, 4), (6, 6, 8), (9, 9, 11)], [(9, 9, 10), (12, 12, 13), (15, 15, 15)], [(2, 1, 0), (4, 2, 1)])),
    ('Evil Debbie', dict(skin='fair', hair='bun', build=0.9), 'fan', pal('fair', [(11, 1, 3), (15, 3, 6), (15, 8, 10)], [(15, 13, 3), (15, 15, 8), (15, 15, 13)], [(1, 1, 1), (3, 1, 2)])),
]

# ---- the second half of the ladder: they reuse the first six colour groups (a ROM has only 8 sprite palettes) ----
EXTRA = [
    ('Big Bao',      dict(skin='ruddy', hair='bald', build=1.5, bare=True), 'none', 6),
    ('Shadow Shu',   dict(skin='tan', hair='band', build=0.95), 'none', 3),
    ('Gong Bong',    dict(skin='tan', hair='bald', build=1.0), 'none', 5),
    ('Fu Chew',  dict(skin='brown', hair='long', build=1.05, bare=True), 'chain', 2),
    ('Lin Lin',      dict(skin='fair', hair='long', build=0.9), 'sword', 4),
    ('Yoo Son Ofaa', dict(skin='fair', hair='band', build=1.15), 'staff', 7),
]
