; TKO Tommy - an original boxing game for 1943 hardware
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
; Sound CPU: effects on the first YM2203's SSG channels.  The main CPU
; writes an effect number to the latch (c800) and 0 a frame later; this
; CPU looks at the latch on each of its 4 interrupts a frame and starts the
; effect when the number changes from 0.  Three voices: A (punches, whooshes),
; B (crowd, coin, count) and C (the bell); each plays a table of steps:
;   ticks, tone period low, high, volume, noise period, mix (1 tone, 2 noise)
; ending with ticks = 0.

LATCH:  equ 0c800h
YMA:    equ 0e000h
YMD:    equ 0e001h

; RAM (c000-c7ff)
LASTL:  equ 0c000h              ; last latch value seen
VPTR:   equ 0c010h              ; 3 voices x 2: step pointer (0 = silent)
VCNT:   equ 0c020h              ; 3 voices: ticks left on the step
VMIX:   equ 0c028h              ; 3 voices: mix bits of the step

        org 0
        di
        jp start
        defs 38h-$
        jp irq
        defs 100h-$

start:  ld sp,0c800h
        im 1
        ld hl,0c000h            ; clear RAM
        ld de,0c001h
        ld bc,07ffh
        ld (hl),0
        ldir
        ld b,3                  ; FM channels: key off
        ld c,0
fmoff:  ld a,28h
        ld d,c
        call ymw
        inc c
        djnz fmoff
        ld a,7                  ; SSG: everything off
        ld d,3fh
        call ymw
        ld a,8
        ld d,0
        call ymw
        ld a,9
        call ymw
        ld a,10
        call ymw
        ei
idle:   halt
        jr idle

; write d to YM2203 register a
ymw:    ld (YMA),a
        ld a,d
        ld (YMD),a
        ret

irq:    push af
        push bc
        push de
        push hl
        push ix
        ld a,(LATCH)
        ld hl,LASTL
        cp (hl)
        jr z,irq1
        ld (hl),a
        or a
        call nz,play
irq1:   call voices
        pop ix
        pop hl
        pop de
        pop bc
        pop af
        ei
        reti

; start effect a (1..8)
play:   cp 9
        ret nc
        dec a
        add a,a
        add a,a                 ; 4 bytes per entry: voice, table
        ld e,a
        ld d,0
        ld hl,sfxtab
        add hl,de
        ld c,(hl)               ; voice
        inc hl
        ld e,(hl)
        inc hl
        ld d,(hl)
        ld b,0
        ld hl,VPTR
        add hl,bc
        add hl,bc
        ld (hl),e
        inc hl
        ld (hl),d
        ld hl,VCNT
        add hl,bc
        ld (hl),0               ; load its first step now
        ret

; each tick: step every voice, then set the mixer
voices: ld c,0
vloop:  ld b,0
        ld hl,VPTR
        add hl,bc
        add hl,bc
        ld e,(hl)
        inc hl
        ld d,(hl)
        ld a,d
        or e
        jr z,vnext              ; silent
        ld hl,VCNT
        add hl,bc
        ld a,(hl)
        or a
        jr z,vstep
        dec (hl)
        jr vnext
vstep:  ld a,(de)               ; ticks
        or a
        jr nz,vload
        ; table ended: silence the voice
        ld hl,VPTR
        add hl,bc
        add hl,bc
        xor a
        ld (hl),a
        inc hl
        ld (hl),a
        ld hl,VMIX
        add hl,bc
        ld (hl),a
        ld a,8
        add a,c
        ld d,0
        call ymw
        jr vnext
vload:  dec a
        ld (hl),a               ; ticks left
        inc de
        ld a,c                  ; tone period: registers 2c, 2c+1
        add a,a
        push de
        ld h,a
        ld a,(de)
        ld d,a
        ld a,h
        call ymw
        pop de
        inc de
        push de
        ld a,(de)
        ld d,a
        ld a,h
        inc a
        call ymw
        pop de
        inc de
        push de
        ld a,(de)               ; volume
        ld d,a
        ld a,8
        add a,c
        call ymw
        pop de
        inc de
        ld a,(de)               ; noise period (0 = leave it)
        or a
        jr z,vnoise
        push de
        ld d,a
        ld a,6
        call ymw
        pop de
