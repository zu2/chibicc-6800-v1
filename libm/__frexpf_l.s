;
;	MC6800 floating point arithmetic library for chibicc
;	Small code size and high speed
;
;	Copyright (c) 2026 by ZUKERAN, shin
;
;	Released under the MIT license
;
;	https://github.com/zu2/chibicc-6800-v1?tab=License-1-ov-file#readme
;
;	@long = __frexpf_l(float x, int *exp)
;	x = mantissa * 2^exp
;	0x800000 <= |mantissa| <= 0xffffff
;	+0, -0: mantissa = 0, exp = 0
;	NaN, Inf: mantissa = 0, exp = INT_MAX
;
	.export	___frexpf_l
	.code
___frexpf_l:
	ldaa	@long+1
	ldab	@long
	asla
	rolb
	beq	subnormal
	cmpb	#$ff
	beq	nonfinite
	sec
	rora
	staa	@long+1
	clra
	subb	#150
	sbca	#0
store:
	tsx
	ldx	2,x
	staa	0,x
	stab	1,x
	tst	@long
	bmi	negative
	clr	@long
	rts
negative:
	clr	@long
	jmp	__neg32
subnormal:
	oraa	@long+2
	oraa	@long+3
	beq	clear
	ldab	#<-149
	ldaa	#>-149
norm:
	decb
	asl	@long+3
	rol	@long+2
	rol	@long+1
	bpl	norm
	bra	store
nonfinite:
	ldaa	#$7f
clear:
	tsx
	ldx	2,x
	staa	0,x
	stab	1,x
	ldx	#0
	stx	@long
	stx	@long+2
	rts
