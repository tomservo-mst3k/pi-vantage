; TKO Tommy - an original boxing game for 1943 hardware
; NB: GNU z80asm reads a name like "B_X" as register B, so no names here start with a register letter and an underscore.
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
;
; Main CPU.  Tommy (seen from behind) against Brutus Kane over three
; 30-second rounds.  Brutus winds up before every punch (a tell); dodge,
; duck, block with your guard of punches, and counter.  A punch to the face
; during his wind-up stops it and earns a star; B1+B2 spends a star on a
; big punch.  Knock him down three times, or keep him down for ten.

IN0:    equ 0c000h              ; start 1 (bit 0), coin (bit 7); active low
IN1:    equ 0c001h              ; right, left, down, up, B1, B2 (bits 0-5)
DSW1:   equ 0c003h              ; difficulty (bits 0-1), free play (2), attract sound (3)
SNDL:   equ 0c800h
CTRL:   equ 0c804h              ; 80h = text layer on
VRAM:   equ 0d000h
SCRFG:  equ 0d800h
SCRBG:  equ 0d803h
LAYERS: equ 0d806h              ; 20h background, 40h sprites
SPRAM:  equ 0f000h

; joystick bits (after inverting)
J_R:    equ 01h
J_L:    equ 02h
J_D:    equ 04h
J_U:    equ 08h
J_B1:   equ 10h
J_B2:   equ 20h
J_SEL:  equ 40h                 ; the coin button, as SELECT: held for a super punch

; game states
G_TITLE: equ 0
G_INTRO: equ 1
G_FIGHT: equ 2
G_BDOWN: equ 3
G_TDOWN: equ 4
G_RNDEND: equ 5
G_RESULT: equ 6
G_CARD: equ 7
G_CHAMP: equ 8
G_ENTRY: equ 9

; Tommy's states
T_IDLE: equ 0
T_DODGEL: equ 1
T_DODGER: equ 2
T_DUCK: equ 3
T_PUNCH: equ 4
T_HIT:  equ 5
T_SUPER: equ 6
T_DOWN: equ 7
T_WIN:  equ 8
T_CHARGE: equ 9                 ; powering up a super punch
FULL:   equ 48                  ; frames of charging for a super punch

; Brutus's states
BS_GUARD: equ 0
BS_TELL: equ 1
BS_ATTACK: equ 2
BS_OPEN: equ 3
BS_HIT:  equ 4
BS_STUN: equ 5
BS_DOWN: equ 6
BS_CHEER: equ 7
BS_BLOCKF: equ 8
BS_TAUNT: equ 9                 ; showing off: wide open

; opponent frames, in the order build.py writes the OPFn tables
FX_GUARD: equ 0
FX_LOW: equ 1
FX_TELLHOOK: equ 2
FX_TELLHOOKL: equ 3
FX_HOOK: equ 4
FX_HOOKL: equ 5
FX_TELLUPPER: equ 6
FX_UPPER: equ 7
FX_JAB: equ 8
FX_HITFACE: equ 9
FX_HITBODY: equ 10
FX_DIZZY: equ 11
FX_CHEER: equ 12
FX_DOWN: equ 13

; an opponent record (IY points at the current one all game)
OP_NAME: equ 0                  ; 2: name, for the scoreboard
OP_NICK: equ 2                  ; 2: nickname
OP_FRAMES: equ 4                ; 2: frame table
OP_TIP1: equ 6                  ; 2: two lines of advice on the bout card
OP_TIP2: equ 8
OP_TELL: equ 10                 ; 4: wind-up frames: hook from his right, from his left, uppercut, jab
OP_DMG: equ 14                  ; 4: damage of each
OP_MIX: equ 18                  ; 3: attack choice out of 16: below [0] hook R, [1] hook L, [2] uppercut, else jab
OP_PACE: equ 21                 ; frames between attacks, at least (plus 0-31)
OP_OPEN: equ 22                 ; frames he stays open after a miss
OP_TOUGH: equ 23                ; added to every punch that lands on him, signed (each still does 1 or more)
OP_FLAGS: equ 24                ; the OF_ abilities below
OP_GETUP: equ 25                ; count he gets up at after his first knockdown
OP_BOB: equ 26                  ; FRAME mask: the guard bounce changes when FRAME and this is non-zero (speed)
OP_BOBY: equ 27                 ; how far it moves him down
OP_SWAY: equ 28                 ; and across
OP_FACEY: equ 29                ; his face's height against Brutus's (signed)
OP_RECOVER: equ 30              ; frames a punch takes from start to finish (Brutus 16)
OP_COL: equ 31                  ; 0, or 1 + the colour group to draw his body in (made-up opponents)
OP_EVADE: equ 32                ; out of 16: a punch thrown into his guard that he sways away from
OP_READ: equ 33                 ; out of 16: a punch he sees coming and moves his guard to cover
OP_STEP: equ 34                 ; frames between his steps around the ring (1 = quickest)
OP_RANGE: equ 35                ; how far across the ring he'll move either way
OP_TACTIC: equ 36               ; his game plan: TC_ below
OP_SIZE: equ 37

TC_SHOW: equ 0                  ; the showboat: a set routine, stops to show off, backs away when hurt
TC_RUN: equ 1                   ; hit and run: bursts of punches, then dances off to the far side
TC_PRESS: equ 2                 ; pressure: walks you down, hooks both sides, then the uppercut
TC_COUNTER: equ 3               ; the counter-puncher: waits, reads you, answers with uppercuts

OF_FEINT: equ 01h               ; fakes his hooks: switches sides half way through the wind-up
OF_COMBO: equ 02h               ; a jab is followed straight away by a quick hook
OF_ARMOUR: equ 04h              ; body punches chip his guard for one health unit
OF_RAGE: equ 08h                ; winds up faster once he's below half strength
OF_TAUNT: equ 10h               ; now and then stops to show off
OF_SLIP: equ 20h                ; slips one punch in three while guarding
OF_FLURRY: equ 40h              ; a hook can be followed by a hook from the other side
OF_COUNTER: equ 80h             ; a blocked punch can bring an instant jab back

; sounds
SND_HIT: equ 1
SND_BLOCK: equ 2
SND_WHOOSH: equ 3
SND_BELL: equ 4
SND_CHEER: equ 5
SND_BIG: equ 6
SND_COUNT: equ 7
SND_COIN: equ 8

DEBUG:  equ 0
AUTOPLAY: equ 0                 ; 1: the computer plays every game (testing)
ROUNDSECS: equ 30
TX0:    equ 96                  ; Tommy's place on screen (top left of his frame)
TY0:    equ 143                 ; (his frame is 32 x 112, head to boots, with room above for long punches;
                                ; a sprite row can start no lower than 239)
LIFTHI: equ 16                  ; how far he springs up throwing a punch at the face
LIFTLO: equ 10                   ;   and at the body
BX0:    equ 72                  ; Brutus's
BY0:    equ 90                  ; low enough that Tommy reaches his belly and chest, not his trunks
MSGY:   equ 15                  ; text row for messages

