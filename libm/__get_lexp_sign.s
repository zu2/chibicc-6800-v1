;
;	MC6800 floating point arithmetic library for chibicc
;	Small code size and high speed
;
;	Copyright (c) 2025-2026 by ZUKERAN, shin
;	Released under the MIT license
;
;	https://github.com/zu2/chibicc-6800-v1?tab=License-1-ov-file#readme
;
	.data
;
	.code
	.export	__get_lexp_sign
;
__get_lexp_sign:
	ldaa	@long+1
	ldab	@long
	stab	__sign
	asla
	rolb
	stab	__lexp
	rts
