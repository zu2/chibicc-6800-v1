;
;	MC6800 floating point arithmetic library
;
;	Copyright (c) 2025 by ZUKERAN, shin
;	Released under the MIT license
;
;	https://github.com/zu2/chibicc-6800-v1?tab=License-1-ov-file#readme
;
;	Note: written for chibicc-6800-v1.
;	The code favors small size and speed on the MC6800.
;	Results are correctly rounded to nearest.
;	Inf, NaN, +0.0, -0.0, and subnormals are handled correctly.
;	IEEE 754 exceptions are not handled.
;
;
	.export _sqrtf
	.data
__exp:	.byte	0		; exp
__r:	.byte	0,0,0		; bit mask
__s:	.byte	0,0,0,0		; twice the partial sqrt_mantissa
__t:	.byte	0,0		; trial
;
	.code
;
;	@long = sqrtf(@long)
;
_sqrtf:
	jsr	__f32isNaNorInf	; @long is NaN or Inf? C:NaN, Z:Inf
	bcs	__sqrtf_ret	; NaN, return @long
	bne	__sqrtf_01
	ldab	@long		; Inf, check sign
        bpl     __sqrtf_ret     ;   +Inf, return @long
__sqrtf_NaN:
	jmp	__f32NaN	;   -Inf, return NaN
__sqrtf_ret:
	rts

__sqrtf_01:			; @long is not NaN and Inf
	jsr	__f32iszero	; @long == 0.0?
	beq	__sqrtf_ret	; Yes, return @long
	ldab	@long		; @long < 0.0?
	bmi	__sqrtf_NaN	; Yes, return NaN
;
	ldaa	@long+1
	asla
	ldaa	#0
	rolb			; now, AccB is exp
;
	bne	__sqrtf_05	; not subnormal
;
	incb			; subnormal's exp = -126
__sqrtf_03:
	subb	#1
	sbca	#0
        asl     long+3
        rol     long+2
        rol     long+1         ; mant <<= 1
	bpl	__sqrtf_03	; loop until hidden bit==1
;
__sqrtf_05:
	subb	#127
	sbca	#0
;
;__sqrtf_06:			; √(m*2^e) = √m * 2^(e/2) = √(m*2)* 2^((e-1)/2)
	asra
	rorb
	stab	__exp		; After a right shift, result fits in one byte
;
;	F = mantissa & $7fffff
;	even: 2F
;	odd:  4F + $1000000
	ldaa	#0
	rola			; e & 1
	asl	long+3
	rol	long+2
	rol	long+1
	tsta
	beq	__sqrtf_10
	asl	long+3
	rol	long+2
	rol	long+1
	adca	#0
__sqrtf_10:
	staa	@long
;
	ldx	#$0200
	stx	__s
	ldx	#0
	stx	__s+2
	ldx	#$8000
	stx	__r
;
;	s % (4*r) = 0, t = s + r = s | r
;	1st loop: 8 bits
__sqrtf_12:
	asl	long+3		; @long << 1
	rol	long+2
	rol	long+1
	rol	long
;
	ldab	__r
	orab	__s+1
	stab	__t
;
	ldab	@long+1
	subb	__t
	ldaa	@long
	sbca	__s
	bmi	__sqrtf_15
	stab	@long+1
	staa	@long
;
	ldab	__t
	addb	__r
	stab	__s+1
	bcc	__sqrtf_15
	inc	__s
__sqrtf_15:
	lsr	__r
	bcc	__sqrtf_12
;
	ror	__r+1
	clr	__r+2
;
;	2nd loop: 16 bits
__sqrtf_20:
	asl	long+3		; @long << 1
	rol	long+2
	rol	long+1
	rol	long
;
	ldab	__r+2
	orab	__s+3
	stab	__t+1
	ldab	__r+1
	orab	__s+2
	stab	__t
;
	ldx	@long+2
	ldab	@long+3
	subb	__t+1
	stab	@long+3
	ldaa	@long+2
	sbca	__t
	staa	@long+2
	ldab	@long+1
	sbcb	__s+1
	ldaa	@long
	sbca	__s
	bmi	__sqrtf_25
;
	stab	@long+1
	staa	@long
;
	ldab	__t+1
	addb	__r+2
	stab	__s+3
	ldab	__t
	adcb	__r+1
	stab	__s+2
	bcc	__sqrtf_26
	inc	__s+1
	bra	__sqrtf_26
;
__sqrtf_25:
	stx	@long+2		; restore low 16 bits
__sqrtf_26:
	lsr	__r+1
	ror	__r+2
	bcc	__sqrtf_20
;
;__sqrtf_29:
	ldab	__s+3
	ldaa	__s+2
;
	lsr	__s		; __s>>1
	ror	__s+1
	rora
	rorb
;
	lsr	__s		; __s>>1
	ror	__s+1
	rora
	rorb
	bcc	__sqrtf_32	; G==1?
;
	addb	#1		; yes, round up.
	adca	#0
	bcc	__sqrtf_32
	inc	__s+1
;
__sqrtf_32:
	stab	@long+3
	staa	@long+2
;
	clrb
	ldaa	__exp
	lsra
	rorb
;
	addb	__s+1
	stab	@long+1
	adca	#$3F
	anda	#$7F
	staa	@long
;
	rts
