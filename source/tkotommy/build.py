#!/usr/bin/env python3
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

"""Build the TKO Tommy ROM set (1943 hardware) into tkotommy/ and
tkotommy.zip: code tt.01-03, sound tt.05, text tt.04, sprites tt.06-13,
crowd and title layer tt.14-22, background map tt.23 and tiles tt.24-25,
colour PROMs tt-*.p*.

Screen mapping on this board (checked on the emulator with a probe ROM):
  text      : screen cell (cx 0-27, cy 0-31) is d000 + (cx+2)*32 + (31-cy);
              glyphs are turned a quarter clockwise by the hardware
  sprites   : turned the same way; the top-left of a sprite on screen is
              x = Y register - 16, y = 239 - X register
  background: tiles are transposed; map row 7 is the top of the screen at
              scroll 0, a row is 8 tiles, tile k at screen x = 32k - 16
"""
import os, sys, zipfile, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gfx1943 import CHARS, SPRITES, BGTILES, FGTILES, split
import art
from font import FONT

HERE = os.path.dirname(os.path.abspath(__file__))


# ---- orientation: art is drawn upright; turn it the way the board expects ----
def ccw(img):
    """turn an upright square image a quarter anticlockwise (the hardware turns it back)"""
    n = len(img)
    return [[img[x][n - 1 - y] for x in range(n)] for y in range(n)]


def transpose(img):
    return [list(r) for r in zip(*img)]


# ---- text layer ----
CHARMAP = {}


def build_chars():
    order = '0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ'
    chars = {}

    def glyph(rows, colour=1, shadow=True):
        img = [[0] * 8 for _ in range(8)]
        for y, r in enumerate(rows):
            for x, v in enumerate(r):
                if v == '#':
                    img[y][x + 1] = colour
                    if shadow and y + 1 < 8 and x + 2 < 8 and img[y + 1][x + 2] == 0:
                        img[y + 1][x + 2] = 3
        # shadows may not cover the letter
        for y, r in enumerate(rows):
            for x, v in enumerate(r):
                if v == '#':
                    img[y][x + 1] = colour
        return img

    for n, ch in enumerate(order):
        chars[n] = glyph(FONT[ch])
        CHARMAP[ch] = n
    CHARMAP[' '] = 36                      # char 36 is never drawn by the board
    extra = {'!': 37, '-': 38, ':': 39, '.': 40, "'": 41, '/': 42, '(': 43, ')': 44, '+': 45}
    for ch, n in extra.items():
        chars[n] = glyph(FONT[ch])
        CHARMAP[ch] = n
    # health bars: 48 = full, 49..55 = 1..7 pixels, 56 = empty
    for k in range(9):
        img = [[0] * 8 for _ in range(8)]
        for y in range(1, 7):
            for x in range(8):
                img[y][x] = 1 if x < (8 if k == 0 else k) else 2
            if k == 8:
                img[y] = [2] * 8
        for x in range(8):
            img[0][x] = img[7][x] = 3
        chars[48 + (0 if k == 0 else (k if k < 8 else 8))] = img
    # star icon (57) and a solid block (58)
    star = ['...#....', '...#....', '#######.', '.#####..', '..###...', '.##.##..', '.#...#..', '........']
    chars[57] = [[1 if c == '#' else 0 for c in r] for r in star]
    chars[58] = [[1] * 8 for _ in range(8)]
    CHARMAP['*'] = 57
    # no black boxes: every letter is outlined in black instead, so text sits
    # straight on the picture (screens with text dim the picture behind it).
    # 47 is the space strings use; 128 up is the same set again (PRBASE)
    for n in list(range(36)) + list(extra.values()):
        g = chars[n]
        out = [[g[y][x] if g[y][x] == 1 else 0 for x in range(8)] for y in range(8)]
        for y in range(8):
            for x in range(8):
                if out[y][x] == 0 and any(0 <= x + dx < 8 and 0 <= y + dy < 8 and g[y + dy][x + dx] == 1
                                          for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1), (-1, -1))):
                    out[y][x] = 3
        chars[n] = chars[128 + n] = out
    chars[47] = chars[128 + 47] = [[0] * 8 for _ in range(8)]
    CHARMAP[' '] = 47
    return {n: ccw(img) for n, img in chars.items()}


