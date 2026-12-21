; ---- the opponents' scripts (see SO_ in ai.inc) ----
; 1 Limp Lo: swings his pole at three heights, slowly
SC1:    db SO_APPR,58
        db SO_CHOOSE,3
        dw SC1a,SC1b,SC1c
SC1a:   db SO_ATK,0,SO_WAIT,36,SO_END
SC1b:   db SO_ATK,1,SO_WAIT,36,SO_END
SC1c:   db SO_ATK,5,SO_WAIT,48,SO_END

; 2 Kow Toe: stays out and throws darts; up close, nunchaku
SC2:    db SO_NEAR,46
        dw SC2n
        db SO_RETR,92
        db SO_CHOOSE,3
        dw SC2a,SC2b,SC2c
SC2a:   db SO_SPEC,SX_DARTH,SO_WAIT,16,SO_END
SC2b:   db SO_SPEC,SX_DARTL,SO_WAIT,16,SO_END
SC2c:   db SO_SPEC,SX_DARTH,SO_SPEC,SX_DARTL,SO_WAIT,24,SO_END
SC2n:   db SO_ATK,1,SO_ATK,1,SO_ATK,4,SO_WAIT,14,SO_END

; 3 Wee Wee: leaps high and dives, kicks in combinations
SC3:    db SO_APPR,72
        db SO_CHOOSE,4
        dw SC3a,SC3b,SC3c,SC3d
SC3a:   db SO_JUMP,3,SO_WAIT,26,SO_END
SC3b:   db SO_APPR,38,SO_ATK,1,SO_ATK,4,SO_WAIT,18,SO_END
SC3c:   db SO_APPR,38,SO_ATK,4,SO_ATK,3,SO_WAIT,24,SO_END
SC3d:   db SO_JUMP,3,SO_JUMP,2,SO_WAIT,18,SO_END

; 4 Wing Zho: crouches, then charges with his sword
SC4:    db SO_RETR,100
        db SO_WAIT,24
        db SO_CHOOSE,3
        dw SC4a,SC4a,SC4b
SC4a:   db SO_SPEC,SX_CHARGE,SO_WAIT,36,SO_END
SC4b:   db SO_APPR,46,SO_ATK,1,SO_ATK,0,SO_WAIT,30,SO_END

; 5 Iron Klaw: a slow axe chop, or a stomp that shakes the floor
SC5:    db SO_APPR,62
        db SO_CHOOSE,3
        dw SC5a,SC5b,SC5a
SC5a:   db SO_ATK,0,SO_WAIT,48,SO_END
SC5b:   db SO_SPEC,SX_STOMP,SO_WAIT,48,SO_END

; 6 Evil Debbie: floats and throws stars, dives; fan gusts
SC6:    db SO_APPR,64
        db SO_CHOOSE,4
        dw SC6a,SC6b,SC6c,SC6a
SC6a:   db SO_SPEC,SX_FLOAT,SO_WAIT,40,SO_END
SC6b:   db SO_SPEC,SX_GUST,SO_WAIT,20,SO_END
SC6c:   db SO_APPR,42,SO_ATK,0,SO_ATK,4,SO_WAIT,30,SO_END

; 7 Big Bao: backs off and charges with his belly
SC7:    db SO_NEAR,40
        dw SC7n
        db SO_RETR,110
        db SO_WAIT,20
        db SO_SPEC,SX_BELLY,SO_WAIT,36,SO_END
SC7n:   db SO_ATK,1,SO_WAIT,20,SO_ATK,4,SO_WAIT,40,SO_END

; 8 Shadow Shu: vanishes and appears again, throwing stars
SC8:    db SO_CHOOSE,3
        dw SC8a,SC8b,SC8c
SC8a:   db SO_SPEC,SX_TELE,SO_WAIT,14,SO_END
SC8b:   db SO_SPEC,SX_STAR2,SO_WAIT,20,SO_JUMP,2,SO_END
SC8c:   db SO_APPR,36,SO_ATK,1,SO_ATK,3,SO_WAIT,20,SO_END

; 9 Gong Bong: floats low, sends rings along the floor
SC9:    db SO_APPR,78
        db SO_CHOOSE,3
        dw SC9a,SC9b,SC9a
SC9a:   db SO_SPEC,SX_RING,SO_WAIT,30,SO_END
SC9b:   db SO_APPR,40,SO_ATK,0,SO_ATK,1,SO_WAIT,30,SO_END

; 10 Fu Chew: a long chain whip at one height at a time
SC10:   db SO_APPR,86
        db SO_CHOOSE,3
        dw SC10a,SC10b,SC10c
SC10a:  db SO_SPEC,SX_WHIPH,SO_WAIT,30,SO_END
SC10b:  db SO_SPEC,SX_WHIPM,SO_WAIT,30,SO_END
SC10c:  db SO_SPEC,SX_WHIPL,SO_WAIT,30,SO_END

; 11 Lin Lin: a spin of three blades, and double flying kicks
SC11:   db SO_APPR,46
        db SO_CHOOSE,3
        dw SC11a,SC11b,SC11c
SC11a:  db SO_SPEC,SX_SPIN,SO_WAIT,24,SO_END
SC11b:  db SO_JUMP,3,SO_WAIT,14,SO_END
SC11c:  db SO_ATK,1,SO_ATK,4,SO_WAIT,20,SO_END

; 12 Yoo Son Ofaa: a bit of everyone
SC12:   db SO_CHOOSE,4
        dw SC12a,SC12b,SC12c,SC12d
SC12a:  db SO_SPEC,SX_CHARGE,SO_WAIT,20,SO_END
SC12b:  db SO_RETR,100,SO_SPEC,SX_STAR2,SO_SPEC,SX_DARTH,SO_WAIT,10,SO_END
SC12c:  db SO_SPEC,SX_FLOAT,SO_WAIT,20,SO_END
SC12d:  db SO_APPR,60,SO_ATK,0,SO_ATK,5,SO_WAIT,16,SO_END
