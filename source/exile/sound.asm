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
;  EXILE - sound CPU program (Scramble-type sound board, Z80)
;  Commands arrive via AY #0 port A (reg 14) with an IRQ (IM 1).
;  Effects: AY #1 (ports 0x10/0x20), channels 0-2.
;  Music (r40): power-chord stabs on AY #0 (ports 0x40/0x80) tone
;  channels, channels 3-5, so they never cut the effects off.
; =====================================================================
QBUF:   equ 0x8000      ; 16-entry command ring
QW:     equ 0x8010
QR:     equ 0x8011
CH:     equ 0x8020      ; 6 channels x 16 bytes (0x8020-0x807f)
C_PTR:  equ 0
C_LEFT: equ 2
C_PER:  equ 3
C_DPER: equ 5
C_VOL:  equ 7
C_DVOL: equ 8
C_NOI:  equ 9
C_ON:   equ 10
MIX1:   equ 0x8080      ; AY #1 mixer (effects)
MIX0:   equ 0x8081      ; AY #0 mixer (music)
CTLP:   equ 0x8082
DATP:   equ 0x8083
CHN:    equ 0x8084
MIXP:   equ 0x8085      ; 2

        org 0
        di
        ld sp,0x8400
        im 1
        jp init
        defs 0x38-$
irq:    push af
        push hl
        ld a,14
        out (0x40),a
        in a,(0x80)
        ld hl,QW
        ld l,(hl)
        ld h,0x80
        ld (hl),a
        ld a,l
        inc a
        and 15
        ld (QW),a
        pop hl
        pop af
        ei
        reti

init:   ld hl,0x8000
        ld de,0x8001
        ld bc,0x3ff
        ld (hl),0
        ldir
        ld a,0xff
        ld (MIX1),a
        ld (MIX0),a
        ld b,3
        ld c,8
in0:    ld a,c
        out (0x40),a
        xor a
        out (0x80),a
        ld a,c
        out (0x10),a
        xor a
        out (0x20),a
        inc c
        djnz in0
        call wmix
        ld (0x9baa),a           ; 0.1: Konami's RC filters: 0.047 uF (about a 4 kHz low-pass)
        ei                      ; on five channels; 0.267 uF (about 700 Hz) on the explosion
                                ; channel, so its noise is a deep rumble, not a crackle

loop:   ld a,(QR)
        ld b,a
        ld a,(QW)
        cp b
        jr z,lp1
        ld l,b
        ld h,0x80
        ld a,(hl)
        push af
        ld a,b
        inc a
        and 15
        ld (QR),a
        pop af
        call start
        jr loop
lp1:    ld ix,CH
        ld c,0
lp2:    push bc
        call selchip
        call chupd
        pop bc
        ld de,16
        add ix,de
        inc c
        ld a,c
        cp 6
        jr nz,lp2
        call wmix
        ld bc,980
dly:    dec bc
        ld a,b
        or c
        jr nz,dly
        jr loop

; C = channel 0..5 -> CTLP, DATP, CHN, MIXP
selchip: ld a,c
        cp 3
        jr nc,sc1
        ld (CHN),a
        ld a,0x10
        ld (CTLP),a
        ld a,0x20
        ld (DATP),a
        ld hl,MIX1
        ld (MIXP),hl
        ret
sc1:    sub 3
        ld (CHN),a
        ld a,0x40
        ld (CTLP),a
        ld a,0x80
        ld (DATP),a
        ld hl,MIX0
        ld (MIXP),hl
        ret

; write E to register A of the selected chip
ayw:    push bc
        ld b,a
        ld a,(CTLP)
        ld c,a
        out (c),b
        ld a,(DATP)
        ld c,a
        out (c),e
        pop bc
        ret

; A = command
start:  or a
        ret z
        cp 22
        ret nc
        add a,a
        add a,a
        ld e,a
        ld d,0
        ld hl,efftab
        add hl,de
        ld a,(hl)
        inc hl
        ld e,(hl)
        inc hl
        ld d,(hl)
        cp 0xff
        jr z,stchord
        ld ix,CH
        or a
        jr z,st1
        ld bc,16
