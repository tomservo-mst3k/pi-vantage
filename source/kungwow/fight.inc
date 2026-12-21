; ======================================================================
; the fighter engine: one routine runs both Chosen Two (ix = FP, iy = FO)
; and the opponent (ix = FO, iy = FP).  Input is a joystick byte in QJOY:
; J_R is always "towards the other fighter".
; ======================================================================

; ---- the gap between the fighters (a) ----
gap:    ld a,(FO+QX)
        ld hl,FP+QX
        sub (hl)
        ret

; ---- one fighter, one frame.  ix = him, iy = the other ----
fstep:  ld a,(ix+QFL)           ; the flash after a knockdown counts down
        or a
        jr z,fs0
        dec a
        ld (ix+QFL),a
fs0:    ld a,(ix+QJOY)          ; b = stick now, c = buttons newly pressed
        ld b,a
        ld a,(ix+QHOLD)
        cpl
        and b
        ld c,a
        ld a,b
        ld (ix+QHOLD),a
        xor a
        ld (ix+QWLK),a
        push bc
        call fvert
        call fknock
        pop bc
        ld a,(ix+QST)
        ld hl,fsttab
        jp jumptab
fsttab: dw f_idle,f_duck,f_atk,f_hit,f_down,f_dead,f_win,f_spec,f_diz

; ---- up and down: jumps along a table, or hovering ----
fvert:  ld a,(ix+QHOV)
        or a
        jr z,fv1
        ld c,a                  ; fly towards the hover height, 2 a frame
        ld a,(ix+QY)
        cp c
        ret z
        jr nc,fvdn
        add a,2
        cp c
        jr c,fvst
        ld a,c
        jr fvst
fvdn:   sub 2
        cp c
        jr nc,fvst
        ld a,c
fvst:   ld (ix+QY),a
        ret
fv1:    ld a,(ix+QJ)
        or a
        jr nz,fv2
        ld a,(ix+QY)            ; not jumping and above the floor: falling (after a hover)
        or a
        ret z
        ld a,(ix+QFLY)
        or a
        ret nz                  ; a dive is steered by its own code
        ld a,(ix+QY)
        sub 3
        jr nc,fv1a
        xor a
fv1a:   ld (ix+QY),a
        or a
        ret nz
        jp land
fv2:    dec a                   ; table index
        ld e,a
        ld d,0
        ld a,(ix+QJT)
        ld hl,JTABS
        add a,a
        ld c,a
        ld b,0
        add hl,bc
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        add hl,de
        ld a,(hl)
        cp 0ffh
        jr z,fv3
        ld (ix+QY),a
        inc (ix+QJ)
        ld a,(ix+QJX)           ; drift sideways
        or a
        ret z
        jp fmove
fv3:    xor a
        ld (ix+QJ),a
        ld (ix+QY),a
; landed
land:   xor a
        ld (ix+QJX),a
        ld (ix+QFLY),a
        ld a,(ix+QX)
        ld d,a
        ld e,204
        call dust
        ld a,(ix+QST)
        cp ST_HIT
        jr nz,ld1
        ld a,ST_DOWN            ; knocked out of the air: down
        ld (ix+QST),a
        ld a,48
        ld (ix+QTM),a
        ld a,SND_BIG
        jp sndq
ld1:    cp ST_ATK
        ret nz
        ld a,(ix+QATK)
        cp AT_FLY
        jr z,ld2
        cp AT_JP
        ret nz
ld2:    xor a
        ld (ix+QST),a
        ret

; ---- knock-back: slide away from the other fighter ----
fknock: ld a,(ix+QKB)
        or a
        ret z
        dec a
        ld (ix+QKB),a
        ld a,(ix+QDIR)
        neg
        add a,a                 ; 2 pixels a frame, away from the other
        jp fmove

; ---- move sideways by a (signed pixels), without passing the other fighter or the walls ----
fmove:  ld b,a
        ld a,(ix+QX)
        ld c,a                  ; c = where he is
        add a,b
        ld d,a                  ; d = where he'd like to be
        bit 7,(ix+QDIR)
        jr nz,fm_o
        ; Chosen: walls at 28 and the other fighter on the right
        ld a,d
        cp LEFTWALL
        jr nc,fm1
        ld d,LEFTWALL
fm1:    bit 7,b
        jr nz,fm9               ; moving left: nothing to bump
        call mingap
        ld l,a
        ld a,(iy+QX)
        sub l                   ; the farthest he may go
        ld l,a
        ld a,d
        cp l
        jr c,fm9
        jr z,fm9
        ld a,c                  ; past the limit: go to it, or stay if already past
        cp l
        jr nc,fm2
        ld a,l
fm2:    ld d,a
fm9:    ld (ix+QX),d
        ret
