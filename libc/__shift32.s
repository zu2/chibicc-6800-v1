;
;	@long <<= AccB
;	@long >>= AccB
;	X unchanged
;
	.export __shl32
	.export __shr32u
	.export __shr32s
	.code
;
__shl32:
	ldaa @long+3
	subb #16
	bcc shl_ge_16
	addb #8
	bcs shl_8_15
	addb #8
	beq shl_rts
shl_1_7_loop:
	asla
	rol long+2
	rol long+1
	rol long
	decb
	bne shl_1_7_loop
	staa @long+3
shl_rts:
	rts
;
shl_8_15:
	beq shl_8_15_store
shl_8_15_loop:
	asla
	rol long+2
	rol long+1
	decb
	bne shl_8_15_loop
shl_8_15_store:
	ldab @long+1
	stab @long
	ldab @long+2
	stab @long+1
	staa @long+2
	clr long+3
	rts
;
shl_ge_16:
	subb #8
	bcc shl_ge_24
	addb #8
	beq shl_16_23_store
shl_16_23_loop:
	asla
	rol long+2
	decb
	bne shl_16_23_loop
shl_16_23_store:
	staa @long+1
	ldaa @long+2
	staa @long
	stab @long+2
	stab @long+3
	rts
;
shl_ge_24:
	beq shl_24_31_store
	cmpb #8
	bcc clear_long
shl_24_31_loop:
	asla
	decb
	bne shl_24_31_loop
shl_24_31_store:
	staa @long
	stab @long+1
	stab @long+2
	stab @long+3
	rts
;
clear_long:
	clra
	staa @long+3
	bra fill_high_24
;
__shr32u:
	ldaa @long
shru_count:
	cmpb #16
	bcc shru_ge_16
	bitb #7		; Shift B & 7 bits first.
	beq shru_0_15_store
shru_0_15_loop:
	lsra
	ror long+1
	ror long+2
	ror long+3
	decb
	bitb #7
	bne shru_0_15_loop
shru_0_15_store:
	tstb
	beq store_msb
	ldab @long+2
	stab @long+3
	ldab @long+1
	stab @long+2
	staa @long+1
	clra
	staa @long
	rts
;
shru_ge_16:
	cmpb #32
	bcc clear_long
	subb #24
	bcc shru_ge_24
	addb #8
	beq shru_16_23_store
shru_16_23_loop:
	lsra
	ror long+1
	decb
	bne shru_16_23_loop
shru_16_23_store:
	ldab @long+1
	stab @long+3
	staa @long+2
	clra
	bra fill_high_16
shru_ge_24:
	beq shru_24_31_store
shru_24_31_loop:
	lsra
	decb
	bne shru_24_31_loop
shru_24_31_store:
	staa @long+3
	clra
; A = $00 or $ff
fill_high_24:
	staa @long+2
fill_high_16:
	staa @long+1
store_msb:
	staa @long
	rts
;
__shr32s:
	ldaa @long
	bpl shru_count
	cmpb #16
	bcc shrs_ge_16
	bitb #7		; Shift B & 7 bits first.
	beq shrs_0_15_store
shrs_0_15_loop:
	asra
	ror long+1
	ror long+2
	ror long+3
	decb
	bitb #7
	bne shrs_0_15_loop
shrs_0_15_store:
	tstb
	beq store_msb
	ldab @long+2
	stab @long+3
	ldab @long+1
	stab @long+2
	staa @long+1
	ldaa #$ff
	staa @long
	rts
;
shrs_ge_16:
	cmpb #32
	bcc shrs_fill_long
	subb #24
	bcc shrs_ge_24
	addb #8
	beq shrs_16_23_store
shrs_16_23_loop:
	asra
	ror long+1
	decb
	bne shrs_16_23_loop
shrs_16_23_store:
	ldab @long+1
	stab @long+3
	staa @long+2
	ldaa #$ff
	bra fill_high_16
shrs_ge_24:
	beq shrs_24_31_store
shrs_24_31_loop:
	asra
	decb
	bne shrs_24_31_loop
shrs_24_31_store:
	staa @long+3
	ldaa #$ff
	bra fill_high_24
;
shrs_fill_long:
	ldaa #$ff
	staa @long+3
	bra fill_high_24
