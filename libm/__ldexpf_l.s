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
;	@long = __ldexpf_l(long x, int n)
;	@long = __ldexpf_ul(unsigned long x, int n)
;
;	x * 2^n, rounded once
;	Rounding: nearest, ties to even
;
	.export	___ldexpf_l
	.export	___ldexpf_ul
	.code
___ldexpf_l:
	ldaa	@long
	anda	#$80
	staa	__sign
	beq	start
	jsr	__neg32
	bra	start
___ldexpf_ul:
	clr	__sign
start:
	ldab	#127+31		; biased exp
	ldaa	@long
	bmi	exp
	bne	bit_loop
	oraa	@long+1
	oraa	@long+2
	oraa	@long+3
	beq	zero
byte_norm:
	subb	#8
	ldx	@long+2
	ldaa	@long+1
	stx	@long+1
	clr	long+3
	tsta
	beq	byte_norm
	bmi	exp
bit_loop:
	decb
	asl	long+3
	rol	long+2
	rol	long+1
	rola
	bpl	bit_loop
exp:
;	AccAB = biased exp + n
	staa	@long
	tsx
	addb	3,x
	ldaa	2,x
	adca	#0
	bvs	inf
	beq	exp_low
	bpl	inf
	cmpa	#$ff
	bne	zero
	cmpb	#<-23			; exp < -23 ?
	bcc	subnormal
zero:
	jmp	__f32Zeros
inf:
	jmp	__f32Infs
exp_low:
	cmpb	#255
	beq	inf
	tstb
	bne	round
subnormal:
;	A = sticky count, B = exp - 1
	clra
	decb
sub_loop:
	lsr	long
	ror	long+1
	ror	long+2
	ror	long+3
	adca	#0
	incb
	bne	sub_loop
	tsta
	beq	round
	ldaa	@long+3
	oraa	#1
	bra	round_a
round:
;	@long[0..2]: mant, @long[3]: G/S
	ldaa	@long+3
round_a:
	cmpa	#$80
	bcs	pack
	bne	rup
	ldaa	@long+2
	lsra
	bcc	pack
rup:
	inc	long+2
	bne	pack
	inc	long+1
	bne	pack
	inc	long
	beq	carry
	bpl	pack
	tstb
	bne	pack
	incb
	bra	pack
carry:
	ldaa	#$80
	staa	@long
	incb
	cmpb	#255
	beq	inf
pack:
	ldx	@long+1
	stx	@long+2
	ldaa	@long
	asla
	lsrb
	rora
	staa	@long+1
	orab	__sign
	stab	@long
	rts
