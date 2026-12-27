#ifndef _IQ_STRUCT_H_
#define _IQ_STRUCT_H_


#include "ispalgo_types.h"
#include "mhal_common.h"

typedef struct
{
    MS_U8 data[1];
} IQ_NR3D_P1_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_GAMA_16TO16_ISP_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_GAMA_16TO12_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_GAMA_12TO16_CFG;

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
} IQ_OBC_P2_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_SDC_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_RGBIR_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_FPN_P1_CFG;

static const short unsigned int g_iqInitOffset[92] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39,
    40, 41, 42, 43, 44, 45, 46, 47, 55, 63, 68, 76, 84, 89, 101, 113, 121, 129, 141, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159,
    160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 177, 182, 183, 184, 185, 186,
};

typedef struct
{
    MS_U8 data[188];
} IQ_INIT_CFG;

static const short unsigned int g_iqAibnrOffset[42] = {
    0, 1, 2, 3, 4, 19, 26, 34, 66, 98, 105, 121, 122, 130, 138, 146, 162, 178, 179, 187, 195, 203, 219, 235, 243, 250, 266, 267, 268, 269, 271, 273, 274,
    275, 279, 283, 284, 285, 286, 287, 288, 290,
};

typedef struct
{
    MS_U8 data[292];
} IQ_AIBNR_CFG;

static const short unsigned int g_iqDecompOffset[6] = {0, 1, 31, 91, 123, 139};

typedef struct
{
    MS_U8 data[141];
} IQ_DECOMP_CFG;

static const short unsigned int g_iqDecompP1Offset[6] = {0, 1, 31, 61, 125, 126};

typedef struct
{
    MS_U8 data[128];
} IQ_DECOMP_P1_CFG;

static const short unsigned int g_iqFpnOffset[36] = {0, 1, 2, 3, 4, 6, 8, 9, 10, 11, 13, 15, 16, 17, 43, 69, 70, 71, 72, 74, 75, 76, 78, 79, 80, 82, 83, 84, 86, 87, 88, 89, 1007, 1925, 2843, 0x1a1b};

typedef struct
{
    MS_U8 data[6685];
} IQ_FPN_CFG;

static const short unsigned int g_iqNr3dOffset[107] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 20, 23, 24, 25, 26, 27, 28, 29, 32, 64, 65, 81, 96, 98, 100, 102, 104, 105, 106, 107, 109, 111, 112, 114,
    115, 139, 163, 187, 211, 235, 259, 275, 291, 307, 323, 339, 355, 379, 403, 427, 451, 475, 499, 515, 518, 521, 522, 525, 528, 529, 540, 544, 549, 554,
    559, 564, 565, 568, 640, 675, 676, 677, 678, 679, 680, 696, 697, 698, 728, 758, 790, 822, 852, 882, 914, 946, 970, 994, 1018, 1042, 1066, 1090, 1114,
    1138, 1162, 1186, 1210, 1234, 1235, 1237, 1238, 1240, 1241, 1242,
};

typedef struct
{
    MS_U8 data[1244];
} IQ_NR3D_CFG;

static const short unsigned int g_iqDobcOffset[18] = {0, 1, 2, 3, 7, 11, 15, 19, 21, 23, 25, 27, 59, 91, 123, 130, 137, 144};

typedef struct
{
    MS_U8 data[146];
} IQ_DOBC_CFG;

static const short unsigned int g_iqOgoOffset[15] = {0, 1, 2, 4, 6, 8, 10, 14, 18, 22, 26, 30, 34, 38, 42};

typedef struct
{
    MS_U8 data[44];
} IQ_OGO_CFG;

static const short unsigned int g_iqObcP1Offset[11] = {0, 1, 2, 4, 6, 8, 10, 12, 14, 16, 18};

typedef struct
{
    MS_U8 data[20];
} IQ_OBC_P1_CFG;

static const short unsigned int g_iqLscOffset[12] = {0, 1, 2, 4, 6, 7, 8, 10, 12, 76, 140, 204};

typedef struct
{
    MS_U8 data[206];
} IQ_LSC_CFG;

static const short unsigned int g_iqAlscOffset[17] = {0, 1, 2, 3, 5, 7, 8, 9, 10, 12, 14, 40, 66, 68, 986, 1904, 2822};

