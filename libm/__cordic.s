;
;	MC6800 floating point arithmetic library for chibicc
;
;	Released under MIT license
;
;	Circular / hyperbolic CORDIC
;	13 steps + residual (vectoring, circular rotation)
;	15 steps + residual (hyperbolic rotation)
;	Q30: 1.0 = 0x40000000
;	Non-reentrant, no additional zero page
;
;	entry/exit: @long
;	 sin, cos, tan, -cot: reduced angle -> binary32
;	 atan: positive ratio -> binary32
;	 log: m-1 -> log(m), binary32
;	 exp: signed Q30 -> unsigned Q30
;
	.export	___cordic_sin
	.export	___cordic_cos

	.export	___cordic_tan_core
	.export	___cordic_cot_core
	.export	___cordic_atan_core
	.export	___cordic_asin_fixed
	.export	___cordic_half_fixed
	.export	___cordic_log_core
	.export	___cordic_log2_core
	.export	___cordic_exp_q30
	.bss
cx:	.ds	4
cy:	.ds	4
cz:	.ds	4
coldx:	.ds	4
cptr:	.ds	2
ck:	.ds	1
ci:	.ds	1
ccos:	.ds	1
csign:	.ds	1
cres:	.ds	2
cneg:	.ds	1

chyper:	.ds	1
cmode:	.ds	1
cdir:	.ds	1
cstage:	.ds	1
crepeat:	.ds	1
count:	.ds	1
pairx:	.ds	4
cpair:	.ds	1
qexp:	.ds	1
	.code
___cordic_cot_core:
	ldaa	#3
	bra	t_init
___cordic_tan_core:
	ldaa	#2
t_init:
	staa	cpair
	clr	ccos
	bra	init

___cordic_sin:
	clr	cpair
	clra
	staa	ccos
	ldaa	@long
	anda	#$7f
	cmpa	#$3a
	bcs	sin_small
	bne	init
	ldab	@long+1
	cmpb	#$12
	bcc	init
sin_small:
	rts

___cordic_cos:
	clr	cpair
	ldaa	#1
	staa	ccos
	ldaa	@long
	anda	#$7f
	cmpa	#$39
	bcs	cos_small
	bne	init
	tst	@long+1
	bmi	init
cos_small:
	ldx	#$3f80
	stx	@long
	ldx	#0
	stx	@long+2
	rts

init:
	jsr	unpack_exp

	; z = (significand << 6)
	ldaa	@long+1
	oraa	#$80
	staa	cz
	ldx	@long+2
	stx	cz+1
	clr	cz+3
	ldaa	#2
init_z:
	lsr	cz
	ror	cz+1
	ror	cz+2
	ror	cz+3
	deca
	bne	init_z

	ldx	#0
	stx	cx
	stx	cx+2

	; y = gain[k]
	ldab	ck
	aslb
	aslb
	ldaa	#<gain
	aba
	staa	cptr+1
	ldaa	#>gain
	adca	#0
	staa	cptr
	ldx	cptr
	ldaa	0,x
	ldab	1,x
	staa	cy
	stab	cy+1
	ldaa	2,x
	ldab	3,x
	staa	cy+2
	stab	cy+3

	clr	chyper
	ldaa	#2
	staa	cmode
	ldaa	ck
	staa	cstage
	ldaa	#13
	staa	count
	jmp	v_init

residual:
	tst	cpair
	beq	res_one
	ldx	cx
	stx	coldx
	ldx	cx+2
	stx	coldx+2
res_one:
	ldx	#cz
	ldaa	0,x
	staa	cneg
	jsr	round15
	tst	cneg
	bpl	res_check
	coma
	negb
	bne	res_check
	inca
res_check:
	; |round(z / 32768)| == 65536: saturate
	tsta
	bne	res_mag
	tstb
	bne	res_mag
	ldaa	cneg
	inca
	cmpa	#2
	bcs	res_zero
	ldaa	#$ff
	tab
	bra	res_mag
res_zero:
	clra
res_mag:
	staa	cres
	stab	cres+1

	; other coordinate -> Q15
	ldx	#cy
	tst	ccos
	beq	coeff
	ldx	#cx
