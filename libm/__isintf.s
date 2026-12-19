;
;	int __isintf(float x)
;	@long -> AccA:B (0 or 1)
;
	.export	___isintf
	.code
___isintf:
	ldab	@long
	ldaa	@long+1
	asla
	rolb			; B = exp
	cmpb	#255
	beq	__isintf_no	; NaN, Inf
	subb	#127
	bcs	__isintf_1	; |x| < 1
	cmpb	#7
	bhi	__isintf_2	; |x| >= 256
;
	ldx	@long+2
	bne	__isintf_no
	sec
	rora
	subb	#7
	beq	__isintf_yes
__isintf_loop:
	lsra
	bcs	__isintf_no
	incb
	bne	__isintf_loop
__isintf_yes:
	clra
	ldab	#1
	rts
;
__isintf_2:
	cmpb	#23
	bcc	__isintf_yes
	jsr	__fracmask
	jsr	__bit_fmask
	beq	__isintf_yes
__isintf_no:
	clra
	clrb
	rts
;
__isintf_1:
	jsr	__f32iszero
	beq	__isintf_yes
	bra	__isintf_no
