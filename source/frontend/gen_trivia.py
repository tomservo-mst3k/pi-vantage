#!/usr/bin/env python3
"""gen_trivia.py - the short trivia line shown under each game's screenshot

r32: the menu shows one blurb per game, chosen at random each time the
game is selected: when it came out and who made it, an estimate of how
many machines were made or sold where a published figure exists, and a
fun fact or two for the best-known games.

Release year and manufacturer: MAME 2003-Plus game metadata
(https://github.com/libretro/mame2003-plus-libretro, metadata/mame2003-plus.xml).
Production estimates and facts: the sources listed in SOURCES below
(the README credits them too).  Estimates are only given where a source
publishes one; figures differ between sources, so ranges are given where
they disagree.  ASCII only, so the 8x8 fallback font can show them.

  python3 gen_trivia.py mame2003-plus.xml vantage-games.txt > trivia.h
"""
import re, sys
import xml.etree.ElementTree as ET

SOURCES = """\
Donkey Kong: 65,000 Japan + 67,000 US arcade units (Wikipedia, Donkey Kong (1981 video game));
  built from 2,000 unsold Radar Scope cabinets (EBSCO Research Starters).
Donkey Kong Junior: about 30,000 US (The Strong museum), 35,000 (Wikipedia, Golden age of arcade video games);
  Mario as the villain (The Strong museum).
Pac-Man: 400,000 cabinets, $1 billion in quarters by 1981 (Wikipedia, Golden age of arcade video games).
Ms. Pac-Man: over 115,000 (Wikipedia, Golden age), 125,000 by 1988 (Guinness, via vgsales wiki).
Galaxian: 40,000 US by 1981, 50,000 by 1982; second highest-grossing of 1980 in the US (Wikipedia, Galaxian).
Galaga: more popular than Galaxian (Wikipedia, 1981 in video games).
Space Invaders: over 360,000 cabinets, $2 billion by 1982 (Wikipedia, Golden age of arcade video games).
Frogger: 97,000 worldwide (vgsales wiki, Arcade); $135 million US cabinet sales, Sega/Gremlin's most
  successful release, found by a market researcher reviewing licensing videos (Wikipedia, Frogger).
Mr. Do!: 30,000 US units, first conversion-kit arcade game (Wikipedia, Mr. Do!).
Scramble: 15,136 US cabinets in five months, Konami's first major worldwide hit (Wikipedia, Scramble).
Super Cobra: 12,337 US cabinets in four months, Stern's third best seller (Wikipedia, Super Cobra).
Zaxxon: top of the US RePlay chart, June 1982 (Wikipedia, Zaxxon); isometric view (Museum of the Game).
Phoenix: Amstar of Phoenix, Arizona (Wikipedia, Phoenix); an early boss battle (Tri-Billiards arcade list).
Lady Bug: obscure in arcades, success as a ColecoVision launch title (Wikipedia, Lady Bug).
Jr. Pac-Man: unauthorized by Namco, ending the Namco/Bally Midway deal (Museum of the Game);
  horizontally scrolling maze (Wikipedia, Jr. Pac-Man).
1942: Capcom's breakaway hit; major commercial success (Wikipedia, 1942).
"""

# display names where MAME's description isn't the familiar title
NAME = {'dkong': 'Donkey Kong', 'dkongjr': 'Donkey Kong Junior', 'dkongjp': 'Donkey Kong (Japan)',
        'dkjrjp': 'Donkey Kong Junior (Japan)', 'puckman': 'PuckMan', 'pacman': 'Pac-Man',
        'tazmania': 'Tazz-Mania', 'warofbug': 'War of the Bugs', 'zigzag': 'Zig Zag',
        '1943': '1943: The Battle of Midway', '1943kai': '1943 Kai', 'gunsmoke': 'Gun.Smoke',
        'redufo': 'Red UFO', 'superbon': 'Agent Super Bond', 'pengo2u': 'Pengo',
        'galagads': 'Galaga Fast Shot', 'galaga84': 'Galaga 84', 'mspacatk': 'Ms. Pac-Man Plus',
        'amidaru': 'Amidar (US)', 'losttomb': 'Lost Tomb', 'invadpt2': 'Space Invaders Part II',
        'mspacman': 'Ms. Pac-Man', 'spdcoin': 'Speed Coin', 'eyes': 'Eyes',
        'pengo2u': 'Pengo (unencrypted)', 'crush2': 'Crush Roller (Kural Esco)',
        'pacheart': 'Pac-Man (Hearts)', 'pacmanbl': 'Pac-Man (bootleg)', 'schasrcv': 'Space Chaser (CV)'}
