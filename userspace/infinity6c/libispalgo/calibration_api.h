#ifndef _CALIBRATION_API_H_
#define _CALIBRATION_API_H_

#include "cam_os_wrapper.h"

typedef struct
{
    u32 u4Version;
    u32 u4DataSize;
    u32 u4CheckSum;
    u32 u4Rsvd[2];
} ISP_CALI_HEADER;

typedef struct
{
    u16 u2R;
    u16 u2Gr;
    u16 u2Gb;
    u16 u2B;
} OBC_CALI_INFO;

typedef enum
{
    eAWB_CALI_OK = 0,
    eAWB_CALI_NG = 1,
} AWB_UNIT_CALI_ERROR;

typedef enum
{
    AWB_UNIT_CALIB_GOLDEN_H = 0,
    AWB_UNIT_CALIB_GOLDEN_L = 1,
    AWB_UNIT_CALIB_H = 2,
    AWB_UNIT_CALIB_L = 3,
    AWB_UNIT_CALIB_VERIFY = 4,
    AWB_UNIT_CALIB_NUM = 5,
} AWB_UNIT_CALIB_STATE;

typedef struct
{
    u16 u2HighRg;
    u16 u2HighBg;
    u16 u2LowRg;
    u16 u2LowBg;
} AWB_CALI_UNIT_GAIN;

typedef struct
{
    AWB_UNIT_CALI_ERROR eRet;
    AWB_UNIT_CALIB_STATE eCaliState;
    u8 uCaliNum;
    u32 u4HighCT;
    u32 u4LowCT;
    AWB_CALI_UNIT_GAIN sGolden;
    OBC_CALI_INFO tObcInfo;
} AWB_UNIT_CALI_CTRL;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    AWB_UNIT_CALI_CTRL param;
    AWB_CALI_UNIT_GAIN sGolden;
    AWB_CALI_UNIT_GAIN sModule;
} AWB_CALI_UNIT_DATAv3;

typedef struct
{
    AWB_UNIT_CALI_ERROR eRet;
    AWB_UNIT_CALIB_STATE eCaliState;
    u8 uCaliNum;
    u32 u4HighCT;
    u32 u4LowCT;
    OBC_CALI_INFO tObcInfo;
} AWB_EX_UNIT_CALI_CTRL;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    AWB_EX_UNIT_CALI_CTRL param;
    AWB_CALI_UNIT_GAIN sGolden;
    AWB_CALI_UNIT_GAIN sModule;
} AWB_EX_CALI_UNIT_DATAv3;

#endif
