#ifndef _MHAL_CHIP_COMMON_SENSORIF_DRV_PUB_DRV_SENSOR_IF_H_
#define _MHAL_CHIP_COMMON_SENSORIF_DRV_PUB_DRV_SENSOR_IF_H_

#include "../../../../include/common/mhal_common.h"
#include "cam_os_wrapper.h"

typedef enum
{
    E_SENSOR_FRAME_INACTIVE = 0,
    E_SENSOR_FRAME_ACTIVE = 1,
} SensorNotifyType_e;

typedef enum
{
    E_SENSOR_BAYER_RG = 0,
    E_SENSOR_BAYER_GR = 1,
    E_SENSOR_BAYER_BG = 2,
    E_SENSOR_BAYER_GB = 3,
} SensorBayerID_e;

typedef enum
{
    E_SENSOR_RGBIR_R0 = 0,
    E_SENSOR_RGBIR_G0 = 1,
    E_SENSOR_RGBIR_B0 = 2,
    E_SENSOR_RGBIR_G1 = 3,
    E_SENSOR_RGBIR_G2 = 4,
    E_SENSOR_RGBIR_I0 = 5,
    E_SENSOR_RGBIR_G3 = 6,
    E_SENSOR_RGBIR_I1 = 7,
    E_SENSOR_RGBIR_NONE = 8,
} SensorRGBIRID_e;

typedef enum
{
    E_SENSOR_FMT_RGB_BAYER8 = 0,
    E_SENSOR_FMT_RGB_BAYER10 = 1,
    E_SENSOR_FMT_RGB_BAYER12 = 3,
    E_SENSOR_FMT_RGB_BAYER16 = 2,
    E_SENSOR_FMT_RGB_BAYER14 = 4,
} SensorDataPrec_e;

typedef enum
{
    E_SENSOR_HDR_MODE_NONE = 0,
    E_SENSOR_HDR_MODE_SONY_DOL = 1,
    E_SENSOR_HDR_MODE_DCG = 2,
    E_SENSOR_HDR_MODE_EMBEDDED_RAW8 = 3,
    E_SENSOR_HDR_MODE_EMBEDDED_RAW10 = 4,
    E_SENSOR_HDR_MODE_EMBEDDED_RAW12 = 5,
    E_SENSOR_HDR_MODE_EMBEDDED_RAW14 = 6,
    E_SENSOR_HDR_MODE_EMBEDDED_RAW16 = 7,
    E_SENSOR_HDR_MODE_LI = 8,
    E_SENSOR_HDR_MODE_MAX = 9,
} SensorHDRMode_e;

typedef enum
{
    E_SENSOR_SENIF_BUS_PARL = 0,
    E_SENSOR_SENIF_BUS_MIPI = 1,
    E_SENSOR_SENIF_BUS_BT601 = 2,
    E_SENSOR_SENIF_BUS_BT656 = 3,
    E_SENSOR_SENIF_BUS_BT1120 = 4,
    E_SENSOR_SENIF_BUS_LVDS = 5,
} SensorIfBusType_e;

typedef enum
{
    E_SENSOR_ORIT_M0F0 = 0,
    E_SENSOR_ORIT_M1F0 = 1,
    E_SENSOR_ORIT_M0F1 = 2,
    E_SENSOR_ORIT_M1F1 = 3,
} SensorOrit_e;

typedef enum
{
    E_SENSOR_YUV_ORDER_YUYV = 0,
    E_SENSOR_YUV_ORDER_YVYU = 1,
    E_SENSOR_YUV_ORDER_UYVY = 2,
    E_SENSOR_YUV_ORDER_VYUY = 3,
} SensorYuvOrder_e;

typedef struct
{
    u32 length;
    u32 max;
    u32 min;
    u32 step;
} SensorShutterInfo_t;

typedef enum
{
    E_SENSOR_CLK_EDGE_SINGLE_UP = 0,
    E_SENSOR_CLK_EDGE_SINGLE_DOWN = 1,
    E_SENSOR_CLK_EDGE_DOUBLE = 2,
    E_SENSOR_CLK_EDGE_MAX = 3,
} SensorBT656_ClkEdge_e;