# MAME lists Midway's Pac-Man as a clone of Namco's PuckMan; the menu has it the other way round
PARENT = {'pacman': '', 'puckman': 'pacman'}
# games MAME 2003-Plus doesn't list: (MAME set to borrow year/maker from, or None)
BORROW = {'pengo2u': 'pengo', 'dkjrjp': 'dkongjrj', 'mspacatk': 'mspacmat',
          'galagads': None, 'galaga84': None, 'catacomb': None, 'luctoday': None, 'tdpgal': None}
HACKS = {'galagads', 'galaga84'}

# first lines that read better written out
FIRST = {'puckman': "PuckMan is Namco's original Japanese release of Pac-Man, from 1980.",
         'pacmanbl': 'This is a bootleg of Pac-Man from 1981.',
         'crush2': 'This Crush Roller set was released in 1981 by Kural Esco Electric.',
         'dkongjp': 'This is the Japanese release of Donkey Kong, from 1981.',
         'dkjrjp': 'This is the Japanese release of Donkey Kong Junior, from 1982.'}
# blurbs that replace the plain "released in" line (production estimates)
PROD = {
 'dkong': ["Donkey Kong was released in 1981, and an estimated 132,000 cabinets were sold.",
          "About 65,000 Donkey Kong cabinets were sold in Japan, and 67,000 in the US."],
 'dkongjr': ["Donkey Kong Junior was released in 1982, and an estimated 30,000-35,000 were sold in the US."],
 'pacman': ["Pac-Man was released in 1980, and an estimated 400,000 cabinets were built worldwide."],
 'mspacman': ["Ms. Pac-Man was released in 1982, and an estimated 115,000-125,000 cabinets were sold."],
 'galaxian': ["Galaxian was released in 1979, and an estimated 40,000-50,000 cabinets were sold in the US."],
 'invaders': ["Space Invaders was released in 1978, and over 360,000 cabinets were sold worldwide."],
 'frogger': ["Frogger was released in 1981, and an estimated 97,000 cabinets were sold worldwide."],
 'mrdo': ["Mr. Do! was released in 1982, and about 30,000 were sold in the US, nearly all as kits."],
 'scramble': ["Scramble was released in 1981, and Stern sold 15,136 US cabinets in five months."],
 'scobra': ["Super Cobra was released in 1981, and Stern sold 12,337 US cabinets in four months."],
}
FACT = {
 'dkong': ["Donkey Kong began as a rescue mission for 2,000 unsold Radar Scope cabinets."],
 'dkongjr': ["Donkey Kong Junior is the only game where Mario plays the villain."],
 'pacman': ["Pac-Man had taken in over $1 billion in quarters by 1981."],
 'mspacman': ["Ms. Pac-Man is one of the best-selling American-made arcade games of all time."],
 'galaxian': ["Galaxian was the second highest-grossing arcade game of 1980 in the US, behind Asteroids."],
 'galaga': ["Galaga went on to outshine its own predecessor, Galaxian."],
 'invaders': ["Space Invaders had taken in an estimated $2 billion in quarters by 1982."],
 'frogger': ["Frogger earned over $135 million in US cabinet sales - Sega/Gremlin's biggest hit.",
             "Frogger was found by a Sega/Gremlin market researcher reviewing licensing videos."],
 'mrdo': ["Mr. Do! was the first arcade game sold as a conversion kit for existing cabinets."],
 'scramble': ["Scramble was Konami's first major worldwide hit."],
 'exile': ["Exile is an original game made for pi-VAntAGE in 2026, on Scramble hardware."],
 'kungwow': ["Kung Wow is an original kung-fu fighting game made for pi-VAntAGE in 2026, on 1943 hardware.",
            "Chosen Two climbs a ladder of twelve fighters, each with his own weapon and a weakness to find."],
 'tkotommy': ["TKO Tommy is an original boxing game made for pi-VAntAGE in 2026, on 1943 hardware.",
              "Brick Slabchest, Buck Rockgroin, Angus Beefknuckle and Big McLargeHuge fight for the title."],
 'scobra': ["Super Cobra became Stern's third best-selling game, after Berzerk and Scramble."],
 'zaxxon': ["Zaxxon topped the US RePlay arcade chart in June 1982.",
            "Zaxxon's isometric three-quarter view was something new in the arcades of 1982."],
 'phoenix': ["Phoenix's alien mothership made it one of the first arcade games with a boss battle.",
             "Amstar Electronics, which licensed Phoenix in the US, was based in Phoenix, Arizona."],
 'ladybug': ["Lady Bug was little known in arcades, but became a hit as a ColecoVision launch title."],
 'jrpacman': ["Jr. Pac-Man was made without Namco's approval, helping end Namco's deal with Bally Midway.",
              "Jr. Pac-Man's maze is wider than the screen and scrolls sideways."],
 '1942': ["1942 was Capcom's breakaway hit, outshining Vulgus, SonSon and Higemaru.",
          "1942 was a major commercial success for Capcom."],
}

