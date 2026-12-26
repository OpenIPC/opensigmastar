#ifndef _DRV_DISP_CTX_H_
#define _DRV_DISP_CTX_H_

typedef struct DRV_DISP_CTX_List_s DRV_DISP_CTX_List_t;
typedef struct HAL_DISP_COLOR_Config_s HAL_DISP_COLOR_Config_t;
typedef struct MI_DISP_GammaParam_s MI_DISP_GammaParam_t;
typedef struct MI_DISP_InputPortAttr_s MI_DISP_InputPortAttr_t;
typedef struct MI_DISP_RotateConfig_s MI_DISP_RotateConfig_t;
typedef struct MI_DISP_VidWin_Rect_s MI_DISP_VidWinRect_t;
typedef struct MI_DISP_VideoLayerAttr_s MI_DISP_VideoLayerAttr_t;

#include "hal_disp.h"
#include "hal_disp_color.h"
#include "hal_disp_picture_if.h"
#include "hal_disp_st.h"
#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"
#include "mi_disp_impl_datatype.h"

typedef enum
{
    E_DRV_DISP_CTX_TYPE_DEVICE = 0,
    E_DRV_DISP_CTX_TYPE_VIDLAYER = 1,
    E_DRV_DISP_CTX_TYPE_INPUTPORT = 2,
    E_DRV_DISP_CTX_TYPE_DMA = 3,
    E_DRV_DISP_CTX_TYPE_MAX = 4,
} DRV_DISP_CTX_Type_e;

typedef struct DRV_DISP_CTX_List_s DRV_DISP_CTX_List_t;

struct DRV_DISP_CTX_List_s
{
    DRV_DISP_CTX_List_t *next;
    DRV_DISP_CTX_List_t *prev;
    void *entry;
};

typedef struct
{
    MI_U8 bUsedInputPort;
    MI_U32 u32PortId;
    MI_U8 bEnInPort;
    MI_U8 bChangeInPortSizeCfg;
    MI_U16 u16Hratio;
    MI_U16 u16Vratio;
    MI_DISP_IMPL_MhalVideoFrameData_t stFrameData;
    MI_DISP_IMPL_MhalVideoFrameData_t stImiData;
    MI_DISP_InputPortAttr_t stAttr;
    MI_DISP_VidWinRect_t stCrop;
    MI_DISP_RotateConfig_t stRot;
    MI_DISP_IMPL_MhalRingBufferAttr_t stRingBuffAttr;
    void *pstVidLayerContain;
    MI_U32 u32VidLayerBindType;
    MI_U16 u16FlipFrontPorchCnt;
} DRV_DISP_CTX_InputPortContain_t;

typedef struct
{
    MI_U8 bEnable;
    MI_U8 u8MergeToDevId;
    MI_DISP_IMPL_MhalVideoLayerType_e eVidLayerType;
    MI_U32 u32BindDevId;
    void *pstDevCtx;
    MI_DISP_VideoLayerAttr_t stAttr;
    MI_U32 u32Priority;
    MI_U32 u32RealOrder;
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain[1];
    HAL_DISP_ST_MopRotateConfig_t stRotCfg;
    DRV_DISP_CTX_List_t stVidList;
} DRV_DISP_CTX_VideoLayerContain_t;

typedef struct
{
    MI_U32 u32DmaId;
    MI_DISP_IMPL_MhalDmaInputConfig_t stInputCfg;
    MI_DISP_IMPL_MhalDmaOutputConfig_t stOutputCfg;
    MI_DISP_IMPL_MhalDmaBufferAttrConfig_t stBufferAttrCfg;
    void *pSrcDevContain;
    void *pDestDevContain;
    MI_U8 u8RingModeEn;
    MI_U16 u16RingMdChange;
} DRV_DISP_CTX_DmaContain_t;