coeff:
	jsr	round15
coeff_done:
	staa	@long+2
	stab	@long+3

	ldab	cres+1
	pshb
	ldaa	cres
	psha
	ldaa	@long+2
	ldab	@long+3
	jsr	__mul16x16u_32
	ins
	ins

	; round |product|, then add/subtract
	tst	ccos
	bne	cos_correct
	ldaa	#13
	jsr	round32
	ldx	#cx
	tst	cneg
	jsr	subneg32
	tst	cpair
	beq	sin_pack
	; save corrected x; restore raw x
	ldx	cx
	stx	pairx
	ldx	cx+2
	stx	pairx+2
	ldx	coldx
	stx	cx
	ldx	coldx+2
	stx	cx+2
	inc	ccos
	jmp	res_one
sin_pack:
	ldab	#128
	subb	ck
	bra	normalize

cos_correct:
	ldaa	ck
	asla
	adda	#13
	jsr	round32
	ldx	#cy
	tst	cneg
	jsr	addneg32
	tst	cpair
	beq	cos_pack
	jmp	tangent_div
cos_pack:
	ldab	#128
	clr	csign

normalize:
	; positive Q30 -> bit 31
	tst	0,x
	bmi	pack_round
normalize_shift:
	decb
	asl	3,x
	rol	2,x
	rol	1,x
	rol	0,x
	bpl	normalize_shift
pack_round:
	ldaa	3,x
	cmpa	#$80
	bcs	pack
	bne	pack_inc
	ldaa	2,x
	bita	#1
	beq	pack
pack_inc:
	inc	2,x
	bne	pack
	inc	1,x
	bne	pack
	inc	0,x
	bne	pack
	ldaa	#$80
	staa	0,x
	incb
pack:
	ldaa	0,x
	anda	#$7f
	lsrb
	bcc	pack_low
	oraa	#$80
pack_low:
	staa	@long+1
	orab	csign
	stab	@long
	ldx	1,x
	stx	@long+2
	rts

unpack_exp:
	ldab	@long
	tba
	anda	#$80
	staa	csign
	ldaa	@long+1
	asla
	rolb
	ldaa	#126
	sba
	staa	ck
	rts

; (X) += @long or (X) -= @long
; N selects the operation; @long is preserved
addneg32:
	bpl	sub32
add32:
	ldab	3,x
	addb	@long+3
	stab	3,x
	ldab	2,x
	adcb	@long+2
	stab	2,x
	ldab	1,x
	adcb	@long+1
	stab	1,x
	ldab	0,x
	adcb	@long
	stab	0,x
	rts
subneg32:
	bpl	add32
sub32:
	ldab	3,x
	subb	@long+3
	stab	3,x
	ldab	2,x
	sbcb	@long+2
	stab	2,x
	ldab	1,x
	sbcb	@long+1
	stab	1,x
	ldab	0,x
	sbcb	@long
	stab	0,x
	rts

; floor(@long / 2^A)
; B: last discarded byte
floor_near:
	cmpa	#5
	bcs	fn_right
fn_bytes:
	ldab	@long+3
	ldx	@long+1
	stx	@long+2
	ldx	@long
	stx	@long+1
	clr	@long
	tst	@long+1
	bpl	fn_byte_done
	dec	@long
fn_byte_done:
	suba	#8
	bmi	fn_left
	cmpa	#5
	bcc	fn_bytes
fn_right:
	tsta
	beq	fn_done
	ldab	@long+3
fn_rloop:
	asr	@long
	ror	@long+1
	ror	@long+2
	rorb
	deca
	bne	fn_rloop
	stab	@long+3
fn_done:
	rts
fn_left:
	aslb
	rol	@long+3
	rol	@long+2
	rol	@long+1
	rol	@long
	inca
	bne	fn_left
	rts

; @long >>= A (arithmetic)
; B != 0: discarded bits != 0
shift32:
	clrb
	tsta
	beq	shift_done
