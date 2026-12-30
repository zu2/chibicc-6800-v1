;
	.export __div16x8
	.export __mod16x8
	.code
;
;	AccAB = TOS % AccB
;
__mod16x8:
	bsr divide
	tab
	clra
	rts
;
;	AccAB = TOS / AccB
;
__div16x8:
	bsr divide
	ldaa @tmp2
	rts
;
;	@tmp2:AccB = TOS / AccB
;	AccA = TOS % AccB
;
divide:
	tsx
	ldx 4,x
	stx @tmp2
	stab @tmp1+1

	ldaa @tmp2
	clrb
	cmpa @tmp1+1
	bcs next_byte

	tab
	clra
	ldx #8
loop1:
	aslb
	rola
	cmpa @tmp1+1
	bcs next1
	suba @tmp1+1
	incb
next1:
	dex
	bne loop1
;
next_byte:
	stab @tmp2
	ldab @tmp2+1
	ldx #8
loop2:
	aslb
	rola
	bcs sub2	; remainder >= 256
	cmpa @tmp1+1
	bcs next2
sub2:
	suba @tmp1+1
	incb
next2:
	dex
	bne loop2
	rts