typedef struct
{
    MS_U8 data[2824];
} IQ_ALSC_CFG;

static const short unsigned int g_iqHdrOffset[95] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 13, 17, 18, 19, 21, 22, 23, 25, 29, 33, 34, 35, 67, 68, 69, 70, 72, 74, 76, 108, 114, 128, 134, 148, 150, 154, 158, 162,
    166, 168, 172, 176, 180, 184, 186, 188, 190, 192, 194, 196, 198, 200, 216, 218, 220, 222, 224, 226, 228, 230, 232, 240, 242, 244, 246, 252, 266, 268,
    270, 271, 273, 275, 277, 279, 281, 283, 285, 287, 289, 291, 293, 299, 313, 315, 316, 317, 318, 319, 320, 326, 333, 339, 346, 347, 379,
};

typedef struct
{
    MS_U8 data[381];
} IQ_HDR_CFG;

static const short unsigned int g_iqLogOffset[9] = {0, 1, 2, 74, 109, 253, 288, 291, 294};

typedef struct
{
    MS_U8 data[296];
} IQ_LOG_CFG;

static const short unsigned int g_iqDpcOffset[32] = {0, 1, 2, 3, 4, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23, 25, 35, 45, 57, 67, 77, 89, 96, 112, 113, 114, 115, 116, 117, 122, 134, 146};

typedef struct
{
    MS_U8 data[148];
} IQ_DPC_CFG;

static const short unsigned int g_iqAntictOffset[17] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 12, 14, 15, 30, 31, 46};

typedef struct
{
    MS_U8 data[48];
} IQ_ANTICT_CFG;

static const short unsigned int g_iqWdrlocOffset[133] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 22, 23, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 38, 39, 40, 41, 42,
    43, 44, 48, 52, 53, 54, 55, 56, 57, 65, 81, 97, 98, 108, 128, 129, 130, 131, 137, 138, 139, 141, 143, 144, 145, 147, 149, 151, 153, 154, 155, 163, 171,
    172, 173, 175, 177, 178, 179, 180, 181, 182, 183, 185, 186, 188, 190, 191, 193, 195, 196, 197, 198, 200, 202, 203, 204, 205, 206, 208, 210, 211, 212,
    214, 226, 252, 278, 304, 330, 356, 382, 445, 573, 636, 764, 766, 781, 813, 815, 827, 853, 855, 867, 893, 895, 907, 933, 1065, 1131, 1133, 1148, 1180,
    1212,
};

typedef struct
{
    MS_U8 data[1214];
} IQ_WDRLOC_CFG;

static const short unsigned int g_iqDefogOffset[9] = {0, 1, 3, 5, 7, 9, 11, 17, 31};

typedef struct
{
    MS_U8 data[33];
} IQ_DEFOG_CFG;

static const short unsigned int g_iqSpikenrOffset[15] = {0, 1, 2, 3, 4, 15, 39, 63, 64, 79, 95, 96, 97, 98, 122};

typedef struct
{
    MS_U8 data[124];
} IQ_SPIKENR_CFG;

static const short unsigned int g_iqDmOffset[33] = {0, 1, 2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 14, 22, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 44, 47, 55, 71, 79, 95};

typedef struct
{
    MS_U8 data[97];
} IQ_DM_CFG;

static const short unsigned int g_iqCcmOffset[8] = {0, 1, 19, 21, 23, 25, 27, 59};

typedef struct
{
    MS_U8 data[61];
} IQ_CCM_CFG;

static const short unsigned int g_iqHsvOffset[24] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 44, 80, 88, 97, 169, 177, 186, 258, 330, 338, 342, 346, 348, 352, 354};

typedef struct
{
    MS_U8 data[356];
} IQ_HSV_CFG;

static const short unsigned int g_iqGamac2aispOffset[8] = {0, 1, 2, 514, 1026, 1538, 1539, 1541};

typedef struct
{
    MS_U8 data[1543];
} IQ_GAMA_C2A_ISP_CFG;

static const short unsigned int g_iqR2yOffset[4] = {0, 1, 19, 20};

typedef struct
{
    MS_U8 data[22];
} IQ_R2Y_CFG;