shift_bytes:
	cmpa	#8
	bcs	shift_bits
	orab	@long+3
	ldx	@long+1
	stx	@long+2
	ldx	@long
	stx	@long+1
	clr	@long
	tst	@long+1
	bpl	shift_byte_done
	dec	@long
shift_byte_done:
	suba	#8
	bne	shift_bytes
	rts
shift_bits:
	asr	@long
	ror	@long+1
	ror	@long+2
	ror	@long+3
	bcc	shift_next
	orab	#1
shift_next:
	deca
	bne	shift_bits
shift_done:
	rts

; @long >>= A, nearest-even
round32:
	tsta
	beq	round_done
	cmpa	#31
	bcc	round_zero
	deca
	jsr	shift32
	asr	@long
	ror	@long+1
	ror	@long+2
	ror	@long+3
	bcc	round_done
	tstb
	bne	inc32
	ldab	@long+3
	bitb	#1
	beq	round_done
inc32:
	inc	@long+3
	bne	round_done
	inc	@long+2
	bne	round_done
	inc	@long+1
	bne	round_done
	inc	@long
round_done:
	rts
round_zero:
	ldx	#0
	stx	@long
	stx	@long+2
	rts

; (X) / 32768, nearest-even, low 16 bits
round15:
	ldaa	2,x
	asla
	staa	@long
	ldaa	0,x
	ldab	1,x
	rolb
	rola
	tst	@long
	bpl	round15_done
	psha
	ldaa	@long
	cmpa	#$80
	bne	round15_up
	tst	3,x
	bne	round15_up
	bitb	#1
	beq	round15_plain
round15_up:
	pula
	incb
	bne	round15_done
	inca
	bra	round15_done
round15_plain:
	pula
round15_done:
	rts

; angle[i] = round(atan(2^-i) * 2^(30+i)), i = 0..14
; i >= 15: 0x40000000
angle:
	.word	$3243,$f6a9,$3b58,$ce0b,$3eb6,$ebf2,$3fab,$7535
	.word	$3fea,$b76e,$3ffa,$ab77,$3ffe,$aab7,$3fff,$aaab
	.word	$3fff,$eaab,$3fff,$faab,$3fff,$feab,$3fff,$ffab
	.word	$3fff,$ffeb,$3fff,$fffb,$3fff,$ffff
angle_last:
	.word	$4000,$0000
; gain[k] = round(2^30 / product(sqrt(1+2^(-2*i))))
; i = k..k+12; Q30 bias -10, -3, -1 for k = 0, 1, 2
gain:
	.word	$26dd,$3b67
	.word	$36f6,$56c5
	.word	$3d73,$1dff
	.word	$3f57,$43b2
	.word	$3fd5,$7486
	.word	$3ff5,$574a
	.word	$3ffd,$5575
	.word	$3fff,$5557
	.word	$3fff,$d555
	.word	$3fff,$f555
	.word	$3fff,$fd55
	.word	$3fff,$ff55
	.word	$3fff,$ffd5

; sqrt of Q30 r in [0.25, 1), result Q29, nearest
sqrt_q29:
	ldaa	@long
	suba	#$10
	staa	@long
	ldx	#$2000
	stx	cx
	ldx	#0
	stx	cx+2
	ldx	#$0800
	stx	cy
	ldx	#cx
sq_hi:
	asl	@long+3
	rol	@long+2
	rol	@long+1
	rol	@long
	; rem - (s + bit), low 16 bits of trial are zero
	ldab	@long+1
	subb	1,x
	ldaa	@long
	sbca	0,x
	bcs	sq_hi_next
	subb	5,x
	sbca	4,x
	bcs	sq_hi_next
	stab	@long+1
	staa	@long
	; s += 2*bit
	ldab	5,x
	ldaa	4,x
	aslb
	rola
	addb	1,x
	adca	0,x
	stab	1,x
	staa	0,x
sq_hi_next:
	lsr	4,x
	ror	5,x
	bcc	sq_hi
	ldaa	#$80
	staa	5,x
	clr	6,x
sq_lo:
	asl	@long+3
	rol	@long+2
	rol	@long+1
	rol	@long
