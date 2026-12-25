#ifndef _IMPL_ISP_HAL_COMMON_IFADO_IQ_STRUCT_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_IQ_STRUCT_H_

#include "../../../common/hal_common/mhal_common.h"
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

typedef struct
{
    MS_U8 data[236];
} IQ_INIT_CFG;

typedef struct
{
    MS_U8 data[122];
} IQ_DECOMP_CFG;

typedef struct
{
    MS_U8 data[654];
} IQ_NR3D_CFG;

typedef struct
{
    MS_U8 data[90];
} IQ_DOBC_CFG;

typedef struct
{
    MS_U8 data[206];
} IQ_LSC_CFG;

typedef struct
{
    MS_U8 data[2824];
} IQ_ALSC_CFG;

typedef struct
{
    MS_U8 data[159];
} IQ_GAMA_16to12_CFG;

typedef struct
{
    MS_U8 data[148];
} IQ_DPC_CFG;

typedef struct
{
    MS_U8 data[26];
} IQ_ANTICT_CFG;

typedef struct
{
    MS_U8 data[623];
} IQ_WDRLOC_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_DEFOG_CFG;

typedef struct
{
    MS_U8 data[124];
} IQ_SpikeNR_CFG;

typedef struct
{
    MS_U8 data[72];
} IQ_DM_CFG;

typedef struct
{
    MS_U8 data[61];
} IQ_CCM_CFG;

typedef struct
{
    MS_U8 data[51];
} IQ_HSV_CFG;

typedef struct
{
    MS_U8 data[1542];
} IQ_GAMA_C2A_ISP_CFG;

typedef struct
{
    MS_U8 data[22];
} IQ_R2Y_CFG;

typedef struct
{
    MS_U8 data[497];
} IQ_YEE_CFG;

typedef struct
{
    MS_U8 data[50];
} IQ_XNR_CFG;

typedef struct
{
    MS_U8 data[86];
} IQ_SIIR_CFG;

typedef struct
{
    MS_U8 data[207];
} IQ_PFC_CFG;

typedef struct
{
    MS_U8 data[281];
} IQ_GNR_CFG;

typedef struct
{
    MS_U8 data[324];
} IQ_YEE1_CFG;

typedef struct
{
    MS_U8 data[20];
} IQ_DARK_SHADING_CFG;

typedef struct
{
    MS_U8 data[45];
} IQ_ADJUV_CFG;

typedef struct
{
    MS_U8 data[1035];
} IQ_YUVGAMA_CFG;

typedef struct
{
    MS_U8 data[10];
} IQ_YCUVM10_CFG;

typedef struct
{
    MS_U8 data[37];
} IQ_COLORTRANS_CFG;

typedef struct
{
    MS_U8 data[33];
} IQ_YC_CT_CFG;

typedef struct
{
    MS_U8 data[683];
} IQ_ITP_CFG;

static const MS_U16 iq_INIT_offset[105] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 17,
    20, 22, 24, 25, 27, 28, 29, 30, 38, 46, 54, 62, 63, 64, 65, 66,
    67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82,
    83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 103, 111, 116,
    124, 132, 137, 149, 161, 169, 177, 189, 194, 195, 196, 197, 198, 199, 200, 201,
    202, 203, 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215, 216, 217,
    218, 219, 220, 225, 230, 231, 232, 233, 234,
};

static const MS_U16 iq_DECOMP_offset[62] = {
    0, 1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23, 25, 27, 29,
    31, 33, 35, 37, 39, 41, 43, 45, 47, 49, 51, 53, 55, 57, 59, 61,
    63, 65, 67, 69, 71, 73, 75, 77, 79, 81, 83, 85, 87, 89, 91, 93,
    95, 97, 99, 101, 103, 105, 107, 109, 111, 113, 115, 117, 119, 120,
};

static const MS_U16 iq_NR3D_offset[67] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 16, 17, 49,
    50, 66, 81, 82, 84, 85, 87, 89, 90, 92, 94, 96, 98, 100, 108, 116,
    117, 141, 165, 189, 213, 237, 261, 277, 293, 309, 325, 349, 373, 397, 421, 445,
    469, 480, 481, 482, 483, 484, 485, 501, 525, 549, 573, 597, 621, 645, 646, 648,
    649, 651, 652,
};

static const MS_U16 iq_DOBC_offset[18] = {
    0, 1, 2, 3, 5, 7, 9, 11, 13, 15, 17, 19, 35, 51, 67, 74,
    81, 88,
};

static const MS_U16 iq_LSC_offset[12] = {
    0, 1, 2, 4, 6, 7, 8, 10, 12, 76, 140, 204,
};

static const MS_U16 iq_ALSC_offset[17] = {
    0, 1, 2, 3, 5, 7, 8, 9, 10, 12, 14, 40, 66, 68, 986, 1904,
    2822,
};

