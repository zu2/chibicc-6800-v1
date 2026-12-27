;
;	long basic library: 1bit shift
;	A/B/X unchanged
;	C = shifted out bit
;	ASL: N = result bit 31
;	Other arithmetic flags unspecified
;
	.export __asl32x
	.export __lsr32x
	.export __asr32x
	.code
;
;	(0-3,x) <<= 1
;
__asl32x:
	asl 3,x
	rol 2,x
	rol 1,x
	rol 0,x
	rts
;
;	(0-3,x) >>= 1 (unsigned)
;
__lsr32x:
	lsr 0,x
	ror 1,x
	ror 2,x
	ror 3,x
	rts
;
;	(0-3,x) >>= 1 (signed)
;
__asr32x:
	asr 0,x
	ror 1,x
	ror 2,x
	ror 3,x
	rts
