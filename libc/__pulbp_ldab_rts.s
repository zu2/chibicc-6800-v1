	.export __pulbp_ldab_rts
	.code

__pulbp_ldab_rts:
	pulb
	stab @bp
	pulb
	stab @bp+1
	ldab @tmp2
	rts
