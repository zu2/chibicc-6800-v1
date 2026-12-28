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
;	Support:	+0.0, -0.0, subnormal, +Inf, -Inf, NaN
;	Exceptions:	not supported
;
	.export	_fabsf
	.export	_isinf
	.export	_isnan
	.export	_isfinite
	.export	_isnormal
	.export	_fpclassify
	.export	_signbit
	.data
	.code
;
;	@long = fabsf(@long)
;
_fabsf:
	asl	long			; sign bit = 0
	lsr	long
	rts
;
;
;	AccAB = isinf(@long)
;
_isinf:
	jsr	__f32isNaNorInf
	bcs	__isinf_not_inf		; NaN: return 0
	bne	__isinf_not_inf		; not Inf: return 0
	ldaa	@long
	bpl	__isinf_pInf
	ldab	#$FF			; if -Inf, return -1
	tba
	rts
__isinf_not_inf:
__isfinite_non:
	clrb
	clra
	rts
;
;
;	AccAB = isnan(@long)
;
_isnan:
	jsr	__f32isNaNorInf		; if NaN, C=1
	rolb
	clra
	andb	#1
	rts
;
;	AccAB = isfinite(@long)
;		return (NaN or Inf)? 0: non-zero;
;
_isfinite:
	jsr	__f32isNaNorInf		; NaN: C=1, Inf: Z=1
	bls	__isfinite_non		; C=1 or Z=1
__isinf_pInf:				; if +Inf, return 1
	clra
	ldab	#1
	rts
;
;	AccAB = isnormal(@long)
;
_isnormal:
	ldab	@long+1
	ldaa	@long
	aslb
	rola				; AccA = exp
	clrb
	deca
	cmpa	#$FE			; exp != 0 && exp != 255
	rolb
	clra
	rts
;
;	AccAB = fpclassify(@long)
;	FP_* in include/math.h
;
FP_INFINITE	.equ	0
FP_NAN		.equ	1
FP_ZERO		.equ	2
FP_SUBNORMAL	.equ	3
FP_NORMAL	.equ	4
;
_fpclassify:
	ldaa	@long+1
	ldab	@long
	asla
	rolb				; AccB = exp
	beq	__fpclassify_1
	incb
	beq	__fpclassify_2
	ldab	#FP_NORMAL
	bra	__fpclassify_3
__fpclassify_1:
	ldab	#FP_ZERO
__fpclassify_2:
	oraa	@long+2
	oraa	@long+3
;	FP_INFINITE + (mant != 0) or FP_ZERO + (mant != 0)
	nega
	adcb	#0
__fpclassify_3:
	clra
	rts
;
;	AccAB = signbit(@long)
;		sign bit 0: $0000, 1: $0080
;
_signbit:
	clra
	ldab	@long
	andb	#$80
	rts
