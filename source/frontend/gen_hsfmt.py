#!/usr/bin/env python3
"""gen_hsfmt.py - where each game keeps its top score in hi/<game>.hi

The emulator saves raw memory (the areas listed in hiscore.dat) to
hi/<game>.hi.  The game menu shows the top score above the screenshot, so it
has to know where in that file the score is and how the game stores it.

Each entry below was checked in the emulator: a distinctive value (such as
123456) was written into the saved file, the game was started, and the score
it displayed was compared.  Games not listed don't save scores, or show none
that could be checked; the menu shows nothing for them.

  python3 gen_hsfmt.py ../../data/hiscore.dat > hsfmt.h

Spec: (encoding, multiplier, [(area, offset, length), ...], digit base)
  bcd    packed BCD, most significant byte first
  bcdle  packed BCD, least significant byte first
  dig    one digit per byte (byte - base), most significant first;
         other values before the first digit are blanks
  digle  the same, least significant first
  binle  binary, least significant byte first
The multiplier is for games that print fixed zeros after the stored value.
"""
import sys

def S(enc, mult, srcs, base=0):
    return (enc, mult, srcs, base)

pacman = S('bcdle', 1, [(0, 0, 3)])
galaxian = S('bcdle', 1, [(0, 0, 3)])
table3 = S('bcd', 1, [(0, 0, 3)])       # 3-byte BCD score first in the table
konami = S('bcdle', 1, [(1, 0, 3)])     # Scramble-board hiscore copy

SPECS = {
    '1942': S('dig', 1, [(2, 0, 8)]),
    '1943': S('dig', 1, [(0, 0, 8)]), '1943kai': S('dig', 1, [(0, 0, 8)]),
    'gunsmoke': S('dig', 10, [(1, 0, 8)]),
    '600': konami, 'turtles': konami, 'amidar': konami, 'amidaru': konami,
    'scobra': konami, 'scramble': konami, 'triplep': konami, 'hustler': konami,
    'anteater': table3, 'calipso': table3, 'tazmania': table3, 'armorcar': table3,
    'losttomb': table3, 'checkman': table3, 'jjack': table3, 'ladybug': table3,
    'mrdo': table3, 'yankeedo': table3, 'docastle': table3, 'mooncrst': table3,
    'warofbug': table3, 'ballbomb': table3,
    'superbon': S('bcd', 1, [(0, 0, 4)]),
    'exile': table3, 'tkotommy': table3,
    'atlantis': S('bcd', 100, [(0, 0, 3)]),
    'crush2': S('bcd', 10, [(1, 0, 3)]),
    'bombjack': S('bcdle', 1, [(9, 0, 4)]),
    'galaxian': galaxian, 'galapx': galaxian, 'galturbo': galaxian, 'redufo': galaxian,
    'superg': galaxian, 'swarm': galaxian, 'uniwars': galaxian, 'devilfsh': galaxian,
    'hotshock': galaxian,
    'zaxxon': S('bcdle', 1, [(1, 0, 3)]),
    'pooyan': S('bcdle', 1, [(1, 0, 3)]),
    'pisces': S('bcdle', 10, [(0, 0, 3)]),
    'invaders': S('bcdle', 1, [(0, 0, 2)]),
    'earthinv': S('bcdle', 100, [(0, 0, 2)]),
    'invadpt2': S('bcdle', 10, [(0, 0, 2)]),
    'lrescue': S('bcdle', 10, [(2, 0, 2)]),
    'frogger': S('bcdle', 10, [(1, 0, 2)]),
    'eyes': S('bcdle', 1, [(0, 3, 3)]), 'lizwiz': S('bcdle', 1, [(0, 3, 3)]),
    'mrtnt': S('bcdle', 1, [(0, 3, 3)]),
    'pacman': pacman, 'puckman': pacman, 'pacplus': pacman, 'mspacman': pacman,
    'mspacatk': pacman, 'hangly': pacman, 'piranha': pacman, 'pacmanbl': pacman,
    'pacheart': S('bcdle', 1, [(1, 0, 3)]),
    'jrpacman': S('bcdle', 1, [(2, 0, 3)]),
    'dkong': S('dig', 1, [(0, 7, 6)]), 'dkongjp': S('dig', 1, [(0, 7, 6)]),
    'dkongjr': S('dig', 1, [(0, 2, 6)]), 'dkjrjp': S('dig', 1, [(0, 2, 6)]),
    'galaga': S('digle', 1, [(1, 0, 6)]), 'galaga84': S('digle', 1, [(1, 0, 6)]),
    'galagads': S('digle', 1, [(1, 0, 6)]),
    'galxwars': S('dig', 1, [(0, 0, 6)]),
    'vanvan': S('dig', 1, [(0, 0, 6)]),
    'jumpbug': S('digle', 1, [(1, 0, 6)]),
    'zigzag': S('dig', 1, [(a, 0, 1) for a in range(1, 7)]),
    'phoenix': S('dig', 1, [(a, 0, 1) for a in range(1, 7)], 0x20),
    'pengo2u': S('binle', 10, [(1, 0, 2)]),
}
# r36: where the initials of the top entry are, in the same file.
# (file offset, number of characters, step between them, character set)
# Character sets: 'cap' 0x0a = A .. 0x23 = Z (digits 0-9 below); 'galaga' the same
# with 0x2a = '.'; 'dk' 0x11 = A .. 0x2a = Z, 0x2b '.', 0x2c '-' (digits 0-9 below);
# 'dkletters' the same letters, no digits; 'ascii'.
# Each was checked like the scores: test initials (XYZ, ABC) were written into the
# saved table and read back off the game's own high score screen.
N = lambda off, ln, enc, step=1: (off, ln, step, enc)
NAMES = {
    '1942': N(5, 8, 'cap'),
    '1943': N(8, 8, 'cap'), '1943kai': N(8, 8, 'cap'),
    'gunsmoke': N(11, 3, 'cap', 2),
    'galaga': N(30, 3, 'galaga'), 'galaga84': N(30, 3, 'galaga'), 'galagads': N(30, 3, 'galaga'),
    'bombjack': N(68, 3, 'ascii', 2),
    'dkong': N(13, 14, 'dk'), 'dkongjp': N(13, 14, 'dk'),
    'dkongjr': N(8, 14, 'dk'), 'dkjrjp': N(8, 14, 'dk'),
    'zaxxon': N(10, 3, 'dk'),
    'pooyan': N(60, 3, 'dkletters'),   # its 0x00 is a heart (the default name), not a digit
    'docastle': N(3, 3, 'ascii'), 'jjack': N(3, 3, 'ascii'),
    'eyes': N(0, 3, 'ascii'), 'mrtnt': N(0, 3, 'ascii'), 'lizwiz': N(0, 3, 'ascii'),
    'ladybug': N(27, 13, 'cap'),
    'losttomb': N(4, 3, 'ascii'), 'superbon': N(5, 3, 'ascii'), 'exile': N(3, 3, 'ascii'), 'tkotommy': N(3, 3, 'ascii'),
    'anteater': N(3, 3, 'ascii'), 'calipso': N(3, 3, 'ascii'), 'tazmania': N(3, 3, 'ascii'),
    'armorcar': N(3, 3, 'ascii'),
    'mrdo': N(3, 3, 'cap'), 'yankeedo': N(3, 3, 'cap'),
    'pengo2u': N(27, 3, 'ascii'),        # the table is kept lowest first: the 5th entry is the best
}
NENC = {'cap': 0, 'galaga': 1, 'dk': 2, 'ascii': 3, 'dkletters': 4}