;
	ldab	6,x
	orab	3,x
	stab	9,x
	ldab	5,x
	orab	2,x
	stab	8,x
;
	ldab	@long+3
	subb	9,x
	stab	11,x
	ldaa	@long+2
	sbca	8,x
	staa	10,x
	ldab	@long+1
	sbcb	1,x
	ldaa	@long
	sbca	0,x
	bcs	sq_lo_next
	stab	@long+1
	staa	@long
	ldaa	10,x
	staa	@long+2
	ldaa	11,x
	staa	@long+3
;
	ldab	9,x
	addb	6,x
	stab	3,x
	ldab	8,x
	adcb	5,x
	stab	2,x
	bcc	sq_lo_next
	inc	1,x
sq_lo_next:
	lsr	5,x
	ror	6,x
	bcc	sq_lo
;
	; s / 2; round if remainder > root
	lsr	0,x
	ror	1,x
	ror	2,x
	ror	3,x
	ldab	3,x
	subb	@long+3
	ldab	2,x
	sbcb	@long+2
	ldab	1,x
	sbcb	@long+1
	ldab	0,x
	sbcb	@long
	bcc	sq_out
	inc	3,x
	bne	sq_out
	inc	2,x
	bne	sq_out
	inc	1,x
	bne	sq_out
	inc	0,x
sq_out:
	ldx	0,x
	stx	@long
	ldx	cx+2
	stx	@long+2
	rts

; Convert binary32 significand to scaled Q29 (positive).
fixed_mant:
	ldaa	@long+1
	oraa	#$80
	staa	@long
	ldx	@long+2
	stx	@long+1
	clr	@long+3
	ldab	#3
fixed_mant_shift:
	lsr	@long
	ror	@long+1
	ror	@long+2
	ror	@long+3
	decb
	bne	fixed_mant_shift
	rts

; asin(t): x = |t| scaled by 2^ck, y = sqrt(1-t*t).
___cordic_asin_fixed:
	jsr	unpack_exp
	jsr	fixed_mant
	ldx	@long
	stx	pairx
	ldx	@long+2
	stx	pairx+2
	asl	@long+3
	rol	@long+2
	rol	@long+1
	rol	@long
	ldaa	ck
	jsr	shift32
	jsr	square_q30
	jsr	__neg32
	ldaa	@long
	adda	#$40
	staa	@long
	jsr	sqrt_q29
	ldx	@long
	stx	cy
	ldx	@long+2
	stx	cy+2
	ldx	pairx
	stx	cx
	ldx	pairx+2
	stx	cx+2
	jmp	fixed_v_start

; asin(sqrt((1-a)/2)), 0.5 < a < 1.
___cordic_half_fixed:
	jsr	fixed_mant
	jsr	__neg32
	ldaa	@long
	adda	#$20
	staa	@long
	ldx	@long
	stx	pairx
	ldx	@long+2
	stx	pairx+2
	jsr	__neg32
	ldaa	@long
	adda	#$40
	staa	@long
	jsr	sqrt_q29
	ldx	@long
	stx	coldx
	ldx	@long+2
	stx	coldx+2
	ldx	pairx
	stx	@long
	ldx	pairx+2
	stx	@long+2
	clr	ck
half_normalize:
	ldaa	@long
	cmpa	#$10
	bcc	half_root
	asl	@long+3
	rol	@long+2
	rol	@long+1
	rol	@long
	asl	@long+3
	rol	@long+2
	rol	@long+1
	rol	@long
	inc	ck
	bra	half_normalize
half_root:
	jsr	sqrt_q29
	ldx	@long
	stx	cx
	ldx	@long+2
	stx	cx+2
	ldx	coldx
	stx	cy
	ldx	coldx+2
	stx	cy+2
	clr	csign
fixed_v_start:
	ldx	#0
	stx	cz
	stx	cz+2
	clr	chyper
	jmp	v_start

