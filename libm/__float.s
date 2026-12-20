;	MC6800 floating point arithmetic library
;
;	Copyright (c) 2025-2026 by ZUKERAN, shin
;	Released under the MIT license
;
;	https://github.com/zu2/chibicc-6800-v1?tab=License-1-ov-file#readme
;
;
;	+, -, *, / are correctly rounded to nearest, ties to even.
;	Inf, NaN, +0.0, -0.0, and subnormals are handled correctly.
;
;	TODO:
;		Exception handling
;
	.export	__i16tof32
	.export	__u16tof32
	.export	__i32tof32
	.export	__u32tof32
	.export	__f32tou32
	.export	__f32toi32
	.export	__f32tou16
	.export	__f32toi16
	.export	__f32tou16x
	.export	__f32toi16x
	.export	__f32tou8
	.export	__f32toi8
	.export	__addf32tos
	.export __subf32tos
	.export __mulf32tos
	.export __divf32tos
	.export __cmpf32tos
	.export __cmpf32_x2
	.export __cmpf32_x
	.export __cmpf32x
	.export __cmpf32bx
	.export __cmpf32dx
	.export __load32x_addf
	.export __load32x_subf
	.export __load32x_mulf
	.export __load32x_divf
	.export __load32x_cmpf
	.export __f32iszero
	.export __f32isNaNorInf
	.export __fdiv32x32
	.export	__setup_long
	.export __setup_zin
	.export __f32NaN
	.export __f32NaNx
	.export __f32zerox
	.export __f32zeros
	.export __f32ones
	.export	__f32Infs
	.export __adj_subnormal
	.export __sign
	.export __fp_work
	.export __lexp
	.export __addf32x
	.export __subf32x
	.export __mulf32x
	.export __divf32x
	.export __addf32bx
	.export __subf32bx
	.export __mulf32bx
	.export __divf32bx
	.export __addf32dx
	.export __subf32dx
	.export __mulf32dx
	.export __divf32dx

	.zp
	.data
;	.export __f32iszerox
;	.export __f32isNaNorInfx
;
;
	.data
__signs_differ:	.byte	0	; b7: sign(@long) ^ sign(TOS) ^ (op == '-')
__sign:	.byte	0	; b7: result sign
__lexp:	.byte	0	; @long's exp
__expdiff:.word	0	; @long's exp - TOS's exp
__exp2: .word	0	; exp work. subnormal use 2byte (127 to -149)
__fp_ix:.word	0	; IX save
__fp_op:.word	0	; working copy
	.word	0
__fp_work:
	.word	0
	.word	0
	.word	0
	.word	0

	.code
;
;	(0-3,x) is NaN? (exp==255)
;		NaN: 7F800001-7FFFFFFF, FF800001-FFFFFFFF
;		Inf: 7F800000 or FF800000
;	C=1: NaN
;	Z=1: Inf
;
__f32isNaNorInf:
	ldx	#long
__f32isNaNorInfx:
	ldab	1,x
	ldaa	0,x
	aslb
	rola			; AccA=exp, b=(b22-b16)<<1, don't care sign.
	adda	#1
	bne	__f32isNaN_1	; if exp!=$FF, not NaN and Inf. C=0,Z=0
	;			; exp == 255, check mantissa
	;			; Here, a is zero
	sba			; a-b → 0-b
	bne	__f32isNaN_1	; if b!=0 then jump Z=0 C=1
	cmpa	2,x		; Here, a==0, cmpa is faster than tst
	bne	__f32isNaN_1	; ditto
	cmpa	3,x	
__f32isNaN_1:			; Z=0, C=0 not NaN,Inf
	rts			; Z=1, C=0 Inf
				; Z=0, C=1 NaN
;
;	__f32iszero:	@long	== 0.0 ?
;	__f32iszerox:	(0-3.x)	== 0.0?
;
;	0.0 == 0x0000 0000 or 0x8000 0000
;	if 0.0 then Z=1 else Z=0
;
__f32iszero:
	ldab	@long
	andb	#$7F
	bne	iszero_ret
	orab	@long+1
	orab	@long+2
	orab	@long+3
iszero_ret:
	rts

__f32iszerox:
	ldab	0,x
	andb	#$7F
	bne	iszerox_ret
				; Here, b is zero
        orab    1,x
        orab    2,x
        orab    3,x
iszerox_ret:
	rts
;
;	int16 to float32
;
;	@long ← (float)AccAB
;
__i16tof32:
	tstb
	bne	__i16tof32_1
	tsta
	jeq	__f32zero	; load 0.0 and return
	;
__i16tof32_1:
	staa	__sign
	bpl	__i16tof32_05
	nega			; AccAB = -AccAB
	negb
	sbca	#0
	;
__i16tof32_05:
	bne     __i16tof32_10   ; i16 in ±0〜255
	ldaa    #$87            ; exp ($86+1), if i16>=128 then exp=$86
__i16tof32_06:                  ; Shift left until the MSB becomes 1
	deca
	aslb
	bcc     __i16tof32_06 
;
	asl     __sign
	rora
	rorb
	stab    @long+1
	staa    @long
	clr     long+3
	clr     long+2
	rts
;
__i16tof32_10:                  ; i16 in ±256〜32768
	stab	@long+2
	ldab	#$8f		; exp ($8e+1), if i16>=32768 then exp=$8E
__i16tof32_20:			; Shift left until the MSB becomes 1
	decb
	asl	long+2
	rola
	bcc	__i16tof32_20	; loop until C=1
;__i16tof32_21:
	asl	__sign
	rorb
	rora
	ror	long+2		; shifted over 1bit, fix it.
	staa	@long+1
	stab	@long
	clr	long+3
	rts
;
;	uint16 to float32
;
__u16tof32:
	tstb
	bne	__u16tof32_1
	tsta
	jeq	__f32zero	; load 0.0 and return
	;
__u16tof32_1:
	stab	@long+2
	ldab	#$8f
__u16tof32_20:			; Shift left until most significant bit to 1
	decb
	asl	long+2
	rola
	bcc	__u16tof32_20	; loop until C=1 (hidden bit check)
;__u16tof32_21:
	lsrb
	rora			; shifted over 1bit, fix it.
	ror	long+2
	staa	@long+1
	stab	@long
	clr	long+3
	rts