typedef struct
{
    MI_U32 u32DevId;
    MI_U8 bEnable;
    MI_U8 bTopIrqChange;
    MI_U8 bMergeCase;
    MI_U8 u8BindVideoLayerCnt;
    MI_U32 u32BgColor;
    MI_U32 u32Interface;
    MI_U16 u16McuCnt;
    MI_U16 u16McuFenceId;
    MI_U32 u32DeviceSynth[4];
    MI_U32 eBindVideoLayer;
    HAL_DISP_ST_ColorSpaceType_e eDeviceTopColor;
    HAL_DISP_ST_ColorSpaceType_e eDeviceBotColor;
    MI_DISP_OutputTiming_e eTimeType;
    HAL_DISP_ST_DeviceTimingConfig_t stDevTimingCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;
    MI_DISP_GammaParam_t stGammaParam;
    MI_DISP_ColorTemperature_t stColorTemp;
    MI_DISP_IMPL_MhalTimeZoneConfig_t stTimeZoeCfg;
    HAL_DISP_ST_DeviceChangeTimingConfig_t stDevChangeTimingCfg;
    DRV_DISP_CTX_VideoLayerContain_t *pstVidLayeCtx[1];
    DRV_DISP_CTX_List_t stListHead;
    DRV_DISP_CTX_List_t stListTail;
    void *pstDevAttachSrc;
    DRV_DISP_CTX_DmaContain_t *pstDmaCtx;
    HAL_DISP_PICTURE_NonLinearCurveConfig_t stPictureNonLinearSetting;
    HAL_DISP_PICTURE_PqConfig_t stPicturePqCfg;
    HAL_DISP_COLOR_Config_t stColorCfg[1];
    MI_DISP_IMPL_MhalPqInputConfig_t stPqInputCfg;
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t stPnlUdParamCfg;
} DRV_DISP_CTX_DeviceContain_t;

typedef struct
{
    MI_U8 bDevContainUsed[1];
    MI_U8 bVidLayerContainUsed[1];
    MI_U8 bInputPortContainUsed[1];
    MI_U8 bDmaContainUsed[0];
    DRV_DISP_CTX_DeviceContain_t *pstDevContain[1];
    DRV_DISP_CTX_VideoLayerContain_t *pstVidLayerContain[1];
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain[1];
    DRV_DISP_CTX_DmaContain_t *pstDmaContain[0];
    MI_DISP_IMPL_MhalMemAllocConfig_t stMemAllcCfg;
    HAL_DISP_HwContain_t *pstHalHwContain;
    HAL_DISP_ST_StrConfig_t stStr;
} DRV_DISP_CTX_Contain_t;

typedef struct
{
    DRV_DISP_CTX_Type_e enCtxType;
    MI_U32 u32ContainIdx;
    MI_U32 u32CtxIdx;
    MI_U8 u8bCpuDirectAccess;
    DRV_DISP_CTX_Contain_t *pstCtxContain;
} DRV_DISP_CTX_Config_t;

typedef struct
{
    DRV_DISP_CTX_Type_e enType;
    MI_U32 u32DevId;
    DRV_DISP_CTX_Config_t *pstBindCtx;
    MI_DISP_IMPL_MhalMemAllocConfig_t stMemAllcCfg;
} DRV_DISP_CTX_AllocConfig_t;

extern DRV_DISP_CTX_Contain_t g_stDispCtxContainTbl[];

MI_U8 DRV_DISP_CTX_Init(void);

MI_U8 DRV_DISP_CTX_DeInit(void);

MI_U8 DRV_DISP_CTX_Allocate(DRV_DISP_CTX_AllocConfig_t *pstAllocCfg, DRV_DISP_CTX_Config_t **pCtx);

MI_U8 DRV_DISP_CTX_Free(DRV_DISP_CTX_Config_t *pCtx);

MI_U8 DRV_DISP_CTX_IsAllFree(void);

MI_U8 DRV_DISP_CTX_IsLastDeviceCtx(void);

MI_U8 DRV_DISP_CTX_SetCurCtx(DRV_DISP_CTX_Config_t *pCtx, MI_U32 u32Idx);

MI_U8 DRV_DISP_CTX_GetDeviceCurCtx(MI_U32 u32DeviceId, DRV_DISP_CTX_Config_t **pCtx);

MI_U32 DRV_DISP_CTX_GetDeviceContainIdx(MI_U32 u32DevId);

void DRV_DISP_CTX_ListAddList(DRV_DISP_CTX_List_t *pstNew, DRV_DISP_CTX_List_t *pstPrev);

void DRV_DISP_CTX_ListDelList(DRV_DISP_CTX_List_t *pstDel);

#endif
