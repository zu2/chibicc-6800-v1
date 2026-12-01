;
;	long basic library or32 and store
;
	.export __or32bx_store32x
	.export __or32dx_store32x
	.export __or32x_store32x

	.code
;
;	__or32x_store32x	@long |= (0-3,x), (0-3,x) = @long
;
__or32bx_store32x:
	clra
__or32dx_store32x:
	jsr __adx
__or32x_store32x:
	ldab 3,x
	orab @long+3
	stab @long+3
	stab 3,x
	ldab 2,x
	orab @long+2
	stab @long+2
	stab 2,x
	ldab 1,x
	orab @long+1
	stab @long+1
	stab 1,x
	ldab 0,x
	orab @long
	stab @long
	stab 0,x
	rts
