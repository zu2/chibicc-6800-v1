;
;	MC6800 dummy floating point arithmetic library
;
;	Copyright (c) 2025 by ZUKERAN, shin
;	Released under the MIT license
;
;	https://github.com/zu2/chibicc-6800-v1?tab=License-1-ov-file#readme
;
	.zp
	.data
;
	.code
	.export	__i16tof32
	.export	__u16tof32
	.export	__i32tof32
	.export	__u32tof32
	.export	__f32tou32
	.export	__f32toi32
	.export	__f32tou16
	.export	__f32toi16
	.export	__f32tou8
	.export	__f32toi8
	.export	__addf32tos
	.export __subf32tos
	.export __mulf32tos
	.export __divf32tos
	.export __cmpf32tos
	.export __cmpf32x
	.export __addf32x
	.export __subf32x
	.export __mulf32x
	.export __divf32x
	.export __addf32bx
	.export __subf32bx
	.export __mulf32bx
	.export __divf32bx
	.export __cmpf32bx
	.export __addf32dx
	.export __subf32dx
	.export __mulf32dx
	.export __divf32dx
	.export __cmpf32dx
	.export __load32x_addf
	.export __load32x_subf
	.export __load32x_mulf
	.export __load32x_divf
	.export __load32x_cmpf
	.export __f32iszero
;	.export __f32iszerox
	.export __f32isNaNorInf
;	.export __f32isNaNorInfx
	.export __fdiv32x32
	.export	__setup_long
	.export __setup_zin
	.export __f32NaN
	.export __f32NaNx
	.export __f32pZero
	.export __f32Zeros
	.export __f32Zerol
	.export __f32Zerolx
	.export __f32Infs
	.export __f32Infl
	.export __f32mOne
	.export __f32Onel
	.export __adj_subnormal
;
	.export	_fabsf
	.export	_isinf
	.export	_isnan
	.export	_isfinite
        .export _signbit
        .export _frexpf
        .export _ldexpf
        .export _modff
;
	.export	__check_nan
	.export	__float_to_str
	.export	__float_to_exp_str
	.export	__float_to_hex_str
;
__i16tof32:
__u16tof32:
__i32tof32:
__u32tof32:
__f32tou32:
__f32toi32:
__f32tou16:
__f32toi16:
__f32tou8:
__f32toi8:
__addf32tos:
__subf32tos:
__mulf32tos:
__divf32tos:
__cmpf32tos:
__cmpf32x:
__addf32x:
__subf32x:
__mulf32x:
__divf32x:
__addf32bx:
__subf32bx:
__mulf32bx:
__divf32bx:
__cmpf32bx:
__addf32dx:
__subf32dx:
__mulf32dx:
__divf32dx:
__cmpf32dx:
__load32x_addf:
__load32x_subf:
__load32x_mulf:
__load32x_divf:
__load32x_cmpf:
__f32iszero:
__f32iszerox:
__f32isNaNorInf:
__f32isNaNorInfx:
__fdiv32x32:
__setup_long:
__setup_zin:
__f32NaN:
__f32NaNx:
__f32pZero:
__f32Zeros:
__f32Zerol:
__f32Zerolx:
__f32Infs:
__f32Infl:
__f32mOne:
__f32Onel:
__adj_subnormal:
;
_fabsf:
_isinf:
_isnan:
_isfinite:
_signbit:
_frexpf:
_ldexpf:
_modff:
;
__check_nan:
__float_to_str:
__float_to_exp_str:
__float_to_hex_str:
;
        ldx #dummy_mes
        bra mes_start
loop:
        jsr _putchar
        inx
mes_start:
        ldab 0,x
        bne loop
        ldab #$ff
        jmp _abort
;
dummy_mes:
        .ascii "Dummy floating-point library called."
        .byte   0
        
