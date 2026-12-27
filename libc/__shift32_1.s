;
;	long basic library: 1bit shift
;	A/B/X unchanged
;	C = shifted out bit
;	ASL: N = result bit 31
;	Other arithmetic flags unspecified
;
	.export __asl32
	.export __lsr32
	.export __asr32
	.code
;
;	@long <<= 1
;
__asl32:
	asl long+3
	rol long+2
	rol long+1
	rol long
	rts
;
;	@long >>= 1 (unsigned)
;
__lsr32:
	lsr long
	ror long+1
	ror long+2
	ror long+3
	rts
;
;	@long >>= 1 (signed)
;
__asr32:
	asr long
	ror long+1
	ror long+2
	ror long+3
	rts
