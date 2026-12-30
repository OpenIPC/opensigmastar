#ifndef _MHAL_CHIP_COMMON_SENSORIF_DRV_PUB_DRV_SENSOR_IF_H_
#define _MHAL_CHIP_COMMON_SENSORIF_DRV_PUB_DRV_SENSOR_IF_H_


typedef enum
{
    SENSOR_FRAME_INACTIVE = 0,
    SENSOR_FRAME_ACTIVE = 1,
} SensorNotifyType_e;

typedef enum
{
    SENSOR_BAYER_RG = 0,
    SENSOR_BAYER_GR = 1,
    SENSOR_BAYER_BG = 2,
    SENSOR_BAYER_GB = 3,
} SensorBayerID_e;

typedef enum
{
    SENSOR_RGBIR_R0 = 0,
    SENSOR_RGBIR_G0 = 1,
    SENSOR_RGBIR_B0 = 2,
    SENSOR_RGBIR_G1 = 3,
    SENSOR_RGBIR_G2 = 4,
    SENSOR_RGBIR_I0 = 5,
    SENSOR_RGBIR_G3 = 6,
    SENSOR_RGBIR_I1 = 7,
    SENSOR_RGBIR_NONE = 8,
} SensorRGBIRID_e;

typedef enum
{
    SENSOR_FMT_RGB_BAYER8 = 0,
    SENSOR_FMT_RGB_BAYER10 = 1,
    SENSOR_FMT_RGB_BAYER12 = 3,
    SENSOR_FMT_RGB_BAYER16 = 2,
    SENSOR_FMT_RGB_BAYER14 = 4,
} SensorDataPrec_e;

typedef enum
{
    SENSOR_HDR_MODE_NONE = 0,
    SENSOR_HDR_MODE_SONY_DOL = 1,
    SENSOR_HDR_MODE_DCG = 2,
    SENSOR_HDR_MODE_EMBEDDED_RAW8 = 3,
    SENSOR_HDR_MODE_EMBEDDED_RAW10 = 4,
    SENSOR_HDR_MODE_EMBEDDED_RAW12 = 5,
    SENSOR_HDR_MODE_EMBEDDED_RAW16 = 6,
    SENSOR_HDR_MODE_LI = 7,
    SENSOR_HDR_MODE_MAX = 8,
} SensorHDRMode_e;

typedef enum
{
    SENSOR_CLK_POL_POS = 0,
    SENSOR_CLK_POL_NEG = 1,
} SensorClkPol_e;

typedef enum
{
    SENSOR_SENIF_BUS_PARL = 0,
    SENSOR_SENIF_BUS_MIPI = 1,
    SENSOR_SENIF_BUS_BT601 = 2,
    SENSOR_SENIF_BUS_BT656 = 3,
    SENSOR_SENIF_BUS_BT1120 = 4,
} SensorIfBusType_e;

typedef enum
{
    SENSOR_ORIT_M0F0 = 0,
    SENSOR_ORIT_M1F0 = 1,
    SENSOR_ORIT_M0F1 = 2,
    SENSOR_ORIT_M1F1 = 3,
} SensorIfOrit_e;

typedef enum
{
    SENSOR_YUV_ORDER_YUYV = 0,
    SENSOR_YUV_ORDER_YVYU = 1,
    SENSOR_YUV_ORDER_UYVY = 2,
    SENSOR_YUV_ORDER_VYUY = 3,
} SensorIfYuvOrder;

typedef struct
{
    unsigned int length;
    unsigned int max;
    unsigned int min;
    unsigned int step;
} SensorShutterInfo_t;

typedef union
{
    struct
    {
        unsigned int parallel_reserved;
    } attr_parallel;
    struct
    {
        unsigned int mipi_lane_num;
        unsigned int mipi_data_format;
        unsigned int mipi_yuv_order;
        unsigned int mipi_hsync_mode;
        unsigned int mipi_sampling_delay;
    } attr_mipi;
    struct
    {
        unsigned int bt656_total_ch;
        unsigned int bt656_cur_ch;
        unsigned int bt656_ch_det_en;
        unsigned int bt656_bit_swap;
        unsigned int bt656_8bit_mode;
        unsigned int bt656_hsync_inv;
        unsigned int bt656_vsync_inv;
        unsigned int bt656_clamp_en;
    } attr_bt656;
} SensorIfAttr_u;

typedef struct
{
    unsigned int width;
    unsigned int height;
    unsigned int max_fps;
    unsigned int min_fps;
    unsigned int crop_start_x;
    unsigned int crop_start_y;
    unsigned int nOutputWidth;
    unsigned int nOutputHeight;
    char strResDesc[32];
} SensorCamRes_t;

