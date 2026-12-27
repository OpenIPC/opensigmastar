#ifndef _HAL_DISP_ST_H_
#define _HAL_DISP_ST_H_

typedef struct MI_DISP_Csc_s MI_DISP_Csc_t;

#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"
#include "mi_disp_impl_datatype.h"

typedef enum
{
    E_HAL_DISP_ST_QUERY_RET_OK = 0,
    E_HAL_DISP_ST_QUERY_RET_CFGERR = 1,
    E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT = 2,
    E_HAL_DISP_ST_QUERY_RET_NONEED = 3,
    E_HAL_DISP_ST_QUERY_RET_IMPLICIT_ERR = 4,
} HAL_DISP_ST_QueryRet_e;

typedef enum
{
    E_HAL_DISP_ST_QUERY_DEVICE_INIT = 0,
    E_HAL_DISP_ST_QUERY_DEVICE_DEINIT = 1,
    E_HAL_DISP_ST_QUERY_DEVICE_ENABLE = 2,
    E_HAL_DISP_ST_QUERY_DEVICE_ATTACH = 3,
    E_HAL_DISP_ST_QUERY_DEVICE_DETACH = 4,
    E_HAL_DISP_ST_QUERY_DEVICE_BACKGROUND_COLOR = 5,
    E_HAL_DISP_ST_QUERY_DEVICE_INTERFACE = 6,
    E_HAL_DISP_ST_QUERY_DEVICE_OUTPUTTIMING = 7,
    E_HAL_DISP_ST_QUERY_DEVICE_PARAM = 8,
    E_HAL_DISP_ST_QUERY_DEVICE_COLORTEMP = 9,
    E_HAL_DISP_ST_QUERY_DEVICE_GAMMA_PARAM = 10,
    E_HAL_DISP_ST_QUERY_DEVICE_TIME_ZONE = 11,
    E_HAL_DISP_ST_QUERY_DEVICE_DISPLAY_INFO = 12,
    E_HAL_DISP_ST_QUERY_DEVICE_TIME_ZONE_CFG = 13,
    E_HAL_DISP_ST_QUERY_VIDEOLAYER_INIT = 14,
    E_HAL_DISP_ST_QUERY_VIDEOLAYER_ENABLE = 15,
    E_HAL_DISP_ST_QUERY_VIDEOLAYER_BIND = 16,
    E_HAL_DISP_ST_QUERY_VIDEOLAYER_UNBIND = 17,
    E_HAL_DISP_ST_QUERY_VIDEOLAYER_ATTR = 18,
    E_HAL_DISP_ST_QUERY_VIDEOLAYER_COMPRESS = 19,
    E_HAL_DISP_ST_QUERY_VIDEOLAYER_PRIORITY = 20,
    E_HAL_DISP_ST_QUERY_VIDEOLAYER_BUFFER_FIRE = 21,
    E_HAL_DISP_ST_QUERY_VIDEOLAYER_CHECK_FIRE = 22,
    E_HAL_DISP_ST_QUERY_INPUTPORT_INIT = 23,
    E_HAL_DISP_ST_QUERY_INPUTPORT_ENABLE = 24,
    E_HAL_DISP_ST_QUERY_INPUTPORT_ATTR = 25,
    E_HAL_DISP_ST_QUERY_INPUTPORT_SHOW = 26,
    E_HAL_DISP_ST_QUERY_INPUTPORT_HIDE = 27,
    E_HAL_DISP_ST_QUERY_INPUTPORT_BEGIN = 28,
    E_HAL_DISP_ST_QUERY_INPUTPORT_END = 29,
    E_HAL_DISP_ST_QUERY_INPUTPORT_FLIP = 30,
    E_HAL_DISP_ST_QUERY_INPUTPORT_ROTATE = 31,
    E_HAL_DISP_ST_QUERY_INPUTPORT_CROP = 32,
    E_HAL_DISP_ST_QUERY_INPUTPORT_RING_BUFF_ATTR = 33,
    E_HAL_DISP_ST_QUERY_INPUTPORT_IMIADDR = 34,
    E_HAL_DISP_ST_QUERY_CLK_SET = 35,
    E_HAL_DISP_ST_QUERY_CLK_GET = 36,
    E_HAL_DISP_ST_QUERY_PQ_SET = 37,
    E_HAL_DISP_ST_QUERY_PQ_GET = 38,
    E_HAL_DISP_ST_QUERY_DRVTURNING_SET = 39,
    E_HAL_DISP_ST_QUERY_DRVTURNING_GET = 40,
    E_HAL_DISP_ST_QUERY_DBGMG_GET = 41,
    E_HAL_DISP_ST_QUERY_REG_ACCESS = 42,
    E_HAL_DISP_ST_QUERY_REG_FLIP = 43,
    E_HAL_DISP_ST_QUERY_REG_WAITDONE = 44,
    E_HAL_DISP_ST_QUERY_DEACTIVE = 45,
    E_HAL_DISP_ST_QUERY_DMA_INIT = 46,
    E_HAL_DISP_ST_QUERY_DMA_DEINIT = 47,
    E_HAL_DISP_ST_QUERY_DMA_BIND = 48,
    E_HAL_DISP_ST_QUERY_DMA_UNBIND = 49,
    E_HAL_DISP_ST_QUERY_DMA_ATTR = 50,
    E_HAL_DISP_ST_QUERY_DMA_BUFFERATTR = 51,
    E_HAL_DISP_ST_QUERY_HW_INFO = 52,
    E_HAL_DISP_ST_QUERY_CLK_INIT = 53,
    E_HAL_DISP_ST_QUERY_CMDQINF = 54,
    E_HAL_DISP_ST_QUERY_INTERCFG_SET = 55,
    E_HAL_DISP_ST_QUERY_INTERCFG_GET = 56,
    E_HAL_DISP_ST_QUERY_DEVICE_PARAM_GET = 57,
    E_HAL_DISP_ST_QUERY_DEVICE_CAPABILITY_GET = 58,
    E_HAL_DISP_ST_QUERY_VIDLAYER_CAPABILITY_GET = 59,
    E_HAL_DISP_ST_QUERY_INTERFACE_CAPABILITY_GET = 60,
    E_HAL_DISP_ST_QUERY_DMA_CAPABILITY_GET = 61,
    E_HAL_DISP_ST_QUERY_SUSPEND = 62,
    E_HAL_DISP_ST_QUERY_RESUME = 63,
    E_HAL_DISP_ST_QUERY_PNL_UNIFIED_PARAM_SET = 64,
    E_HAL_DISP_ST_QUERY_PNL_UNIFIED_PARAM_GET = 65,
    E_HAL_DISP_ST_QUERY_PNL_POWER_SET = 66,
    E_HAL_DISP_ST_QUERY_PNL_MIPIDSI_CMD_WRITE = 67,
    E_HAL_DISP_ST_QUERY_PNL_MIPIDSI_CMD_READ = 68,
    E_HAL_DISP_ST_QUERY_FPLL_LOCK_STATUS_GET = 69,
    E_HAL_DISP_ST_QUERY_MAX = 70,
} HAL_DISP_ST_QueryType_e;