; ---- RAM (e000-e7ff) ----
VBL:    equ 0e000h
FRAME:  equ 0e001h
INP:    equ 0e002h              ; joystick now
INE:    equ 0e003h              ; joystick pressed this frame
SYSP:   equ 0e004h
SYSE:   equ 0e005h
GSTATE: equ 0e006h
GTIM:   equ 0e007h              ; 2 bytes
CREDITS: equ 0e009h
ROUND:  equ 0e00ah
CLKS:   equ 0e00bh              ; seconds left
CLKF:   equ 0e00ch              ; frames into the second
SCORE:  equ 0e00dh              ; 3 bytes BCD, low first
STARS:  equ 0e010h
SEED:   equ 0e011h              ; 2 bytes
DIFF:   equ 0e013h              ; 0 easy .. 3 very hard
TST:    equ 0e014h
TTIM:   equ 0e015h
THP:    equ 0e016h
TDOWNS: equ 0e017h
TSIDE:  equ 0e018h              ; punch: 0 left (B2), 1 right (B1)
THIGH:  equ 0e019h              ; punch: 1 = to the face
TMASH:  equ 0e01ah
BST:    equ 0e01bh
BTIM:   equ 0e01ch
BATK:   equ 0e01dh              ; 0 hook from the left, 1 from the right, 2 uppercut, 3 jab
BHP:    equ 0e01eh
BDOWNS: equ 0e01fh
BGUARD: equ 0e020h              ; 0 high, 1 low
BGTIM:  equ 0e021h
BFLASH: equ 0e022h
BRET:   equ 0e023h              ; state to go back to after a hit
BRETT:  equ 0e024h              ; and its time
BCOMBO: equ 0e025h
BMISS:  equ 0e026h
BHITHI: equ 0e027h
BDIZZY: equ 0e028h
FXT:    equ 0e029h              ; effect: 1 pow, 2 block
FXTIM:  equ 0e02ah
FXX:    equ 0e02bh
FXY:    equ 0e02ch
COUNT:  equ 0e02dh
CNTTIM: equ 0e02eh
GETUP:  equ 0e02fh
MASHNEED: equ 0e030h
WINNER: equ 0e031h              ; 1 Tommy, 2 Brutus
HOW:    equ 0e032h              ; 0 K.O., 1 T.K.O., 2 points
CADD:   equ 0e033h
TCOL:   equ 0e034h
SQ:     equ 0e035h              ; sound queue, 8 bytes
SQH:    equ 0e03dh
SQT:    equ 0e03eh
SPHASE: equ 0e03fh
OLDEND: equ 0e040h              ; 2 bytes: end of last frame's sprites
MSGTIM: equ 0e042h
SHAKE:  equ 0e043h
DEMO:   equ 0e044h              ; 1 = the attract-mode demo bout
AIPREV: equ 0e045h
AIT:    equ 0e046h
EXCITE: equ 0e047h              ; frames the crowd stays on its feet
BFEINT: equ 0e048h              ; a fake: BTIM at which the wind-up switches hands
BCHAIN: equ 0e049h              ; 1 once a combo has followed
OPPNUM: equ 0e04ah              ; 0-3: which opponent
BSLIP:  equ 0e04bh              ; frames left of a slip
BHITS:  equ 0e05dh              ; clean hits in a row while he's open
OPX:    equ 0e0a0h              ; where the opponent is in the ring: across (signed, 0 = facing Tommy)
OPY:    equ 0e0a1h              ;   and in or out (signed: more is nearer Tommy, lower on the screen)
OTX:    equ 0e0a2h              ; where he's heading
OTY:    equ 0e0a3h
OMOVE:  equ 0e0a4h              ; frames to his next step
CHARGE: equ 0e0a5h              ; super punch: how charged (FULL = ready)
CHMODE: equ 0e0a6h              ;   1 charging on SELECT, 0 on button 1 alone
CHSTAR: equ 0e0a7h              ;   1 if a star made it ready at once
BPAT:   equ 0e0a8h              ; where he is in his routine
BBURST: equ 0e0a9h              ; punches left in a hit-and-run burst
TRDOWNS: equ 0e0abh             ; Tommy's knockdowns this round: three in one round is a T.K.O.
LAP:    equ 0e0aah              ; laps of 4 bouts done: everyone gets more aggressive each lap
TBMODE: equ 0e04ch              ; 1 while the trackball is in charge of Tommy
TBX:    equ 0e04dh              ; trackball position: across, -28 to 28
TBY:    equ 0e04eh              ;   and down, -14 (leaning in) to 16 (crouched)
TBOLDX: equ 0e04fh              ; last counter readings
TBOLDY: equ 0e050h
TBIDLE: equ 0e051h              ; frames since the ball last moved
TALT:   equ 0e052h              ; the hand the next centred punch uses
HOLD:   equ 0e053h              ; frames button 1 has been held
SPIN:   equ 0e054h              ; ball travel, for getting up
PRBASE: equ 0e055h              ; 128: text without its black box (the title page)
TPAGE:  equ 0e056h              ; title page: 0 instructions, 1 high scores
CREPL:  equ 0e057h              ; non-zero: draw sprites in colour group CREPL-1
TBDY:   equ 0e058h              ; trackball movement down this frame
TBACC:  equ 0e059h              ; and added up, for picking letters
ENTPOS: equ 0e05ah              ; initials: the table entry being written
ENTCH:  equ 0e05bh              ;   which of its 3 letters
ENTTIM: equ 0e05ch              ;   2 bytes: time left
GLEV:   equ 0e05eh              ; a made-up opponent's level: 1 for bout 5, 2 for bout 6...
GBODY:  equ 0e05fh              ; and whose body he has
GENREC: equ 0e060h              ; a made-up opponent's record (OP_SIZE bytes)
GENNAME: equ 0e0c0h             ; and the name, up to 24 letters and ff
TJUDGE: equ 0e0b0h
BJUDGE: equ 0e0b2h
HSTAB:  equ 0e100h              ; high scores: 10 x 7 = score (3 BCD, high first), initials (3 ASCII), bout (BCD)
TBALLX: equ 0c005h              ; trackball counters (pi-VAntAGE's TKO Tommy board)
TBALLY: equ 0c006h

        org 0
        di
        jp start
        defs 38h-$
        push af                 ; once a frame
        ld a,1
        ld (VBL),a
        ld a,(FRAME)
        inc a
        ld (FRAME),a
        pop af
        ei
        reti
        defs 100h-$

start:  ld sp,0f000h
        im 1
        ld hl,0e000h            ; clear RAM
        ld de,0e001h
        ld bc,07ffh
        ld (hl),0
        ldir
        ld hl,SPRAM             ; no sprites
        ld de,SPRAM+1
        ld bc,0fffh
        ld (hl),0
        ldir
        ld hl,SPRAM
        ld (OLDEND),hl
        ld a,80h
        ld (CTRL),a
        xor a
        ld (SCRFG),a
        ld (SCRFG+1),a
        ld (SCRFG+2),a
        ld (SCRBG),a
        ld (SCRBG+1),a
        ld a,70h                ; the arena, the crowd and the sprites
        ld (LAYERS),a
        ld hl,1234h
        ld (SEED),hl
        call clstext
        ld hl,hsdef             ; the default high scores (the emulator then loads the saved ones)
        ld de,HSTAB
        ld bc,70
        ldir
        ld a,(TBALLX)
        ld (TBOLDX),a
        ld a,(TBALLY)
        ld (TBOLDY),a
        xor a
        call setopp
        call to_title
        ei

main:   ld a,(VBL)
        or a
        jr z,main
        xor a
        ld (VBL),a
        call rand               ; keep the dice rolling
        call readin
        call tball
        call coins
        ld a,(DEMO)
        or a
        jr z,mn1
        ld a,(SYSE)             ; a coin or START ends the demo
        and 81h
        jr z,mn1
        call to_title
mn1:
        ld a,(GSTATE)           ; the title page's text has no box
        cp G_TITLE
        ld a,0
        jr nz,mn2
        ld a,128
mn2:    ld (PRBASE),a
        ld a,(GSTATE)
        ld hl,states
        call jumptab
        call crowd
        call drawall
        call sndflush
        jr main

states: dw st_title,st_intro,st_fight,st_bdown,st_tdown,st_rndend,st_result,st_card,st_champ,st_entry

; jump to entry a of the table at hl
jumptab: add a,a
        ld e,a
        ld d,0
        add hl,de
        ld e,(hl)
        inc hl
        ld d,(hl)
        ex de,hl
        jp (hl)

; ---- the crowd: frame k of the second tile layer is map rows 8k to 8k+7,
;      picked with its scroll.  0-1 watching, 2-3 on their feet ----
crowd:  ld a,(GSTATE)            ; the title page: the logo instead of the crowd
        cp G_TITLE
        jr nz,cw0
        ld a,(FRAME)
        and 10h
        ld a,4
        jr z,cw2
        inc a
        jr cw2
cw0:    cp G_CARD               ; screens of text: the crowd dimmed behind the words
        jr z,cw0a
        cp G_ENTRY
        jr z,cw0a
        cp G_CHAMP
        jr nz,cw0b
cw0a:   ld a,(EXCITE)
        or a
        jr z,cw0c
        dec a
        ld (EXCITE),a
        ld a,7
        jr cw2
cw0c:   ld a,6
        jr cw2
cw0b:   ld a,(EXCITE)
        or a
        jr z,cw1
        dec a
        ld (EXCITE),a
        ld a,(FRAME)
        and 08h
        ld a,2
        jr z,cw2
        inc a
        jr cw2
cw1:    ld a,(FRAME)
        and 20h
        ld a,0
        jr z,cw2
        inc a
cw2:    ld (SCRFG+1),a
        xor a
        ld (SCRFG),a
        ld (SCRFG+2),a
        ret

; the crowd gets up for a while: a = frames (never shortens)
cheer:  ld b,a
        ld a,(EXCITE)
        cp b
        ret nc
        ld a,b
        ld (EXCITE),a
        ret

; ---- input ----
readin: ld a,(IN1)
        cpl
        and 3fh
        ld b,a
        ld a,(IN0)              ; the coin button doubles as SELECT
        rla
        jr c,rdi1
        set 6,b
rdi1:
        ld a,(DEMO)
        or AUTOPLAY
        call nz,aiplay          ; b = the computer's joystick
        ld a,(INP)
        cpl
        and b
        ld (INE),a
        ld a,b
        ld (INP),a
        ld a,(IN0)
        cpl
        ld b,a
        ld a,(SYSP)
        cpl
        and b
        ld (SYSE),a
        ld a,b
        ld (SYSP),a
        ret

coins:  ld a,(SYSE)
        bit 7,a
        ret z
        ld a,(DEMO)             ; in a game, the coin button is SELECT (the super punch),
        or a                    ; so coins only count on the title and initials pages
        jr nz,coins0
        ld a,(GSTATE)
        or a
        jr z,coins0
        cp G_ENTRY
        ret nz
coins0:
        ld a,(CREDITS)
        cp 9
        jr nc,coins1
        inc a
        ld (CREDITS),a
coins1: ld a,SND_COIN
        jp sndq

freeplay: ld a,(DSW1)            ; nz = free play
        and 04h
        ret

; ---- random: 16-bit xorshift, a = low byte ----
rand:   ld hl,(SEED)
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
        ld (SEED),hl
        ld a,l
        ret

; ---- sound: a queue, one command a frame, then 0 ----
sndq:   push hl
        ld l,a
        ld a,(DEMO)
        or a
        jr z,sq0
        ld a,(DSW1)
        and 08h
        jr nz,sq0
        pop hl
        ret
sq0:    ld a,l
        push de
        ld e,a
        ld a,(SQT)
        ld hl,SQ
        add a,l
        ld l,a
        ld (hl),e
        ld a,(SQT)
        inc a
        and 7
        ld (SQT),a
        pop de
        pop hl
        ret

sndflush: ld a,(SPHASE)
        or a
        jr z,sf1
        xor a
        ld (SNDL),a
        ld (SPHASE),a
        ret
sf1:    ld a,(SQH)
        ld b,a
        ld a,(SQT)
        cp b
        ret z
        ld a,b
        ld hl,SQ
        add a,l
        ld l,a
        ld a,(hl)
        ld (SNDL),a
        ld a,1
        ld (SPHASE),a
        ld a,b
        inc a
        and 7
        ld (SQH),a
        ret

; ---- text: cell (b = column 0-27, c = row 0-31) ----
celladdr: ld a,b
        add a,2
        ld l,a
        ld h,0
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        ld a,31
        sub c
        ld e,a
        ld d,0
        add hl,de
        ld de,VRAM
        add hl,de
        ret

; print the string at hl at b,c in colour a
print:  ld (TCOL),a
        push hl
        call celladdr
        ex de,hl
        pop hl
pr1:    ld a,(hl)
        cp 0ffh
        ret z
        call putde
        inc hl
        jr pr1

; put char a at de in colour TCOL, de = next cell to the right
putde:  push bc
        ld b,a
        ld a,(PRBASE)
        add a,b
        pop bc
        ld (de),a
        ld a,d
        add a,4
        ld d,a
        ld a,(TCOL)
        ld (de),a
        ld a,d
        sub 4
        ld d,a
        push hl
        ld hl,32
        add hl,de
        ex de,hl
        pop hl
        ret

; print the string at hl centred on row c in colour a
printc: push af
        push hl
        ld b,0
pc1:    ld a,(hl)
        cp 0ffh
        jr z,pc2
        inc b
        inc hl
        jr pc1
pc2:    ld a,28
        sub b
        srl a
        ld b,a
        pop hl
        pop af
        jr print

; clear text row c
clrrow: ld b,0
        call celladdr
        ld b,28
        ld de,32
cr1:    ld (hl),36
        add hl,de
        djnz cr1
        ret

clstext: ld hl,VRAM
        ld bc,0400h
ct1:    ld (hl),36
        inc hl
        dec bc
        ld a,b
        or c
        jr nz,ct1
        ret

clrmsg: ld c,MSGY
        call clrrow
        ld c,MSGY+2
        jp clrrow

; two decimal digits of a (0-99) at de
put2:   ld b,0
p2a:    cp 10
        jr c,p2b
        sub 10
        inc b
        jr p2a
p2b:    push af
        ld a,b
        call putde
        pop af
        jp putde

; packed BCD byte a at de
putbcd: push af
        rrca
        rrca
        rrca
        rrca
        and 0fh
        call putde
        pop af
        and 0fh
        jp putde

; add BCD de (4 digits) to the score
addscore: ld hl,SCORE
        ld a,(hl)
        add a,e
        daa
        ld (hl),a
        inc hl
        ld a,(hl)
        adc a,d
        daa
        ld (hl),a
        inc hl
        ld a,(hl)
        adc a,0
        daa
        ld (hl),a
        ret

; health bar of a (0-96) at b,c, 12 cells, colour TCOL
bar:    push af
        call celladdr
        ex de,hl
        pop af
        ld b,12
bar1:   cp 8
        jr c,bar2
        sub 8
        push af
        ld a,48                 ; full
        call putde
        pop af
        djnz bar1
        ret
bar2:   or a
        jr z,bar3
        push af
        add a,48                ; part: 49-55
        call putde
        pop af
        xor a
        djnz bar1
        ret
bar3:   push af
        ld a,56                 ; empty
        call putde
        pop af
        djnz bar1
        ret

; ---- the scoreboard (rows 0-3) ----
hud:    ld a,1                  ; the super punch's power meter: 4 cells beside Tommy’s stars
        ld (TCOL),a
        ld bc,0302h
        call celladdr
        ex de,hl
        ld a,(CHARGE)           ; shown whenever there's charge built up
        or a
        jr z,hm1
        ld c,a                  ; 0-48 over 4 cells of 8: about two thirds
        srl c
        srl c
        sub c
        srl c
        srl c
        sub c
        cp 33
        jr c,hm1
        ld a,32
hm1:    or a
        jr nz,hm2
        ld b,4                  ; not charging: no meter
hm0:    ld a,36
        push bc
        ld c,a
        ld a,(PRBASE)
        push af
        xor a
        ld (PRBASE),a
        ld a,c
        call putde
        pop af
        ld (PRBASE),a
        pop bc
        djnz hm0
        jr hm9
hm2:    ld b,4
hm3:    cp 8
        jr c,hm4
        sub 8
        push af
        ld a,48                 ; a full cell
        call putde
        pop af
        djnz hm3
        jr hm9
hm4:    push af
        or a
        ld a,56                 ; empty
        jr z,hm5
        pop af
        push af
        add a,48                ; part: 49-55
hm5:    call putde
        pop af
        xor a
        djnz hm3
hm9:    ld hl,S_HI              ; the best score so far
        ld bc,1003h
        ld a,4
        call print
        ld a,0
        ld (TCOL),a
        ld bc,1303h
        call celladdr
        ex de,hl
        ld a,(HSTAB)
        call putbcd
        ld a,(HSTAB+1)
        call putbcd
        ld a,(HSTAB+2)
        call putbcd
        ld a,(DEMO)
        or a
        jr z,hud0
        ld a,(FRAME)
        and 20h
        jr z,hud0
        ld hl,S_DEMO
        ld c,29
        ld a,0
        call printc
hud0:   ld hl,S_TOMMY
        ld bc,0000h
        ld a,0
        call print
        ld l,(iy+OP_NAME)
        ld h,(iy+OP_NAME+1)
        call shortname          ; too long for the scoreboard: just the surname
        ld bc,1000h
        ld a,0
        call print
        ld a,3
        ld (TCOL),a
        ld a,(THP)
        ld bc,0001h
        call bar
        ld a,2
        ld (TCOL),a
        ld a,(BHP)
        ld bc,1001h
        call bar
        ld hl,S_ROUND
        ld bc,1402h
        ld a,1
        call print
        ld a,1
        ld (TCOL),a
        ld bc,1a02h
        call celladdr
        ex de,hl
        ld a,(ROUND)
        call putde
        ; clock m:ss
        ld a,0
        ld (TCOL),a
        ld bc,0c02h
        call celladdr
        ex de,hl
        ld a,(CLKS)
        ld b,0
hc1:    cp 60
        jr c,hc2
        sub 60
        inc b
        jr hc1
hc2:    push af
        ld a,b
        call putde
        ld a,CH_COLON
        call putde
        pop af
        call put2
        ; stars
        ld a,1
        ld (TCOL),a
        ld bc,0002h
        call celladdr
        ex de,hl
        ld a,(STARS)
        ld b,3
hs1:    ld c,a
        or a
        ld a,CH_SP
        jr z,hs2
        ld a,CH_STAR
hs2:    push bc
        call putde
        pop bc
        ld a,c
        or a
        jr z,hs3
        dec a
hs3:    djnz hs1
        ; score
        ld hl,S_SC
        ld bc,0003h
        ld a,4
        call print
        ld a,0
        ld (TCOL),a
        ld bc,0303h
        call celladdr
        ex de,hl
        ld a,(SCORE+2)
        call putbcd
        ld a,(SCORE+1)
        call putbcd
        ld a,(SCORE)
        call putbcd
        if DEBUG
        ld a,5
        ld (TCOL),a
        ld bc,1403h
        call celladdr
        ex de,hl
        ld a,(BST)
        call putbcd
        ld a,(BTIM)
        call putbcd
        ld a,(TST)
        call putbcd
        ld bc,0004h
        call celladdr
        ex de,hl
        ld a,(GSTATE)
        call putbcd
        ld a,CH_SP
        call putde
        ld a,(BATK)
        call putbcd
        ld a,CH_SP
        call putde
        ld a,(BGUARD)
        call putbcd
        ld a,CH_SP
        call putde
        ld a,(TTIM)
        call putbcd
        ld a,CH_SP
        call putde
        ld a,(FRAME)
        call putbcd
        endif
        ret

; ---- sprites ----
; draw frame hl at screen x d, y e, colour add a; ix = next sprite slot
drawframe: ld (CADD),a
        ld b,(hl)
        inc hl
        ld a,b
        or a
        ret z
df1:    push bc
        ld a,(hl)               ; dx
        inc hl
        add a,d
        jr c,dfsk2
        add a,16
        jr c,dfsk2
        ld c,a                  ; Y register
        ld a,(hl)               ; dy
        inc hl
        add a,e
        jr c,dfsk1
        ld b,a
        ld a,239
        sub b
        jr c,dfsk1
        ld b,a                  ; X register
        ld a,(hl)
        inc hl
        ld (ix+0),a
        ld a,(CREPL)            ; a made-up opponent: his own colours
        or a
        jr z,df2
        push de                 ; (b and c hold this piece's position)
        dec a
        ld e,a
        ld a,(hl)
        and 0f0h
        or e
        pop de
        jr df3
df2:    ld a,(hl)
df3:    push hl
        ld hl,CADD
        or (hl)
        pop hl
        inc hl
        ld (ix+1),a
        ld (ix+2),c
        ld (ix+3),b
        ld bc,32
        add ix,bc
        pop bc
        djnz df1
        ret
dfsk2:  inc hl
dfsk1:  inc hl
        inc hl
        pop bc
        djnz df1
        ret

; everything on screen this frame: effects on top, then Tommy, then Brutus
drawall: ld ix,SPRAM
        ld a,(GSTATE)           ; no boxers on the title page (the logo's there)
        cp G_TITLE              ; or while initials are entered
        jr z,da0
        cp G_ENTRY
        jr z,da0
        ld a,(GSTATE)
        cp G_INTRO
        jr nz,da_boxers
        ld a,(GTIM)
        cp 112
        jr nc,da_boxers
        add a,a
        ld d,a
        ld e,72
        ld a,(ROUND)
        dec a
        add a,a
        add a,a
        ld c,a
        ld a,(GTIM)
        and 8
        rrca
        rrca
        rrca
        add a,a
        add a,c
        ld c,a
        ld b,0
        ld hl,RG_TABLE
        add hl,bc
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        xor a
        call drawframe
        jr da0
da_boxers:
        call drawfx
        call drawtommy
        call drawbrutus
da0:
        ; switch off the slots used last frame and not this one
        push ix
        pop hl
        push hl
        ld de,(OLDEND)
da1:    or a
        sbc hl,de
        add hl,de
        jr nc,da2
        ld (hl),0               ; code 0, and no high code bits in the attribute
        inc hl
        ld (hl),0
        ld bc,31
        add hl,bc
        jr da1
da2:    pop hl
        ld (OLDEND),hl
        ret

drawfx: ld a,(FXTIM)
        or a
        jr z,dfx3
        dec a
        ld (FXTIM),a
        ld a,(FXT)
        cp 1
        jr nz,dfx2
        ld a,(FXX)
        sub 16
        ld d,a
        ld a,(FXY)
        sub 16
        ld e,a
        ld hl,FE_pow
        xor a
        call drawframe
        jr dfx3
dfx2:   ld a,(FXX)
        sub 8
        ld d,a
        ld a,(FXY)
        sub 8
        ld e,a
        ld hl,FE_block
        xor a
        call drawframe
dfx3:   ld a,(BDIZZY)           ; stars round a dizzy head
        or a
        ret z
        ld a,(FRAME)
        ld c,0
        ld b,3
dfx4:   push bc
        push af
        and 1fh
        ld e,a
        ld d,0
        ld hl,circle
        add hl,de
        add hl,de
        ld a,(OPX)
        add a,(hl)
        add a,BX0+32
        ld d,a
        inc hl
        ld a,(hl)
        add a,BY0-6
        add a,(iy+OP_FACEY)
        push bc
        ld b,a
        call opdrop
        add a,b
        pop bc
        push hl
        ld hl,OPY
        add a,(hl)
        pop hl
        ld e,a
        ld hl,FE_star
        xor a
        call drawframe
        pop af
        add a,11
        pop bc
        djnz dfx4
        ret

; 32 points round an ellipse, x then y (signed)
circle: db 14,0, 14,1, 13,2, 12,3, 10,4, 8,4, 5,5, 3,5, 0,5, -3,5, -5,5, -8,4, -10,4, -12,3, -13,2, -14,1
        db -14,0, -14,-1, -13,-2, -12,-3, -10,-4, -8,-4, -5,-5, -3,-5, 0,-5, 3,-5, 5,-5, 8,-4, 10,-4, 12,-3, 13,-2, 14,-1

; Tommy's frame and place
drawtommy: ld a,(OPX)            ; he turns to face his man: half the way across with him
        sra a
        add a,TX0
        ld d,a
        ld e,TY0
        ld a,(TBMODE)
        or a
        jr z,dtj
        ld a,(TBX)              ; on the trackball: drawn where the ball has put him
        add a,d
        ld d,a
        ld a,(TBY)
        bit 7,a
        jr z,dtb1
        sra a                   ; leaning in
        add a,e
        ld e,a
dtb1:   ld a,(TST)
        cp T_CHARGE
        jr z,dtj
        ld hl,FT_leanL
        cp T_DODGEL
        jp z,dtdraw
        ld hl,FT_leanR
        cp T_DODGER
        jp z,dtdraw
        ld hl,FT_idle
        jr dt1
dtj:    ld a,(TST)
        cp T_CHARGE
        jr nz,dtj1
        ld hl,FT_duck           ; powering up: crouched and trembling
        ld a,(FRAME)
        and 2
        dec a
        add a,d
        ld d,a
        ld a,(CHARGE)
        cp FULL
        jp c,dtdraw
        ld a,(FRAME)            ; ready: flashing
        and 4
        jp z,dtdraw
        ld a,2                  ; colour group 1 (the pale flash), +1
        ld (CREPL),a
        xor a
        call drawframe
        xor a
        ld (CREPL),a
        ret
dtj1:   ld a,(TST)
        ld hl,FT_idle
        cp T_DODGEL
        jr nz,dt1
        call dodgeoff
        neg
        add a,d
        ld d,a
        ld hl,FT_leanL
        jp dtdraw
dt1:    cp T_DODGER
        jr nz,dt2
        call dodgeoff
        add a,d
        ld d,a
        ld hl,FT_leanR
        jp dtdraw
dt2:    cp T_DUCK
        jr nz,dt3
        ld hl,FT_duck
        jp dtdraw
dt3:    cp T_PUNCH
        jr nz,dt4
        ld a,(TTIM)
        cp 5
        jp c,dtdraw
        cp 15
        jp nc,dtdraw
        call punchframe
        ld a,(THIGH)            ; he springs up into the punch
        or a
        ld a,LIFTLO
        jr z,dt3a
        ld a,LIFTHI
dt3a:   ld b,a
        ld a,e
        sub b
        ld e,a
        jp dtdraw
dt4:    cp T_HIT
        jr nz,dt5
        ld hl,FT_hit
        ld a,(FRAME)
        and 2
        add a,e
        add a,2
        ld e,a
        jr dtdraw
dt5:    cp T_SUPER
        jr nz,dt6
        ld hl,FT_punchLhigh
        ld a,(TTIM)
        and 4
        jr z,dt5a
        ld hl,FT_punchRhigh
dt5a:   ld a,e
        sub LIFTHI
        ld e,a
        jr dtdraw
dt6:    cp T_DOWN
        jr nz,dt7
        ld hl,FT_hit
        ld a,(TMASH)
        and 3
        add a,a
        add a,a
        ld c,a
        ld a,e
        add a,24
        sub c
        ld e,a
        jp dtdraw
dt7:    cp T_WIN
        jr nz,dtdraw
        ld hl,FT_punchLhigh
        ld a,(FRAME)
        and 20h
        jr z,dtdraw
        ld hl,FT_punchRhigh
dtdraw: xor a
        jp drawframe

; how far a dodge has moved Tommy (0-28), from TTIM
dodgeoff: ld a,(TTIM)
        cp 4
        jr nc,do1
        inc a
        ld b,a
        add a,a
        add a,a
        add a,a
        sub b                   ; 7 per frame going out
        ret
do1:    cp 20
        ld a,28
        ret c
        ld a,(TTIM)
        sub 19
        ld b,a
        add a,a
        add a,a
        add a,a
        sub b
        ld b,a
        ld a,28
        sub b
        ret nc
        xor a
        ret

; the frame for Tommy's punch
punchframe: ld a,(TSIDE)
        add a,a
        ld b,a
        ld a,(THIGH)
        xor 1
        add a,b                 ; 0 L high, 1 L body, 2 R high, 3 R body
        add a,a
        ld c,a
        ld b,0
        ld hl,ptab
        add hl,bc
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        ret
ptab:   dw FT_punchLhigh,FT_punchLbody,FT_punchRhigh,FT_punchRbody

; Brutus's frame and place
drawbrutus: ld a,(BFLASH)
        or a
        jr z,db0
        dec a
        ld (BFLASH),a
        cpl                     ; flicker: light on every other frame
        and 1
db0:    push af                 ; colour add
        ld a,(OPX)              ; opponent frames are 96 x 192, the body's 80 x 176 in the middle at the bottom;
        add a,BX0-8             ; he's wherever he's moved to in the ring
        ld d,a
        call opdrop             ; the taller men stand lower, so Tommy reaches the same places on everyone
        ld e,a
        ld a,(OPY)
        add a,BY0-16
        add a,e
        ld e,a
        ld a,(SHAKE)
        or a
        jr z,db0a
        dec a
        ld (SHAKE),a
        and 2
        dec a
        add a,d
        ld d,a
db0a:   ld a,(BST)
        cp BS_GUARD
        jr z,dbguard
        cp BS_BLOCKF
        jr nz,db1
dbguard: ld c,FX_GUARD
        ld a,(BGUARD)
        or a
        jr z,dbg1
        ld c,FX_LOW
dbg1:   ld a,(FRAME)            ; his guard bounce: how fast and how far is his own
        and (iy+OP_BOB)
        jr z,dbg2
        ld a,e
        add a,(iy+OP_BOBY)
        ld e,a
        ld a,d
        add a,(iy+OP_SWAY)
        ld d,a
dbg2:   ld a,(BSLIP)            ; slipping a punch: a quick lean aside
        or a
        jp z,dbdraw
        dec a
        ld (BSLIP),a
        ld a,(TSIDE)
        or a
        ld a,10
        jr z,dbg3
        ld a,-10
dbg3:   add a,d
        ld d,a
        jp dbdraw
db1:    cp BS_TELL
        jr nz,db2
        ld a,(BATK)
        cp 3
        jr nz,db1a
        ld c,FX_GUARD           ; the jab's tell: a small pull back
        dec e
        dec e
        jp dbdraw
db1a:   ld c,a
        ld b,0
        ld hl,telltab
        add hl,bc
        ld c,(hl)
        jr dbdraw
db2:    cp BS_ATTACK
        jr nz,db3
        ld a,(BTIM)
        cp 12
        ld c,FX_GUARD
        jr nc,dbdraw
        ld a,(BATK)
        ld c,a
        ld b,0
        ld hl,atktab
        add hl,bc
        ld c,(hl)
        jr dbdraw
db3:    cp BS_OPEN
        jr nz,db3a
        ld c,FX_DIZZY
        jr dbdraw
db3a:   cp BS_TAUNT
        jr nz,db4
        ld c,FX_CHEER
        ld a,(FRAME)            ; bouncing on his toes
        and 8
        rrca
        rrca
        rrca
        add a,e
        ld e,a
        jr dbdraw
db4:    cp BS_HIT
        jr z,db4a
        cp BS_STUN
        jr nz,db5
db4a:   ld c,FX_HITFACE
        ld a,(BHITHI)
        or a
        jr nz,dbdraw
        ld c,FX_HITBODY
        jr dbdraw
db5:    cp BS_DOWN
        jr nz,db6
        ld c,FX_DOWN            ; (144 x 96, full-size proportions)
        ld a,(OPX)
        add a,40
        ld d,a
        ld e,138
        jr dbdraw
db6:    ld c,FX_CHEER
dbdraw: ld a,c
        call opframe
        ld a,(iy+OP_COL)
        ld (CREPL),a
        pop af
        call drawframe
        xor a
        ld (CREPL),a
        ret

; hl = the current opponent's frame number a
opframe: ld l,(iy+OP_FRAMES)
        ld h,(iy+OP_FRAMES+1)
        add a,a
        ld c,a
        ld b,0
        add hl,bc
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        ret

telltab: db FX_TELLHOOK,FX_TELLHOOKL,FX_TELLUPPER,FX_GUARD
atktab: db FX_HOOK,FX_HOOKL,FX_UPPER,FX_JAB

; ---- title ----
to_title: xor a
        ld (GSTATE),a
        ld (TPAGE),a
        ld (DEMO),a
        ld (GTIM),a
        ld (GTIM+1),a
        ld (BDIZZY),a
        ld (FXTIM),a
        ld a,T_IDLE
        ld (TST),a
        ld a,BS_GUARD
        ld (BST),a
        ld (BGUARD),a
        call clstext
        ld a,128                ; outlined letters straight on the picture
        ld (PRBASE),a
        ld hl,S_HELP1
        ld c,21
        ld a,0
        call printc
        ld hl,S_HELP2
        ld c,22
        ld a,0
        call printc
        ld hl,S_HELP3
        ld c,23
        ld a,0
        call printc
        ld hl,S_HELP4
        ld c,24
        ld a,0
        call printc
        ld hl,S_HELP5
        ld c,25
        ld a,4
        call printc
        ld hl,S_COPY
        ld c,30
        ld a,4
        jp printc

st_title: ; PRESS START blinks; credits or free play below it
        xor a
        call setopp
        ld hl,(GTIM)
        inc hl
        ld (GTIM),hl
        ld a,h                  ; five seconds of instructions, five of high scores
        or a
        jr nz,tp0
        ld a,l
        cp 255
        jr nz,tp0
        call hspage
tp0:    ld hl,(GTIM)
        ld de,600
        or a
        sbc hl,de
        jr c,ti_w
        ld a,1                  ; ten seconds: show a demo bout
        ld (DEMO),a
        jp newgame
ti_w:
        ld a,(TPAGE)            ; the high score page has no PRESS START
        or a
        jp nz,ti3
        ld c,27
        call clrrow
        ld a,(FRAME)
        and 20h
        jr z,ti1
        call freeplay
        jr nz,ti0
        ld a,(CREDITS)
        or a
        ld hl,S_INSERT
        jr z,ti0a
ti0:    ld hl,S_PRESS
ti0a:   ld c,27
        ld a,1
        call printc
ti1:    ld c,28
        call clrrow
        call freeplay
        jr z,ti2
        ld hl,S_FREE
        ld c,28
        ld a,4
        call printc
        jr ti3
ti2:    ld hl,S_CREDIT
        ld bc,0a1ch
        ld a,4
        call print
        ld a,4
        ld (TCOL),a
        ld bc,111ch
        call celladdr
        ex de,hl
        ld a,(CREDITS)
        call putde
ti3:    ld a,(INE)              ; START, or the fire button
        and J_B1
        jr nz,ti3a
        ld a,(SYSE)
        bit 0,a
        ret z
ti3a:
        call freeplay
        jr nz,newgame
        ld a,(CREDITS)
        or a
        ret z
        dec a
        ld (CREDITS),a

newgame: xor a
        ld (SCORE),a
        ld (SCORE+1),a
        ld (SCORE+2),a
        ld (OPPNUM),a
        ld a,(DEMO)             ; the demo picks any of the four
        or a
        jr z,ng1
        call rand
        and 3
        ld (OPPNUM),a
ng1:    xor a
        ld (TBMODE),a
        ld (TBX),a
        ld (TBY),a
        ld (HOLD),a
        ld a,(DSW1)             ; difficulty: 3 normal, 2 easy, 1 hard, 0 very hard
        and 3
        ld c,a
        ld b,0
        ld hl,difftab
        add hl,bc
        ld a,(hl)
        ld (DIFF),a
        jp to_bout
difftab: db 3,2,0,1

; ---- a new bout: the next man on the ladder, and his card ----
; The ladder runs in laps of four bouts: Brick Slabchest, Buck Rockgroin, Angus Beefknuckle and Big McLargeHuge, then
; four made-up challengers, then the four again, and so on.  Each lap,
; whoever steps in is more aggressive (aggro): the bout's fighter is a copy
; of his record in GENREC with the lap's aggression worked in.
to_bout: xor a
        ld (BPAT),a
        ld (BBURST),a
        ld a,(OPPNUM)
        srl a
        srl a
        ld (LAP),a
        and 1
        jr z,tbg1
        call genopp             ; odd laps: new men
        jr tbg2
tbg1:   ld a,(OPPNUM)           ; even laps: the regulars again
        and 3
        call setopp
        push iy
        pop hl
        ld de,GENREC
        ld bc,OP_SIZE
        ldir
tbg2:   call aggro
        ld iy,GENREC
        xor a
        ld (CHARGE),a
        ld (STARS),a
        ld (TJUDGE),a
        ld (TJUDGE+1),a
        ld (BJUDGE),a
        ld (BJUDGE+1),a
        ld (TDOWNS),a
        ld (BDOWNS),a
        ld (BCHAIN),a
        ld (BFEINT),a
        ld (EXCITE),a
        ld (GTIM),a
        ld (GTIM+1),a
        ld a,96
        ld (THP),a
        ld (BHP),a
        ld a,1
        ld (ROUND),a
        ld a,T_IDLE
        ld (TST),a
        ld a,BS_GUARD
        ld (BST),a
        xor a
        ld (BGUARD),a
        ld a,G_CARD
        ld (GSTATE),a
        xor a
        ld (PRBASE),a
        call clstext
        ld hl,S_BOUT            ; BOUT n
        ld bc,0904h
        ld a,1
        call print
        ld a,1
        ld (TCOL),a
        ld bc,0e04h
        call celladdr
        ex de,hl
        ld a,(OPPNUM)
        inc a
        cp 10
        jr nc,cd1
        call putde
        jr cd2
cd1:    cp 100
        jr c,cd1a
        ld a,99
cd1a:   call put2
cd2:    ld a,(OPPNUM)
        cp 4
        jr c,cd4
        ld hl,S_DEFENCE
        ld c,9
        ld a,4
        call printc
cd4:
        ld l,(iy+OP_NAME)
        ld h,(iy+OP_NAME+1)
        ld c,6
        ld a,0
        call printc
        ld l,(iy+OP_NICK)
        ld h,(iy+OP_NICK+1)
        ld c,7
        ld a,1
        call printc
        ld l,(iy+OP_TIP1)
        ld h,(iy+OP_TIP1+1)
        ld c,27
        ld a,4
        call printc
        ld l,(iy+OP_TIP2)
        ld h,(iy+OP_TIP2+1)
        ld c,28
        ld a,4
        call printc
        ld a,60
        jp cheer

st_card: ld hl,(GTIM)
        inc hl
        ld (GTIM),hl
        ld a,l
        cp 60                   ; after a second, a button skips the card
        jr c,sc1
        ld a,(INE)
        and J_B1|J_B2
        jr nz,sc2
        ld a,(SYSE)
        and 01h
        jr nz,sc2
sc1:    ld a,l
        cp 240
        ret c
sc2:    jp to_intro

; IY = opponent a's record
setopp: cp 4
        jr c,so1
        ld iy,GENREC
        ret
so1:    add a,a
        ld c,a
        ld b,0
        ld hl,opps
        add hl,bc
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        push hl
        pop iy
        ret

; the ladder
opps:   dw OPP0,OPP1,OPP2,OPP3

;            name,     nickname,  frames, tip lines
;            wind-ups: hookR hookL upper jab   damage: same order
;            mix (out of 16), pace, open, tough, flags, get-up count
OPP0:   dw S_N0,S_K0,OPF0,S_T0A,S_T0B       ; Brick Slabchest: small, slow, mostly jabs, shows off, glass jaw
        db 53,53,68,27,10,10,16,6
        db 3,6,7,65,42,1, OF_TAUNT, 2
        db 10h,1,0, 15,21, 0
        db 4,5, 2,26, TC_SHOW
OPP1:   dw S_N1,S_K1,OPF1,S_T1A,S_T1B       ; Buck Rockgroin: quick and bouncy, fakes his hooks, jab-hook, slips punches
        db 35,35,43,14,11,11,17,6
        db 5,10,12,39,34,0, OF_FEINT|OF_COMBO|OF_SLIP, 4
        db 04h,2,2, 0,14, 0
        db 7,8, 1,38, TC_RUN
OPP2:   dw S_N2,S_K2,OPF2,S_T2A,S_T2B       ; Angus Beefknuckle: big hooks in flurries and uppercuts, meaner when hurt
        db 29,29,37,13,16,16,25,9
        db 5,10,13,31,34,0, OF_RAGE|OF_FLURRY, 4
        db 10h,1,0, 0,19, 0
        db 6,8, 2,30, TC_PRESS
OPP3:   dw S_N3,S_K3,OPF3,S_T3A,S_T3B       ; Big McLargeHuge: huge and slow, armoured body, counter-jabs, hits hardest
        db 53,53,64,22,18,18,28,10
        db 4,8,13,73,31,-1, OF_ARMOUR|OF_COUNTER, 5
        db 40h,2,0, 0,26, 0
        db 5,11, 3,18, TC_COUNTER

; ---- the start of a round ----
to_intro: ld a,G_INTRO
        ld (GSTATE),a
        xor a
        ld (TRDOWNS),a
        ld (OPX),a
        ld (OPY),a
        ld (OTX),a
        ld (OTY),a
        ld (GTIM),a
        ld (BDIZZY),a
        ld (FXTIM),a
        ld (CLKF),a
        ld a,ROUNDSECS
        ld (CLKS),a
        ld a,T_IDLE
        ld (TST),a
        ld a,BS_GUARD
        ld (BST),a
        xor a
        ld (BGUARD),a
        ld a,90
        ld (BTIM),a
        ld a,120
        ld (BGTIM),a
        call clstext
        call hud
        ld hl,S_ROUND
        ld bc,0a00h+MSGY
        ld a,1
        call print
        ld a,1
        ld (TCOL),a
        ld bc,1000h+MSGY
        call celladdr
        ex de,hl
        ld a,(ROUND)
        jp putde

st_intro: call hud
        ld a,(FRAME)
        and 1
        ret nz
        ld a,(GTIM)
        inc a
        ld (GTIM),a
        cp 112
        jr nz,in1
        ld a,SND_BELL
        call sndq
        call clrmsg
        ld hl,S_FIGHT
        ld c,MSGY
        ld a,1
        jp printc
in1:    cp 150
        ret nz
        call clrmsg
        ld a,G_FIGHT
        ld (GSTATE),a
        ret

; ---- the fight ----
st_fight: call clock
        ld a,(GSTATE)
        cp G_FIGHT
        ret nz
        call tommy
        call brutus
        call breath
        ld a,(MSGTIM)
        or a
        jr z,sf2
        dec a
        ld (MSGTIM),a
        call z,clrmsg
sf2:    jp hud

clock:  ld a,(CLKF)
        inc a
        ld (CLKF),a
        cp 60
        ret c
        xor a
        ld (CLKF),a
        ld a,(CLKS)
        dec a
        ld (CLKS),a
        ret nz
        ; time: the bell ends the round
        ld a,G_RNDEND
        ld (GSTATE),a
        xor a
        ld (GTIM),a
        ld a,SND_BELL
        call sndq
        call clrmsg
        ld hl,S_ENDRND
        ld c,MSGY
        ld a,1
        jp printc

; ---- the trackball: roll to move Tommy, one button to punch ----
; Rolling left or right slides Tommy across to dodge, rolling back toward
; you crouches him into a duck, rolling forward leans him in.  Let the ball
; rest and he drifts back to the middle.  Button 1 punches with the right hand, button 2 with the left, at the
; face when he's leaning in, else at the body.  Hold the button and let go
; for a star punch; spin the ball to get up off the canvas.
tball:  xor a
        ld (TBDY),a
        ld a,(DEMO)
        or a
        ret nz
        ld a,(TBALLX)
        ld b,a
        ld a,(TBOLDX)
        ld c,a
        ld a,b
        ld (TBOLDX),a
        sub c
        ld d,a                  ; d = across this frame
        ld a,(TBALLY)
        ld b,a
        ld a,(TBOLDY)
        ld c,a
        ld a,b
        ld (TBOLDY),a
        sub c
        ld e,a                  ; e = down this frame
        ld (TBDY),a
        ld a,d                  ; spin, for getting up
        call absa
        ld b,a
        ld a,e
        call absa
        add a,b
        jr c,tb0
        ld b,a
        ld a,(SPIN)
        add a,b
        jr nc,tb0a
tb0:    ld a,0ffh
tb0a:   ld (SPIN),a
        ld a,d
        or e
        jr z,tb2
        ld a,1                  ; the ball moved: it's in charge
        ld (TBMODE),a
        xor a
        ld (TBIDLE),a
        ld a,d
        call tbstep
        ld b,a
        ld a,(TBX)
        add a,b
        ld c,-28
        ld b,28
        call clampab
        ld (TBX),a
        ld a,e
        call tbstep
        ld b,a
        ld a,(TBY)
        add a,b
        ld c,-14
        ld b,16
        call clampab
        ld (TBY),a
        jr tb3
tb2:    ld a,(TBIDLE)           ; resting: after a moment, drift back to the middle
        cp 255
        jr z,tb2a
        inc a
        ld (TBIDLE),a
tb2a:   cp 8
        jr c,tb3
        ld hl,TBX
        call tbhome
        ld hl,TBY
        call tbhome
tb3:    ld a,(INP)              ; the stick takes over again
        and J_U|J_D|J_L|J_R
        ret z
        xor a
        ld (TBMODE),a
        ld (TBX),a
        ld (TBY),a
        ret

; a = |a| (signed)
absa:   bit 7,a
        ret z
        neg
        ret

; counts this frame -> pixels: half, at most 6 either way
tbstep: sra a
        ld c,-6
        ld b,6
; a clamped to c..b (signed)
clampab: push de
        ld d,a
        sub c
        jp pe,cl1               ; overflow: compare the other way
        jp m,cllo
        jr cl2
cl1:    jp p,cllo
cl2:    ld a,d
        sub b
        jp pe,cl3
        jp p,clhi
        jr clok
cl3:    jp m,clhi
clok:   ld a,d
        pop de
        ret
cllo:   ld a,c
        pop de
        ret
clhi:   ld a,b
        pop de
        ret

; (hl) two steps nearer 0
tbhome: ld a,(hl)
        or a
        ret z
        bit 7,a
        jr nz,th1
        sub 2
        jr nc,th0
        xor a
th0:    ld (hl),a
        ret
th1:    add a,2
        jr nc,th2
        xor a
th2:    ld (hl),a
        ret

; Tommy on the trackball, while he isn't punching or hurt
tbmove: ld a,(INE)
        and J_B1|J_B2
        jr z,tm1
        ld a,(INE)              ; button 1 right, button 2 left
        and J_B1
        ld a,1
        jr nz,tm0
        xor a
        defs 18,0               ; retain existing ROM layout
tm0:    ld (TSIDE),a
        ld a,(TBY)              ; leaning in: the face
        cp -4
        ld a,0
        jp p,tm0h
        inc a
tm0h:   ld (THIGH),a
        ld a,T_PUNCH
        ld (TST),a
        xor a
        ld (TTIM),a
        jp bread
tm1:    ld a,(TBY)              ; where he stands decides the rest
        cp 8
        jp m,tm2
        ld a,T_DUCK
        jr tm4
tm2:    ld a,(TBX)
        cp -13
        jp p,tm3
        ld a,T_DODGEL
        jr tm4
tm3:    cp 14
        ld a,T_IDLE
        jp m,tm4
        ld a,T_DODGER
tm4:    ld b,a
        ld a,(TST)
        cp b
        ret z
        ld a,b
        ld (TST),a
        cp T_DODGEL
        jr z,tm5
        cp T_DODGER
        ret nz
tm5:    ld a,8
        ld (TTIM),a
        ld a,SND_WHOOSH
        jp sndq

; Tommy's moves
tommy:  call holdstar
        ld a,(TBMODE)
        or a
        jr z,tommy1
        ld a,(TST)              ; on the trackball, standing, dodging or ducking
        cp T_PUNCH
        jp c,tbmove
tommy1: ld a,(TST)
        ld hl,ttab
        jp jumptab
ttab:   dw t_idle,t_dodge,t_dodge,t_duck,t_punch,t_hit,t_super,t_rest,t_rest,t_charge

t_rest: ret

; hold button 1 for half a second and let go: a star punch (one button is enough)
; Holding the button(s) powers up a super punch: B1+B2 together, or button 1
; alone held past a punch (one-button and trackball play).  About a second
; of charging (FULL frames), with ticks as it builds; when he flashes it's
; ready, and letting go throws it.  A star skips the wait.  He can't dodge
; while he charges, and a punch that lands on him cancels it.
holdstar: ld a,(INP)
        and J_SEL
        jr z,hdb
        ld a,(TST)              ; SELECT held: charge at once, from his feet or a punch
        cp T_DUCK+1
        jr c,hdb1
        cp T_PUNCH
        jr nz,hdb
hdb1:   ld a,1
        jr chstart
hdb:    ld a,(TBMODE)           ; on the trackball, holding the button charges too
        or a
        jr z,hd0
        ld a,(INP)
        and J_B1
        jr z,hd0
        ld a,(HOLD)
        cp 255
        jr z,hd1
        inc a
        ld (HOLD),a
hd1:    cp 18                   ; button 1 held a moment: charge
        ret c
        ld a,(TST)
        cp T_CHARGE
        ret z
        cp T_DUCK+1             ; from his feet,
        jr c,hd2
        cp T_PUNCH              ; or once the punch he started with is under way
        ret nz
        ld a,(TTIM)
        cp 13
        ret c
hd2:    xor a
        jr chstart
hd0:    xor a
        ld (HOLD),a
        ret

; start charging: a = 1 for SELECT (then button 1 throws it), 0 for button 1 held
chstart: ld (CHMODE),a
        ld a,T_CHARGE
        ld (TST),a
        xor a                   ; (the charge he's built is kept: it carries on from there)
        ld (TTIM),a
        ld a,(CHARGE)
        cp FULL
        ret nc
        xor a
        ld (CHSTAR),a
        ld a,(STARS)            ; a star: ready at once
        or a
        ret z
        ld a,FULL
        ld (CHARGE),a
        ld a,1
        ld (CHSTAR),a
        ld a,SND_COIN
        jp sndq

t_charge: ld a,(TTIM)
        inc a
        ld (TTIM),a
        ld a,(CHMODE)
        or a
        jr z,tc0
        ld a,(INP)              ; SELECT: let go and the charge waits on the meter;
        bit 6,a                 ; button 1 throws it once he's ready
        jr z,tc4
        and J_B1
        jr z,tc2
        ld a,(CHARGE)
        cp FULL
        jr nc,tc3
        jr tc2
tc0:    ld a,(INP)              ; button 1 held: letting go throws it
tc1:    and J_B1
        jr z,tc3
tc2:    ld a,(CHARGE)
        cp FULL
        ret nc
        inc a
        ld (CHARGE),a
        cp FULL
        jr z,tc2b
        and 0fh                 ; ticks as it builds
        ret nz
        ld a,SND_COUNT
        jp sndq
tc2b:   ld a,SND_COIN           ; ready!
        jp sndq
tc3:    ld a,(CHARGE)           ; let go: ready means the punch, else nothing
        cp FULL
        jr c,tc4
        ld a,(CHSTAR)
        or a
        jr z,tc5
        ld a,(STARS)
        dec a
        ld (STARS),a
tc5:    xor a
        ld (CHARGE),a
        ld a,T_SUPER
        ld (TST),a
        xor a
        ld (TTIM),a
        ret
tc4:    ld a,T_IDLE             ; let go early: the charge stays on the meter for next time
        ld (TST),a
        ret

t_idle: ld a,(INE)
        and J_B1|J_B2
        jr z,ti_move
ti_one: ld a,(INE)
        ld b,1
        and J_B1
        jr nz,ti_p
        dec b
ti_p:   ld a,b
        ld (TSIDE),a
        ld a,(INP)
        and J_U
        ld a,0
        jr z,ti_p2
        inc a
ti_p2:  ld (THIGH),a
        ld a,T_PUNCH
        ld (TST),a
        xor a
        ld (TTIM),a
        jp bread
ti_move: ld a,(INE)
        and J_L
        jr z,ti_m2
        ld a,T_DODGEL
        jr ti_dodge
ti_m2:  ld a,(INE)
        and J_R
        jr z,ti_m3
        ld a,T_DODGER
ti_dodge: ld (TST),a
        xor a
        ld (TTIM),a
        ld a,SND_WHOOSH
        jp sndq
ti_m3:  ld a,(INP)
        and J_D
        ret z
        ld a,T_DUCK
        ld (TST),a
        xor a
        ld (TTIM),a
        ret

t_dodge: ld a,(TTIM)
        inc a
        ld (TTIM),a
        cp 22
        ret c
toidle: ld a,T_IDLE
        ld (TST),a
        ret

t_duck: ld a,(TTIM)
        inc a
        ld (TTIM),a
        cp 7
        ret c
        ld a,(INP)
        and J_D
        ret nz
        jr toidle

t_punch: ld a,(TTIM)
        inc a
        ld (TTIM),a
        cp 7
        call z,tland
        ld a,(TTIM)
        cp 24
        ret c
        jr toidle

t_hit:  ld a,(TTIM)
        inc a
        ld (TTIM),a
        cp 14
        ret c
        jr toidle

t_super: ld a,(TTIM)
        inc a
        ld (TTIM),a
        cp 7
        call z,tsuper
        ld a,(TTIM)
        cp 23
        ret c
        jr toidle

; Tommy's punch arrives: where it lands, if it lands
tland:  ld a,(BST)
        cp BS_DOWN
        ret z
        cp BS_CHEER
        ret z
        cp BS_ATTACK
        jp z,tblock
        cp BS_BLOCKF
        jp z,tblock
        cp BS_TELL
        jr nz,tl1
        ld a,(THIGH)            ; to the face in his wind-up: a counter
        or a
        jp z,tblock
        ld a,(STARS)
        cp 3
        jr nc,tl0
        inc a
        ld (STARS),a
tl0:    ld a,BS_STUN
        ld (BST),a
        ld a,16
        ld (BTIM),a
        ld a,1
        ld (BHITHI),a
        ld (BDIZZY),a
        ld de,0100h
        call addscore
        ld a,SND_BIG
        call sndq
        ld a,6
        jp tdamage
tl1:    cp BS_GUARD
        jr nz,tl3
        call bevade
        ret nz
        bit 5,(iy+OP_FLAGS)     ; a slippery one: one punch in three finds nothing
        jr z,tl1s
        call rand
        and 3
        jr nz,tl1s
        ld a,10
        ld (BSLIP),a
        ld a,SND_WHOOSH
        jp sndq
tl1s:   ld a,(BST)
        bit 2,(iy+OP_FLAGS)     ; armour: his guard always covers the body
        jr z,tl1a
        ld a,(THIGH)
        or a
        jp z,armour_chip
tl1a:
        ld a,(BGUARD)           ; his guard covers the face (0) or the body (1)
        ld b,a
        ld a,(THIGH)
        xor b
        jp nz,tblock
        ld a,(BCOMBO)           ; three in a row and he covers up
        inc a
        ld (BCOMBO),a
        cp 3
        jr c,tl2
        xor a
        ld (BCOMBO),a
        ld a,BS_BLOCKF
        ld (BST),a
        ld a,45
        ld (BTIM),a
tl2:    ld de,0010h
        call addscore
        ld a,(THIGH)
        add a,2
        call tdamage
        ld a,(GSTATE)           ; knocked down: nothing more to do
        cp G_FIGHT
        ret nz
        ld a,(BST)
        cp BS_BLOCKF
        ret z
        ld a,BS_GUARD
        jr tl4
tl3:    ; open, stunned or reeling: it lands - but three in a row and he covers up,
        ; and even wide open he can sometimes get out of the way (half his chance)
        ld a,(BST)
        cp BS_OPEN
        jr nz,tl3o
        ld b,31
        call bevadeb
        ret nz
tl3o:
        ld a,(BHITS)
        inc a
        ld (BHITS),a
        cp 4
        jr c,tl3a
        xor a
        ld (BHITS),a
        ld (BDIZZY),a
        ld a,BS_BLOCKF
        ld (BST),a
        ld a,24
        ld (BTIM),a
        jp tblock
tl3a:
        ld de,0020h
        call addscore
        ld a,(THIGH)
        add a,3
        call tdamage
        ld a,(GSTATE)
        cp G_FIGHT
        ret nz
        ld a,(BST)
        cp BS_HIT
        jr z,tl5
        cp BS_STUN
        jr z,tl5
        ld a,(BTIM)
        ld (BRETT),a
        ld a,(BST)
tl4:    ld (BRET),a
        ld a,BS_HIT
        ld (BST),a
        ld a,8
        ld (BTIM),a
tl5:    ld a,(THIGH)
        ld (BHITHI),a
        ret

; a landed punch: damage a, flash, burst, sound
tdamage: call judge_t_hit
        push af
        call bknock
        pop af
        push af
        cp 6                    ; a big one brings them to their feet
        ld a,25
        jr c,tdm0
        ld a,70
tdm0:   call cheer
        pop af
        add a,(iy+OP_TOUGH)     ; a glass jaw feels it more, a tough one less
        jr z,tdm1
        bit 7,a
        jr z,tdm2
tdm1:   ld a,1
tdm2:   ld b,a
        ld a,(BHP)
        sub b
        jr nc,td1
        xor a
td1:    ld (BHP),a
        ld a,6
        ld (BFLASH),a
        ld a,4
        ld (SHAKE),a
        ld a,1
        call fxat
        ld a,SND_HIT
        call sndq
        ld a,(BHP)
        or a
        ret nz
        jp bknockdown

tblock: ld a,2
        call fxat
        ld a,SND_BLOCK
        call sndq
        bit 7,(iy+OP_FLAGS)     ; a counter-puncher: half the blocks in his guard bring a jab straight back
        ret z
        ld a,(BST)
        cp BS_GUARD
        ret nz
        call rand
        and 1
        ret z
        ld a,1
        ld (BCHAIN),a
        ld a,3
        call startatk
        ld a,9
        ld (BTIM),a
        ret

; an effect where Tommy's glove meets Brutus
fxat:   ld (FXT),a
        ld a,8
        ld (FXTIM),a
        ld a,(TSIDE)
        or a
        ld a,BX0+28
        jr z,fa1
        ld a,BX0+52
fa1:    ld hl,OPX
        add a,(hl)
        ld (FXX),a
        ld a,(THIGH)
        or a
        ld a,BY0+62
        jr z,fa2
        ld a,BY0+26
        add a,(iy+OP_FACEY)     ; his face is higher or lower than Brutus's
fa2:    ld b,a                  ; (and a tall man stands lower)
        call opdrop
        add a,b
        ld hl,OPY
        add a,(hl)
        ld (FXY),a
        ret

tsuper: ld a,(BST)
        cp BS_DOWN
        ret z
        cp BS_CHEER
        ret z
        ld a,1
        ld (THIGH),a
        ld de,0500h
        call addscore
        ld a,SND_BIG
        call sndq
        ld a,BS_HIT
        ld (BST),a
        ld a,24
        ld (BTIM),a
        ld a,BS_GUARD
        ld (BRET),a
        ld a,1
        ld (BHITHI),a
        ld a,32                 ; a third of his strength
        call tdamage
        ld a,(OPX)
        add a,BX0+40
        ld (FXX),a
        ret

; ---- the opponent's moves (IY = his record) ----

; Moving around the ring.  On guard he circles and steps in and out, picking
; a new spot now and then; winding up and punching he steps in square to
; Tommy; a punch that lands knocks him back a step.  Every step is one pixel,
; every OP_STEP frames - Mako dances, Ike plods.
bmove:  ld a,(BST)
        cp BS_DOWN
        ret z
        cp BS_TELL
        jr z,bm1
        cp BS_ATTACK
        jr nz,bm2
bm1:    xor a                   ; punching: square up, step in
        ld (OTX),a
        ld a,10
        ld (OTY),a
        jp bm4
bm2:    cp BS_GUARD
        jp nz,bm4
        ld a,(iy+OP_TACTIC)     ; where his game plan takes him
        cp TC_PRESS
        jr z,bmp
        cp TC_COUNTER
        jr z,bmc
        cp TC_SHOW
        jr nz,bmr
        ld a,(BHP)              ; the showboat, hurt: backs off and keeps away
        cp 40
        jr nc,bmr
        ld a,(OPX)
        bit 7,a
        ld a,(iy+OP_RANGE)
        jr z,bmh
        neg
bmh:    ld (OTX),a
        ld a,-10
        ld (OTY),a
        jr bm4
bmp:    call rand               ; pressure: always coming forward, square to you
        and 31
        jr nz,bm4
        call rand
        and 15
        sub 8
        ld (OTX),a
        call rand
        and 3
        add a,7
        ld (OTY),a
        jr bm4
bmc:    call rand               ; the counter-puncher: planted, small adjustments
        and 63
        jr nz,bm4
        call rand
        and 7
        sub 4
        ld (OTX),a
        xor a
        ld (OTY),a
        jr bm4
bmr:    call rand               ; on guard: a new spot now and then (hit and run: often)
        ld b,63
        push af
        ld a,(iy+OP_TACTIC)
        cp TC_RUN
        jr nz,bmr1
        ld b,15
bmr1:   pop af
        and b
        jr nz,bm4
        call rand
        ld b,a
        ld a,(iy+OP_RANGE)      ; across: anywhere within his range
        add a,a
        inc a
        ld c,a
bm3:    ld a,b
        cp c
        jr c,bm3a
        sub c
        ld b,a
        jr bm3
bm3a:   sub (iy+OP_RANGE)
        ld (OTX),a
        call rand               ; in and out: -8 to 7
        and 15
        sub 8
        ld (OTY),a
bm4:    ld a,(OMOVE)            ; time for a step?
        or a
        jr z,bm5
        dec a
        ld (OMOVE),a
        ret
bm5:    ld a,(iy+OP_STEP)
        ld b,a
        ld a,(BST)              ; punching, he moves twice as fast
        cp BS_TELL
        jr z,bm5a
        cp BS_ATTACK
        jr nz,bm5b
bm5a:   srl b
bm5b:   ld a,b
        ld (OMOVE),a
        ld hl,OPX
        ld a,(OTX)
        call stepto
        ld hl,OPY
        ld a,(OTY)
        jp stepto

; (hl) one step (signed) toward a
stepto: ld b,a
        ld a,(hl)
        cp b
        ret z
        xor b                   ; signs differ?
        jp m,sd1
        ld a,(hl)               ; same sign: an ordinary compare
        cp b
        jr c,sd2
        dec (hl)
        ret
sd1:    bit 7,b                 ; target below zero, here not: down
        jr nz,sd3
sd2:    inc (hl)
        ret
sd3:    dec (hl)
        ret

; a punch lands: knocked back a step or two
bknock: ld a,(OPY)
        sub 3
        cp -12
        jp p,bk0
        ld a,-12
bk0:    ld (OPY),a
        ret

; Tommy has started a punch: a sharp opponent sees it coming and covers up
bread:  ld a,(BST)
        cp BS_GUARD
        ret nz
        call rand
        and 15
        cp (iy+OP_READ)
        ret nc
        ld a,(THIGH)            ; at the face: guard up (0); at the body: down (1)
        xor 1
        ld (BGUARD),a
        ld a,40
        ld (BGTIM),a
        ret

; a punch thrown into his guard: maybe he sways out of the way, and maybe
; comes straight back with a quick one.  nz = he evaded it
bevade: ld b,15                  ; in his guard: his full chance
bevadeb: push bc
        call rand
        pop bc
        and b
        cp (iy+OP_EVADE)
        jr c,bv1
        xor a
        ret
bv1:    ld a,10
        ld (BSLIP),a
        ld a,SND_WHOOSH
        call sndq
        call rand               ; half the time, a quick counter
        and 1
        jr z,bv2
        ld a,(iy+OP_TACTIC)     ; the counter-puncher answers with the uppercut
        cp TC_COUNTER
        ld a,2
        jr z,bv3
        call rand
        and 3
        cp 2                    ; others: a hook or a jab, never the slow uppercut
        jr nz,bv3
        inc a
bv3:    call startatk
        xor a
        ld (BFEINT),a
        ld a,1
        ld (BCHAIN),a
        ld a,12
        ld (BTIM),a
bv2:    or 1
        ret
brutus: call bmove
        ld a,(BST)
        ld hl,btab
        jp jumptab
btab:   dw br_guard,br_tell,br_attack,br_open,br_hit,br_stun,br_rest,br_rest,br_blockf,br_open

br_rest: ret

br_guard: ld a,(BGTIM)           ; now and then he switches his guard
        dec a
        ld (BGTIM),a
        jr nz,bg1
        ld a,(BGUARD)
        xor 1
        ld (BGUARD),a
        call rand
        and 63
        add a,80
        ld (BGTIM),a
bg1:    ld a,(BTIM)
        dec a
        ld (BTIM),a
        ret nz
        xor a
        ld (BCHAIN),a
bg1a:   call pickatk            ; his routine: a = the punch, or 4 to show off
        cp 4
        jr c,bg2r
        ld a,BS_TAUNT
        ld (BST),a
        ld a,70
        ld (BTIM),a
        ret
bg2r:   push af                 ; hit and run: start a burst
        ld a,(iy+OP_TACTIC)
        cp TC_RUN
        jr nz,bg2s
        call rand
        and 1
        inc a                   ; 1-2 more after this one,
        ld b,a
        ld a,(BHP)
        cp 48
        jr nc,bg2t
        inc b                   ; 3 when he's hurt
bg2t:   ld a,b
        ld (BBURST),a
bg2s:   pop af
        jp bg2
; a = a punch from his mix (out of 16): 0 hook R, 1 hook L, 2 uppercut, 3 jab
bgmix:  call rand
        and 15
        ld b,0
        cp (iy+OP_MIX)
        jr c,bgm9
        inc b
        cp (iy+OP_MIX+1)
        jr c,bgm9
        inc b
        cp (iy+OP_MIX+2)
        jr c,bgm9
        inc b
bgm9:   ld a,b
        ret

; a = his next punch: his routine three times in four (so it can be learned),
; his mix the rest; 4 = stop and show off
pickatk: call rand
        and 3
        jr z,bgmix
        ld a,(iy+OP_TACTIC)
        add a,a
        ld c,a
        ld b,0
        ld hl,patterns
        add hl,bc
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        ld a,(BPAT)
        ld c,a
        add hl,bc
        ld a,(hl)
        cp 0ffh
        jr nz,pk1
        xor a                   ; round again
        ld (BPAT),a
        jr pickatk
pk1:    push af
        ld a,(BPAT)
        inc a
        ld (BPAT),a
        pop af
        cp 4                    ; showing off: only a show-off does
        jr nz,pk2
        bit 4,(iy+OP_FLAGS)
        ret nz
        ld a,3
        ret
pk2:    ld b,a
        ld a,(iy+OP_TACTIC)     ; the counter-puncher, hurt, goes for the knockout
        cp TC_COUNTER
        jr nz,pk3
        ld a,(BHP)
        cp 48
        jr nc,pk3
        call rand
        and 1
        ld a,2
        ret nz
pk3:    ld a,b
        ret

; the routines: 0 hook from his right, 1 from his left, 2 uppercut, 3 jab, 4 show off
patterns: dw pat_show,pat_run,pat_press,pat_counter
pat_show: db 3,3,0,4,3,3,1,4,3,0,1,4,0ffh        ; jab, jab, hook - and then he has to show off
pat_run: db 3,0,3,1,0,3,1,2,0ffh                 ; quick ones, in bursts
pat_press: db 0,1,0,2,1,0,1,2,0ffh               ; hooks from both sides, then the uppercut
pat_counter: db 3,2,3,0,2,1,2,0ffh               ; the jab to measure, then uppercuts

bg2:
startatk: ld (BATK),a
        ld c,a
        ld b,0
        push iy
        pop hl
        add hl,bc
        ld de,OP_TELL
        add hl,de
        ld a,(ROUND)            ; quicker each round and at harder settings
        dec a
        ld b,a
        add a,a
        add a,b                 ; 3 per round
        ld b,a
        ld a,(DIFF)
        add a,a
        add a,a                 ; 4 per level
        add a,b
        ld b,a
        bit 3,(iy+OP_FLAGS)     ; angry when hurt
        jr z,sa1
        ld a,(BHP)
        cp 48
        jr nc,sa1
        ld a,b
        add a,8
        ld b,a
sa1:    ld a,(hl)
        sub b
        jr c,sa2
        cp 8
        jr nc,bg3
sa2:    ld a,8
bg3:    ld (BTIM),a
        xor a
        ld (BFEINT),a
        bit 0,(iy+OP_FLAGS)     ; a faker: half his hooks start on the other side
        jr z,bg4
        ld a,(BATK)
        cp 2
        jr nc,bg4
        call rand
        and 1
        jr z,bg4
        ld a,(BTIM)
        ld (BFEINT),a           ; the switch comes when the real wind-up starts
        add a,12
        ld (BTIM),a
        ld a,(BATK)
        xor 1
        ld (BATK),a
bg4:    ld a,BS_TELL
        ld (BST),a
        xor a
        ld (BHITS),a
        ld (BCOMBO),a
        ld (BDIZZY),a
        ret

br_tell: ld a,(BTIM)
        dec a
        ld (BTIM),a
        jr z,bt1
        ld b,a
        ld a,(BFEINT)
        cp b
        ret nz
        ld a,(BATK)             ; the fake: switch to the other hand
        xor 1
        ld (BATK),a
        xor a
        ld (BFEINT),a
        ld a,SND_WHOOSH
        jp sndq
bt1:    ld a,BS_ATTACK
        ld (BST),a
        xor a
        ld (BTIM),a
        ld (BMISS),a
        ret

br_attack: ld a,(BTIM)
        inc a
        ld (BTIM),a
        cp 4
        jr nz,ba3
        ; the punch arrives: did Tommy get out of the way?
        ld a,(BATK)
        ld c,a
        ld b,0
        ld hl,avoid
        add hl,bc
        call tdef
        and (hl)
        jr z,ba1
        jp defended
ba1:    ld a,(TST)              ; can't hit a man who's already down
        cp T_DOWN
        ret z
        call judge_b_hit
        push iy
        pop hl
        add hl,bc
        ld de,OP_DMG
        add hl,de
        ld a,(hl)               ; Tommy rolls with it: five eighths of the punch
        ld b,a
        srl b
        srl b
        sub b                   ; - a quarter
        srl b
        sub b                   ; - an eighth
        ld b,a
        ld a,(DIFF)             ; (more on the harder settings)
        add a,b
        ld b,a
        ld a,(THP)
        sub b
        jr nc,ba2
        xor a
ba2:    ld (THP),a
        ld a,T_HIT
        ld (TST),a
        xor a
        ld (TTIM),a
        ld a,1
        ld (FXT),a
        ld a,8
        ld (FXTIM),a
        ld a,(OPX)
        sra a
        add a,TX0+16
        ld (FXX),a
        ld a,TY0+44
        ld (FXY),a
        ld a,(BATK)
        cp 2
        ld a,SND_HIT
        jr nz,ba2a
        ld a,SND_BIG
ba2a:   call sndq
        ld a,(THP)
        or a
        ret nz
        jp tknockdown
ba3:    cp (iy+OP_RECOVER)
        ret c
        ld a,(BBURST)           ; hit and run: the rest of the burst, quick
        or a
        jr z,ba3r
        dec a
        ld (BBURST),a
        call pickatk
        cp 4
        jr c,ba3q
        ld a,3
ba3q:   call startatk
        xor a
        ld (BFEINT),a
        ld a,1
        ld (BCHAIN),a
        ld a,13
        ld (BTIM),a
        ret
ba3r:   ld a,(iy+OP_TACTIC)     ; the burst's over: run for the far side
        cp TC_RUN
        jr nz,ba3s
        ld a,(OPX)
        bit 7,a
        ld a,(iy+OP_RANGE)
        jr nz,ba3t
        neg
ba3t:   ld (OTX),a
        ld a,-8
        ld (OTY),a
ba3s:   ld a,(BCHAIN)           ; one follow-up at most
        or a
        jr nz,ba3a
        bit 1,(iy+OP_FLAGS)     ; a combo man: a jab, then a quick hook
        jr z,ba3f
        ld a,(BATK)
        cp 3
        jr nz,ba3f
        call rand
        and 1
        jr ba3c
ba3f:   bit 6,(iy+OP_FLAGS)     ; a flurry: half his hooks get a second from the other side
        jr z,ba3a
        ld a,(BATK)
        cp 2
        jr nc,ba3a
        call rand
        and 1
        jr z,ba3a
        ld a,(BATK)
        xor 1
ba3c:   push af
        ld a,1
        ld (BCHAIN),a
        pop af
        call startatk
        xor a
        ld (BFEINT),a
        ld a,17
        ld (BTIM),a
        ret
ba3a:   ld a,(BMISS)
        or a
        jr z,ba4
        ld a,BS_OPEN            ; he missed: wide open for a moment
        ld (BST),a
        ld a,(iy+OP_OPEN)
        ld (BTIM),a
        ret
ba4:    ld a,BS_GUARD
        ld (BST),a
        call rand
        and 31
        add a,(iy+OP_PACE)
        ld (BTIM),a
        ret

avoid:  db 06h,05h,03h,07h      ; 1 dodge left, 2 dodge right, 4 duck

; Tommy's defence right now: 1 dodging left, 2 right, 4 ducking
tdef:   ld a,(TBMODE)
        or a
        jr z,tdf0
        ld a,(TST)              ; on the trackball it's where he is
        cp T_HIT
        jr nc,tdfn
        ld a,(TBY)
        cp 8
        jp m,tdfa
        ld a,4
        ret
tdfa:   ld a,(TBX)
        cp -13
        jp p,tdfb
        ld a,1
        ret
tdfb:   cp 14
        jp m,tdfn
        ld a,2
        ret
tdfn:   xor a
        ret
tdf0:   ld a,(TST)
        cp T_DUCK
        jr nz,tdf1
        ld a,4
        ret
tdf1:   cp T_DODGEL
        jr z,tdf2
        cp T_DODGER
        jr z,tdf2
        xor a
        ret
tdf2:   ld a,(TTIM)
        cp 21
        ld a,0
        ret nc                  ; on the way back: too late
        ld a,(TST)
        ret                     ; 1 or 2

br_open: ld a,(BTIM)            ; open, or showing off
        dec a
        ld (BTIM),a
        ret nz
        xor a
        ld (BDIZZY),a
        jr bguardnow

br_hit:  ld a,(BTIM)
        dec a
        ld (BTIM),a
        ret nz
        ld a,(BRET)
        cp BS_OPEN
        jr z,bh0
        cp BS_TAUNT
        jr nz,bguardnow
bh0:    ld a,BS_OPEN
        ld (BST),a
        ld a,(BRETT)
        cp 10
        jr nc,bh1
        ld a,10
bh1:    ld (BTIM),a
        ret

br_stun: ld a,(BTIM)
        dec a
        ld (BTIM),a
        ret nz
        ld a,BS_OPEN
        ld (BST),a
        ld a,(iy+OP_OPEN)
        sub 4
        ld (BTIM),a
        ret

br_blockf: ld a,(BTIM)
        dec a
        ld (BTIM),a
        ret nz
        ld a,3                  ; then a quick jab
        jp startatk

bguardnow: ld a,BS_GUARD
        ld (BST),a
        call rand
        and 31
        add a,(iy+OP_PACE)
        sub 10
        ld (BTIM),a
        ret

; ---- knockdowns ----
bknockdown: call judge_t_down
        ld a,G_BDOWN
        ld (GSTATE),a
        ld a,BS_DOWN
        ld (BST),a
        xor a
        ld (BDIZZY),a
        ld (COUNT),a
        ld a,T_IDLE
        ld (TST),a
        ld a,60
        ld (CNTTIM),a
        ld a,(BDOWNS)
        inc a
        ld (BDOWNS),a
        dec a                   ; he gets up at his count + 2 per knockdown after the first
        add a,a
        add a,(iy+OP_GETUP)
        ld (GETUP),a
        ld a,(BDOWNS)
        cp 3
        jr c,bk1
        ld a,11                 ; the third time he stays down
        ld (GETUP),a
bk1:    ld a,240
        call cheer
        ld de,0500h
        call addscore
        ld a,SND_CHEER
        call sndq
        call clrmsg
        ld hl,S_DOWN
        ld c,MSGY
        ld a,1
        jp printc

st_bdown: call hud
        call breath             ; Tommy gets his breath back during the count
        ld a,(CNTTIM)
        dec a
        ld (CNTTIM),a
        ret nz
        ld a,40
        ld (CNTTIM),a
        ld a,(COUNT)
        inc a
        ld (COUNT),a
        call showcount
        ld a,(COUNT)
        ld b,a
        ld a,(GETUP)
        cp b
        jr nz,bd1
        ; he's up
        ld a,(BDOWNS)
        ld b,a
        add a,a
        add a,a
        add a,a                 ; 8 per knockdown
        ld b,a
        ld a,96
        sub b
        ld (BHP),a
        jr fightagain
bd1:    ld a,(COUNT)
        cp 10
        ret c
        ld a,1                  ; out: Tommy wins
        ld (WINNER),a
        ld a,(BDOWNS)
        cp 3
        ld a,0
        jr c,bd2
        inc a
bd2:    ld (HOW),a
        ld de,5000h
        call addscore
        jp to_result

fightagain: ld a,G_FIGHT
        ld (GSTATE),a
        xor a
        ld (OTX),a
        ld (OTY),a
        ld a,BS_GUARD
        ld (BST),a
        ld a,T_IDLE
        ld (TST),a
        ld a,60
        ld (BTIM),a
        call clrmsg
        ld hl,S_FIGHT
        ld c,MSGY
        ld a,1
        call printc
        ld a,50
        ld (MSGTIM),a
        ret

showcount: call clrmsg
        ld a,1
        ld (TCOL),a
        ld bc,0d00h+MSGY
        call celladdr
        ex de,hl
        ld a,(COUNT)
        call put2
        ld a,SND_COUNT
        jp sndq

tknockdown: call judge_b_down
        ld a,G_TDOWN
        ld (GSTATE),a
        ld a,T_DOWN
        ld (TST),a
        xor a
        ld (COUNT),a
        ld (TMASH),a
        ld a,BS_CHEER
        ld (BST),a
        ld a,60
        ld (CNTTIM),a
        ld a,(TDOWNS)
        inc a
        ld (TDOWNS),a
        ld a,(TRDOWNS)
        inc a
        ld (TRDOWNS),a
        add a,a                 ; taps needed: 8 + 4 per knockdown this round
        add a,a
        add a,8
        ld (MASHNEED),a
        ld a,(TRDOWNS)
        cp 3
        jr c,tk1
        ld a,255
        ld (MASHNEED),a
tk1:    xor a
        ld (SPIN),a
        ld a,150
        call cheer
        call clrmsg
        ld hl,S_GETUP
        ld c,MSGY+2
        ld a,0
        jp printc

st_tdown: call hud
        ld a,(SPIN)             ; a good spin of the ball counts as a tap
        cp 40
        jr c,tdn00
        sub 40
        ld (SPIN),a
        jr tdn01
tdn00:  ld a,(INE)
        and J_B1|J_B2
        jr z,tdn1
tdn01:
        ld a,(TMASH)
        inc a
        ld (TMASH),a
        ld b,a
        ld a,(MASHNEED)
        cp b
        jr nz,tdn1
        ; up again
        ld a,(TRDOWNS)          ; up with 80, then 64
        add a,a
        add a,a
        add a,a
        add a,a                 ; 16 per knockdown this round
        ld b,a
        ld a,96
        sub b
        jr nc,tdn0
        ld a,48
tdn0:   ld (THP),a
        jp fightagain
tdn1:   ld a,(CNTTIM)
        dec a
        ld (CNTTIM),a
        ret nz
        ld a,40
        ld (CNTTIM),a
        ld a,(COUNT)
        inc a
        ld (COUNT),a
        call showcount
        ld hl,S_GETUP
        ld c,MSGY+2
        ld a,0
        call printc
        ld a,(COUNT)
        cp 10
        ret c
        ld a,2
        ld (WINNER),a
        ld a,(TRDOWNS)
        cp 3
        ld a,0
        jr c,tdn2
        inc a
tdn2:   ld (HOW),a
        jp to_result

; ---- between rounds ----
st_rndend: call hud
        ld a,(GTIM)
        inc a
        ld (GTIM),a
        cp 150
        ret c
        ld a,(ROUND)
        cp 3
        jr nc,decide
        inc a
        ld (ROUND),a
        ld a,(THP)              ; a breather in the corner: Tommy gets a third of it back
        add a,32
        cp 97
        jr c,re1
        ld a,96
re1:    ld (THP),a
        ld a,(BHP)
        add a,24
        cp 97
        jr c,re2
        ld a,96
re2:    ld (BHP),a
        jp to_intro

 ; weighted judges' points, then remaining health
decide: ld a,2
        ld (HOW),a
        ld hl,(TJUDGE)
        ld de,(BJUDGE)
        or a
        sbc hl,de
        jr z,dc1
        ld a,1
        jr nc,dc2
        inc a
        jr dc2
dc1:    ld a,(BHP)
        ld b,a
        ld a,(THP)
        cp b
        ld a,1
        jr nc,dc2
        inc a
dc2:    ld (WINNER),a

to_result: ld a,G_RESULT
        ld (GSTATE),a
        xor a
        ld (GTIM),a
        ld (GTIM+1),a
        ld (BDIZZY),a
        call clrmsg
        ld a,(WINNER)
        cp 1
        jr nz,tr1
        ld a,T_WIN
        ld (TST),a
        ld a,(BST)
        cp BS_DOWN
        jr z,tr0
        ld a,BS_OPEN
        ld (BST),a
        ld a,255
        ld (BTIM),a
tr0:    ld hl,S_TWINS
        jr tr2
tr1:    ld a,BS_CHEER
        ld (BST),a
        ld a,(TST)
        cp T_DOWN
        jr z,tr1a
        ld a,T_HIT
        ld (TST),a
tr1a:   ld hl,S_TLOSES
tr2:    ld c,MSGY
        ld a,1
        call printc
        ld a,(HOW)
        ld hl,S_BYKO
        or a
        jr z,tr3
        ld hl,S_BYTKO
        dec a
        jr z,tr3
        ld hl,S_POINTS
tr3:    ld c,MSGY+2
        ld a,0
        call printc
        ld a,(WINNER)
        cp 1
        jr z,tr4
        ld a,(DEMO)
        or a
        jr nz,tr4
        ld hl,S_GAMEOVER
        ld c,MSGY+4
        ld a,2
        call printc
tr4:    ld a,SND_CHEER
        jp sndq

st_result: ld a,30
        call cheer
        call hud
        ld a,(TST)              ; hold the poses
        cp T_HIT
        jr nz,rs0
        xor a
        ld (TTIM),a
rs0:    ld a,(DEMO)
        or a
        jr z,rs1
        ld hl,(GTIM)
        ld de,200
        or a
        sbc hl,de
        jp nc,to_title
rs1:    ld hl,(GTIM)
        inc hl
        ld (GTIM),hl
        ld de,360
        or a
        sbc hl,de
        ret c
        ld a,(DEMO)
        or a
        jp nz,to_title
        ld a,(WINNER)
        cp 1
        jp nz,gameover          ; beaten: the high score table, then the start
        ld a,(OPPNUM)           ; won: the next man; the belt after the fourth
        inc a
        jr nz,rs2
        dec a
rs2:    ld (OPPNUM),a
        cp 4
        jp nz,to_bout
        ; fall into the championship

to_champ: ld a,G_CHAMP
        ld (GSTATE),a
        xor a
        ld (GTIM),a
        ld (GTIM+1),a
        ld a,T_WIN
        ld (TST),a
        call clstext
        ld hl,S_CHAMP1
        ld c,MSGY - 2
        ld a,1
        call printc
        ld hl,S_CHAMP2
        ld c,MSGY
        ld a,0
        call printc
        ld hl,S_CHAMP3
        ld c,MSGY + 1
        ld a,0
        call printc
        ld de,9999h             ; a belt's worth of points
        call addscore
        ld a,SND_CHEER
        jp sndq

st_champ: ld a,60
        call cheer
        call hud
        ld hl,(GTIM)
        inc hl
        ld (GTIM),hl
        ld de,600
        or a
        sbc hl,de
        ret c
        jp to_bout              ; and on: there's always another challenger



; ---- the high score table ----
; the lower half of the title page shows it
hspage: ld a,1
        ld (TPAGE),a
        ld c,19
hp0:    push bc
        call clrrow
        pop bc
        inc c
        ld a,c
        cp 30
        jr c,hp0
        ld hl,S_TOPTEN
        ld c,19
        ld a,1
        call printc
        ld ix,HSTAB
        ld c,20                 ; row
        ld b,1                  ; rank
hp1:    push bc
        ld a,b                  ; rank, right-aligned in columns 2-3
        cp 10
        ld a,0
        ld (TCOL),a
        push bc
        ld b,2
        jr c,hp2
        ld b,1
hp2:    call celladdr
        ex de,hl
        pop bc
        ld a,b
        cp 10
        jr c,hp3
        ld a,1
        call putde
        xor a
hp3:    call putde
        ld a,CH_DOT
        call putde
        pop bc
        push bc                 ; initials, columns 6-8
        ld a,1
        ld (TCOL),a
        ld b,6
        call celladdr
        ex de,hl
        ld a,(ix+3)
        call asc2ch
        call putde
        ld a,(ix+4)
        call asc2ch
        call putde
        ld a,(ix+5)
        call asc2ch
        call putde
        pop bc
        push bc                 ; score, columns 11-16
        xor a
        ld (TCOL),a
        ld b,11
        call celladdr
        ex de,hl
        ld a,(ix+0)
        call putbcd
        ld a,(ix+1)
        call putbcd
        ld a,(ix+2)
        call putbcd
        pop bc
        push bc                 ; BOUT n, columns 19-25
        ld hl,S_BOUT
        ld b,19
        ld a,4
        call print
        pop bc
        push bc
        ld a,4
        ld (TCOL),a
        ld b,24
        call celladdr
        ex de,hl
        ld a,(ix+6)
        call putbcd
        ld de,7
        add ix,de
        pop bc
        inc c
        inc b
        ld a,b
        cp 11
        jp c,hp1
        ret

; a = the character code for ASCII a (digits, A-Z, '.', anything else a space)
asc2ch: cp '0'
        jr c,ac9
        cp '9'+1
        jr nc,ac1
        sub '0'
        ret
ac1:    cp 'A'
        jr c,ac9
        cp 'Z'+1
        jr nc,ac9
        sub 'A'-10
        ret
ac9:    cp '.'
        ld a,CH_DOT
        ret z
        ld a,CH_SP
        ret

; carry set if SCORE beats the entry at ix (uses a and d only)
cmpscore: ld a,(ix+0)
        ld d,a
        ld a,(SCORE+2)
        cp d
        jr nz,cs1
        ld a,(ix+1)
        ld d,a
        ld a,(SCORE+1)
        cp d
        jr nz,cs1
        ld a,(ix+2)
        ld d,a
        ld a,(SCORE)
        cp d
        jr nz,cs1
        or a                    ; equal: not better
        ret
cs1:    ccf                     ; cp left carry for "less"; not equal, so this is "more"
        ret

; Tommy is beaten: into the table if the score's good enough
gameover: ld ix,HSTAB+63
        call cmpscore
        jr c,go0
        call to_title           ; not this time: straight to the table
        call hspage
        ld hl,256
        ld (GTIM),hl
        ret
go0:    ld ix,HSTAB
        ld b,0
go1:    call cmpscore
        jr c,go2
        ld de,7
        add ix,de
        inc b
        jr go1
go2:    ld a,b
        ld (ENTPOS),a
        ld a,9                  ; move the entries below down one
        sub b
        jr z,go3
        ld c,a
        add a,a
        add a,a
        add a,a
        sub c                   ; 7 bytes each
        ld c,a
        ld b,0
        ld hl,HSTAB+62
        ld de,HSTAB+69
        lddr
go3:    ld a,(SCORE+2)
        ld (ix+0),a
        ld a,(SCORE+1)
        ld (ix+1),a
        ld a,(SCORE)
        ld (ix+2),a
        ld a,'A'
        ld (ix+3),a
        ld (ix+4),a
        ld (ix+5),a
        ld a,(OPPNUM)           ; the bout he got to, in BCD
        inc a
        cp 99
        jr c,go4
        ld a,99
go4:    ld b,0
go5:    cp 10
        jr c,go6
        sub 10
        inc b
        jr go5
go6:    ld c,a
        ld a,b
        rlca
        rlca
        rlca
        rlca
        or c
        ld (ix+6),a
        xor a
        ld (ENTCH),a
        ld (TBACC),a
        ld hl,30*60             ; half a minute to choose
        ld (ENTTIM),hl
        ld a,G_ENTRY
        ld (GSTATE),a
        call clstext
        ld hl,S_NEWHI
        ld c,6
        ld a,1
        call printc
        ld hl,S_ENTER
        ld c,8
        ld a,0
        call printc
        ld hl,S_ENTH1
        ld c,27
        ld a,4
        call printc
        ld hl,S_ENTH2
        ld c,28
        ld a,4
        call printc
        ld a,SND_CHEER
        jp sndq

; hl = the entry being written
entptr: ld a,(ENTPOS)
        ld b,a
        add a,a
        add a,a
        add a,a
        sub b
        ld c,a
        ld b,0
        ld hl,HSTAB
        add hl,bc
        ret

st_entry: ld a,30
        call cheer
        ld hl,(ENTTIM)
        dec hl
        ld (ENTTIM),hl
        ld a,h
        or l
        jp z,entdone
        call entptr
        ld a,(ENTCH)
        add a,3
        ld c,a
        ld b,0
        add hl,bc               ; hl = the letter
        ld a,(INE)
        and J_U
        jr nz,en_up
        ld a,(INE)
        and J_D
        jr nz,en_dn
        ld a,(TBDY)             ; or roll the ball: down for the next letter
        ld b,a
        ld a,(TBACC)
        add a,b
        ld (TBACC),a
        bit 7,a
        jr nz,en1
        cp 14
        jr c,en3
        xor a
        ld (TBACC),a
        jr en_dn
en1:    cp -14+1
        jr nc,en3
        xor a
        ld (TBACC),a
en_up:  ld a,(hl)               ; previous letter: Z..A, then space, then '.'
        cp 'A'
        jr z,eu1
        cp ' '
        jr z,eu2
        cp '.'
        jr z,eu3
        dec a
        jr en2
eu1:    ld a,' '
        jr en2
eu2:    ld a,'.'
        jr en2
eu3:    ld a,'Z'
        jr en2
en_dn:  ld a,(hl)               ; next letter: A..Z, '.', space
        cp 'Z'
        jr z,ed1
        cp '.'
        jr z,ed2
        cp ' '
        jr z,ed3
        inc a
        jr en2
ed1:    ld a,'.'
        jr en2
ed2:    ld a,' '
        jr en2
ed3:    ld a,'A'
en2:    ld (hl),a
        ld a,SND_COUNT
        call sndq
en3:    ld a,(INE)
        and J_B1
        jr z,en4
        ld a,(ENTCH)            ; B1: the next letter, or done
        inc a
        ld (ENTCH),a
        cp 3
        jp nc,entdone
        ld a,SND_BLOCK
        call sndq
        jr en5
en4:    ld a,(INE)
        and J_B2
        jr z,en5
        ld a,(ENTCH)            ; B2: back one
        or a
        jr z,en5
        dec a
        ld (ENTCH),a
en5:    call entptr             ; show the three letters, the one being chosen blinking
        push hl
        ld bc,0c0fh
        call celladdr
        ex de,hl
        pop hl
        inc hl
        inc hl
        inc hl
        ld a,1
        ld (TCOL),a
        ld b,0
en6:    ld a,(ENTCH)
        cp b
        jr nz,en7
        ld a,(FRAME)
        and 8
        jr z,en7
        ld a,36                 ; blink: nothing this frame
        jr en8
en7:    ld a,(hl)
        call asc2ch
en8:    push bc
        call putde
        pop bc
        inc hl
        inc b
        ld a,b
        cp 3
        jr c,en6
        ret

entdone: call to_title          ; then the table, with the new name in it
        call hspage
        ld hl,256
        ld (GTIM),hl
        ret

; ---- made-up opponents: past the fourth, every bout brings a new man,
;      a little quicker and harder-hitting than the last ----
genopp: ld a,(OPPNUM)          ; his own level: up one every other bout
        srl a
        dec a
        jr nz,gn0
        inc a
gn0:    cp 40                   ; (and the lap's aggression goes on top)
        jr c,gn0a
        ld a,40
gn0a:   ld (GLEV),a
        call rand               ; a body
        and 3
        ld (GBODY),a
        add a,a
        ld c,a
        ld b,0
        ld hl,opps
        add hl,bc
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        ld de,GENREC
        ld bc,OP_SIZE
        ldir
gn1:    call rand               ; and someone else's colours
        and 7
        cp 5
        jr nc,gn1
        ld c,a
        ld b,0
        ld hl,looks
        add hl,bc
        ld a,(GBODY)
        ld c,a
        ld a,(hl)
        push hl
        ld hl,bodycol
        add hl,bc
        cp (hl)
        pop hl
        jr z,gn1
        inc a
        ld (GENREC+OP_COL),a
        ld de,GENNAME           ; a name
        ld hl,fnames
        push hl                 ; (rand uses hl)
        call rand
        pop hl
        and 15
        call strcpyi
        ld a,CH_SP
        ld (de),a
        inc de
        call rand
        and 15
        ld hl,lnames
        call strcpyi
        ld a,0ffh
        ld (de),a
        ld hl,GENNAME
        ld (GENREC+OP_NAME),hl
        call rand
        and 15
        ld hl,nicks
        call ptridx
        ld (GENREC+OP_NICK),hl
        ld a,(GLEV)             ; wind-ups: a frame quicker each bout, never under 12
        ld b,a
        ld a,34
        sub b
        jr c,gn2
        cp 12
        jr nc,gn3
gn2:    ld a,12
gn3:    ld b,a
        call rand
        and 3
        ld c,a
        ld a,b
        sub c
        ld (GENREC+OP_TELL),a
        ld (GENREC+OP_TELL+1),a
        add a,8
        ld (GENREC+OP_TELL+2),a
        ld a,(GLEV)
        srl a
        srl a
        ld b,a
        ld a,14
        sub b
        jr c,gn4
        cp 8
        jr nc,gn5
gn4:    ld a,8
gn5:    ld (GENREC+OP_TELL+3),a
        ld a,(GLEV)             ; damage: up a point every other bout
        srl a
        add a,14
        cp 26
        jr c,gn6
        ld a,26
gn6:    ld (GENREC+OP_DMG),a
        ld (GENREC+OP_DMG+1),a
        add a,8
        ld (GENREC+OP_DMG+2),a
        ld a,(GLEV)
        srl a
        srl a
        add a,8
        cp 14
        jr c,gn7
        ld a,14
gn7:    ld (GENREC+OP_DMG+3),a
        call rand               ; his mix of punches
        and 3
        add a,3
        ld (GENREC+OP_MIX),a
        ld b,a
        call rand
        and 3
        add a,3
        add a,b
        ld (GENREC+OP_MIX+1),a
        ld b,a
        call rand
        and 3
        inc a
        add a,b
        ld (GENREC+OP_MIX+2),a
        ld a,(GLEV)             ; less rest between punches, less time open
        ld b,a
        ld a,40
        sub b
        jr c,gn8
        cp 16
        jr nc,gn9
gn8:    ld a,16
gn9:    ld (GENREC+OP_PACE),a
        ld a,(GLEV)
        srl a
        ld b,a
        ld a,24
        sub b
        cp 12
        jr nc,gn10
        ld a,12
gn10:   ld (GENREC+OP_OPEN),a
        xor a                   ; tougher, from bout 8 on, half the time
        ld (GENREC+OP_TOUGH),a
        ld a,(GLEV)
        cp 4
        jr c,gn11
        call rand
        and 1
        jr z,gn11
        ld a,-1
        ld (GENREC+OP_TOUGH),a
gn11:   ld a,(GLEV)             ; abilities: two, then one more every three bouts, up to five
        ld b,0
gn12:   cp 3
        jr c,gn13
        sub 3
        inc b
        jr gn12
gn13:   ld a,b
        add a,2
        cp 5
        jr c,gn14
        ld a,5
gn14:   ld b,a
        xor a
        ld (GENREC+OP_FLAGS),a
gn15:   push bc
        call rand
        and 7
        ld c,a
        ld b,0
        ld hl,flagbits
        add hl,bc
        ld a,(hl)
        cp OF_TAUNT             ; showing off is for the early ones
        jr nz,gn16
        ld a,(GLEV)
        cp 4
        ld a,OF_TAUNT
        jr c,gn16
        xor a
gn16:   ld hl,GENREC+OP_FLAGS
        or (hl)
        ld (hl),a
        pop bc
        djnz gn15
        ld a,(GLEV)             ; gets up sooner
        srl a
        srl a
        add a,4
        cp 7
        jr c,gn17
        ld a,7
gn17:   ld (GENREC+OP_GETUP),a
        ld a,(GLEV)             ; slipperier and sharper every few bouts
        srl a
        srl a
        add a,4
        cp 11
        jr c,gn17a
        ld a,11
gn17a:  ld (GENREC+OP_EVADE),a
        ld a,(GLEV)
        srl a
        srl a
        add a,6
        cp 13
        jr c,gn17b
        ld a,13
gn17b:  ld (GENREC+OP_READ),a
        call rand               ; one of the four game plans
        and 3
        ld (GENREC+OP_TACTIC),a
        ld hl,S_TOUGHER         ; tips: one line for each of his first two abilities
        ld (GENREC+OP_TIP1),hl
        ld (GENREC+OP_TIP2),hl
        ld a,(GENREC+OP_FLAGS)
        ld c,0                  ; tips found
        ld b,0                  ; bit number
gn18:   rrca
        jr nc,gn19
        push af
        push bc
        ld a,b
        ld hl,fltips
        call ptridx
        pop bc
        ld a,c
        or a
        jr nz,gn18a
        ld (GENREC+OP_TIP1),hl
        jr gn18b
gn18a:  ld (GENREC+OP_TIP2),hl
gn18b:  inc c
        pop af
        ld d,a
        ld a,c
        cp 2
        ret nc
        ld a,d
gn19:   inc b
        bit 3,b
        jr z,gn18
        ret

; ---- the lap's aggression, worked into GENREC: quicker wind-ups, harder
;      punches, less rest, shorter openings, better at evading and reading ----
aggro:  ld a,(LAP)
        cp 12                   ; it stops climbing after 12 laps
        jr c,ag0
        ld a,12
ag0:    or a
        ret z
        ld e,a                  ; e = aggression
        add a,a
        ld d,a                  ; d = twice that
        ld hl,GENREC+OP_TELL    ; wind-ups: 2 frames quicker a lap; hooks and uppercut no less than 10, the jab 7
        ld b,3
ag1:    ld a,(hl)
        sub d
        jr c,ag1a
        cp 10
        jr nc,ag1b
ag1a:   ld a,10
ag1b:   ld (hl),a
        inc hl
        djnz ag1
        ld a,(hl)
        sub d
        jr c,ag1c
        cp 7
        jr nc,ag1d
ag1c:   ld a,7
ag1d:   ld (hl),a
        ld hl,GENREC+OP_DMG     ; punches: a point harder a lap, no more than 34
        ld b,4
ag2:    ld a,(hl)
        add a,e
        cp 34
        jr c,ag2a
        ld a,34
ag2a:   ld (hl),a
        inc hl
        djnz ag2
        ld a,e                  ; rest between punches: 3 frames less a lap, no less than 12
        add a,d
        ld c,a
        ld a,(GENREC+OP_PACE)
        sub c
        jr c,ag3
        cp 12
        jr nc,ag3a
ag3:    ld a,12
ag3a:   ld (GENREC+OP_PACE),a
        ld a,(GENREC+OP_OPEN)   ; open after a miss: 2 frames less a lap, no less than 10
        sub d
        jr c,ag4
        cp 10
        jr nc,ag4a
ag4:    ld a,10
ag4a:   ld (GENREC+OP_OPEN),a
        ld a,(GENREC+OP_EVADE)  ; evading and reading: one more in 16 a lap
        add a,e
        cp 12
        jr c,ag5
        ld a,12
ag5:    ld (GENREC+OP_EVADE),a
        ld a,(GENREC+OP_READ)
        add a,e
        cp 13
        jr c,ag6
        ld a,13
ag6:    ld (GENREC+OP_READ),a
        ld a,e                  ; up off the canvas sooner
        srl a
        ld b,a
        ld a,(GENREC+OP_GETUP)
        add a,b
        cp 8
        jr c,ag7
        ld a,8
ag7:    ld (GENREC+OP_GETUP),a
        ret

; Tommy gets his breath back: a point every two seconds while he isn't being hit,
; and a point every half second while the other man is down for the count
breath: ld a,(TST)
        cp T_HIT
        ret z
        ld a,(BST)
        cp BS_DOWN
        ld a,(FRAME)
        jr nz,bre1
        and 31
        jr bre2
bre1:   and 127
bre2:   ret nz
        ld a,(THP)
        cp 96
        ret nc
        inc a
        ld (THP),a
        ret

; hl = a name: past its first space if it's longer than the scoreboard's 12 cells
shortname: push hl
        ld b,0
sn0:    ld a,(hl)
        cp 0ffh
        jr z,sn1
        inc b
        inc hl
        jr sn0
sn1:    pop hl
        ld a,b
        cp 13
        ret c
        push hl
sn2:    ld a,(hl)
        cp 0ffh
        jr z,sn3
        inc hl
        cp CH_SP
        jr nz,sn2
        pop af                  ; (drop the saved start)
        ret
sn3:    pop hl
        ret

; a = how much lower a tall man stands: twice his face's height above Brutus's
opdrop: ld a,(iy+OP_FACEY)
        or a
        jp p,odp0
        neg
        add a,a
        ret
odp0:   xor a
        ret

; hl = word a of the table at hl
ptridx: add a,a
        ld c,a
        ld b,0
        add hl,bc
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        ret

; copy string a of the table at hl to de (without its ff); de ends after it
strcpyi: call ptridx
sc0:    ld a,(hl)
        cp 0ffh
        ret z
        ld (de),a
        inc hl
        inc de
        jr sc0

looks:  db 0,4,6,8,12           ; colour groups: Brutus, Rusty, Mako, Ike, the spare set
bodycol: db 4,6,0,8             ; each body's own (OPP0..OPP3)
flagbits: db OF_FEINT,OF_COMBO,OF_ARMOUR,OF_RAGE,OF_TAUNT,OF_SLIP,OF_FLURRY,OF_COUNTER
fltips: dw S_F0,S_F1,S_F2,S_F3,S_F4,S_F5,S_F6,S_F7
fnames: dw S_FN0,S_FN1,S_FN2,S_FN3,S_FN4,S_FN5,S_FN6,S_FN7,S_FN8,S_FN9,S_FN10,S_FN11,S_FN12,S_FN13,S_FN14,S_FN15
lnames: dw S_LN0,S_LN1,S_LN2,S_LN3,S_LN4,S_LN5,S_LN6,S_LN7,S_LN8,S_LN9,S_LN10,S_LN11,S_LN12,S_LN13,S_LN14,S_LN15
nicks:  dw S_NK0,S_NK1,S_NK2,S_NK3,S_NK4,S_NK5,S_NK6,S_NK7,S_NK8,S_NK9,S_NK10,S_NK11,S_NK12,S_NK13,S_NK14,S_NK15

; the default high scores: score (BCD, high first), initials, bout (BCD)
hsdef:  db 03h,00h,00h,"TKO",05h
        db 02h,50h,00h,"IKE",04h
        db 02h,20h,00h,"BRU",04h
        db 01h,80h,00h,"MAK",03h
        db 01h,50h,00h,"RUS",03h
        db 01h,20h,00h,"TOM",02h
        db 00h,90h,00h,"ACE",02h
        db 00h,60h,00h,"KID",01h
        db 00h,40h,00h,"MAX",01h
        db 00h,20h,00h,"LOU",01h

; ---- the demo: the computer plays Tommy, well but not perfectly ----
; returns the joystick in b
aiplay: ld a,(GSTATE)
        cp G_TDOWN
        jr nz,ai1
        ld a,(FRAME)            ; down: tap the buttons to get up
        and 2
        ld b,0
        ret z
        ld b,J_B1
        ret
ai1:    cp G_FIGHT
        ld b,0
        ret nz
        ld a,(TST)
        cp T_IDLE
        jr z,ai2
        cp T_CHARGE
        jr z,aich
        cp T_DUCK
        jr nz,aikeep
        ld a,(BST)              ; stay down while the punch is on its way
        cp BS_ATTACK
        jr z,aikeep
        cp BS_TELL
        jr z,aikeep
        ret
aich:   ld a,(BST)              ; powering up: if he's open and it's ready, throw it
        cp BS_OPEN
        jr z,aich1
        cp BS_STUN
        jr z,aich1
        cp BS_TAUNT
        jr nz,aich2
aich1:  ld a,(CHARGE)
        cp FULL
        ld b,J_SEL|J_B1
        jp nc,aiout
aich2:  ld a,(BST)              ; he's winding up: let go (the charge is kept) to dodge
        cp BS_TELL
        jp z,aiwait
        cp BS_ATTACK
        jp z,aiwait
        ld a,(CHARGE)           ; ready: let go and wait for an opening
        cp FULL
        jp nc,aiwait
        ld b,J_SEL              ; else keep charging
        jp aiout
aikeep: ld a,(AIPREV)           ; keep holding what was held
        and J_D
        ld b,a
        ret
ai2:    ld a,(AIPREV)           ; a fresh press needs a frame off first
        or a
        jr z,ai3
        xor a
        ld (AIPREV),a
        ret
ai3:    ld a,(BST)
        cp BS_TELL
        jr nz,ai6
        ld a,(BTIM)
        cp 3
        jr nc,ai5
        ld a,(AIT)              ; react: dodge, unless this one gets through
        or a
        jp nz,aiwait
        call rand
        and 7
        jr nz,ai4
        ld a,1
        ld (AIT),a
        ret
ai4:    ld a,(BATK)
        ld c,a
        ld b,0
        ld hl,aidodge
        add hl,bc
        ld b,(hl)
        jp aiout
ai5:    xor a
        ld (AIT),a
        cp 1
        ld a,(BTIM)             ; early in a slow wind-up: counter to the face
        cp 12
        jp c,aiwait
        call rand
        and 15
        jp nz,aiwait
        ld b,J_U|J_B1
        jp aiout
ai6:    xor a
        ld (AIT),a
        ld a,(BST)
        cp BS_OPEN
        jr z,ai7
        cp BS_STUN
        jr z,ai7
        cp BS_TAUNT
        jr z,ai7
        cp BS_GUARD
        jp nz,aiwait
        ld a,(CHARGE)           ; a quiet moment: power up a super punch for later
        cp FULL
        jr nc,ai6a
        ld a,(BTIM)
        cp 30
        jr c,ai6a
        call rand
        and 3
        ld b,J_SEL
        jp z,aiout
ai6a:   call rand               ; poke at whichever part he isn't covering
        and 31
        jp nz,aiwait
        ld a,(BGUARD)
        or a
        ld b,J_B2
        jp z,aiout
        ld b,J_U|J_B2
        jp aiout
ai7:    ld a,(STARS)            ; he's open: let him have it, with a super punch if one's ready
        or a
        jr nz,ai7a
        ld a,(CHARGE)
        cp FULL
        jr c,ai8
ai7a:   ld b,J_SEL|J_B1
        jp aiout
ai8:    ld a,(FRAME)
        and 8
        ld b,J_U|J_B1
        jp z,aiout
        ld b,J_U|J_B2
aiout:  ld a,b
        ld (AIPREV),a
        ret
aiwait: ld b,0
        ret
aidodge: db J_R,J_L,J_L,J_D


judge_t_hit: push af
        push hl
        push de
        ld hl,(TJUDGE)
        ld de,1
        cp 32
        jr nz,jth
        ld e,3
jth:    add hl,de
        ld (TJUDGE),hl
        pop de
        pop hl
        pop af
        ret
judge_b_hit: push af
        push hl
        push de
        ld hl,(BJUDGE)
        ld de,1
        ld a,(BATK)
        cp 2
        jr nz,jbh
        ld e,3
jbh:    add hl,de
        ld (BJUDGE),hl
        pop de
        pop hl
        pop af
        ret
judge_t_down: push hl
        push de
        ld hl,(TJUDGE)
        ld de,5
        add hl,de
        ld (TJUDGE),hl
        pop de
        pop hl
        ret
judge_b_down: push hl
        push de
        ld hl,(BJUDGE)
        ld de,5
        add hl,de
        ld (BJUDGE),hl
        pop de
        pop hl
        ret

include "chars.inc"
include "strings.inc"
include "frames.inc"

RG_TABLE: dw RG1_0,RG1_1,RG2_0,RG2_1,RG3_0,RG3_1

armour_chip: ld a,1
        jp tdamage

defended: cp 4
        jr nz,defended_evade
        ld a,(THP)
        dec a
        ld (THP),a
        jp z,tknockdown
        ld a,1
        ld (BMISS),a
        ld a,SND_BLOCK
        jp sndq
defended_evade: ld a,1
        ld (BMISS),a
        ld a,SND_WHOOSH
        jp sndq