;
;__f32LONG_MIN:			; -2147483648 (0x8000 0000) = CF00 0000
;	ldx	#0
;	stx	@long+2
;	ldx	#$CF00
;	stx	@long
;	rts
;
;	int32 to float32
;
__i32tof32:
	ldx	#long
__i32tof32x:
	ldab	0,x
	orab	1,x
	orab	2,x
	orab	3,x
	jeq	__f32zero	;   return +0.0
;__i32tof32_1:
	ldab	0,x
	andb	#$80
	stab	__sign		; b7:sign bit
	bpl	__i32tof32_2
	jsr	__neg32x	; negate (0-3,x)
__i32tof32_2:
	ldaa	0,x
	beq	__i32tof32_left	; need left shift
;
	ldab	#$96		; exp.
	clr	__fp_work
__i32tof32_right:		; right shift is required until the MSB byte becomes 0
	incb
	lsra
	ror	1,x
	ror	2,x
	ror	3,x
	ror	__fp_work		; save R/S bit
	tsta
	bne	__i32tof32_right
	ldaa	__fp_work
	bpl	__i32tof32_done	; if R==0 no round up.
	anda	#$7F		; get sticky
	bne	__i32tof32_rup	; if S==1 do round up.
	ldaa	3,x
	lsra
	bcc	__i32tof32_done	; LSB==0?
;				; R==1 && (sticky || LSB==1)
__i32tof32_rup:
	inc	3,x
	bne	__i32tof32_done
	inc	2,x
	bne	__i32tof32_done
	inc	1,x
	bne	__i32tof32_done
;				; carry occurred from rounding. Shift 1bit
;	sec
	ror	1,x
	ror	2,x
	ror	3,x
	incb			; exp++
;
__i32tof32_done:
	asl	1,x		; clear hidden bit and set exp's LSB
	lsrb
	ror	1,x
	orab	__sign
	stab	0,x
	rts
__i32tof32_left:		; left shift is required until hidden bit==1
	ldab	#$96
	tst	1,x		; MSB bit already set?
	bmi	__i32tof32_done
__i32tof32_left2:
	decb
	asl	3,x
	rol	2,x
	rol	1,x
	bpl	__i32tof32_left2
	bra	__i32tof32_done
;
;	uint32 to float32
;
__u32tof32:
	ldx	#long
__u32tof32x:
	ldab	0,x
	orab	1,x
	orab	2,x
	orab	3,x
	jeq	__f32zero	;   return +0.0
;
	ldaa	0,x
	beq	__u32tof32_left	; need left shift
;
	ldab	#$96		; exp.
	clr	__fp_work
__u32tof32_right:		; right shift is required until the MSB byte becomes 0
	incb
	lsra
	ror	1,x
	ror	2,x
	ror	3,x
	ror	__fp_work		; save R/S bit
	tsta
	bne	__u32tof32_right
	ldaa	__fp_work
	bpl	__u32tof32_done	; if R==0 no round up.
	anda	#$7F		; get sticky
	bne	__u32tof32_rup	; if S==1 do round up.
	ldaa	3,x
	lsra
	bcc	__u32tof32_done	; LSB==0?
;				; R==1 && (sticky || LSB==1)
__u32tof32_rup:
	inc	3,x
	bne	__u32tof32_done
	inc	2,x
	bne	__u32tof32_done
	inc	1,x
	bne	__u32tof32_done
;				; carry occurred from rounding. Shift 1bit
;	sec			; MSB is hidden bit, it doesn't need to be set.
	ror	1,x
	ror	2,x
	ror	3,x
	incb			; exp++
;
__u32tof32_done:
	asl	1,x		; clear hidden bit and set exp's LSB
	lsrb
	ror	1,x
	stab	0,x
	rts
__u32tof32_left:		; left shift is required until hidden bit==1
	ldab	#$96
	tst	1,x		; MSB bit already set?
	bmi	__u32tof32_done
__u32tof32_left2:
	decb
	asl	3,x
	rol	2,x
	rol	1,x
	bpl	__u32tof32_left2
	bra	__u32tof32_done
;
;	float to unsigned long
;		@long -> @long
;
__f32tou32:
	ldab	@long
	bmi	__u32zero	; if x<0 then return 0
	ldaa	@long+1
	asla
	rolb			; B = exp
	cmpb	#$7f		; if exp<=$7e (x < 1.0) then return 0;
	bcs	__u32zero
	cmpb	#$9f		; if exp>=$9f (x >= 4,294,967,295)
	bcc	__u32_ffffffff		; UB. return 4,294,967,295
	sec		; recover hidden bit
	rora
	cmpb	#$8e		; x < 32768
	bcs	__f32tou32_1
	staa	@long+1
	clr	long
	subb	#$96		; B = exp-$96 (bias + 23)
	beq	__f32tou32_ret
	jcc	__shl32
	negb
	jmp	__shr32u
__f32tou32_1:
	subb	#$86		; B = exp-$86
	bhi	__f32tou32_4	; x >= 256
	beq	__f32tou32_3
__f32tou32_2:
	lsra
	incb
	bne	__f32tou32_2
__f32tou32_3:
	tab
	clra
	bra	__f32tou32_6
;
__f32tou32_4:
	subb	#8		; B = exp-$8E
	stab	@tmp2
	ldab	@long+2
__f32tou32_5:
	lsra
	rorb
	inc	tmp2
	bne	__f32tou32_5
__f32tou32_6:
	staa	@long+2
	stab	@long+3
	ldx	#0
	stx	@long
	rts
;
__f32zerox:
	ldab	__sign
	andb	#$80
	stab	0,x
	clrb
	stab	1,x
	stab	2,x
	stab	3,x
__f32tou32_ret:
	rts
__f32mZero:
	ldab	#$80
	bra	__f32zeros_3
__f32zeros:
	ldab	__sign
	andb	#$80
__f32zeros_3:
	stab	@long
	clrb
	stab	@long+3
	stab	@long+2
	stab	@long+1
	rts
;__f32pZero:
;	clrb
;	stab	@long
;	stab	@long+1
;	stab	@long+2
;	stab	@long+3
;	rts
__f32pZero:
__f32zero:
__i32zero:
__u32zero:
	ldx	#0
	stx	@long+2
	stx	@long
	rts
__f32_ffffffff:
__i32_ffffffff:
__u32_ffffffff:
	ldx	#$ffff
	stx	@long+2
	stx	@long
	rts
