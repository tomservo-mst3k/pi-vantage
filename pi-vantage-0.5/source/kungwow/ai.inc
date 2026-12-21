; ======================================================================
; opponents' brains: a small script per fighter (the SO_ steps below),
; and the special moves that make each one different
; ======================================================================

; ---- the script interpreter: ix = the fighter, iy = the other ----
ai_run: xor a
        ld (ix+QJOY),a
        ld a,(ix+QST)
        or a
        jr z,ar0
        cp ST_HIT
        jr z,ar_r
        cp ST_DOWN
        ret nz
ar_r:   xor a                   ; knocked about: forget what he was doing
        ld (ix+QSS),a
        ret
ar0:    ld a,(ix+QSS)
        or a
        jp z,ar_fetch
        dec a
        ld hl,ar_tab
        jp jumptab
ar_tab: dw ar_wait,ar_appr,ar_retr,ar_busy,ar_duck,ar_jfly

ar_wait: dec (ix+QWT)
        ret nz
ar_done: xor a
        ld (ix+QSS),a
        ret
ar_appr: call gap
        cp (ix+QSA)
        jr z,ar_done
        jr c,ar_done
        dec (ix+QWT)
        jr z,ar_done
        ld a,J_R
        ld (ix+QJOY),a
        ret
ar_retr: call gap
        cp (ix+QSA)
        jr nc,ar_done
        dec (ix+QWT)
        jr z,ar_done
        ld a,J_L
        ld (ix+QJOY),a
        ret
ar_busy: ld a,(ix+QJ)
        or (ix+QY)
        jr z,ar_done
        ld a,(ix+QHOV)
        or a
        jr nz,ar_done           ; (a floater is never "in the air" for this)
        ret
ar_duck: dec (ix+QWT)
        jr z,ar_done
        ld a,J_D
        ld (ix+QJOY),a
        ret
ar_jfly: ld a,(ix+QJ)           ; jumped for a flying kick: wait for the top
        or a
        jr z,ar_done
        cp 12
        ret c
        ld a,J_B2
        ld (ix+QJOY),a
        ld a,4
        ld (ix+QSS),a
        ret

; fetch the next step
ar_fetch: ld l,(ix+QPC)
        ld h,(ix+QPC+1)
        ld a,h
        or l
        jr nz,af1
        ld l,(ix+QPS)
        ld h,(ix+QPS+1)
af1:    ld a,(hl)
        inc hl
        ld (ix+QPC),l
        ld (ix+QPC+1),h
        ld hl,aop_tab
        jp jumptab
aop_tab: dw ao_end,ao_wait,ao_appr,ao_retr,ao_atk,ao_jump,ao_spec,ao_choose,ao_near,ao_duck,ao_goto

; the next byte of the script, in a
ai_arg: ld l,(ix+QPC)
        ld h,(ix+QPC+1)
        ld a,(hl)
        inc hl
        ld (ix+QPC),l
        ld (ix+QPC+1),h
        ret

ao_end: ld l,(ix+QPS)
        ld h,(ix+QPS+1)
        ld (ix+QPC),l
        ld (ix+QPC+1),h
        ret                     ; (starts over next frame)
ao_goto: call ai_arg
        ld e,a
        call ai_arg
        ld d,a
        ld (ix+QPC),e
        ld (ix+QPC+1),d
        jp ar_fetch
ao_wait: call ai_arg
        call ai_scale
        ld (ix+QWT),a
        ld a,1
        ld (ix+QSS),a
        ret
ao_appr: call ai_arg
        ld (ix+QSA),a
        ld a,120
        ld (ix+QWT),a
        ld a,2
        ld (ix+QSS),a
        ret
ao_retr: call ai_arg
        ld (ix+QSA),a
        ld a,70
        ld (ix+QWT),a
        ld a,3
        ld (ix+QSS),a
        ret
ao_atk: call ai_arg
        ld e,a
        ld d,0
        ld hl,AIJOY
        add hl,de
        ld a,(hl)
        ld (ix+QJOY),a
        ld a,4
        ld (ix+QSS),a
        ret
AIJOY:  db J_R|J_B1,J_B1,J_D|J_B1,J_R|J_B2,J_B2,J_D|J_B2
ao_jump: call ai_arg
        ld b,a
        ld a,J_U
        bit 0,b
        jr z,aj1
        or J_R
aj1:    bit 1,b
        jr z,aj2
        or J_L
aj2:    ld (ix+QJOY),a
        ld a,4
        bit 2,b                 ; kind 3 = forward, then a flying kick at the top
        jr z,aj3
        ld a,6
aj3:    ld (ix+QSS),a
        ret