typedef union
{
    struct
    {
        u32 parallel_reserved;
    } attr_parallel;
    struct
    {
        u32 mipi_lane_num;
        u32 mipi_data_format;
        u32 mipi_yuv_order;
        u32 mipi_hsync_mode;
        u32 mipi_sampling_delay;
    } attr_mipi;
    struct
    {
        u32 bt656_total_ch;
        u32 bt656_cur_ch;
        u32 bt656_ch_det_en;
        u32 bt656_bit_swap;
        u32 bt656_8bit_mode;
        u32 bt656_hsync_inv;
        u32 bt656_vsync_inv;
        u32 bt656_clamp_en;
        SensorBT656_ClkEdge_e bt656_clkedge;
    } attr_bt656;
    struct
    {
        u32 lvds_lane_num;
        u32 lvds_data_format;
        u32 lvds_yuv_order;
        u32 lvds_hsync_mode;
        u32 lvds_sampling_delay;
    } attr_lvds;
} SensorIfAttr_u;

typedef struct
{
    u32 width;
    u32 height;
    u32 max_fps;
    u32 min_fps;
    u32 crop_start_x;
    u32 crop_start_y;
    u32 nOutputWidth;
    u32 nOutputHeight;
    char strResDesc[32];
    u32 nMinFrameLengthLine;
    u32 nRowTime;
} SensorCamRes_t;

typedef struct
{
    u32 nSNRPadID;
    u32 nWidth;
    u32 nHeight;
    u32 nMaxFps;
    u32 nMinFps;
    u32 nCropStartX;
    u32 nCropStartY;
    SensorBayerID_e eBayerID;
    SensorRGBIRID_e eRGBIRID;
    SensorDataPrec_e eDataPrec;
    u32 nVCNum;
    u32 nAEGainDelay;
    u32 nAEShutterDelay;
    u32 nAEGainCtrlNum;
    u32 nAEShutterCtrlNum;
    char aModelID[32];
    u32 u32ShutterUs;
    u32 u32SensorGainX1024;
    u32 u32CompGain;
    SensorYuvOrder_e eYuvOder;
    u8 u8RgbOrYuv;
} SensorPlaneInfo_t;

typedef struct
{
    SensorIfBusType_e eIfBusType;
    SensorIfAttr_u uIfAttr;
    SensorHDRMode_e eHDRSupport;
    u32 nPlaneCount;
} SensorInfo_t;

typedef enum
{
    E_SENSOR_ANADEC_STATUS_NO_READY = 0,
    E_SENSOR_ANADEC_STATUS_DISCNT = 1,
    E_SENSOR_ANADEC_STATUS_CONNECT = 2,
    E_SENSOR_ANADEC_STATUS_NUM = 3,
} SensorAnadecStatus_e;

typedef enum
{
    E_SENSOR_ANADEC_TRANSFERMODE_CVBS = 0,
    E_SENSOR_ANADEC_TRANSFERMODE_CVI = 1,
    E_SENSOR_ANADEC_TRANSFERMODE_TVI = 2,
    E_SENSOR_ANADEC_TRANSFERMODE_AHD = 3,
    E_SENSOR_ANADEC_TRANSFERMODE_NUM = 4,
} SensorAnadecTransferMode_e;

typedef enum
{
    E_SENSOR_ANADEC_FORMAT_NTSC = 0,
    E_SENSOR_ANADEC_FORMAT_PAL = 1,
    E_SENSOR_ANADEC_FORMAT_NUM = 2,
} SensorAnadecFormat_e;

typedef struct
{
    u32 max;
    u32 min;
    u32 nAEFnDelay;
    void *p16FNVCM_table;
    u32 nTotalFN_Number;
} SensorAEFNInfo_t;

struct SensorAnadecSrcAttr_s
{
    SensorAnadecStatus_e eStatus;
    SensorAnadecTransferMode_e eTransferMode;
    SensorAnadecFormat_e eFormat;
    u32 width;
    u32 height;
    u32 u32Fps;
};

typedef struct SensorAnadecSrcAttr_s SensorAnadecSrcAttr_t;

typedef struct
{
    u32 u32SlaveAddr;
    u32 u32RegLen;
    u32 u32DataLen;
    u32 u32I2cSpeed;
    u32 u32Reg;
    u32 u32Data;
} SensorI2cParam_t;

