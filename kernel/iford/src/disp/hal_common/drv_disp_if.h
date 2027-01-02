#ifndef _IMPL_DISP_HAL_COMMON_DRV_DISP_IF_H_
#define _IMPL_DISP_HAL_COMMON_DRV_DISP_IF_H_

#include "disp/mi_disp_impl_datatype.h"
#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"

typedef struct
{
    MI_U16 u16Htotal;
    MI_U16 u16Vtotal;
    MI_U16 u16HdeStart;
    MI_U16 u16VdeStart;
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_U8 bInterlaceMode;
    MI_U8 bYuvOutput;
} MHAL_DISP_DisplayInfo_t;

MI_U8 DRV_DISP_IF_InitPanelConfig(MI_DISP_IMPL_MhalPanelConfig_t *pstPanelConfig, MI_U8 u8Size);

MI_U8 DRV_DISP_IF_DeviceCreateInstance(MI_DISP_IMPL_MhalMemAllocConfig_t *pstAlloc, MI_U32 u32DeviceId, void **pDevCtx);

MI_U8 DRV_DISP_IF_DeviceDestroyInstance(void *pDevCtx);

MI_U8 DRV_DISP_IF_DeviceEnable(void *pDevCtx, MI_U8 bEnable);

MI_U8 DRV_DISP_IF_DeviceSetBackGroundColor(void *pDevCtx, MI_U32 u32BgColor);

MI_U8 DRV_DISP_IF_DeviceAddOutInterface(void *pDevCtx, MI_U32 u32Interface);

MI_U8 DRV_DISP_IF_DeviceSetOutputTiming(void *pDevCtx, MI_U32 u32Interface, MI_DISP_IMPL_MhalDeviceTimingInfo_t *pstTimingInfo);

MI_U8 DRV_DISP_IF_DeviceSetColortemp(void *pDevCtx, MI_DISP_ColorTemperature_t *pstcolorTemp);

MI_U8 DRV_DISP_IF_DeviceGetCvbsParam(void *pDevCtx, MI_DISP_CvbsParam_t *pstCvbsInfo);

MI_U8 DRV_DISP_IF_DeviceGetHdmiParam(void *pDevCtx, MI_DISP_HdmiParam_t *pstHdmiInfo);

MI_U8 DRV_DISP_IF_DeviceGetVgaParam(void *pDevCtx, MI_DISP_VgaParam_t *pstVgaInfo);

MI_U8 DRV_DISP_IF_DeviceSetGammaParam(void *pDevCtx, MI_DISP_GammaParam_t *pstGammaInfo);

MI_U8 DRV_DISP_IF_DeviceSetLcdParam(void *pDevCtx, MI_DISP_LcdParam_t *pstLcdInfo);

MI_U8 DRV_DISP_IF_DeviceGetLcdParam(void *pDevCtx, MI_DISP_LcdParam_t *pstLcdInfo);

MI_U8 DRV_DISP_IF_DeviceGetInstance(MI_U32 u32DeviceId, void **pDevCtx);

MI_U8 DRV_DISP_IF_DeviceSetPqConfig(void *pDevCtx, MI_DISP_IMPL_MhalPqConfig_t *pstPqCfg);

MI_U8 DRV_DISP_IF_DeviceGetHwCount(MI_U32 *pu32Count);

MI_U8 DRV_DISP_IF_SetDeviceConfig(MI_U32 u32DevId, MI_DISP_IMPL_MhalDeviceConfig_t *pstDevCfg);

MI_U8 DRV_DISP_IF_GetDeviceConfig(MI_U32 u32DevId, MI_DISP_IMPL_MhalDeviceConfig_t *pstDevCfg);

MI_U8 DRV_DISP_IF_DeviceGetCapabilityConfig(MI_U32 u32DevId, MI_DISP_IMPL_MhalDeviceCapabilityConfig_t *pstDevCapCfg);

MI_U8 DRV_DISP_IF_DeviceGetInterfaceCapabilityConfig(MI_U32 u32Interface, MI_DISP_IMPL_MhalInterfaceCapabilityConfig_t *pstInterfaceCapCfg);

MI_U8 DRV_DISP_IF_Suspend(MI_DISP_IMPL_MhalPreSuspendConfig_t *pCfg);

MI_U8 DRV_DISP_IF_Resume(void);

MI_U8 DRV_DISP_IF_GetClk(void *pDevCtx, MI_U8 *pbEn, MI_U32 *pu32ClkRate, MI_U32 u32ClkNum);

