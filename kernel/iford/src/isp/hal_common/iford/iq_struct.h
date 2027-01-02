#ifndef _IMPL_ISP_HAL_COMMON_IFORD_IQ_STRUCT_H_
#define _IMPL_ISP_HAL_COMMON_IFORD_IQ_STRUCT_H_

#include "mhal_common.h"
#include "../ispalgo_types.h"

typedef struct
{
    MS_U8 data[1];
} IQ_NR3D_P1_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_FPN_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_FPN_P1_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_GAMA_16to16_ISP_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_GAMA_12to16_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_GAMA_C2C_P1_ISP_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_LSC_P1_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_ALSC_P1_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_GE_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_NLM_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_ACLUT_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_WDRGBL_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_LCE_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_DLC_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_UVC_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_IXC_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_FCC_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_ACK_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_MXNR_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_UVM_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_BNR_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_SDC_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_LOG_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_OBC_P2_CFG;

static char nameINIT[91][48];

static const short unsigned int iq_INIT_offset[92] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
    30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 55, 63, 68, 76, 84, 89, 101, 113,
    121, 129, 141, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159, 160, 161, 162, 163, 164,
    165, 166, 167, 168, 169, 170, 171, 172, 177, 182, 183, 184, 185, 186
};

typedef struct
{
    MS_U8 data[188];
} IQ_INIT_CFG;

static char nameDECOMP[61][48];

static const short unsigned int iq_DECOMP_offset[62] = {
    0, 1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 43, 45, 47, 49, 51, 53, 55,
    57, 59, 61, 63, 65, 67, 69, 71, 73, 75, 77, 79, 81, 83, 85, 87, 89, 91, 93, 95, 97, 99, 101, 103, 105, 107,
    109, 111, 113, 115, 117, 119, 120
};

typedef struct
{
    MS_U8 data[122];
} IQ_DECOMP_CFG;

static char nameNR3D[70][48];

static const short unsigned int iq_NR3D_offset[71] = {
    0, 1, 2, 3, 4, 5, 6, 7, 11, 12, 13, 45, 46, 62, 77, 79, 81, 83, 85, 93, 101, 102, 126, 150, 174, 198, 222,
    246, 262, 278, 294, 310, 334, 358, 382, 406, 430, 454, 465, 466, 467, 468, 469, 470, 486, 487, 488, 518, 548,
    580, 612, 642, 672, 704, 736, 760, 784, 808, 832, 856, 880, 904, 928, 952, 976, 1000, 1024, 1025, 1027, 1028,
    1030
};

typedef struct
{
    MS_U8 data[1032];
} IQ_NR3D_CFG;

static char nameDOBC[17][48];

static const short unsigned int iq_DOBC_offset[18] = {0, 1, 2, 3, 5, 7, 9, 11, 13, 15, 17, 19, 35, 51, 67, 74, 81, 88};

typedef struct
{
    MS_U8 data[90];
} IQ_DOBC_CFG;

static char nameOBC_P1[10][48];

static const short unsigned int iq_OBC_P1_offset[11] = {0, 1, 2, 4, 6, 8, 10, 12, 14, 16, 18};

typedef struct
{
    MS_U8 data[20];
} IQ_OBC_P1_CFG;

static char nameLSC[11][48];

static const short unsigned int iq_LSC_offset[12] = {0, 1, 2, 4, 6, 7, 8, 10, 12, 76, 140, 204};

typedef struct
{
    MS_U8 data[206];
} IQ_LSC_CFG;

static char nameALSC[16][48];

static const short unsigned int iq_ALSC_offset[17] = {0, 1, 2, 3, 5, 7, 8, 9, 10, 12, 14, 40, 66, 68, 986, 1904, 2822};

typedef struct
{
    MS_U8 data[2824];
} IQ_ALSC_CFG;

static char nameHDR[90][48];

static const short unsigned int iq_HDR_offset[91] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 13, 14, 16, 17, 18, 20, 22, 24, 25, 26, 58, 59, 60, 61, 63, 65, 67, 99,
    105, 119, 125, 139, 141, 143, 145, 147, 149, 151, 155, 159, 163, 167, 169, 171, 173, 175, 177, 179, 181, 183,
    185, 187, 189, 191, 193, 195, 197, 199, 201, 203, 205, 207, 209, 215, 229, 231, 233, 234, 236, 238, 240, 242,
    244, 246, 248, 250, 252, 254, 256, 262, 276, 277, 278, 279, 285, 292, 298, 305, 306, 338
};

