#ifndef _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6C_INC_CAMALGO_IQ_STRUCT_H_
#define _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6C_INC_CAMALGO_IQ_STRUCT_H_

#include "../../../../drv/common/ispalgo_types.h"

typedef struct
{
    MS_U8 data[1];
} IQ_NR3D_P1_CFG;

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

static char nameINIT[92][48];

static short unsigned int iq_INIT_offset[93] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30,
    32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 54, 56, 58, 60, 62,
    64, 66, 68, 70, 72, 74, 76, 78, 80, 82, 84, 86, 88, 90, 92, 94,
    96, 104, 112, 118, 126, 134, 140, 152, 164, 172, 180, 192, 198, 200, 202, 204,
    206, 208, 210, 212, 214, 216, 218, 220, 222, 224, 226, 228, 230, 232, 234, 236,
    238, 240, 242, 244, 246, 248, 250, 256, 262, 264, 266, 268, 270,
};

typedef struct
{
    MS_U8 data[272];
} IQ_INIT_CFG;

static char nameDECOMP[61][48];

static short unsigned int iq_DECOMP_offset[62] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30,
    32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 54, 56, 58, 60, 62,
    64, 66, 68, 70, 72, 74, 76, 78, 80, 82, 84, 86, 88, 90, 92, 94,
    96, 98, 100, 102, 104, 106, 108, 110, 112, 114, 116, 118, 120, 122,
};

typedef struct
{
    MS_U8 data[124];
} IQ_DECOMP_CFG;

static char nameFPN[35][48];

static short unsigned int iq_FPN_offset[36];

typedef struct
{
    MS_U8 data[6706];
} IQ_FPN_CFG;

static char nameNR3D[68][48];

static short unsigned int iq_NR3D_offset[69] =
{
    0, 2, 4, 6, 8, 10, 14, 16, 18, 34, 36, 38, 40, 42, 58, 74,
    90, 98, 106, 108, 110, 112, 114, 116, 124, 132, 134, 136, 138, 140, 142, 144,
    146, 170, 194, 218, 242, 266, 290, 314, 338, 362, 386, 410, 434, 466, 478, 480,
    482, 484, 486, 488, 504, 528, 552, 576, 600, 624, 648, 672, 696, 720, 744, 768,
    792, 794, 796, 798, 800,
};

typedef struct
{
    MS_U8 data[802];
} IQ_NR3D_CFG;

static char nameOBC[10][48];

static short unsigned int iq_OBC_offset[11] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20,
};

typedef struct
{
    MS_U8 data[22];
} IQ_OBC_CFG;

static char nameOBC_P1[10][48];

static short unsigned int iq_OBC_P1_offset[11] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20,
};

typedef struct
{
    MS_U8 data[22];
} IQ_OBC_P1_CFG;

static char nameLSC[11][48];

static short unsigned int iq_LSC_offset[12] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 80, 144, 208,
};

typedef struct
{
    MS_U8 data[210];
} IQ_LSC_CFG;

static char nameALSC[16][48];

static short unsigned int iq_ALSC_offset[17] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 46, 72, 74, 992, 1910,
    2828,
};

typedef struct
{
    MS_U8 data[2830];
} IQ_ALSC_CFG;

static char nameHDR[90][48];

static short unsigned int iq_HDR_offset[91] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30,
    32, 34, 36, 38, 40, 72, 74, 76, 78, 80, 82, 84, 116, 122, 136, 142,
    156, 158, 160, 162, 164, 166, 168, 172, 176, 180, 184, 186, 188, 190, 192, 194,
    196, 198, 200, 202, 204, 206, 208, 210, 212, 214, 216, 218, 220, 222, 224, 226,
    232, 246, 248, 250, 252, 254, 256, 258, 260, 262, 264, 266, 268, 270, 272, 274,
    280, 294, 296, 298, 300, 306, 314, 320, 328, 330, 362,
};

typedef struct
{
    MS_U8 data[364];
} IQ_HDR_CFG;

static char nameGAMA_16to12[5][48];

static short unsigned int iq_GAMA_16to12_offset[6] =
{
    0, 2, 32, 62, 94, 158,
};

typedef struct
{
    MS_U8 data[160];
} IQ_GAMA_16to12_CFG;

static char nameDPC[40][48];

static short unsigned int iq_DPC_offset[41] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 30, 36, 38,
    40, 42, 44, 46, 48, 50, 52, 54, 56, 66, 76, 88, 98, 108, 120, 122,
    124, 126, 128, 130, 132, 138, 150, 162, 174,
};

typedef struct
{
    MS_U8 data[176];
} IQ_DPC_CFG;

static char nameANTICT[8][48];

static short unsigned int iq_ANTICT_offset[9] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 30,
};

typedef struct
{
    MS_U8 data[32];
} IQ_ANTICT_CFG;

static char nameRGBIR[13][48];