st0:    add ix,bc
        dec a
        jr nz,st0
st1:    ld (ix+C_PTR),e
        ld (ix+C_PTR+1),d
        ld (ix+C_LEFT),0
        ld (ix+C_ON),1
        ret
stchord: ex de,hl           ; HL -> 3 step pointers for channels 3,4,5
        ld ix,CH+48
        ld b,3
stc1:   ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld (ix+C_PTR),e
        ld (ix+C_PTR+1),d
        ld (ix+C_LEFT),0
        ld (ix+C_ON),1
        ld de,16
        add ix,de
        djnz stc1
        ret

; IX = channel
chupd:  ld a,(ix+C_ON)
        or a
        jp z,choff
        ld a,(ix+C_LEFT)
        or a
        jr nz,ch2
        ld l,(ix+C_PTR)
        ld h,(ix+C_PTR+1)
        ld a,(hl)
        or a
        jr nz,ch1
        ld (ix+C_ON),0
        jp choff
ch1:    ld (ix+C_LEFT),a
        inc hl
        ld a,(hl)
        ld (ix+C_PER),a
        inc hl
        ld a,(hl)
        ld (ix+C_PER+1),a
        inc hl
        ld a,(hl)
        ld (ix+C_DPER),a
        inc hl
        ld a,(hl)
        ld (ix+C_DPER+1),a
        inc hl
        ld a,(hl)
        ld (ix+C_VOL),a
        inc hl
        ld a,(hl)
        ld (ix+C_DVOL),a
        inc hl
        ld a,(hl)
        ld (ix+C_NOI),a
        inc hl
        ld (ix+C_PTR),l
        ld (ix+C_PTR+1),h
        and 31
        jr z,ch1e
        ld e,a
        ld a,6
        call ayw
ch1e:   ld a,(ix+C_VOL)         ; r42: 0xff = pluck with the AY's own decay
        cp 0xff                 ; envelope (period in the dvol byte)
        jr nz,ch2
        ld a,(CHN)
        or a
        jr nz,ch2               ; voice 0 of a chord retriggers it
        ld e,(ix+C_DVOL)
        ld a,11
        call ayw
        ld e,0
        ld a,12
        call ayw
        ld e,0                  ; shape 0: decay to silence, then hold
        ld a,13
        call ayw
ch2:    dec (ix+C_LEFT)
        ld a,(CHN)
        add a,a
        ld e,(ix+C_PER)
        call ayw
        ld a,(CHN)
        add a,a
        inc a
        push af
        ld a,(ix+C_PER+1)
        and 15
        ld e,a
        pop af
        call ayw
        ld a,(ix+C_VOL)
        cp 0xff
        ld e,0x10               ; r42: amplitude follows the envelope
        jr z,chv1
        rrca
        rrca
        rrca
        rrca
        and 15
        ld e,a
chv1:   ld a,(CHN)
        add a,8
        call ayw
        ; mixer
        call bitmask        ; B = tone bit
        ld hl,(MIXP)
        ld a,b
        cpl
        and (hl)
        ld d,a
        ld a,b
        rlca
        rlca
        rlca
        ld e,a              ; noise bit
        ld a,(ix+C_NOI)
        and 0x80
        ld a,d
        jr z,ch3
        ld a,e
        cpl
        and d
        jr ch4
ch3:    or e
ch4:    ld (hl),a
        ld l,(ix+C_PER)
        ld h,(ix+C_PER+1)
        ld e,(ix+C_DPER)
        ld d,(ix+C_DPER+1)
        add hl,de
        ld (ix+C_PER),l
        ld (ix+C_PER+1),h
        ld a,(ix+C_VOL)
        cp 0xff
        ret z                   ; r42: envelope does the decay
        ld a,(ix+C_DVOL)
        ld b,a
        ld a,(ix+C_VOL)
        add a,b
        bit 7,b
        jr z,ch5
        jr c,ch6
        xor a
        jr ch6
ch5:    jr nc,ch6
        ld a,0xf0
