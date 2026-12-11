; Exile - an original arcade game for Scramble hardware
; Copyright (C) 2026 TomServo
;
; This program is free software: you can redistribute it and/or modify
; it under the terms of the GNU General Public License as published by
; the Free Software Foundation, either version 3 of the License, or
; (at your option) any later version.
;
; This program is distributed in the hope that it will be useful,
; but WITHOUT ANY WARRANTY; without even the implied warranty of
; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
; GNU General Public License for more details.
;
; You should have received a copy of the GNU General Public License
; along with this program.  If not, see <https://www.gnu.org/licenses/>.

; =====================================================================
;  EXILE  -  original game for Konami Scramble-type hardware (Z80)
;  Keith & Mick are hunted from below. Main CPU program (16K at 0000).
;  Assemble: z80asm -o main.bin exile.asm
; =====================================================================

VRAM: equ 0x4800
ATTR: equ 0x5000
SPRRAM: equ 0x5040
NMIEN: equ 0x6801
STARSEN: equ 0x6804
IN0: equ 0x8100
IN1: equ 0x8101
IN2: equ 0x8102
SNDCMD: equ 0x8200
SNDIRQ: equ 0x8201

; ---------------- RAM (0x4000-0x47ff) ----------------
VBL: equ 0x4000
FRAME: equ 0x4001
RNG: equ 0x4002      ; 2
GSTATE: equ 0x4004
STIMER: equ 0x4005      ; 2
INNOW: equ 0x4007
INPREV: equ 0x4008
INEDGE: equ 0x4009
SCORE: equ 0x400a      ; 3 BCD (hi..lo)
LIVES: equ 0x400d
WAVE: equ 0x400e
WAVEBCD: equ 0x400f
PICKS: equ 0x4010
PX: equ 0x4011
PY: equ 0x4012
KAL: equ 0x4013
MAL: equ 0x4014
INV: equ 0x4015
DEADT: equ 0x4016
COOL: equ 0x4017
ALT: equ 0x4018
FY: equ 0x4019
ENTERED: equ 0x401a
SWAY: equ 0x401b
SWAYD: equ 0x401c
ANIM: equ 0x401d
CREEPT: equ 0x401e      ; 2
DIVET: equ 0x4020
WT: equ 0x4021      ; 2
HOUNDAT: equ 0x4023      ; 2
FRENZY: equ 0x4025
NEXTL: equ 0x4026
BEATT: equ 0x4027
BEATHI: equ 0x4028
FDIRTY: equ 0x4029
MSGT: equ 0x402a
PSUB: equ 0x402b
CLRT: equ 0x402c
ALIVEN: equ 0x402d
PKON: equ 0x402e
PKX: equ 0x402f
PKY: equ 0x4030
PEXK: equ 0x4031
PEXM: equ 0x4032
HACT: equ 0x4033
HXF: equ 0x4034
HXP: equ 0x4035
HYF: equ 0x4036
HYP: equ 0x4037
HSEC: equ 0x4038
HSUB: equ 0x4039
TPAGE: equ 0x403a
NEWRANK: equ 0x403b
DFR: equ 0x403c
DFC: equ 0x403d
DFCY: equ 0x403e
DFBASE: equ 0x403f
FORM: equ 0x4040      ; 40 bytes: 0 empty, 1 present, 2 diving, 0x10-0x1f exploding
DFP: equ 0x4068      ; 2
SX_: equ 0x406a
SY_: equ 0x406b
DXL: equ 0x406c
DYL: equ 0x406d
FKILL: equ 0x406e
FCNT: equ 0x406f
FBESTD: equ 0x4070
FBEST: equ 0x4071      ; 2
FDY: equ 0x4073
DMODE: equ 0x4074
TMP: equ 0x4075
TMP2: equ 0x4076
ENTL: equ 0x4078      ; 3 letter indexes
ENTP: equ 0x407b
ENTT: equ 0x407c      ; 2
ENTR: equ 0x407e      ; repeat counter
ENTLK: equ 0x407f
PLATCH: equ 0x4140      ; r40: pick chord latch
HOLDT: equ 0x4141       ; r40: frames a single button has been held
ATTRN: equ 0x4142
EXITON: equ 0x4143      ; r40: escape tunnel open
HOLDB: equ 0x4145       ; r47: which button the current single press is
CUTT: equ 0x4146        ; r53: intermission frame counter (2)
CUTLEN: equ 0x4148      ; r53: its length (2)
CUTEV: equ 0x414a       ; r53: next event (2)
CUTATT: equ 0x414c      ; r53: 1 = intermission shown in attract mode
CUTDEMO: equ 0x414d     ; r53: next act for attract mode
LOIT: equ 0x414f        ; r57: frames since Keith & Mick last destroyed a fighter (2)
LOITMAX: equ 360        ; r58: loitering 6 s brings the Hurricane out early (was 8)
CUTNUM: equ 0x4151      ; r58: act number shown (1, 2, 3, 4 ...)
CUTSTR: equ 0x4152      ; r58: "ACT nnn" text (9 bytes)
HCODES: equ 0x415c      ; r61: the Hurricane's 4 sprite codes this frame (TL, TR, BL, BR)
ATTSND: equ 0x414e      ; r55: 1 = this attract round plays its sounds
CA: equ 0x4080          ; r53: 6 intermission actors x 16 (uses DIV/PROJ space)
EXITX: equ 0x4144       ; r40: its first column       ; r40: title rounds (attract sounds every 8th)
DIV: equ 0x4080      ; 4 x 16
PROJ: equ 0x40c0      ; 2 x 8
EB: equ 0x40e0      ; 8 x 8
ROWPAL: equ 0x4120      ; 32
SPRSH: equ 0x4180      ; 32 sprite shadow + 32 bullet shadow (contiguous)
BULSH: equ 0x41a0
HSTAB: equ 0x4200      ; 10 x 7 : score(3 BCD) initials(3) wave(BCD)

ST_TITLE: equ 0
ST_PLAY: equ 1
ST_OVER: equ 2
ST_ENTRY: equ 3
ST_CUT: equ 4            ; r53: intermission between waves

; diver fields
D_ST: equ 0
D_TY: equ 1
D_FI: equ 2
D_TM: equ 3
D_XF: equ 4
D_XP: equ 5
D_YF: equ 6
D_YP: equ 7
D_VX: equ 8
D_VY: equ 9
D_SH: equ 10
D_ANG: equ 11

; =====================================================================
        org 0
        di
        ld sp,0x4800
        jp boot
        defs 0x66-$
nmi:    push af
        ld a,1
        ld (VBL),a
        ld a,(FRAME)
        inc a
        ld (FRAME),a
        pop af
        retn

boot:   xor a
        ld (NMIEN),a
        ld hl,0x4000
        ld de,0x4001
        ld bc,0x7ff
        ld (hl),0
        ldir
        call clrvram
        call clrattr
        ld hl,defhs
        ld de,HSTAB
        ld bc,70
        ldir
        ld hl,0x5a3c
        ld (RNG),hl
        ld a,1
        ld (STARSEN),a
        call totitle
        ld a,1
        ld (NMIEN),a
mainlp: call waitvbl
        ld hl,SPRSH
        ld de,SPRRAM
        ld bc,64
        ldir
        call rowattr
        call readin
        call rand
        ld a,(GSTATE)
        add a,a
        ld e,a
        ld d,0
        ld hl,stab
        add hl,de
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        ld de,mainlp
        push de
        jp (hl)
stab:   defw dotitle,doplay,doover,doentry,docut

; ---------------- utilities ----------------
waitvbl: ld hl,VBL
        ld (hl),0
wv1:    ld a,(hl)
        or a
        jr z,wv1
        ret

clrvram: ld hl,VRAM
        ld de,VRAM+1
        ld bc,0x3ff
        ld (hl),0
        ldir
        ret

clrattr: ld hl,ATTR
        ld de,ATTR+1
        ld bc,0xff
        ld (hl),0
        ldir
        ld hl,SPRSH
        ld de,SPRSH+1
        ld bc,63
        ld (hl),0
        ldir
        ret

clrsprites: ld hl,SPRSH
        ld de,SPRSH+1
        ld bc,63
        ld (hl),0
        ldir
        ret

; clear rows 2..30
clrplay: ld c,2
cp1:    push bc
        call clrrow
        pop bc
        inc c
        ld a,c
        cp 31
        jr nz,cp1
        ret

; all rows palette A
setallpal: ld hl,ROWPAL
        ld b,32
sap1:   ld (hl),a
        inc hl
        djnz sap1
        ret

; C=row, A=palette
setpal: push hl
        push de
        ld hl,ROWPAL
        ld e,c
        ld d,0
        add hl,de
        ld (hl),a
        pop de
        pop hl
        ret

; B=cx C=cy -> HL
tileaddr: ld a,29
        sub b
        ld l,a
        ld h,0
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        ld a,l
        or c
        ld l,a
        ld a,h
        add a,0x48
        ld h,a
        ret

; HL -> cx,cy,"text",0
print:  ld b,(hl)
        inc hl
        ld c,(hl)
        inc hl
printbc: push hl
        call tileaddr
        ex de,hl
        pop hl
pr1:    ld a,(hl)
        or a
        ret z
        call putde
        inc hl
        jr pr1

; write A at DE, step to next column
putde:  ld (de),a
        ld a,e
        sub 32
        ld e,a
        ret nc
        dec d
        ret

; HL -> 3 BCD bytes, B,C position: 6 digits
drawbcd: push hl
        call tileaddr
        ex de,hl
        pop hl
        ld b,3
db1:    ld a,(hl)
        call bcd2
        inc hl
        djnz db1
        ret
bcd2:   push af
        rrca
        rrca
        rrca
        rrca
        and 15
        add a,'0'
        call putde
        pop af
        and 15
        add a,'0'
        jp putde
; A=BCD two digits, leading zero blank, at DE
bcd2s:  push af
        and 0xf0
        jr nz,b2s1
        xor a
        call putde
        pop af
        and 15
        add a,'0'
        jp putde
b2s1:   pop af
        jr bcd2

; C=row: clear columns 0..27
clrrow: ld b,0
        call tileaddr
        ld de,-32
        ld b,28
cr1:    ld (hl),0
        add hl,de
        djnz cr1
        ret

rand:   ld hl,(RNG)
        ld a,h
        rra
        ld a,l
        rra
        xor h
        ld h,a
        ld a,l
        rra
        ld a,h
        rra
        xor l
        ld l,a
        xor h
        ld h,a
        ld (RNG),hl
        ret

snd:    ld (SNDCMD),a
        xor a
        ld (SNDIRQ),a
        ld a,8
        ld (SNDIRQ),a
        ret

; inputs (active low) -> INNOW bits: 0 L,1 R,2 U,3 D,4 fire,5 pick,6 start
readin: ld c,0
        ld a,(IN0)
        cpl
        ld b,a
        bit 5,b
        jr z,ri1
        set 0,c
ri1:    bit 4,b
        jr z,ri2
        set 1,c
ri2:    bit 3,b
        jr z,ri3
        set 4,c
ri3:    bit 1,b
        jr z,ri4
        set 5,c
ri4:    bit 7,b
        jr z,ri5
        set 6,c
ri5:    ld a,(IN1)
        cpl
        bit 7,a
        jr z,ri6
        set 6,c
ri6:    ld a,(IN2)
        cpl
        ld b,a
        bit 4,b
        jr z,ri7
        set 2,c
ri7:    bit 6,b
        jr z,ri8
        set 3,c
ri8:    ld a,(INNOW)
        ld (INPREV),a
        cpl
        and c
        ld (INEDGE),a
        ld a,c
        ld (INNOW),a
        ret

; per-row scroll + colour every frame
rowattr: ld hl,ATTR
        ld c,0
ra1:    ld a,(FY)
        ld b,a
        ld a,c
        sub b
        jr c,ra_no
        cp 10
        jr nc,ra_no
        ld d,a
        ld a,(SWAY)
        ld (hl),a
        inc hl
        ld a,d
        srl a
        push hl
        ld e,a
        ld d,0
        ld hl,rowtype
        add hl,de
        ld a,(hl)
        inc a
        pop hl
        ld (hl),a
        inc hl
        jr ra_nx
