#!/usr/bin/env python3
"""Make vantage-snaps.txt: for each supported romset, the file names of its
in-game snap and title screen in libretro-thumbnails/MAME (Named_Snaps,
Named_Titles).  Those files are named after MAME's full game titles, so the
titles come from MAME game lists (libretro-database DATs, newest first),
falling back to the parent romset.

Usage: gen_snapnames.py vantage-games.txt snaps-tree.txt titles-tree.txt DAT... > vantage-snaps.txt
  *-tree.txt: `git ls-tree HEAD:Named_Snaps` / `HEAD:Named_Titles` of a
  blob-less clone of github.com/libretro-thumbnails/MAME."""
import re, sys

def descs_from(path, names):
    t = open(path, encoding='utf-8', errors='replace').read()
    def add(rs, d):
        d = d.replace('&amp;', '&').replace('&apos;', "'").replace('&quot;', '"')
        names.setdefault(rs, [])
        if d not in names[rs]: names[rs].append(d)
    for m in re.finditer(r'game \(\s*name "((?:[^"\\]|\\.)*)".*?rom \( name (\S+?)\.zip', t, re.S): add(m.group(2), m.group(1))
    for m in re.finditer(r'<(?:machine|game) name="([^"]+)"[^>]*>.*?<description>([^<]*)</description>', t, re.S): add(m.group(1), m.group(2))
    for m in re.finditer(r'game \(\s*name (\S+)\s+description "([^"]*)"', t): add(m.group(1), m.group(2))

def tree(path):
    out = set()
    for l in open(path, encoding='utf-8'):
        meta, fn = l.rstrip('\n').split('\t', 1)
        if fn.startswith('"'): fn = bytes(fn[1:-1], 'utf-8').decode('unicode_escape').encode('latin-1').decode('utf-8')
        if meta.split()[0] != '120000': out.add(fn)      # skip git symlinks
    return out

games, snaps, titles = sys.argv[1], tree(sys.argv[2]), tree(sys.argv[3])
names = {}
for d in sys.argv[4:]: descs_from(d, names)
fname = lambda d: re.sub(r'[&*/:`<>?\\|"]', '_', d) + '.png'   # libretro's file-name rule
def find(table, rs):
    for d in names.get(rs, []):
        if fname(d) in table: return fname(d)
    return ''
print('# VAntAGE: libretro-thumbnails/MAME file names per romset (made by gen_snapnames.py)')
print('# romset|Named_Snaps file|Named_Titles file')
for l in open(games, encoding='utf-8'):
    if not l.startswith('S|'): continue
    f = l.rstrip('\n').split('|'); rs, parent = f[1], f[3]
    s = find(snaps, rs) or (parent and find(snaps, parent)) or ''
    t = find(titles, rs) or (parent and find(titles, parent)) or ''
    if s or t: print('%s|%s|%s' % (rs, s, t))
