#ifndef _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6B0_INC_CAMALGO_CALIBRATION_API_H_
#define _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6B0_INC_CAMALGO_CALIBRATION_API_H_


typedef struct
{
    unsigned int u4Version;
    unsigned int u4DataSize;
    unsigned int u4CheckSum;
    unsigned int u4Rsvd[2];
} ISP_CALI_HEADER;

typedef enum
{
    eOBC_CALI_OK = 0,
    eOBC_CALI_NG = 1,
} OBC_CALI_ERROR;

typedef struct
{
    short unsigned int u2R;
    short unsigned int u2Gr;
    short unsigned int u2Gb;
    short unsigned int u2B;
} OBC_CALI_INFO;

typedef struct
{
    OBC_CALI_ERROR eRet;
    unsigned char bAutoAssign;
    short unsigned int u2Target;
    short unsigned int u2Weight[9];
    unsigned int u4CaliGain;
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
    short unsigned int u2HighRg;
    short unsigned int u2HighBg;
    short unsigned int u2LowRg;
    short unsigned int u2LowBg;
} AWB_CALI_UNIT_GAIN;

typedef struct
{
    AWB_UNIT_CALI_ERROR eRet;
    AWB_UNIT_CALIB_STATE eCaliState;
    unsigned char uCaliNum;
    unsigned int u4HighCT;
    unsigned int u4LowCT;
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
    unsigned char uCaliNum;
    unsigned int u4HighCT;
    unsigned int u4LowCT;
    OBC_CALI_INFO tObcInfo;
} AWB_EX_UNIT_CALI_CTRL;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    AWB_EX_UNIT_CALI_CTRL param;
    AWB_CALI_UNIT_GAIN sGolden;
    AWB_CALI_UNIT_GAIN sModule;
} AWB_EX_CALI_UNIT_DATAv3;

typedef enum
{
    eLSC_CALI_OK = 0,
    eLSC_CALI_NG = 1,
} LSC_CALI_ERROR;

typedef struct
{
    unsigned char uFlag;
    unsigned char uIntervalShift;
    unsigned char uOutOrientation;
    short unsigned int u2OutCenterX;
    short unsigned int u2OutCenterY;
    short unsigned int u2CCT;
    short unsigned int **u2Tbl;
} LSC_CALI_INFO_V5;

typedef struct
{
    LSC_CALI_ERROR eRet;
    unsigned char uTid;
    unsigned char uCCTNum;
    unsigned char uTableSize;
    unsigned char uDumpLSC;
    unsigned char uSegmentLength;
    unsigned char uRatioTbl[32];
    unsigned char uEnableFindCenter;
    unsigned char uInOrientation;
    short unsigned int u2InCenterX;
    short unsigned int u2InCenterY;
    short unsigned int u2ColorTemp;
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
    unsigned char uFlag;
    short unsigned int u2CCT;
    short unsigned int **u2Tbl;
    unsigned char *uDelLUT[2];
} ALSC_CALI_INFO_V5;

typedef struct
{
    ALSC_CALI_ERROR eRet;
    unsigned char uTid;
    unsigned char uCCTNum;
    unsigned char uGridX;
    unsigned char uGridY;
    unsigned char uRatioTbl[32];
    short unsigned int u2ColorTemp;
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
    short unsigned int x;
    short unsigned int y;
    short unsigned int mode;
    short unsigned int intensity;
} SDC_CALI_INFO_V4;

typedef struct
{
    SDC_CALI_ERROR eRet;
    SDC_CALI_CTRL_ITEM eItem;
    unsigned char uMixerRatio;
    unsigned char uCFAChannelNumber;
    short unsigned int u2TableSize;
    unsigned char uCaliImgNum[2];
    unsigned char uInvalidRatio[2];
    unsigned int u4CaliFlag[2];
    short unsigned int u2ValidValue[2];
    unsigned int u4TotalAmount[2];
    unsigned int u4ClusterAmount[2];
} SDC_CALI_CTRL_V4;

typedef struct
{
    ISP_CALI_HEADER strHeader;
    SDC_CALI_CTRL_V4 param;
    SDC_CALI_INFO_V4 *sdc_white_table;
    SDC_CALI_INFO_V4 *sdc_black_table;
    SDC_CALI_INFO_V4 *sdc_mixer_table;
} SDC_CALI_DATA_V4;

#endif