ch6:    ld (ix+C_VOL),a
        ret
choff:  ld e,0
        ld a,(CHN)
        add a,8
        call ayw
        call bitmask
        ld a,b
        rlca
        rlca
        rlca
        or b
        ld b,a
        ld hl,(MIXP)
        ld a,(hl)
        or b
        ld (hl),a
        ret

bitmask: ld b,1
        ld a,(CHN)
        or a
        ret z
bm1:    sla b
        dec a
        jr nz,bm1
        ret

wmix:   ld a,7
        out (0x10),a
        ld a,(MIX1)
        or 0xc0
        out (0x20),a
        ld a,7
        out (0x40),a
        ld a,(MIX0)
        and 0x3f            ; AY #0 I/O ports stay inputs (port A = commands)
        out (0x80),a
        ret

efftab: defb 0,0,0,0
        defb 0
        defw e_throw
        defb 0
        defb 1
        defw e_boom
        defb 0
        defb 1
        defw e_hit
        defb 0
        defb 0
        defw e_pick
        defb 0
        defb 2
        defw e_beatlo
        defb 0
        defb 2
        defw e_beathi
        defb 0
        defb 2
        defw e_siren
        defb 0
        defb 255
        defw m_clear
        defb 0
        defb 255
        defw m_start
        defb 0
        defb 0
        defw e_tink
        defb 0
        defb 0
        defw e_dive
        defb 0
        defb 255
        defw m_life
        defb 0
        defb 1
        defw e_blast
        defb 0
        defb 1
        defw e_chomp
        defb 0
        defb 0
        defw e_blip
        defb 0
        defb 255
        defw m_theme
        defb 0
        defb 255
        defw m_chime
        defb 0
        defb 0
        defw e_throwk
        defb 0
        defb 0,0,0,0
        defb 0,0,0,0
        defb 0,0,0,0

e_throw: defb 8                 ; 0.1: Mick's grenade - a heavier, lower, longer "pewwww"
        defw 0x007c,0x0008
        defb 0xc0,-5,0
        defb 8
        defw 0x00bc,0x0010
        defb 0x98,-5,0
        defb 10
        defw 0x013c,0x001a
        defb 0x70,-7,0
        defb 0
e_boom: defb 4                  ; 0.1: a deep "boom" - a low tone dropping in pitch
        defw 0x0300,0x0030              ; with the deepest noise, fading smoothly
        defb 0xd0,-4,0x80|31
        defb 26
        defw 0x03c0,0x0030
        defb 0xc0,-7,0x80|31
        defb 0
e_hit:  defb 6                  ; 0.1: Keith or Mick hit - a longer, deeper boom
        defw 0x0380,0x0020
        defb 0xd0,-2,0x80|31
        defb 49
        defw 0x0440,0x0020
        defb 0xc4,-4,0x80|31
        defb 0
e_pick: defb 36
        defw 0x03f8,0x0002
        defb 0xe0,-0x06,0
        defb 0
e_beatlo: defb 8
        defw 0x0700,0x0020
        defb 0xf0,-0x1c,0
        defb 0
e_beathi: defb 8
        defw 0x05a0,0x0018
        defb 0xf0,-0x1c,0
        defb 0
e_siren: defb 10
        defw 0x00b0,0
        defb 0xb0,0,0
        defb 10
        defw 0x0090,0
        defb 0xb0,0,0
        defb 10
        defw 0x00b0,0
        defb 0xb0,0,0
        defb 10
        defw 0x0090,0
        defb 0xb0,0,0
        defb 10
        defw 0x00b0,0
        defb 0xb0,0,0
        defb 10
        defw 0x0090,0
        defb 0xb0,-0x10,0
        defb 0
e_clear: defb 12
        defw 0x00d6,0
        defb 0xc0,-0x04,0
        defb 12
        defw 0x00aa,0
        defb 0xc0,-0x04,0
        defb 12
        defw 0x008f,0
        defb 0xc0,-0x04,0
        defb 24
        defw 0x006b,0
        defb 0xc0,-0x05,0
        defb 0
