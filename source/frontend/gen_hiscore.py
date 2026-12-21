#!/usr/bin/env python3
"""Make VAntAGE's hiscore.dat: the groups of MAME's plugins/hiscore/hiscore.dat
(github.com/mamedev/mame) that name any supported romset or its parent.
Usage: gen_hiscore.py vantage-games.txt mame-hiscore.dat > hiscore.dat"""
import sys
games = [l.rstrip('\n').split('|') for l in open(sys.argv[1], encoding='utf-8') if l.startswith('S|')]
want = set(g[1] for g in games) | set(g[3] for g in games if g[3])
lines = open(sys.argv[2], encoding='latin-1').read().splitlines()
print('; hiscore.dat for VAntAGE (Raspberry Pi port): the entries for its games, taken')
print('; unchanged from MAME\'s plugins/hiscore/hiscore.dat, maintained by Leezer and')
print('; contributors (based on the unofficial hiscore.dat from highscore.mameworld.info).')
print('; Format: name lines, then @:maincpu,program,<addr>,<len>,<first byte>,<last byte>')
print()
OVERRIDDEN = {'theend', 'earthinv', 'zigzag', 'tkotommy'}
group, names, entries = [], set(), False
def flush():
    if names & want and entries and not (names & OVERRIDDEN):
        print('\n'.join(group)); print()
for l in lines:
    s = l.strip()
    if not s or s.startswith(';'):
        continue
    if s.startswith('@'):
        group.append(s); entries = True
    else:
        if entries:
            flush(); group, names, entries = [], set(), False
        group.append(s)
        names.add(s.split(';')[0].strip().rstrip(':').split(',')[0])
flush()
# Overrides, checked on VAntAGE: games whose current MAME entry never matches
# here or that have none, with the entries of libretro's MAME 2003-Plus
# hiscore.dat (old format converted).  The End keeps MAME's 3.5 s delay,
# because its table is in RAM that is all zeros from the start.
print(';--- VAntAGE overrides (from MAME 2003-Plus hiscore.dat) ---')
print('theend:\ntheends:\n@:maincpu,program,43c0,0f,00,00\n@:maincpu,program,40a8,03,00,00\n@delay=3.5\n')
print('earthinv:\n@:maincpu,program,20f4,02,00,00\n')
print('zigzag:\n@:maincpu,program,4280,3,00,00\n@:maincpu,program,5242,1,10,10\n@:maincpu,program,5222,1,10,10\n@:maincpu,program,5202,1,10,10\n@:maincpu,program,51e2,1,10,10\n@:maincpu,program,51c2,1,00,00\n@:maincpu,program,51a2,1,00,00\n')

# Original game: 70-byte table, default 30,000 BCD.
print(';--- Original VAntAGE games ---')
print('tkotommy:\n@:maincpu,program,e100,46,03,01\n')