fm_o:   ld a,d                  ; the opponent: the wall at 196, the other fighter on the left
        cp RIGHTWALL+1
        jr c,fmo1
        ld d,RIGHTWALL
fmo1:   bit 7,b
        jr z,fmo9               ; moving right: nothing to bump
        call mingap
        ld l,a
        ld a,(iy+QX)
        add a,l                 ; the nearest he may go
        ld l,a
        ld a,d
        cp l
        jr nc,fmo9
        ld a,c
        cp l
        jr c,fmo2
        ld a,l
fmo2:   ld d,a
fmo9:   ld (ix+QX),d
        ret

; the least gap between the two bodies (a): less when either is in the air
mingap: ld a,(ix+QY)
        or (iy+QY)
        ld a,MINGAP
        ret z
        ld a,MINGAP-6
        ret

; ---- standing and walking, or in the air ----
f_idle: ld a,(ix+QJ)
        or a
        jp nz,fi_air
        ld a,(ix+QHOV)
        or a
        jr z,fi_gr
        ld a,(ix+QAIF)          ; a permanent floater walks about at his height
        and AF_PERMHOV
        jp z,fi_hov
        jr fi_gnd
fi_gr:  ld a,(ix+QY)            ; falling after a float
        or a
        jp nz,fi_hov
fi_gnd: bit 3,b                 ; up: jump
        jr z,fi1
        ld a,1
        ld (ix+QJ),a
        xor a
        ld (ix+QJX),a
        bit 0,b
        jr z,fi0
        ld a,(ix+QDIR)
        ld (ix+QJX),a
fi0:    bit 1,b
        jr z,fi0a
        ld a,(ix+QDIR)
        neg
        ld (ix+QJX),a
fi0a:   ld a,FR_JUMP
        ld (ix+QFR),a
        ret
fi1:    bit 2,b                 ; down: duck (or a low blow at once)
        jr z,fi2
        bit 4,c
        jr z,fi1a
        ld a,AT_PL
        jp atk_start
fi1a:   bit 5,c
        jr z,fi1b
        ld a,AT_KL
        jp atk_start
fi1b:   ld a,ST_DUCK
        ld (ix+QST),a
        ld a,FR_DUCK
        ld (ix+QFR),a
        ret
fi2:    ld a,c                  ; a button: an attack
        and J_B1|J_B2
        jr z,fi5
        bit 4,a
        jr z,fi3
        ld a,AT_PM              ; punch: forward + button = high
        bit 0,b
        jr z,fi4
        ld a,AT_PH
        jr fi4
fi3:    ld a,AT_KM
        bit 0,b
        jr z,fi4
        ld a,AT_KH
fi4:    jp atk_start
fi5:    ld a,b                  ; walking
        and J_R|J_L
        jr z,fi6
        ld a,1
        ld (ix+QWLK),a
        ld a,(ix+QSPD)
        add a,(ix+QACC)
        ld d,a
        and 1
        ld (ix+QACC),a
        ld a,d
        srl a                   ; whole pixels this frame
        jr z,fi6
        bit 0,b
        jr nz,fi5a
        neg                     ; backing away
fi5a:   bit 7,(ix+QDIR)
        jr z,fi5b
        neg
fi5b:   call fmove
fi6:
fi2d:   ld a,(ix+QWLK)
        or a
        ld a,FR_STAND
        jr z,fi7
        ld a,(FRAME)
        and 8
        rrca
        rrca
        rrca
        inc a                   ; walk 1 / walk 2
fi7:    ld (ix+QFR),a
        ret
fi_hov: ld a,FR_JUMP            ; hovering: the special code picks the frame
        ld (ix+QFR),a
        ret
fi_air: ld a,c                  ; in the air: B2 a flying kick, B1 a punch
        bit 5,a
        jr z,fa1
        ld a,AT_FLY
        jp atk_start
fa1:    bit 4,a
        jr z,fa2
        ld a,AT_JP
        jp atk_start
fa2:    ld a,FR_JUMP
        ld (ix+QFR),a
        ret

; ---- ducking ----
f_duck: bit 2,b
        jr nz,fd1
        xor a
        ld (ix+QST),a
        ret
fd1:    ld a,FR_DUCK
        ld (ix+QFR),a
        ld a,c
        bit 4,a
        jr z,fd2
        ld a,AT_PL
        jp atk_start
fd2:    bit 5,a
        ret z
        ld a,AT_KL
        jp atk_start

