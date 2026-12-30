;
;	MC6800 floating point arithmetic library for chibicc
;	Small code size and high speed
;
;	Copyright (c) 2025-2026 by ZUKERAN, shin
;	Released under the MIT license
;
;	https://github.com/zu2/chibicc-6800-v1?tab=License-1-ov-file#readme
;
;	Format:		IEEE 754 binary32
;	Accuracy:	exact
;	Rounding:	nearest, ties to even
;	Support:	+0.0, -0.0, subnormal, +Inf, -Inf, NaN
;	Exceptions:	not supported
;
	.export	_nearbyintf
	.export	_rintf
	.export	_lrintf
	.code
;
;	@long = nearbyintf(@long)
;
;
_rintf:
_nearbyintf:
	jsr	__get_lexp_sign		; AccB = exp (biased)
	cmpb	#150			; exp>=23+127? NaN and Inf are exp==255
	bcc	__nbintf_ret		; return @long
	subb	#127
	bcc	__nbintf_ge1		; exp>=127 (fabsf(@long)>=1.0f)
	cmpb	#$FF			; exp==126? (0.5<=fabsf(@long)<1.0f)
	bne	__nbintf_zeros
	ldab	@long+1			; 0.5f -> 0.0f, ties to even
	orab	@long+2
	orab	@long+3
	beq	__nbintf_zeros
	jmp	__f32Onel
__nbintf_zeros:
	jmp	__f32Zerol
__nbintf_ret:
	rts
;
__nbintf_ge1:				; fabsf(@long) >= 1.0f
	jsr	__fracmask		; make mantissa mask
;	exp == 127: exp LSB == hidden bit == 1
	ldab	2,x			; fmask+1: integer LSB mask
	addb	#1			; addb sets C, incb does not
	andb	@long+3			; ANDB keeps C
	bne	__nbintf_1
	ldab	1,x
	adcb	#0
	andb	@long+2
	bne	__nbintf_1
	ldab	0,x
	adcb	#0
	andb	@long+1
__nbintf_1:
	negb				; C = integer LSB
	jmp	__round_add		; nearest, ties to even
;
_lrintf:
	jsr	_nearbyintf
	jmp	__f32toi32
