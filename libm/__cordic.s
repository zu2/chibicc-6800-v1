;
;	MC6800 floating point arithmetic library for chibicc
;
;	Released under MIT license
;
;	Circular / hyperbolic CORDIC
;	30 stages, nearest-even coordinate shifts
;	Repeat hyperbolic stages 4 and 13
;	Q30: 1.0 = 0x40000000
;	Non-reentrant, no additional zero page
;
;	entry/exit: @long
;	 sin, cos, tan, -cot: reduced angle -> binary32
;	 atan: positive ratio -> binary32
;	 log: m-1 -> log(m), binary32
;	 exp: signed Q30 -> unsigned Q30
;	 expm1, sinh, cosh, tanh: angle -> binary32
;
	.export	__cordic_rotate
	.export	___cordic_sin
	.export	___cordic_cos

	.export	___cordic_tan_core
	.export	___cordic_atan_core
	.export	___cordic_atan2_core
	.export	___cordic_asin_fixed
	.export	___cordic_half_fixed
	.export	___cordic_log_core
	.export	___cordic_log2_core
	.export	___cordic_log10_core
	.export	___cordic_tanh_core
	.export	___cordic_sinh_core
	.export	___cordic_cosh_core
	.export	___cordic_sinh_reduced
	.export	___cordic_cosh_reduced
	.export	___cordic_tanh_q30
	.export	___cordic_expm1_core
	.export	___cordic_exp_q30
	.export	___cordic_exp2_q30
	.export	___cordic_exp10_q31
	.bss
cx:	.ds	4
cy:	.ds	4
cz:	.ds	4
coldx:	.ds	4
cptr:	.ds	2
ck:	.ds	1
ci:	.ds	1
ccos:	.ds	1	; 0: sin, 1: cos, -1: half-angle cos
csign:	.ds	1

chyper:	.ds	1
cmode:	.ds	1	; 0: vectoring, 1: exp, 2: circular, 3/5: hyperbolic, 7: expm1
cdir:	.ds	1
cstage:	.ds	1
crepeat:	.ds	1
count:	.ds	1
pairx:	.ds	4
cpair:	.ds	1
qexp:	.ds	1
	.code
___cordic_tan_core:
	ldaa	#2
	staa	cpair
	clr	ccos
	jmp	init

___cordic_sin:
	clr	cpair
	clra
	staa	ccos
	ldaa	@long
	anda	#$7f
	cmpa	#$3a
	bcs	sin_small
	jne	init
	ldab	@long+1
	cmpb	#$12
	jcc	init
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
	bne	cos_nonzero
	tst	@long+1
	bpl	cos_small
cos_nonzero:
	cmpa	#$3e
	jcc	init
	neg	ccos
	bra	init
cos_small:
	ldx	#$3f80
	stx	@long
	ldx	#0
	stx	@long+2
	rts


; @long = normalized magnitude, A = exponent, X = angle table
; B = result sign | operation (0: sin, 1: cos, 2: tan, 3: cot)
__cordic_rotate:
	stx	cptr
	nega
	adda	#126
	staa	ck
	tba
	anda	#$80
	staa	csign
	andb	#3
	cmpb	#2
	bcc	reduced_tan
	clr	cpair
	stab	ccos
	bra	reduced_z
reduced_tan:
	clr	ccos
	stab	cpair
reduced_z:
	; z = round-even(M >> 2)
	ldab	@long+3
	andb	#7
	lsr	@long
	ror	@long+1
	ror	@long+2
	ror	@long+3
	lsr	@long
	ror	@long+1
	ror	@long+2
	ror	@long+3
	cmpb	#6
	bcc	reduced_inc
	cmpb	#3
	bne	reduced_copy
reduced_inc:
	jsr	inc32
reduced_copy:
	ldx	@long
	stx	cz
	ldx	@long+2
	stx	cz+2
	bra	init_coords
init:
	ldx	#angle
	stx	cptr
	jsr	unpack_exp
	tst	ccos
	beq	init_sin
	bpl	init_cos
	inc	ck			; half-angle
