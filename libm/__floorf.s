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
;	Rounding:	toward -Inf
;	Support:	+0.0, -0.0, subnormal, +Inf, -Inf, NaN
;	Exceptions:	not supported
;
	.export	_floorf
	.data
;
	.code
;
;	@long = floorf(@long)
;
_floorf:
	jsr	__get_lexp_sign		; AccB = exp (biased)
	cmpb	#150			; exp>=23+127? NaN and Inf are exp==255
	bcc	__floor_ret		; return @long
	subb	#127
	bcc	__floor_ge1		; exp>126? (fabsf(@long)>=1.0f)
	ldab	@long			; exp<=126, check sign
	jpl	__f32pZero		; sign == 0: return +0.0f
	jsr	__f32iszero
	beq	__floor_ret		; -0.0f
	jmp	__f32mOne		; if @long<0.0f  return -1.0f
__floor_ret:
	rts
;
__floor_ge1:				; fabsf(@long) >= 1.0f
	jsr	__fracmask		; make mantissa mask
	ldab	__sign
	bpl	__floor_trunc		; @long>0: truncate fractional
;	@long<0: round away from zero
;	@long = (@long + fmask) & ~fmask
;	fmask = %1111: +%1111, carry if frac != 0
	ldab	2,x
	addb	@long+3
	stab	@long+3
	ldab	1,x
	adcb	@long+2
	stab	@long+2
	ldab	0,x
	adcb	@long+1
	stab	@long+1
	bcc	__floor_trunc
	inc	long			; carry from exp LSB
__floor_trunc:
	jmp	__and_not_fmask