typedef enum
{
    E_HAL_DISP_ST_HW_INFO_DEVICE = 0,
    E_HAL_DISP_ST_HW_INFO_VIDEOLAYER = 1,
    E_HAL_DISP_ST_HW_INFO_INPUTPORT = 2,
    E_HAL_DISP_ST_HW_INFO_DMA = 3,
    E_HAL_DISP_ST_HW_INFO_NUM = 4,
} HAL_DISP_ST_HwInfoType_e;

typedef enum
{
    E_HAL_DISP_ST_COLOR_SPACE_YCC_BT601 = 1,
    E_HAL_DISP_ST_COLOR_SPACE_YCC_BT709 = 2,
    E_HAL_DISP_ST_COLOR_SPACE_YCC_BT2020 = 4,
    E_HAL_DISP_ST_COLOR_SPACE_YCC_BT2100 = 8,
    E_HAL_DISP_ST_COLOR_SPACE_YUV = 255,
    E_HAL_DISP_ST_COLOR_SPACE_RGB_SDTV = 256,
    E_HAL_DISP_ST_COLOR_SPACE_RGB_HDTV = 512,
    E_HAL_DISP_ST_COLOR_SPACE_RGB_UHDTV = 1024,
    E_HAL_DISP_ST_COLOR_SPACE_RGB_SRGB = 2048,
    E_HAL_DISP_ST_COLOR_SPACE_RGB = 65280,
    E_HAL_DISP_ST_COLOR_SPACE_HSI = 65536,
} HAL_DISP_ST_ColorSpaceType_e;

typedef enum
{
    E_HAL_DISP_ST_DRV_TURNING_RGB = 0,
    E_HAL_DISP_ST_DRV_TURNING_CVBS = 1,
    E_HAL_DISP_ST_DRV_TRUNING_NUM = 2,
} HAL_DISP_ST_DrvTruningType_e;

typedef struct
{
    HAL_DISP_ST_QueryType_e enQueryType;
    void *pInCfg;
    MI_U32 u32CfgSize;
} HAL_DISP_ST_QueryInConfig_t;

typedef struct
{
    HAL_DISP_ST_QueryRet_e enQueryRet;
    void (*pSetFunc)(void *, void *);
} HAL_DISP_ST_QueryOutConfig_t;

typedef struct
{
    HAL_DISP_ST_QueryInConfig_t stInCfg;
    HAL_DISP_ST_QueryOutConfig_t stOutCfg;
} HAL_DISP_ST_QueryConfig_t;