; Q30 square in @long, nearest (ties upwards).
; x = hi*65536 + lo
; p = hi*lo, q = lo*lo
; result = 4*hi*hi + (p>>13) + ((p&8191)+(q>>17)+4096)>>13
square_q30:
	ldx	@long
	stx	cx
	ldx	@long+2
	stx	cx+2
	ldaa	cx
	ldab	cx+1
	pshb
	psha
	ldaa	cx+2
	ldab	cx+3
	jsr	__mul16x16u_32
	ins
	ins
	ldx	@long
	stx	cy
	ldx	@long+2
	stx	cy+2
	ldaa	cx+2
	ldab	cx+3
	pshb
	psha
	jsr	__mul16x16u_32
	ins
	ins
	; AB = (q>>17) + (p&8191) + 4096
	ldaa	@long
	ldab	@long+1
	lsra
	rorb
	addb	cy+3
	stab	cz+3
	adca	#0
	staa	cz+2
	ldaa	cy+2
	anda	#$1f
	adda	cz+2
	adda	#$10
	lsra
	lsra
	lsra
	lsra
	lsra
	staa	cz+3
	; p >> 13 (up to 65535)
	ldaa	cy
	ldab	cy+1
	asl	cy+2
	rolb
	rola
	asl	cy+2
	rolb
	rola
	asl	cy+2
	rolb
	rola
	addb	cz+3
	adca	#0
	stab	cz+3
	staa	cz+2
	ldaa	#0
	adca	#0
	staa	cz+1
	clr	cz
	ldaa	cx
	ldab	cx+1
	pshb
	psha
	jsr	__mul16x16u_32
	ins
	ins
	asl	@long+3
	rol	@long+2
	rol	@long+1
	rol	@long
	asl	@long+3
	rol	@long+2
	rol	@long+1
	rol	@long
	ldx	#cz
	jsr	add32
	ldx	cz
	stx	@long
	ldx	cz+2
	stx	@long+2
	rts

; Vectoring: x = transverse, y = longitudinal
; z = 0, x scaled by 2^ck
; Hyperbolic rotation: ck = 0, stage = 1
; ci = cstage - ck
___cordic_atan_core:
	clr	chyper
	bra	v_setup
___cordic_log2_core:
	ldaa	#2
	bra	v_hyper_setup
___cordic_log_core:
	ldaa	#1
v_hyper_setup:
	staa	chyper
v_setup:
	jsr	unpack_exp
	; x = mant << 5, ratio scaled by 2^ck
	ldaa	@long+1
	oraa	#$80
	staa	cx
	ldx	@long+2
	stx	cx+1
	clr	cx+3
	ldab	#3
v_setup_shift:
	lsr	cx
	ror	cx+1
	ror	cx+2
	ror	cx+3
	decb
	bne	v_setup_shift
	ldx	#0
	stx	cy+2
	stx	cz
	stx	cz+2
	ldx	#$2000
	tst	chyper
	beq	v_setup_y
	ldx	#$4000
	stx	cy
	ldx	cx
	stx	@long
	ldx	cx+2
	stx	@long+2
	ldaa	ck
	jsr	floor_near
	ldx	#cy
	tst	csign
	jsr	subneg32
	bra	v_start
v_setup_y:
	stx	cy
v_start:
	clr	cmode
	ldaa	ck
	staa	cstage
	ldaa	#13
	staa	count
	bra	v_init
___cordic_exp_q30:
	; @long = exp(@long), Q30
	ldx	@long
	bne	exp_angle_pos
	ldx	@long+2
	bne	exp_angle_pos
	ldx	#$4000
	stx	@long
	rts
exp_angle_pos:
	ldx	@long
	stx	cz
	ldx	@long+2
	stx	cz+2
	ldx	#0
	stx	cx
	stx	cx+2
	clr	ck
	; 2^30 / product(sqrt(1-2^(-2*i)))
	; i = 1..13, repeat 4 and 13
	ldx	#$4d47
	stx	cy
	ldx	#$a1c5
	stx	cy+2
	ldaa	#1
	staa	cmode
	staa	chyper
	staa	cstage
	ldaa	#15
	staa	count
v_init:
	clr	crepeat
	ldaa	cstage
	suba	ck
	staa	ci
	; normalized angle lookup
	ldab	cstage
	cmpb	#15
	bcs	v_angle_index
	ldab	#15