ao_spec: call ai_arg
        ld (ix+QSP),a
        xor a
        ld (ix+QSTM),a
        ld (ix+QHIT),a
        ld (ix+QSA),a
        ld a,ST_SPEC
        ld (ix+QST),a
        ld a,4
        ld (ix+QSS),a
        ret
ao_choose: call ai_arg
        ld b,a                  ; how many
        call rand
        and 3
ac1:    cp b
        jr c,ac2
        sub b
        jr ac1
ac2:    add a,a
        ld e,a
        ld d,0
        ld l,(ix+QPC)
        ld h,(ix+QPC+1)
        add hl,de
        ld e,(hl)
        inc hl
        ld d,(hl)
        ld (ix+QPC),e
        ld (ix+QPC+1),d
        jp ar_fetch
ao_near: call ai_arg
        ld b,a
        call ai_arg
        ld e,a
        call ai_arg
        ld d,a
        call gap
        cp b
        jp nc,ar_fetch          ; not that close: carry on with the next step
        ld (ix+QPC),e
        ld (ix+QPC+1),d
        jp ar_fetch
ao_duck: call ai_arg
        ld (ix+QWT),a
        ld a,5
        ld (ix+QSS),a
        ret

; wait times get shorter as the levels go up
ai_scale: ld c,a
        ld b,a
        srl b
        srl b
        srl b
        srl b
        ld a,(LV)
        ld d,a
        inc d
as1:    dec d
        jr z,as2
        ld a,c
        sub b
        ld c,a
        jr as1
as2:    ld a,c
        cp 4
        ret nc
        ld a,4
        ret

; ---- script steps ----
SO_END:    equ 0
SO_WAIT:   equ 1                ; frames
SO_APPR:   equ 2                ; walk up until the gap is at most this
SO_RETR:   equ 3                ; back off until the gap is at least this
SO_ATK:    equ 4                ; 0 high punch 1 punch 2 low punch 3 high kick 4 kick 5 low kick
SO_JUMP:   equ 5                ; 0 straight 1 forward 2 back 3 forward and a flying kick
SO_SPEC:   equ 6                ; a special move (SX_)
SO_CHOOSE: equ 7                ; n, then n addresses: one at random
SO_NEAR:   equ 8                ; gap, address: go there if closer than that
SO_DUCK:   equ 9                ; frames
SO_GOTO:   equ 10

; the specials
SX_DARTH:  equ 1
SX_DARTL:  equ 2
SX_STAR2:  equ 3
SX_CHARGE: equ 4
SX_BELLY:  equ 5
SX_RING:   equ 6
SX_FLOAT:  equ 7
SX_TELE:   equ 8
SX_WHIPH:  equ 9
SX_WHIPM:  equ 10
SX_WHIPL:  equ 11
SX_SPIN:   equ 12
SX_STOMP:  equ 13
SX_GUST:   equ 14

; ---- the specials: run once a frame while a fighter is in ST_SPEC ----
f_spec: ld a,(ix+QSTM)
        inc a
        ld (ix+QSTM),a
        ld a,(ix+QSP)
        or a
        jp z,spec_end
        dec a
        ld hl,sx_tab
        jp jumptab
sx_tab: dw sx_darth,sx_dartl,sx_star2,sx_charge,sx_belly,sx_ring,sx_float,sx_tele
        dw sx_whiph,sx_whipm,sx_whipl,sx_spin,sx_stomp,sx_gust

spec_end: xor a
        ld (ix+QST),a
        ld (ix+QSP),a
        ld (ix+QSTM),a
        ld (ix+QFLY),a
        ret

; darts: a throw at head height, one at the knees
sx_darth: ld a,FR_PUNCHM
        ld (ix+QFR),a
        ld a,(ix+QSTM)
        cp 10
        jr nz,sxd1
        ld a,PT_DART
        ld b,2
        ld c,3
        call prj_spawn
sxd1:   ld a,(ix+QSTM)
        cp 34
        ret c
        jp spec_end
sx_dartl: ld a,FR_PUNCHL
        ld (ix+QFR),a
        ld a,(ix+QSTM)
        cp 10
        jr nz,sxd1
        ld a,PT_DART
        ld b,0
        ld c,3
        call prj_spawn
        jr sxd1

; two stars, mid then head height
sx_star2: ld a,FR_PUNCHM
        ld (ix+QFR),a
        ld a,(ix+QSTM)
        cp 10
        jr nz,sxs1
        ld a,PT_STAR
        ld b,1
        ld c,4
        call prj_spawn