__i32_7fffffff:
	ldx	#$ffff
	stx	@long+2
	ldx	#$7fff
	stx	@long
	rts
__i32_80000000:
	ldx	#0
	stx	@long+2
	ldx	#$8000
	stx	@long
	rts
__f32Infs:
	ldab	__sign
__f32Inf:		; return signbit(AccB)? 7f80 0000: ff80 0000;
	bmi	__f32mInf
__f32pInf:
	ldx	#$7F80
__f32Inf_2:
	stx	@long
	ldx	#$0000
	stx	@long+2
	rts
__f32mInf:
	ldx	#$FF80
	bra	__f32Inf_2
__f32ones:
	tst	__sign
	bpl	__f32pOne
__f32mOne:
	ldx	#$BF80
	bra	__f32pOne_2
__f32pOne:
	ldx	#$3F80
__f32pOne_2:
	stx	@long
	ldx	#$0000
	stx	@long+2
	rts
;
;	load plus/minus qNaN into @long
;
__f32NaN:
	ldx	#long
__f32NaNx:
	ldab	#$7F		; only +qNaN return
	stab	0,x
	ldab	#$C0
	stab	1,x
	clrb
	stab	2,x
	stab	3,x
	rts
;
;
;	float to signed long
;		@long -> @long
;
__f32toi32:
	ldab	@long
	pshb
	andb	#$7F
	stab	@long
	jsr	__f32tou32
	pulb
	ldaa	@long
	bmi	__f32toi32_1
	tstb
	jmi	__neg32
	rts
__f32toi32_1:			; UB
	tstb
	jmi	__i32_80000000
	jmp	__i32_7fffffff
;
;	float to unsigned char
;		@long -> AccB, clear AccA
;
__f32tou8:
	bsr	__f32tou16
	clra
	rts
;
;	float to unsigned int
;		@long -> AccA:B
;		0,x   -> AccA:B
;
__f32tou16:
	ldx	#long
__f32tou16x:
	ldab	0,x
	bmi	__u16zero	; if x<0 then return 0
	ldaa	1,x
	asla
	rolb			; B = exp
	sec
	rora			; A = MSB
	subb	#$7F		; if exp<=$7e (x < 1.0) then return 0;
	bcs	__u16zero
	subb	#7		; B = exp-$86
	bls	__f32toi_shr8
	subb	#8		; B = exp-$8E
	bcs	__f32toi_shr16
	beq	__f32tou16_1		; exp==$8e ?
__u16_ffff:		; x >= 65536, return 65535
	ldab	#$FF
	tba
	rts
__f32tou16_1:
	ldab	2,x
	rts
__s8zero:
__s16zero:
__u16zero:
	clrb
	clra
	rts
;
;	float to signed short/int
;		@long -> AccA:B
;		0,x   -> AccA:B
;
__f32toi16:
	ldx	#long
__f32toi16x:
	ldab	0,x
	ldaa	1,x
	asla
	rolb			; B = exp
	sec			; set hidden bit
	rora			; A = MSB
	subb	#$7F		; if exp<=$7e (|x| < 1.0) then return 0;
	bcs	__s16zero
	subb	#7		; B = exp-$86
	bls	__f32toi_shr8
	subb	#8		; B = exp-$8E
	bcc	__f32toi16_1		; |x| >= 32768
;	A = high mantissa byte, B = exp-$8E (-7..-1)
__f32toi_shr16:
	stab	@tmp2		; save shift count
	ldab	2,x
__f32toi_shr16_1:
	lsra
	rorb
	inc	tmp2
	bne	__f32toi_shr16_1
	tst	0,x
	bpl	__f32toi_shr16_2
	nega
	negb
	sbca	#0
__f32toi_shr16_2:
	rts
;	A = high mantissa byte, B = exp-$86 (-7..0), Z from subb
__f32toi_shr8:
	beq	__f32toi_shr8_2
__f32toi_shr8_1:
	lsra
	incb
	bne	__f32toi_shr8_1
__f32toi_shr8_2:
	tab
	clra
	tst	0,x
	bpl	__f32toi_shr8_3
	negb
	deca
__f32toi_shr8_3:
	rts
__f32toi16_1:
	ldaa	0,x		; check sign
	bmi	__s16_8000	; x <= -32768
__s16_7fff:			; x > 32767, return 32767
	ldab	#$FF
	ldaa	#$7F
	rts
__s16_8000:			; x <= -32768, return -32768
	clrb
	ldaa	#$80
	rts
;
;	float to signed char
;		@long -> AccB
;
__f32toi8:
	ldx	#long
__f32toi8x:
	ldab	0,x
	ldaa	1,x
	asla
	rolb			; B = exp
	sec			; set hidden bit
	rora			; A = MSB
	cmpb	#$7f		; if exp<=$7e (|x| < 1.0) then return 0;
	bcs	__s8zero
	subb	#$86		; if exp>=$86 (|x| >= 128)
	bcs	__f32toi_shr8_1
	ldaa	0,x		; check sign
	bmi	__s8_80		; x <= -128
__s8_7f:			; x > 127, return 127
	ldab	#$7F
	clra
	rts
__s8_80:			; x <= -128, return -128
	ldab	#$80
	ldaa	#$FF
	rts
;
;	__fp_work:
;	  +1..+3  mant 24bit
;	  +4      b7:G b6:R b5:S
;	  +5      work area
;	  +6..+7  save X
;
;	@long - TOS = @long + (-TOS)
;
__subf32bx:
	clra
__subf32dx:
	jsr	__adx
__subf32x:
	ldab	0,x
	eorb	@long
	comb
	bra	__addf32_10
;
;	@long = TOS + @long
;
__addf32bx:
	clra
__addf32dx:
	jsr	__adx
__addf32x:
	ldab	0,x
	eorb	@long
__addf32_10:
	andb	#$80
	stab	__signs_differ
;	AccA = exp(TOS), AccB = exp(@long)
	ldaa	1,x
	asla
	ldaa	0,x
	rola
	beq	__addf32_11
	cmpa	#255
	beq	__addf32_11
	ldab	@long+1
	aslb
	ldab	@long
	rolb
	beq	__addf32_11
	cmpb	#255
	jne	__addf32_20