static short unsigned int iq_RGBIR_offset[14] =
{
    0, 2, 4, 6, 8, 10, 12, 18, 24, 36, 48, 60, 62, 64,
};

typedef struct
{
    MS_U8 data[66];
} IQ_RGBIR_CFG;

static char nameGAMA_12to16[5][48];

static short unsigned int iq_GAMA_12to16_offset[6];

typedef struct
{
    MS_U8 data[160];
} IQ_GAMA_12to16_CFG;

static char nameWDRLOC[93][48];

static short unsigned int iq_WDRLOC_offset[94] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30,
    32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 54, 56, 58, 60, 62,
    66, 70, 72, 74, 76, 84, 100, 116, 118, 120, 126, 128, 130, 132, 134, 136,
    138, 140, 148, 156, 158, 160, 162, 164, 166, 168, 170, 172, 174, 176, 178, 180,
    192, 218, 244, 246, 258, 284, 310, 312, 324, 350, 376, 408, 472, 504, 568, 634,
    636, 648, 674, 676, 688, 714, 780, 846, 912, 978, 980, 988, 1006, 1024,
};

typedef struct
{
    MS_U8 data[1026];
} IQ_WDRLOC_CFG;

static char nameSpikeNR[15][48];

static short unsigned int iq_SpikeNR_offset[16] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 30, 40, 52, 54, 70,
};

typedef struct
{
    MS_U8 data[72];
} IQ_SpikeNR_CFG;

static char nameSDC[7][48];

static short unsigned int iq_SDC_offset[8] =
{
    0, 2, 4, 6, 8, 10, 12, 1036,
};

typedef struct
{
    MS_U8 data[1038];
} IQ_SDC_CFG;

static char nameDM[33][48];

static short unsigned int iq_DM_offset[34] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 36,
    44, 52, 60, 68, 76, 78, 80, 82, 84, 86, 88, 90, 92, 94, 96, 98,
    102, 106,
};

typedef struct
{
    MS_U8 data[108];
} IQ_DM_CFG;

static char nameCCM[4][48];

static short unsigned int iq_CCM_offset[5] =
{
    0, 2, 20, 22, 54,
};

typedef struct
{
    MS_U8 data[56];
} IQ_CCM_CFG;

static char nameHSV[66][48];

static short unsigned int iq_HSV_offset[67] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30,
    32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 62, 72, 80, 88, 90,
    92, 128, 146, 164, 182, 200, 208, 210, 212, 222, 224, 232, 240, 312, 314, 316,
    326, 336, 344, 352, 354, 356, 358, 360, 362, 364, 366, 368, 370, 372, 374, 376,
    378, 396, 468,
};

typedef struct
{
    MS_U8 data[470];
} IQ_HSV_CFG;

static char nameGAMA_C2A_ISP[6][48];

static short unsigned int iq_GAMA_C2A_ISP_offset[7] =
{
    0, 2, 514, 1026, 1538, 1540, 1542,
};

typedef struct
{
    MS_U8 data[1544];
} IQ_GAMA_C2A_ISP_CFG;

static char nameR2Y[3][48];

static short unsigned int iq_R2Y_offset[4] =
{
    0, 2, 20, 22,
};

typedef struct
{
    MS_U8 data[24];
} IQ_R2Y_CFG;

static char nameYEE[100][48];

static short unsigned int iq_YEE_offset[101] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30,
    32, 34, 36, 38, 40, 42, 44, 46, 78, 110, 112, 114, 116, 118, 120, 122,
    126, 130, 134, 138, 140, 158, 174, 206, 216, 222, 224, 230, 238, 244, 252, 258,
    266, 272, 280, 286, 300, 314, 320, 334, 348, 358, 368, 370, 380, 390, 392, 394,
    396, 398, 404, 410, 416, 430, 444, 462, 480, 488, 494, 502, 510, 526, 528, 530,
    546, 554, 562, 568, 576, 578, 580, 582, 584, 592, 598, 622, 624, 626, 628, 630,
    632, 638, 646, 664, 682,
};

typedef struct
{
    MS_U8 data[684];
} IQ_YEE_CFG;

static char nameXNR[21][48];

static short unsigned int iq_XNR_offset[22] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30,
    32, 34, 36, 38, 40, 56,
};

typedef struct
{
    MS_U8 data[58];
} IQ_XNR_CFG;

static char nameSIIR[18][48];

static short unsigned int iq_SIIR_offset[19] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 30, 38, 46, 54,
    62, 78, 94,
};

typedef struct
{
    MS_U8 data[96];
} IQ_SIIR_CFG;

static char namePFC[19][48];

static short unsigned int iq_PFC_offset[20] =
{
    0, 2, 4, 6, 8, 10, 14, 18, 32, 40, 48, 56, 64, 72, 80, 82,
    84, 86, 88, 90,
};

