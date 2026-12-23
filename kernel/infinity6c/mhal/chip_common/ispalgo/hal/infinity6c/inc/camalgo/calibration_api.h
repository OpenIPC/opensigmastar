#ifndef _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6C_INC_CAMALGO_CALIBRATION_API_H_
#define _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6C_INC_CAMALGO_CALIBRATION_API_H_

#include "../../../../drv/common/ispalgo_types.h"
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
    u16 u2AvgR;
    u16 u2AvgG;
    u16 u2AvgB;
} AWB_CALI_UNIT_AVG;

typedef struct
{
    AWB_UNIT_CALI_ERROR eRet;
    AWB_UNIT_CALIB_STATE eCaliState;
    u8 uBrightnessCaliMode;
    u32 u4CT;
    OBC_CALI_INFO tObcInfo;
} AWB_CALI_CTRL;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    AWB_CALI_CTRL param;
    AWB_CALI_UNIT_AVG sGolden;
    AWB_CALI_UNIT_AVG sModule;
} AWB_CALI_DATA_V6;

struct _AWB_UNIT_CALIB_AVG_S
{
    MS_U16 u2AvgR;
    MS_U16 u2AvgG;
    MS_U16 u2AvgB;
};

typedef struct _AWB_UNIT_CALIB_AVG_S AWB_UNIT_CALIB_AVG_S;

struct _AWB_UNIT_CALIB_ATTR_v2_S
{
    MS_U8 uBrightnessCaliMode;
    MS_U32 u4CT;
    AWB_UNIT_CALIB_AVG_S sGolden;
    AWB_UNIT_CALIB_AVG_S sModule;
};

typedef struct _AWB_UNIT_CALIB_ATTR_v2_S AWB_UNIT_CALIB_ATTR_v2_S;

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
    eSDC_CALI_NG = 20,
    eSDC_CALI_NUM = 21,
    eSDC_CALI_MAX = 0xffffffff,
} SDC_CALI_ERROR;

typedef enum
{
    eSDC_CALI_WHITE = 0,
    eSDC_CALI_BLACK = 1,
    eSDC_CALI_MIXER = 2,
    eSDC_CALI_ITEM_NUM = 3,
    eSDC_CALI_ITEM_MAX = 0xffffffff,
} SDC_CALI_CTRL_ITEM;

typedef struct
{
    u16 x;
    u16 y;
    u16 mode;
    u16 intensity;
} SDC_CALI_INFO_V4;

typedef struct
{
    SDC_CALI_ERROR eRet;
    SDC_CALI_CTRL_ITEM eItem;
    u8 uMixerRatio;
    u8 uCFAChannelNumber;
    u16 u2TableSize;
    u8 uCaliImgNum[2];
    u8 uInvalidRatio[2];
    u32 u4CaliFlag[2];
    u16 u2ValidValue[2];
    u32 u4TotalAmount[2];
    u32 u4ClusterAmount[2];
} SDC_CALI_CTRL_V4;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    SDC_CALI_CTRL_V4 param;
    SDC_CALI_INFO_V4 *sdc_white_table;
    SDC_CALI_INFO_V4 *sdc_black_table;
    SDC_CALI_INFO_V4 *sdc_mixer_table;
} SDC_CALI_DATA_V4;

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