sxs1:   ld a,(ix+QSTM)
        cp 24
        jr nz,sxs2
        ld a,PT_STAR
        ld b,2
        ld c,4
        call prj_spawn
sxs2:   ld a,(ix+QSTM)
        cp 44
        ret c
        jp spec_end

; the charge (Wing Zho: a dash and a sword slash) and the belly bump (Big Bao)
;  table: tell frames, speed, slash starts at this gap, reach, damage, knock down, dizzy if it misses, recovery
CHG4:   db 24,4,34,44,8,0,0,22
CHG5:   db 20,3,32,40,12,1,70,20
sx_charge: ld hl,CHG4
        jr chg_run
sx_belly: ld hl,CHG5
chg_run: ld a,(ix+QSTM)
        cp 100
        jr nc,chg_hit
        cp 25
        jr nc,chg_dash
        ld a,FR_DUCK            ; the tell
        ld (ix+QFR),a
        ld a,(hl)
        ld c,a
        ld a,(ix+QSTM)
        cp c
        ret c
        ld a,25
        ld (ix+QSTM),a
        ret
chg_dash: push hl               ; running at him
        inc hl
        ld a,(hl)               ; speed
        ld d,a
        inc hl
        ld a,(hl)               ; stop gap
        ld e,a
        call gap
        cp e
        jr c,chg_go
        jr z,chg_go
        ld a,(ix+QSTM)
        cp 99
        jr nc,chg_go
        ld a,d
        ld b,a
        ld a,(ix+QDIR)
        or a
        ld a,b
        jp p,chg_m
        neg
chg_m:  call fmove
        ld a,(FRAME)
        and 4
        rrca
        rrca
        inc a
        ld (ix+QFR),a
        pop hl
        ret
chg_go: pop hl
        ld a,100
        ld (ix+QSTM),a
        xor a
        ld (ix+QHIT),a
        ret
chg_hit: ld a,FR_PUNCHM
        ld (ix+QFR),a
        ld a,(ix+QSTM)
        cp 104
        jr nz,chg_e
        push hl
        ld de,3
        add hl,de
        ld b,(hl)               ; reach
        inc hl
        ld a,(hl)               ; damage
        add a,(ix+QDB)
        ld d,a
        inc hl
        ld e,(hl)               ; knock down
        ld a,b
        add a,(ix+QRB)
        ld b,a
        ld a,1                  ; mid height
        call strike
        pop hl
        jr c,chg_e
        ld a,1
        ld (ix+QHIT),a
chg_e:  ld a,(ix+QSTM)
        cp 106
        ret c
        push hl
        ld de,7
        add hl,de
        ld c,(hl)               ; recovery
        pop hl
        ld a,106
        add a,c
        ld c,a
        ld a,(ix+QSTM)
        cp c
        ret c
        ld a,(ix+QHIT)          ; a miss leaves him dazed (if this move does that)
        or a
        jr nz,chg_x
        push hl
        ld de,6
        add hl,de
        ld a,(hl)
        pop hl
        or a
        jr z,chg_x
        ld (ix+QTM),a
        call spec_end
        ld a,ST_DIZ
        ld (ix+QST),a
        ret
chg_x:  jp spec_end

; ring of force along the floor, thrown by a monk who hovers
sx_ring: ld a,FR_DUCK
        ld (ix+QFR),a
        ld a,(ix+QSTM)
        cp 10
        jr c,sxr1
        ld a,FR_PUNCHM
        ld (ix+QFR),a
        ld a,(ix+QSTM)
        cp 12
        jr nz,sxr1
        ld a,PT_RING
        ld b,0
        ld c,2
        call prj_spawn
sxr1:   ld a,(ix+QSTM)
        cp 46
        ret c
        jp spec_end

; Evil Debbie rises, throws stars, then dives
sx_float: ld a,(ix+QSTM)
        cp 1
        jr nz,sxf1
        ld a,44
        ld (ix+QHOV),a
sxf1:   ld a,(ix+QFLY)
        or a
        jp nz,sxf_dive
        ld a,FR_JUMP
        ld (ix+QFR),a
        ld a,(ix+QSTM)
        cp 34
        jr z,sxf_s2
        cp 56
        jr z,sxf_s1
        cp 78
        jr z,sxf_s0
        cp 104
        jr z,sxf_d
        ret
sxf_s2: ld b,2
        jr sxf_s
sxf_s1: ld b,1
        jr sxf_s
sxf_s0: ld b,0
sxf_s:  ld a,FR_PUNCHM
        ld (ix+QFR),a
        ld a,PT_STAR
        ld c,4
        jp prj_spawn
