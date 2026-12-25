#ifndef _IMPL_ISP_HAL_COMMON_IFORD_CALIBRATION_API_H_
#define _IMPL_ISP_HAL_COMMON_IFORD_CALIBRATION_API_H_

#include "cam_os_wrapper.h"

typedef struct
{
    u32 u4Version;
    u32 u4DataSize;
    u32 u4CheckSum;
    u32 u4Rsvd[2];
} ISP_CALI_HEADER;

typedef enum
{
    eOBC_CALI_OK = 0,
    eOBC_CALI_NG = 1,
} OBC_CALI_ERROR;

typedef struct
{
    u16 u2R;
    u16 u2Gr;
    u16 u2Gb;
    u16 u2B;
} OBC_CALI_INFO;

typedef struct
{
    OBC_CALI_ERROR eRet;
    u8 bAutoAssign;
    u16 u2Target;
    u16 u2Weight[9];
    u32 u4CaliGain;
} OBC_CALI_CTRL;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    OBC_CALI_CTRL param;
    OBC_CALI_INFO result[16];
} OBC_CALI_DATA_V3;

typedef enum
{
    eLSC_CALI_OK = 0,
    eLSC_CALI_NG = 1,
} LSC_CALI_ERROR;

typedef struct
{
    u8 uFlag;
    u8 uIntervalShift;
    u8 uOutOrientation;
    u16 u2OutCenterX;
    u16 u2OutCenterY;
    u16 u2CCT;
    u16 **u2Tbl;
} LSC_CALI_INFO_V5;

typedef struct
{
    LSC_CALI_ERROR eRet;
    u8 uTid;
    u8 uCCTNum;
    u8 uTableSize;
    u8 uDumpLSC;
    u8 uSegmentLength;
    u8 uRatioTbl[32];
    u8 uEnableFindCenter;
    u8 uInOrientation;
    u16 u2InCenterX;
    u16 u2InCenterY;
    u16 u2ColorTemp;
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
    eALSC_CALI_OK = 0,
    eALSC_CALI_NG = 1,
} ALSC_CALI_ERROR;

typedef struct
{
    u8 uFlag;
    u16 u2CCT;
    u16 **u2Tbl;
    u8 *uDelLUT[2];
} ALSC_CALI_INFO_V5;

typedef struct
{
    ALSC_CALI_ERROR eRet;
    u8 uTid;
    u8 uCCTNum;
    u8 uGridX;
    u8 uGridY;
    u8 uRatioTbl[32];
    u16 u2ColorTemp;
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
    u8 uNodeNumber;
    u8 uGainIndex;
    OBC_CALI_INFO tObcInfo;
} NE_CALI_CTRL;

typedef struct
{
    u8 node_num;
    u8 *motion_node_dist;
    u16 *motion_th_r;
    u16 *motion_th_g;
    u16 *motion_th_b;
    u16 *motion_gain_r;
    u16 *motion_gain_g;
    u16 *motion_gain_b;
} NE_CALI_INFO;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    NE_CALI_CTRL param;
    NE_CALI_INFO result;
} NE_CALI_DATA;

#endif