v_angle_index:
	aslb
	aslb
	ldaa	#<angle
	tst	chyper
	beq	v_angle_circle
	ldaa	#<hangle
	aba
	staa	cptr+1
	ldaa	#>hangle
	bra	v_angle_ptr
v_angle_circle:
	aba
	staa	cptr+1
	ldaa	#>angle
v_angle_ptr:
	adca	#0
	staa	cptr
v_loop:
	; vectoring: x -> 0; rotation: z -> 0
	ldaa	cx
	tst	cmode
	beq	v_direction
	ldaa	cz
	coma
v_direction:
	staa	cdir
	ldx	cx
	stx	coldx
	ldx	cx+2
	stx	coldx+2
	ldx	cy
	stx	@long
	ldx	cy+2
	stx	@long+2
	ldaa	ci
	jsr	floor_near
	ldx	#cx
	tst	cdir
	jsr	addneg32
	ldx	coldx
	stx	@long
	ldx	coldx+2
	stx	@long+2
	ldaa	ck
	asla
	adda	ci
	jsr	floor_near
	ldx	#cy
	; circle: opposite sign; hyperbola: same sign
	ldaa	cdir
	tst	chyper
	bne	v_y_dir
	coma
v_y_dir:
	tsta
	jsr	addneg32
v_angle_load:
	ldx	cptr
	ldx	0,x
	stx	@long
	ldx	cptr
	ldx	2,x
	stx	@long+2
	ldaa	cmode
	cmpa	#1
	bne	v_angle_not_exp
	; hyperbolic angle: Q29
	; 2*atanh(1/2) > 1
	lsr	@long
	ror	@long+1
	ror	@long+2
	ror	@long+3
	bra	v_angle_ready
v_angle_not_exp:
	tsta
	bne	v_angle_ready
	ldaa	ci
	jsr	floor_near
v_angle_ready:
	ldx	#cz
	tst	cdir
	jsr	subneg32
	; repeat stages 4, 13
	tst	chyper
	beq	v_next
	ldaa	cstage
	cmpa	#4
	beq	v_check_repeat
	cmpa	#13
	bne	v_next
v_check_repeat:
	com	crepeat
	bmi	v_count
v_next:
	inc	cstage
	inc	ci
	ldaa	cstage
	cmpa	#16
	bcc	v_shift_z
	ldab	cptr+1
	addb	#4
	stab	cptr+1
	bcc	v_shift_z
	inc	cptr
v_shift_z:
	tst	cmode
	beq	v_count
	asl	cz+3
	rol	cz+2
	rol	cz+1
	rol	cz
v_count:
	dec	count
	beq	v_done
	jmp	v_loop
v_done:
	ldaa	cmode
	beq	v_residue
	cmpa	#2
	bne	h_dispatch
	jmp	residual
h_dispatch:
	jmp	h_residue
v_residue:
	; |x/y| < 2^-8
	; skip 8 leading zero bits
	ldaa	cx
	staa	cneg
	bpl	v_abs_done
	ldx	#cx
	jsr	__neg32x
v_abs_done:
	ldx	cx+1
	stx	cx
	ldaa	cx+3
	staa	cx+2
	clr	cx+3
	ldx	cy
	stx	@long
	ldx	cy+2
	stx	@long+2
	ldx	#0
	stx	coldx
	stx	coldx+2
	ldaa	#22
	jsr	divide_bits
	ldx	coldx
	stx	@long
	ldx	coldx+2
	stx	@long+2
	ldx	#cz
	tst	cneg
	jsr	subneg32
	ldab	#128
	subb	ck
	ldaa	chyper
	beq	v_pack
	incb
	cmpa	#2
	bne	v_pack
	pshb
	ldx	cz
	stx	@long
	ldx	cz+2
	stx	@long+2
	jsr	log2_scale
	pulb
v_pack:
	jmp	normalize
h_residue:
	; exp = (x+y)*(1+z), Q30
	ldx	cx
	stx	@long
	ldx	cx+2
	stx	@long+2
	ldx	#cy
	jsr	add32
	ldx	cz
	stx	@long
	ldx	cz+2
	stx	@long+2
	ldaa	cz
	staa	cneg
	bpl	h_res_pos
	jsr	__neg32