# ---- sprites: frames cut into 16x16 pieces, identical pieces shared ----
def build_sprites():
    tiles = {}          # key -> code
    images = {}
    frames = {}

    def add_frame(name, rows, colour):
        h, w = len(rows), len(rows[0])
        ph, pw = (h + 15) // 16 * 16, (w + 15) // 16 * 16
        rows = [r + [0] * (pw - w) for r in rows] + [[0] * pw for _ in range(ph - h)]
        out = []
        for ty in range(0, ph, 16):
            for tx in range(0, pw, 16):
                t = tuple(tuple(rows[ty + y][tx:tx + 16]) for y in range(16))
                if not any(any(r) for r in t):
                    continue
                if t not in tiles:
                    tiles[t] = len(tiles) + 1          # code 0 means "no sprite"
                    images[tiles[t]] = ccw([list(r) for r in t])
                out.append((tx, ty, tiles[t], colour))
        frames[name] = out

    for k, o in enumerate(art.OPPONENTS):          # opponent k: frames Ok_<pose>
        for name, rows in art.opponent_frames(o).items():
            add_frame(f'O{k}_' + name, rows, o['group'])
    for name, rows in art.tommy_frames().items():
        add_frame('FT_' + name, rows, 2)
    for name, rows in art.effects().items():
        add_frame('FE_' + name, rows, 3)
    from roundgirl import frames as ring_frames, GROUPS
    for name, rows in ring_frames():
        add_frame(name, rows, GROUPS[int(name[2])])
    return images, frames


def frames_inc(frames, path):
    _frames_inc(frames, path)
    with open(path, 'a') as f:
        f.write('; per opponent: frame addresses in the order of the FX_ constants\n')
        for k in range(len(art.OPPONENTS)):
            f.write(f'OPF{k}:\n')
            for name in art.OPP_FRAME_ORDER:
                f.write(f'        dw O{k}_{name}\n')


def _frames_inc(frames, path):
    """frame tables for the Z80: count, then per piece dx, dy, code low, attr (colour | code high << 5)"""
    lines = ['; generated by build.py - sprite frames: count, then dx, dy, code, attr per piece']
    for name, pieces in frames.items():
        lines.append(f'{name}:')
        lines.append(f'        db {len(pieces)}')
        for dx, dy, code, colour in pieces:
            lines.append(f'        db {dx},{dy},{code & 0xff},{colour | ((code >> 8) << 5)}')
    open(path, 'w').write('\n'.join(lines) + '\n')


def text_inc(path):
    """the character set for the Z80's strings"""
    lines = ['; generated by build.py - character codes']
    for ch, n in sorted(CHARMAP.items(), key=lambda kv: kv[1]):
        name = {' ': 'SP', '!': 'EXCL', '-': 'DASH', ':': 'COLON', '.': 'DOT', "'": 'APOS', '/': 'SLASH', '*': 'STAR',
                '(': 'LPAR', ')': 'RPAR', '+': 'PLUS'}.get(ch, ch)
        lines.append(f'CH_{name}: equ {n}')
    open(path, 'w').write('\n'.join(lines) + '\n')


