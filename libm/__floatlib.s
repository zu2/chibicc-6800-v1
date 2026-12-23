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
;	AccAB = signbit(@long)
;		sign bit 0: $0000, 1: $0080
;
_signbit:
	clra
	ldab	@long
	andb	#$80
	rts