h_res_pos:
	ldaa	#15
	jsr	round32
	ldab	@long+3
	pshb
	ldaa	@long+2
	psha
	ldx	cy
	stx	@long
	ldx	cy+2
	stx	@long+2
	ldaa	#15
	jsr	round32
	ldaa	@long+2
	ldab	@long+3
	jsr	__mul16x16u_32
	ins
	ins
	ldaa	#13
	jsr	round32
	ldx	#cy
	tst	cneg
	jsr	subneg32
	ldx	cy
	stx	@long
	ldx	cy+2
	stx	@long+2
	rts
tangent_div:
	; tan/cot: gain cancels
	ldab	#128
	ldaa	cpair
	cmpa	#3
	beq	cot_div
	subb	ck
	stab	qexp
	ldx	cy
	stx	@long
	ldx	cy+2
	stx	@long+2
	ldx	pairx
	stx	cx
	ldx	pairx+2
	stx	cx+2
	bra	t_div_init
cot_div:
	addb	ck
	stab	qexp
	ldaa	csign
	eora	#$80
	staa	csign
	ldx	pairx
	stx	@long
	ldx	pairx+2
	stx	@long+2
	ldx	cy
	stx	cx
	ldx	cy+2
	stx	cx+2
t_div_init:
	ldx	#0
	stx	coldx
	stx	coldx+2
	ldx	#cx
t_integer:
	jsr	div_compare
	bcs	t_fraction
	jsr	sub32
	inc	coldx+3
	bra	t_integer
t_fraction:
	ldaa	#30
	jsr	divide_bits
	ldx	#coldx
	ldab	qexp
	jmp	normalize
; A quotient bits; remainder cx, divisor @long
; quotient coldx
divide_bits:
	staa	count
	ldx	#cx
div_loop:
	asl	cx+3
	rol	cx+2
	rol	cx+1
	rol	cx
	bcs	div_sub
	jsr	div_compare
	bcc	div_sub
	clc
	bra	div_shift
div_sub:
	jsr	sub32
	sec
div_shift:
	rol	coldx+3
	rol	coldx+2
	rol	coldx+1
	rol	coldx
	dec	count
	bne	div_loop
	rts
div_compare:
	ldab	cx
	cmpb	@long
	bne	div_cmp_done
	ldab	cx+1
	cmpb	@long+1
	bne	div_cmp_done
	ldab	cx+2
	cmpb	@long+2
	bne	div_cmp_done
	ldab	cx+3
	cmpb	@long+3
div_cmp_done:
	rts
; hangle[i] = round(atanh(2^-i) * 2^(30+i)), i = 1..15
hangle:
	.word	$0000,$0000
	.word	$464f,$a9eb
	.word	$4162,$bbea
	.word	$4056,$2472
	.word	$4015,$622b
	.word	$4005,$5622
	.word	$4001,$5562
	.word	$4000,$5556
	.word	$4000,$1555
	.word	$4000,$0555
	.word	$4000,$0155
	.word	$4000,$0055
	.word	$4000,$0015
	.word	$4000,$0005
	.word	$4000,$0001
	.word	$4000,$0000

log2_scale:
	; @long = floor(@long * 0xb8aa3b29 / 2^31)
	ldx	#$b8aa
	stx	cy
	ldx	#$3b29
	stx	cy+2
	ldx	#0
	stx	cx
	stx	cx+2
	ldx	#cx
	ldaa	#32
log2_scale_loop:
	lsr	cy
	ror	cy+1
	ror	cy+2
	ror	cy+3
	bcc	log2_scale_shift
	jsr	add32
log2_scale_shift:
	ror	0,x
	ror	1,x
	ror	2,x
	ror	3,x
	deca
	bne	log2_scale_loop
	rol	3,x
	rol	2,x
	rol	1,x
	rol	0,x
	ldx	cx
	stx	@long
	ldx	cx+2
	stx	@long+2
	ldx	#cx
	rts