typedef struct
{
    unsigned int nSNRPadID;
    unsigned int nWidth;
    unsigned int nHeight;
    unsigned int nMaxFps;
    unsigned int nMinFps;
    unsigned int nCropStartX;
    unsigned int nCropStartY;
    SensorBayerID_e eBayerID;
    SensorRGBIRID_e eRGBIRID;
    SensorDataPrec_e eDataPrec;
    SensorHDRMode_e eHDRMode;
    unsigned int nVCNum;
    unsigned int nAEGainDelay;
    unsigned int nAEShutterDelay;
    unsigned int nAEGainCtrlNum;
    unsigned int nAEShutterCtrlNum;
    char aModelID[32];
    unsigned int u32ShutterUs;
    unsigned int u32SensorGainX1024;
    unsigned int u32CompGain;
    SensorIfYuvOrder eYuvOder;
    unsigned char u8RgbOrYuv;
} SensorPlaneInfo_t;

typedef struct
{
    SensorIfBusType_e eIfBusType;
    SensorIfAttr_u uIfAttr;
    SensorClkPol_e ePwdnPol;
    SensorClkPol_e eRstPol;
    SensorClkPol_e eVsyncPol;
    SensorClkPol_e eHsyncPol;
    SensorClkPol_e ePclkPol;
    SensorHDRMode_e eHDRSupport;
    unsigned int nChnBitMask;
    unsigned int nPlaneCount;
    unsigned char nMclk;
} SensorInfo_t;

typedef enum
{
    SENSOR_ANADEC_SRC_NO_READY = 0,
    SENSOR_ANADEC_SRC_DISCNT = 1,
    SENSOR_ANADEC_SRC_PAL = 2,
    SENSOR_ANADEC_SRC_NTSC = 3,
    SENSOR_ANADEC_SRC_HD_25P = 4,
    SENSOR_ANADEC_SRC_HD_30P = 5,
    SENSOR_ANADEC_SRC_HD_50P = 6,
    SENSOR_ANADEC_SRC_HD_60P = 7,
    SENSOR_ANADEC_SRC_FHD_25P = 8,
    SENSOR_ANADEC_SRC_FHD_30P = 9,
    SENSOR_ANADEC_SRC_NUM = 10,
} SensorAnadecSrcType_e;

typedef struct
{
    unsigned int u32SlaveAddr;
    unsigned int u32RegLen;
    unsigned int u32DataLen;
    unsigned int u32I2cSpeed;
    unsigned int u32Reg;
    unsigned int u32Data;
} SensorI2cParam;

void DrvSensorCtxInit(void);

int DrvSensorAeNotify(unsigned int nChn, SensorNotifyType_e eStage);

int DrvSensorExist(unsigned int nSNRPadID);

int DrvSensorInit(unsigned int nSNRPadID);

int DrvSensorDeInit(unsigned int nSNRPadID);

int DrvSensorSetPlaneMode(unsigned int nSNRPadID, unsigned int nEnable);

int DrvSensorGetPlaneMode(unsigned int nSNRPadID, unsigned int *nPlaneMode);

int DrvSensorSetUs(unsigned int nChn, unsigned int us);

unsigned int DrvSensorTryShutter(unsigned int nChn, unsigned int us);

int DrvSensorSetGain(unsigned int nChn, unsigned int gain);

unsigned int DrvSensorTryGain(unsigned int nChn, unsigned int gain);

int DrvSensorSetOrien(unsigned int nSNRPadID, SensorIfOrit_e eOrit);

int DrvSensorGetOrien(unsigned int nSNRPadID, SensorIfOrit_e *eOrit);

int DrvSensorSetFPS(unsigned int nSNRPadID, unsigned int fps);

int DrvSensorGetFPS(unsigned int nSNRPadID, unsigned int *fps);

int DrvSensorGetInfo(unsigned int nSNRPadID, SensorInfo_t *pInfo);

int DrvSensorGetPlaneInfo(unsigned int nSNRPadID, unsigned int nPlaneID, SensorPlaneInfo_t *pInfo);

int DrvSensorGetPlaneInfoByChn(unsigned int nChn, SensorPlaneInfo_t *pInfo);

int DrvSensorGetAEMinMaxGain(unsigned int nChn, unsigned int *min, unsigned int *max);

int DrvSensorGetShutterInfo(unsigned int nChn, SensorShutterInfo_t *info);

int DrvSensorSetRes(unsigned int nSNRPadID, unsigned int res_idx);

int DrvSensorQueryResCount(unsigned int nSNRPadID, unsigned int *count);

int DrvSensorGetRes(unsigned int nSNRPadID, unsigned int res_idx, SensorCamRes_t *res);

int DrvSensorGetCurRes(unsigned int nSNRPadID, unsigned int *cur_idx, SensorCamRes_t *res);

int DrvSensorGetID(unsigned int nSNRPadID, unsigned int *pSensorID);

int DrvSensorCustFunction(unsigned int nSNRPadID, unsigned int nCmdID, void *pParam);

int DrvSensorGetBT656SrcType(unsigned int nSNRPadID, unsigned int nPlaneID, SensorAnadecSrcType_e *psrc_type);

int DrvSensorTest(void);

int DrvSensorI2cRead(unsigned int eSNRPADId, SensorI2cParam *pParam);

int DrvSensorI2cWrite(unsigned int eSNRPADId, const SensorI2cParam *pParam);

int DrvSensorifInitCommon(void);

int DrvSensorifDeinitCommon(void);

int DrvSensorShowInfo(char *sBuf, unsigned int nStrLen);

#endif