init_cos:
	clr	csign
init_sin:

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

init_coords:
	ldx	#0
	stx	cx
	stx	cx+2

	; y = gain[k]
	ldab	ck
	cmpb	#16
	bcs	gain_index
	ldab	#16
gain_index:
	aslb
	aslb
	ldaa	#<gain
	aba
	staa	@long+1
	ldaa	#>gain
	adca	#0
	staa	@long
	ldx	@long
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
	ldaa	#30
	staa	count
	jmp	rotation_init

rotation_pack:
	tst	cpair
	beq	circle_single
	jmp	tangent_div
circle_single:
	ldab	#128
	tst	ccos
	bmi	cos_half_pack
	bne	cos_pack
	subb	ck
	ldx	#cx
	bra	normalize
cos_pack:
	ldx	#cy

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

; cos(r) = 1 - 2*sin(r/2)^2, 2^-12 <= |r| < 2^-3
; cx = sin(r/2) * 2^(30+ck), result bits = 0x3f800000 - d
cos_half_pack:
	jsr	square_cx_q30
	ldaa	ck
	asla
	adda	#5
	jsr	round32			; d = round(2*sin(r/2)^2 * 2^24)
	jsr	__neg32
	ldab	@long+1
	addb	#$80
	stab	@long+1
	ldaa	@long
	adca	#$3f
	staa	@long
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

; @long >>= A (0..31), nearest-even
round32:
	tsta
	beq	round_done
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

; angle[i] = round(atan(2^-i) * 2^(30+i)), i = 0..14
; i >= 15: 0x40000000
angle:
	.word	$3243,$f6a9,$3b58,$ce0b,$3eb6,$ebf2,$3fab,$7535
	.word	$3fea,$b76e,$3ffa,$ab77,$3ffe,$aab7,$3fff,$aaab
	.word	$3fff,$eaab,$3fff,$faab,$3fff,$feab,$3fff,$ffab
	.word	$3fff,$ffeb,$3fff,$fffb,$3fff,$ffff
angle_last:
	.word	$4000,$0000,$4000,$0000
; gain[k] = round(2^30 / product(sqrt(1+2^(-2*i))))
; i = k..k+29
gain:
	.word	$26dd,$3b6a
	.word	$36f6,$56c6
	.word	$3d73,$1e00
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
	.word	$3fff,$fff5,$3fff,$fffd,$3fff,$ffff,$4000,$0000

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

; Half-angle coordinates, 2^-12 <= |a| < 1.
; Negative a: exchange coordinates.
___cordic_half_fixed:
	jsr	unpack_exp
	jsr	fixed_mant
	ldaa	ck
	jsr	shift32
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
	tst	csign
	bmi	half_negative
	ldx	@long
	stx	cx
	ldx	@long+2
	stx	cx+2
	ldx	coldx
	stx	cy
	ldx	coldx+2
	stx	cy+2
	bra	half_done
half_negative:
	ldaa	ck
	jsr	shift32
	ldx	@long
	stx	cy
	ldx	@long+2
	stx	cy+2
	ldx	coldx
	stx	cx
	ldx	coldx+2
	stx	cx+2
	clr	ck
half_done:
	clr	csign
fixed_v_start:
	clr	cpair
fixed_v_normalize:
	ldx	#0
	stx	cz
	stx	cz+2
	clr	chyper
	; cx <= cy: cx *= 2, ck++
	; ck != 0: cx *= 2, cy *= 2
	ldx	cx
	stx	@long
	ldx	cx+2
	stx	@long+2
	ldx	#cy
	jsr	__gt32ux
	tstb
	bne	v_scale_pair
v_scale_x:
	ldx	#cx
	jsr	__asl32x
	inc	ck
v_scale_pair:
	tst	ck
	beq	v_fixed_ready
	ldx	#cx
	jsr	__asl32x
	ldx	#cy
	jsr	__asl32x