typedef struct
{
    MI_U8 u8bTimegenStart;
    MI_U8 u8bBootInit;
    MI_U8 u8bInterfaceChange;
    MI_U8 u8bTimegenChange;
    MI_U16 u16Htotal;
    MI_U16 u16Vtotal;
    MI_U16 u16Fps;
    MI_U32 u32Dclk;
    MI_U32 u32Interface;
} HAL_DISP_ST_DeviceChangeTimingConfig_t;

typedef struct
{
    MI_U16 u16HsyncWidth;
    MI_U16 u16HsyncBackPorch;
    MI_U16 u16Hstart;
    MI_U16 u16Hactive;
    MI_U16 u16Htotal;
    MI_U16 u16VsyncWidth;
    MI_U16 u16VsyncBackPorch;
    MI_U16 u16Vstart;
    MI_U16 u16Vactive;
    MI_U16 u16Vtotal;
    MI_U16 u16Fps;
    MI_U16 u16SscStep;
    MI_U16 u16SscSpan;
    MI_U32 u32VSyncPeriod;
    MI_U32 u32VBackPorchPeriod;
    MI_U32 u32VActivePeriod;
    MI_U32 u32VFrontPorchPeriod;
    MI_U32 u32Dclk;
} HAL_DISP_ST_DeviceTimingConfig_t;

typedef struct
{
    MI_DISP_OutputTiming_e eTimeType;
    HAL_DISP_ST_DeviceTimingConfig_t stDeviceTimingCfg;
} HAL_DISP_ST_DeviceTimingInfo_t;

typedef struct
{
    MI_U8 bEnable;
    MI_DISP_Csc_t stCsc;
    MI_U32 u32Gain;
    MI_U32 u32Sharpness;
} HAL_DISP_ST_DeviceParam_t;

typedef struct
{
    MI_U8 bEn[3];
    MI_U32 u32Rate[3];
    MI_U32 u32Num;
} HAL_DISP_ST_ClkConfig_t;

typedef struct
{
    HAL_DISP_ST_DrvTruningType_e enType;
    MI_U16 u16Trim[4];
} HAL_DISP_ST_DrvTurningConfig_t;

typedef struct
{
    MI_U32 u32DbgmgFlags;
    void *pData;
} HAL_DISP_ST_DbgmgConfig_t;

typedef struct
{
    MI_U32 u32DevId;
    void *pCmdqInf;
} HAL_DISP_ST_CmdqInfConfig_t;

typedef struct
{
    HAL_DISP_ST_HwInfoType_e eType;
    MI_U32 u32Id;
    MI_U32 u32Count;
} HAL_DISP_ST_HwInfoConfig_t;

typedef struct
{
    MI_U8 bEn;
} HAL_DISP_ST_ClkInitConfig_t;

typedef struct
{
    MI_U32 u32DevId;
    MI_DISP_IMPL_MhalDeviceCapabilityConfig_t stDevCapCfg;
} HAL_DISP_ST_DeviceCapabilityConfig_t;

typedef struct
{
    MI_DISP_IMPL_MhalVideoLayerType_e eVidLayerType;
    MI_DISP_IMPL_MhalVideoLayerCapabilityConfig_t stVidLayerCapCfg;
} HAL_DISP_ST_VideoLayerCapabilityConfig_t;

typedef struct
{
    MI_U32 u32Interface;
    MI_DISP_IMPL_MhalInterfaceCapabilityConfig_t stInterfaceCapCfg;
} HAL_DISP_ST_InterfaceCapabilityConfig_t;

typedef struct
{
    MI_U32 u32DmaId;
    MI_DISP_IMPL_MhalDmaCapabiliytConfig_t stDmaCapCfg;
} HAL_DISP_ST_DmaCapabilitytConfig_t;

typedef struct
{
    MI_U8 bRotEn;
    MI_U32 u32InputPortId;
    MI_DISP_RotateMode_e eRotAng;
    MI_U16 u16RotSourceHeight;
    MI_U16 u16RotSourceWidth;
    MI_U8 bCropXEn;
    MI_U8 bCropYEn;
    MI_U16 u16ClipXNum;
    MI_U16 u16ClipXNumComp;
    MI_U16 u16ClipYNum;
    MI_U16 u16ClipYNumComp;
} HAL_DISP_ST_MopRotateConfig_t;

typedef struct
{
    MI_DISP_IMPL_MhalPreSuspendType_e enPreSuspendType;
    MI_U8 u8bSuspendEn;
    void *pData;
} HAL_DISP_ST_StrConfig_t;

typedef struct
{
    MI_U32 address;
    MI_U16 value;
} HAL_DISP_ST_PnlLpllTbl_t;

#endif