e_start: defb 8
        defw 0x00d6,0
        defb 0xb0,-0x06,0
        defb 8
        defw 0x00aa,0
        defb 0xb0,-0x06,0
        defb 8
        defw 0x008f,0
        defb 0xb0,-0x06,0
        defb 16
        defw 0x006b,0
        defb 0xb0,-0x08,0
        defb 0
e_tink: defb 6
        defw 0x0050,0
        defb 0x80,-0x12,0
        defb 0
e_dive: defb 20
        defw 0x0200,-0x0014
        defb 0x70,-0x03,0
        defb 0
e_life: defb 6
        defw 0x008f,0
        defb 0xc0,0,0
        defb 6
        defw 0x006b,0
        defb 0xc0,0,0
        defb 6
        defw 0x008f,0
        defb 0xc0,0,0
        defb 14
        defw 0x006b,0
        defb 0xc0,-0x0c,0
        defb 0
e_blast: defb 5                 ; 0.1: the pick going off - a fuller boom
        defw 0x0340,0x0028
        defb 0xd0,-3,0x80|31
        defb 27
        defw 0x0408,0x0028
        defb 0xc0,-7,0x80|31
        defb 0
e_chomp: defb 12                ; 0.1: a short low thud
        defw 0x0500,0x0018
        defb 0xb0,-0x0e,0x80|31
        defb 0
e_blip: defb 3
        defw 0x0080,0
        defb 0x80,-0x20,0
        defb 0

e_throwk: defb 6                ; 0.1: Keith's grenade - a light "pewww", sliding down in three stages
        defw 0x0050,0x0006
        defb 0xc0,-6,0
        defb 6
        defw 0x0074,0x000a
        defb 0x9c,-6,0
        defb 7
        defw 0x00b0,0x0018
        defb 0x78,-10,0
        defb 0

; ---- music (r42): original riffs, AY envelope plucks on AY #0 ----
m_start_0:
        defb 14
        defw 508,0
        defb 255,70,0
        defb 14
        defw 508,0
        defb 255,70,0
        defb 14
        defw 508,0
        defb 255,70,0
        defb 14
        defw 571,0
        defb 255,70,0
        defb 42
        defw 508,0
        defb 255,230,0
        defb 0
m_start_1:
        defb 14
        defw 339,0
        defb 255,70,0
        defb 14
        defw 381,0
        defb 255,70,0
        defb 14
        defw 339,0
        defb 255,70,0
        defb 14
        defw 381,0
        defb 255,70,0
        defb 42
        defw 339,0
        defb 255,230,0
        defb 0
m_start_2:
        defb 14
        defw 1017,0
        defb 255,70,0
        defb 14
        defw 1017,0
        defb 255,70,0
        defb 14
        defw 1017,0
        defb 255,70,0
        defb 14
        defw 1141,0
        defb 255,70,0
        defb 42
        defw 1017,0
        defb 255,230,0
        defb 0
m_start: defw m_start_0,m_start_1,m_start_2
m_clear_0:
        defb 14
        defw 855,0
        defb 255,70,0
        defb 14
        defw 762,0
        defb 255,70,0
        defb 14
        defw 679,0
        defb 255,70,0
        defb 14
        defw 0,0
        defb 0,0,0
        defb 14
        defw 571,0
        defb 255,70,0
        defb 14
        defw 508,0
        defb 255,70,0
        defb 56
        defw 508,0
        defb 255,230,0
        defb 0
m_clear_1:
        defb 14
        defw 571,0
        defb 255,70,0
        defb 14
        defw 508,0
        defb 255,70,0
        defb 14
        defw 453,0
        defb 255,70,0
        defb 14
        defw 0,0
        defb 0,0,0
        defb 14
        defw 381,0
        defb 255,70,0
        defb 14
        defw 339,0
        defb 255,70,0
        defb 56
        defw 404,0
        defb 255,230,0
        defb 0
