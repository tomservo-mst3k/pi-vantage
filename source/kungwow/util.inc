; utility routines shared with TKO Tommy: jump table, coins, random, sound queue, text, bars, sprites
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
coins:  ld a,(SYSE)
        bit 7,a
        ret z
        ; (Kung Wow has no SELECT move, so coins count at any time: player 2 can drop in)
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

