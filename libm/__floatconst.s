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
;
	.data
	.export	__NAN
	.export	__INFINITY
__NAN:
	.byte	$7F,$C0,$00,$00
__INFINITY:
	.byte	$7F,$80,$00,$00
