;
;	MC6800 floating point arithmetic library for chibicc
;	Small code size and high speed
;
;	Copyright (c) 2025-2026 by ZUKERAN, shin
;	Released under the MIT license
;
;	https://github.com/zu2/chibicc-6800-v1?tab=License-1-ov-file#readme
;
;	Payne-Hanek reduction in pi/2 units
;	entry: @long = x, |x| >= 1
;	exit: @long = normalized magnitude, A = exponent, B = sign | quadrant
	.export	___cordic_rsin
	.export	___cordic_rcos
	.export	___cordic_rtan
;
	.data
;
;	__pdat[8k+s] = frac byte k of 2/pi * 2^(s-25)
;	__win[i] = __pdat[exp(x) - 127 + 8i]
;
__ptab		.equ	__pdat+9
__pbase		.equ	__ptab-9
__pdat:
	.byte	$00,$00,$00,$00,$00,$00,$00,$00
	.byte	$00,$00,$00,$00,$00,$00,$00,$00
	.byte	$00,$00,$01,$02,$05,$0a,$14,$28
	.byte	$51,$a2,$45,$8b,$17,$2f,$5f,$be
	.byte	$7c,$f9,$f3,$e6,$cc,$98,$30,$60
	.byte	$c1,$83,$06,$0d,$1b,$36,$6d,$db
	.byte	$b7,$6e,$dc,$b9,$72,$e4,$c9,$93
	.byte	$27,$4e,$9c,$39,$72,$e4,$c8,$91
	.byte	$22,$44,$88,$10,$20,$41,$82,$05
	.byte	$0a,$15,$2a,$54,$a9,$52,$a5,$4a
	.byte	$94,$29,$53,$a7,$4f,$9f,$3f,$7f
	.byte	$fe,$fc,$f8,$f0,$e1,$c2,$84,$09
	.byte	$13,$27,$4e,$9d,$3a,$75,$ea,$d5
	.byte	$ab,$57,$af,$5f,$be,$7d,$fa,$f4
	.byte	$e8,$d1,$a3,$47,$8f,$1f,$3e,$7d
	.byte	$fa,$f5,$ea,$d4,$a9,$53,$a6,$4d
	.byte	$9a,$34,$69,$d3,$a6,$4d,$9b,$37
	.byte	$6e,$dd,$bb,$77,$ee,$dc,$b8,$70
	.byte	$e0,$c0,$81,$03,$06,$0d,$1b,$36
	.byte	$6d,$db,$b6,$6d,$db,$b6,$6c,$d8
	.byte	$b1,$62,$c5,$8a,$14,$29,$52,$a5
	.byte	$4a,$95,$2b,$56,$ac,$59,$b3,$66
	.byte	$cc,$99,$32,$64,$c9,$93,$27,$4f
	.byte	$9e,$3c,$78,$f1,$e2,$c4,$88,$10
	.byte	$21,$43,$87,$0e,$1c,$39,$72,$e4
; 25 * 8 = 200 bytes, exp(x) - 127 + 72 <= 199
__rp_exp:	.byte	0
__rp_sign:	.byte	0
__rp_ptr:	.byte	0,0
__rp_ct:	.byte	7,8,8		; __rp_mant - __rp_ct = 3 (asl 3,x)
__rp_mant:	.byte	0,0,0
__rp_quad:	.byte	0
__win:		.byte	0,0,0,0,0,0,0,0,0,0
__acc:		.byte	0,0,0,0,0,0,0,0,0,0
__frac		.equ	__acc		; __acc after __rp_mul
;
	.code
;
__rem_turns:
	ldaa	@long
	anda	#$80
	staa	__rp_sign
;	@long = seeeeeee emmmmmmm mmmmmmmm mmmmmmmm
;	AccB  = eeeeeeee, AccA = mmmmmmm0
	ldaa	@long+1
	ldab	@long
	asla
	rolb
	staa	__rp_mant
	ldx	@long+2
	stx	__rp_mant+1
	subb	#127			; exp(x) >= 127, no borrow
	clra
	addb	#<__pbase
	adca	#>__pbase
	staa	__rp_ptr
	stab	__rp_ptr+1
	ldx	__rp_ptr
	ldaa	0,x
	staa	__win+0
	staa	__acc+0
	ldaa	8,x
	staa	__win+1
	staa	__acc+1
	ldaa	16,x
	staa	__win+2
	staa	__acc+2
	ldaa	24,x
	staa	__win+3
	staa	__acc+3
	ldaa	32,x
	staa	__win+4
	staa	__acc+4
	ldaa	40,x
	staa	__win+5
	staa	__acc+5
	ldaa	48,x
	staa	__win+6
	staa	__acc+6
	ldaa	56,x
	staa	__win+7
	staa	__acc+7
	ldaa	64,x
	staa	__win+8
	staa	__acc+8
	ldaa	72,x
	staa	__win+9
	tab
;
;	__acc = AccA:__acc+1..+8:AccB
;	__acc = __win * (2^23 + (__rp_mant >> 1)) mod 2^80
	ldx	#$0708
	stx	__rp_ct
	ldaa	#8
	staa	__rp_ct+2
	ldaa	__acc+0
	ldx	#__rp_ct