ra_no:  xor a
        ld (hl),a
        inc hl
        push hl
        ld e,c
        ld d,0
        ld hl,ROWPAL
        add hl,de
        ld a,(hl)
        pop hl
        ld (hl),a
        inc hl
ra_nx:  inc c
        ld a,c
        cp 32
        jr nz,ra1
        ret

; HUD: labels row 0, scores row 1
drawhud: ld hl,s_1up
        call print
        ld hl,s_hisc
        call print
        ld hl,SCORE
        ld bc,0x0101
        call drawbcd
        ; high = max(HSTAB[0], SCORE)
        ld hl,SCORE
        ld de,HSTAB
        call cmp3
        ld hl,HSTAB
        jr c,dh1
        ld hl,SCORE
dh1:    ld bc,0x0b01
        jp drawbcd

; compare 3-byte BCD (HL) vs (DE): carry if (HL) < (DE)
cmp3:   ld b,3
c3a:    ld a,(de)
        ld c,a
        ld a,(hl)
        cp c
        ret nz
        inc hl
        inc de
        djnz c3a
        or a
        ret

; bottom row: lives, wave, picks
drawbot: ld c,31
        call clrrow
        ld bc,0x001f
        call tileaddr
        ex de,hl
        ld a,(LIVES)
        ld b,a
        ld a,(GSTATE)
        cp ST_PLAY
        jr nz,dbt0
        ld a,(KAL)
        ld c,a
        ld a,(MAL)
        or c
        jr z,dbt0
        dec b
dbt0:   ld a,b
        or a
        jr z,dbt2
        cp 7
        jr c,dbt1
        ld b,6
dbt1:   ld a,0x70
        call putde
        djnz dbt1
dbt2:   ld a,(GSTATE)
        cp ST_PLAY
        ret nz
        ld bc,0x0c1f
        call tileaddr
        ex de,hl
        ld a,'W'
        call putde
        ld a,(WAVEBCD)
        call bcd2s
        ld bc,0x171f
        call tileaddr
        ex de,hl
        ld a,0x71
        call putde
        ld a,0x5c
        call putde
        ld a,(PICKS)
        add a,'0'
        jp putde

; ---------------- intermissions (r53) ----------------
; act = ((wave - 3) / 2) mod 3 : waves 3, 9, 15 ... act 1; 5, 11 ... act 2; 7, 13 ... act 3
startcut: xor a
        ld (CUTATT),a
        ld a,(WAVE)             ; r58: acts are numbered on: after wave 2 act 1,
        dec a                   ; wave 4 act 2, 6 act 3, 8 act 4 ...; the three
        srl a                   ; scenes take turns
        ld (CUTNUM),a
        dec a
sc0:    cp 3
        jr c,cutinit
        sub 3
        jr sc0
; A = scene 0-2, CUTNUM = act number
cutinit: push af
        call mkactstr
        ld a,ST_CUT
        ld (GSTATE),a
        call clrvram
        call clrsprites
        call clearbullets
        ld a,5
        call setallpal
        ld c,0
        ld a,2
        call setpal
        ld c,6
        ld a,6
        call setpal
        ld hl,CA
        ld de,CA+1
        ld bc,95
        ld (hl),0
        ldir
        pop af
        add a,a
        ld e,a
        ld d,0
        ld hl,cutacts
        add hl,de
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a                  ; HL -> act: length, events, actors
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld (CUTLEN),de
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld (CUTEV),de
        ld de,0
        ld (CUTT),de
        ld ix,CA
sc2:    ld a,(hl)               ; kind, slot, colour, codeA, codeB, x0, y0, segments
        cp 0xff
        ret z
        ld (ix+1),a
        inc hl
        ld a,(hl)
        ld (ix+2),a
        inc hl
        ld a,(hl)
        ld (ix+3),a
        inc hl
        ld a,(hl)
        ld (ix+4),a
        inc hl
        ld a,(hl)
        ld (ix+5),a
        inc hl
        ld a,(hl)
        ld (ix+7),a
        inc hl
        ld a,(hl)
        ld (ix+9),a
        inc hl
        ld a,(hl)
        ld (ix+10),a
        inc hl
        ld a,(hl)
        ld (ix+11),a
        inc hl
        ld (ix+0),1
        ld (ix+15),1            ; hidden until its first segment
        ld de,16
        add ix,de
        jr sc2

docut:  call drawhud
        ld hl,(CUTT)
        ld a,h
        or l
        call z,clrsprites       ; the last game frame drew sprites after startcut
        ld a,(CUTATT)
        or a
        jr z,dc0
        call drawbot
        ld a,(INEDGE)           ; attract: START, COIN or button 1 starts a game
        and 0x50
        jr z,dc1
        xor a
        ld (CUTATT),a
        call clrsprites
        jp newgame
dc0:    ld hl,(CUTT)            ; in a game any button skips, after the first second
        ld de,60
        or a
        sbc hl,de
        jr c,dc1
        ld a,(INEDGE)
        and 0x70
        jr nz,cutend
dc1:    call cutevents
        ld ix,CA
        ld b,6
dc2:    push bc
        ld a,(ix+0)
        or a
        call nz,actstep
        pop bc
        ld de,16
        add ix,de
        djnz dc2
        ld hl,(CUTT)
        inc hl
        ld (CUTT),hl
        ld de,(CUTLEN)
        or a
        sbc hl,de
        ret c
cutend: call clrsprites
        ld a,(CUTATT)
        or a
        jr z,ce0
        xor a
        ld (CUTATT),a
        jp totitle              ; attract: back to the title page
ce0:    ld a,ST_PLAY
        ld (GSTATE),a
        jp startwave

cutevents: ld hl,(CUTEV)        ; time(2) type(1) arg(1) ptr(2)
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld a,(hl)
        cp 0xff
        ret z
        push hl
        ld hl,(CUTT)
        or a
        sbc hl,de
        pop hl
        ret nz
        inc hl
        ld c,(hl)
        inc hl
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld (CUTEV),hl
        cp 1
        jr nz,cev2
        ld a,(CUTATT)           ; r55: in attract mode only on a sound round
        or a
        jr z,cev1
        ld a,(ATTSND)
        or a
        jr z,cutevents
cev1:   ld a,c
        call snd
        jr cutevents
cev2:   ex de,hl                ; HL -> defw line1,line2
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        ex de,hl
        ld hl,CUTSTR            ; r58: first line is "ACT n" with the running number
        call message
        jr cutevents

; r58: CUTSTR = "ACT " + CUTNUM in decimal
mkactstr: ld hl,CUTSTR
        ld (hl),'A'
        inc hl
        ld (hl),'C'
        inc hl
        ld (hl),'T'
        inc hl
        ld (hl),' '
        inc hl
        ld a,(CUTNUM)
        ld b,0
        ld c,100
        call mkdig
        ld c,10
        call mkdig
        add a,'0'
        ld (hl),a
        inc hl
        ld (hl),0
        ret
mkdig:  ld e,'0'-1
mk0:    inc e
        sub c
        jr nc,mk0
        add a,c
        push af
        ld a,e
        cp '0'
        jr nz,mk1
        ld a,b
        or a
        jr z,mk2
mk1:    ld (hl),e
        inc hl
        ld b,1
mk2:    pop af
        ret

; IX = actor: +0 on +1 kind +2 slot +3 colour +4/5 codes +6/7 x +8/9 y +10/11 segment ptr
;             +12 frames left +13 vx +14 vy +15 flags (1 hidden, 2 exploding)
actstep: ld a,(ix+12)
        or a
        jr nz,as2
        ld l,(ix+10)
        ld h,(ix+11)
        ld a,(hl)
        or a
        jr nz,as1
        ld (ix+0),0
        ld (ix+15),1
        jr actdraw
as1:    ld (ix+12),a
        inc hl
        ld a,(hl)
        ld (ix+13),a
        inc hl
        ld a,(hl)
        ld (ix+14),a
        inc hl
        ld a,(hl)
        ld (ix+15),a
        inc hl
        ld (ix+10),l
        ld (ix+11),h
as2:    dec (ix+12)
        ld l,(ix+6)
        ld h,(ix+7)
        ld a,(ix+13)
        call addvel
        ld (ix+6),l
        ld (ix+7),h
        ld l,(ix+8)
        ld h,(ix+9)
        ld a,(ix+14)
        call addvel
        ld (ix+8),l
        ld (ix+9),h
actdraw: ld a,(ix+2)
        add a,a
        add a,a
        ld e,a
        ld d,0
        ld iy,SPRSH
        add iy,de
        bit 0,(ix+15)
        jr z,ad1
        ld (iy+1),0             ; hidden
        ld a,(ix+1)
        or a
        ret z
        ld (iy+5),0
        cp 2
        ret nz
        ld (iy+9),0
        ld (iy+13),0
        ret
ad1:    ld c,(ix+3)
        ld a,(FRAME)
        and 8
        ld a,(ix+4)
        jr z,ad2
        ld a,(ix+5)
ad2:    bit 1,(ix+15)
        jr z,ad3
        ld c,6                  ; exploding
        ld a,(FRAME)
        and 4
        ld a,43
        jr z,ad3
        ld a,44
ad3:    ld b,a
        ld d,(ix+7)
        ld e,(ix+9)
        ld a,(ix+1)
        or a
        jr nz,ad4
        ld (iy+0),d
        ld (iy+1),b
        ld (iy+2),c
        ld (iy+3),e
        ret
ad4:    cp 1
        jr nz,ad6
        ld (iy+0),d             ; Keith & Mick side by side
        ld (iy+1),32
        ld (iy+2),0
        ld (iy+3),e
        ld a,d
        add a,15
        ld (iy+4),a
        ld a,33
        jr nc,ad5
        xor a
ad5:    ld (iy+5),a
        ld (iy+6),0
        ld (iy+7),e
        ret
ad6:    push de                 ; the Crossfire Hurricane, 32 x 32, spinning (r61)
        call houndcodes
        pop de
        ld hl,HCODES
        ld (iy+0),d
        ld a,(hl)
        ld (iy+1),a
        ld (iy+2),4
        ld (iy+3),e
        ld (iy+8),d
        inc hl
        inc hl
        ld a,(hl)
        ld (iy+9),a
        ld (iy+10),4
        ld a,e
        add a,16
        ld (iy+11),a
        ld (iy+15),a
        ld a,d
        add a,16
        jr c,ad8
        ld (iy+4),a
        ld (iy+12),a
        dec hl
        ld a,(hl)
        ld (iy+5),a
        inc hl
        inc hl
        ld a,(hl)
        ld (iy+13),a
        ld (iy+6),4
        ld (iy+14),4
        ld (iy+7),e
        ret
ad8:    ld (iy+5),0
        ld (iy+13),0
        ret

; ---------------- title logo (r48) ----------------
; 23 x 5 tiles from logomap, top-left at cx 2, cy 3
drawlogo: ld hl,logomap
        ld c,3
dl1:    push bc
        push hl
        ld b,2
        call tileaddr
        ex de,hl
        pop hl
        ld b,23
dl2:    ld a,(hl)
        inc hl
        call putde
        djnz dl2
        pop bc
        inc c
        ld a,c
        cp 8
        jr nz,dl1
        ret

; ---------------- TITLE ----------------
totitle: ld a,ST_TITLE
        ld (GSTATE),a
        xor a
        ld (TPAGE),a
        ld hl,0
        ld (STIMER),hl
        ld a,40
        ld (FY),a
        xor a
        ld (SWAY),a
        call drawtitle
        ret