typedef struct
{
    u8 u8bis_per_word;
    u8 u8Mode;
    u16 u16Reg;
    u16 u16Data;
    u8 u8RegLen;
    u8 u8DataLen;
    u32 u32SPISpeed;
} SensorSPIParam;

void DrvSensorCtxInit(void);

void DrvSensorSkipframeInit(void);

s32 DrvSensorAeNotify(u32 nChn, SensorNotifyType_e eStage);

s32 DrvSensorExist(u32 nSNRPadID);

s32 DrvSensorInit(u32 nSNRPadID);

s32 DrvSensorDeInit(u32 nSNRPadID);

s32 DrvSensorSetPlaneMode(u32 nSNRPadID, u32 nEnable);

s32 DrvSensorGetPlaneMode(u32 nSNRPadID, u32 *nPlaneMode);

s32 DrvSensorSetUs(u32 nChn, u32 us);

s32 DrvSensorGetUs(u32 nChn, u32 *us);

u32 DrvSensorTryShutter(u32 nChn, u32 us);

s32 DrvSensorSetGain(u32 nChn, u32 gain);

s32 DrvSensorGetGain(u32 nChn, u32 *gain);

u32 DrvSensorTryGain(u32 nChn, u32 gain);

s32 DrvSensorSetOrien(u32 nSNRPadID, SensorOrit_e eOrit);

s32 DrvSensorGetOrien(u32 nSNRPadID, SensorOrit_e *eOrit);

s32 DrvSensorSetFPS(u32 nSNRPadID, u32 fps);

s32 DrvSensorGetFPS(u32 nSNRPadID, u32 *fps);

s32 DrvSensorGetInfo(u32 nSNRPadID, SensorInfo_t *pInfo);

s32 DrvSensorGetPlaneInfo(u32 nSNRPadID, u32 nPlaneID, SensorPlaneInfo_t *pInfo);

s32 DrvSensorGetPlaneInfoByChn(u32 nChn, SensorPlaneInfo_t *pInfo);

s32 DrvSensorGetAEMinMaxGain(u32 nChn, u32 *min, u32 *max);

s32 DrvSensorGetShutterInfo(u32 nChn, SensorShutterInfo_t *info);

s32 DrvSensorSetRes(u32 nSNRPadID, u32 res_idx);

s32 DrvSensorQueryResCount(u32 nSNRPadID, u32 *count);

s32 DrvSensorGetRes(u32 nSNRPadID, u32 res_idx, SensorCamRes_t *res);

s32 DrvSensorGetCurRes(u32 nSNRPadID, u32 *cur_idx, SensorCamRes_t *res);

s32 DrvSensorCustFunction(u32 nSNRPadID, u32 nCmdID, void *pParam);

s32 DrvSensorGetAnadecSrcAttr(u32 nSNRPadID, u32 nPlaneID, SensorAnadecSrcAttr_t *psrcAttr);

s32 DrvSensorSetAnadecSrcAttr(u32 nSNRPadID, u32 nPlaneID, SensorAnadecSrcAttr_t *psrcAttr);

s32 DrvSensorI2cRead(u32 eSNRPADId, SensorI2cParam_t *pParam);

s32 DrvSensorI2cWrite(u32 eSNRPADId, const SensorI2cParam_t *pParam);

s32 DrvSensorifInitCommon(void);

s32 DrvSensorifDeinitCommon(void);

s32 DrvVcmSetPos(u32 nChn, u32 pos);

s32 DrvVcmGetCurPos(u32 nChn, u32 *cur_pos);

s32 DrvVcmGetMinMaxPos(u32 nChn, u32 *min_pos, u32 *max_pos);

s32 DrvVcmGetAEFNInfo(u32 nChn, SensorAEFNInfo_t *info);

s32 DrvVcmSetAEFN(u32 nChn, u32 value);

s32 DrvSensorMonitor(u32 nSNRPadID, u8 nStart);

s32 DrvSensorSwitchId(u32 nSNRPadID, u32 SensorId);

s32 DrvSensorGetCurSwitchId(u32 nSNRPadID, u32 *pu32SensorId);

int DrvSensorSetExternalConfig(int u32SnrPad, int eHwClass, MHal_ExternalConfig_u *puExtCfg);

#endif