v_fixed_ready:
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
square_cx_q30:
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
	; p >> 13 (17 bits)
	clr	cz+1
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
	rol	cz+1
	addb	cz+3
	adca	#0
	stab	cz+3
	staa	cz+2
	ldaa	cz+1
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
___cordic_log10_core:
	ldaa	#3
	bra	v_hyper_setup
___cordic_log2_core:
	ldaa	#2
	bra	v_hyper_setup
___cordic_log_core:
	ldaa	#1
v_hyper_setup:
	staa	chyper
v_setup:
	clr	cpair
	jsr	unpack_exp
	; x = mant << 5, ratio scaled by 2^ck
	jsr	fixed_mant
	ldx	@long
	stx	cx
	ldx	@long+2
	stx	cx+2
	ldx	#0
	stx	cy+2
	stx	cz
	stx	cz+2
	ldx	#$2000
	tst	chyper
	beq	v_setup_y
	; cx *= 2, ck++ (ck >= 1)
	ldx	#cx
	jsr	__asl32x
	inc	ck
	bne	v_log_scaled
	jsr	__asl32x
	inc	ck
v_log_scaled:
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
	jmp	v_start
v_setup_y:
	stx	cy
	jmp	fixed_v_normalize

; atan2(y, x), y = @long, x = TOS
; normal x, y, |exp(x) - exp(y)| <= 13
; cpair: 0 = a, 1 = pi/2 - a, 2 = pi/2 + a, 3 = pi - a
___cordic_atan2_core:
	jsr	unpack_exp
	ldaa	csign
	staa	qexp
	jsr	fixed_mant
	ldx	@long
	stx	cx
	ldx	@long+2
	stx	cx+2
	ldaa	ck
	staa	cpair
	tsx
	ldaa	2,x
	staa	@long
	ldaa	3,x
	staa	@long+1
	ldx	4,x
	stx	@long+2
	jsr	unpack_exp
	jsr	fixed_mant
	ldaa	cpair
	suba	ck
	staa	ck
	bmi	v_atan_swap
	bne	v_atan_noswap
	ldx	#cx
	jsr	__lt32ux
	tstb
	bne	v_atan_swap
v_atan_noswap:
	ldx	@long
	stx	cy
	ldx	@long+2
	stx	cy+2
	clra
	tst	csign
	bpl	v_atan_mode
	ldaa	#3
	bra	v_atan_mode
v_atan_swap:
	neg	ck
	ldx	cx
	stx	cy
	ldx	cx+2
	stx	cy+2
	ldx	@long
	stx	cx
	ldx	@long+2
	stx	cx+2
	ldaa	#1
	tst	csign
	bpl	v_atan_mode
	inca
v_atan_mode:
	staa	cpair
	ldaa	qexp
	staa	csign
	jmp	fixed_v_normalize
v_start:
	clr	cmode
	ldaa	ck
	staa	cstage
	ldaa	#30
	staa	count
	bra	v_init
rotation_init:
	clr	crepeat
	clr	ci
	ldab	cstage
	cmpb	#16
	bcs	rotation_index
	ldab	#16
rotation_index:
	aslb
	aslb
	ldaa	cptr+1
	aba
	staa	cptr+1
	ldaa	cptr
	jmp	v_angle_ptr
___cordic_exp10_q31:
	ldaa	#3
	bra	exp_angle
___cordic_exp2_q30:
	ldaa	#2
	bra	exp_angle
___cordic_exp_q30:
	ldaa	#1
exp_angle:
	; @long = reduced angle (Q30 or Q31), result Q30
	ldx	@long
	bne	exp_angle_pos
	ldx	@long+2
	bne	exp_angle_pos
	ldx	#$4000
	stx	@long
	rts
