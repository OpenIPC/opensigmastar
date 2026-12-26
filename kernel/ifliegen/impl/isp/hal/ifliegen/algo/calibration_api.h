#ifndef _CALIBRATION_API_H_
#define _CALIBRATION_API_H_


#include "ispalgo_types.h"

typedef unsigned char U8;

typedef short unsigned int U16;

typedef unsigned int U32;

typedef int S32;

typedef struct
{
    U32 u4Version;
    U32 u4DataSize;
    U32 u4CheckSum;
    U32 u4Rsvd[2];
} ISP_CALI_HEADER;

typedef enum
{
    E_OBC_CALI_OK = 0,
    E_OBC_CALI_NG = 1,
} OBC_CALI_ERROR;

typedef struct
{
    U16 u2R;
    U16 u2Gr;
    U16 u2Gb;
    U16 u2B;
} OBC_CALI_INFO;

typedef struct
{
    OBC_CALI_ERROR eRet;
    U8 bAutoAssign;
    U16 u2Target;
    U16 u2Weight[9];
    U32 u4CaliGain;
} OBC_CALI_CTRL;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    OBC_CALI_CTRL param;
    OBC_CALI_INFO result[16];
} OBC_CALI_DATA_V3;

typedef enum
{
    E_AWB_CALI_OK = 0,
    E_AWB_CALI_NG = 1,
} AWB_UNIT_CALI_ERROR;

typedef enum
{
    E_AWB_UNIT_CALIB_GOLDEN_H = 0,
    E_AWB_UNIT_CALIB_GOLDEN_L = 1,
    E_AWB_UNIT_CALIB_H = 2,
    E_AWB_UNIT_CALIB_L = 3,
    E_AWB_UNIT_CALIB_VERIFY = 4,
    E_AWB_UNIT_CALIB_NUM = 5,
} AWB_UNIT_CALIB_STATE;

typedef struct
{
    U16 u2AvgR;
    U16 u2AvgG;
    U16 u2AvgB;
} AWB_CALI_UNIT_AVG;

typedef struct
{
    AWB_UNIT_CALI_ERROR eRet;
    AWB_UNIT_CALIB_STATE eCaliState;
    U8 uBrightnessCaliMode;
    U32 u4CT;
    OBC_CALI_INFO tObcInfo;
} AWB_CALI_CTRL;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    AWB_CALI_CTRL param;
    AWB_CALI_UNIT_AVG sGolden;
    AWB_CALI_UNIT_AVG sModule;
} AWB_CALI_DATA_V6;

typedef struct
{
    MS_U16 u2AvgR;
    MS_U16 u2AvgG;
    MS_U16 u2AvgB;
} AWB_UNIT_CALIB_AVG_S;

typedef struct
{
    MS_U8 uBrightnessCaliMode;
    MS_U32 u4CT;
    AWB_UNIT_CALIB_AVG_S sGolden;
    AWB_UNIT_CALIB_AVG_S sModule;
} AWB_UNIT_CALIB_ATTR_V2_S;

typedef enum
{
    E_LSC_CALI_OK = 0,
    E_LSC_CALI_NG = 1,
} LSC_CALI_ERROR;

typedef struct
{
    U8 uFlag;
    U8 uIntervalShift;
    U8 uOutOrientation;
    U16 u2OutCenterX;
    U16 u2OutCenterY;
    U16 u2CCT;
    U16 **u2Tbl;
} LSC_CALI_INFO_V5;

typedef struct
{
    LSC_CALI_ERROR eRet;
    U8 uTid;
    U8 uCCTNum;
    U8 uTableSize;
    U8 uDumpLSC;
    U8 uSegmentLength;
    U8 uRatioTbl[32];
    U8 uEnableFindCenter;
    U8 uInOrientation;
    U16 u2InCenterX;
    U16 u2InCenterY;
    U16 u2ColorTemp;
    OBC_CALI_INFO tObcInfo;
} LSC_CALI_CTRL;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    LSC_CALI_CTRL *param;
    LSC_CALI_INFO_V5 *result;
} LSC_CALI_DATA_V5;

typedef enum
{
    E_ALSC_CALI_OK = 0,
    E_ALSC_CALI_NG = 1,
} ALSC_CALI_ERROR;

typedef struct
{
    U8 uFlag;
    U16 u2CCT;
    U16 **u2Tbl;
    U8 *uDelLUT[2];
} ALSC_CALI_INFO_V5;

typedef struct
{
    ALSC_CALI_ERROR eRet;
    U8 uTid;
    U8 uCCTNum;
    U8 uGridX;
    U8 uGridY;
    U8 uRatioTbl[32];
    U16 u2ColorTemp;
    OBC_CALI_INFO tObcInfo;
} ALSC_CALI_CTRL;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    ALSC_CALI_CTRL *param;
    ALSC_CALI_INFO_V5 *result;
} ALSC_CALI_DATA_V5;

typedef struct
{
    U8 uNodeNumber;
    U8 uGainIndex;
    OBC_CALI_INFO tObcInfo;
} NE_CALI_CTRL;

typedef struct
{
    U8 node_num;
    U8 *motion_node_dist;
    U16 *motion_th_r;
    U16 *motion_th_g;
    U16 *motion_th_b;
    U16 *motion_gain_r;
    U16 *motion_gain_g;
    U16 *motion_gain_b;
} NE_CALI_INFO;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    NE_CALI_CTRL param;
    NE_CALI_INFO result;
} NE_CALI_DATA;

typedef struct
{
    U16 diffThd;
    U16 stdThd;
    U16 u2ColNum;
} FPN_CALI_CTRL;

typedef struct
{
    U8 ufpn_format;
    U8 udecomp_enable;
    U8 udecomp_range0;
    U8 udecomp_range1;
    U8 udecomp_range2;
    U8 udecomp_range0_f0;
    U8 udecomp_range1_f0;
    U8 udecomp_range2_f0;
    U8 udecomp_range3_f0;
    U8 udecomp_range0_f1;
    U8 udecomp_range1_f1;
    U8 udecomp_range2_f1;
    U8 udecomp_range3_f1;
    U16 u2decomp_range0_f2;
    U16 u2decomp_range1_f2;
    U16 u2decomp_range2_f2;
    U16 u2decomp_range3_f2;
    U8 *uTbl;
} FPN_CALI_INFO;

typedef struct
{
    S32 uint8_k_a_fixed[4];
    S32 uint8_k_a_shift[4];
    S32 uint8_k_b_fixed[4];
    S32 uint8_k_b_shift[4];
    S32 uint8_s_a_fixed[4];
    S32 uint8_s_a_shift[4];
    S32 uint8_s_b_fixed[4];
    S32 uint8_s_b_shift[4];
    S32 int16_k_a_fixed[4];
    S32 int16_k_a_shift[4];
    S32 int16_k_b_fixed[4];
    S32 int16_k_b_shift[4];
    S32 int16_s_a_fixed[4];
    S32 int16_s_a_shift[4];
    S32 int16_s_b_fixed[4];
    S32 int16_s_b_shift[4];
    S32 s4KSCurveNode[3];
    U8 uPreGainNodeNum;
    U8 uPreGain[7];
    U32 u4TotalGain[7];
} AIBNR_CALI_INFO;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    AIBNR_CALI_INFO result;
} AIBNR_CALI_DATA;

#endif
