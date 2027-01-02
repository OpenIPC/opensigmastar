#ifndef _IQ_OFFSET_H_
#define _IQ_OFFSET_H_

/* Position of every parameter in the data block of its group, in the order of the tags. */
static const unsigned short iq_DECOMP_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32
};

static const unsigned short iq_HDR16to12_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 58
};

static const unsigned short iq_FPN_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 5654, 5656
};

static const unsigned short iq_SDC_offset[] = {
	0, 2, 1026
};

static const unsigned short iq_DPC_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46,
	48, 50, 52, 54, 56, 58, 68, 80, 82, 84, 86, 88, 90, 92, 94, 96, 98, 100, 164, 228, 230,
	232, 234, 236, 238, 240, 250, 262, 274, 286,
};

static const unsigned short iq_GE_offset[] = {
	0, 2, 4, 6, 8, 10, 12
};

static const unsigned short iq_ANTICT_offset[] = {
	0, 2, 4, 6
};

static const unsigned short iq_RGBIR_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 22, 34, 46, 58, 60, 62, 64, 66
};

static const unsigned short iq_OBC_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20
};

static const unsigned short iq_GAMA_C2A_ISP_offset[] = {
	0, 2, 514, 1026, 1538, 1540, 1542
};

static const unsigned short iq_LSC_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 76, 140, 204
};

static const unsigned short iq_ALSC_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 8440, 16858, 25276
};

static const unsigned short iq_BDNR_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 46, 78, 94, 110, 112, 114, 116, 118, 120, 122
};

static const unsigned short iq_SpikeNR_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18
};

static const unsigned short iq_BSNR_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 52, 84, 116
};

static const unsigned short iq_NM_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20
};

static const unsigned short iq_DM_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16
};

static const unsigned short iq_PostDN_offset[] = {
	0, 2, 4, 6, 8
};

static const unsigned short iq_FalseColor_offset[] = {
	0, 2, 4, 6, 8
};

static const unsigned short iq_GAMA_A2A_ISP_offset[] = {
	0, 2, 514, 1026, 1538, 1540, 1542
};

static const unsigned short iq_MCNR_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46,
	48, 50, 52, 54, 56, 58, 60, 62, 64, 66, 68, 70, 72, 74, 76, 78, 80, 82, 84, 86, 88, 120,
	152, 168, 184,
};

static const unsigned short iq_NLM_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 148, 150, 152, 154, 156, 174, 238, 240, 272, 304,
	306, 308, 340, 372,
};

static const unsigned short iq_XNR_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36
};

static const unsigned short iq_LDC_offset[] = {
	0, 2, 4, 6,
};

static const unsigned short iq_GAMA_A2C_SC_offset[] = {
	0, 2, 514, 1026, 1538, 1540, 1542
};

static const unsigned short iq_CCM_offset[] = {
	0, 2, 20, 22, 54, 56, 58
};

static const unsigned short iq_HSV_offset[] = {
	0, 2, 50, 98, 146
};

static const unsigned short iq_GAMA_C2A_SC_offset[] = {
	0, 2, 514, 1026, 1538, 1540, 1542
};

static const unsigned short iq_R2Y_offset[] = {
	0, 2, 20
};

static const unsigned short iq_TwoDPK_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 58, 74, 90, 114, 138, 162, 186, 210,
	234, 258, 290, 322, 354, 356, 358, 360, 362, 364, 366, 368, 370, 372, 388, 390, 392, 394,
	396, 412,
};

static const unsigned short iq_LCE_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 46, 78, 110,
	142, 144, 152, 160,
};

static const unsigned short iq_DLC_offset[] = {
	0, 2, 4, 8, 10, 138, 270, 272, 274, 276, 278, 280, 282, 284, 286
};

static const unsigned short iq_UVC_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46,
	48, 50, 52,
};

static const unsigned short iq_IHC_offset[] = {
	0, 2, 4, 36, 38, 40, 72, 104, 136
};

static const unsigned short iq_ICC_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 44, 76, 108, 140, 142, 144, 146, 148
};

static const unsigned short iq_IBC_offset[] = {
	0, 2, 4, 6, 38, 40, 42
};

static const unsigned short iq_IHCICC_offset[] = {
	0, 2, 4, 6, 8, 40, 72, 104, 136
};

static const unsigned short iq_FCC_offset[] = {
	0, 2, 4, 6, 8, 10, 28, 46, 64, 82, 100, 118, 136, 154, 162, 170, 204, 238, 272, 306, 316,
	326
};

static const unsigned short iq_ACK_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36
};

static const unsigned short iq_YEE_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 46, 58, 70, 80, 92,
	104, 114, 126, 138, 140, 150, 162, 164, 166, 168, 170, 172, 174, 176, 178, 188, 200, 210,
	222, 234, 244, 256, 268, 270, 272, 274, 276, 278, 280, 282, 284, 286, 288,
};

static const unsigned short iq_ACLUT_offset[] = {
	0, 2, 34, 36, 68, 70
};

static const unsigned short iq_WDR_GBL_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 52, 94, 110, 128, 144, 162, 164
};

static const unsigned short iq_WDR_LOC_offset[] = {
	0, 2, 4, 22, 42, 44, 46, 48, 50, 52, 54, 56, 58, 60, 70, 80, 90, 100, 102, 106, 110, 112,
	128, 146, 162, 180, 182, 1478, 2774,
};

static const unsigned short iq_ADJUV_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 22, 32, 42, 52, 64, 76, 88, 100, 112, 124, 136
};

static const unsigned short iq_MXNR_offset[] = {
	0, 2, 4, 6, 8, 10, 12, 24
};

static const unsigned short iq_YUVGAMA_offset[] = {
	0, 2, 4, 516, 772, 1028, 1030, 1032, 1034, 1036
};

static const unsigned short iq_YCUVM10_offset[] = {
	0, 2, 4, 6, 8, 16
};

static const unsigned short iq_COLORTRANS_offset[] = {
	0, 2, 4, 22, 24, 26, 28
};

static const unsigned short iq_ITP_offset[] = {
	0, 20, 48, 54, 162, 176, 184, 214, 236, 250, 270, 298, 334, 354, 382, 404, 422, 432, 442,
	456, 554, 604, 642, 650, 664, 678, 688, 702, 708, 792, 846, 872, 926, 944, 974, 988, 1032,
	1070, 1184, 1196, 1224, 1274, 1310, 1326, 1346, 1358, 1372, 1396,
};

#endif