exp_angle_pos:
	staa	chyper
	ldx	@long
	stx	cz
	ldx	@long+2
	stx	cz+2
	clr	ck
	; 2^30 / product(sqrt(1-2^(-2*i)))
	; i = 1..30, repeat 4 and 13
	; gain + 1: monotonic expf/exp10f
	ldx	#$4d47
	stx	cy
	ldx	#$a1c9
	stx	cy+2
	ldaa	#1
	staa	cmode
	staa	cstage
	ldaa	#30
	staa	count
v_init:
	clr	crepeat
	ldaa	cstage
	suba	ck
	staa	ci
	; normalized angle lookup
	ldab	cstage
	cmpb	#16
	bcs	v_angle_index
	ldab	#16
v_angle_index:
	aslb
	aslb
	ldx	#angle
	ldaa	chyper
	beq	v_angle_table
	ldx	#hangle
	cmpa	#1
	beq	v_angle_table
	ldx	#hangle2
	cmpa	#2
	beq	v_angle_table
	ldx	#hangle10
v_angle_table:
	stx	cptr
	ldaa	cptr+1
	aba
	staa	cptr+1
	ldaa	cptr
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
	ldaa	cmode
	cmpa	#1
	beq	v_scalar_step
	cmpa	#7
	bne	v_two_coords
v_scalar_step:
	ldx	cy
	stx	@long
	ldx	cy+2
	stx	@long+2
	cmpa	#7
	bne	v_exp_shift
	; scaled R -> 1 + R * 2^-k
	ldaa	ck
	jsr	round32
	ldaa	@long
	adda	#$40
	staa	@long
v_exp_shift:
	ldaa	ci
	jsr	round32
	ldx	#cy
	tst	cdir
	jsr	addneg32
	bra	v_angle_load
v_two_coords:
	ldx	cx
	stx	coldx
	ldx	cx+2
	stx	coldx+2
	ldx	cy
	stx	@long
	ldx	cy+2
	stx	@long+2
	ldaa	ci
	jsr	round32
	ldx	#cx
	tst	cdir
	jsr	addneg32
	ldaa	ck
	adda	cstage
	cmpa	#32
	bcc	v_angle_load
	ldx	coldx
	stx	@long
	ldx	coldx+2
	stx	@long+2
	jsr	round32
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
	bita	#1
	beq	v_angle_not_q29
	; hyperbolic angle: Q29
	; 2*atanh(1/2) > 1
	lsr	@long
	ror	@long+1
	ror	@long+2
	ror	@long+3
	bra	v_angle_ready
v_angle_not_q29:
	tsta
	bne	v_angle_ready
	ldaa	chyper
	cmpa	#2
	bcs	v_angle_floor
	ldaa	ci
	jsr	round32
	bra	v_angle_ready
v_angle_floor:
	ldaa	ci
	jsr	shift32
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
	bpl	v_next
	jmp	v_loop
v_next:
	inc	cstage
	inc	ci
	ldaa	cstage
	cmpa	#17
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
	beq	v_pack_angle
	cmpa	#1
	beq	h_pack
	cmpa	#5
	jeq	hyper_pack
	cmpa	#7
	jeq	expm1_pack
	jmp	rotation_pack
v_pack_angle:
	tst	cpair
	beq	v_pack_plain
	ldx	cz
	stx	@long
	ldx	cz+2
	stx	@long+2
	ldaa	ck
	ldab	cpair
	cmpb	#3
	bne	v_quad_shift
	inca
v_quad_shift:
	jsr	round32
	; pi/2 in Q30, pi in Q29
	ldx	#$6487
	stx	cz
	ldx	#$ed51
	stx	cz+2
	ldx	#cz
	ldaa	cpair
	cmpa	#2
	beq	v_quad_add
	jsr	sub32
	bra	v_quad_pack
v_quad_add:
	jsr	add32
v_quad_pack:
	ldab	#128
	ldaa	cpair
	cmpa	#3
	bne	v_pack
	incb
	bra	v_pack
v_pack_plain:
	ldx	#cz
	ldab	#128
	subb	ck
	ldaa	chyper
	beq	v_pack
	cmpa	#3
	beq	v_pack
	incb
