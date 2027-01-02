#ifndef _CALIBRATION_H_
#define _CALIBRATION_H_

#include "hal_ms_isp.h"
#include "drv_ms_isp_hal.h"
#include "drv_ms_cus_sensor.h"
#include "drv_ms_camera_sensor.h"
#include "drv_cam_iq.h"
#include "drv_cam_autowhitebalance.h"
#include "drv_cam_autofocus.h"
#include "drv_cam_autoexposure.h"
#include "calibration_api.h"
#include "MsTypes.h"

struct __calibration_handle_t;
struct __camsensor_handle_t;

typedef enum
{
    CALIB_COLOR_R = 0,
    CALIB_COLOR_G = 1,
    CALIB_COLOR_B = 2,
    CALIB_COLOR_Y = 3,
    CALIB_COLOR_GR = 4,
    CALIB_COLOR_GB = 5,
} CALIB_COLOR;

typedef struct
{
    u32 init_shutter;
    u16 init_gain;
    u8 gain_interval;
    u16 min_gain;
    u8 done;
} CALIB_MIN_GAIN;

typedef struct
{
    u32 index;
    u32 r_value;
    u32 g_value;
    u32 b_value;
    u32 y_value;
} CALIB_LINEARITY_POINT;

typedef struct
{
    u16 weight_x;
    u16 weight_y;
    u16 weight_tbl[16];
} CALIB_OB_CFG;

typedef struct
{
    u16 raw_thd;
    u16 diff_thd;
} CALIB_DPC_CFG;

typedef struct
{
    u16 table_length;
    u16 center_x;
    u16 center_y;
    u16 interval_shift;
    u16 targetRatioRGB;
    double *pfLSgain[3];
    u16 *pLSgain[3];
    u16 grid_x;
    u16 grid_y;
    u16 *pRgain;
    u16 *pGgain;
    u16 *pBgain;
} CALIB_LSC_DATA;

typedef struct
{
    u32 r_value;
    u32 g_value;
    u32 b_value;
    u32 gr_value;
    u32 gb_value;
    u32 min_value;
    u32 ratio;
    u32 CaliGain;
    bool FullAuto;
} CALIB_OB_DATA;

typedef struct
{
    bool bClusterFlag;
    u16 iWeightStatistics;
    u16 idx_x;
    u16 idx_y;
    u32 index;
} CALIB_SDC_INFO;

typedef struct
{
    u32 u4SdcIndex;
    u32 u4SdcIndexMax;
    u32 u4TotalSortCounts;
    u32 u4WeightSortCounts;
    u32 u4ClusterSortCounts;
    CALIB_SDC_INFO *pSdcData;
} CALIB_SDC_ATTRIBUTE;

typedef struct
{
    SDC_CALI_CTRL_ITEM eItem;
    u8 uCaliImgNum;
    u8 uCaliInvalidRatio;
    u8 uCaliMixerRatio;
    u16 u2CaliValidValue;
    u32 u4CaliFlag;
    u32 u4CaliClusterAmount;
    u32 u4CaliTotalAmount;
    ISP_CALI_INFO sdcTable[256];
} SDC_CALI_DATA;

