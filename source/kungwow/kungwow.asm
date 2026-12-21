; Kung Wow - an original kung-fu fighting game for 1943 hardware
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
; Main CPU.  Chosen Two, in white, fights a ladder of twelve opponents
; one on one, each with his own weapon, moves and weakness; the ladder
; starts over, tougher, after the twelfth.  See fight.inc (the engine)
; and ai.inc (the opponents' brains and special moves).

IN0:    equ 0c000h              ; start 1 (bit 0), coin (bit 7); active low
IN2:    equ 0c002h              ; player 2: right, left, down, up, B1, B2, B3 (bits 0-6)
IN1:    equ 0c001h              ; right, left, down, up, B1, B2 (bits 0-5)
DSW1:   equ 0c003h              ; difficulty (bits 0-1), free play (2), attract sound (3)
SNDL:   equ 0c800h
CTRL:   equ 0c804h              ; 80h = text layer on
VRAM:   equ 0d000h
SCRFG:  equ 0d800h
SCRBG:  equ 0d803h
LAYERS: equ 0d806h
SPRAM:  equ 0f000h

J_R:    equ 01h
J_L:    equ 02h
J_D:    equ 04h
J_U:    equ 08h
J_B1:   equ 10h
J_B2:   equ 20h
J_SEL:  equ 40h

; game states
G_TITLE: equ 0
G_INTRO: equ 1
G_FIGHT: equ 2
G_KO:   equ 3
G_LOSE: equ 4
G_OVER: equ 5
MSGY:   equ 12
G_ENTRY: equ 9                  ; (no initials page yet: the coin test in util.inc wants the name)

; a fighter's record (FP = Chosen Two, FO = the opponent)
QX:     equ 0                   ; where his body is across the screen
QY:     equ 1                   ; height above the floor
QJ:     equ 2                   ; jump: 0 not jumping, else the step in the jump table
QJT:    equ 3                   ; which jump table
QST:    equ 4                   ; state: ST_
QTM:    equ 5                   ; state timer
QHP:    equ 6                   ; health, 0-96
QATK:   equ 7                   ; attack in progress
QFR:    equ 8                   ; frame to draw
QFL:    equ 9                   ; grace after getting up
QKB:    equ 10                  ; frames of knock-back left
QSP:    equ 11                  ; special move running
QSTM:   equ 12                  ; and how long
QHOV:   equ 13                  ; height he holds himself at (0 = no)
QHIT:   equ 14                  ; this swing has landed
QJX:    equ 15                  ; sideways speed in a jump
QPC:    equ 16                  ; script position (2)
QWT:    equ 18
QSS:    equ 19
QJOY:   equ 20                  ; the stick and buttons he's holding (J_R is towards the other fighter)
QSA:    equ 21
QHOLD:  equ 22
QDIR:   equ 23                  ; 1 facing right (Chosen), ff facing left
QACC:   equ 24
QSPD:   equ 25                  ; walking speed, in half pixels a frame
QRB:    equ 26                  ; reach bonus for punches (a weapon)
QRK:    equ 27                  ; and for kicks
QDB:    equ 28                  ; damage bonus
QWX:    equ 29                  ; extra frames in every swing
QDEF:   equ 30                  ; damage he takes, in eighths
QAIF:   equ 31                  ; abilities: AF_
QWLK:   equ 32
QHID:   equ 33                  ; hidden in smoke
QID:    equ 34                  ; 0 Chosen, 1-12 the ladder
QFLY:   equ 35                  ; diving
QPS:    equ 36                  ; script start (2)
QSIZE:  equ 40

AF_LOWWEAK: equ 01h             ; low blows hurt him half as much again
AF_FLOATIMM: equ 02h            ; only an air attack touches him while he floats
AF_PERMHOV: equ 04h             ; hovers all the time and walks that way

ST_IDLE: equ 0
ST_DUCK: equ 1
ST_ATK: equ 2
ST_HIT: equ 3
ST_DOWN: equ 4
ST_DEAD: equ 5
ST_WIN: equ 6
ST_SPEC: equ 7
ST_DIZ: equ 8

FR_STAND: equ 0
FR_WALK1: equ 1
FR_WALK2: equ 2
FR_JUMP: equ 3
FR_DUCK: equ 4
FR_PUNCHH: equ 5
FR_PUNCHM: equ 6
FR_PUNCHL: equ 7
FR_KICKM: equ 8
FR_KICKH: equ 9
FR_KICKL: equ 10
FR_FLY: equ 11
FR_HIT: equ 12
FR_DIZZY: equ 13
FR_DOWN: equ 14
FR_WIN: equ 15

AT_PH:  equ 0
AT_PM:  equ 1
AT_PL:  equ 2
AT_KM:  equ 3
AT_KH:  equ 4
AT_KL:  equ 5
AT_FLY: equ 6
AT_JP:  equ 7

LEFTWALL: equ 28
RIGHTWALL: equ 196
MINGAP: equ 26

SND_HIT: equ 1
SND_BLOCK: equ 2
SND_WHOOSH: equ 3
SND_BELL: equ 4
SND_CHEER: equ 5
SND_BIG: equ 6
SND_COUNT: equ 7
SND_COIN: equ 8

; ---- RAM (e000-e7ff) ----
VBL:    equ 0e000h
FRAME:  equ 0e001h
INP:    equ 0e002h
INE:    equ 0e003h
SYSP:   equ 0e004h
SYSE:   equ 0e005h
GSTATE: equ 0e006h
GTIM:   equ 0e007h              ; 2 bytes
CREDITS: equ 0e009h
LIVES:  equ 0e00ah
SCORE:  equ 0e00dh              ; 3 bytes BCD, low first
OPPN:   equ 0e010h              ; 1-12
SEED:   equ 0e011h              ; 2 bytes
LV:     equ 0e013h              ; how tough: laps and difficulty
LAP:    equ 0e014h
SCENE:  equ 0e015h
RWP:    equ 0e017h              ; rounds Chosen has won against this opponent
RWO:    equ 0e018h              ; and rounds he has won
VS:     equ 0e019h              ; 1 while player 2 is in the game (a versus bout)
LADDER: equ 0e01ah              ; the ladder opponent to go back to
SPCD:   equ 0e01bh              ; player 2's special move cooldown
P2JOY:  equ 0e01ch              ; player 2's stick, turned so J_R is towards Chosen
PHURT:  equ 0e016h              ; Chosen was hit this bout
CADD:   equ 0e033h
TCOL:   equ 0e034h
SQ:     equ 0e035h
SQH:    equ 0e03dh
SQT:    equ 0e03eh
SPHASE: equ 0e03fh
OLDEND: equ 0e040h              ; 2 bytes: end of last frame's sprites
MSGTIM: equ 0e042h
SHAKE:  equ 0e043h
DEMO:   equ 0e044h
PRBASE: equ 0e055h
TPAGE:  equ 0e056h
CREPL:  equ 0e057h
DPT:    equ 0e058h              ; the demo pilot: frames left on the present move
DPJ:    equ 0e059h              ;   the stick it is holding
DPF:    equ 0e05ah              ;   1 = it has just attacked: let go of the buttons first
DEMOWAIT: equ 660               ; frames on the title page before the demo starts (11 s)
FXA:    equ 0e060h              ; effect slots, 4 bytes: timer, x, y, -   (0 spark, 1 spark, 2 dust, 3 smoke)
PRJ:    equ 0e070h              ; projectiles: 3 x 8
FP:     equ 0e100h              ; Chosen Two
FO:     equ 0e130h              ; the opponent
HSTAB:  equ 0e200h              ; high scores: 10 x 7 = score (3 BCD, high first), initials (3 ASCII), stage (BCD)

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
        ld a,50h                ; the backdrop layer and the sprites (the solid layer is unused)
        ld (LAYERS),a
        ld hl,1234h
        ld (SEED),hl
        call clstext
        ld hl,hsdef             ; the default high scores (the emulator then loads the saved ones)
        ld de,HSTAB
        ld bc,70
        ldir
        call to_title
        ei

main:   ld a,(VBL)
        or a
        jr z,main
        xor a
        ld (VBL),a
        call rand               ; keep the dice rolling
        call readin
        call coins
        call demo_chk
        ld a,(GSTATE)           ; the title page's text has no box
        cp G_TITLE
        ld a,0
        jr nz,mn2
        ld a,128
mn2:    ld (PRBASE),a
        ld a,(GSTATE)
        ld hl,states
        call jumptab
        call fx_run
        call drawall
        call sndflush
        jr main

states: dw st_title,st_intro,st_fight,st_ko,st_lose,st_over

; ---- input ----
readin: ld a,(IN1)
        cpl
        and 3fh
        ld b,a
        ld a,(IN0)              ; the coin button doubles as SELECT
        rla
        jr c,rdi1
        set 6,b
rdi1:   ld a,(INP)
        cpl
        and b
        ld (INE),a
        ld a,b
        ld (INP),a
        ld a,(IN2)              ; player 2 stands on the right: his left is towards Chosen
        cpl
        ld b,a
        and 3ch
        ld c,a
        bit 0,b
        jr z,rdi2
        set 1,c
rdi2:   bit 1,b
        jr z,rdi3
        set 0,c
rdi3:   bit 6,b
        jr z,rdi4
        set 6,c
rdi4:   ld a,c
        ld (P2JOY),a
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

include "util.inc"

; ---- the backdrop: frame k of the second tile layer is map rows 8k to 8k+7 ----
setscene: ld (SCRFG+1),a
        xor a
        ld (SCRFG),a
        ld (SCRFG+2),a
        ret

; ---- the title page ----
to_title: xor a
        ld (GSTATE),a
        ld (TPAGE),a
        ld (DEMO),a
        ld (GTIM),a
        ld (GTIM+1),a
        call clearall
        call clstext
        ld a,6
        call setscene
        ld a,128                ; outlined letters straight on the picture
        ld (PRBASE),a
        ld hl,S_HELP1
        ld c,20
        ld a,0
        call printc
        ld hl,S_HELP2
        ld c,21
        ld a,0
        call printc
        ld hl,S_HELP3
        ld c,22
        ld a,0
        call printc
        ld hl,S_HELP4
        ld c,23
        ld a,0
        call printc
        ld hl,S_HELP5
        ld c,24
        ld a,0
        call printc
        ld hl,S_COPY
        ld c,30
        ld a,4
        jp printc

st_title: ld hl,(GTIM)          ; the demo starts after a while; a coin or START starts the wait again
        inc hl
        ld a,(SYSE)
        or a
        jr z,tt_w
        ld hl,0
tt_w:   ld (GTIM),hl
        ld de,DEMOWAIT
        or a
        sbc hl,de
        jp nc,demo_start
        ld a,(FRAME)          ; PRESS START blinks; credits or free play below it
        and 20h
        jr nz,tt3
        ld c,26
        call clrrow
        jr tt4
tt3:    call freeplay
        jr nz,tt5
        ld a,(CREDITS)
        or a
        ld hl,S_INSERT
        jr z,tt6
tt5:    ld hl,S_PRESS
tt6:    ld c,26
        ld a,1
        call printc
tt4:    ld c,28
        call clrrow
        call freeplay
        ld hl,S_FREE
        jr nz,tt7
        ld hl,S_CREDIT
tt7:    ld c,28
        ld a,0
        call printc
        call freeplay
        jr nz,tt8
        ld b,18
        ld c,28
        call celladdr
        ex de,hl
        ld a,(CREDITS)
        call put2
tt8:    ld a,(SYSE)
        bit 1,a
        jr nz,tt_s2
        and 01h
        ret z
        call freeplay
        jr nz,newgame
        ld a,(CREDITS)
        or a
        ret z
        dec a
        ld (CREDITS),a
newgame: call ngsetup
        jp to_intro
tt_s2:  call freeplay           ; start 2: a game of two (two credits) that opens with a bout between them
        jr nz,tt_s3
        ld a,(CREDITS)
        cp 2
        ret c
        sub 2
        ld (CREDITS),a
tt_s3:  call ngsetup
        call vsstart
        jp to_intro
ngsetup: xor a
        ld (SCORE),a
        ld (SCORE+1),a
        ld (SCORE+2),a
        ld (LAP),a
        ld (DEMO),a
        ld a,3
        ld (LIVES),a
        ld a,1
        ld (OPPN),a
        xor a
        ld (RWP),a
        ld (RWO),a
        ld (VS),a
        call setlevel
        ret

; ---- player 2 drops in: a best-of-three bout against a random fighter, then the ladder goes on ----
dropin: ld a,(VS)
        or a
        ret nz
        ld a,(SYSE)
        and 02h
        ret z
        call freeplay
        jr nz,di1
        ld a,(CREDITS)
        or a
        ret z
        dec a
        ld (CREDITS),a
di1:    pop hl                  ; (the caller's job is over: the bout starts again)
        call vsstart
        ld a,SND_BELL
        call sndq
        jp to_intro
vsstart: ld a,1
        ld (VS),a
        ld a,(OPPN)
        ld (LADDER),a
vs1:    call rand
        and 0fh
        cp 12
        jr nc,vs1
        inc a
        ld b,a
        ld a,(LADDER)
        cp b
        jr z,vs1
        ld a,b
        ld (OPPN),a
        xor a
        ld (LV),a               ; no ladder toughness for a human
        ld (RWP),a
        ld (RWO),a
        ld (SPCD),a
        ld (PHURT),a
        ret

; the bout is over: back to the ladder where it was
vsend:  xor a
        ld (VS),a
        ld (RWP),a
        ld (RWO),a
        ld a,(LADDER)
        ld (OPPN),a
        jp setlevel

; level of toughness: laps, and the difficulty switches
setlevel: ld a,(DSW1)
        and 3
        srl a
        ld b,a
        ld a,(LAP)
        add a,b
        cp 8
        jr c,sl1
        ld a,7
sl1:    ld (LV),a
        ret

; ---- put everything away ----
clearall: ld hl,FXA
        ld de,FXA+1
        ld bc,15
        ld (hl),0
        ldir
        ld hl,PRJ
        ld de,PRJ+1
        ld bc,23
        ld (hl),0
        ldir
        ret

; ---- a bout starts ----
to_intro: ld a,G_INTRO
        ld (GSTATE),a
        xor a
        ld (GTIM),a
        ld (PHURT),a
        call clearall
        call clstext
        call setup_hero
        call setup_opp
        ld a,(OPPN)             ; the backdrop: six of them
        dec a
sc0:    cp 6
        jr c,sc1
        sub 6
        jr sc0
sc1:    ld (SCENE),a
        call setscene
        xor a
        ld (PRBASE),a
        ld hl,S_1UP
        ld bc,0100h
        ld a,1
        call print
        ld hl,S_HI
        ld bc,0f00h
        ld a,1
        call print
        ld hl,S_CHOSEN
        ld bc,0101h
        ld a,0
        call print
        call oppname
        ld a,(LIVES)
        ld hl,S_LAP
        ld bc,0f03h
        ld a,1
        call print
        ; the card: STAGE n, his name, and what to watch for
        ld hl,S_STAGE
        ld bc,0a0ch
        ld a,1
        call print
        ld b,17
        ld c,12
        call celladdr
        ex de,hl
        ld a,(OPPN)
        call put2
        call oppname_c
        ld a,(OPPN)
        add a,a
        ld e,a
        ld d,0
        ld hl,TIPTAB
        add hl,de
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        ld c,18
        ld a,0
        call printc
        ld hl,S_ROUND           ; ROUND n (best of three)
        ld bc,0a10h
        ld a,1
        call print
        ld b,17
        ld c,16
        call celladdr
        ex de,hl
        ld a,(RWP)
        ld hl,RWO
        add a,(hl)
        inc a
        call put2
        ld a,(OPPN)
        cp 1
        jr nz,ti9
        ld a,(LAP)
        or a
        jr z,ti9
        ld hl,S_LAPUP
        ld c,9
        ld a,2
        call printc
ti9:    ld a,(VS)
        or a
        ret z
        ld c,12                 ; a versus bout: no stage number, no hint
        call clrrow
        ld c,18
        call clrrow
        ld c,9
        call clrrow
        ld hl,S_VERSUS
        ld c,12
        ld a,1
        call printc
        ld hl,S_P2JOIN
        ld c,18
        ld a,0
        jp printc

; his name, on the scoreboard (right) and large on the card
oppname: ld a,(OPPN)
        add a,a
        ld e,a
        ld d,0
        ld hl,NAMETAB
        add hl,de
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        ld bc,0f01h
        ld a,0
        jp print
oppname_c: ld a,(OPPN)
        add a,a
        ld e,a
        ld d,0
        ld hl,NAMETAB
        add hl,de
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        ld c,14
        ld a,1
        jp printc

st_intro: call dropin
        call hud
        ld hl,(GTIM)
        inc hl
        ld (GTIM),hl
        ld a,l
        cp 56
        jr nz,si1
        ld c,12
        call clrrow
        ld c,14
        call clrrow
        ld c,18
        call clrrow
        ld c,16
        call clrrow
        ld c,9
        call clrrow
        ld hl,S_FIGHT
        ld c,14
        ld a,1
        call printc
        ld a,SND_BELL
        call sndq
        ret
si1:    cp 100
        ret nz
        ld c,14
        call clrrow
        ld a,(DEMO)
        or a
        jr z,si2
        ld hl,S_DEMO            ; DEMO, low on the screen, while the computer plays
        ld c,28
        ld a,1
        call printc
si2:
        ld a,G_FIGHT
        ld (GSTATE),a
        ret

; ---- the attract mode: after a while on the title page the computer plays Chosen ----
demo_start: call ngsetup        ; (a fresh game, but with no credit used and no score kept)
        ld a,1
        ld (DEMO),a
        xor a
        ld (DPT),a
        ld (DPJ),a
        ld (DPF),a
        call rand               ; one of the first eight, so that Chosen has a chance
        and 7
        inc a
        ld (OPPN),a
        jp to_intro

; a coin or START ends the demo (the title page then takes the START as usual)
demo_chk: ld a,(DEMO)
        or a
        ret z
        ld a,(SYSE)
        and 83h
        ret z
        jp to_title

; Chosen's stick: the player's, or in the demo the computer's
hero_in: ld a,(DEMO)
        or a
        jr nz,demo_pilot
        ld a,(INP)
        and 3fh
        ld (FP+QJOY),a
        ret

; the demo pilot: walks up, strikes at what is in reach, backs off now and then; well, but not perfectly
demo_pilot: ld a,(DPT)
        or a
        jr z,dp_new
        dec a
        ld (DPT),a
        ld a,(FP+QST)           ; hurt or down: forget the plan
        or a
        jr z,dp_hold
        ld a,(FP+QST)
        cp ST_ATK
        jr z,dp_hold
        xor a
        ld (DPT),a
        ld (DPF),a
        ld (FP+QJOY),a
        ret
dp_hold: ld a,(DPJ)
        ld (FP+QJOY),a
        ret
dp_new: xor a
        ld (FP+QJOY),a
        ld a,(FP+QST)
        or a
        ret nz
        ld a,(FP+QJ)
        or a
        ret nz
        ld a,(DPF)              ; it has just struck: a short rest with the buttons let go
        or a
        jr z,dp_pick
        xor a
        ld (DPF),a
        ld (DPJ),a
        call rand
        and 0fh
        add a,6
        ld (DPT),a
        ret
dp_pick: ld ix,FP
        ld iy,FO
        call gap
        bit 7,a
        jr z,dp_abs
        neg
dp_abs: ld c,a                  ; c = how far apart
        call rand
        ld b,a
        ld a,c
        cp 62
        jr nc,dp_far
        cp 46
        jr nc,dp_mid
        ; close: strike, or step back
        ld a,b
        and 7
        cp 6
        jr nc,dp_back
        ld e,a
        ld d,0
        ld hl,AIJOY
        add hl,de
        ld a,(hl)
        ld (DPJ),a
        ld (FP+QJOY),a
        ld a,3
        ld (DPT),a
        ld a,1
        ld (DPF),a
        ret
dp_back: ld a,J_L
        ld (DPJ),a
        ld (FP+QJOY),a
        ld a,10
        ld (DPT),a
        ret
dp_mid: ld a,b                  ; in between: step in, or a low kick from where he is
        and 7
        jr nz,dp_in
        ld a,J_R|J_B2
        ld (DPJ),a
        ld (FP+QJOY),a
        ld a,3
        ld (DPT),a
        ld a,1
        ld (DPF),a
        ret
dp_far: ld a,b                  ; far: walk in, now and then a jump forward
        and 15
        jr nz,dp_in
        ld a,J_U|J_R
        ld (DPJ),a
        ld (FP+QJOY),a
        ld a,2
        ld (DPT),a
        ret
dp_in:  ld a,J_R
        ld (DPJ),a
        ld (FP+QJOY),a
        ld a,b
        and 7
        add a,5
        ld (DPT),a
        ret

; ---- the fight ----
st_fight: call dropin
        call hud
        call hero_in
        ld ix,FO
        ld iy,FP
        ld a,(VS)
        or a
        jr z,sf_ai
        call p2_ctl
        jr sf_go
sf_ai:  call ai_run
sf_go:        ld ix,FP
        ld iy,FO
        call fstep
        ld ix,FO
        ld iy,FP
        call fstep
        call prj_run
        ld a,(FO+QHP)
        or a
        jp z,to_ko
        ld a,(FP+QHP)
        or a
        jp z,to_lose
        ret

; ---- player 2's controls: the stick, and B3 for his fighter's special move ----
p2_ctl: ld a,(P2JOY)
        ld (FO+QJOY),a
        ld a,(SPCD)
        or a
        jr z,p2c1
        dec a
        ld (SPCD),a
p2c1:   ld a,(FO+QST)
        or a
        ret nz
        ld a,(FO+QJ)
        or a
        ret nz
        ld a,(FO+QJOY)
        bit 6,a
        ret z
        ld a,(FO+QHOLD)
        bit 6,a
        ret nz                  ; only a fresh press
        ld a,(SPCD)
        or a
        ret nz
        ld a,(FO+QID)
        dec a
        ld e,a
        add a,a
        add a,e
        ld e,a
        ld d,0
        ld hl,SPTAB
        add hl,de
        ld a,(FO+QJOY)          ; B3: the first special; down+B3: the second; forward+B3: the third
        ld e,0
        bit 2,a
        jr z,p2c2
        ld e,1
        jr p2c3
p2c2:   bit 0,a
        jr z,p2c3
        ld e,2
p2c3:   push hl
        ld d,0
        add hl,de
        ld a,(hl)
        pop hl
        or a
        jr nz,p2c4
        ld a,(hl)               ; none there: the first
        or a
        ret z
p2c4:   ld (FO+QSP),a
        xor a
        ld (FO+QSTM),a
        ld (FO+QHIT),a
        ld (FO+QSA),a
        ld (FO+QSS),a
        ld a,ST_SPEC
        ld (FO+QST),a
        ld a,110
        ld (SPCD),a
        ret

; special moves for each fighter, three each: B3, down+B3, forward+B3 (SX_ numbers; 0 none)
SPTAB:  db 0,0,0                ; 1 Limp Lo
        db 1,2,1                ; 2 Kow Toe: darts
        db 0,0,0                ; 3 Wee Wee
        db 4,4,4                ; 4 Wing Zho: charge
        db 13,13,13             ; 5 Iron Klaw: stomp
        db 7,14,7               ; 6 Evil Debbie: float, gust
        db 5,5,5                ; 7 Big Bao: belly charge
        db 8,3,8                ; 8 Shadow Shu: smoke, stars
        db 6,6,6                ; 9 Gong Bong: rings
        db 10,11,9              ; 10 Fu Chew: whips
        db 12,12,12             ; 11 Lin Lin: spin
        db 4,3,7                ; 12 Yoo Son Ofaa

; ---- the opponent is beaten ----
to_ko:  ld a,G_KO
        ld (GSTATE),a
        xor a
        ld (GTIM),a
        ld (GTIM+1),a
        ld a,ST_WIN
        ld (FP+QST),a
        xor a
        ld (FP+QJOY),a
        ld a,SND_CHEER
        call sndq
        ld hl,RWP
        inc (hl)
        ld hl,S_W0
        ld c,12
        ld a,1
        call printc
        ; bonus: 1000, 100 for each 8 of Chosen's health, 2000 for not being touched
        ld de,1000h
        call addscore
        ld a,(FP+QHP)
        srl a
        srl a
        srl a
        jr z,ko2
        ld b,a
ko1:    push bc
        ld de,0100h
        call addscore
        pop bc
        djnz ko1
ko2:    ld a,(PHURT)
        or a
        ret nz
        ld de,2000h
        call addscore
        ld hl,S_PERFECT
        ld c,14
        ld a,2
        jp printc

st_ko:  call hud
        ld ix,FO
        ld iy,FP
        call fstep
        ld ix,FP
        ld iy,FO
        call fstep
        call prj_run
        ld hl,(GTIM)
        inc hl
        ld (GTIM),hl
        ld a,l
        cp 170
        ret nz
        ld a,(DEMO)
        or a
        jp nz,to_title          ; the demo is over after one round
        ld a,(RWP)
        cp 2
        jp c,to_intro           ; not yet: the next round, same opponent
        ld a,(VS)
        or a
        jr z,ko4
        call vsend              ; Chosen won the bout: the ladder goes on where it was
        jp to_intro
ko4:    xor a
        ld (RWP),a
        ld (RWO),a
        ld a,(OPPN)             ; the next one up; after the twelfth the ladder starts over
        inc a
        cp 13
        jr c,ko3
        ld a,1
        ld hl,LAP
        inc (hl)
ko3:    ld (OPPN),a
        call setlevel
        jp to_intro

; ---- Chosen is beaten ----
to_lose: ld a,G_LOSE
        ld (GSTATE),a
        xor a
        ld (GTIM),a
        ld (GTIM+1),a
        ld a,ST_WIN
        ld (FO+QST),a
        xor a
        ld (FO+QJOY),a
        ld hl,RWO
        inc (hl)
        ld a,(OPPN)
        add a,a
        ld e,a
        ld d,0
        ld hl,WINTAB
        add hl,de
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        ld c,12
        ld a,2
        jp printc

st_lose: call hud
        ld ix,FP
        ld iy,FO
        call fstep
        ld ix,FO
        ld iy,FP
        call fstep
        call prj_run
        ld hl,(GTIM)
        inc hl
        ld (GTIM),hl
        ld a,l
        cp 150
        ret nz
        ld a,(DEMO)
        or a
        jp nz,to_title
        ld a,(RWO)
        cp 2
        jp c,to_intro           ; he took only one round: go again
        ld a,(VS)
        or a
        call nz,vsend           ; player 2 won the bout: it costs Chosen a life, as any loss does
        xor a
        ld (RWP),a
        ld (RWO),a
        ld hl,LIVES
        dec (hl)
        jp nz,to_intro
        ; game over
        ld a,G_OVER
        ld (GSTATE),a
        xor a
        ld (GTIM),a
        ld (GTIM+1),a
        call clstext
        ld hl,S_GAMEOVER
        ld c,14
        ld a,2
        jp printc

st_over: ld hl,(GTIM)
        inc hl
        ld (GTIM),hl
        ld a,l
        cp 200
        ret nz
        call hiscore
        jp to_title

; the high score table: a new best score goes on top
hiscore: ld a,(SCORE+2)
        ld hl,HSTAB
        cp (hl)
        jr c,hs9
        jr nz,hs1
        ld a,(SCORE+1)
        inc hl
        cp (hl)
        jr c,hs9
        jr nz,hs1
        ld a,(SCORE)
        inc hl
        cp (hl)
        jr c,hs9
        jr z,hs9
hs1:    ld a,(SCORE+2)
        ld (HSTAB),a
        ld a,(SCORE+1)
        ld (HSTAB+1),a
        ld a,(SCORE)
        ld (HSTAB+2),a
        ld a,(OPPN)
        ld (HSTAB+6),a
hs9:    ret

; ---- the scoreboard ----
hud:    ld a,3                  ; Chosen's life: green
        ld (TCOL),a
        ld a,(FP+QHP)
        ld bc,0102h
        call bar
        ld a,2                  ; his: red
        ld (TCOL),a
        ld a,(FO+QHP)
        ld bc,0f02h
        call bar
        ld a,0
        ld (TCOL),a
        ld bc,0500h
        call celladdr
        ex de,hl
        ld a,(SCORE+2)
        call putbcd
        ld a,(SCORE+1)
        call putbcd
        ld a,(SCORE)
        call putbcd
        ld bc,1200h
        call celladdr
        ex de,hl
        ld a,(HSTAB)
        call putbcd
        ld a,(HSTAB+1)
        call putbcd
        ld a,(HSTAB+2)
        call putbcd
        ld a,1                  ; the lap and the lives
        ld (TCOL),a
        ld bc,1403h
        call celladdr
        ex de,hl
        ld a,(LAP)
        inc a
        call put2
        ld bc,0103h
        call celladdr
        ex de,hl
        ld a,CH_STAR
        call putde
        ld a,(LIVES)
        call put2
        ret

; ---- setting the fighters up ----
setup_hero: ld hl,FP
        ld de,FP+1
        ld bc,QSIZE-1
        ld (hl),0
        ldir
        ld ix,FP
        ld a,76
        ld (ix+QX),a
        ld a,96
        ld (ix+QHP),a
        ld a,1
        ld (ix+QDIR),a
        ld a,3
        ld (ix+QSPD),a
        ld a,8
        ld (ix+QDEF),a
        ret

; ORECS: 12 bytes per opponent: speed, jump table, punch reach, kick reach, damage, extra swing time, toughness (eighths),
;        abilities, script (2), hover height, -
ORECS:  db 2,0,22,20,2,6,8,0,0,0,0,0                    ; 1 Limp Lo: pole
        db 3,0,6,0,1,0,8,0,0,0,0,0                      ; 2 Kow Toe: darts and nunchaku
        db 4,1,0,4,0,0,10,0,0,0,0,0                     ; 3 Wee Wee: high jumps
        db 3,0,18,0,3,2,8,0,0,0,0,0                     ; 4 Wing Zho: sword and charge
        db 2,0,26,0,6,14,5,AF_LOWWEAK,0,0,0,0           ; 5 Iron Klaw: axe and stomp
        db 3,1,14,0,2,0,7,AF_FLOATIMM,0,0,0,0           ; 6 Evil Debbie: stars, fan, float
        db 2,2,0,0,5,8,5,AF_LOWWEAK,0,0,0,0             ; 7 Big Bao: belly charge
        db 4,1,4,0,2,0,9,0,0,0,0,0                      ; 8 Shadow Shu: smoke and stars
        db 2,2,0,0,3,0,7,AF_PERMHOV,0,0,14,0            ; 9 Gong Bong: floating monk
        db 3,0,40,0,3,10,8,0,0,0,0,0                    ; 10 Fu Chew: chain whip
        db 4,1,10,0,3,0,9,0,0,0,0,0                     ; 11 Lin Lin: spin
        db 4,1,22,0,5,4,6,0,0,0,0,0                     ; 12 Yoo Son Ofaa: a bit of everything
ORSCR:  dw SC1,SC2,SC3,SC4,SC5,SC6,SC7,SC8,SC9,SC10,SC11,SC12

setup_opp: ld hl,FO
        ld de,FO+1
        ld bc,QSIZE-1
        ld (hl),0
        ldir
        ld a,(OPPN)
        dec a
        ld e,a
        ld d,0
        ld l,a
        ld h,0
        add hl,hl
        add hl,hl               ; x4
        ld c,l
        ld b,h
        add hl,hl               ; x8
        add hl,bc               ; x12
        ld bc,ORECS
        add hl,bc
        push hl
        pop iy                  ; iy = his record
        ld hl,ORSCR             ; his script
        add hl,de
        add hl,de
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        ld ix,FO
        ld (ix+QPS),l
        ld (ix+QPS+1),h
        ld a,(OPPN)
        ld (ix+QID),a
        ld a,0ffh
        ld (ix+QDIR),a
        ld a,150
        ld (ix+QX),a
        ld a,96
        ld (ix+QHP),a
        ld a,(iy+0)             ; speed, a little quicker up the ladder
        ld b,a
        ld a,(LV)
        srl a
        srl a
        add a,b
        ld (ix+QSPD),a
        ld a,(iy+1)
        ld (ix+QJT),a
        ld a,(iy+2)
        ld (ix+QRB),a
        ld a,(iy+3)
        ld (ix+QRK),a
        ld a,(iy+4)             ; and harder hitting
        ld b,a
        ld a,(LV)
        add a,b
        ld (ix+QDB),a
        ld a,(iy+5)
        ld (ix+QWX),a
        ld a,(iy+6)
        ld (ix+QDEF),a
        ld a,(iy+7)
        ld (ix+QAIF),a
        ld a,(iy+10)
        ld (ix+QHOV),a
        ld (ix+QY),a
        ret

; ---- drawing ----
; everything on screen this frame: effects on top, then the projectiles, then the fighters
drawall: ld ix,SPRAM
        ld a,(GSTATE)
        or a
        jr z,da0
        cp G_OVER
        jr z,da0
        call draw_fx
        call draw_prj
        ld iy,FO
        call draw_fighter
        ld iy,FP
        call draw_fighter
da0:    push ix                 ; switch off the slots used last frame and not this one
        pop hl
        push hl
        ld de,(OLDEND)
da1:    or a
        sbc hl,de
        add hl,de
        jr nc,da2
        ld (hl),0
        inc hl
        ld (hl),0
        ld bc,31
        add hl,bc
        jr da1
da2:    pop hl
        ld (OLDEND),hl
        ret

; fighter iy (ix is the sprite slot)
draw_fighter: ld a,(iy+QHID)
        or a
        ret nz
        ld a,(iy+QID)
        add a,a
        ld e,a
        ld d,0
        ld hl,OPFT
        add hl,de
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        ld a,(iy+QFR)
        add a,a
        ld e,a
        ld d,0
        add hl,de
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        ld a,(iy+QX)
        bit 7,(iy+QDIR)
        jr nz,dfo1
        sub 28
        jr dfo2
dfo1:   sub 35
dfo2:   ld d,a
        ld a,150
        sub (iy+QY)
        ld e,a
        xor a
        call drawframe
        ld a,(iy+QST)           ; stars round a dazed head
        cp ST_DIZ
        ret nz
        ld a,(iy+QX)
        sub 16
        ld d,a
        ld a,150
        sub (iy+QY)
        sub 8
        ld e,a
        ld hl,FE_DIZZY0
        ld a,(FRAME)
        and 8
        jr z,dfo3
        ld hl,FE_DIZZY1
dfo3:   xor a
        jp drawframe

draw_prj: ld iy,PRJ
        ld b,3
dp1:    push bc
        bit 0,(iy+0)
        jr z,dp9
        ld a,(iy+2)
        sub 8
        ld d,a
        ld a,(iy+3)
        ld e,a
        ld c,a
        ld b,0
        ld hl,LVLT
        add hl,bc
        ld a,212-8
        sub (hl)
        ld e,a
        ld a,(iy+1)
        ld hl,FE_DART
        cp PT_DART
        jr z,dp2
        ld hl,FE_RING
        cp PT_RING
        jr z,dp2
        ld hl,FE_GUST
        cp PT_GUST
        jr z,dp2
        ld hl,FE_STAR0
        ld a,(FRAME)
        and 4
        jr z,dp2
        ld hl,FE_STAR1
dp2:    xor a
        call drawframe
dp9:    ld bc,8
        add iy,bc
        pop bc
        djnz dp1
        ret

; effects: sparks (2), dust, smoke
draw_fx: ld hl,FXA
        ld a,(hl)
        or a
        jr z,dfx1
        call fx_spark
dfx1:   ld hl,FXA+4
        ld a,(hl)
        or a
        jr z,dfx2
        call fx_spark
dfx2:   ld a,(FXA+8)
        or a
        jr z,dfx3
        ld a,(FXA+9)
        sub 8
        ld d,a
        ld a,(FXA+10)
        sub 8
        ld e,a
        ld hl,FE_DUST
        xor a
        call drawframe
dfx3:   ld a,(FXA+12)
        or a
        ret z
        ld a,(FXA+13)
        sub 16
        ld d,a
        ld a,(FXA+14)
        sub 16
        ld e,a
        ld hl,FE_SMOKE0
        ld a,(FXA+12)
        cp 8
        jr nc,dfx4
        ld hl,FE_SMOKE1
dfx4:   xor a
        jp drawframe
fx_spark: ld c,a                ; hl = slot: timer, x, y
        inc hl
        ld a,(hl)
        sub 16
        ld d,a
        inc hl
        ld a,(hl)
        sub 16
        ld e,a
        ld hl,FE_SPARK0
        ld a,c
        cp 9
        jr nc,fxs1
        ld hl,FE_SPARK1
        cp 5
        jr nc,fxs1
        ld hl,FE_SPARK2
fxs1:   xor a
        jp drawframe

; the effect timers
fx_run: ld hl,FXA
        ld b,4
fr1:    ld a,(hl)
        or a
        jr z,fr2
        dec a
        ld (hl),a
fr2:    inc hl
        inc hl
        inc hl
        inc hl
        djnz fr1
        ret

; a puff of smoke at d, e (centre)
smoke:  ld hl,FXA+12
        ld (hl),22
        inc hl
        ld (hl),d
        inc hl
        ld (hl),e
        ret

include "fight.inc"
include "ai.inc"

; ---- jump tables: height above the floor each frame, ending in ff ----
include "jump.inc"

; the opponents' scripts
include "scripts.inc"

; the default high scores: score (BCD, high first), initials, stage
hsdef:  db 05h,00h,00h,"KUN",12
        db 04h,00h,00h,"WOW",10
        db 03h,00h,00h,"TWO",8
        db 02h,50h,00h,"CHO",7
        db 02h,00h,00h,"SEN",6
        db 01h,50h,00h,"LIM",5
        db 01h,00h,00h,"KOW",4
        db 00h,60h,00h,"WEE",3
        db 00h,40h,00h,"DEB",2
        db 00h,20h,00h,"FUN",1

include "chars.inc"
include "strings.inc"
include "frames.inc"
