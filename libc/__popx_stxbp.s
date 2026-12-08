;
;	ins*n -> popx -> stx bp -> rts
;
	.export __popx_stxbp
	.export __popx_stxbp_x
	.export __ins8_popx_stxbp
	.export __ins7_popx_stxbp
	.export __ins6_popx_stxbp
	.export __ins5_popx_stxbp
	.export __ins4_popx_stxbp
	.export __ins3_popx_stxbp
	.export __ins2_popx_stxbp
	.export __ins1_popx_stxbp
	.code
;
__ins8_popx_stxbp: ins
__ins7_popx_stxbp: ins
__ins6_popx_stxbp: ins
__ins5_popx_stxbp: ins
__ins4_popx_stxbp: ins
__ins3_popx_stxbp: ins
__ins2_popx_stxbp: ins
__ins1_popx_stxbp: ins
;
__popx_stxbp:
	tsx
__popx_stxbp_x:
	ldx 0,x
	ins
	ins
	stx @bp
	rts
