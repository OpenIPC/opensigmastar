#ifndef _IMPL_SENSOR_DRV_INC_SENSORIF_DRV_SENSOR_IF_H_
#define _IMPL_SENSOR_DRV_INC_SENSORIF_DRV_SENSOR_IF_H_

#include "sensor/drv_sensor_earlyinit_datatype.h"
#include "sensor/drv_ss_cus_sensor.h"
#include "sensor/drv_ss_cus_vcm.h"
#include "mhal_common.h"
#include "../../../mi/inc/mi_syscfg_sensor_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sensor_datatype.h"
#include "mi_sys_datatype.h"

struct MI_SNR_Info_s
{
    MI_SYS_WindowRect_t stActiveRect;
    MI_U32 u32FrameLengthLine;
    MI_U32 u32FrameActiveLine;
    MI_U32 u32RowTime;
    MI_U32 u32FrameRate;
    MI_U32 u32PixelSize;
};

typedef struct MI_SNR_Info_s MI_SNR_INTERNAL_Info_t;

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

typedef struct
{
    MI_U32 length;
    MI_U32 max;
    MI_U32 min;
    MI_U32 step;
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

struct DrvSnrVifDev2SnrPad_s
{
    u8 snr_pad;
    u8 plane_id[4];
};

typedef struct DrvSnrVifDev2SnrPad_s DrvSnrVifDev2SnrPad_t;

struct vif_to_sensorif_callback_s
{
    s32 (*skip_frame)(u32, u32);
};

typedef struct vif_to_sensorif_callback_s vif_to_sensorif_callback_t;

struct DrvSnrVifVsInfo_s
{
    u8 snr_pad;
    CUS_SNR_IR_FRAME_Type_e enType;
};

typedef struct DrvSnrVifVsInfo_s DrvSnrVifVsInfo_t;

void DRV_SENSOR_IF_CtxInit(void);

MI_S32 DRV_SENSOR_IF_InitCommon(void);

MI_S32 DRV_SENSOR_IF_DeinitCommon(void);

void DRV_SENSOR_IF_InitRxPadAttr(void);

s32 DRV_SENSOR_IF_RegBankAddrMap(void);

void DRV_SENSOR_IF_Dev2SnrPadCtxInit(void);

MI_S32 DRV_SENSOR_IF_SensorHandleVer(MI_U32 version_major, MI_U32 version_minor);

MI_S32 DRV_SENSOR_IF_SensorIFVer(MI_U32 version_major, MI_U32 version_minor);

MI_S32 DRV_SENSOR_IF_SensorI2CVer(MI_U32 version_major, MI_U32 version_minor);

MI_S32 DRV_SENSOR_IF_RegisterSensorDriver(MI_U32 nSNRPadID, SensorInitHandle pfnSensorInitHandle);

MI_S32 DRV_SENSOR_IF_RegisterSensorDriverEx(MI_U32 nSNRPadID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData);

MI_S32 DRV_SENSOR_IF_RegisterPlaneDriver(MI_U32 nSNRPadID, MI_U32 nPlaneID, SensorInitHandle pfnSensorInitHandle);

MI_S32 DRV_SENSOR_IF_RegisterPlaneDriverEx(MI_U32 nSNRPadID, MI_U32 nPlaneID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData);

MI_S32 DRV_SENSOR_IF_RegisterSensorI2CSlaveID(MI_U32 nSNRPadID, MI_U32 Slaveid);

MI_S32 DRV_SENSOR_IF_RegisterPlaneI2CSlaveID(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_U32 Slaveid);

MI_S32 DRV_SENSOR_IF_Release(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IF_Exist(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IF_Init(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IF_DeInit(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IF_Suspend(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IF_Resume(MI_U32 nSNRPadID, MI_BOOL bReOpen);

MI_S32 DRV_SENSOR_IF_EarlyInitSync(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IF_EarlyInitStreamOn(MI_U32 nSNRPadID);

int _DRV_SENSOR_IF_SetVifSetIoPad(u32 nSNRPadID, CUS_SENIF_BUS eBusType, u32 nPara);

MI_S32 DRV_SENSOR_IF_ExSensorConvertMclk(MI_U32 mclk);

int DRV_SENSOR_IF_ExSetMclk(MI_U32 nSNRPadID, MI_U32 mclk);

int DRV_SENSOR_IF_ExSetLaneNum(MI_U32 nSNRPadID, int uNumLane);

int DRV_SENSOR_IF_ExSetHdrLaneNum(MI_U32 uSNRPadID, MI_U8 uPlaneId, MI_U8 uNumLane);

int DRV_SENSOR_IF_SetAnaLaneSelect(MI_U32 usmipi_pad, MI_U32 lane_num, unsigned char *laneselect);

int DRV_SENSOR_IF_SetAnaLaneSwap(MI_U32 usmipi_pad, MI_U32 lane_num, unsigned char *Swap);

int DRV_SENSOR_IF_SetExternalConfig(int u32SnrPad, int eHwClass, MI_SYSCFG_SENSOR_ExternalConfig_t *puExtCfg);

void DRV_SENSOR_IF_GetParllelPinPol(u32 SnrPad, u32 *HsyncPol, u32 *VsyncPol);

u32 DRV_SENSOR_IF_GetParallelPinMsbShift(u32 nSNRPadID);

MI_S32 DRV_SENSOR_IF_SetPlaneMode(MI_U32 nSNRPadID, MI_U8 nEnable);

MI_S32 DRV_SENSOR_IF_GetPlaneMode(MI_U32 nSNRPadID, MI_U8 *nPlaneMode);

MI_S32 DRV_SENSOR_IF_GetInfo(MI_U32 nSNRPadID, MI_SNR_PADInfo_t *pInfo);

MI_S32 DRV_SENSOR_IF_GetSnrInfo(MI_U32 eSNRPADId, MI_SNR_INTERNAL_Info_t *pstSnrInfo);

MI_S32 DRV_SENSOR_IF_GetPlaneInfo(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_SNR_PlaneInfo_t *pInfo);

MI_S32 DRV_SENSOR_IF_GetPlaneInfoByChn(MI_U32 nChn, SensorPlaneInfo_t *pInfo);

MI_U32 DRV_SENSOR_IF_TryShutter(MI_U32 nChn, MI_U32 us);

MI_S32 DRV_SENSOR_IF_SetUs(MI_U32 nChn, MI_U32 us);

MI_S32 DRV_SENSOR_IF_GetUs(MI_U32 nChn, MI_U32 *us);

MI_U32 DRV_SENSOR_IF_TryGain(MI_U32 nChn, MI_U32 gain);

MI_S32 DRV_SENSOR_IF_SetGain(MI_U32 nChn, MI_U32 gain);

MI_S32 DRV_SENSOR_IF_GetGain(MI_U32 nChn, MI_U32 *gain);

MI_S32 DRV_SENSOR_IF_AeNotify(MI_U32 nChn, SensorNotifyType_e eStage);

void DRV_SENSOR_IF_FrameEndNotify(u32 ch);

MI_S32 DRV_SENSOR_IF_SetOrien(MI_U32 nSNRPadID, MS_BOOL bMirror, MS_BOOL bFlip);

MI_S32 DRV_SENSOR_IF_GetOrien(MI_U32 nSNRPadID, MS_BOOL *bMirror, MS_BOOL *bFlip);

MI_S32 DRV_SENSOR_IF_SetFPS(MI_U32 nSNRPadID, MI_U32 fps);

MI_S32 DRV_SENSOR_IF_GetFPS(MI_U32 nSNRPadID, MI_U32 *fps);

MI_S32 DRV_SENSOR_IF_SwitchId(MI_U32 nSNRPadID, MI_U32 SensorId);

MI_S32 DRV_SENSOR_IF_GetCurSwitchId(MI_U32 nSNRPadID, MI_U32 *pu32SensorId);

MI_S32 DRV_SENSOR_IF_SetRes(MI_U32 nSNRPadID, MI_U32 res_idx);

MI_S32 DRV_SENSOR_IF_QueryResCount(MI_U32 nSNRPadID, MI_U32 *count);

MI_S32 DRV_SENSOR_IF_GetRes(MI_U32 nSNRPadID, MI_U32 res_idx, MI_SNR_Res_t *res);

MI_S32 DRV_SENSOR_IF_GetCurRes(MI_U32 nSNRPadID, MI_U8 *cur_idx, MI_SNR_Res_t *res);

MI_S32 DRV_SENSOR_IF_CustFunction(MI_U32 nSNRPadID, MI_U32 nCmdID, void *pParam);

MI_S32 DRV_SENSOR_IF_GetAnadecSrcAttr(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_SNR_Anadec_SrcAttr_t *psrcAttr);

MI_S32 DRV_SENSOR_IF_SetAnadecSrcAttr(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_SNR_Anadec_SrcAttr_t *psrcAttr);

MI_S32 DRV_SENSOR_IF_I2cRead(MI_U32 eSNRPADId, SensorI2cParam_t *pParam);

MI_S32 DRV_SENSOR_IF_I2cWrite(MI_U32 eSNRPADId, const SensorI2cParam_t *pParam);

MI_S32 DRV_SENSOR_IF_GetUserDefInfo(u32 idx, CUS_UserDefSnrInfo_t *pstUserDefInfo);

MI_S32 DRV_SENSOR_IF_ShowInfo(void *m);

int DRV_SENSOR_IF_SetDev2SnrPadMap(u8 nVifGroup, u8 nVifDev, u8 nSnrPad, u8 nPlaneId);

int DRV_SENSOR_IF_Dev2SnrPadId(u8 nVifGroup, u8 nVifDev, u8 *nSnrPad, u8 *nPlaneId);

int DRV_SENSOR_IF_SnrPad2GroupId(u8 u8SNRPadID, u8 *u8GroupID, u8 *u8PlaneID);

void _DRV_SENSOR_IF_Register_CallBack(vif_to_sensorif_callback_t callback);

void _DRV_SENSOR_IF_UnRegister_CallBack(void);

MI_S32 _DRV_SENSOR_IF_SetSkipFrame(MI_U32 idx, MI_U32 fps, MI_U32 cnt);

MI_S32 _DRV_SENSOR_IF_SetUserDefInfo(u32 idx, CUS_UserDefSnrInfo_t stUserDefInfo);

s32 DrvSensorSetEarlyInitSetting(u32 nSNRPadID, EarlyInitSensorInfo_t *tEarlyInfo);

s32 DRV_SENSOR_ClkInit(u32 u32ClkHanlerID);

s32 DRV_SENSOR_ClkEnable(u32 u32ClkHanlerID);

s32 DRV_SENSOR_ClkDisable(u32 u32ClkHanlerID);

s32 DRV_SENSOR_ClkSetRate(u32 u32ClkHanlerID, u32 u32Rate);

s32 DRV_SENSOR_ClkDeInit(void);

MI_S32 DRV_SENSOR_IF_IrControl(MI_U32 nSNRPadID, CUS_SNR_IR_Attr_t *pstIrCfg);

void DRV_SENSOR_IF_FrameStartNotify(MI_U32 ch, void *pData);

MI_S32 DRV_SENSOR_IF_SetISPConverStatus(MI_U32 nChn, MI_BOOL bStable);

u32 DRV_SENSOR_IF_GetDevIdBySnrPadId(u32 nSNRPadID);

MI_S32 DRV_SENSOR_IF_RegisterVcmDriver(MI_U32 nSNRPadID, VcmInitHandle pfnVcmInitHandle);

MI_S32 DRV_SENSOR_IF_ReleaseVcmDriver(MI_U32 nSNRPadID);

MI_S32 DRV_SENSOR_IF_VcmSetPos(MI_U32 nChn, MI_U32 pos);

MI_S32 DRV_SENSOR_IF_VcmGetCurPos(MI_U32 nChn, MI_U32 *cur_pos);

MI_S32 DRV_SENSOR_IF_VcmGetMinMaxPos(MI_U32 nChn, MI_U32 *min_pos, MI_U32 *max_pos);

#endif