# ---- strings for the Z80, ending in ff ----
STRINGS = {
    'S_PRESS': 'PRESS START', 'S_INSERT': 'INSERT COIN', 'S_CREDIT': 'CREDIT', 'S_FREE': 'FREE PLAY',
    'S_HELP1': 'DODGE: LEFT/RIGHT', 'S_HELP2': 'DUCK: DOWN   PUNCH: B1/B2', 'S_HELP3': 'UP+PUNCH: THE FACE',
    'S_HELP4': 'HOLD COIN+B1: SUPER PUNCH', 'S_HELP5': 'OR ROLL THE BALL AND FIRE',
    'S_COPY': '(C) 2026 TOMSERVO GPL-3.0+',
    'S_TOMMY': 'TOMMY', 'S_BRUTUS': 'BRUTUS KANE', 'S_ROUND': 'ROUND', 'S_FIGHT': 'FIGHT!',
    'S_DOWN': 'DOWN!', 'S_KO': 'K.O.!', 'S_ENDRND': 'END OF ROUND', 'S_DECISION': 'DECISION',
    'S_TWINS': 'TOMMY WINS!', 'S_BWINS': 'BRUTUS WINS', 'S_BYKO': 'BY K.O.', 'S_BYTKO': 'BY T.K.O.',
    'S_POINTS': 'ON POINTS', 'S_GETUP': 'GET UP! TAP B1 B2', 'S_GAMEOVER': 'GAME OVER', 'S_DEMO': 'DEMO - PRESS START',
    'S_TLOSES': 'TOMMY IS BEATEN',
    'S_HI': 'HI', 'S_DEFENCE': 'TITLE DEFENCE', 'S_TOPTEN': 'TOP TEN CONTENDERS',
    'S_NEWHI': 'NEW HIGH SCORE!', 'S_ENTER': 'ENTER YOUR INITIALS',
    'S_ENTH1': 'UP/DOWN OR ROLL: LETTER', 'S_ENTH2': 'B1: NEXT    B2: BACK',
    'S_TOUGHER': "TOUGHER THAN THE LAST ONE",
    'S_FN0': 'SLAB',
    'S_FN1': 'DASH',
    'S_FN2': 'BUTCH',
    'S_FN3': 'BOLD',
    'S_FN4': 'SPLINT',
    'S_FN5': 'FLINT',
    'S_FN6': 'BOLT',
    'S_FN7': 'BUCK',
    'S_FN8': 'BLAST',
    'S_FN9': 'BUFF',
    'S_FN10': 'CRUD',
    'S_FN11': 'GRISTLE',
    'S_FN12': 'FRIDGE',
    'S_FN13': 'LUMP',
    'S_FN14': 'HUNK',
    'S_FN15': 'ROCK',
    'S_LN0': 'HAMMERJAW',
    'S_LN1': 'IRONCHOPS',
    'S_LN2': 'DEADLIFT',
    'S_LN3': 'THUNDER',
    'S_LN4': 'STONEFIST',
    'S_LN5': 'IRONSTAG',
    'S_LN6': 'MASSIVE',
    'S_LN7': 'QUICKSTEP',
    'S_LN8': 'JAWBREAKER',
    'S_LN9': 'WALLOP',
    'S_LN10': 'BONEMEAL',
    'S_LN11': 'HARDJAW',
    'S_LN12': 'MEATBRICK',
    'S_LN13': 'SLABHAMMER',
    'S_LN14': 'SKULLTHUMP',
    'S_LN15': 'RUSTROD',
    'S_NK0': 'THE HAMMER',
    'S_NK1': 'IRON FIST',
    'S_NK2': 'THE WRECKING BALL',
    'S_NK3': 'MAD DOG',
    'S_NK4': 'THE BULLDOZER',
    'S_NK5': 'KILLER BEE',
    'S_NK6': 'THE COBRA',
    'S_NK7': 'THUNDER',
    'S_NK8': 'THE PILEDRIVER',
    'S_NK9': 'STONEWALL',
    'S_NK10': 'THE GRIZZLY',
    'S_NK11': 'SLEDGEHAMMER',
    'S_NK12': 'LIGHTNING',
    'S_NK13': 'THE BUZZSAW',
    'S_NK14': 'TORNADO',
    'S_NK15': 'THE MOUNTAIN',
    'S_F0': 'WATCH FOR FAKE HOOKS',
    'S_F1': 'A JAB MEANS A HOOK NEXT',
    'S_F2': "BODY SHOTS CHIP AWAY ",
    'S_F3': 'HURT AND THE PACE PICKS UP',
    'S_F4': 'SHOWBOATS - PUNISH IT',
    'S_F5': 'SLIPS PUNCHES',
    'S_F6': 'THE HOOKS COME IN PAIRS',
    'S_F7': 'A BLOCK BRINGS A JAB BACK', 'S_BOUT': 'BOUT',
    'S_CHAMP1': 'CHAMPION!', 'S_CHAMP2': 'TOMMY IS THE NEW', 'S_CHAMP3': 'WORLD CHAMPION',
    'S_N0': 'BRICK SLABCHEST', 'S_K0': 'THE SCRAPYARD KID',
    'S_T0A': 'JAB JAB HOOK - THEN HE', 'S_T0B': 'SHOWS OFF: MAKE HIM PAY',
    'S_N1': 'BUCK ROCKGROIN', 'S_K1': 'THE SHARK',
    'S_T1A': 'HE HITS AND RUNS', 'S_T1B': 'WATCH FOR FAKE HOOKS',
    'S_N2': 'ANGUS BEEFKNUCKLE', 'S_K2': 'THE BRUISER',
    'S_T2A': 'HE KEEPS COMING FORWARD', 'S_T2B': 'HOOK HOOK THEN UPPERCUT',
    'S_N3': 'BIG MCLARGEHUGE', 'S_K3': 'THE CHAMPION',
    'S_T3A': 'HE WAITS FOR YOU TO MISS', 'S_T3B': 'BODY SHOTS CHIP AWAY ', 'S_SC': 'SC',
}