MI_U8 DRV_DISP_IF_SetClk(void *pDevCtx, MI_U8 *pbEn, MI_U32 *pu32ClkRate, MI_U32 u32ClkNum);

MI_U8 DRV_DISP_IF_SetRegAccessConfig(void *pDevCtx, MI_DISP_IMPL_MhalRegAccessConfig_t *pstRegAccessCfg);

MI_U8 DRV_DISP_IF_SetRegFlipConfig(void *pDevCtx, MI_DISP_IMPL_MhalRegFlipConfig_t *pstRegFlipCfg);

MI_U8 DRV_DISP_IF_SetRegWaitDoneConfig(void *pDevCtx, MI_DISP_IMPL_MhalRegWaitDoneConfig_t *pstRegWaitDoneCfg);

MI_U8 DRV_DISP_IF_VideoLayerCreateInstance(MI_DISP_IMPL_MhalMemAllocConfig_t *pstAlloc, MI_DISP_IMPL_MhalVideoLayerType_e eVidLayerType, void **pVidLayerCtx);

MI_U8 DRV_DISP_IF_VideoLayerDestoryInstance(void *pVidLayerCtx);

MI_U8 DRV_DISP_IF_VideoLayerEnable(void *pVidLayerCtx, MI_U8 bEnable);

MI_U8 DRV_DISP_IF_VideoLayerBind(void *pVidLayerCtx, void *pDevCtx);

MI_U8 DRV_DISP_IF_VideoLayerUnBind(void *pVidLayerCtx, void *pDevCtx);

MI_U8 DRV_DISP_IF_VideoLayerSetAttr(void *pVidLayerCtx, MI_DISP_VideoLayerAttr_t *pstAttr);

MI_U8 DRV_DISP_IF_VideoLayerSetPriority(void *pVidLayerCtx, MI_U32 u32Priority);

MI_U8 DRV_DISP_IF_VideoLayerGetCapabilityConfig(MI_DISP_IMPL_MhalVideoLayerType_e eVidLayerType, MI_DISP_IMPL_MhalVideoLayerCapabilityConfig_t *pstVidLayerCapCfg);

MI_U8 DRV_DISP_IF_InputPortCreateInstance(MI_DISP_IMPL_MhalMemAllocConfig_t *pstAlloc, void *pVidLayerCtx, MI_U32 u32PortId, void **pCtx);

MI_U8 DRV_DISP_IF_InputPortDestroyInstance(void *pInputPortCtx);

MI_U8 DRV_DISP_IF_InputPortFlip(void *pInputPortCtx, MI_DISP_IMPL_MhalVideoFrameData_t *pstVideoFrameData);

MI_U8 DRV_DISP_IF_InputPortEnable(void *pInputPortCtx, MI_U8 bEnable);

MI_U8 DRV_DISP_IF_InputPortSetAttr(void *pInputPortCtx, MI_DISP_InputPortAttr_t *pstAttr);

MI_U8 DRV_DISP_IF_InputPortRotate(void *pInputPortCtx, MI_DISP_RotateConfig_t *pstRotateCfg);

MI_U8 DRV_DISP_IF_InputPortSetCropAttr(void *pInputPortCtx, MI_DISP_VidWinRect_t *pstCropAttr);

MI_U8 DRV_DISP_IF_InputPortSetImiAddr(void *pInputPortCtx, MI_DISP_IMPL_MhalVideoFrameData_t *pstImiAddr);

MI_U8 DRV_DISP_IF_SetDbgLevel(void *p);

MI_U8 DRV_DISP_IF_DmaGetHwCount(MI_U32 *pu32Count);

MI_U8 DRV_DISP_IF_DmaGetCapabilityConfig(MI_U32 u32DmaId, MI_DISP_IMPL_MhalDmaCapabiliytConfig_t *pstDmaCapCfg);

MI_U8 DRV_DISP_IF_SetPnlUnifiedParamConfig(void *pDevCtx, MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pUdParamCfg);

MI_U8 DRV_DISP_IF_SetPnlPowerConfig(void *pDevCtx, MI_DISP_IMPL_MhalPnlPowerConfig_t *pstPowerCfg);

MI_U8 DRV_DISP_IF_GetFpllLockStatus(void *pDevCtx, MI_U8 *pu8LockStatus);

void DRV_DISP_DEBUG_Str(void *pstDispCtx, MI_U8 bResume);

#endif
