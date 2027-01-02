#ifndef _CALIBRATION_API_H_
#define _CALIBRATION_API_H_

#include "MsTypes.h"

typedef struct
{
    u32 nHeaderLength;
    u32 nDataType;
    u32 nVersion;
    u32 nChecksum;
    u32 nReserved[8];
} CaliDataHeader;

typedef struct
{
    u32 u4Version;
    u32 u4Rsvd[4];
} ISP_CALI_HEADER;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    u32 u4LVx10;
    u32 u4FNumx10;
    u32 u4NumOfAVOffset;
    s32 s4AVOffset[16];
    s32 s4BVOffset;
    u32 u4ISO100Gain;
    u32 u4MiniISO;
} AE_CALI_DATAv2;

typedef struct
{
    u16 u2HighRg;
    u16 u2HighBg;
    u16 u2LowRg;
    u16 u2LowBg;
} AWB_CALI_UNIT_GAIN;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    u32 u4HighCT;
    u32 u4LowCT;
    u32 u4CaliNum;
    AWB_CALI_UNIT_GAIN sGolden;
    AWB_CALI_UNIT_GAIN sModule;
} AWB_CALI_UNIT_DATAv2;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    u16 out_min_gain;
} CALI_MIN_GAIN_DATA;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    u32 out_linearity_info[1280];
} CALI_SHUTTER_LINEARITY_DATA;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    u32 out_linearity_info[1280];
    u16 out_gain_skip[32];
} CALI_GAIN_LINEARITY_DATA;

typedef enum
{
    eALSC_CALI_OK = 0,
    eALSC_CALI_NG = 1,
} ALSC_CALI_ERROR;

typedef struct
{
    ALSC_CALI_ERROR eRet;
    u8 uTid;
    u32 u4Target;
    u8 uRatioTbl[32];
    u16 u2OB;
} ALSC_CALI_CTRL;

typedef struct
{
    ISP_CALI_HEADER srtHeader;
    ALSC_CALI_CTRL param[3];
    u8 uFlag;
    u16 u2CCT[3];
    u16 u2Tbl[3][3][4209];
} ALSC_CALI_DATAv2;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    u16 in_Target;
    u16 in_weight[9];
    u32 in_CaliGain;
    u16 out_ob_r;
    u16 out_ob_gr;
    u16 out_ob_gb;
    u16 out_ob_b;
} OB_CALI_DATAv2;

typedef enum
{
    eSDC_CALI_WHITE = 0,
    eSDC_CALI_BLACK = 1,
    eSDC_CALI_MIXER = 2,
} SDC_CALI_CTRL_ITEM;

typedef enum
{
    eSDC_CALI_OK = 0,
    eSDC_CALI_NO_SUPPORT_WHITL_AND_BLOCK_AT_THE_SAME_TIME = 1,
    eSDC_CALI_SET_PARA_NG = 2,
    eSDC_CALI_GET_PARA_NG = 3,
    eSDC_CALI_CALC_SDC_NG = 4,
    eSDC_CALI_CALC_SDC_GET_RAW_HIST_STATIST_NG = 5,
    eSDC_CALI_CALC_SDC_GET_RAW_ADAP_THRESHOLD_NG = 6,
    eSDC_CALI_CALC_SDC_GET_RAW_CALI_AMOUNTS_NG = 7,
    eSDC_CALI_CALC_SDC_GET_RAW_CALI_CALLOC_EMORY_NG = 8,
    eSDC_CALI_CALC_SDC_FIND_CLUSTER_POSITION_NG = 9,
    eSDC_CALI_CALC_SDC_FIND_CLUSTER_CURRENT_WINDOW_NG = 10,
    eSDC_CALI_CALC_SDC_FIND_CLUSTER_CURRENT_WINDOW_AVERAGE_NG = 11,
    eSDC_CALI_CALC_SDC_CHECK_CURRENT_WINDOW_IS_CLUSTER_NG = 12,
    eSDC_CALI_CALC_SDC_DATA_SORTING_INIT_NG = 13,
    eSDC_CALI_CALC_SDC_DATA_SORTING_FIRST_NG = 14,
    eSDC_CALI_CALC_SDC_DATA_SORTING_SECOND_NG = 15,
    eSDC_CALI_GET_SDC_RESULT_NG = 16,
    eSDC_CALI_SET_SDC_DATA_EQUAL_NULL = 17,
    eSDC_CALI_SET_SDC_DATA_FROM_DRAM_TO_SRAM_NG = 18,
    eSDC_CALI_SET_SDC_DATA_AND_MENULOAD_NON_EQUAL = 19,
} SDC_CALI_ERROR;

typedef struct
{
    SDC_CALI_ERROR eRet;
    SDC_CALI_CTRL_ITEM eItem;
    u8 uMixerRatio;
    u8 uCaliImgNum[2];
    u8 uInvalidRatio[2];
    u32 u4CaliFlag[2];
    u16 u2ValidValue[2];
    u32 u4TotalAmount[2];
    u32 u4ClusterAmount[2];
} SDC_CALI_CTRL;

typedef struct
{
    u16 x;
    u16 y;
    u16 intensity;
} ISP_CALI_INFO;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    SDC_CALI_CTRL param;
    ISP_CALI_INFO sdc_white_table[256];
    ISP_CALI_INFO sdc_black_table[256];
    ISP_CALI_INFO sdc_mixer_table[256];
} SDC_CALI_DATAv2;

typedef enum
{
    eFPN_CALI_OK = 0,
    eFPN_CALI_NG = 1,
} FPN_CALI_ERROR;

typedef struct
{
    FPN_CALI_ERROR eRet;
    u32 caliNum;
    u32 caliGain;
    u32 strX;
    u32 strY;
    u32 winWidth;
    u32 winHeight;
    u32 diffThd;
    u32 stdThd;
} FPN_CALI_CTRL;

typedef struct
{
    ISP_CALI_HEADER srtHeader;
    FPN_CALI_CTRL param;
    u16 pTable[2816];
} FPN_CALI_DATA;

#endif
