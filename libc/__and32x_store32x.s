;
;	long basic library and32 and store
;
	.export __and32bx_store32x
	.export __and32dx_store32x
	.export __and32x_store32x

	.code
;
;	__and32x_store32x	@long &= (0-3,x), (0-3,x) = @long
;
__and32bx_store32x:
	clra
__and32dx_store32x:
	jsr __adx
__and32x_store32x:
	ldab 3,x
	andb @long+3
	stab @long+3
	stab 3,x
	ldab 2,x
	andb @long+2
	stab @long+2
	stab 2,x
	ldab 1,x
	andb @long+1
	stab @long+1
	stab 1,x
	ldab 0,x
	andb @long
	stab @long
	stab 0,x
	rts