__rp_mul:
	aslb
	rol	__acc+8
	rol	__acc+7
	rol	__acc+6
	rol	__acc+5
	rol	__acc+4
	rol	__acc+3
	rol	__acc+2
	rol	__acc+1
	rola
	asl	3,x
	bcc	__rp_skip
	staa	__acc+0
	addb	__win+9
	ldaa	__acc+8
	adca	__win+8
	staa	__acc+8
	ldaa	__acc+7
	adca	__win+7
	staa	__acc+7
	ldaa	__acc+6
	adca	__win+6
	staa	__acc+6
	ldaa	__acc+5
	adca	__win+5
	staa	__acc+5
	ldaa	__acc+4
	adca	__win+4
	staa	__acc+4
	ldaa	__acc+3
	adca	__win+3
	staa	__acc+3
	ldaa	__acc+2
	adca	__win+2
	staa	__acc+2
	ldaa	__acc+1
	adca	__win+1
	staa	__acc+1
	ldaa	__acc+0
	adca	__win+0
__rp_skip:
	dec	0,x
	jne	__rp_mul
	inx
	cpx	#__rp_ct+3
	jne	__rp_mul
	staa	__acc+0
;
;	__frac+0 = qqffffff, q = quadrant, f = fraction
;
	ldaa	__frac
	rola
	rola
	rola
	anda	#3
	ldab	@long
	bpl	__rp_qpos
	nega
__rp_qpos:
	staa	__rp_quad
;
	ldaa	__frac
	anda	#$3f
	staa	__frac
;
;	__frac >= 2^61: __frac = 2^62 - __frac, |n| = q + 1
;
	bita	#$20
	beq	__rp_nocomp
	neg	__frac+7
	bne	__rp_c6
	neg	__frac+6
	bne	__rp_c5
	neg	__frac+5
	bne	__rp_c4
	neg	__frac+4
	bne	__rp_c3
	neg	__frac+3
	bne	__rp_c2
	neg	__frac+2
	bne	__rp_c1
	neg	__frac+1
	bne	__rp_c0
	ldaa	__frac
	nega
	anda	#$3f
	staa	__frac
	bra	__rp_c9
__rp_c6:
	com	__frac+6
__rp_c5:
	com	__frac+5
__rp_c4:
	com	__frac+4
__rp_c3:
	com	__frac+3
__rp_c2:
	com	__frac+2
__rp_c1:
	com	__frac+1
__rp_c0:
	ldaa	__frac
	eora	#$3f			; = ~A & $3f, b7:b6 = 0
	staa	__frac
__rp_c9:
	ldab	@long
	bmi	__rp_cneg
	inc	__rp_quad
	bra	__rp_cdone
__rp_cneg:
	dec	__rp_quad
__rp_cdone:
	ldaa	__rp_sign
	eora	#$80
	staa	__rp_sign
__rp_nocomp:
;
;	__frac = AccA:AccB:__frac+2..+7
	ldab	#128
	stab	__rp_exp
__rp_norm_start:
	ldaa	__frac
	ldab	__frac+1
__rp_bskip:
	tsta
	bne	__rp_norm
	pshb
	ldab	__frac+2
	ldx	__frac+3
	stx	__frac+2
	ldx	__frac+5
	stx	__frac+4
	ldaa	__frac+7
	staa	__frac+6
	clr	__frac+7
	ldaa	__rp_exp
	suba	#8
	staa	__rp_exp
	pula
	bra	__rp_bskip
__rp_norm:
	tsta
	bmi	__rp_ndone
	asl	__frac+7
	rol	__frac+6
	rol	__frac+5
	rol	__frac+4
	rol	__frac+3
	rol	__frac+2
	rolb
	rola
	dec	__rp_exp
	bra	__rp_norm
__rp_ndone:

; normalised magnitude in @long, A = exponent, B = sign | (n & 3)
	staa	@long
	stab	@long+1
	ldx	__frac+2
	stx	@long+2
	ldab	__rp_quad
	andb	#3
	orab	__rp_sign
	ldaa	__rp_exp
	rts

; Quadrant adjustment before circular rotation.
___cordic_rsin:
	jsr	__rem_turns
	bra	reduced_sincos
___cordic_rcos:
	jsr	__rem_turns
	incb
reduced_sincos:
	bitb	#1
	bne	reduced_cos
	bitb	#2
	beq	reduced_sin_sign
	eorb	#$80
reduced_sin_sign:
	andb	#$80
	bra	reduced_rotate
reduced_cos:
	bitb	#2
	bne	reduced_cos_neg
	ldab	#1
	bra	reduced_rotate
reduced_cos_neg:
	ldab	#$81
	bra	reduced_rotate
___cordic_rtan:
	jsr	__rem_turns
	bitb	#1
	bne	reduced_cot
	andb	#$80
	orab	#2
	bra	reduced_rotate
reduced_cot:
	andb	#$80
	eorb	#$80
	orab	#3
reduced_rotate:
	ldx	#turnangle
	jmp	__cordic_rotate

turnangle:
	.word	$2000,$0000
	.word	$25c8,$0a3b
	.word	$27ec,$e16d
	.word	$2888,$8ea1
	.word	$28b0,$d431
	.word	$28ba,$fc2b
	.word	$28bd,$8797
	.word	$28be,$2a89
	.word	$28be,$5347
	.word	$28be,$5d76
	.word	$28be,$6002
	.word	$28be,$60a5
	.word	$28be,$60ce
	.word	$28be,$60d8
	.word	$28be,$60db
	.word	$28be,$60db
	.word	$28be,$60dc