def maker(m):
    """MAME's '[Konami] (Stern license)' style, made readable"""
    m = (m or '').strip()
    a = re.match(r'^\[(.+?)\]\s*\((.+?) license\)$', m)
    if a: return '%s and %s' % (a.group(1), a.group(2))
    a = re.match(r'^(.+?)\s*\((.+?) license\)$', m)
    if a: return '%s and %s' % (a.group(1), a.group(2))
    m = re.sub(r'\s*\(.*?\)', '', m)
    return m.strip('[] ')

def title(desc):
    d = re.sub(r'\s*\(.*?\)', '', desc)
    d = re.split(r' - | or ', d)[0]
    return d.strip()

def c_str(s):
    assert all(32 <= ord(ch) < 127 for ch in s), s
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'

def main():
    xml, gl = sys.argv[1], sys.argv[2]
    idx = {g.get('name'): g for g in ET.parse(xml).getroot().iter('game')}
    games = []
    for line in open(gl, encoding='latin-1'):
        f = line.rstrip('\n').split('|')
        if f[0] == 'S': games.append((f[1], f[2], f[3]))
    cat = {n: (d, p) for n, d, p in games}

    def meta(n):
        src = BORROW.get(n, n)
        g = idx.get(src) if src else None
        if g is None: return None, None
        y = g.findtext('year') or ''
        return (y if re.match(r'^\d{4}$', y) else None), maker(g.findtext('manufacturer'))

    def name(n):
        if n in NAME: return NAME[n]
        g = idx.get(n)
        return title(g.findtext('description')) if g is not None else cat.get(n, (n, ''))[0]

    out = []
    for n, desc, parent in games:
        nm, (year, mk) = name(n), meta(n)
        if n in PARENT: parent = PARENT[n]
        elif n in idx: parent = idx[n].get('cloneof') or ''
        if parent == 'puckman': parent = 'pacman'
        root = parent or n
        b = []
        if parent:
            pn = name(parent)
            if nm == pn: nm = 'This version'
            if n in FIRST: b.append(FIRST[n])
            elif n in HACKS: b.append('%s is a fan-made hack of %s.' % (nm, pn))
            elif mk == 'bootleg': b.append('%s is a bootleg of %s%s.' % (nm, pn, ' from ' + year if year else ''))
            elif mk == 'hack': b.append('%s is a hack of %s%s.' % (nm, pn, ' from ' + year if year else ''))
            elif year: b.append('%s is a version of %s, released in %s by %s.' % (nm, pn, year, mk))
            else: b.append('%s is a version of %s.' % (nm, pn))
            b += PROD.get(root, []) + FACT.get(root, [])
        else:
            if n in PROD: b += PROD[n]
            elif year and mk == 'bootleg': b.append('%s is a bootleg released in %s.' % (nm, year))
            elif year: b.append('%s was released in %s by %s.' % (nm, year, mk))
            elif mk: b.append("%s came from %s; its exact release year isn't known." % (nm, mk))
            else: b.append('%s is one of the rarer games VAntAGE runs.' % nm)
            b += FACT.get(n, [])
        out.append((n, b[:4]))

    w = sys.stdout.write
    w('/* generated by gen_trivia.py - do not edit.  One blurb is shown under the screenshot,\n'
      '   picked at random each time a game is selected.  Year and maker: MAME 2003-Plus\n'
      '   metadata; production estimates and facts: see SOURCES in gen_trivia.py. */\n')
    w('typedef struct { const char *name; int n; const char *txt[4]; } TRIVIA;\n')
    w('static const TRIVIA trivia[] = {\n')
    for n, b in out:
        w('   { %s, %d, { %s } },\n' % (c_str(n), len(b), ', '.join(c_str(x) for x in b)))
    w('};\n')

if __name__ == '__main__':
    main()