typedef int (*Calib_GetMinSaturationGain)(struct __calibration_handle_t *, void *);
typedef int (*Calib_GainLinearity)(struct __calibration_handle_t *, void *);
typedef int (*Calib_ShutterLinearity)(struct __calibration_handle_t *, void *);
typedef int (*Calib_GetOBLevel)(struct __calibration_handle_t *, void *);
typedef int (*Calib_GetLscGain)(struct __calibration_handle_t *, void *);
typedef int (*Calib_GetFPNTable)(struct __calibration_handle_t *, FPN_CALI_CTRL *, FPN_CALI_DATA *);
typedef int (*Calib_GetISO100)(struct __calibration_handle_t *, void *);
typedef int (*Calib_GetAwbTemperatureCurve)(struct __calibration_handle_t *, u32);
typedef int (*Calib_GetAwbWhitePointWindow)(struct __calibration_handle_t *, u32);
typedef int (*Calib_GetDpcDarkPixels)(struct __calibration_handle_t *, CALIB_DPC_CFG *, void *);
typedef int (*Calib_GetDpcBrightPixels)(struct __calibration_handle_t *, CALIB_DPC_CFG *, void *);
typedef int (*Calib_GainStable)(struct __calibration_handle_t *, u32);
typedef int (*Calib_SaveCalibrationData)(struct __calibration_handle_t *, char *);
typedef int (*Calib_SetSourceType)(struct __calibration_handle_t *, u8);
typedef int (*Calib_SetAmbientLv)(struct __calibration_handle_t *, u16);
typedef int (*Calib_SetSDCPara)(struct __calibration_handle_t *, SDC_CALI_CTRL *);
typedef int (*Calib_GetSDCPara)(struct __calibration_handle_t *, SDC_CALI_CTRL *);
typedef int (*Calib_SetSDCData)(struct __calibration_handle_t *, void *);
typedef int (*Calib_GetSDCData)(struct __calibration_handle_t *, void *);
typedef int (*Calib_CalculateSDC)(struct __calibration_handle_t *);
typedef int (*Calib_GetCalcSDCResult)(struct __calibration_handle_t *, void *);
typedef void (*Calib_TESTPIN)(struct __calibration_handle_t *);
typedef int (*Calib_GetDebugInfo)(struct __calibration_handle_t *, void *);
typedef int (*Calib_SetDebugInfoByItem)(struct __calibration_handle_t *, void *, u32);
typedef int (*Calib_GetDebugInfoByItem)(struct __calibration_handle_t *, void *, u32);
typedef int (*Calib_GetParamFromCfg)(struct __calibration_handle_t *);
typedef int (*Calib_SetParamToCfg)(struct __calibration_handle_t *);
typedef int (*Calib_API_Cali_Set_MinGain)(struct __calibration_handle_t *, MS_U32, MS_U16, MS_U8, MS_U16 *);
typedef int (*Calib_API_Cali_Set_ShutterLinearity)(struct __calibration_handle_t *, MS_U32 *, MS_U32 *);
typedef int (*Calib_API_Cali_Set_GainLinearity)(struct __calibration_handle_t *, MS_U32, MS_U32 *, MS_U16, MS_U16, MS_U32 *, MS_U16 *);
typedef int (*Calib_API_Cali_Set_ISO100)(struct __calibration_handle_t *, MS_U16, MS_U16, MS_U16, MS_U16, MS_U16, MS_S32 *, MS_S32 *, MS_U32 *, MS_U32 *);
typedef int (*Calib_API_Cali_Set_OBC)(struct __calibration_handle_t *, MS_U16, MS_U16 *, MS_U16 *, MS_U16 *, MS_U16 *, MS_U16 *, MS_U16 *, MS_U16 *);
typedef int (*Calib_API_Cali_ALSC)(struct __calibration_handle_t *, u8, u32, u16, u8 *);
typedef int (*Calib_API_Cali_Set_ALSC)(struct __calibration_handle_t *, u8, u32, u16, u8 *);
typedef int (*Calib_API_Cali_Get_MinGain)(struct __calibration_handle_t *, MS_U32 *, MS_U16 *, MS_U8 *, MS_U16 *);
typedef int (*Calib_API_Cali_Get_ShutterLinearity)(struct __calibration_handle_t *, MS_U32 *, MS_U32 *);
typedef int (*Calib_API_Cali_Get_GainLinearity)(struct __calibration_handle_t *, MS_U32 *, MS_U32 *, MS_U16 *, MS_U16 *, MS_U32 *, MS_U16 *);
typedef int (*Calib_API_Cali_Get_ISO100)(struct __calibration_handle_t *, MS_U16 *, MS_U16 *, MS_U16 *, MS_U16 *, MS_U16 *, MS_S32 *, MS_S32 *, MS_U32 *, MS_U32 *);
typedef int (*Calib_API_Cali_Get_OBC)(struct __calibration_handle_t *, MS_U16 *, MS_U16 *, MS_U16 *, MS_U16 *);
typedef int (*Calib_API_Cali_Get_ALSC)(struct __calibration_handle_t *, u8 *, u32 *, u16 *, u8 *);
typedef int (*Calib_API_Cali_Set_BV)(struct __calibration_handle_t *, MS_U16, MS_U16, MS_S32 *, MS_S32 *, MS_U32 *);
typedef int (*Calib_API_Cali_Get_BV)(struct __calibration_handle_t *, MS_S32 *, MS_S32 *, MS_U32 *);
typedef int (*Calib_API_Cali_MinGain_Apply)(struct __calibration_handle_t *, MS_U16 *);
typedef int (*Calib_API_Cali_ShutterLinearity_Apply)(struct __calibration_handle_t *, MS_U32 *);
typedef int (*Calib_API_Cali_GainLinearity_Apply)(struct __calibration_handle_t *, MS_U32 *, MS_U16 *);
typedef int (*Calib_API_Cali_Set_ALSC_v2)(struct __calibration_handle_t *, ALSC_CALI_CTRL *, ALSC_CALI_DATAv2 *);
typedef int (*Calib_API_Cali_ALSC_Apply)(iq_handle_t *, struct __calibration_handle_t *, ALSC_CALI_DATAv2 *);
typedef int (*Calib_API_Cali_OBC_Apply)(struct __calibration_handle_t *, iq_handle_t *, MS_U16, MS_U16, MS_U16, MS_U16);
typedef int (*Calib_API_Cali_SDC_Apply)(struct __calibration_handle_t *, void *, void *);
typedef int (*Calib_API_Cali_Set_FPN)(struct __calibration_handle_t *, FPN_CALI_CTRL *, FPN_CALI_DATA *);
typedef int (*Calib_API_Cali_FPN_Apply)(struct __calibration_handle_t *, iq_handle_t *, FPN_CALI_DATA *);
struct __calibration_handle_t
{
    u8 source_type;
    u32 sensor_expotime;
    u32 sensor_gain;
    u32 raw_addr;
    u32 raw_limit;
    u32 raw_max;
    u8 center_ratio;
    u16 grid_x;
    u16 grid_y;
    u32 light_lv;
    bool enable_rawob;
    u32 *pStatistics;
    u16 *pRGBData[3];
    u16 *pRGBData_Grid[3];
    u32 awb_lightnum;
    u32 *pAwbLightRG;
    u32 *pAwbLightBG;
    u32 *pAwbRGainRatio;
    u32 *pAwbBGainRatio;
    CALIB_MIN_GAIN min_gain_cfg;
    CALIB_OB_CFG obcfg;
    u32 min_gain;
    CALIB_OB_DATA ob_data;
    CALIB_LSC_DATA lsc_data;
    u16 static_dpc_dark_tbl[256][2];
    u16 static_dpc_hot_tbl[256][2];
    CUS_GAIN_GAP_ARRAY pGainRemove[16];
    u32 remove_num;
    AE_CALIDATA strCaliData;
    u16 param_sensor_lin_luma_max;
    u16 param_sensor_lin_thd;
    u16 param_obc_target;
    u16 param_obc_wei_tbl[9];
    u8 use_init_setting;
    u32 dbgData[8];
    ISP_CROP_WIN crop_win;
    SDC_CALI_DATA sdc_cali_data;
    Calib_SetSourceType pCalib_SetSourceType;
    Calib_GetMinSaturationGain pCalib_GetMinSaturationGain;
    Calib_ShutterLinearity pCalib_ShutterLinearity;
    Calib_GainLinearity pCalib_GainLinearity;
    Calib_GetOBLevel pCalib_GetOBLevel;
    Calib_GetLscGain pCalib_GetLscGain;
    Calib_GetFPNTable pCalib_GetFPNTable;
    Calib_SetAmbientLv pCalib_SetAmbientLv;
    Calib_GetISO100 pCalib_GetISO100;
    Calib_GetAwbTemperatureCurve pCalib_GetAwbTemperatureCurve;
    Calib_GetAwbWhitePointWindow pCalib_GetAwbWhitePointWindow;
    Calib_GetDpcDarkPixels pCalib_GetDpcDarkPixels;
    Calib_GetDpcBrightPixels pCalib_GetDpcBrightPixels;
    Calib_GainStable pCalib_GainStable;
    Calib_SaveCalibrationData pCalib_SaveCalibrationData;
    Calib_GetDebugInfo pCalib_GetDebugInfo;
    Calib_GetDebugInfoByItem pCalib_GetDebugInfoByItem;
    Calib_SetDebugInfoByItem pCalib_SetDebugInfoByItem;
    Calib_GetParamFromCfg pCalib_GetParamFromCfg;
    Calib_SetParamToCfg pCalib_SetParamToCfg;
    Calib_SetSDCPara pCalib_SetSDCPara;
    Calib_GetSDCPara pCalib_GetSDCPara;
    Calib_SetSDCData pCalib_SetSDCData;
    Calib_GetSDCData pCalib_GetSDCData;
    Calib_CalculateSDC pCalib_CalculateSDC;
    Calib_GetCalcSDCResult pCalib_GetCalcSDCResult;
    Calib_TESTPIN pCalib_TESTPIN;
    Calib_API_Cali_Set_MinGain pCalib_API_Cali_Set_MinGain;
    Calib_API_Cali_Get_MinGain pCalib_API_Cali_Get_MinGain;
    Calib_API_Cali_Set_ShutterLinearity pCalib_API_Cali_Set_ShutterLinearity;
    Calib_API_Cali_Get_ShutterLinearity pCalib_API_Cali_Get_ShutterLinearity;
    Calib_API_Cali_Set_GainLinearity pCalib_API_Cali_Set_GainLinearity;
    Calib_API_Cali_Get_GainLinearity pCalib_API_Cali_Get_GainLinearity;
    Calib_API_Cali_Set_ISO100 pCalib_API_Cali_Set_ISO100;
    Calib_API_Cali_Get_ISO100 pCalib_API_Cali_Get_ISO100;
    Calib_API_Cali_Set_OBC pCalib_API_Cali_Set_OBC;
    Calib_API_Cali_Get_OBC pCalib_API_Cali_Get_OBC;
    Calib_API_Cali_ALSC pCalib_API_Cali_ALSC;
    Calib_API_Cali_Set_ALSC pCalib_API_Cali_Set_ALSC;
    Calib_API_Cali_Get_ALSC pCalib_API_Cali_Get_ALSC;
    Calib_API_Cali_Set_BV pCalib_API_Cali_Set_BV;
    Calib_API_Cali_Get_BV pCalib_API_Cali_Get_BV;
    Calib_API_Cali_MinGain_Apply pCalib_API_Cali_MinGain_Apply;
    Calib_API_Cali_ShutterLinearity_Apply pCalib_API_Cali_ShutterLinearity_Apply;
    Calib_API_Cali_GainLinearity_Apply pCalib_API_Cali_GainLinearity_Apply;
    Calib_API_Cali_Set_ALSC_v2 pCalib_API_Cali_Set_ALSC_v2;
    Calib_API_Cali_ALSC_Apply pCalib_API_Cali_ALSC_Apply;
    Calib_API_Cali_OBC_Apply pCalib_API_Cali_OBC_Apply;
    Calib_API_Cali_SDC_Apply pCalib_API_Cali_SDC_Apply;
    Calib_API_Cali_Set_FPN pCalib_API_Cali_Set_FPN;
    Calib_API_Cali_FPN_Apply pCalib_API_Cali_FPN_Apply;
    const camsensor_res *pSupportRes;
    cam_ae_handle_t *ae;
    cam_af_handle_t *af;
    cam_awb_handle_t *awb;
    camsensor_handle_t *sensor;
    isp_hal_handle_t *isp;
    iq_handle_t *iq;
};

typedef struct __calibration_handle_t calibration_handle_t;
u32 calib_handle_init(void *handle, isp_hal_handle_t *isp, cam_ae_handle_t *ae, cam_awb_handle_t *awb, struct __camsensor_handle_t *sensor, iq_handle_t *iq);
u32 calib_handle_release(void *phandle);

#endif