sxf_d:  xor a                   ; the dive
        ld (ix+QHOV),a
        inc a
        ld (ix+QFLY),a
        xor a
        ld (ix+QHIT),a
        ret
sxf_dive: ld a,FR_FLY
        ld (ix+QFR),a
        ld a,(ix+QY)
        or a
        jr z,sxf_land
        sub 3
        jr nc,sxf2
        xor a
sxf2:   ld (ix+QY),a
        ld a,(ix+QDIR)          ; forward 2 a frame
        add a,a
        call fmove
        ld a,(ix+QHIT)
        or a
        ret nz
        ld a,(ix+QATK)
        push af
        ld a,AT_FLY
        ld (ix+QATK),a
        call fat2               ; a diving kick, like Chosen's
        pop af
        ld (ix+QATK),a
        ret
sxf_land: xor a
        ld (ix+QFLY),a
        call land
        ld a,60                 ; and recovers: wide open
        ld (ix+QTM),a
        call spec_end
        ld a,ST_DIZ
        ld (ix+QST),a
        ret

; vanish in smoke, come back near him
sx_tele: ld a,(ix+QSTM)
        cp 1
        jr nz,sxt1
        ld d,(ix+QX)
        ld e,176
        call smoke
sxt1:   ld a,(ix+QSTM)
        cp 14
        jr nz,sxt2
        ld a,1
        ld (ix+QHID),a
sxt2:   ld a,(ix+QSTM)
        cp 36
        jr nz,sxt3
        xor a
        ld (ix+QHID),a
        call rand
        and 31
        add a,60
        ld b,a
        ld a,(iy+QX)
        add a,b
        cp RIGHTWALL+1
        jr c,sxt2a
        ld a,RIGHTWALL
sxt2a:  ld (ix+QX),a
        ld d,a
        ld e,176
        call smoke
sxt3:   ld a,(ix+QSTM)
        cp 14
        ret c
        ld a,FR_STAND
        ld (ix+QFR),a
        ld a,(ix+QSTM)
        cp 44
        jr c,sxt9
        ld a,FR_PUNCHM
        ld (ix+QFR),a
        ld a,(ix+QSTM)
        cp 46
        jr nz,sxt4
        ld a,PT_STAR
        ld b,1
        ld c,4
        call prj_spawn
sxt4:   ld a,(ix+QSTM)
        cp 58
        jr nz,sxt5
        ld a,PT_STAR
        ld b,2
        ld c,4
        call prj_spawn
sxt5:   ld a,(ix+QSTM)
        cp 76
        jp nc,spec_end
sxt9:   ret

; the chain whip: long, one height, and it pulls him in
sx_whiph: ld b,0
        jr whip
sx_whipm: ld b,1
        jr whip
sx_whipl: ld b,2
whip:   ld a,FR_PUNCHM
        ld (ix+QFR),a
        ld a,(ix+QSTM)
        cp 14
        jr nz,wh1
        ld a,(ix+QRB)
        add a,40
        ld b,a
        ld a,(ix+QDB)
        add a,5
        ld d,a
        ld a,(ix+QSP)           ; the zone comes from which whip this is
        sub SX_WHIPH
        ld e,0
        call strike
        jr c,wh1
        ld a,(FO+QX)            ; reeled in
        sub 30
        ld (FP+QX),a
wh1:    ld a,(ix+QSTM)
        cp 44
        ret c
        jp spec_end

; Lin Lin's spin: three quick strikes, the last one knocks down
sx_spin: ld a,(ix+QSTM)
        cp 10
        ld a,FR_PUNCHM
        jr c,sxp1
        ld a,(ix+QSTM)
        cp 18
        ld a,FR_KICKM
        jr c,sxp1
        ld a,FR_PUNCHH
sxp1:   ld (ix+QFR),a
        ld a,(ix+QSTM)
        ld e,0
        cp 6
        jr z,sxp2
        cp 14
        jr z,sxp2
        cp 22
        jr nz,sxp3
        ld e,1
sxp2:   ld a,40
        add a,(ix+QRB)
        ld b,a
        ld a,4
        add a,(ix+QDB)
        ld d,a
        ld a,1
        call strike
sxp3:   ld a,(ix+QSTM)
        cp 48
        ret c
        jp spec_end

; Iron Klaw's stomp: shakes the ground, so jump
sx_stomp: ld a,FR_DUCK
        ld (ix+QFR),a
        ld a,(ix+QSTM)
        cp 24
        jr c,sxk9
        ld a,FR_KICKL
        ld (ix+QFR),a
        ld a,(ix+QSTM)
        cp 24
        jr nz,sxk1
        ld a,10
        ld (SHAKE),a
        ld a,SND_BIG
        call sndq
        ld d,(ix+QX)
        ld e,204
        call dust
        ld a,(iy+QY)            ; only on the ground
        cp 8
        jr nc,sxk1
        call gap
        cp 84
        jr nc,sxk1
        ld a,(iy+QFL)
        or a
        jr nz,sxk1
        ld a,10
        add a,(ix+QDB)
        ld c,1
        call do_hit