vnoise: inc de
        ld a,(de)               ; mix bits
        ld hl,VMIX
        add hl,bc
        ld (hl),a
        inc de
        ld hl,VPTR              ; next step
        add hl,bc
        add hl,bc
        ld (hl),e
        inc hl
        ld (hl),d
vnext:  inc c
        ld a,c
        cp 3
        jp c,vloop
        ; mixer: tone A/B/C on = bits 0-2 clear, noise = bits 3-5 clear
        ld e,3fh
        ld hl,VMIX
        ld ix,mixmask
        ld b,3
mloop:  ld a,(hl)
        bit 0,a
        jr z,mnot
        ld a,e
        and (ix+0)
        ld e,a
        ld a,(hl)
mnot:   bit 1,a
        jr z,mnon
        ld a,e
        and (ix+3)
        ld e,a
mnon:   inc hl
        inc ix
        djnz mloop
        ld d,e
        ld a,7
        jp ymw

mixmask: db 0feh,0fdh,0fbh,0f7h,0efh,0dfh

sfxtab: db 0
        dw sfx_hit
        db 0
        db 0
        dw sfx_block
        db 0
        db 0
        dw sfx_whoosh
        db 0
        db 2
        dw sfx_bell
        db 0
        db 1
        dw sfx_cheer
        db 0
        db 0
        dw sfx_big
        db 0
        db 1
        dw sfx_count
        db 0
        db 1
        dw sfx_coin
        db 0

; ticks are 1/240 s
sfx_hit:    db 3, 00h,06h,15, 22,3
            db 3, 80h,06h,13, 24,3
            db 3, 00h,07h,11, 26,3
            db 4, 80h,07h,8,  28,2
            db 6, 00h,08h,5,  30,2
            db 8, 00h,08h,2,  31,2
            db 0
sfx_big:    db 4, 00h,09h,15, 26,3
            db 4, 80h,09h,15, 28,3
            db 6, 00h,0ah,13, 29,3
            db 8, 80h,0ah,11, 30,3
            db 10,00h,0bh,8,  31,2
            db 14,00h,0bh,5,  31,2
            db 16,00h,0bh,2,  31,2
            db 0
sfx_block:  db 3, 50h,00h,13, 0,1
            db 3, 48h,00h,10, 0,1
            db 4, 50h,00h,7,  0,1
            db 6, 48h,00h,4,  0,1
            db 0
sfx_whoosh: db 4, 0,0,4,  3,2
            db 4, 0,0,7,  5,2
            db 4, 0,0,8,  8,2
            db 4, 0,0,6,  11,2
            db 4, 0,0,4,  14,2
            db 6, 0,0,2,  17,2
            db 0
sfx_bell:   db 6,  60h,00h,15, 0,1
            db 20, 60h,00h,13, 0,1
            db 30, 60h,00h,11, 0,1
            db 40, 60h,00h,9,  0,1
            db 50, 60h,00h,7,  0,1
            db 60, 60h,00h,5,  0,1
            db 60, 60h,00h,3,  0,1
            db 60, 60h,00h,1,  0,1
            db 0
sfx_cheer:  db 30, 0,0,5,  9,2
            db 30, 0,0,8,  8,2
            db 60, 0,0,10, 9,2
            db 60, 0,0,10, 10,2
            db 60, 0,0,9,  9,2
            db 60, 0,0,7,  10,2
            db 60, 0,0,5,  11,2
            db 60, 0,0,3,  12,2
            db 0
sfx_count:  db 24, 0b0h,00h,12, 0,1
            db 8,  0b0h,00h,6,  0,1
            db 0
sfx_coin:   db 12, 90h,00h,12, 0,1
            db 30, 6ch,00h,12, 0,1
            db 20, 6ch,00h,6,  0,1
            db 0
