#ifndef _DRV_SENSOR_IF_H_
#define _DRV_SENSOR_IF_H_

typedef struct DRV_SENSOR_IfCtx_s DRV_SENSOR_IF_Ctx_t;
typedef struct DRV_SENSOR_DrvSnrVifDev2SnrPad_s DrvSnrVifDev2SnrPad_t;
typedef struct DRV_SENSOR_DrvSnrVifVsInfo_s DrvSnrVifVsInfo_t;
typedef struct MI_SNR_Anadec_SrcAttr_s MI_SNR_Anadec_SrcAttr_t;
typedef struct DRV_SENSOR_MiSnrInfo_s MI_SNR_INTERNAL_Info_t;
typedef struct MI_SNR_PADInfo_s MI_SNR_PADInfo_t;
typedef struct MI_SNR_PlaneInfo_s MI_SNR_PlaneInfo_t;
typedef struct MI_SNR_Res_s MI_SNR_Res_t;
typedef struct MI_SYSCFG_SENSOR_ExternalConfig_s MI_SYSCFG_SENSOR_ExternalConfig_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef struct __ss_cus_sensor ss_cus_sensor;
typedef struct __ss_cus_vcm ss_cus_vcm;
typedef struct DRV_SENSOR_VifToSensorifCallback_s vif_to_sensorif_callback_t;

#include "cam_os_wrapper.h"
#include "drv_sensor_earlyinit_datatype.h"
#include "hal_sensor_if_pub.h"
#include "drv_ss_cus_sensor.h"
#include "drv_ss_cus_vcm.h"
#include "mhal_common.h"
#include "mi_common_datatype.h"
#include "mi_sensor_datatype.h"
#include "mi_sys_datatype.h"

struct DRV_SENSOR_MiSnrInfo_s
{
    MI_SYS_WindowRect_t stActiveRect;
    MI_U32 u32FrameLengthLine;
    MI_U32 u32FrameActiveLine;
    MI_U32 u32RowTime;
    MI_U32 u32FrameRate;
    MI_U32 u32PixelSize;
};

typedef struct DRV_SENSOR_MiSnrInfo_s MI_SNR_INTERNAL_Info_t;

typedef enum
{
    E_MI_SNR_PM_RESUME = 0,
    E_MI_SNR_PM_SUSPEND = 1,
    E_MI_SNR_PM_STATUS_MAX = 2,
} MI_SNR_PMStatus_e;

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
    E_SENSOR_FMT_RGB_BAYER20 = 5,
    E_SENSOR_FMT_RGB_BAYER24 = 6,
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
    E_SENSOR_HDR_MODE_COMP = 8,
    E_SENSOR_HDR_MODE_LI = 9,
    E_SENSOR_HDR_MODE_COMP_VS = 10,
    E_SENSOR_HDR_MODE_MAX = 11,
} SensorHDRMode_e;

typedef enum
{
    E_SENSOR_HDR_FUSION_TYPE_NONE = 0,
    E_SENSOR_HDR_FUSION_TYPE_2T1 = 1,
    E_SENSOR_HDR_FUSION_TYPE_3T1 = 2,
    E_SENSOR_HDR_FUSION_TYPE_MAX = 3,
} SensorHDRFusionType_e;