;
__addf32_11:			; exp == 0 or 255
	stx	__fp_ix
	jsr	__setup_zin_x
	bitb	#$3F
	beq	__addf32_18	; subnormal
;
	bitb	#$03		; TOS or @long is NaN?
	bne	__addf32_12
;
	bitb	#$0C		; TOS or @long is Inf?
	beq	__addf32_15
	bitb	#$04		; @long is Inf?
	beq	__addf32_14
	bitb	#$08		; TOS is Inf too?
	beq	__addf32_13
	tst	__signs_differ
	bpl	__addf32_13
__addf32_12:
	jmp	__f32NaN
__addf32_13:
	rts
	;
__addf32_14:			; TOS is Inf, @long is not
	ldab	@long
	eorb	__signs_differ
	jmp	__f32Inf
;
__addf32_15:			; TOS == 0 or @long == 0
	bitb	#$20		; TOS == 0.0?
	beq	__addf32_16
	bitb	#$10		; @long == 0.0 too?
	beq	__addf32_17
	tst	__signs_differ
	bpl	__addf32_13
	jmp	__f32pZero	; (+0) + (-0) = +0
;
__addf32_16:			; @long == 0, TOS != 0
	ldab	@long
	eorb	__signs_differ
	andb	#$80
	stab	__sign
	ldx	__fp_ix
	ldx	2,x
	stx	@long+2
	ldx	__fp_ix
	ldx	0,x
	stx	@long
	ldab	@long
	andb	#$7F
	orab	__sign
	stab	@long
__addf32_17:
	rts
;
__addf32_18:			; subnormal
	ldx	__fp_ix
;	AccA = exp(TOS), AccB = exp(@long)
	ldaa	1,x
	asla
	ldaa	0,x
	rola
	ldab	@long+1
	aslb
	ldab	@long
	rolb
__addf32_20:
;	exp(TOS) > exp(@long): shift @long
;	exp(TOS) < exp(@long): shift TOS
	staa	__lexp
	sba			; AccA = exp(TOS) - exp(@long)
	bhi	__addf32_42
	bcs	__addf32_40
;	exp(TOS) == exp(@long)
	tst	__signs_differ
	bpl	__addf32_41	; same sign, add
;	mant(TOS) cmp mant(@long)
	ldab	1,x
	cmpb	@long+1
	bne	__addf32_30
	ldab	2,x
	cmpb	@long+2
	bne	__addf32_30
	ldab	3,x
	cmpb	@long+3
	jeq	__f32pZero	; x + (-x) = +0.0
__addf32_30:
	bhi	__addf32_42	; abs(TOS) > abs(@long)
	bra	__addf32_41	; abs(TOS) < abs(@long)
__addf32_40:			; exp(TOS) < exp(@long)
	stab	__lexp
	nega
__addf32_41:
;	__fp_ix = &long, B:X = TOS[23:0]
	ldab	@long
	andb	#$80
	stab	__sign
	ldab	1,x
	ldx	2,x
	stx	__fp_work+6	; X = TOS[15:0]
	ldx	#long
	stx	__fp_ix
	ldx	__fp_work+6
	bra	__addf32_50
;
__addf32_42:
;	__fp_ix = &TOS, B:X = @long[23:0]
	stx	__fp_ix
	ldab	@long
	eorb	__signs_differ
	andb	#$80
	stab	__sign
	ldab	@long+1
	ldx	@long+2
__addf32_50:
;	AccA = abs(exp(TOS) - exp(@long))
;	__lexp = max(exp(TOS), exp(@long))
	cmpa	__lexp		; min(exp(TOS), exp(@long)) == 0?
	beq	__addf32_51
	orab	#$80		; set hidden bit
	bra	__addf32_52
__addf32_51:			; subnormal
	tsta
	beq	__addf32_52	; both subnormal
	deca
__addf32_52:
;	mant >>= AccA
	cmpa	#8
	bcs	__setup_work_10
	cmpa	#16
	bcs	__setup_work_20
	cmpa	#24
	bcs	__setup_work_30
	cmpa	#26
	bcs	__setup_work_40
;	AccA >= 26: G = R = 0
	ldx	__fp_ix
	ldab	0,x
	andb	#$7f
	orab	__sign
	stab	@long
	ldab	1,x
	stab	@long+1
	ldx	2,x
	stx	@long+2
	rts
;
__setup_work_10:		; 0 to 7
	stab	__fp_work+1
	stx	__fp_work+2
	clrb
	tsta
	beq	__setup_work_60
__setup_work_11:
	lsr	__fp_work+1
	ror	__fp_work+2
	ror	__fp_work+3
	rorb
	deca
	bne	__setup_work_11
	bra	__setup_work_60
;
__setup_work_30:		; 16 to 23
	stab	__fp_work+3
	stx	__fp_work+4
	ldab	__fp_work+5	; mant[7:0] -> sticky
	beq	__setup_work_31
	ldab	#1		; sticky
__setup_work_31:
	orab	__fp_work+4
	bra	__setup_work_43
;
__setup_work_40:		; 24 to 25
	cpx	#0
	beq	__setup_work_42
	orab	#1		; sticky
__setup_work_42:
	clr	__fp_work+3
__setup_work_43:
	ldx	#0
	stx	__fp_work+1
;
	anda	#7		; AccA: the shift count
	beq	__setup_work_60
__setup_work_46:
	lsr	__fp_work+3
	rorb
	bcc	__setup_work_47
	orab	#$20
__setup_work_47:
	deca
	bne	__setup_work_46
	bra	__setup_work_60
;
__setup_work_20:		; 8 to 15
	stab	__fp_work+2
	stx	__fp_work+3
	clr	__fp_work+1
;
	ldab	__fp_work+4
	anda	#7		; AccA: the shift count
	beq	__setup_work_60
__setup_work_51:
	lsr	__fp_work+2
	ror	__fp_work+3
	rorb
	bcc	__setup_work_52
	orab	#$20
__setup_work_52:
	deca
	bne	__setup_work_51
__setup_work_60:
	bitb	#$1f		; recover the sticky bit
	beq	__setup_work_61
	orab	#$20
__setup_work_61:
	andb	#$e0
	stab	__fp_work+4
	ldx	__fp_ix
	ldab	1,x
	ldaa	__lexp
	beq	__addf32_60
	orab	#$80		; set hidden bit
	bra	__addf32_61