m_clear_2:
        defb 14
        defw 855,0
        defb 255,70,0
        defb 14
        defw 762,0
        defb 255,70,0
        defb 14
        defw 1357,0
        defb 255,70,0
        defb 14
        defw 0,0
        defb 0,0,0
        defb 14
        defw 1141,0
        defb 255,70,0
        defb 14
        defw 1017,0
        defb 255,70,0
        defb 56
        defw 1017,0
        defb 255,230,0
        defb 0
m_clear: defw m_clear_0,m_clear_1,m_clear_2
m_life_0:
        defb 14
        defw 508,0
        defb 255,70,0
        defb 14
        defw 508,0
        defb 255,70,0
        defb 42
        defw 508,0
        defb 255,230,0
        defb 0
m_life_1:
        defb 14
        defw 339,0
        defb 255,70,0
        defb 14
        defw 381,0
        defb 255,70,0
        defb 42
        defw 404,0
        defb 255,230,0
        defb 0
m_life_2:
        defb 14
        defw 1017,0
        defb 255,70,0
        defb 14
        defw 1017,0
        defb 255,70,0
        defb 42
        defw 1017,0
        defb 255,230,0
        defb 0
m_life: defw m_life_0,m_life_1,m_life_2
; ---- attract sounds (r51): Galaxian-style "pew pew" shots ----
m_theme_0:
        defb 4
        defw 0x0050,0x0006
        defb 0xd0,-6,0
        defb 4
        defw 0x0068,0x000c
        defb 0xb8,-8,0
        defb 6
        defw 0x0098,0x001a
        defb 0x98,-12,0
        defb 5
        defw 0x0001,0x0000
        defb 0x00,0,0
        defb 4
        defw 0x0050,0x0006
        defb 0xd0,-6,0
        defb 4
        defw 0x0068,0x000c
        defb 0xb8,-8,0
        defb 6
        defw 0x0098,0x001a
        defb 0x98,-12,0
        defb 38
        defw 0x0001,0x0000
        defb 0x00,0,0
        defb 4
        defw 0x0050,0x0006
        defb 0xd0,-6,0
        defb 4
        defw 0x0068,0x000c
        defb 0xb8,-8,0
        defb 6
        defw 0x0098,0x001a
        defb 0x98,-12,0
        defb 3
        defw 0x0001,0x0000
        defb 0x00,0,0
        defb 4
        defw 0x0050,0x0006
        defb 0xd0,-6,0
        defb 4
        defw 0x0068,0x000c
        defb 0xb8,-8,0
        defb 6
        defw 0x0098,0x001a
        defb 0x98,-12,0
        defb 3
        defw 0x0001,0x0000
        defb 0x00,0,0
        defb 4
        defw 0x0050,0x0006
        defb 0xd0,-6,0
        defb 4
        defw 0x0068,0x000c
        defb 0xb8,-8,0
        defb 6
        defw 0x0098,0x001a
        defb 0x98,-12,0
        defb 0
m_theme_1:
        defb 0
m_theme_2:
        defb 0
m_theme: defw m_theme_0,m_theme_1,m_theme_2
m_chime_0:
        defb 4
        defw 0x0050,0x0006
        defb 0xd0,-6,0
        defb 4
        defw 0x0068,0x000c
        defb 0xb8,-8,0
        defb 6
        defw 0x0098,0x001a
        defb 0x98,-12,0
        defb 4
        defw 0x0001,0x0000
        defb 0x00,0,0
        defb 4
        defw 0x0050,0x0006
        defb 0xd0,-6,0
        defb 4
        defw 0x0068,0x000c
        defb 0xb8,-8,0
        defb 6
        defw 0x0098,0x001a
        defb 0x98,-12,0
        defb 20
        defw 0x0001,0x0000
        defb 0x00,0,0
        defb 4
        defw 0x0050,0x0006
        defb 0xa0,-5,0
        defb 4
        defw 0x0068,0x000c
        defb 0x8c,-6,0
        defb 6
        defw 0x0098,0x001a
        defb 0x74,-10,0
        defb 0
m_chime_1:
        defb 0
m_chime_2:
        defb 0
m_chime: defw m_chime_0,m_chime_1,m_chime_2