typedef enum
{
    E_SENSOR_CLK_POL_POS = 0,
    E_SENSOR_CLK_POL_NEG = 1,
} SensorClkPol_e;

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
    E_SENSOR_YUV_ORDER_YUYV = 0,
    E_SENSOR_YUV_ORDER_YVYU = 1,
    E_SENSOR_YUV_ORDER_UYVY = 2,
    E_SENSOR_YUV_ORDER_VYUY = 3,
} SensorYuvOrder_e;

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
        MI_U32 parallel_reserved;
    } attr_parallel;
    struct
    {
        MI_U32 mipi_lane_num;
        MI_U32 mipi_data_format;
        MI_U32 mipi_yuv_order;
        MI_U32 mipi_hsync_mode;
        MI_U32 mipi_sampling_delay;
    } attr_mipi;
    struct
    {
        MI_U32 bt656_total_ch;
        MI_U32 bt656_cur_ch;
        MI_U32 bt656_ch_det_en;
        MI_U32 bt656_bit_swap;
        MI_U32 bt656_8bit_mode;
        MI_U32 bt656_hsync_inv;
        MI_U32 bt656_vsync_inv;
        MI_U32 bt656_clamp_en;
        SensorBT656_ClkEdge_e bt656_clkedge;
    } attr_bt656;
    struct
    {
        MI_U32 lvds_lane_num;
        MI_U32 lvds_data_format;
        MI_U32 lvds_yuv_order;
        MI_U32 lvds_hsync_mode;
        MI_U32 lvds_sampling_delay;
    } attr_lvds;
} SENSOR_IF_ATTR_U;

typedef struct
{
    MI_U32 nSNRPadID;
    MI_U32 nWidth;
    MI_U32 nHeight;
    MI_U32 nMaxFps;
    MI_U32 nMinFps;
    MI_U32 nCropStartX;
    MI_U32 nCropStartY;
    SensorBayerID_e eBayerID;
    SensorRGBIRID_e eRGBIRID;
    SensorDataPrec_e eDataPrec;
    SensorDataPrec_e eSensorPrec;
    MI_U32 nVCNum;
    MI_U32 nAEGainDelay;
    MI_U32 nAEShutterDelay;
    MI_U32 nAEGainCtrlNum;
    MI_U32 nAEShutterCtrlNum;
    MI_U32 u32AEShutter_max;
    MI_U32 u32AEShutter_min;
    MI_U32 u32AEShutter_step;
    MI_U32 u32AEGain_max;
    MI_U32 u32AEGain_min;
    char aModelID[32];
    MI_U32 u32ShutterUs;
    MI_U32 u32SensorGainX1024;
    MI_U32 u32CompGain;
    MI_U32 u32CurLaneNum;
    SensorYuvOrder_e eYuvOder;
    MI_U8 u8RgbOrYuv;
    MI_U8 u8UserDefEnable;
    MI_U8 u8UserDefPipeID;
    MI_U32 u32UserDefImageHeight;
    MI_U32 u32UserDefImageWidth;
} SensorPlaneInfo_t;

typedef struct
{
    SensorIfBusType_e eIfBusType;
    SENSOR_IF_ATTR_U uIfAttr;
    SensorClkPol_e ePwdnPol;
    SensorClkPol_e eRstPol;
    SensorClkPol_e eVsyncPol;
    SensorClkPol_e eHsyncPol;
    SensorClkPol_e ePclkPol;
    SensorHDRMode_e eHDRSupport;
    SensorHDRFusionType_e eHDRFusionType;
    MI_U32 nChnBitMask;
    MI_U32 nPlaneCount;
    MI_U8 nMclk;
    MI_U32 nPixelSize;
    MI_U32 nFrameBlankingLine;
} SensorInfo_t;

typedef struct
{
    u32 uGain;
    u32 uCtrlPointNum;
    u32 uMaxAxisX;
    u32 uMaxAxisY;
    u32 uCpX[16];
    u32 uCpY[16];
    s32 sObValue;
} SensorCompCurveInfo_t;

typedef struct
{
    u32 uCurveCount;
    SensorCompCurveInfo_t stCompCurveInfo[8];
} SensorCompCurveTab_t;

typedef struct
{
    MI_U32 u32SlaveAddr;
    MI_U32 u32RegLen;
    MI_U32 u32DataLen;
    MI_U32 u32I2cSpeed;
    MI_U32 u32Reg;
    MI_U32 u32Data;
} SensorI2cParam_t;

