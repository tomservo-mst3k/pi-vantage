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

# Graphics builder for Scramble-hardware ROMs 5f (plane1) / 5h (plane0)
# pixel mapping follows VAntAGE galclayout/galslayout
class Gfx:
    def __init__(s): s.p0=bytearray(0x800); s.p1=bytearray(0x800)
    def _set(s,byte,bit,c):
        for pl,val in ((s.p0,c&1),(s.p1,(c>>1)&1)):
            if val: pl[byte]|=(1<<bit)
            else: pl[byte]&=~(1<<bit)
    def charpix(s,ch,x,y,c): s._set(ch*8+y, 7-x, c)        # x=0 -> MSB
    def sprpix(s,sp,x,y,c):
        yo=[0,1,2,3,4,5,6,7,16,17,18,19,20,21,22,23][y]
        s._set(sp*32+yo+(8 if x>=8 else 0), 7-(x&7), c)
    def char(s,ch,rows,cmap):
        for y,r in enumerate(rows):
            for x,v in enumerate(r):
                s.charpix(ch,x,y,cmap.get(v,0))
    def spr(s,sp,rows,cmap):
        for y,r in enumerate(rows):
            for x,v in enumerate(r):
                s.sprpix(sp,x,y,cmap.get(v,0))
    def save(s,d):
        open(d+'/5f.k','wb').write(s.p1); open(d+'/5h.k','wb').write(s.p0)
F=["XXXXXX..","XX......","XX......","XXXXX...","XX......","XX......","XX......","........"]
if __name__=='__main__':
    import os,sys
    d=sys.argv[1];os.makedirs(d,exist_ok=True)
    g=Gfx()
    for i,c in ((1,1),(2,2),(3,3)): g.char(i,F,{'X':c})
    big=[r.replace('X','XX').replace('.','..') for r in F]
    big=[r for r in big for _ in (0,1)]
    g.spr(1,big,{'X':3})
    g.save(d)
