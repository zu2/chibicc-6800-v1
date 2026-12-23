;
;	MC6800 floating point arithmetic library for chibicc
;	Small code size and high speed
;
;	Copyright (c) 2025-2026 by ZUKERAN, shin
;	Released under the MIT license
;
;	https://github.com/zu2/chibicc-6800-v1?tab=License-1-ov-file#readme
;
;	int __isintf(float x)
;	@long -> AccA:B (0 or 1)
;
	.export	___isintf
	.code
___isintf:
	ldab	@long
	ldaa	@long+1
	asla
	rolb				; B = exp
	cmpb	#255
	beq	__isintf_no		; NaN, Inf
	subb	#127
	bcs	__isintf_1		; |x| < 1
	cmpb	#7
	bhi	__isintf_2		; |x| >= 256
;
	ldx	@long+2
	bne	__isintf_no
	jsr	__fracmask
	ldaa	0,x
	anda	@long+1
	bne	__isintf_no
__isintf_yes:
	clra
	ldab	#1
	rts
;
__isintf_2:
	cmpb	#23
	bcc	__isintf_yes
	jsr	__fracmask
	jsr	__bit_fmask
	beq	__isintf_yes
__isintf_no:
	clra
	clrb
	rts
;
__isintf_1:
	jsr	__f32iszero
	beq	__isintf_yes
	bra	__isintf_no