typedef struct
{
    CUS_CLK_POL HsyncPol;
    CUS_CLK_POL VsyncPol;
} VsyncAttr_t;

struct DRV_SENSOR_DrvSnrVifDev2SnrPad_s
{
    u8 snr_pad;
    u8 plane_id[4];
};

typedef struct DRV_SENSOR_DrvSnrVifDev2SnrPad_s DrvSnrVifDev2SnrPad_t;

struct DRV_SENSOR_VifToSensorifCallback_s
{
    s32 (*skip_frame)(u32, u32);
    s32 (*get_frame_cnt)(u8, u64 *, u64 *);
};

typedef struct DRV_SENSOR_VifToSensorifCallback_s vif_to_sensorif_callback_t;

struct DRV_SENSOR_DrvSnrVifVsInfo_s
{
    u8 snr_pad;
    CUS_SNR_IR_FRAME_Type_e enType;
};

typedef struct DRV_SENSOR_DrvSnrVifVsInfo_s DrvSnrVifVsInfo_t;

struct DRV_SENSOR_IfCtx_s
{
    SensorInitHandle SensorInitCallback[6];
    ss_cus_sensor *pSensorHandle[6];
    CamOsMutex_t mutex;
    CUS_SENIF_BUS SensorIF_Inf;
    MI_U8 nPlaneMode;
    MI_U16 uI2cSlaveId;
    MI_U32 uMclK;
    MI_U8 uLaneNum;
    MI_U8 uHdrLaneNum;
    MI_U8 uDenyNotify;
    CUS_CAMSENSOR_ORIT eOrit;
    VsyncAttr_t tSyncAttr;
    MI_U32 phy_pad;
    VcmInitHandle VcmInitCallback;
    ss_cus_vcm *pVcmHandle;
    MI_U8 fpsChanging;
};

typedef struct DRV_SENSOR_IfCtx_s DRV_SENSOR_IF_Ctx_t;

MI_S32 DRV_SENSOR_IfIrControl(MI_U32 nSNRPadID, CUS_SNR_IR_Attr_t *pstIrCfg);

MI_S32 DRV_SENSOR_IfAeNotify(MI_U32 nChn, SensorNotifyType_e eStage);