# clones that use their parent's hiscore.dat entry (as the emulator does)
PARENT = {'mspacatk': 'mspacman', 'dkongjp': 'dkong', 'dkjrjp': 'dkongjr', 'pengo2u': 'pengo'}

ENC = {'bcd': 0, 'bcdle': 1, 'dig': 2, 'digle': 3, 'binle': 4}

def parse(path):
    """hiscore.dat -> {name: [(addr, len), ...]} (same rules as hiscore.c)"""
    ent, names, areas = {}, [], []
    def flush():
        for n in names: ent[n] = list(areas)
    for line in open(path):
        line = line.split(';')[0].strip()
        if not line:
            if names and areas: flush(); names.clear(); areas.clear()
            continue
        if line.startswith('@delay'): continue
        if line.startswith('@'):
            p = line[2:].split(',')
            areas.append((int(p[2], 16), int(p[3], 16)))
        elif line.endswith(':'):
            if areas: flush(); names.clear(); areas.clear()
            names.append(line[:-1])
    if names and areas: flush()
    return ent

def main():
    ent = parse(sys.argv[1] if len(sys.argv) > 1 else 'hiscore.dat')
    print('/* generated by gen_hsfmt.py from hiscore.dat - do not edit */')
    print('typedef struct { const char *name; unsigned char enc, base, nsrc; unsigned short mult; unsigned short src[6][2]; } HSFMT;')
    print('static const HSFMT hsfmt[] = {')
    for name in sorted(SPECS):
        enc, mult, srcs, base = SPECS[name]
        areas = ent[name] if name in ent else ent[PARENT[name]]
        starts, pos = [], 0
        for a, l in areas: starts.append(pos); pos += l
        out = []
        for ai, off, ln in srcs:
            assert off + ln <= areas[ai][1], (name, ai)
            out.append('{%d,%d}' % (starts[ai] + off, ln))
        print('   { "%s", %d, 0x%02x, %d, %d, { %s } },' % (name, ENC[enc], base, len(srcs), mult, ', '.join(out)))
    print('};')
    print('/* r36: initials of the top entry: file offset, characters, step, character set */')
    print('typedef struct { const char *name; unsigned short off; unsigned char len, step, enc; } HSNAME;')
    print('static const HSNAME hsname[] = {')
    for name in sorted(NAMES):
        off, ln, step, enc = NAMES[name]
        assert name in SPECS, name
        print('   { "%s", %d, %d, %d, %d },' % (name, off, ln, step, NENC[enc]))
    print('};')

if __name__ == '__main__':
    main()
