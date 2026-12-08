;
;	ins*n -> pul @bp -> rts
;
	.export __pulbp_rts
	.export __ins1_pulbp_rts
	.export __ins2_pulbp_rts
	.export __ins3_pulbp_rts
	.export __ins4_pulbp_rts
	.export __ins5_pulbp_rts
	.export __ins6_pulbp_rts
	.export __ins7_pulbp_rts
	.export __ins8_pulbp_rts
	.export __ins9_pulbp_rts
	.code
;
__ins9_pulbp_rts: ins
__ins8_pulbp_rts: ins
__ins7_pulbp_rts: ins
__ins6_pulbp_rts: ins
__ins5_pulbp_rts: ins
__ins4_pulbp_rts: ins
__ins3_pulbp_rts: ins
__ins2_pulbp_rts: ins
__ins1_pulbp_rts: ins
__pulbp_rts:
        pulb
        stab @bp
        pulb
        stab @bp+1
        rts