typedef struct
{
    MS_U8 data[92];
} IQ_PFC_CFG;

static char nameGNR[48][48];

static short unsigned int iq_GNR_offset[49] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30,
    46, 54, 56, 58, 60, 62, 66, 68, 84, 100, 116, 120, 124, 140, 156, 180,
    182, 184, 186, 188, 196, 198, 200, 202, 208, 224, 240, 242, 244, 250, 266, 274,
    282,
};

typedef struct
{
    MS_U8 data[284];
} IQ_GNR_CFG;

static char nameYEE1[63][48];

static short unsigned int iq_YEE1_offset[64] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 56, 58, 60,
    62, 66, 70, 86, 118, 128, 134, 136, 142, 150, 156, 164, 174, 184, 186, 196,
    206, 208, 210, 212, 214, 220, 226, 232, 246, 260, 278, 296, 304, 310, 318, 326,
    342, 358, 366, 374, 380, 388, 390, 392, 394, 402, 408, 432, 434, 436, 438, 440,
};

typedef struct
{
    MS_U8 data[442];
} IQ_YEE1_CFG;

static char nameDARK_SHADING[10][48];

static short unsigned int iq_DARK_SHADING_offset[11] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20,
};

typedef struct
{
    MS_U8 data[22];
} IQ_DARK_SHADING_CFG;

static char nameADJUV[17][48];

static short unsigned int iq_ADJUV_offset[18] =
{
    0, 2, 4, 6, 8, 10, 12, 18, 24, 30, 36, 42, 48, 54, 60, 66,
    72, 78,
};

typedef struct
{
    MS_U8 data[80];
} IQ_ADJUV_CFG;

static char nameYUVGAMA[9][48];

static short unsigned int iq_YUVGAMA_offset[10] =
{
    0, 2, 4, 516, 772, 1028, 1030, 1032, 1034, 1036,
};

typedef struct
{
    MS_U8 data[1038];
} IQ_YUVGAMA_CFG;

static char nameYCUVM10[5][48];

static short unsigned int iq_YCUVM10_offset[6] =
{
    0, 2, 4, 6, 8, 12,
};

typedef struct
{
    MS_U8 data[14];
} IQ_YCUVM10_CFG;

static char nameCOLORTRANS[11][48];

static short unsigned int iq_COLORTRANS_offset[12] =
{
    0, 2, 4, 6, 24, 26, 28, 30, 32, 34, 36, 38,
};

typedef struct
{
    MS_U8 data[40];
} IQ_COLORTRANS_CFG;

static char nameYC_CT[16][48];

static short unsigned int iq_YC_CT_offset[17] =
{
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30,
    32,
};

typedef struct
{
    MS_U8 data[34];
} IQ_YC_CT_CFG;

typedef enum
{
    IQ_ITP_DECOMP = 0,
    IQ_ITP_FPN = 1,
    IQ_ITP_NR3D = 2,
    IQ_ITP_OBC = 3,
    IQ_ITP_OBC_P1 = 4,
    IQ_ITP_LSC = 5,
    IQ_ITP_ALSC = 6,
    IQ_ITP_HDR = 7,
    IQ_ITP_GAMA_16to12 = 8,
    IQ_ITP_DPC = 9,
    IQ_ITP_ANTICT = 10,
    IQ_ITP_RGBIR = 11,
    IQ_ITP_GAMA_12to16 = 12,
    IQ_ITP_WDRLOC = 13,
    IQ_ITP_SpikeNR = 14,
    IQ_ITP_SDC = 15,
    IQ_ITP_DM = 16,
    IQ_ITP_CCM = 17,
    IQ_ITP_HSV = 18,
    IQ_ITP_GAMA_C2A_ISP = 19,
    IQ_ITP_R2Y = 20,
    IQ_ITP_YEE = 21,
    IQ_ITP_XNR = 22,
    IQ_ITP_SIIR = 23,
    IQ_ITP_PFC = 24,
    IQ_ITP_GNR = 25,
    IQ_ITP_YEE1 = 26,
    IQ_ITP_DARK_SHADING = 27,
    IQ_ITP_ADJUV = 28,
    IQ_ITP_YUVGAMA = 29,
    IQ_ITP_YCUVM10 = 30,
    IQ_ITP_COLORTRANS = 31,
    IQ_ITP_YC_CT = 32,
    IQ_ITP_END = 33,
    IQ_ITP_END_SIZE = 986,
} IQ_ITP_NAME;

static char nameITP[33][48];

static short unsigned int iq_ITP_offset[34] =
{
    0, 62, 98, 168, 180, 192, 204, 222, 314, 320, 362, 372, 386, 392, 486, 502,
    510, 544, 550, 618, 626, 630, 732, 754, 774, 794, 844, 908, 920, 938, 948, 954,
    966, 984,
};

typedef struct
{
    MS_U8 data[986];
} IQ_ITP_CFG;

#endif