__addf32_60:			; both subnormal
	inca
__addf32_61:
	stab	__fp_work+5	; mant(X)[23:16]
	tst	__signs_differ
	bmi	__addf32_65
;	mant(X) + __fp_work
	ldab	3,x
	addb	__fp_work+3
	stab	@long+3
	ldab	2,x
	adcb	__fp_work+2
	stab	@long+2
	ldab	__fp_work+5
	adcb	__fp_work+1
	stab	@long+1
	bcc	__addf32_71
;	mant >>= 1, exp++
        ror     long+1
        ror     long+2
        ror     long+3
        ldab	__fp_work+4	; sticky
	rorb
	bitb	#$3F
	beq	__addf32_62
	orab	#$20
__addf32_62:
	stab	__fp_work+4
	inca			; exp++
	cmpa	#$FF		; exp>254, Inf.
	jeq	__f32Infs
	bra	__addf32_71
;
__addf32_65:
;	mant(X) - __fp_work
	neg	__fp_work+4	; C = (guard != 0)
	ldab	3,x
	sbcb	__fp_work+3
	stab	@long+3
	ldab	2,x
	sbcb	__fp_work+2
	stab	@long+2
	ldab	__fp_work+5
	sbcb	__fp_work+1
	stab	@long+1
	bmi	__addf32_71	; hidden bit on?
__addf32_70:
;	mant <<= 1, exp--
	deca
	beq	__addf32_71	; subnormal, stop shift
	asl	__fp_work+4
	rol	long+3
	rol	long+2
	rol	long+1
	bpl	__addf32_70
;
__addf32_71:
;	round up = G & (LSB | R | S)
	ldab	@long+3
	lsrb			; LSB -> Carry
	ldab	__fp_work+4
	rorb			; b7:LSB, b6:G, b5:R, b4:S
	bitb	#$40		; b6:G==0?
	beq	__addf32_72
	andb	#$F0
	cmpb	#$40		; LSB:G:R:S == 0:1:0:0?
	beq	__addf32_72
;
	inc	long+3		; round up
	bne	__addf32_72
	inc	long+2
	bne	__addf32_72
	inc	long+1
	bne	__addf32_72
;
	inca
	cmpa	#$FF
	jeq	__f32Infs
;
__addf32_72:
;	exp == 1 && hidden bit == 0: subnormal
	cmpa	#1
	bne	__addf32_73
	tst	long+1		; hidden bit?
	bmi	__addf32_73
	clra
__addf32_73:
	asl	long+1		; discard hidden bit
	lsra
	ror	long+1
	ora	__sign
	staa	@long
	rts
;
;	Zero, Inf, NaN
;	__setup_zin:   2,x = TOS top
;	__setup_zin_x: 0,x = TOS top
;
;	__sign: TOS and @long has different sign? same:b7=0, differ:b7=1
;
;	AccB:
;		b7	xor @long/TOS's sign. same as __sign
;		b6	(not used)
;		b5	TOS   is Zero
;		b4	@long is Zero
;		b3	TOS   is Inf?
;		b2	@long is Inf?
;		b1	TOS   is NaN?
;		b0	@long is NaN?
;
__setup_zin:			; X is 2 based. falls into the _x entry
	inx
	inx
__setup_zin_x:			; X is 0 based
	ldaa	0,x
	tab
	eorb	@long
	andb	#$80
	stab	__sign
;
	anda	#$7F		; exp 2-253 is normal
	deca			; (exp>>1)-1 -> $00-$7D: normal
				;		$FF,$7E otherwise
	cmpa	#$7E
	bcc	__setup_zin_05
	ldaa	@long
	anda	#$7F
	deca
	cmpa	#$7E
	bcc	__setup_zin_05
	rts
;
__setup_zin_05:
	pshb
	jsr	__f32iszerox	; TOS == 0.0?
	pulb
	bne	__setup_zin_10
	orab	#$20		; b5: TOS is 0.0
	bra	__setup_zin_50
__setup_zin_10:
	pshb
	jsr	__f32isNaNorInfx ; TOS == Inf or NaN?
	pulb
	bne	__setup_zin_20
	orab	#$08		; b3: TOS is Inf
__setup_zin_20:
	bcc	__setup_zin_50
	orab	#$02		; b1: TOS is NaN
;
__setup_zin_50:
	pshb
	jsr	__f32iszero	; @long == 0.0 ?
	pulb
	bne	__setup_zin_60
	orab	#$10		; b4: @long is 0.0
	bra	__setup_zin_99
__setup_zin_60:
	pshb
	jsr	__f32isNaNorInf	; @long == Inf or NaN
	pulb
	bne	__setup_zin_70
	orab	#$04		; b2: @long is Inf
__setup_zin_70:
	bcc	__setup_zin_99
	orab	#$01		; b0: @long is NaN
__setup_zin_99:
	rts
;
;	@long fp to easier calculation form.
;	  __lexp: exponent (biased)
;		: 01 (when subnormal:$00), not set hidden bit
;		: other normal number, set hidden hit
;
__setup_long:			; @long's exp->AccA, set hidden bit of @long
	ldab	@long+1		; get TOS's exp to a
	ldaa	@long
	clr	long
	aslb
	rola
	sec			; set hidden bit of TOS
	bne	__setup_long_1	; subnormal number?
	inca
	clc			; if subnormal, hidden bit not set
__setup_long_1:
	rorb
	stab	@long+1
	staa	__lexp
	rts
;
__fp_settos:
	ldab	0,x
	stab	__fp_op
	ldab	1,x
	stab	__fp_op+1
	ldab	2,x
	stab	__fp_op+2
	ldab	3,x
	stab	__fp_op+3
	ldx	#__fp_op
	stx	__fp_ix
	rts
;
__pullret:
	tsx
	ldx	0,x
	ins
	ins
	ins
	ins
	ins
	ins
	jmp	0,x
;
;	@long = @long * TOS
;
__mulf32bx:
	clra
__mulf32dx:
	jsr	__adx
__mulf32x:
	stx	__fp_ix
	jsr	__setup_zin_x	; TOS & @long is zero/Inf/NaN?
	;
	bitb	#$3F		;
	beq	__mulf32tos4	; No, normal calculation