def strings_inc(path):
    lines = ['; generated by build.py - strings in character codes, ending in ff']
    for label, text in STRINGS.items():
        codes = [CHARMAP[c] for c in text] + [0xff]
        lines.append(f'{label}: db ' + ','.join(str(c) for c in codes))
    open(path, 'w').write('\n'.join(lines) + '\n')


# ---- background: the arena as 7 x 8 tiles (plus blanks at the edges) ----
def build_background():
    pic = art.arena()                               # 224 x 256
    wide = [[0] * 16 + r + [0] * 16 for r in pic]   # 256 wide: the layer shows x 16..239
    tiles = {(tuple(tuple([0] * 32) for _ in range(32))): 0}
    images = {0: [[0] * 32 for _ in range(32)]}
    mp = bytearray(0x8000)
    for ty in range(8):
        for tx in range(8):
            t = tuple(tuple(wide[ty * 32 + y][tx * 32:tx * 32 + 32]) for y in range(32))
            if t not in tiles:
                tiles[t] = len(tiles)
                images[tiles[t]] = transpose([list(r) for r in t])
            row = 7 - ty                             # map row 7 is the top of the screen
            mp[row * 16 + tx * 2] = tiles[t]
            mp[row * 16 + tx * 2 + 1] = 0
    # rows 8 and up repeat the top row, so a small scroll for a shake shows no gap
    for row in range(8, 12):
        mp[row * 16:row * 16 + 16] = mp[7 * 16:7 * 16 + 16]
    assert len(images) <= 128, len(images)
    return images, bytes(mp)


# ---- the front of the crowd: the second tile layer, one screen of map rows per frame ----
def build_crowd():
    tiles = {(tuple(tuple([0] * 32) for _ in range(32))): 0}
    images = {0: [[0] * 32 for _ in range(32)]}
    mp = bytearray(0x8000)
    # frames 0-3: the crowd (colour group 0); 4-5: the title logo (group 1); 6-7 the crowd, dimmed
    crowd = art.crowd_frames()
    full = art.crowd_frames(full=True)                  # with the rows behind, up to the top of the screen
    pics = ([(p, 0) for p in crowd] + [(p, 1) for p in art.logo_frames()] +
            [(art.shaded(full[0]), 0), (art.shaded(full[2]), 0)])        # 6-7: dimmed, for text screens
    for k, (pic, group) in enumerate(pics):
        wide = [[0] * 16 + r + [0] * 16 for r in pic]
        for ty in range(8):
            for tx in range(8):
                t = tuple(tuple(wide[ty * 32 + y][tx * 32:tx * 32 + 32]) for y in range(32))
                if t not in tiles:
                    tiles[t] = len(tiles)
                    images[tiles[t]] = transpose([list(r) for r in t])
                row = 8 * k + 7 - ty                 # frame k is map rows 8k to 8k+7
                mp[row * 16 + tx * 2] = tiles[t] & 0xff
                mp[row * 16 + tx * 2 + 1] = (tiles[t] >> 8) | (group << 2)
    assert len(images) <= 512, len(images)
    return images, bytes(mp)


