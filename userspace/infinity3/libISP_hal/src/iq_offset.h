#ifndef _IQ_OFFSET_H_
#define _IQ_OFFSET_H_

/* Position of every parameter in the data block of its group, in the order of the tags. */
static const unsigned short iq_DECOMP_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32,
};

static const unsigned short iq_HDR16to12_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 58,
};

static const unsigned short iq_FPN_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 5654, 5656,
};

static const unsigned short iq_DPC_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46,
	48, 50, 52, 54, 56, 58, 68, 80, 82, 84, 86, 88, 90, 92, 94, 96, 98, 100, 164, 228, 230,
	232, 234, 236, 238, 240, 250, 262, 274, 286,
};

static const unsigned short iq_GE_offset[] = {
	0, 2, 4, 6, 8, 10, 12,
};

static const unsigned short iq_RGBIR_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 22, 34, 46, 58, 60, 62, 64, 66,
};

static const unsigned short iq_OBC_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20,
};

static const unsigned short iq_GAMA_C2A_ISP_offset[] = {
	0, 2, 514, 1026, 1538, 1540, 1542,
};

static const unsigned short iq_LSC_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 76, 140, 204,
};

static const unsigned short iq_ALSC_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 8440, 16858, 25276,
};

static const unsigned short iq_BDNR_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 46, 78, 94, 110, 112, 114, 116, 118, 120, 122,
};

static const unsigned short iq_SpikeNR_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18,
};

static const unsigned short iq_BSNR_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 52, 84, 116,
};

static const unsigned short iq_NM_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20,
};

static const unsigned short iq_DM_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16,
};

static const unsigned short iq_PostDN_offset[] = {
	0, 2, 4, 6, 8,
};

static const unsigned short iq_FalseColor_offset[] = {
	0, 2, 4, 6, 8,
};

static const unsigned short iq_GAMA_A2A_ISP_offset[] = {
	0, 2, 514, 1026, 1538, 1540, 1542,
};

#endif