;
	bitb	#$03		; TOS or @long is NaN?
	jne	__f32NaN	; Yes: return NaN
	bitb	#$0C		; TOS or @long is Inf?
	beq	__mulf32_s10
	andb	#$30		; TOS or @long is zero?
	jeq	__f32Infs	; No, Inf * (not zero) returns Inf with __sign.
	jmp	__f32NaN	; Inf*0.0 returns NaN
;
__mulf32_s10:			; TOS and @long is not Inf,NaN
;	andb	#$30
	jmp	__f32zeros	; b5 or b4 is always 1. TOS or @long must be zero
__mulf32tos4_s:
	jsr	__fp_settos
	jsr	__adj_subnormal
	bra	__mulf32tos4_e
;
__mulf32tos4:
	ldx	__fp_ix
	ldaa	1,x
	ldab	0,x
	asla
	rolb			; get exp in b
	beq	__mulf32tos4_s
	clra
	subb	#127		; un bias
	sbca	#0
__mulf32tos4_e:
	stab	__exp2+1
	staa	__exp2
        ldab    1,x
	orab	#$80
	stab	__fp_work+3
        ldx     2,x
        stx     __fp_work+4
;
	ldx	#long
	jsr	__adj_subnormal
	addb	__exp2+1
	adca	__exp2
	stab	__exp2+1
	staa	__exp2
;
	subb	#<128		; sum of exp>127? (>=128)
	sbca	#>128
	jge	__f32Infs	; Overflow, returns Inf with __sign.
;
; Exponent sum(=150) appears to underflow,
; but mantissa multiplication carry can keep it subnormal.
;
	subb	#<-151-128	; sum of exp < -151? AccAB still holds exp-128
	sbca	#>-151-128
	jlt	__f32zeros	; Underflow, return zero with __sign.
;
;__mulf32tos03:
;                       	; setup working area 48bit
;	clr	__fp_work+2     ; use AccB
;	clr	__fp_work+1     ; use AccA
        clra                    ; __fp_work+1
        staa    __fp_work
;
        clrb                    ; __fp_work+2
	ldx	#__fp_work+5
;
__mulf32tos29:
        pshb
        ldab    #4
        stab    @tmp2           ; loop count. 4 * 2 = 8 bits
        pulb
;
        lsr     0,x             ; check LSbit
;
__mulf32tos30:
;
        bcc     __mulf32tos32
        addb    @long+3
        adca    @long+2
;       psha
        staa    @tmp2+1
        ldaa   __fp_work
        adca    @long+1
        staa    __fp_work
;       pula
        ldaa    @tmp2+1         ; 1cyc faster
;
__mulf32tos32:
        ror     __fp_work
	rora
	rorb
        ror     0,x
;
        bcc     __mulf32tos34
        addb    @long+3
        adca    @long+2
        staa    @tmp2+1
        ldaa   __fp_work
        adca    @long+1
        staa    __fp_work
        ldaa    @tmp2+1
;
__mulf32tos34:
        ror     __fp_work
	rora
	rorb
        ror     0,x
	dec     tmp2
	bne	__mulf32tos30
        dex
        cpx     #__fp_work+2
        bne     __mulf32tos29
;
        stab    __fp_work+2
        staa    __fp_work+1
;
        			; end of mant*mant multiply
;
;  Bits 28-47 required only for rounding. To reduce shift operations,
;  round lower 2 bytes (bits 32-47) to sticky bit beforehand.
;
        ldx     __fp_work+4
        beq     __mulf32tos50
        ldab    __fp_work+3
        orab    #$10            ; set sticky
        stab    __fp_work+3
__mulf32tos50:
	ldab	__fp_work		; carryover of the MSB bit?
	bpl	__mulf32tos70
        ldx     __exp2
        inx
        stx     __exp2
        cpx     #128
        bne     __mulf32tos705
	jmp	__f32Infs	; Overflow, returns Inf with __sign.
;
; Already rounded to 32-bit, so 4-byte shift is sufficient.
;
__mulf32tos70:
	asl	__fp_work+3
	rol	__fp_work+2
	rol	__fp_work+1
	rol     __fp_work
;
__mulf32tos705:			; Denormalize before rounding
	ldab	__exp2+1
	ldaa	__exp2
	subb	#<-126
	sbca	#>-126
	bge	__mulf32tos71
__mulf32tos706:
	lsr	__fp_work
	ror	__fp_work+1
	ror	__fp_work+2
	ror	__fp_work+3
	bcc	__mulf32tos707
	ldaa	__fp_work+3
	oraa	#$02		; sticky
	staa	__fp_work+3
__mulf32tos707:
	incb
	bne	__mulf32tos706
	ldab	#<-127
	stab	__exp2+1
;
; even number rounding
;   ULP G R S
;    0  0 - -   none
;    0  1 0 0   none    to the nearest even
;    0  1 0 1   +1 ULP
;    0  1 1 -   +1 ULP
;    1  0 - -   none
;    1  1 0 0   +1 ULP  to the nearest even
;    1  1 0 1   +1 ULP
;    1  1 1 -   +1 ULP
;
__mulf32tos71:
	ldab	__fp_work+3
	bpl	__mulf32tos72	; G=0, do nothing
	bitb	#$01
	beq	__mulf32tos721
	orab	#$02
__mulf32tos721:
	ldaa	__fp_work+2	; check LSB
	lsra
	rorb			; b7:ULP, b6:G, b5:R, b4-0:S
	andb	#$BF		; 1011 1111:ULP,R,S are all 0 ?
	beq	__mulf32tos72	;   Yes, do nothing
;
	inc	__fp_work+2	; round up
	bne	__mulf32tos72
	inc	__fp_work+1
	bne	__mulf32tos72
	inc	__fp_work+0
	bne	__mulf32tos72
;
	ldx	__exp2		; Rounding changed exponent
	inx
	stx	__exp2
	cpx	#128		; Recheck for overflow
	jeq	__f32Infs	; Overflow, returns Inf with __sign.
	ldaa	#$80
	staa	__fp_work+0
;
__mulf32tos72:
	ldab	__exp2+1
	cmpb	#<-127		; subnormal ?
	bne	__mulf32tos75
	tst	__fp_work	; round up carried into the hidden bit
	bpl	__mulf32tos74
	ldab	#<-126
	stab	__exp2+1
	bra	__mulf32tos75
__mulf32tos74:
	ldab	__fp_work+2
	orab	__fp_work+1
	orab	__fp_work
	jeq	__f32zeros