typedef struct
{
    MS_U8 data[340];
} IQ_HDR_CFG;

static char nameGAMA_16to12[5][48];

static const short unsigned int iq_GAMA_16to12_offset[6] = {0, 1, 31, 61, 93, 157};

typedef struct
{
    MS_U8 data[159];
} IQ_GAMA_16to12_CFG;

static char nameDPC[40][48];

static const short unsigned int iq_DPC_offset[41] = {
    0, 1, 2, 3, 4, 5, 6, 8, 10, 12, 14, 15, 17, 22, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 58, 68, 80, 90,
    100, 112, 113, 114, 115, 116, 117, 118, 123, 135, 147, 159
};

typedef struct
{
    MS_U8 data[161];
} IQ_DPC_CFG;

static char nameANTICT[9][48];

static const short unsigned int iq_ANTICT_offset[10] = {0, 1, 2, 3, 4, 5, 6, 8, 9, 24};

typedef struct
{
    MS_U8 data[26];
} IQ_ANTICT_CFG;

static char nameRGBIR[12][48];

static const short unsigned int iq_RGBIR_offset[13] = {0, 1, 2, 3, 4, 5, 6, 11, 23, 35, 47, 49, 50};

typedef struct
{
    MS_U8 data[52];
} IQ_RGBIR_CFG;

static char nameWDRLOC[124][48];

static const short unsigned int iq_WDRLOC_offset[125] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 22, 23, 25, 26, 27, 28, 29, 30, 31,
    32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 46, 50, 51, 53, 55, 63, 79, 95, 111, 112, 113, 114, 122, 123,
    133, 153, 154, 155, 156, 162, 164, 166, 168, 170, 171, 172, 180, 188, 189, 190, 192, 194, 195, 196, 197, 198,
    199, 200, 202, 203, 205, 207, 208, 210, 212, 213, 215, 227, 253, 279, 281, 293, 319, 345, 347, 359, 385, 411,
    442, 506, 537, 601, 603, 618, 650, 652, 664, 690, 692, 704, 730, 732, 744, 770, 836, 902, 904, 919, 951, 983,
    985, 993, 1011, 1029
};

typedef struct
{
    MS_U8 data[1031];
} IQ_WDRLOC_CFG;

static char nameDEFOG[8][48];

static const short unsigned int iq_DEFOG_offset[9] = {0, 1, 3, 5, 7, 9, 11, 17, 31};

typedef struct
{
    MS_U8 data[33];
} IQ_DEFOG_CFG;

static char nameSpikeNR[15][48];

static const short unsigned int iq_SpikeNR_offset[16] = {0, 1, 2, 3, 5, 6, 8, 9, 10, 11, 13, 23, 33, 45, 46, 61};

typedef struct
{
    MS_U8 data[63];
} IQ_SpikeNR_CFG;

static char nameDM[25][48];

static const short unsigned int iq_DM_offset[26] = {
    0, 1, 2, 3, 4, 5, 6, 8, 9, 10, 11, 19, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 41, 44
};

typedef struct
{
    MS_U8 data[46];
} IQ_DM_CFG;

static char nameCCM[7][48];

static const short unsigned int iq_CCM_offset[8] = {0, 1, 19, 21, 23, 25, 27, 59};

typedef struct
{
    MS_U8 data[61];
} IQ_CCM_CFG;

static char nameHSV[66][48];

static const short unsigned int iq_HSV_offset[67] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 35, 44, 52,
    60, 62, 63, 99, 117, 135, 153, 171, 179, 181, 182, 191, 192, 200, 208, 280, 281, 282, 291, 300, 308, 316,
    317, 319, 320, 322, 323, 325, 326, 327, 329, 330, 331, 333, 335, 353, 425
};

typedef struct
{
    MS_U8 data[427];
} IQ_HSV_CFG;

static char nameGAMA_C2A_ISP[6][48];

static const short unsigned int iq_GAMA_C2A_ISP_offset[7] = {0, 1, 513, 1025, 1537, 1538, 1540};

typedef struct
{
    MS_U8 data[1542];
} IQ_GAMA_C2A_ISP_CFG;

static char nameR2Y[3][48];

static const short unsigned int iq_R2Y_offset[4] = {0, 1, 19, 20};

typedef struct
{
    MS_U8 data[22];
} IQ_R2Y_CFG;

static char nameYEE[84][48];