sxk1:   ld a,(ix+QSTM)
        cp 52
        ret c
        jp spec_end
sxk9:   ret

; Evil Debbie's fan: a gust that shoves him back
sx_gust: ld a,FR_PUNCHM
        ld (ix+QFR),a
        ld a,(ix+QSTM)
        cp 12
        jr nz,sxg1
        ld a,PT_GUST
        ld b,1
        ld c,3
        call prj_spawn
sxg1:   ld a,(ix+QSTM)
        cp 36
        ret c
        jp spec_end

; ---- a strike by a special: a = zone, b = reach, d = damage, e = knock down.  carry = missed ----
strike: push de
        push af
        push bc
        call gap
        jr nc,sk0
        neg
sk0:    pop bc
        cp b
        jr z,sk1
        jr c,sk1
        pop af
        pop de
        scf
        ret
sk1:    pop af
        call canhit
        jr nc,sk2
        pop de
        scf
        ret
sk2:    pop de
        ld c,e
        ld a,d
        call do_hit
        or a                    ; carry clear: it landed
        ret

; ---- projectiles: 3 slots of 8 bytes: active, type, x, level, dx, damage, anim, - ----
PT_DART:  equ 1
PT_STAR:  equ 2
PT_RING:  equ 3
PT_GUST:  equ 4
; throw one from ix: a = type, b = level (0 low 1 mid 2 high), c = speed
prj_spawn: push af
        ld hl,PRJ
        ld de,8
        ld a,3
psp1:   bit 0,(hl)
        jr z,psp2
        add hl,de
        dec a
        jr nz,psp1
        pop af
        ret
psp2:   ld (hl),1
        inc hl
        pop af
        ld (hl),a               ; type
        inc hl
        ld a,(ix+QX)
        sub 22
        ld (hl),a               ; x
        inc hl
        ld (hl),b               ; level
        inc hl
        ld a,c
        neg
        ld (hl),a               ; moving left
        inc hl
        ld a,5
        add a,(ix+QDB)
        ld (hl),a               ; damage
        inc hl
        ld (hl),0
        ld a,SND_WHOOSH
        jp sndq

; move them, and see if one hits Chosen
prj_run: ld hl,PRJ
        ld b,3
prr1:   push bc
        push hl
        bit 0,(hl)
        jp z,prr9
        inc hl
        inc hl                  ; x
        ld a,(hl)
        inc hl
        inc hl
        add a,(hl)              ; + dx
        dec hl
        dec hl
        ld (hl),a
        cp 6
        jr c,prr_kill
        cp 222
        jr nc,prr_kill
        ld c,a                  ; where it is
        ld a,(FP+QX)
        sub c
        jr nc,prr2
        neg
prr2:   cp 11
        jr nc,prr9
        ; the right height?
        inc hl
        ld e,(hl)               ; level
        ld d,0
        push hl
        ld hl,LVLT
        add hl,de
        ld a,(hl)
        pop hl
        ld d,a
        ld a,(FP+QST)
        cp ST_DOWN
        jr z,prr9
        cp ST_DEAD
        jr z,prr9
        ld a,(FP+QFL)
        or a
        jr nz,prr9
        ld a,(FP+QY)
        cp d
        jr z,prr3
        jr nc,prr9              ; it passes under his feet
prr3:   ld a,(FP+QST)
        ld b,60
        cp ST_DUCK
        jr nz,prr4
        ld b,42
prr4:   ld a,(FP+QY)
        add a,b
        cp d
        jr c,prr9               ; over his head
        ; it hits
        inc hl
        inc hl
        ld a,(hl)               ; damage
        ld b,a
        pop hl
        push hl
        inc hl
        ld a,(hl)               ; type
        ld c,a
        push ix
        push iy
        ld ix,FO
        ld iy,FP
        ld a,b
        push bc
        ld c,0
        call do_hit
        pop bc
        ld a,c
        cp PT_GUST
        jr nz,prr5
        ld a,10                 ; a gust shoves him back
        ld (FP+QKB),a
prr5:   pop iy
        pop ix
prr_kill: pop hl
        push hl
        xor a
        ld (hl),a
prr9:   pop hl
        ld de,8
        add hl,de
        pop bc
        dec b
        jp nz,prr1
        ret