static const short unsigned int g_iqYeeOffset[68] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 43, 75, 76, 77, 78, 79, 80, 81, 85, 89, 93, 97, 98, 116, 132, 141, 147, 154, 161, 167, 181, 195, 209, 223, 232,
    241, 243, 252, 261, 279, 297, 305, 311, 318, 325, 341, 342, 343, 344, 360, 376, 385, 386, 387, 388, 389, 396, 402, 426, 428, 430, 432, 434, 435, 441,
    448,
};

typedef struct
{
    MS_U8 data[450];
} IQ_YEE_CFG;

static const short unsigned int g_iqXnrOffset[22] = {0, 1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21, 22, 24, 25, 26, 27, 28, 29, 31, 32, 48};

typedef struct
{
    MS_U8 data[50];
} IQ_XNR_CFG;

static const short unsigned int g_iqSiirOffset[19] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 20, 28, 36, 44, 52, 68, 84};

typedef struct
{
    MS_U8 data[86];
} IQ_SIIR_CFG;

static const short unsigned int g_iqPfcOffset[29] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 21, 33, 59, 85, 87, 95, 113, 131, 163, 195};

typedef struct
{
    MS_U8 data[197];
} IQ_PFC_CFG;

static const short unsigned int g_iqGnrOffset[82] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 17, 18, 19, 35, 43, 45, 47, 49, 51, 55, 56, 57, 73, 89, 105, 109, 113, 129, 153, 155, 157, 159,
    161, 162, 163, 164, 169, 185, 189, 190, 196, 212, 219, 227, 228, 229, 230, 231, 247, 248, 249, 251, 252, 254, 270, 278, 294, 295, 296, 297, 299, 300,
    301, 303, 304, 305, 306, 308, 309, 310, 312, 313, 314, 316, 324, 340,
};

typedef struct
{
    MS_U8 data[342];
} IQ_GNR_CFG;

static const short unsigned int g_iqYee1Offset[51] = {
    0, 1, 2, 3, 4, 5, 6, 7, 39, 40, 41, 42, 46, 50, 66, 75, 76, 82, 91, 100, 102, 111, 120, 122, 124, 126, 128, 133, 139, 145, 159, 173, 191, 209, 217,
    223, 230, 237, 253, 254, 270, 271, 272, 273, 280, 286, 310, 312, 314, 316, 318,
};

typedef struct
{
    MS_U8 data[320];
} IQ_YEE1_CFG;

static const short unsigned int g_iqDarkshadingOffset[11] = {0, 1, 3, 5, 7, 9, 11, 13, 15, 17, 18};

typedef struct
{
    MS_U8 data[20];
} IQ_DARK_SHADING_CFG;

static const short unsigned int g_iqAdjuvOffset[11] = {0, 1, 2, 3, 8, 13, 19, 25, 31, 37, 43};

typedef struct
{
    MS_U8 data[45];
} IQ_ADJUV_CFG;

static const short unsigned int g_iqYuvgamaOffset[10] = {0, 1, 2, 514, 770, 1026, 1027, 1029, 1031, 1033};

typedef struct
{
    MS_U8 data[1035];
} IQ_YUVGAMA_CFG;

static const short unsigned int g_iqYcuvm10Offset[6] = {0, 1, 2, 3, 4, 8};

typedef struct
{
    MS_U8 data[10];
} IQ_YCUVM10_CFG;

static const short unsigned int g_iqColortransOffset[12] = {0, 1, 2, 3, 21, 23, 25, 27, 29, 31, 33, 35};

typedef struct
{
    MS_U8 data[37];
} IQ_COLORTRANS_CFG;

static const short unsigned int g_iqYcctOffset[17] = {0, 1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23, 25, 27, 29, 31};

typedef struct
{
    MS_U8 data[33];
} IQ_YC_CT_CFG;

static const short unsigned int g_iqItpOffset[35] = {
    0, 42, 48, 54, 90, 197, 215, 230, 241, 253, 270, 365, 374, 406, 423, 556, 565, 580, 609, 617, 641, 649, 653, 721, 743, 762, 791, 873, 924, 935, 946,
    956, 962, 974, 991,
};

typedef struct
{
    MS_U8 data[993];
} IQ_ITP_CFG;

#endif