static const short unsigned int iq_YEE_offset[85] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 47, 79, 80, 81, 82, 83, 84, 85, 89, 93, 97, 101, 102,
    120, 136, 145, 150, 151, 157, 165, 171, 178, 184, 191, 197, 211, 225, 231, 245, 259, 268, 277, 279, 288, 297,
    299, 301, 303, 305, 310, 316, 334, 352, 360, 366, 373, 380, 396, 397, 398, 414, 415, 416, 417, 418, 419, 420,
    427, 433, 457, 459, 461, 463, 465, 466, 472, 479, 497, 515
};

typedef struct
{
    MS_U8 data[517];
} IQ_YEE_CFG;

static char nameXNR[21][48];

static const short unsigned int iq_XNR_offset[22] = {0, 1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21, 22, 24, 25, 26, 27, 28, 29, 31, 32, 48};

typedef struct
{
    MS_U8 data[50];
} IQ_XNR_CFG;

static char nameSIIR[18][48];

static const short unsigned int iq_SIIR_offset[19] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 20, 28, 36, 44, 52, 68, 84};

typedef struct
{
    MS_U8 data[86];
} IQ_SIIR_CFG;

static char namePFC[28][48];

static const short unsigned int iq_PFC_offset[29] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 21, 34, 62, 90, 91, 100, 120, 140, 172,
    204
};

typedef struct
{
    MS_U8 data[206];
} IQ_PFC_CFG;

static char nameGNR[57][48];

static const short unsigned int iq_GNR_offset[58] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 17, 33, 41, 43, 45, 47, 49, 53, 54, 55, 71, 87, 103,
    107, 111, 127, 151, 153, 155, 157, 159, 167, 168, 169, 170, 175, 191, 207, 209, 210, 216, 217, 233, 240, 248,
    249, 251, 253, 261, 268, 276, 292
};

typedef struct
{
    MS_U8 data[294];
} IQ_GNR_CFG;

static char nameYEE1[56][48];

static const short unsigned int iq_YEE1_offset[57] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 42, 43, 44, 45, 49, 53, 69, 78, 83, 84, 90, 98, 107, 116, 118, 127, 136,
    138, 140, 142, 144, 149, 155, 161, 175, 189, 207, 225, 233, 239, 246, 253, 269, 285, 286, 287, 288, 289, 290,
    297, 303, 327, 329, 331, 333, 335
};

typedef struct
{
    MS_U8 data[337];
} IQ_YEE1_CFG;

static char nameDARK_SHADING[10][48];

static const short unsigned int iq_DARK_SHADING_offset[11] = {0, 1, 3, 5, 7, 9, 11, 13, 15, 17, 18};

typedef struct
{
    MS_U8 data[20];
} IQ_DARK_SHADING_CFG;

static char nameADJUV[10][48];

static const short unsigned int iq_ADJUV_offset[11] = {0, 1, 2, 3, 8, 13, 19, 25, 31, 37, 43};

typedef struct
{
    MS_U8 data[45];
} IQ_ADJUV_CFG;

static char nameYUVGAMA[10][48];

static const short unsigned int iq_YUVGAMA_offset[11] = {0, 1, 2, 3, 515, 771, 1027, 1028, 1030, 1032, 1034};

typedef struct
{
    MS_U8 data[1036];
} IQ_YUVGAMA_CFG;

static char nameYCUVM10[5][48];

static const short unsigned int iq_YCUVM10_offset[6] = {0, 1, 2, 3, 4, 8};

typedef struct
{
    MS_U8 data[10];
} IQ_YCUVM10_CFG;

static char nameCOLORTRANS[11][48];

static const short unsigned int iq_COLORTRANS_offset[12] = {0, 1, 2, 3, 21, 23, 25, 27, 29, 31, 33, 35};

typedef struct
{
    MS_U8 data[37];
} IQ_COLORTRANS_CFG;

static char nameYC_CT[16][48];

static const short unsigned int iq_YC_CT_offset[17] = {0, 1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23, 25, 27, 29, 31};

typedef struct
{
    MS_U8 data[33];
} IQ_YC_CT_CFG;

static char nameITP[31][48];

static const short unsigned int iq_ITP_offset[32] = {
    0, 62, 133, 151, 162, 174, 191, 282, 288, 329, 339, 352, 477, 486, 502, 528, 536, 603, 610, 614, 699, 721,
    740, 769, 827, 884, 895, 906, 917, 923, 935, 952
};

typedef struct
{
    MS_U8 data[954];
} IQ_ITP_CFG;

#endif