v_pack:
	jmp	normalize
h_pack:
	ldx	cy
	stx	@long
	ldx	cy+2
	stx	@long+2
	rts

; R = 2^k * (exp(x)-1), Q30
expm1_pack:
	ldx	#cy
	tst	csign
	bpl	expm1_normal
	jsr	__neg32x
expm1_normal:
	ldab	#128
	subb	ck
	jmp	normalize

; G(k) = 1 / product(sqrt(1-2^(-2*i)))
; mgain[k-1] = round(2^(30+k) * (G(k)-1)), k = 1..24
mgain:
	.word	$1a8f,$4390
	.word	$0bb4,$82ec
	.word	$0668,$a340
	.word	$04af,$79f5
	.word	$0155,$94f6
	.word	$00aa,$b47e
	.word	$0055,$5a50
	.word	$002a,$b2ca
	.word	$0015,$6559
	.word	$000a,$caab
	.word	$0005,$9555
	.word	$0003,$2aab
	.word	$0002,$5555
	.word	$0000,$aaab
	.word	$0000,$5555
	.word	$0000,$2aab
	.word	$0000,$1555
	.word	$0000,$0aab
	.word	$0000,$0555
	.word	$0000,$02ab
	.word	$0000,$0155
	.word	$0000,$00ab
	.word	$0000,$0055
	.word	$0000,$002b

; sinh/cosh: |x| < 0.75
___cordic_sinh_core:
	clr	ccos
	clr	cpair
	bra	hyper_small
___cordic_cosh_core:
	ldaa	#1
	staa	ccos
	clr	cpair
	bra	hyper_small

; expm1: |x| < 0.5
___cordic_expm1_core:
	ldaa	#3
	bra	hyper_pair
; tanh: 2^-12 <= |x| < 0.75
___cordic_tanh_core:
	ldaa	#2
hyper_pair:
	staa	cpair
hyper_small:
	jsr	unpack_exp
	; |x| < 2^-25: return x
	ldaa	ck
	cmpa	#25
	bcs	hyper_z
	rts
hyper_z:
	ldaa	@long+1
	oraa	#$80
	staa	cz
	ldx	@long+2
	stx	cz+1
	clr	cz+3
	ldaa	#2
	tst	ck
	beq	tanh_z
	inca
tanh_z:
	lsr	cz
	ror	cz+1
	ror	cz+2
	ror	cz+3
	deca
	bne	tanh_z
	ldx	#0
	stx	cx
	stx	cx+2
	stx	cy+2
	ldaa	cpair
	beq	hyper_gain
	cmpa	#3
	beq	expm1_gain
	; tanh: gain cancels
	ldx	#$6000
	stx	cy
	bra	hyper_small_start
expm1_gain:
	tst	csign
	bpl	hyper_gain
	ldx	#cz
	jsr	__neg32x
hyper_gain:
	ldab	ck
	beq	hyper_gain_index
	decb
hyper_gain_index:
	aslb
	aslb
	ldaa	#<mgain
	aba
	staa	@long+1
	ldaa	#>mgain
	adca	#0
	staa	@long
	ldx	@long
	ldaa	0,x
	ldab	1,x
	staa	@long
	stab	@long+1
	ldx	2,x
	stx	@long+2
	ldaa	cpair
	cmpa	#3
	beq	hyper_gain_copy
	ldaa	ck
	bne	hyper_gain_shift
	inca
hyper_gain_shift:
	; sinh/cosh: G = 1 + mgain / 2^max(1,k) (Q30)
	jsr	round32
	ldaa	@long
	adda	#$40
	staa	@long
hyper_gain_copy:
	ldx	@long
	stx	cy
	ldx	@long+2
	stx	cy+2
hyper_small_start:
	ldaa	#1
	staa	chyper
	ldaa	cpair
	cmpa	#3
	beq	expm1_mode
	ldaa	#3
	bra	hyper_mode
expm1_mode:
	ldaa	#7