drawtitle: call clrvram
        call clrsprites
        ; r55: attract sounds (a volley of pews on the title page, another on
        ; the high-score page, and the intermission's effects) on every 7th
        ; time through the cycle, starting with the first; the emulator's
        ; Attract sound option turns them off altogether
        ld a,(TPAGE)
        or a
        jr nz,dts1
        ld a,(ATTRN)            ; ATTRN counts title pages 1..7
        inc a
        cp 8
        jr c,dts0
        ld a,1
dts0:   ld (ATTRN),a
        cp 1
        ld a,0
        jr nz,dts0b
        inc a
dts0b:  ld (ATTSND),a
dts1:   ld a,(ATTSND)
        or a
        jr z,dts2
        ld a,(TPAGE)
        add a,16
        call snd
dts2:
        ld a,5
        call setallpal
        ld c,0
        ld a,2
        call setpal
        call drawlogo
        ld a,6
        ld c,3
td1:    call setpal
        inc c
        bit 3,c
        jr z,td1
        ld hl,s_free
        call print
        ld a,(TPAGE)
        or a
        jp nz,drawhs
        ; page A: roster
        ld hl,s_km
        call print
        ld c,9
        ld a,0
        call setpal
        ld hl,s_formdive
        call print
        ld c,12
        ld a,2
        call setpal
        ld hl,s_r1
        call print
        ld hl,s_r2
        call print
        ld hl,s_r3
        call print
        ld a,1
        ld c,14
        call setpal
        ld a,2
        ld c,16
        call setpal
        ld a,3
        ld c,18
        call setpal
        ld bc,0x050e
        call tileaddr
        ld (hl),0x60
        ld de,-32
        add hl,de
        ld (hl),0x61
        ld bc,0x0510
        call tileaddr
        ld (hl),0x64
        add hl,de
        ld (hl),0x65
        ld bc,0x0512
        call tileaddr
        ld (hl),0x68
        add hl,de
        ld (hl),0x69
        ld hl,s_cf1
        call print
        ld hl,s_cf2
        call print
        ld hl,s_cf3
        call print
        ld a,2
        ld c,20                 ; 0.1: rows 20, 22 and 24
        call setpal
        ld c,22
        call setpal
        ld c,24
        call setpal
        ld hl,s_copy            ; r62: copyright line, in grey
        call print
        ld a,4
        ld c,26
        call setpal
        ; sprites: Keith & Mick, hound
        ld ix,SPRSH
        ld (ix+0),56+16
        ld (ix+1),32
        ld (ix+2),0
        ld (ix+3),68
        ld (ix+4),71+16
        ld (ix+5),33
        ld (ix+6),0
        ld (ix+7),68
        ld hl,houndtitle
        ld de,SPRSH+16
        ld bc,16
        ldir
        ret

drawhs: ld hl,s_top10
        call print
        ld c,9
        ld a,0
        call setpal
        ld ix,HSTAB
        ld c,11
        ld b,1           ; rank (BCD)
dhs1:   push bc
        ; rank
        ld a,b
        push ix
        ld b,4
        call tileaddr
        ex de,hl
        pop ix
        pop bc
        push bc
        ld a,b
        call bcd2s
        ld a,'.'
        call putde
        xor a
        call putde
        ld a,(ix+0)
        call bcd2
        ld a,(ix+1)
        call bcd2
        ld a,(ix+2)
        call bcd2
        xor a
        call putde
        xor a
        call putde
        ld a,(ix+3)
        call putde
        ld a,(ix+4)
        call putde
        ld a,(ix+5)
        call putde
        xor a
        call putde
        ld a,'W'
        call putde
        ld a,(ix+6)
        call bcd2s
        pop bc
        ; row colour: rank1 yellow, else white
        ld a,b
        cp 1
        ld a,6
        jr z,dhs2
        ld a,5
dhs2:   call setpal
        ld de,7
        add ix,de
        ld a,b
        add a,1
        daa
        ld b,a
        inc c
        ld a,c
        cp 21
        jr nz,dhs1
        ret

dotitle: call drawhud
        call drawbot
        ld a,(TPAGE)            ; r61: the Hurricane on the title page spins
        or a
        jr nz,dtsp
        call houndcodes
        ld hl,HCODES
        ld a,(hl)
        ld (SPRSH+17),a
        inc hl
        ld a,(hl)
        ld (SPRSH+21),a
        inc hl
        ld a,(hl)
        ld (SPRSH+25),a
        inc hl
        ld a,(hl)
        ld (SPRSH+29),a
dtsp:
        ld hl,(STIMER)
        inc hl
        ld (STIMER),hl
        ; blink PRESS START
        ld a,l
        and 31
        jr nz,dt1
        ld hl,s_press
        ld a,(STIMER)
        and 32
        jr z,dt0
        ld hl,s_pressb
dt0:    call print
        ld c,28
        ld a,6
        call setpal
dt1:    ; new-rank blink
        ld a,(TPAGE)
        or a
        jr z,dt2
        ld a,(NEWRANK)
        or a
        jr z,dt2
        add a,10
        ld c,a
        ld a,(FRAME)
        and 8
        ld a,6
        jr z,dt1b
        ld a,0
dt1b:   call setpal
dt2:    ld hl,(STIMER)
        ld de,420
        or a
        sbc hl,de
        jr c,dt3
        ld hl,0
        ld (STIMER),hl
        ld a,(TPAGE)
        or a
        jr z,dt2a
        xor a                   ; r53: after the high scores, an intermission
        ld (NEWRANK),a
        inc a
        ld (CUTATT),a
        ld a,(CUTDEMO)
        ld b,a
        inc a
        cp 3
        jr c,dt2c
        xor a
dt2c:   ld (CUTDEMO),a
        ld a,b
        inc a
        ld (CUTNUM),a           ; attract: acts 1-3
        ld a,b
        call cutinit
        ld a,1
        ld (CUTATT),a
        ret
dt2a:   ld a,(TPAGE)
        xor 1
        ld (TPAGE),a
        jr nz,dt2b
        xor a
        ld (NEWRANK),a
dt2b:   call drawtitle
dt3:    ld hl,(STIMER)
        ld a,h
        or a
        jr nz,dt4
        ld a,l
        cp 30
        ret c
dt4:    ld a,(INEDGE)
        and 0x50
        ret z
        jp newgame

; ---------------- GAME START / WAVES ----------------
newgame: xor a
        ld (SCORE),a
        ld (SCORE+1),a
        ld (SCORE+2),a
        ld (NEWRANK),a
        ld a,3
        ld (LIVES),a
        ld a,1
        ld (WAVE),a
        ld (WAVEBCD),a
        ld a,2
        ld (NEXTL),a
        ld a,96
        ld (PX),a
        ld a,30
        ld (PY),a
        ld a,9
        call snd
        jp startwave

startwave: call clrvram
        call clrsprites
        ld hl,DIV
        ld de,DIV+1
        ld bc,0xff
        ld (hl),0
        ldir                    ; DIV, PROJ, EB, ROWPAL cleared
        ld a,5
        call setallpal
        ld c,0
        ld a,2
        call setpal
        ld c,6
        ld a,6
        call setpal
        ld c,8
        ld a,5
        call setpal
        ld hl,FORM
        ld b,40
sw1:    ld (hl),1
        inc hl
        djnz sw1
        xor a
        ld (EXITON),a
        ld (ENTERED),a
        ld (HACT),a
        ld (FRENZY),a
        ld (PSUB),a
        ld (SWAY),a
        ld (PKON),a
        ld (PEXK),a
        ld (PEXM),a
        ld (DEADT),a
        ld hl,0
        ld (WT),hl
        ld (CREEPT),hl
        ld (LOIT),hl            ; r57
        ld a,1
        ld (SWAYD),a
        ld (KAL),a
        ld (MAL),a
        ld a,31
        ld (FY),a
        ld a,4
        ld (PICKS),a
        ld a,120
        ld (INV),a
        ld (DIVET),a
        ld a,20
        ld (BEATT),a
        ; HOUNDAT (r59): 20 s on wave 1, half a second sooner each wave,
        ; never under 15 s (wave 11 on): 1230 - 30 x wave frames, at least 900
        ld hl,900
        ld a,(WAVE)
        cp 11
        jr nc,sw3
        ld b,a
        ld hl,1230
        ld de,30
sw2:    or a
        sbc hl,de
        djnz sw2
sw3:
        ld (HOUNDAT),hl
        ld a,1
        ld (FDIRTY),a
        ld a,ST_PLAY
        ld (GSTATE),a
        ld hl,s_wave
        ld de,s_coming
        call message
        ld bc,0x0f06
        call tileaddr
        ex de,hl
        ld a,(WAVEBCD)
        call bcd2s
        ret

; HL = line1 (centered, row 6), DE = line2 (row 7)
message: push hl
        push de
        ld c,6
        call clrrow
        ld c,7
        call clrrow
        ld c,8                  ; 0.1: the second line is on row 8, a blank row below the first
        call clrrow
        pop de
        pop hl
        push de
        call center
        ld c,6
        call printbc
        pop hl
        ld a,h
        or l
        jr z,msg1
        call center
        ld c,8
        call printbc
msg1:   ld a,150
        ld (MSGT),a
        ret
; HL=string -> B = (28-len)/2
center: push hl
        ld b,0
cn1:    ld a,(hl)
        or a
        jr z,cn2
        inc b
        inc hl
        jr cn1
cn2:    ld a,28
        sub b
        srl a
        ld b,a
        pop hl
        ret

; ---------------- PLAY ----------------
doplay: call drawhud
        call drawbot
        ; message timer
        ld a,(MSGT)
        or a
        jr z,dp1
        dec a
        ld (MSGT),a
        jr nz,dp1
        ld c,6
        call clrrow
        ld c,7
        call clrrow
        ld c,8
        call clrrow
dp1:    call formupd
        ld a,(FDIRTY)
        or a
        call nz,drawform
        call player
        call projupd
        call divesch
        call diverupd
        call bulletupd
        call houndupd
        call exitchk
        call heartbeat
        call checkstate
        jp buildspr

; ---- formation movement ----
formupd: ld a,(ENTERED)
        or a
        jr nz,fu2
        ld a,(FRAME)
        and 3
        jr nz,fu3
        ld a,(FY)
        dec a
        ld (FY),a
        cp 18
        jr nz,fu1
        ld a,1
        ld (ENTERED),a
fu1:    ld a,1
        ld (FDIRTY),a
        jr fu3
fu2:    ld hl,(WT)
        inc hl
        ld (WT),hl
        ; creep
        ld hl,(CREEPT)
        inc hl
        ld (CREEPT),hl
        ex de,hl
        push de
        call creepperiod
        pop de
        or a
        sbc hl,de
        jr nc,fu3
        ld hl,0
        ld (CREEPT),hl
        ld a,(FY)
        cp 10
        jr c,fu2b
        dec a
        ld (FY),a
        ld a,1
        ld (FDIRTY),a
        jr fu3
fu2b:   ld a,(FRENZY)
        or a
        jr nz,fu3
        ld a,1
        ld (FRENZY),a
        ld hl,s_surr
        ld de,0
        call message
fu3:    ; sway
        ld a,(FRAME)
        and 3
        jr nz,fu5
        ld a,(SWAYD)
        ld b,a
        ld a,(SWAY)
        add a,b
        ld (SWAY),a
        cp 12
        jr z,fu4
        cp 256-12
        jr nz,fu5
fu4:    ld a,b
        neg
        ld (SWAYD),a
fu5:    ; animation
        ld a,(FRAME)
        and 31
        jr nz,fu6
        ld a,(ANIM)
        xor 1
        ld (ANIM),a
        ld a,1
        ld (FDIRTY),a
fu6:    ; explosions + alive count
        ld hl,FORM
        ld b,40
        ld c,0
fu7:    ld a,(hl)
        cp 0x10
        jr c,fu8
        dec a
        cp 0x10
        jr nz,fu7b
        xor a
fu7b:   ld (hl),a
        ld a,1
        ld (FDIRTY),a
        jr fu9
fu8:    or a
        jr z,fu9
        inc c
fu9:    inc hl
        djnz fu7
        ld a,c
        ld (ALIVEN),a
        ret

; HL = creep period in frames
creepperiod: ld a,(WAVE)
        cp 4
        jr nc,cpp1
        ld hl,840               ; r41: waves 1-3 creep a row every 14 s
        ret
cpp1:   cp 13                   ; r50: 1020 - 60 x wave frames, at least 300
        jr c,cpp1a
        ld hl,300
        ret
cpp1a:  ld b,a
        ld hl,1020
        ld de,60
cpp2:   or a
        sbc hl,de
        djnz cpp2
        ret

; ---- draw formation tiles ----
drawform: xor a
        ld (FDIRTY),a
        ld (DFR),a
        ld hl,FORM
        ld (DFP),hl
dfr1:   ld a,(DFR)
        add a,a
        ld b,a
        ld a,(FY)
        add a,b
        ld (DFCY),a
        cp 31
        jp nc,dfroff
        ld c,a
        call clrrow
        ld a,(DFCY)
        inc a
        cp 31
        jr nc,dfr2
        ld c,a
        call clrrow
dfr2:   ld a,(DFR)
        ld e,a
        ld d,0
        ld hl,rowtype
        add hl,de
        ld a,(hl)
        add a,a
        add a,a
        add a,0x60
        ld b,a
        ld a,(ANIM)
        add a,a
        add a,b
        ld (DFBASE),a
        xor a
        ld (DFC),a
dfc1:   ld hl,(DFP)
        ld a,(hl)
        or a
        jr z,dfcn
        cp 2
        jr z,dfcn
        ld d,a
        ld a,(DFC)
        ld b,a
        add a,a
        add a,b
        add a,2
        ld b,a
        ld a,(DFCY)
        ld c,a
        push de
        call tileaddr
        pop de
        ld a,d
        cp 1
        jr nz,dfexp
        ld a,(DFBASE)
        jr dfput
dfexp:  and 4
        ld a,0x6c
        jr z,dfput
        ld a,0x6e
dfput:  ld (hl),a
        inc a
        ld de,-32
        add hl,de
        ld (hl),a
dfcn:   ld hl,(DFP)
        inc hl
        ld (DFP),hl
        ld a,(DFC)
        inc a
        ld (DFC),a
        cp 8
        jr nz,dfc1
        jr dfrn
dfroff: ld hl,(DFP)
        ld de,8
        add hl,de
        ld (DFP),hl
dfrn:   ld a,(DFR)
        inc a
        ld (DFR),a
        cp 5
        jp nz,dfr1
        ret

; ---- player ----
player: ld a,(PEXK)
        or a
        jr z,pl0a
        dec a
        ld (PEXK),a
pl0a:   ld a,(PEXM)
        or a
        jr z,pl0b
        dec a
        ld (PEXM),a
pl0b:   ld a,(KAL)
        ld b,a
        ld a,(MAL)
        or b
        ret z
        ld a,(INV)
        or a
        jr z,pl1
        dec a
        ld (INV),a
pl1:    ld a,(INNOW)
        ld c,a
        ld a,(FRAME)
        and 1
        inc a
        ld d,a
        bit 0,c
        jr z,plr
        ld a,(PX)
        sub d
        jr c,pll1
        cp 2
        jr nc,pll2
pll1:   ld a,2
pll2:   ld (PX),a
plr:    bit 1,c
        jr z,plu
        ld a,(PX)
        add a,d
        cp 192
        jr c,plr1
        ld a,192
plr1:   ld (PX),a
plu:    bit 2,c
        jr z,pld
        ld a,(PY)
        sub d
        cp 24
        jr nc,plu1
        ld a,24
plu1:   ld (PY),a
pld:    bit 3,c
        jr z,plcy
        ld a,(PY)
        add a,d
        ld (PY),a
plcy:   ld a,(FY)
        cp 31
        jr nc,plc120
        add a,a
        add a,a
        add a,a
        sub 28
        cp 120
        jr c,plc1
plc120: ld a,120
plc1:   ld b,a
        ld a,(PY)
        cp b
        jr c,plf
        ld a,b
        ld (PY),a
plf:    ld a,(COOL)
        or a
        jr z,plf0
        dec a
        ld (COOL),a
plf0:   ld a,(PSUB)
        or a
        ret nz
        ; r40: button 1 = Keith's grenade, button 2 = Mick's grenade,
        ; both together = Keith's guitar pick
        ld a,(INNOW)
        and 0x30
        jr nz,plf1
        ; r47: released before the chord window ran out = a tap: throw now
        ld a,(PLATCH)
        or a
        jr nz,plrel
        ld a,(HOLDT)
        or a
        jr z,plrel
        cp 6
        jr nc,plrel
        xor a
        ld (HOLDT),a
        ld a,(HOLDB)
        ld b,a
        jr plf3
plrel:  xor a
        ld (PLATCH),a
        ld (HOLDT),a
        ret
plf1:   cp 0x30
        jr nz,plf2
        xor a
        ld (HOLDT),a
        ld a,(PLATCH)
        or a
        ret nz
        jp throwpick
plf2:   ld (HOLDB),a
        ld b,a
        ld a,(PLATCH)
        or a
        ret nz
        ld a,(HOLDT)
        cp 6
        jr nc,plf3
        inc a
        ld (HOLDT),a
        ret
plf3:   ld a,(COOL)
        or a
        ret nz
        ld a,b
        cp 0x10
        ld a,'K'
        jr z,plf4
        ld a,'M'
plf4:   jp throwgren

; IX = free projectile slot (NZ) or Z if none allowed
freeproj: ld c,2                ; r43: 2 slots always (no divers while the Hurricane is out)
fp0:    ld b,0
        ld a,(PROJ)
        or a
        jr z,fp1
        inc b
fp1:    ld a,(PROJ+8)
        or a
        jr z,fp2
        inc b
fp2:    ld a,b
        cp c
        jr nc,fpno
        ld ix,PROJ
        ld a,(ix+0)
        or a
        jr z,fpok
        ld ix,PROJ+8
fpok:   or 1
        ret
fpno:   xor a
        ret

throwgren: ld (TMP2),a
        cp 'K'
        jr nz,tg0
        ld a,(KAL)
        or a
        ret z
        jr tg1
tg0:    ld a,(MAL)
        or a
        ret z
tg1:    call freeproj
        ret z
        ld a,(TMP2)
        cp 'M'
        ld a,(PX)
        jr nz,tgk
        add a,15
        ld b,1
        jr tg3
tgk:    ld b,2
tg3:    ld (ix+2),a
        ld (ix+0),b
        ld a,(PY)
        add a,6
        ld (ix+3),a
        xor a
        ld (ix+4),a
        ld a,(TMP2)             ; r49: Keith can throw again after 10 frames, Mick after 18
        cp 'M'
        ld a,18
        jr z,tgc
        ld a,10
tgc:    ld (COOL),a
        ld a,(TMP2)
        cp 'M'
        ld a,1
        jp z,snd
        ld a,18
        jp snd

throwpick: ld a,(KAL)
        or a
        ret z
        ld a,(PICKS)
        or a
        ret z
        ld a,(PROJ)
        cp 3
        ret z
        ld a,(PROJ+8)
        cp 3
        ret z
        call freeproj
        jr nz,tpok
        ; no free slot: the pick replaces a grenade still in flight
        ld ix,PROJ
        ld a,(ix+0)
        cp 3
        jr c,tpok
        ld ix,PROJ+8
        ld a,(ix+0)
        cp 3
        ret nc
tpok:   ld a,1
        ld (PLATCH),a
        ld a,(PICKS)
        dec a
        ld (PICKS),a
        ld (ix+0),3
        ld a,(PX)
        ld (ix+2),a
        ld a,(PY)
        add a,6
        ld (ix+3),a
        xor a
        ld (ix+4),a
        ld (ix+1),240
        ld a,4
        call snd
        ld a,10
        ld (DIVET),a
        ; lure up to 3 formation fighters at once (r43)
        ld b,3
tp1:    push bc
        call launchdiver
        pop bc
        djnz tp1
        ret

; ---- projectiles ----
projupd: xor a
        ld (PKON),a
        ld ix,PROJ
        call pu1
        ld ix,PROJ+8
pu1:    ld a,(ix+0)
        or a
        ret z
        cp 3
        jr z,pupick
        cp 4
        jr nc,puexp
        ld b,4                  ; Mick's grenade: 4 px a frame
        cp 2
        jr nz,pusp
        ld b,8                  ; r49: Keith's is twice as quick, 8 px a frame
pusp:   ld a,(ix+3)
        add a,b
        ld (ix+3),a
        cp 228
        jr nc,pudet
        ; contact test
        ld a,(ix+2)
        add a,8
        ld (SX_),a
        ld a,(ix+3)
        add a,8
        ld (SY_),a
        ld a,11                 ; r44: touching = fighter half-width 8 + shell 3
        ld (DXL),a
        ld a,6
        ld (DYL),a
        xor a
        ld (FKILL),a
        call fscan
        ld a,(FCNT)
        or a
        jr nz,pudet
        ld a,10
        ld (DXL),a
        ld (DYL),a
        ld a,2
        ld (DMODE),a
        call dscan
        or a
        ret z
pudet:  ld a,(ix+0)
        add a,3
        ld (ix+0),a
        ld (ix+1),14
        cp 5                    ; r49: Keith's small blast is over in half the time
        jr nz,pud1
        ld (ix+1),7
pud1:
        ld a,13
        call snd
        jp blast
puexp:  dec (ix+1)
        ret nz
        ld (ix+0),0
        ret
pupick: ld a,(ix+4)
        cp 100
        jr nc,pupk2
        add a,2
        ld (ix+4),a
        ld a,(ix+3)
        add a,2
        ld (ix+3),a
pupk2:  ld a,(ix+2)
        add a,8
        ld (PKX),a
        ld a,(ix+3)
        add a,8
        ld (PKY),a
        ld a,1
        ld (PKON),a
        dec (ix+1)
        ret nz
        ; r60: the pick goes off with a blast that destroys every fighter
        ; swarming it (full diving points); the Hurricane is unharmed
        ld (ix+0),4             ; the pick's slot becomes the explosion
        ld (ix+1),14
        xor a
        ld (PKON),a
        ld a,13
        call snd
        ld iy,DIV
        ld b,4
pr2:    ld a,(iy+D_ST)
        cp 3
        jr nz,pr3
        push bc
        push ix
        call killdiver
        pop ix
        pop bc
pr3:    ld de,16
        add iy,de
        djnz pr2
        ld a,(ix+2)             ; r60: and formation fighters right next to it
        add a,8
        ld (SX_),a
        ld a,(ix+3)
        add a,8
        ld (SY_),a
        ld a,24
        ld (DXL),a
        ld a,12
        ld (DYL),a
        ld a,1
        ld (FKILL),a
        push ix
        call fscan
        pop ix
        ret

; IX = exploding grenade (type 4 Mick / 5 Keith)
blast:  ld a,(ix+2)
        add a,8
        ld (SX_),a
        ld a,(ix+3)
        add a,8
        ld (SY_),a
        ld a,(ix+0)
        cp 4
        jr nz,blk
        ld a,28
        ld (DXL),a
        ld a,10
        ld (DYL),a
        ld a,1
        ld (FKILL),a
        call fscan
        ld a,20
        ld (DXL),a
        ld a,14
        ld (DYL),a
        ld a,1
        ld (DMODE),a
        call dscan
        jr blh
blk:    ld a,12
        ld (DXL),a
        ld a,10
        ld (DYL),a
        xor a
        ld (FKILL),a
        call fscan
        ld a,(FCNT)
        or a
        jr z,blkd
        ld hl,(FBEST)
        call killform
        jr blh
blkd:   ld a,12
        ld (DXL),a
        ld (DYL),a
        xor a
        ld (DMODE),a
        call dscan
blh:    ld a,(HACT)
        or a
        ret z
        ld a,(HXP)
        add a,16
        ld b,a
        ld a,(SX_)
        sub b
        jr nc,blh1
        neg
blh1:   cp 26
        ret nc
        ld a,(HYP)
        add a,16
        ld b,a
        ld a,(SY_)
        sub b
        jr nc,blh2
        neg
blh2:   cp 26
        ret nc
        ld a,10
        jp snd

; ---- formation scan: SX_,SY_,DXL,DYL,FKILL -> FCNT,FBEST ----
fscan:  xor a
        ld (FCNT),a
        dec a
        ld (FBESTD),a
        ld hl,FORM
        ld c,0
fs1:    push hl
        ld a,c
        add a,a
        ld b,a
        ld a,(FY)
        add a,b
        cp 31
        jr nc,fsrn
        add a,a
        add a,a
        add a,a
        add a,4
        ld b,a
        ld a,(SY_)
        sub b
        jr nc,fs2
        neg
fs2:    ld (FDY),a
        ld b,a
        ld a,(DYL)
        ld e,a
        ld a,b
        cp e
        jr nc,fsrn
        ld b,0
fsc:    ld a,(hl)
        cp 1
        jr nz,fscn
        ld a,b
        add a,a
        add a,b
        add a,a
        add a,a
        add a,a
        add a,24
        ld e,a
        ld a,(SWAY)
        add a,e
        ld e,a
        ld a,(SX_)
        sub e
        jr nc,fs3
        neg
fs3:    ld e,a
        ld a,(DXL)
        ld d,a
        ld a,e
        cp d
        jr nc,fscn
        ld a,(FCNT)
        inc a
        ld (FCNT),a
        ld a,(FDY)
        add a,e
        ld d,a
        ld a,(FBESTD)
        cp d
        jr c,fsnb
        jr z,fsnb
        ld a,d
        ld (FBESTD),a
        ld (FBEST),hl
fsnb:   ld a,(FKILL)
        or a
        jr z,fscn
        push hl
        push bc
        call killform
        pop bc
        pop hl
fscn:   inc hl
        inc b
        ld a,b
        cp 8
        jr nz,fsc
        pop de
        jr fsrd
fsrn:   pop hl
        ld de,8
        add hl,de
fsrd:   inc c
        ld a,c
        cp 5
        jp nz,fs1
        ret

; HL -> FORM entry: explode + score
killform: ld (hl),0x1f
        ld de,0                 ; r57: not loitering
        ld (LOIT),de
        ld a,l
        sub FORM & 0xff
        rrca
        rrca
        rrca
        and 7
        ld e,a
        ld d,0
        ld hl,rowtype
        add hl,de
        ld e,(hl)
        ld hl,fpts
        add hl,de
        ld a,(hl)
        call addsc1
        ld a,1
        ld (FDIRTY),a
        ld a,2
        jp snd

; ---- diver scan: SX_,SY_,DXL,DYL,DMODE (0 kill first,1 kill all,2 test) -> A=count ----
dscan:  ld iy,DIV
        ld b,4
        ld c,0
ds1:    ld a,(iy+D_ST)
        or a
        jr z,dsn
        cp 4
        jr z,dsn
        ld a,(iy+D_YP)
        cp 240
        jr nc,dsn
        add a,8
        ld e,a
        ld a,(SY_)
        sub e
        jr nc,ds2
        neg
ds2:    ld e,a
        ld a,(DYL)
        ld d,a
        ld a,e
        cp d
        jr nc,dsn
        ld a,(iy+D_XP)
        add a,8
        ld e,a
        ld a,(SX_)
        sub e
        jr nc,ds3
        neg
ds3:    ld e,a
        ld a,(DXL)
        ld d,a
        ld a,e
        cp d
        jr nc,dsn
        inc c
        ld a,(DMODE)
        cp 2
        jr z,dsn
        push bc
        call killdiver
        pop bc
        ld a,(DMODE)
        or a
        jr z,dsx
dsn:    ld de,16
        add iy,de
        djnz ds1
dsx:    ld a,c
        ret

; IY = diver
killdiver: ld a,(iy+D_ST)
        cp 4
        ret z
        ld hl,0                 ; r57: not loitering
        ld (LOIT),hl
        ld (iy+D_ST),4
        ld (iy+D_TM),18
        ld a,(iy+D_FI)
        ld e,a
        ld d,0
        ld hl,FORM
        add hl,de
        ld (hl),0
        ld a,(iy+D_TY)
        add a,a
        ld e,a
        ld hl,dpts
        add hl,de
        ld a,(hl)
        inc hl
        ld d,(hl)
        ld e,a
        call addsc
        ld a,2
        jp snd

; ---- score ----
addsc1: ld e,a
        ld d,0
addsc:  ld a,(SCORE+2)
        add a,e
        daa
        ld (SCORE+2),a
        ld a,(SCORE+1)
        adc a,d
        daa
        ld (SCORE+1),a
        ld a,(SCORE)
        adc a,0
        daa
        ld (SCORE),a
        ld b,a
        ld a,(NEXTL)
        ld c,a
        ld a,b
        cp c
        ret c
        ld a,(LIVES)
        inc a
        ld (LIVES),a
        ld a,c
        add a,3
        daa
        ld (NEXTL),a
        ld a,12
        jp snd

; ---- dive scheduler ----
divesch: ld a,(ENTERED)
        or a
        ret z
        ld a,(PSUB)
        or a
        ret nz
        ld a,(HACT)
        or a
        ret nz
        ld a,(KAL)
        ld b,a
        ld a,(MAL)
        or b
        ret z
        ld a,(DIVET)
        dec a
        ld (DIVET),a
        ret nz
        ld a,(PKON)             ; r43: while a pick is out, send another every 14 frames
        or a
        jr z,dvs_n
        ld a,14
        ld (DIVET),a
        jp launchdiver
dvs_n:
        ; next interval
        ld a,(FRENZY)
        or a
        ld a,36                 ; r50: last few fighters dive every 0.6 s (was 0.37)
        jr nz,dvs2
        ld a,(WAVE)
        cp 4
        jr nc,dvs1
        ; r41: waves 1-3: 3.3 s minus 0.5 s a wave, plus up to 1 s
        ; (r57: 0.5 s sooner, about 15% more dives)
        ld b,a
        ld a,200
dvs0:   sub 30
        djnz dvs0
        ld b,a
        call rand
        and 63
        add a,b
        jr dvs2
dvs1:   ld b,a                  ; r57: waves 4+: 140 - 5 x wave frames, at least 85, plus up to 63
        ld a,140
dvs1a:  sub 5
        cp 85
        jr c,dvs1c
        djnz dvs1a
        jr dvs1b
dvs1c:  ld a,85
dvs1b:  ld b,a
        call rand
        and 63
        add a,b
dvs2:   ld (DIVET),a
        jp launchdiver

; max simultaneous divers
maxdiv: ld a,(HACT)
        or a
        ld a,1
        ret nz
        ld a,(PKON)             ; r43: a pick draws up to 4
        or a
        ld a,4
        ret nz
        ld a,(WAVE)
        cp 2
        ld a,1
        ret c                   ; r41: wave 1 - one diver at a time
        ld a,(WAVE)
        cp 6
        ld a,2
        ret c                   ; r50: waves 2-5 - two
        ld a,(WAVE)
        cp 10
        ld a,3
        ret c                   ; waves 6-9 - three
        ld a,4                  ; wave 10 on - four
        ret

; launch one formation fighter (respects limits)
launchdiver: ld a,(ENTERED)
        or a
        ret z
        ld a,(HACT)             ; r43: no divers while the Hurricane holds their sprites
        or a
        ret nz
        ; count active
        ld iy,DIV
        ld b,4
        ld c,0
        ld ix,0
ld1:    ld a,(iy+D_ST)
        or a
        jr z,ld1f
        cp 4
        jr z,ld1n
        inc c
        jr ld1n
ld1f:   push iy
        pop ix
ld1n:   ld de,16
        add iy,de
        djnz ld1
        push ix
        pop hl
        ld a,h
        or l
        ret z
        call maxdiv
        ld b,a
        ld a,c
        cp b
        ret nc
        ; pick random present enemy
        ld b,24
ld2:    push bc
        call rand
        pop bc
        and 63
        cp 40
        jr nc,ld3
        ld e,a
        ld d,0
        ld hl,FORM
        add hl,de
        ld a,(hl)
        cp 1
        jr z,ld4
ld3:    djnz ld2
        ret
ld4:    ld (hl),2
        ld a,e
        ld (ix+D_FI),a
        ; row/col
        rrca
        rrca
        rrca
        and 7
        ld d,a          ; r
        ld a,e
        and 7
        ld c,a          ; c
        push de
        ld e,d
        ld d,0
        ld hl,rowtype
        add hl,de
        ld a,(hl)
        ld (ix+D_TY),a
        pop de
        ; x = 24c+24+SWAY-8
        ld a,c
        add a,a
        add a,c
        add a,a
        add a,a
        add a,a
        add a,16
        ld b,a
        ld a,(SWAY)
        add a,b
        ld (ix+D_XP),a
        ld (ix+D_XF),0
        ; y = (FY+2r)*8+4-8
        ld a,d
        add a,a
        ld b,a
        ld a,(FY)
        add a,b
        add a,a
        add a,a
        add a,a
        sub 4
        ld (ix+D_YP),a
        ld (ix+D_YF),0
        ld (ix+D_ST),1
        ld (ix+D_TM),0
        ld (ix+D_VY),36
        push de
        call rand               ; r41: aim somewhere within +-24 px of the pair
        pop de
        and 63
        sub 32
        sra a
        ld (ix+D_ANG),a
        ; vx away from player
        ld a,(PX)
        add a,7
        ld b,a
        ld a,(ix+D_XP)
        cp b
        ld a,224
        jr c,ld5
        ld a,32
ld5:    ld (ix+D_VX),a
        ; shots per dive (r57: 2 in waves 1-2, 3 after; were 1 and 2)
        ld a,(WAVE)
        cp 3
        ld a,2
        jr c,ld6
        ld a,3
ld6:    ld (ix+D_SH),a
        ld a,1
        ld (FDIRTY),a
        ld a,11
        jp snd

; HL += sext(A)*8
addvel: ld e,a
        rla
        sbc a,a
        ld d,a
        ex de,hl
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,de
        ret

; A = signed step toward (B target - C current) : returns +k/-k/0 in A, k in D
steer:  ld a,b
        cp c
        ld a,0
        ret z
        ld a,d
        ret nc
        neg
        ret

; clamp signed A to +-E
clamps: bit 7,a
        jr nz,cls1
        cp e
        ret c
        ld a,e
        ret
cls1:   ld d,a
        ld a,e
        neg
        cp d
        ld a,d
        ret c
        ret z
        ld a,e
        neg
        ret

; ---- divers ----
diverupd: ld iy,DIV
        ld b,4
du0:    push bc
        call du1
        pop bc
        ld de,16
        add iy,de
        djnz du0
        ret
du1:    ld a,(iy+D_ST)
        or a
        ret z
        cp 4
        jr nz,du2
        dec (iy+D_TM)
        ret nz
        ld (iy+D_ST),0
        ret
du2:    cp 2
        jp z,duret
        cp 3
        jp z,dudance
        ; ---- diving ----
        inc (iy+D_TM)
        ld a,(PKON)
        or a
        jr z,dud1
        ; steer to pick
        ld a,(PKX)
        sub 8
        ld b,a
        ld c,(iy+D_XP)
        ld d,4
        call steer
        add a,(iy+D_VX)
        ld e,56
        call clamps
        ld (iy+D_VX),a
        ld a,(PKY)
        sub 8
        ld b,a
        ld c,(iy+D_YP)
        ld d,4
        call steer
        add a,(iy+D_VY)
        ld e,56
        call clamps
        ld (iy+D_VY),a
        ; close? -> dance
        ld a,(PKX)
        sub 8
        sub (iy+D_XP)
        jr nc,dp_a
        neg
dp_a:   cp 12
        jp nc,dumove
        ld a,(PKY)
        sub 8
        sub (iy+D_YP)
        jr nc,dp_b
        neg
dp_b:   cp 10
        jp nc,dumove
        ld (iy+D_ST),3
        ld (iy+D_ANG),0
        ret
dud1:   ; accelerate upward (r41: slower in early waves)
        ld a,(WAVE)             ; r60: 50 + 2 x wave, at most 90 (r50: 40, 80)
        add a,a
        add a,50
        cp 90
        jr c,dud2
        ld a,90
dud2:   ld e,a
        ld a,(iy+D_VY)
        sub 3
        call clamps
        ld (iy+D_VY),a
        ; steer x toward player
        ld a,(iy+D_YP)          ; r41: no more steering once close
        ld b,a
        ld a,(PY)
        add a,56
        cp b
        jr nc,dud4
        ld a,(PX)
        add a,7
        add a,(iy+D_ANG)
        ld b,a
        ld c,(iy+D_XP)
        ld d,2                  ; r41: gentler homing
        ld a,(WAVE)
        cp 8                    ; r50: until wave 7
        jr c,dud2b
        ld d,3
dud2b:  ld a,(iy+D_TY)
        cp 1
        jr nz,dud3
        ld a,(iy+D_TM)
        and 32
        jr z,dud3
        ld d,5
dud3:   call steer
        add a,(iy+D_VX)
        ld e,56                 ; r60: sideways up to 1.75 px a frame (was 1.5)
        call clamps
        ld (iy+D_VX),a
dud4:
        ; fire
        ld a,(iy+D_SH)
        or a
        jr z,dumove
        ld a,(iy+D_YP)
        cp 212
        jr nc,dumove
        ld b,a
        ld a,(PY)
        add a,40
        cp b
        jr nc,dumove
        ld a,(WAVE)             ; r57: chance per frame, out of 128:
        cp 7                    ; 5 in waves 1-2, 3 in 3-6, 4 in 7-10, 5 after
        ld c,3
        jr c,duf1
        cp 11
        ld c,4
        jr c,duf1
        ld c,5
duf1:   ld a,(WAVE)
        cp 3
        jr nc,duf2
        ld c,5                  ; waves 1-2
duf2:   push bc
        call rand
        pop bc
        and 127
        cp c
        jr nc,dumove
        dec (iy+D_SH)
        call firebul
dumove: ld b,(iy+D_YP)
        push bc
        ld l,(iy+D_XF)
        ld h,(iy+D_XP)
        ld a,(iy+D_VX)
        call addvel
        ld a,h
        cp 232
        jr c,dum1
        ld h,0
        ld l,0
        jr dum2
dum1:   cp 209
        jr c,dum2
        ld h,208
dum2:   ld (iy+D_XF),l
        ld (iy+D_XP),h
        ld l,(iy+D_YF)
        ld h,(iy+D_YP)
        ld a,(iy+D_VY)
        call addvel
        ld (iy+D_YF),l
        ld (iy+D_YP),h
        pop bc
        ; wrapped off the top?
        ld a,(iy+D_VY)
        bit 7,a
        jr z,dum3
        ld a,h
        cp b
        jr c,dum3
        jr z,dum3
        ld (iy+D_ST),2
        ld (iy+D_YP),250
        ret
dum3:   ; collision with Keith / Mick
        jp diverhit

duret:  ; back to slot
        ld a,(iy+D_FI)
        ld e,a
        and 7
        ld c,a
        add a,a
        add a,c
        add a,a
        add a,a
        add a,a
        add a,16
        ld b,a
        ld a,(SWAY)
        add a,b
        ld b,a          ; target x
        ld a,e
        rrca
        rrca
        rrca
        and 7
        add a,a
        ld c,a
        ld a,(FY)
        add a,c
        cp 31
        ret nc
        add a,a
        add a,a
        add a,a
        sub 4
        ld c,a          ; target y
        ld a,(iy+D_XP)
        call approach2
        ld (iy+D_XP),a
        ld d,a
        ld a,b
        sub d
        jr nc,dr1
        neg
dr1:    ld e,a
        ld b,c
        ld a,(iy+D_YP)
        call approach2
        ld (iy+D_YP),a
        ld d,a
        ld a,b
        sub d
        jr nc,dr2
        neg
dr2:    or e
        cp 3
        ret nc
        ; home
        ld (iy+D_ST),0
        ld a,(iy+D_FI)
        ld e,a
        ld d,0
        ld hl,FORM
        add hl,de
        ld (hl),1
        ld a,1
        ld (FDIRTY),a
        ret
; A=current, B=target -> moves 2 toward
approach2: cp b
        ret z
        jr c,ap1
        dec a
        cp b
        ret z
        dec a
        ret
ap1:    inc a
        cp b
        ret z
        inc a
        ret

dudance: ld a,(PKON)
        or a
        jr nz,dd1
        ld (iy+D_ST),1
        ret
dd1:    push iy                 ; r43: odd slots circle the other way, wider
        pop hl
        ld a,l
        and 0x10
        ld (TMP2),a
        ld b,1
        jr z,dd2
        ld b,255
dd2:    ld a,(iy+D_ANG)
        add a,b
        ld (iy+D_ANG),a
        and 31
        ld e,a
        ld d,0
        ld hl,costab
        add hl,de
        ld a,(hl)
        call ddwide
        ld b,a
        ld a,(PKX)
        sub 8
        add a,b
        ld (iy+D_XP),a
        ld hl,sintab
        add hl,de
        ld a,(hl)
        call ddwide
        ld b,a
        ld a,(PKY)
        sub 8
        add a,b
        ld (iy+D_YP),a
        jp diverhit

; A = signed offset; x1.5 for the wider ring
ddwide: ld c,a
        ld a,(TMP2)
        or a
        ld a,c
        ret z
        sra a
        add a,c
        ret

; diver vs Keith/Mick
diverhit: ld a,(INV)
        or a
        ret nz
        ld a,(iy+D_YP)
        cp 240
        ret nc
        add a,8
        ld b,a
        ld a,(PY)
        add a,7
        sub b
        jr nc,dh2
        neg
dh2:    cp 9
        ret nc
        ld a,(iy+D_XP)
        add a,8
        ld b,a
        ld a,(KAL)
        or a
        jr z,dh3
        ld a,(PX)
        add a,8
        sub b
        jr nc,dh2a
        neg
dh2a:   cp 10
        jr nc,dh3
        call killdiver
        ld a,'K'
        jp hitpart
dh3:    ld a,(MAL)
        or a
        ret z
        ld a,(PX)
        add a,23
        sub b
        jr nc,dh3a
        neg
dh3a:   cp 10
        ret nc
        call killdiver
        ld a,'M'
        jp hitpart

; A = 'K' or 'M'
hitpart: cp 'K'
        jr nz,hp2
        ld a,(KAL)
        or a
        ret z
        xor a
        ld (KAL),a
        ld a,24
        ld (PEXK),a
        ld hl,s_kdown
        ld de,s_kdown2
        jr hp3
hp2:    ld a,(MAL)
        or a
        ret z
        xor a
        ld (MAL),a
        ld a,24
        ld (PEXM),a
        ld hl,s_mdown
        ld de,s_mdown2
hp3:    push hl
        push de
        ld a,3
        call snd
        pop de
        pop hl
        ld a,(KAL)
        ld b,a
        ld a,(MAL)
        or b
        jr z,hp4
        ld c,6
        push hl
        push de
        call clrrow
        ld c,7
        call clrrow
        ld c,8
        call clrrow
        pop de
        pop hl
        call message
        ld a,90
        ld (INV),a
        ret
hp4:    ; both down
        ld a,150
        ld (DEADT),a
        ld a,(LIVES)
        dec a
        ld (LIVES),a
        ret

; ---- enemy bullets ----
firebul: ld hl,EB
        ld b,8
fb1:    ld a,(hl)
        or a
        jr z,fb2
        ld de,8
        add hl,de
        djnz fb1
        ret
fb2:    push hl
        pop ix
        ld (ix+0),1
        ld a,(iy+D_XP)
        add a,8
        ld (ix+2),a
        ld (ix+1),0
        ld a,(iy+D_YP)
        ld (ix+4),a
        ld (ix+3),0
        ; vy
        ld a,(WAVE)
        add a,a
        add a,a
        ld b,a
        ld a,34                 ; r50: 34 + 4 x wave in every wave, at most 90
fb3:    add a,b
        jr c,fb3a
        cp 90
        jr c,fb4
fb3a:   ld a,90
fb4:    neg
        ld (ix+6),a
        ; vx toward player
        ld a,(PX)
        add a,15
        sub (ix+2)
        jr c,fbv1
        srl a
        srl a
        cp 24
        jr c,fbv2
        ld a,24
        jr fbv2
fbv1:   neg
        srl a
        srl a
        cp 24
        jr c,fbv1b
        ld a,24
fbv1b:  neg
fbv2:   ld (ix+5),a
        ; wardens spread from wave 3
        ld a,(iy+D_TY)
        cp 2
        ret nz
        ld a,(WAVE)
        cp 5                    ; r50: from wave 5 (was 3)
        ret c
        ld c,(ix+5)
        ld a,c
        add a,20
        call fbextra
        ld a,c
        sub 20
fbextra: push af
        ld hl,EB
        ld b,8
fbx1:   ld a,(hl)
        or a
        jr z,fbx2
        ld de,8
        add hl,de
        djnz fbx1
        pop af
        ret
fbx2:   push ix
        pop de
        ex de,hl
        push bc
        ld bc,8
        ldir
        pop bc
        pop af
        ld hl,-3
        add hl,de
        ld (hl),a
        ret

bulletupd: ld ix,EB
        ld hl,BULSH
        ld b,8
bu1:    push bc
        push hl
        ld a,(ix+0)
        or a
        jp z,buoff
        ld l,(ix+1)
        ld h,(ix+2)
        ld a,(ix+5)
        call addvel
        ld (ix+1),l
        ld (ix+2),h
        ld a,h
        cp 224
        jr nc,bukill
        ld l,(ix+3)
        ld h,(ix+4)
        ld a,(ix+6)
        call addvel
        ld (ix+3),l
        ld (ix+4),h
        ld a,h
        cp 12
        jr c,bukill
        cp 252
        jr nc,bukill
        ; hit test
        ld a,(INV)
        or a
        jr nz,budraw
        ld a,(PY)
        add a,7
        sub (ix+4)
        jr nc,bh1
        neg
bh1:    cp 6
        jr nc,budraw
        ld a,(KAL)
        or a
        jr z,bh2
        ld a,(PX)
        add a,8
        sub (ix+2)
        jr nc,bh1a
        neg
bh1a:   cp 5
        jr nc,bh2
        ld a,'K'
        call hitpart
        jr bukill
bh2:    ld a,(MAL)
        or a
        jr z,budraw
        ld a,(PX)
        add a,23
        sub (ix+2)
        jr nc,bh2a
        neg
bh2a:   cp 5
        jr nc,budraw
        ld a,'M'
        call hitpart
bukill: ld (ix+0),0
buoff:  pop hl
        ld (hl),0
        inc hl
        ld (hl),0
        inc hl
        ld (hl),0
        inc hl
        ld (hl),0
        inc hl
        jr bunx
budraw: pop hl
        ld (hl),0
        inc hl
        ld a,(ix+2)
        add a,16
        ld (hl),a
        inc hl
        ld (hl),0
        inc hl
        ld a,249
        sub (ix+4)
        ld (hl),a
        inc hl
bunx:   ld de,8
        add ix,de
        pop bc
        dec b
        jp nz,bu1
        ret

clearbullets: ld hl,EB
        ld de,EB+1
        ld bc,63
        ld (hl),0
        ldir
        ret

; ---- Crossfire Hurricane ----
houndupd: ld a,(HACT)
        or a
        jp nz,hu2
        ld a,(ENTERED)
        or a
        ret z
        ld a,(PSUB)
        or a
        ret nz
        ld a,(KAL)
        ld b,a
        ld a,(MAL)
        or b
        ret z
        ld hl,(LOIT)            ; r57: loitering (no fighter destroyed for 8 s)
        inc hl                  ; brings it out early
        ld (LOIT),hl
        ld de,LOITMAX
        or a
        sbc hl,de
        jr nc,hspawn
        ld hl,(WT)
        ld de,(HOUNDAT)
        or a
        sbc hl,de
        ret c
hspawn: ; spawn: send active divers home
        ld iy,DIV
        ld b,4
hs1:    ld a,(iy+D_ST)
        cp 1
        jr z,hs2
        cp 3
        jr nz,hs3
hs2:    ld (iy+D_ST),2
        ld (iy+D_YP),250
hs3:    ld de,16
        add iy,de
        djnz hs1
        ld a,1
        ld (HACT),a
        ld a,(PX)
        ld (HXP),a
        ld a,250
        ld (HYP),a
        xor a
        ld (HXF),a
        ld (HYF),a
        ld (HSEC),a
        ld (HSUB),a
        ld c,6
        call clrrow
        ld c,7
        call clrrow
        ld c,8
        call clrrow
        ld hl,s_cfh
        ld de,s_hunting
        call message
        call openexit
        ld a,7
        jp snd
hu2:    ld a,(HSUB)
        inc a
        ld (HSUB),a
        cp 60
        jr c,hu3
        xor a
        ld (HSUB),a
        ld a,(HSEC)
        inc a
        ld (HSEC),a
hu3:    ; speed
        ld a,(WAVE)
        add a,a
        add a,20
        ld b,a
        ld a,(HSEC)
        add a,b
        cp 100
        jr c,hu4
        ld a,100
hu4:    ld (TMP),a
        ; target
        ld a,(PKON)
        or a
        jr z,hu5
        ld a,(FRAME)            ; r43: circle the pick, wide and slow
        rrca
        rrca
        and 31
        ld e,a
        ld d,0
        ld hl,costab
        add hl,de
        ld a,(hl)
        add a,a
        ld b,a
        ld a,(PKX)
        sub 16
        add a,b
        ld b,a
        ld hl,sintab
        add hl,de
        ld a,(hl)
        add a,a
        ld c,a
        ld a,(PKY)
        sub 16
        add a,c
        ld c,a
        ld a,(TMP)              ; and lunge after it faster
        add a,a
        cp 120
        jr c,hu4b
        ld a,120
hu4b:   ld (TMP),a
        jr hu6
hu5:    ld a,(KAL)
        ld b,a
        ld a,(MAL)
        or b
        ret z
        ld a,(PX)
        sub 1
        ld b,a
        ld a,(PY)
        sub 9
        ld c,a
hu6:    ; vertical: toward C at speed TMP (1/32 px)
        ld a,(TMP)
        ld l,a
        ld h,0
        add hl,hl
        add hl,hl
        add hl,hl
        ex de,hl            ; DE = speed in 1/256 px
        ld a,(HYF)
        ld l,a
        ld a,(HYP)
        ld h,a
        cp c
        jr z,hu8
        jr c,hu7
        or a
        sbc hl,de           ; move up
        ld a,h
        cp c
        jr nc,hu7b
        ld h,c
        ld l,0
        jr hu7b
hu7:    add hl,de           ; move down
        ld a,h
        cp c
        jr c,hu7b
        ld h,c
        ld l,0
hu7b:   ld a,l
        ld (HYF),a
        ld a,h
        ld (HYP),a
hu8:    ; horizontal: 1 px per frame toward B (2 when chasing a pick)
        ld a,(PKON)
        or a
        jr z,hu8x
        ld a,(HXP)
        cp b
        jr z,hu9
        jr c,hu8y
        dec a
        jr hu8z
hu8y:   inc a
hu8z:   ld (HXP),a
hu8x:   ld a,(HXP)
        cp b
        jr z,hu9
        jr c,hu8a
        dec a
        jr hu8b
hu8a:   inc a
hu8b:   cp 190
        jr c,hu8c
        ld a,190
hu8c:   ld (HXP),a
hu9:    jp hu10                 ; r43: it no longer eats picks - it circles them
        ld a,(PKON)
        or a
        jr z,hu10
        ld a,(HXP)
        add a,16
        ld b,a
        ld a,(PKX)
        sub b
        jr nc,hu9a
        neg
hu9a:   cp 12
        jr nc,hu10
        ld a,(HYP)
        add a,16
        ld b,a
        ld a,(PKY)
        sub b
        jr nc,hu9b
        neg
hu9b:   cp 12
        jr nc,hu10
        ld ix,PROJ
        ld a,(ix+0)
        cp 3
        jr z,hu9c
        ld ix,PROJ+8
hu9c:   ld (ix+1),1
        ld a,14
        call snd
hu10:   ; catch Keith / Mick
        ld a,(HYP)
        add a,16
        ld b,a
        ld a,(PY)
        add a,7
        sub b
        jr nc,hu10a
        neg
hu10a:  cp 19
        ret nc
        ld a,(HXP)
        add a,16
        ld b,a
        ld a,(KAL)
        or a
        jr z,hu11
        ld a,(PX)
        add a,8
        sub b
        jr nc,hu10b
        neg
hu10b:  cp 20
        jr nc,hu11
        push bc
        xor a
        ld (INV),a
        ld a,'K'
        call hitpart
        pop bc
hu11:   ld a,(MAL)
        or a
        ret z
        ld a,(PX)
        add a,23
        sub b
        jr nc,hu11a
        neg
hu11a:  cp 20
        ret nc
        xor a
        ld (INV),a
        ld a,'M'
        jp hitpart


; ---- r40: escape tunnel (opens when the Crossfire Hurricane comes out) ----
openexit: call rand
        and 3
        cp 3
        jr nz,ox1
        ld a,1
ox1:    ld e,a
        ld d,0
        ld hl,exitcols
        add hl,de
        ld a,(hl)
        ld (EXITX),a
        ld a,1
        ld (EXITON),a
        ld c,2
        ld a,6
        jp setpal
closeexit: ld a,(EXITON)
        or a
        ret z
        xor a
        ld (EXITON),a
        ld c,2
        jp clrrow
exitchk: ld a,(EXITON)
        or a
        ret z
        ld a,(PSUB)
        or a
        ret nz
        ; flashing arrows on row 2
        ld a,(EXITX)
        ld b,a
        ld c,2
        call tileaddr
        ex de,hl
        ld a,(FRAME)
        and 8
        ld c,0x72
        jr z,ex1
        ld c,0
ex1:    ld b,4
ex2:    ld a,c
        call putde
        djnz ex2
        ; Keith & Mick flown into it?
        ld a,(KAL)
        ld b,a
        ld a,(MAL)
        or b
        ret z
        ld a,(PY)
        cp 27
        ret nc
        ld a,(EXITX)
        add a,a
        add a,a
        add a,a
        ld b,a                  ; left edge
        ld a,(PX)
        add a,15                ; centre of the pair
        sub b
        ret c
        cp 32
        ret nc
        ; escaped: next wave, no wave bonus
        call closeexit
        ld a,1
        ld (PSUB),a
        ld a,150
        ld (CLRT),a
        xor a
        ld (HACT),a
        call clearbullets
        ld hl,PROJ
        ld de,PROJ+1
        ld bc,15
        ld (hl),0
        ldir
        ld hl,DIV
        ld de,DIV+1
        ld bc,63
        ld (hl),0
        ldir
        ld hl,s_escaped
        ld de,s_nobonus
        call message
        ld a,17
        jp snd
exitcols: defb 3,12,21

; ---- heartbeat ----
heartbeat: ld a,(ENTERED)
        or a
        ret z
        ld a,(PSUB)
        or a
        ret nz
        ld a,(KAL)
        ld b,a
        ld a,(MAL)
        or b
        ret z
        ld a,(BEATT)
        dec a
        ld (BEATT),a
        ret nz
        ld a,(BEATHI)
        xor 1
        ld (BEATHI),a
        add a,5
        call snd
        ld a,(ALIVEN)
        srl a
        add a,8
        ld b,a
        ld a,(FY)
        sub 9
        add a,b
        ld b,a
        ld a,(HACT)
        or a
        jr z,hb1
        srl b
hb1:    ld a,(FRENZY)
        or a
        jr z,hb2
        srl b
hb2:    ld a,b
        cp 6
        jr nc,hb3
        ld a,6
hb3:    ld (BEATT),a
        ret

; ---- deaths, wave clear ----
checkstate: ld a,(DEADT)
        or a
        jr z,cs2
        dec a
        ld (DEADT),a
        ret nz
        ld a,(LIVES)
        or a
        jp z,gameover
        ld a,1
        ld (KAL),a
        ld (MAL),a
        ld a,150
        ld (INV),a
        ld hl,0                 ; r57
        ld (LOIT),hl
        ld a,96
        ld (PX),a
        ld a,30
        ld (PY),a
        call clearbullets
        ld hl,PROJ
        ld de,PROJ+1
        ld bc,15
        ld (hl),0
        ldir
        ld iy,DIV
        ld b,4
cs1:    ld a,(iy+D_ST)
        cp 1
        jr z,cs1a
        cp 3
        jr nz,cs1b
cs1a:   ld (iy+D_ST),2
        ld (iy+D_YP),250
cs1b:   ld de,16
        add iy,de
        djnz cs1
        call closeexit
        ld a,(HACT)
        or a
        ret z
        xor a
        ld (HACT),a
        ld hl,(HOUNDAT)
        ld de,480               ; r58: it returns 8 s after a lost ship (deadline is at least 10 s)
        or a
        sbc hl,de
        ld (WT),hl
        ret
cs2:    ld a,(PSUB)
        or a
        jr nz,cs4
        ld a,(ENTERED)
        or a
        ret z
        ld a,(ALIVEN)
        or a
        ret nz
        ld iy,DIV
        ld b,4
cs3:    ld a,(iy+D_ST)
        or a
        jr z,cs3a
        cp 4
        ret nz
cs3a:   ld de,16
        add iy,de
        djnz cs3
        ; wave cleared
        ld a,1
        ld (PSUB),a
        ld a,200
        ld (CLRT),a
        call closeexit
        xor a
        ld (HACT),a
        call clearbullets
        ld a,(WAVE)
        cp 10
        jr c,cs3b
        ld a,9
cs3b:   ld b,a
cs3c:   push bc
        ld de,0x1000
        call addsc
        pop bc
        djnz cs3c
        ld hl,(WT)
        ld de,(HOUNDAT)
        or a
        sbc hl,de
        jr nc,cs3d
        ld de,0x2000
        call addsc
cs3d:   ld hl,s_clear
        ld de,s_bonus
        call message
        ld a,8
        jp snd
cs4:    ld a,(CLRT)
        dec a
        ld (CLRT),a
        ret nz
        ld a,(WAVE)
        inc a
        ld (WAVE),a
        ld a,(WAVEBCD)
        add a,1
        daa
        ld (WAVEBCD),a
        ld a,(WAVE)             ; r53: after waves 2, 4, 6 ... an intermission
        and 1
        jp z,startwave
        jp startcut

; ---- sprite shadow ----
buildspr: ld ix,SPRSH
        ld a,(KAL)
        ld b,a
        ld a,(PEXK)
        ld c,a
        ld a,(PX)
        add a,16
        ld d,a
        ld e,32
        call bspart
        ld ix,SPRSH+4
        ld a,(MAL)
        ld b,a
        ld a,(PEXM)
        ld c,a
        ld a,(PX)
        add a,31
        ld d,a
        ld e,33
        call bspart
        ld iy,PROJ
        ld ix,SPRSH+8
        call bsproj
        ld iy,PROJ+8
        ld ix,SPRSH+12
        call bsproj
        ld ix,SPRSH+16
        ld a,(HACT)
        or a
        jr nz,bshound
        ld iy,DIV
        ld b,4
bsd1:   push bc
        call bsdiv
        pop bc
        ld de,16
        add iy,de
        ld de,4
        add ix,de
        djnz bsd1
        ret
bshound: ld a,(HYP)
        cp 232
        jr c,bsh1
        ld b,16
bsh0:   ld (ix+0),0
        inc ix
        djnz bsh0
        ret
bsh1:   call houndcodes
        ld a,(HXP)
        add a,16
        ld d,a
        ld a,(HYP)
        ld e,a
        ld hl,HCODES
        ld (ix+0),d             ; top left
        ld a,(hl)
        ld (ix+1),a
        ld (ix+2),4
        ld (ix+3),e
        inc hl
        ld a,d                  ; top right
        add a,16
        ld (ix+4),a
        ld a,(hl)
        ld (ix+5),a
        ld (ix+6),4
        ld (ix+7),e
        inc hl
        ld a,e
        add a,16
        ld e,a
        ld (ix+8),d             ; bottom left
        ld a,(hl)
        ld (ix+9),a
        ld (ix+10),4
        ld (ix+11),e
        inc hl
        ld a,d                  ; bottom right
        add a,16
        ld (ix+12),a
        ld a,(hl)
        ld (ix+13),a
        ld (ix+14),4
        ld (ix+15),e
        ret

; r61: the Hurricane spins - two drawings, each also shown turned half way
; round (both flip bits), give four steps of a three-armed spiral's turn.
; HCODES = codes for top left, top right, bottom left, bottom right.
houndcodes: ld a,(FRAME)
        rrca
        rrca
        rrca
        and 3                   ; a new step every 8 frames
        ld hl,hcodetab
        add a,a
        add a,a
        add a,l
        ld l,a
        jr nc,hc1
        inc h
hc1:    ld de,HCODES
        ld bc,4
        ldir
        ret
hcodetab: defb 46,47,48,49, 50,51,52,53
        defb 49+0xc0,48+0xc0,47+0xc0,46+0xc0, 53+0xc0,52+0xc0,51+0xc0,50+0xc0

; B=alive C=explosion timer D=x E=code
bspart: ld a,(GSTATE)
        cp ST_PLAY
        jr nz,bsp_h
        ld a,b
        or a
        jr z,bsp2
        ld a,(INV)
        or a
        jr z,bsp1
        ld a,(FRAME)
        and 4
        jr nz,bsp_h
bsp1:   ld (ix+0),d
        ld (ix+1),e
        ld (ix+2),0
        ld a,(PY)
        ld (ix+3),a
        ret
bsp2:   ld a,c
        or a
        jr z,bsp_h
        ld (ix+0),d
        and 4
        ld a,43
        jr z,bsp3
        ld a,44
bsp3:   ld (ix+1),a
        ld (ix+2),6
        ld a,(PY)
        ld (ix+3),a
        ret
bsp_h:  xor a
        ld (ix+0),a
        ld (ix+1),a
        ld (ix+3),a
        ret

bsproj: ld a,(iy+0)
        or a
        jr z,bsp_h
        ld b,40
        ld c,7
        cp 3
        jr c,bspj1
        jr nz,bspj0
        ld c,6
        ld a,(FRAME)
        and 8
        ld b,41
        jr z,bspj1
        ld b,42
        jr bspj1
bspj0:  ld c,6
        cp 5
        ld b,45
        jr z,bspj1
        ld a,(iy+1)
        cp 8
        ld b,43
        jr nc,bspj1
        ld b,44
bspj1:  ld a,(iy+2)
        add a,16
        ld (ix+0),a
        ld (ix+1),b
        ld (ix+2),c
        ld a,(iy+3)
        ld (ix+3),a
        ret

bsdiv:  ld a,(iy+D_ST)
        or a
        jr z,bsp_h
        cp 4
        jr nz,bsdv1
        ld a,(iy+D_TM)
        and 4
        ld b,43
        jr z,bsdv0
        ld b,44
bsdv0:  ld c,6
        jr bsdv2
bsdv1:  ld a,(iy+D_YP)
        cp 236
        jr nc,bsp_h
        ld a,(iy+D_TY)
        ld c,a
        inc c
        add a,a
        add a,34
        ld b,a
        ld a,(ANIM)
        add a,b
        ld b,a
bsdv2:  ld a,(iy+D_XP)
        add a,16
        ld (ix+0),a
        ld (ix+1),b
        ld (ix+2),c
        ld a,(iy+D_YP)
        ld (ix+3),a
        ret

; ---------------- GAME OVER ----------------
gameover: ld a,ST_OVER
        ld (GSTATE),a
        ld hl,0
        ld (STIMER),hl
        xor a
        ld (HACT),a
        ld a,40
        ld (FY),a
        call clearbullets
        call clrsprites
        ld hl,BULSH
        ld b,32
go1:    ld (hl),0
        inc hl
        djnz go1
        call clrplay
        ld a,5
        call setallpal
        ld c,0
        ld a,2
        call setpal
        ld c,14
        call setpal
        ld hl,s_over
        jp print

doover: call drawhud
        call drawbot
        ld hl,(STIMER)
        inc hl
        ld (STIMER),hl
        ld a,l
        cp 200
        ret nz
        ; qualifies?
        ld a,(SCORE)
        ld b,a
        ld a,(SCORE+1)
        or b
        ld b,a
        ld a,(SCORE+2)
        or b
        jr z,dov1
        ld hl,HSTAB+63
        ld de,SCORE
        call cmp3
        jp c,toentry
dov1:   jp totitleb

totitleb: call totitle
        ld a,1
        ld (TPAGE),a
        jp drawtitle

; ---------------- INITIALS ----------------
toentry: ld a,ST_ENTRY
        ld (GSTATE),a
        xor a
        ld (ENTL),a
        ld (ENTL+1),a
        ld (ENTL+2),a
        ld (ENTP),a
        ld (ENTR),a
        ld a,60
        ld (ENTLK),a
        ld hl,1800
        ld (ENTT),hl
        call clrplay
        ld a,5
        call setallpal
        ld c,0
        ld a,2
        call setpal
        ld c,8
        ld a,6
        call setpal
        ld c,16
        call setpal
        ld c,12
        ld a,0
        call setpal
        ld hl,s_great
        call print
        ld hl,s_enter
        call print
        ld hl,s_e1
        call print
        ld hl,s_e2
        call print
        ld hl,s_e3
        call print
        ld hl,s_time
        call print
        ld hl,SCORE
        ld bc,0x0b0a
        jp drawbcd

doentry: call drawhud
        call drawentry
        ld a,(ENTLK)
        or a
        jr z,de1
        dec a
        ld (ENTLK),a
        ret
de1:    ld hl,(ENTT)
        dec hl
        ld (ENTT),hl
        ld a,h
        or l
        jp z,finishentry
        ; up / down with repeat
        ld a,(INNOW)
        and 0x0c
        jr nz,de2
        xor a
        ld (ENTR),a
        jr de4
de2:    ld a,(ENTR)
        or a
        jr z,de3
        dec a
        ld (ENTR),a
        jr nz,de4
        ld a,6
        ld (ENTR),a
        jr de3b
de3:    ld a,20
        ld (ENTR),a
de3b:   ld hl,ENTL
        ld a,(ENTP)
        ld e,a
        ld d,0
        add hl,de
        ld a,(INNOW)
        bit 2,a
        ld a,(hl)
        jr z,de3c
        inc a
        cp 28
        jr c,de3d
        xor a
        jr de3d
de3c:   or a
        jr nz,de3e
        ld a,28
de3e:   dec a
de3d:   ld (hl),a
        ld a,15
        call snd
de4:    ld a,(INEDGE)
        and 0x12            ; right or fire
        jr z,de5
        ld a,(ENTP)
        cp 2
        jp z,finishentry
        inc a
        ld (ENTP),a
        ld a,15
        call snd
de5:    ld a,(INEDGE)
        and 0x21            ; left or pick
        ret z
        ld a,(ENTP)
        or a
        ret z
        dec a
        ld (ENTP),a
        ret

drawentry: ld b,0
dre1:   push bc
        ld a,b
        add a,a
        add a,11
        ld c,b
        ld b,a
        push bc
        ld c,16
        call tileaddr
        pop bc
        push hl
        ld hl,ENTL
        ld e,c
        ld d,0
        add hl,de
        ld a,(hl)
        ld e,a
        ld hl,entchars
        add hl,de
        ld a,(hl)
        pop hl
        ld d,a
        ld a,(ENTP)
        cp c
        jr nz,dre2
        ld a,(FRAME)
        and 16
        jr z,dre2
        ld d,0
dre2:   ld (hl),d
        ; underline row 17
        inc hl
        ld a,(ENTP)
        cp c
        ld a,'-'
        jr z,dre3
        xor a
dre3:   ld (hl),a
        pop bc
        inc b
        ld a,b
        cp 3
        jr nz,dre1
        ; seconds left
        ld hl,(ENTT)
        ld c,0
dre4:   ld de,60
        or a
        sbc hl,de
        jr c,dre5
        inc c
        jr dre4
dre5:   ld a,c
        ld b,0
dre6:   cp 10
        jr c,dre7
        sub 10
        inc b
        jr dre6
dre7:   ld c,a
        ld a,b
        rlca
        rlca
        rlca
        rlca
        or c
        push af
        ld bc,0x0f1c
        call tileaddr
        ex de,hl
        pop af
        jp bcd2s

finishentry: ; find rank
        ld ix,HSTAB
        ld b,0
fe1:    push bc
        push ix
        pop hl
        ld de,SCORE
        call cmp3
        pop bc
        jr c,fe2
        ld de,7
        add ix,de
        inc b
        ld a,b
        cp 10
        jr nz,fe1
        jp totitleb
fe2:    ; shift entries b..8 down one
        ld a,9
        sub b
        jr z,fe4
        ld c,a
        ld hl,0
        ld de,7
fe3:    add hl,de
        dec c
        jr nz,fe3
        push bc
        ld b,h
        ld c,l
        ld hl,HSTAB+62
        ld de,HSTAB+69
        lddr
        pop bc
fe4:    ld a,(SCORE)
        ld (ix+0),a
        ld a,(SCORE+1)
        ld (ix+1),a
        ld a,(SCORE+2)
        ld (ix+2),a
        ld hl,ENTL
        ld de,entchars
        ld a,(hl)
        call fech
        ld (ix+3),a
        inc hl
        ld a,(hl)
        call fech
        ld (ix+4),a
        inc hl
        ld a,(hl)
        call fech
        ld (ix+5),a
        ld a,(WAVEBCD)
        ld (ix+6),a
        ld a,b
        inc a
        push af
        call totitleb
        pop af
        ld (NEWRANK),a
        ld a,8
        jp snd
fech:   push hl
        ld l,a
        ld h,0
        add hl,de
        ld a,(hl)
        pop hl
        ret

; ---------------- data ----------------
rowtype: defb 0,0,1,1,2
fpts:   defb 0x30,0x50,0x80
dpts:   defb 0x60,0x00, 0x00,0x01, 0x60,0x01
costab: defb 13,13,12,11,9,7,5,3,0,-3,-5,-7,-9,-11,-12,-13
        defb -13,-13,-12,-11,-9,-7,-5,-3,0,3,5,7,9,11,12,13
sintab: defb 0,2,3,5,6,7,8,9,9,9,8,7,6,5,3,2
        defb 0,-2,-3,-5,-6,-7,-8,-9,-9,-9,-8,-7,-6,-5,-3,-2
entchars: defm "ABCDEFGHIJKLMNOPQRSTUVWXYZ ."
defhs:  defb 0x02,0x00,0x00,"KEI",0x06
        defb 0x01,0x80,0x00,"MIC",0x06
        defb 0x01,0x60,0x00,"ARC",0x05
        defb 0x01,0x40,0x00,"ZAP",0x05
        defb 0x01,0x20,0x00,"ACE",0x04
        defb 0x01,0x00,0x00,"JET",0x04
        defb 0x00,0x80,0x00,"RAD",0x03
        defb 0x00,0x60,0x00,"SKY",0x03
        defb 0x00,0x40,0x00,"OXO",0x02
        defb 0x00,0x20,0x00,"EXL",0x02
        include "logomap.inc"
        include "cutscenes.inc"
houndtitle: defb 48,46,4,164, 64,47,4,164, 48,48,4,180, 64,49,4,180

s_1up:  defb 2,0,"1UP",0
s_hisc: defb 9,0,"HIGH SCORE",0
s_free: defb 9,30,"FREE PLAY",0
s_km:   defb 12,9,"KEITH & MICK",0
s_formdive: defb 13,12,"FORM  DIVE",0
s_r1:   defb 14,14,"30    60",0
s_r2:   defb 14,16,"50   100",0
s_r3:   defb 14,18,"80   160",0
s_cf1:  defb 10,20,"CROSSFIRE",0
s_cf2:  defb 10,22,"HURRICANE",0
s_cf3:  defb 10,24,"CANNOT DIE",0
s_copy: defb 1,26,"(C) 2026 TOMSERVO GPL-3.0+",0   ; r62: Exile is GPL-3.0-or-later
s_press: defb 8,28,"PRESS START",0
s_pressb: defb 8,28,"           ",0
s_top10: defb 7,9,"TOP 10 EXILES",0
s_over: defb 9,14,"GAME OVER",0
s_great: defb 8,8,"GREAT SCORE!",0
s_enter: defb 4,12,"ENTER YOUR INITIALS",0
s_e1:   defb 6,21,"UP/DOWN  LETTER",0
s_e2:   defb 6,23,"FIRE     NEXT",0
s_e3:   defb 6,25,"PICK     BACK",0
s_time: defb 10,28,"TIME",0
s_wave: defb "WAVE   ",0
s_coming: defb "THEY ARE COMING",0
s_surr: defb "SURROUNDED!",0
s_kdown: defb "KEITH IS DOWN!",0
s_kdown2: defb "NO MORE PICKS",0
s_mdown: defb "MICK IS DOWN!",0
s_mdown2: defb "KEITH FIGHTS ON",0
s_cfh:  defb "CROSSFIRE HURRICANE",0
s_hunting: defb "IS HUNTING YOU",0
s_clear: defb "WAVE CLEARED!",0
s_bonus: defb "BONUS POINTS",0
s_escaped: defb "ESCAPED!",0
s_nobonus: defb "NO WAVE BONUS",0
endcode:
