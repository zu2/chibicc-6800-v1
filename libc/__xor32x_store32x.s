;
;	long basic library xor32 and store
;
	.export __xor32bx_store32x
	.export __xor32dx_store32x
	.export __xor32x_store32x

	.code
;
;	__xor32x_store32x	@long ^= (0-3,x), (0-3,x) = @long
;
__xor32bx_store32x:
	clra
__xor32dx_store32x:
	jsr __adx
__xor32x_store32x:
	ldab 3,x
	eorb @long+3
	stab @long+3
	stab 3,x
	ldab 2,x
	eorb @long+2
	stab @long+2
	stab 2,x
	ldab 1,x
	eorb @long+1
	stab @long+1
	stab 1,x
	ldab 0,x
	eorb @long
	stab @long
	stab 0,x
	rts