; ---- start attack a ----
atk_start: ld (ix+QATK),a
        ld l,a
        ld h,0
        add hl,hl
        add hl,hl
        add hl,hl
        ld de,ATAB
        add hl,de
        inc hl
        inc hl
        inc hl
        ld a,(hl)               ; total frames
        add a,(ix+QWX)          ; a slow fighter has a longer swing
        ld (ix+QTM),a
        ld a,ST_ATK
        ld (ix+QST),a
        xor a
        ld (ix+QHIT),a
        ld a,SND_WHOOSH
        jp sndq

; table of attacks, 8 bytes: zone (0 high 1 mid 2 low), reach, windup, total, damage, frame, flags
; flags: 1 knocks down, 2 in the air, 4 a kick (adds QRK), 8 a punch (adds QRB)
ATAB:   db 0,40,5,16,6,FR_PUNCHH,8,0
        db 1,40,5,16,6,FR_PUNCHM,8,0
        db 2,40,5,16,5,FR_PUNCHL,8,0
        db 1,46,8,22,8,FR_KICKM,4,0
        db 0,46,8,22,9,FR_KICKH,4,0
        db 2,50,8,24,7,FR_KICKL,5,0
        db 1,40,1,70,10,FR_FLY,6,0
        db 0,36,1,70,6,FR_PUNCHH,10,0
LVLT:   db 46,26,6              ; heights of the three zones above the floor

; ---- attacking ----
f_atk:  ld a,(ix+QATK)
        ld l,a
        ld h,0
        add hl,hl
        add hl,hl
        add hl,hl
        ld de,ATAB
        add hl,de
        push hl
        pop de                  ; de = this attack's row
        ld hl,5
        add hl,de
        ld a,(hl)
        ld (ix+QFR),a
        ld a,(ix+QTM)
        or a
        jp z,fat9
        dec a
        ld (ix+QTM),a
        ld hl,6
        add hl,de
        ld a,(hl)
        and 2
        jr z,fat1
        ld a,(ix+QJ)            ; an air attack ends on landing (see land)
        or (ix+QY)
        jr z,fat9
        ld a,(ix+QHIT)
        or a
        ret nz
        jr fat2                 ; and may hit on every frame of the dive
fat1:   push de                 ; a ground attack hits once, at the end of its wind-up
        ld hl,2
        add hl,de
        ld c,(hl)               ; windup
        inc hl
        ld a,(hl)               ; total
        sub c
        pop de
        cp (ix+QTM)
        ret nz
fat2:   ld a,(ix+QHIT)
        or a
        ret nz
        ld l,(ix+QATK)
        ld h,0
        add hl,hl
        add hl,hl
        add hl,hl
        ld de,ATAB
        add hl,de
        ld c,(hl)               ; zone
        inc hl
        ld b,(hl)               ; reach
        inc hl
        inc hl
        inc hl                  ; (now at the damage)
        ld d,(hl)
        inc hl
        inc hl
        ld a,(hl)               ; flags
        ld e,a
        and 8
        jr z,fat3
        ld a,b
        add a,(ix+QRB)
        ld b,a
fat3:   ld a,e
        and 4
        jr z,fat4
        ld a,b
        add a,(ix+QRK)
        ld b,a
fat4:   ld a,d
        add a,(ix+QDB)
        ld d,a
        push de                 ; d = damage, e = flags
        push bc                 ; b = reach, c = zone
        call gap
        jr nc,fat5
        neg
fat5:   pop bc
        cp b
        jr z,fat6
        jr c,fat6
        pop de                  ; too far: a miss
        ret
fat6:   ld a,c
        call canhit
        jr nc,fat7
        pop de
        ret
fat7:   pop de
        ld a,1
        ld (ix+QHIT),a
        ld a,e
        and 1                   ; knocks down?
        ld c,a
        ld a,d
        jp do_hit
fat9:   xor a
        ld (ix+QST),a
        ret

; can the attack of ix, at zone a, hit iy?  carry = no
canhit: ld hl,LVLT
        ld e,a
        ld d,0
        add hl,de
        ld a,(hl)
        add a,(ix+QY)           ; height of the blow
        ld d,a
        ld a,(iy+QST)
        cp ST_DOWN
        jr z,ch_no
        cp ST_DEAD
        jr z,ch_no
        ld a,(iy+QFL)           ; just stood up: safe for a moment
        or a
        jr nz,ch_no
        ld a,(iy+QHID)
        or a
        jr nz,ch_no
        ld a,(iy+QHOV)          ; floating (Evil Debbie): only a blow from the air reaches
        or a
        jr z,ch1
        ld a,(iy+QAIF)
        and AF_FLOATIMM
        jr z,ch1
        ld a,(ix+QY)
        cp 12
        jr c,ch_no
ch1:    ld a,(iy+QY)            ; the span of his body: from his feet up
        cp d
        jr z,ch2
        jr nc,ch_no             ; the blow is below his feet