__mulf32tos75:
	ldab	__fp_work+2
	stab	@long+3
	ldab	__fp_work+1
	stab	@long+2
	ldab	__fp_work
	ldaa	__exp2+1
	adda	#127
	aslb
	lsra
	rorb
	stab	@long+1
	oraa	__sign
	staa	@long
	rts
;
;	@long = @long / TOS
;
__divf32bx:
	clra
__divf32dx:
	jsr	__adx
__divf32x:
	jsr	__fp_settos
	jsr	__setup_zin_x	; TOS & @long is zero/Inf/NaN?
;
	bitb	#$3F
	beq	__divf32tos01	; No, normal calculation
;
	bitb	#$03
	jne	__f32NaN	; TOS or @long is NaN, return NaN
;
	bitb	#$0C		; TOS or @long is Inf?
	beq	__divf32_s20
	bitb	#$08		; TOS is Inf?
	beq	__divf32_s10	; No: @long is Inf, TOS is finite
	bitb	#$04		; @long is Inf too?
	jne	__f32NaN	; Yes, Inf/Inf returns NaN
	jmp	__f32zeros	; num/Inf returns 0.0 with __sign
;
__divf32_s10:			; @long is Inf, TOS is finite. 0.0 included
	jmp	__f32Infs	; Inf/num returns Inf with __sign
;
__divf32_s20:
	bitb	#$20		; TOS == 0.0?
	jeq	__f32zeros	; No, 0.0/num returns 0.0 with __sign
	bitb	#$10		; @long == 0.0 too?
	jne	__f32NaN	; Yes, 0.0/0.0 returns NaN
	jmp	__f32Infs	; num/0.0 returns Inf with __sign
;
__divf32tos01:
;
	ldx	__fp_ix
	jsr	__adj_subnormal	; do normalize,AccAB = unbiased exp
	stab	__expdiff+1
	staa	__expdiff
	ldx	#long
	jsr	__adj_subnormal
	subb	__expdiff+1
	sbca	__expdiff
	stab	__expdiff+1	; expdiff = long's exp - TOS's exp
	staa	__expdiff
;
	subb	#<129
	sbca	#>129
	jge	__f32Infs	; overflow