# ---- colour PROMs ----
def build_proms():
    R, G, B = bytearray(256), bytearray(256), bytearray(256)
    for i, (r, g, b) in enumerate(art.BG_PAL):
        R[i], G[i], B[i] = r, g, b
    for i, (r, g, b) in enumerate(art.CROWD_PAL):        # the crowd layer: palette 16-31
        R[16 + i], G[16 + i], B[16 + i] = r, g, b
    for i, (r, g, b) in enumerate(art.LOGO_PAL):         # and the title logo: 32-47
        R[32 + i], G[32 + i], B[32 + i] = r, g, b
    for g, cols in art.CHR_PAL.items():                 # text: palette 64 + 16 + 3g + k
        for k, (r, gg, b) in enumerate(cols):
            i = 64 + 16 + 3 * g + k
            R[i], G[i], B[i] = r, gg, b
    for g, cols in art.SPR_PAL.items():                 # sprites: palette 128 + 16 * palette + pixel
        if cols is None:
            continue
        for k, (r, gg, b) in enumerate(cols):
            i = 128 + 16 * art.SPR_PALETTE_OF[g] + k
            R[i], G[i], B[i] = r, gg, b
    chr_lk = bytearray(256)
    for g in range(32):
        gg = g if g in art.CHR_PAL else 0
        chr_lk[g * 4] = 15                              # pixel 0 -> palette 79, see-through
        for k in range(3):
            chr_lk[g * 4 + 1 + k] = 16 + 3 * gg + k
    bgl = bytes(i & 15 for i in range(256))
    spl = bytes(i & 15 for i in range(256))
    sph = bytes(art.SPR_PALETTE_OF.get(i >> 4, 0) for i in range(256))
    return {'tt-red.p1': bytes(R), 'tt-grn.p2': bytes(G), 'tt-blu.p3': bytes(B), 'tt-chr.p4': bytes(chr_lk),
            'tt-fgl.p5': bytes(i & 15 for i in range(256)), 'tt-fgh.p6': bytes(1 + ((i >> 4) & 1) for i in range(256)), 'tt-bgl.p7': bgl, 'tt-bgh.p8': bytes(256),
            'tt-spl.p9': spl, 'tt-sph.p10': sph}


def assemble(src, out):
    r = subprocess.run(['z80asm', '-o', out, src], cwd=HERE, capture_output=True, text=True)
    if r.returncode or 'error' in r.stderr.lower():
        print(r.stderr)
        sys.exit(1)
    return open(os.path.join(HERE, out), 'rb').read()


def main():
    outdir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, 'tkotommy')
    os.makedirs(outdir, exist_ok=True)
    chars = build_chars()
    spr_images, frames = build_sprites()
    assert len(spr_images) < 2048, len(spr_images)
    frames_inc(frames, os.path.join(HERE, 'frames.inc'))
    text_inc(os.path.join(HERE, 'chars.inc'))
    strings_inc(os.path.join(HERE, 'strings.inc'))
    bg_images, bgmap = build_background()
    fg_images, fgmap = build_crowd()
    code = assemble('tkotommy.asm', 'main.bin')
    snd = assemble('sound.asm', 'snd.bin')
    assert len(code) <= 0x8000, len(code)
    assert len(snd) <= 0x8000, len(snd)
    files = {'tt.01': code.ljust(0x8000, b'\xff'), 'tt.02': b'\xff' * 0x10000, 'tt.03': b'\xff' * 0x10000,
             'tt.05': snd.ljust(0x8000, b'\xff'), 'tt.04': bytes(CHARS.encode(chars)),
             'tt.14': fgmap, 'tt.23': bgmap}
    for n, part in zip(range(6, 14), split(SPRITES.encode(spr_images), 0x8000)):
        files[f'tt.{n:02d}'] = part
    for n, part in zip(range(15, 23), split(FGTILES.encode(fg_images), 0x8000)):
        files[f'tt.{n}'] = part
    for n, part in zip((24, 25), split(BGTILES.encode(bg_images), 0x8000)):
        files[f'tt.{n}'] = part
    files.update(build_proms())
    for name, data in files.items():
        open(os.path.join(outdir, name), 'wb').write(data)
    zpath = outdir.rstrip('/') + '.zip'
    with zipfile.ZipFile(zpath, 'w', zipfile.ZIP_DEFLATED) as z:
        for name in sorted(files):
            z.writestr(name, files[name])
    print(f'built {zpath}: code {len(code)} bytes, sound {len(snd)} bytes, '
          f'{len(spr_images)} sprite pieces, {len(bg_images)} background tiles, {len(fg_images)} crowd tiles')


if __name__ == '__main__':
    main()