hyper_mode:
	staa	cmode
	ldaa	ck
	bne	tanh_stage
	inca
tanh_stage:
	staa	cstage
	ldaa	#30
	staa	count
	jmp	v_init

; Reduced hyperbolic rotation: r in @long, n on stack
; Result: binary32, scaled by 2^(n-1) for sinh/cosh
___cordic_sinh_reduced:
	clra
	bra	hyper_reduced
___cordic_cosh_reduced:
	ldaa	#1
	bra	hyper_reduced
hyper_reduced:
	staa	ccos
	clr	csign
	ldx	@long
	stx	cz
	ldx	@long+2
	stx	cz+2
	tsx
	ldaa	3,x
	staa	cpair
	cmpa	#16
	bcs	hyper_shift
	ldaa	#16
hyper_shift:
	asla
	staa	qexp
	ldx	#$4d47
	stx	cy
	ldx	#$a1c8
	stx	cy+2
	ldx	cy
	stx	cx
	stx	@long
	ldx	cy+2
	stx	cx+2
	stx	@long+2
	; cx = G * (1 - 2^(-2*n)), cy = G * (1 + 2^(-2*n))
	ldaa	qexp
	cmpa	#32
	bcc	hyper_start
	jsr	round32
	ldx	#cx
	jsr	sub32
	ldx	#cy
	jsr	add32
hyper_start:
	clr	ck
	ldaa	#1
	staa	chyper
	staa	cstage
	ldaa	#5
	staa	cmode
	ldaa	#30
	staa	count
	jmp	v_init

hyper_pack:
hyper_result:
	ldaa	ccos
	ldx	#cx
	tsta
	beq	hyper_copy
	ldx	#cy
hyper_copy:
	ldab	cpair
	addb	#127
	jmp	normalize
; u = exp(-2*a) in Q30; z and n from reduction of -2*a
; tanh(a) = (1-u)/(1+u)
___cordic_tanh_q30:
	jsr	___cordic_exp_q30
	tsx
	ldaa	3,x
	nega
	jsr	round32
	ldx	#$4000
	stx	cx
	stx	cy
	ldx	#0
	stx	cx+2
	stx	cy+2
	ldx	#cx
	jsr	sub32
	ldx	#cy
	jsr	add32
	clr	csign
	clr	ck
	ldaa	#2
	staa	cpair
	jmp	tangent_div

tangent_div:
	; tan/cot/tanh: gain cancels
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
	bra	t_div_init
cot_div:
	addb	ck
	stab	qexp
	ldx	cx
	stx	@long
	ldx	cx+2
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
	.word	$4000,$0000,$4000,$0000

; hangle2[i] = round(atanh(2^-i) * 2^(30+i) / ln(2))
hangle2:
	.word	$0000,$0000
	.word	$6570,$068e
	.word	$5e54,$e37b
	.word	$5cd1,$6489
	.word	$5c73,$f723
	.word	$5c5c,$d07f
	.word	$5c57,$0a18
	.word	$5c55,$98b2
	.word	$5c55,$3c5c
	.word	$5c55,$2546
	.word	$5c55,$1f81
	.word	$5c55,$1e10
	.word	$5c55,$1db3
	.word	$5c55,$1d9c
	.word	$5c55,$1d97
	.word	$5c55,$1d95
	.word	$5c55,$1d95

; hangle10[i] = round(atanh(2^-i) * 2^(31+i) / ln(10))
hangle10:
	.word	$0000,$0000
	.word	$3d12,$4f2d
	.word	$38cb,$1464
	.word	$37e1,$c8ad
	.word	$37a9,$88f8
	.word	$379b,$98c6
	.word	$3798,$1eb0
	.word	$3797,$404a
	.word	$3797,$08b2
	.word	$3796,$facc
	.word	$3796,$f753
	.word	$3796,$f674
	.word	$3796,$f63d
	.word	$3796,$f62f
	.word	$3796,$f62b
	.word	$3796,$f62b
	.word	$3796,$f62a
