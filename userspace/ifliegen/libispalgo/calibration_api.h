#ifndef _CALIBRATION_API_H_
#define _CALIBRATION_API_H_



typedef unsigned char U8;

typedef short unsigned int U16;

typedef unsigned int U32;

typedef struct
{
    U32 u4Version;
    U32 u4DataSize;
    U32 u4CheckSum;
    U32 u4Rsvd[2];
} ISP_CALI_HEADER;

typedef struct
{
    U16 u2R;
    U16 u2Gr;
    U16 u2Gb;
    U16 u2B;
} OBC_CALI_INFO;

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
    U16 u2HighRg;
    U16 u2HighBg;
    U16 u2LowRg;
    U16 u2LowBg;
} AWB_CALI_UNIT_GAIN;

typedef struct
{
    AWB_UNIT_CALI_ERROR eRet;
    AWB_UNIT_CALIB_STATE eCaliState;
    U8 uCaliNum;
    U32 u4HighCT;
    U32 u4LowCT;
    AWB_CALI_UNIT_GAIN sGolden;
    OBC_CALI_INFO tObcInfo;
} AWB_UNIT_CALI_CTRL;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    AWB_UNIT_CALI_CTRL param;
    AWB_CALI_UNIT_GAIN sGolden;
    AWB_CALI_UNIT_GAIN sModule;
} AWB_CALI_UNIT_DATA_V3;

typedef struct
{
    AWB_UNIT_CALI_ERROR eRet;
    AWB_UNIT_CALIB_STATE eCaliState;
    U8 uCaliNum;
    U32 u4HighCT;
    U32 u4LowCT;
    OBC_CALI_INFO tObcInfo;
} AWB_EX_UNIT_CALI_CTRL;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    AWB_EX_UNIT_CALI_CTRL param;
    AWB_CALI_UNIT_GAIN sGolden;
    AWB_CALI_UNIT_GAIN sModule;
} AWB_EX_CALI_UNIT_DATA_V3;

#endif
