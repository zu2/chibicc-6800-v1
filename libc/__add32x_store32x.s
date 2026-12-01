;
;	long basic library add32 and store
;
	.export __add32bx_store32x
	.export __add32dx_store32x
	.export __add32x_store32x

	.code
;
;	__add32x_store32x	@long += (0-3,x), (0-3,x) = @long
;
__add32bx_store32x:
	clra
__add32dx_store32x:
	jsr __adx
__add32x_store32x:
	ldab 3,x
	addb @long+3
	stab @long+3
	stab 3,x
	ldab 2,x
	adcb @long+2
	stab @long+2
	stab 2,x
	ldab 1,x
	adcb @long+1
	stab @long+1
	stab 1,x
	ldab 0,x
	adcb @long
	stab @long
	stab 0,x
	rts
