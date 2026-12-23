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
	.export	_nextafterf
	.code
;
;	@long = nextafterf(@long,TOS)
;
_nextafterf:
	tsx
	jsr	__setup_zin
	tsx
	bitb	#$01			; @long is NaN?
	bne	ret_long		; yes, return @long
	bitb	#$02			; TOS is NaN?
	beq	_nextafterf_01		; no, skip
ret_tos:
	ldx	4,x
	stx	@long+2
	tsx
	ldx	2,x
	stx	@long
ret_long:
	rts
_nextafterf_01:
	pshb				; save zin
	andb	#$30
	cmpb	#$30
	bne	_nextafterf_02		; @long == 0.0 && TOS == 0.0 ?
	ins				; yes, return TOS
	bra	ret_tos
_nextafterf_02:
	jsr	__cmpf32_x2		; @long == TOS ?
	pula				; AccA = zin
	tsx
	beq	ret_tos			; yes, return TOS (AccB=$00)
;					; @long > TOS: B=$01, @long < TOS: B=$FF
;
	bita	#$10			; @long == 0 ?
;
	beq	_nextafterf_10
;					; if @long==0
	asl	2,x			;   @long=copysign(FLT_TRUE_MIN,TOS)
	ldx	#1
	stx	@long+2
	ldx	#0
	stx	@long
	ror	long
;
	rts
;
_nextafterf_10:
;
	ldx	@long+2
	eorb	@long
	andb	#$80
	beq	_nextafterf_20
;	0 < @long < TOS  ||  TOS < @long < 0
;	bits(@long)++
	inx
	stx	@long+2
	bne	_nextafterf_19
	ldx	@long
	inx
	stx	@long
_nextafterf_19:
	rts
;
_nextafterf_20:
;	bits(@long)--
	dex
	stx	@long+2
	inx
	bne	_nextafterf_29
	ldx	@long
	dex
	stx	@long
_nextafterf_29:
	rts