;
	subb	#<-150-129	; expdiff < -150? AccAB still holds expdiff-129
	sbca	#>-150-129
	jlt	__f32zeros	; underflow (can't expressed even in subnormal)
;
	ldx	__fp_ix
;
;__divf32tos03:
	jsr	__fdiv32x32		; @long = @long / TOS, @tmp1+1:AB = rem
	orab	@tmp1+1                 ; Set sticky bit if any remainder.
	staa	@tmp1
	orab	@tmp1
	beq	____divf32_norem
	ldab	@long+3			; set sticky
	orab	#$10
	stab	@long+3
____divf32_norem:
	ldab	__expdiff+1
	ldaa	__expdiff
	tst	long
	bmi	__divf32tos04		; if MSB==1 needn't shift
;
;__divf32_0301:
	subb	#1			; exp--
	sbca	#0
	asl	long+3
	rol	long+2
	rol	long+1
	rol	long
	stab	__expdiff+1
	staa	__expdiff
;
__divf32tos04:
	subb	#<-126			; subnormal?
	sbca	#>-126
	jge	__divf32tos20		; no, it's normal number
;
__divf32tos05:
	lsr	long
	ror	long+1
	ror	long+2
	ror	long+3
	bcc	__divf32tos06
	ldaa	@long+3			; keep the bit shifted out as sticky
	oraa	#$01
	staa	@long+3
__divf32tos06:
	incb
	bne	__divf32tos05
;
;					; round up check (subnormal)
	bsr	__divf32_rup_check	; if C==1, need round up
	ldab	#<-127			; subnormal's exp
	ldaa	#>-127
	bcc	__divf32_done
;
	inc	long+2
	bne	__divf32_done
	inc	long+1
	bne	__divf32_done
	inc	long
	bpl	__divf32_done		; Still subnormal
;
	ldab	#<-126
	ldaa	#>-126
	stab	__expdiff+1
	staa	__expdiff
	bra	__divf32_done
;
__divf32tos20:				; round up check (normal)
	ldx	__expdiff
	cpx	#128
	jeq	__f32Infs
	ldab	__expdiff+1		; ldab and ldaa keep C
	ldaa	__expdiff
	tst	long+3			; if normal numbers, only G needed
	bpl	__divf32_done		; G==0, skip round up.
;
__divf32_rup:
	inc	long+2
	bne	__divf32_done
	inc	long+1
	bne	__divf32_done
	inc	long			; here, @long not all 11..11
;
__divf32_done:
	addb	#127
	tba
	ldab	@long+2
	stab	@long+3
	ldab	@long+1
	stab	@long+2
	ldab	@long
	aslb
	lsra
	rorb
	stab	@long+1
	oraa	__sign
	staa	@long
	rts
;
__divf32_rup_check:			; round up check, @tmp4 and @tmp4+1
	ldab	@long+3
	bpl	__divf32_rup_none	; G==0, no round up
	andb	#$7F
	bne	__divf32_rup_yes
	ldab	@long+2
	andb	#1
	beq	__divf32_rup_none
__divf32_rup_yes:
	sec
	rts
__divf32_rup_none:
	clc
	rts
;
;	float division body
;
;	entry:	1-3,x   = divisor mant 24bit
;		@long+1 = dividend mant 24bit
;	exit:	@long		  = quotient 26bit (24 + G + R)
;		@tmp1+1:AccA:AccB = remainder
;		@tmp3:@tmp4	  = copy of 1-3,x
;
;	loop 26 times, 8 + 8 + 8 + 2.
;	0,x sentinel:	$01 -> 8 times loop
;			$40 -> 2 times loop
;
;
__fdiv32x32:
        ldab 3,x
        stab @tmp4
        ldab 2,x
        stab @tmp3+1
        ldab 1,x
        stab @tmp3
;
	ldab @long+1	; tmp1+1:AccAB <- @long+1 24bit
	stab @tmp1+1
	ldaa @long+2
	ldab @long+3
;
        ldx #$0101
        stx @long
        ldx #$0140      ; $40 -> $80 -> end
        stx @long+2
        ldx #long
;
        bra  loop_begin
;
loop:
	aslb		; shift reminder
	rola
	rol  tmp1+1
        bcs loop_begin_1
        bmi loop_begin
        rol 0,x
        bcc loop
        bra nextbyte
loop_begin_1:		; rem >= 2^24 > divisor
	subb @tmp4	; dividend - divisor
	sbca @tmp3+1
	stab @tmp2
	ldab @tmp1+1
	sbcb @tmp3
	stab @tmp1+1
	ldab @tmp2
        sec
	bra  next
loop_begin:
	subb @tmp4	; dividend - divisor
	sbca @tmp3+1
	stab @tmp2
	ldab @tmp1+1
	sbcb @tmp3
	bcs  skip
	stab @tmp1+1	; subtracted.
	ldab @tmp2
;	inc  0,x	; set the lower bit of the quotient
        sec
	bra  next
skip:
	ldab @tmp2	; restore remainder
	addb @tmp4
	adca @tmp3+1
	clc
next:
	rol 0,x
	bcc loop
nextbyte:
	inx
	cpx #long+4
	bne loop
;
	stab @tmp2
	ldab @long+3    ; b7:G b6:R
	rorb
	rorb
	rorb
	andb #$C0
	stab @long+3
	ldab @tmp2
ret:
	rts
;
;	change subnormal mantissa into normal form.
;	unbiased exp is returned in AccAB.
;	bit 23 turn on (| 0x00800000)
;	parameter:
;	  (0,x) - (3,x): subnormal float
;
__adj_subnormal:
	ldaa	1,x
	ldab	0,x
	asla
	rolb		; get exp in b
	bne	__adj_subn_ret
	ldab	#<-126	; least minimum normal number
	ldaa	#>-126
__adj_subn_01:
	subb	#1
	sbca	#0
	asl	3,x
	rol	2,x
	rol	1,x
	bpl	__adj_subn_01
	rts
__adj_subn_ret:
	lsra
	ora	#$80
	staa	1,x
	clra
	subb	#127	; un bias
	sbca	#0
	rts

;
;
;
__load32x_addf:
	jsr	__load32x
__addf32tos:
	tsx
	inx
	inx
	jsr	__addf32x
	jmp	__pullret
;
__load32x_subf:
	jsr	__load32x
__subf32tos:
	tsx
	inx
	inx
	jsr	__subf32x
	jmp	__pullret
;
__load32x_mulf:
	jsr	__load32x
__mulf32tos:
	tsx
	inx
	inx
	jsr	__mulf32x
	jmp	__pullret
;
__load32x_divf:
	jsr	__load32x
__divf32tos:
	tsx
	inx
	inx
	jsr	__divf32x
	jmp	__pullret
;
__load32x_cmpf:
	jsr	__load32x
__cmpf32tos:
	tsx
	inx
	inx
	jsr	__cmpf32x
	jmp	__pullret
;
;	@long cmp (0-3,x)
;	return AccAB and carry
;
;	C=1:	NaN		AccAB:don't care
;	C=0:	@long<TOS	AccAB:-1
;		@long==TOS	AccAB:0
;		@long>TOS	AccAB:1
;
__cmpf32bx:
	clra
__cmpf32dx:
	jsr	__adx
__cmpf32x:
	ldaa	0,x
	anda	#$7F
	cmpa	#$7F
	beq	__cmpf32x_slow
	ldab	@long
	andb	#$7F
	cmpb	#$7F
	beq	__cmpf32x_slow
	aba
	bne	__cmpf32_x
__cmpf32x_slow:
	stx	__fp_ix		;  __f32isNaNorInf destroys IX.
	jsr	__f32isNaNorInf	; if @long is NaN, C=1
	bcs	__cmpf32x_ret
	ldx	__fp_ix
	jsr	__f32isNaNorInfx ; if (0-3,x) is NaN, C=1
	bcs	__cmpf32x_ret
;
        jsr     __f32iszero	; @long == 0.0 ?
	bne	__cmpf32_x	; branch if @long!=0.0
        jsr     __f32iszerox
	bne	__cmpf32_x
	clrb			; ±0.0==±0.0? return eq
	clra
__cmpf32x_ret:
	rts

;
;	cmpf32_x:  @long cmp (0-3,x)
;	cmpf32_x2: @long cmp (2-5,x)
;
;	@long == (0,x)	B:$00	C=0,Z=1,N=0
;	@long <  (0,x)	B:$FF	C=0,Z=0,N=1
;	@long >  (0,x)	B:$01	C=0,Z=0,N=0
;
__cmpf32_x2:			; compare @long and 2,x. destroys IX
	inx
	inx
				; handle NaN and ±0.0 before call cmpf32_x/x2
__cmpf32_x:			; compare @long and 0,x
	ldab	@long
	bpl	__cmpf32_x_p	; jump if @long >= 0
	ldab	0,x
	bpl	__cmpf32_x_lt	; @long<0 LT TOS>=0
;
	bsr	__cmpf32_x_s	; @long<0 && TOS<0
	bcs	__cmpf32_x_gt	; C=1
	beq	__cmpf32_x_eq	; Z=1
;
__cmpf32_x_lt:			; @long < TOS
	clrb			; C=0
	decb			; Z=0, N=1
	tba
	rts
;
__cmpf32_x_p:			; if @long >= 0
	ldab	0,x
	bmi	__cmpf32_x_gt	; @long>=0 && TOS<0
	bsr	__cmpf32_x_s
	bcs	__cmpf32_x_lt
	beq	__cmpf32_x_eq
__cmpf32_x_gt:			; @long > TOS
	clra			; C=0
	ldab	#1		; Z=0, N=0
	rts
__cmpf32_x_eq:			; @long == TOS
	clrb
	clra			; Z=1,C=0, N=0
	rts
;
__cmpf32_x_s:
	ldab	@long
	cmpb	0,x
	bne	__cmpf32_x_sret
	ldab	@long+1
	cmpb	1,x
	bne	__cmpf32_x_sret
	ldab	@long+2
	cmpb	2,x
	bne	__cmpf32_x_sret
	ldab	@long+3
	cmpb	3,x
__cmpf32_x_sret:
	rts			; when @long>0 && TOS>0
				; @long == TOS : C=0, Z=1
				; @long <  TOS : C=1, Z=0
				; @long >  TOS : C=0, Z=0
