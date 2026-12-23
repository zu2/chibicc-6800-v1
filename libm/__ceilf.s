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
;	Rounding:	toward +Inf
;	Support:	+0.0, -0.0, subnormal, +Inf, -Inf, NaN
;	Exceptions:	not supported
;
        .export	_ceilf
        .code
;
;       @long = ceil(@long)
;               parameter passed by @long
;               ceil(x) == -floor(-x)
;
_ceilf:
	ldaa	@long
	eora	#$80
	staa	@long
	jsr	_floorf
	ldaa	@long
	eora	#$80
	staa	@long
	rts