MI_S32 DRV_SENSOR_IfInit(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IfDeInit(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IfSuspend(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IfResume(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IfSetPlaneMode(MI_U32 nSNRPadID, MI_U8 nEnable);

MI_S32 DRV_SENSOR_IfGetHdrCap(MI_U32 nSNRPadID, MI_U32 *uHdrCap);

MI_S32 DRV_SENSOR_IfSetHdrType(MI_U32 nSNRPadID, CUS_HDR_MODE eHdrType);

MI_S32 DRV_SENSOR_IfSetOrien(MI_U32 nSNRPadID, MS_BOOL bMirror, MS_BOOL bFlip);

MI_S32 DRV_SENSOR_IfGetOrien(MI_U32 nSNRPadID, MS_BOOL *bMirror, MS_BOOL *bFlip);

MI_S32 DRV_SENSOR_IfUpdateAiBnrLimitFPS(MI_U32 nSNRPadID, MI_U32 u32AiFpsLimit);

MI_S32 DRV_SENSOR_IfSetFPS(MI_U32 nSNRPadID, MI_U32 fps);

MI_S32 DRV_SENSOR_IfGetFPS(MI_U32 nSNRPadID, MI_U32 *fps);

MI_S32 DRV_SENSOR_IfGetInfo(MI_U32 nSNRPadID, MI_SNR_PADInfo_t *pInfo);

MI_S32 DRV_SENSOR_IfGetPlaneInfo(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_SNR_PlaneInfo_t *pInfo);

MI_S32 DRV_SENSOR_IfSetRes(MI_U32 nSNRPadID, MI_U32 res_idx);

MI_S32 DRV_SENSOR_IfQueryResCount(MI_U32 nSNRPadID, MI_U32 *count);

MI_S32 DRV_SENSOR_IfGetRes(MI_U32 nSNRPadID, MI_U32 res_idx, MI_SNR_Res_t *res);

MI_S32 DRV_SENSOR_IfGetCurRes(MI_U32 nSNRPadID, MI_U8 *cur_idx, MI_SNR_Res_t *res);

MI_S32 DRV_SENSOR_IfCustFunction(MI_U32 nSNRPadID, MI_U32 nCmdID, void *pParam);

MI_S32 DRV_SENSOR_IfGetAnadecSrcAttr(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_SNR_Anadec_SrcAttr_t *psrcAttr);

MI_S32 DRV_SENSOR_IfSetAnadecSrcAttr(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_SNR_Anadec_SrcAttr_t *psrcAttr);

MI_S32 DRV_SENSOR_IfShowInfo(void *m);

int DRV_SENSOR_IfSetExternalConfig(int u32SnrPad, int eHwClass, MI_SYSCFG_SENSOR_ExternalConfig_t *puExtCfg);

u32 DRV_SENSOR_IfGetDevIdBySnrPadId(u32 nSNRPadID);

s32 DRV_SENSOR_IfSetGroupIdBySnrPadId(u32 u8SNRPadID, u32 nVIFGroup);

s32 DRV_SENSOR_IfSetPhyPadBySnrId(u32 snr_id, u32 phy_pad);

int DRV_SENSOR_IfSetVifSetIoPad(u32 nSNRPadID, CUS_SENIF_BUS eBusType, u32 nPara);

int DRV_SENSOR_IfSetSensorMCLK(u32 nSNRPadID, u8 bONOFF, CUS_MCLK_FREQ eMclk);

MI_S32 DRV_SENSOR_IfSetAwbGain(u32 chn, u32 rgain, u32 ggain, u32 bgain, u8 *reverse);

MI_S32 DRV_SENSOR_IfSetAwbGainRatio(u32 chn, u32 rgainRatio, u32 ggainRatio, u32 bgainRatio);

s32 DRV_SENSOR_ClkInit(u32 u32ClkHanlerID);

s32 DRV_SENSOR_ClkEnable(u32 u32ClkHanlerID);

s32 DRV_SENSOR_ClkDisable(u32 u32ClkHanlerID);

s32 DRV_SENSOR_ClkSetRate(u32 u32ClkHanlerID, u32 u32Rate);

s32 DRV_SENSOR_ClkDeInit(void);

int DRV_SENSOR_SensorifRequestIrq(unsigned int virq, void *isr, int tri_type, const char *name, void *dev);

void DRV_SENSOR_SensorifFreeIrq(unsigned int virq, void *dev);

s32 DRV_SENSOR_IfSsmSnrPadToSsmId(u32 nSNRPadID, u32 *pSsmId);

s32 DRV_SENSOR_IfSetSlaveParam(u32 uPad, u32 uMode, u32 uClk, SsmTimingParam_t *pXvs, SsmTimingParam_t *pXhs);

s32 DRV_SENSOR_IfSsmSlaveModeCtrl(u32 uPad, CUS_SLAVE_MODE_CTRL_ID_e eCtlId, void *pParam);

s32 DRV_SENSOR_IfSsmInit(u32 nSNRPadID, u32 uMode, u32 uTrigger, CUS_MCLK_FREQ eMclk, CUS_SSM_TIMING_CFG *pXvs, CUS_SSM_TIMING_CFG *pXhs);

s32 DRV_SENSOR_IfSsmDeinit(u32 nSNRPadID);

s32 DRV_SENSOR_IfSsmEnableXvs(u32 nSNRPadID, u8 bEn);

MI_S32 DRV_SENSOR_IfExSensorConvertMclk(MI_U32 mclk);

void DRV_SENSOR_DrvSensorIfRegisterCallBack(vif_to_sensorif_callback_t callback);

void DRV_SENSOR_DrvSensorIfUnRegisterCallBack(void);

void DRV_SENSOR_IfGetParllelPinPol(u32 SnrPad, u32 *HsyncPol, u32 *VsyncPol);

u32 DRV_SENSOR_IfGetParallelPinMsbShift(u32 nSNRPadID);

int DRV_SENSOR_IfSetSensorReset(u32 nSNRPadID, CUS_CLK_POL ePOL);

int DRV_SENSOR_IfSetSensorPdwn(u32 nSNRPadID, CUS_CLK_POL ePOL);

void DRV_SENSOR_IfCtxInit(void);

MI_S32 DRV_SENSOR_IfRegisterSensorI2CSlaveId(MI_U32 nSNRPadID, MI_U32 Slaveid);

MI_S32 DRV_SENSOR_IfRegisterPlaneI2CSlaveId(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_U32 Slaveid);

int DRV_SENSOR_IfExSetMclk(MI_U32 nSNRPadID, MI_U32 mclk);

int DRV_SENSOR_IfExSetLaneNum(MI_U32 nSNRPadID, int uNumLane);

int DRV_SENSOR_IfExSetHdrLaneNum(MI_U32 uSNRPadID, MI_U8 uPlaneId, MI_U8 uNumLane);

int DRV_SENSOR_IfSetAnaLaneSelect(MI_U32 usmipi_pad, MI_U32 lane_num, unsigned char *laneselect);

int DRV_SENSOR_IfSetAnaLaneSwap(MI_U32 usmipi_pad, MI_U32 lane_num, unsigned char *Swap);

MI_S32 DRV_SENSOR_IfSensorHandleVer(MI_U32 version_major, MI_U32 version_minor);

MI_S32 DRV_SENSOR_IfSensorIFVer(MI_U32 version_major, MI_U32 version_minor);

MI_S32 DRV_SENSOR_IfSensorI2CVer(MI_U32 version_major, MI_U32 version_minor);

MI_S32 DRV_SENSOR_IfGetUserDefInfo(u32 idx, CUS_UserDefSnrInfo_t *pstUserDefInfo);

MI_S32 DRV_SENSOR_IfRegisterSensorDriverEx(MI_U32 nSNRPadID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData);

MI_S32 DRV_SENSOR_IfRegisterSensorDriver(MI_U32 nSNRPadID, SensorInitHandle pfnSensorInitHandle);

MI_S32 DRV_SENSOR_IfRegisterPlaneDriverEx(MI_U32 nSNRPadID, MI_U32 nPlaneID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData);

MI_S32 DRV_SENSOR_IfRegisterPlaneDriver(MI_U32 nSNRPadID, MI_U32 nPlaneID, SensorInitHandle pfnSensorInitHandle);

MI_S32 DRV_SENSOR_IfExist(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IfStrDefault(struct __ss_cus_sensor *handle, MI_U32 nSNRPadID, CUS_SENSOR_STR_MODE Mode, MI_U8 nOffset);

MI_S32 DRV_SENSOR_IfEarlyInitStreamOn(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IfGetPlaneMode(MI_U32 nSNRPadID, MI_U8 *nPlaneMode);

MI_S32 DRV_SENSOR_IfGetPlaneInfoByChn(MI_U32 nChn, SensorPlaneInfo_t *pInfo);

MI_U32 DRV_SENSOR_IfGetShutterGainShare(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IfRelease(MI_U32 nSNRPadID);

MI_U32 DRV_SENSOR_IfTryShutter(MI_U32 nChn, MI_U32 us);

MI_S32 DRV_SENSOR_IfSetUs(MI_U32 nChn, MI_U32 us);

MI_S32 DRV_SENSOR_IfGetUs(MI_U32 nChn, MI_U32 *us);

MI_S32 DRV_SENSOR_IfSetGain(MI_U32 nChn, MI_U32 gain);

MI_U32 DRV_SENSOR_IfTryGain(MI_U32 nChn, MI_U32 gain);

MI_S32 DRV_SENSOR_IfGetGain(MI_U32 nChn, MI_U32 *gain);

MI_S32 DRV_SENSOR_IfSetISPConverStatus(MI_U32 nChn, MI_BOOL bStable);

MI_S32 DRV_SENSOR_IfSwitchId(MI_U32 nSNRPadID, MI_U32 SensorId);

MI_S32 DRV_SENSOR_IfGetCurSwitchId(MI_U32 nSNRPadID, MI_U32 *pu32SensorId);

s32 DRV_SENSOR_IfRegBankAddrMap(void);

void DRV_SENSOR_IfInitRxPadAttr(void);

MI_S32 DRV_SENSOR_IfInitCommon(void);

MI_S32 DRV_SENSOR_IfDeinitCommon(void);

MI_S32 DRV_SENSOR_IfI2cRead(MI_U32 eSNRPADId, SensorI2cParam_t *pParam);

MI_S32 DRV_SENSOR_IfI2cWrite(MI_U32 eSNRPADId, const SensorI2cParam_t *pParam);

s32 DRV_SENSOR_SetEarlyInitSetting(u32 nSNRPadID, EarlyInitSensorInfo_t *tEarlyInfo);

MI_S32 DRV_SENSOR_IfEarlyInitSync(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IfGetSnrInfo(MI_U32 eSNRPADId, MI_SNR_INTERNAL_Info_t *pstSnrInfo);

void DRV_SENSOR_IfDev2SnrPadCtxInit(void);

int DRV_SENSOR_IfSetDev2SnrPadMap(u8 nVifGroup, u8 nVifDev, u8 nSnrPad, u8 nPlaneId);

int DRV_SENSOR_IfDev2SnrPadId(u8 nVifGroup, u8 nVifDev, u8 *nSnrPad, u8 *nPlaneId);

u32 DRV_SENSOR_IfGetGroupIdBySnrPadId(u32 nSNRPadID);

int DRV_SENSOR_IfSnrPad2GroupId(u8 u8SNRPadID, u8 *u8GroupID, u8 *u8PlaneID);

void DRV_SENSOR_IfFrameEndNotify(u32 ch);

void DRV_SENSOR_IfFrameStartNotify(MI_U32 ch, void *pData);

MI_S32 DRV_SENSOR_IfRegisterVcmDriver(MI_U32 nSNRPadID, VcmInitHandle pfnVcmInitHandle);

MI_S32 DRV_SENSOR_IfReleaseVcmDriver(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IfVcmSetPos(MI_U32 nChn, MI_U32 pos);

MI_S32 DRV_SENSOR_IfVcmGetCurPos(MI_U32 nChn, MI_U32 *cur_pos);

MI_S32 DRV_SENSOR_IfVcmGetMinMaxPos(MI_U32 nChn, MI_U32 *min_pos, MI_U32 *max_pos);

MI_S32 DRV_SENSOR_IfGetCsiRecvSize(MI_U32 nSNRPadID, MI_U32 *PixelCnt, MI_U32 *LineCnt, MI_BOOL clearEnable);

MI_S32 DRV_SENSOR_IfGetHDRCompCurve(MI_U32 nChn, SensorCompCurveInfo_t *tCurveInfo);

MI_S32 DRV_SENSOR_IfGetHDRCompCurveTab(MI_U32 nChn, SensorCompCurveTab_t *tCurveTab);

MI_S32 DRV_SENSOR_IfGetTempInfo(MI_U32 nChn, MI_U32 *pu32Temp);

int DRV_SENSOR_IfSetRegToSnrDirect(u32 vifChn, void *pstSnrRgeInfo);

unsigned int SENSORIF_MODULE_SensorNumMaxGet(void);

#endif
