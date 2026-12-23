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
        .data
;
        .code
;
;       @long = roundf(@long)
;               parameter passed by @long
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
	ldaa	__lexp
	jmp	__add_half_trunc	; +0.5, then truncate
