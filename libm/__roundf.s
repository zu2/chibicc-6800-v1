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
;	Rounding:	nearest, ties away from zero
;	Support:	+0.0, -0.0, subnormal, +Inf, -Inf, NaN
;	Exceptions:	not supported
;
	.export	_roundf
	.export	_lroundf
	.export	__round_add
	.data
;
	.code
;
;	@long = roundf(@long)
;
_roundf:
	jsr	__get_lexp_sign		; AccB = exp (biased)
	cmpb	#150			; exp>=23+127? NaN and Inf are exp==255
	bcc	__round_ret		; return @long
	subb	#127
	bcc	__round_ge1		; exp>126? (fabsf(@long)>=1.0f)
	cmpb	#$FF			; exp==126? (0.5<=fabsf(@long)<1.0f)
	bne	__round_zero
	jmp	__f32Onel		; return +1.0, -1.0
__round_zero:
	jmp	__f32Zerol		; return +0.0, -0.0
__round_ret:
	rts
;
__round_ge1:				; fabsf(@long) >= 1.0f
	jsr	__fracmask		; make mantissa mask
	sec				; (fmask >> 1) + 1
;
;	1 <= abs(@long) < 2^23
;	IX:	0-2,x = fmask
;		3-5,x = fmask >> 1
;	C:	1		(roundf)
;		integer LSB	(nearbyintf)
;	@long = (@long + (fmask >> 1) + C) & ~fmask
;
;	fmask = %1111
;	C	add	carry to integer
;	0	%0111	frac >  0.5
;	1	%1000	frac >= 0.5
;
__round_add:
	ldab	5,x
	adcb	@long+3
	stab	@long+3
	ldab	4,x
	adcb	@long+2
	stab	@long+2
	ldab	3,x
	adcb	@long+1
	stab	@long+1
	bcc	__round_trunc
	inc	long			; carry from exp LSB
__round_trunc:
	jmp	__and_not_fmask
;
_lroundf:
	jsr	_roundf
	jmp	__f32toi32