ch2:    ld a,(iy+QST)
        ld b,60
        cp ST_DUCK
        jr nz,ch3
        ld b,42
ch3:    ld a,(iy+QY)
        add a,b
        cp d
        jr c,ch_no              ; above his head
        or a
        ret
ch_no:  scf
        ret

; ---- a blow lands: a = damage, c = 1 to knock down.  ix hits iy ----
do_hit: ld b,a
        ld a,(iy+QDEF)          ; his toughness: damage * def / 8
        ld e,a
        ld d,0
        ld hl,0
dh1:    add hl,de
        djnz dh1
        srl h
        rr l
        srl h
        rr l
        srl h
        rr l
        ld a,l
        or a
        jr nz,dh2
        inc a
dh2:    ld b,a                  ; b = damage taken
        ld a,(iy+QAIF)          ; a low blow on a big man: half as much again
        and AF_LOWWEAK
        jr z,dh3
        ld a,(ix+QATK)
        cp AT_PL
        jr z,dh2a
        cp AT_KL
        jr nz,dh3
dh2a:   ld a,b
        srl a
        add a,b
        ld b,a
dh3:    push bc                 ; effects and sound
        ld a,(iy+QX)
        ld d,a
        ld a,176
        sub (iy+QY)
        ld e,a
        call spark
        ld a,SND_HIT
        call sndq
        ld a,(ix+QID)           ; Chosen scores
        or a
        jr nz,dh4
        ld de,0050h
        call addscore
dh4:    pop bc
        ld a,(iy+QID)
        or a
        jr nz,dh5
        ld a,1
        ld (PHURT),a
dh5:    ld a,(iy+QHP)
        sub b
        jr nc,dh6
        xor a
dh6:    ld (iy+QHP),a
        xor a
        ld (iy+QSS),a           ; an AI loses its place
        ld (iy+QSP),a
        ld (iy+QFLY),a
        ld a,(iy+QHP)
        or a
        jr nz,dh7
        ld a,ST_DOWN            ; down for good
        ld (iy+QST),a
        ld a,60
        ld (iy+QTM),a
        ld a,10
        ld (iy+QKB),a
        ld a,SND_BIG
        jp sndq
dh7:    ld a,c
        or a
        jr z,dh8
        ld a,ST_DOWN
        ld (iy+QST),a
        ld a,48
        ld (iy+QTM),a
        ld a,8
        ld (iy+QKB),a
        ld a,SND_BIG
        jp sndq
dh8:    ld a,ST_HIT
        ld (iy+QST),a
        ld a,14
        ld (iy+QTM),a
        ld a,3
        ld (iy+QKB),a
        ret

; ---- being hit ----
f_hit:  ld a,FR_HIT
        ld (ix+QFR),a
        ld a,(ix+QTM)
        or a
        jr z,fh1
        dec a
        ld (ix+QTM),a
        ret nz
fh1:    xor a
        ld (ix+QST),a
        ld (ix+QKB),a
        ret

; ---- knocked down: lie a while, get up (or stay down for good) ----
f_down: ld a,(ix+QJ)
        or (ix+QY)
        jr z,fdn0
        ld a,FR_HIT             ; still falling
        ld (ix+QFR),a
        ret
fdn0:   ld a,FR_DOWN
        ld (ix+QFR),a
        ld a,(ix+QTM)
        or a
        jr z,fdn1
        dec a
        ld (ix+QTM),a
        ret nz
fdn1:   ld a,(ix+QHP)
        or a
        jr z,fdn2
        xor a
        ld (ix+QST),a
        ld a,40
        ld (ix+QFL),a           ; a moment of grace
        ret
fdn2:   ld a,ST_DEAD
        ld (ix+QST),a
        ret

f_dead: ld a,FR_DOWN
        ld (ix+QFR),a
        ret
f_win:  ld a,FR_WIN
        ld (ix+QFR),a
        ret
f_diz:  ld a,FR_DIZZY           ; dazed (a charge that missed): wide open
        ld (ix+QFR),a
        ld a,(ix+QTM)
        or a
        jr z,fdz1
        dec a
        ld (ix+QTM),a
        ret nz
fdz1:   xor a
        ld (ix+QST),a
        ret

; ---- effects: two spark slots (type 0 none) ----
; spark at d, e (screen position of the middle): a short burst
spark:  ld hl,FXA
        ld a,(hl)
        or a
        jr z,sp1
        ld hl,FXA+4
sp1:    ld (hl),12              ; frames
        inc hl
        ld (hl),d
        inc hl
        ld (hl),e
        ret
; a puff of dust at d (x), e (y of the floor)
dust:   ld hl,FXA+8
        ld (hl),10
        inc hl
        ld (hl),d
        inc hl
        ld (hl),e
        ret