static const MS_U16 iq_GAMA_16to12_offset[6] = {
    0, 1, 31, 61, 93, 157,
};

static const MS_U16 iq_DPC_offset[32] = {
    0, 1, 2, 3, 4, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23, 25,
    35, 45, 57, 67, 77, 89, 96, 112, 113, 114, 115, 116, 117, 122, 134, 146,
};

static const MS_U16 iq_ANTICT_offset[10] = {
    0, 1, 2, 3, 4, 5, 6, 8, 9, 24,
};

static const MS_U16 iq_WDRLOC_offset[75] = {
    0, 1, 2, 3, 4, 5, 6, 8, 10, 11, 12, 13, 29, 45, 46, 47,
    48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 59, 60, 62, 64, 65, 66,
    68, 70, 72, 73, 74, 75, 76, 77, 78, 79, 80, 82, 84, 85, 87, 89,
    90, 91, 93, 100, 116, 147, 211, 213, 228, 260, 326, 392, 394, 406, 432, 458,
    460, 472, 498, 524, 526, 538, 564, 590, 591, 601, 621,
};

static const MS_U16 iq_SpikeNR_offset[15] = {
    0, 1, 2, 3, 4, 15, 39, 63, 64, 79, 95, 96, 97, 98, 122,
};

static const MS_U16 iq_DM_offset[30] = {
    0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13, 21, 37, 45,
    53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 67, 70,
};

static const MS_U16 iq_CCM_offset[8] = {
    0, 1, 19, 21, 23, 25, 27, 59,
};

static const MS_U16 iq_HSV_offset[4] = {
    0, 1, 25, 49,
};

static const MS_U16 iq_GAMA_C2A_ISP_offset[7] = {
    0, 1, 513, 1025, 1537, 1538, 1540,
};

static const MS_U16 iq_R2Y_offset[4] = {
    0, 1, 19, 20,
};

static const MS_U16 iq_YEE_offset[71] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 43, 75, 76, 77,
    78, 79, 80, 81, 85, 89, 93, 97, 98, 116, 132, 141, 147, 154, 160, 167,
    173, 187, 201, 207, 221, 235, 244, 253, 255, 264, 273, 291, 309, 317, 323, 330,
    337, 353, 354, 355, 371, 387, 396, 397, 398, 399, 400, 407, 413, 437, 439, 441,
    443, 445, 446, 452, 459, 477, 495,
};

static const MS_U16 iq_XNR_offset[22] = {
    0, 1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21, 22, 24, 25, 26,
    27, 28, 29, 31, 32, 48,
};

static const MS_U16 iq_SIIR_offset[19] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 20, 28, 36, 44,
    52, 68, 84,
};

static const MS_U16 iq_PFC_offset[30] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16,
    17, 18, 19, 20, 22, 35, 63, 91, 92, 101, 121, 141, 173, 205,
};

static const MS_U16 iq_GNR_offset[54] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 16,
    32, 40, 42, 44, 46, 48, 52, 53, 54, 70, 86, 102, 106, 110, 126, 150,
    152, 154, 156, 158, 159, 160, 161, 166, 182, 198, 200, 201, 207, 208, 209, 225,
    232, 240, 248, 255, 263, 279,
};

static const MS_U16 iq_YEE1_offset[51] = {
    0, 1, 2, 3, 4, 5, 6, 7, 39, 40, 41, 42, 46, 50, 66, 75,
    80, 81, 87, 96, 105, 107, 116, 125, 127, 129, 131, 133, 138, 144, 150, 164,
    178, 196, 214, 222, 228, 235, 242, 258, 274, 275, 276, 277, 284, 290, 314, 316,
    318, 320, 322,
};

static const MS_U16 iq_DARK_SHADING_offset[11] = {
    0, 1, 3, 5, 7, 9, 11, 13, 15, 17, 18,
};

static const MS_U16 iq_ADJUV_offset[11] = {
    0, 1, 2, 3, 8, 13, 19, 25, 31, 37, 43,
};

static const MS_U16 iq_YUVGAMA_offset[10] = {
    0, 1, 2, 514, 770, 1026, 1027, 1029, 1031, 1033,
};

static const MS_U16 iq_YCUVM10_offset[6] = {
    0, 1, 2, 3, 4, 8,
};

static const MS_U16 iq_COLORTRANS_offset[12] = {
    0, 1, 2, 3, 21, 23, 25, 27, 29, 31, 33, 35,
};

static const MS_U16 iq_YC_CT_offset[17] = {
    0, 1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23, 25, 27, 29,
    31,
};

static const MS_U16 iq_ITP_offset[28] = {
    0, 62, 129, 147, 159, 176, 182, 214, 224, 299, 314, 344, 352, 356, 363, 367,
    438, 460, 479, 509, 563, 614, 625, 636, 646, 652, 664, 681,
};

#endif
