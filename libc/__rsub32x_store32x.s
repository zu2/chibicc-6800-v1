;
;	long basic library rsub32 and store
;
	.export __rsub32bx_store32x
	.export __rsub32dx_store32x
	.export __rsub32x_store32x

	.code
;
;	__rsub32x_store32x	@long = (0-3,x) - @long, (0-3,x) = @long
;
__rsub32bx_store32x:
	clra
__rsub32dx_store32x:
	jsr __adx
__rsub32x_store32x:
	ldab 3,x
	subb @long+3
	stab @long+3
	stab 3,x
	ldab 2,x
	sbcb @long+2
	stab @long+2
	stab 2,x
	ldab 1,x
	sbcb @long+1
	stab @long+1
	stab 1,x
	ldab 0,x
	sbcb @long
	stab @long
	stab 0,x
	rts
