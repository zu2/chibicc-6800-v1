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
;	Rounding:	toward zero
;	Support:	+0.0, -0.0, subnormal, +Inf, -Inf, NaN
;	Exceptions:	not supported
;
        .export	_truncf
        .data
        .code
;
;       @long = truncf(@long)
;               parameter passed by @long
;
;
_truncf:
	jsr	__get_lexp_sign
	cmpb	#150
	bcc	__truncf_ret		; if exp>=150 return @long itself
	subb	#127
	jcs	__f32Zerol		; if exp<=126 return +0.0, -0.0
	jsr	__fracmask
	jmp	__and_not_fmask
__truncf_ret:
	rts
