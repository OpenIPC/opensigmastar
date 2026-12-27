#ifndef _DRV_DISP_IF_H_
#define _DRV_DISP_IF_H_

typedef struct MI_DISP_CvbsParam_s MI_DISP_CvbsParam_t;
typedef struct MI_DISP_GammaParam_s MI_DISP_GammaParam_t;
typedef struct MI_DISP_HdmiParam_s MI_DISP_HdmiParam_t;
typedef struct MI_DISP_InputPortAttr_s MI_DISP_InputPortAttr_t;
typedef struct MI_DISP_LcdParam_s MI_DISP_LcdParam_t;
typedef struct MI_DISP_RotateConfig_s MI_DISP_RotateConfig_t;
typedef struct MI_DISP_VgaParam_s MI_DISP_VgaParam_t;
typedef struct MI_DISP_VidWin_Rect_s MI_DISP_VidWinRect_t;
typedef struct MI_DISP_VideoLayerAttr_s MI_DISP_VideoLayerAttr_t;

#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"
#include "mi_disp_impl_datatype.h"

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

MI_U8 DRV_DISP_IF_DeviceGetDisplayInfo(void *pDevCtx, MHAL_DISP_DisplayInfo_t *pstDisplayInfo);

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

MI_U8 DRV_DISP_IF_SetRegDeActiveConfig(void *pDevCtx, MI_DISP_IMPL_MhalCmdqInfConfig_t *pstRegDeActiveCfg);

MI_U8 DRV_DISP_IF_SetCmdqInterfaceConfig(MI_U32 u32DevId, MI_DISP_IMPL_MhalCmdqInfConfig_t *pstCmdqInfCfg);

MI_U8 DRV_DISP_IF_VideoLayerCreateInstance(MI_DISP_IMPL_MhalVideoLayerType_e eVidLayerType, void **pVidLayerCtx);

MI_U8 DRV_DISP_IF_VideoLayerDestoryInstance(void *pVidLayerCtx);

MI_U8 DRV_DISP_IF_VideoLayerEnable(void *pVidLayerCtx, MI_U8 bEnable);

MI_U8 DRV_DISP_IF_VideoLayerBind(void *pVidLayerCtx, void *pDevCtx);

MI_U8 DRV_DISP_IF_VideoLayerUnBind(void *pVidLayerCtx, void *pDevCtx);

MI_U8 DRV_DISP_IF_VideoLayerSetAttr(void *pVidLayerCtx, MI_DISP_VideoLayerAttr_t *pstAttr);

MI_U8 DRV_DISP_IF_VideoLayerSetPriority(void *pVidLayerCtx, MI_U32 u32Priority);

MI_U8 DRV_DISP_IF_VideoLayerGetCapabilityConfig(MI_DISP_IMPL_MhalVideoLayerType_e eVidLayerType, MI_DISP_IMPL_MhalVideoLayerCapabilityConfig_t *pstVidLayerCapCfg);

MI_U8 DRV_DISP_IF_InputPortCreateInstance(void *pVidLayerCtx, MI_U32 u32PortId, void **pCtx);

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

MI_U8 DRV_DISP_IF_DeviceSetCvbsParam(void *pDevCtx, MI_DISP_CvbsParam_t *pstCvbsInfo);

MI_U8 DRV_DISP_IF_DeviceSetHdmiParam(void *pDevCtx, MI_DISP_HdmiParam_t *pstHdmiInfo);

MI_U8 DRV_DISP_IF_DeviceSetVgaParam(void *pDevCtx, MI_DISP_VgaParam_t *pstVgaInfo);

MI_U8 DRV_DISP_IF_DeviceAttach(void *pSrcDevCtx, void *pDstDevCtx);

MI_U8 DRV_DISP_IF_DeviceDetach(void *pSrcDevCtx, void *pDstDevCtx);

MI_U8 DRV_DISP_IF_DeviceGetTimeZone(void *pDevCtx, MI_DISP_IMPL_MhalTimeZone_t *pstTimeZone);

MI_U8 DRV_DISP_IF_DeviceSetTimeZoneConfig(void *pDevCtx, MI_DISP_IMPL_MhalTimeZoneConfig_t *pstTimeZoneCfg);

MI_U8 DRV_DISP_IF_VideoLayerBufferFire(void *pVidLayerCtx);

MI_U8 DRV_DISP_IF_VideoLayerCheckBufferFired(void *pVidLayerCtx);

MI_U8 DRV_DISP_IF_VideoLayerSetCompress(void *pVidLayerCtx, MI_BOOL bCompress);

MI_U8 DRV_DISP_IF_InputPortSetRingBuffAttr(void *pInputPortCtx, MI_DISP_IMPL_MhalRingBufferAttr_t *pstRingBufAttr);

MI_U8 DRV_DISP_IF_InputPortShow(void *pInputPortCtx);

MI_U8 DRV_DISP_IF_InputPortHide(void *pInputPortCtx);

MI_U8 DRV_DISP_IF_InputPortAttrBegin(void *pVidLayerCtx);

MI_U8 DRV_DISP_IF_InputPortAttrEnd(void *pVidLayerCtx);

MI_U8 DRV_DISP_IF_DmaCreateInstance(MI_U32 u32DmaId, void **pDmaCtx);

MI_U8 DRV_DISP_IF_DmaDestoryInstance(void *pDmaCtx);

MI_U8 DRV_DISP_IF_DmaBind(void *pDmaCtx, MI_DISP_IMPL_MhalDmaBindConfig_t *pstDmaBindCfg);

MI_U8 DRV_DISP_IF_DmaUnBind(void *pDmaCtx, MI_DISP_IMPL_MhalDmaBindConfig_t *pstDmaBindCfg);

MI_U8 DRV_DISP_IF_DmaSetAttr(void *pDmaCtx, MI_DISP_IMPL_MhalDmaAttrConfig_t *pstDmaAttrCfg);

MI_U8 DRV_DISP_IF_DmaSetBufferAttr(void *pDmaCtx, MI_DISP_IMPL_MhalDmaBufferAttrConfig_t *pstDmaBufferAttrCfg);

MI_U8 DRV_DISP_IF_ClkOn(void);

MI_U8 DRV_DISP_IF_ClkOff(void);

MI_U8 DRV_DISP_IF_GetPnlUnifiedParamConfig(void *pDevCtx, MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pUdParamCfg);

MI_U8 DRV_DISP_IF_SetPnlMipiDsiWriteCmdConfig(void *pDevCtx, MI_DISP_IMPL_MhalPnlMipiDsiWriteCmdConfig_t *pstMipiDsiWriteCmdCfg);

MI_U8 DRV_DISP_IF_SetPnlMipiDsiReadCmdConfig(void *pDevCtx, MI_DISP_IMPL_MhalPnlMipiDsiReadCmdConfig_t *pstMipiDsiReadCmdCfg);

#endif
