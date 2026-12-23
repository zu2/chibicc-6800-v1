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
;	Support:	+0.0, -0.0, subnormal, +Inf, -Inf, NaN
;	Exceptions:	not supported
;
	.zp
	.data
	.code
	.export	_copysignf
;
;	copy sign TOS -> @long
;
_copysignf:
	tsx
	ldab	2,x
	andb	#$80
	ldaa	@long
	anda	#$7F
	aba
	staa	@long
	rts
