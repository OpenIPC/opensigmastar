#ifndef _CHIP_COMMON_DISP_DRV_DISP_PUB_DRV_DISP_IF_H_
#define _CHIP_COMMON_DISP_DRV_DISP_PUB_DRV_DISP_IF_H_

#include "../../../../../include/disp/mhal_disp_datatype.h"

unsigned char DrvDispIfInitPanelConfig(MHAL_DISP_PanelConfig_t *pstPanelConfig, unsigned char u8Size);

unsigned char DrvDispIfDeviceCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, long unsigned int u32DeviceId, void **pDevCtx);

unsigned char DrvDispIfDeviceDestroyInstance(void *pDevCtx);

unsigned char DrvDispIfDeviceEnable(void *pDevCtx, unsigned char bEnable);

unsigned char DrvDispIfDeviceSetBackGroundColor(void *pDevCtx, long unsigned int u32BgColor);

unsigned char DrvDispIfDeviceAddOutInterface(void *pDevCtx, long unsigned int u32Interface);

unsigned char DrvDispIfDeviceSetOutputTiming(void *pDevCtx, long unsigned int u32Interface, MHAL_DISP_DeviceTimingInfo_t *pstTimingInfo);

unsigned char DrvDispIfDeviceSetColortemp(void *pDevCtx, MHAL_DISP_ColorTempeture_t *pstcolorTemp);

unsigned char DrvDispIfDeviceSetCvbsParam(void *pDevCtx, MHAL_DISP_CvbsParam_t *pstCvbsInfo);

unsigned char DrvDispIfDeviceSetHdmiParam(void *pDevCtx, MHAL_DISP_HdmiParam_t *pstHdmiInfo);

unsigned char DrvDispIfDeviceGetHdmiParam(void *pDevCtx, MHAL_DISP_HdmiParam_t *pstHdmiInfo);

unsigned char DrvDispIfDeviceSetVgaParam(void *pDevCtx, MHAL_DISP_VgaParam_t *pstVgaInfo);

unsigned char DrvDispIfDeviceGetVgaParam(void *pDevCtx, MHAL_DISP_VgaParam_t *pstVgaInfo);

unsigned char DrvDispIfDeviceSetGammaParam(void *pDevCtx, MHAL_DISP_GammaParam_t *pstGammaInfo);

unsigned char DrvDispIfDeviceSetLcdParam(void *pDevCtx, MHAL_DISP_LcdParam_t *pstLcdInfo);

unsigned char DrvDispIfDeviceGetLcdParam(void *pDevCtx, MHAL_DISP_LcdParam_t *pstLcdInfo);

unsigned char DrvDispIfDeviceAttach(void *pSrcDevCtx, void *pDstDevCtx);

unsigned char DrvDispIfDeviceDetach(void *pSrcDevCtx, void *pDstDevCtx);

unsigned char DrvDispIfDeviceGetTimeZone(void *pDevCtx, MHAL_DISP_TimeZone_t *pstTimeZone);

unsigned char DrvDispIfDeviceSetTimeZoneConfig(void *pDevCtx, MHAL_DISP_TimeZoneConfig_t *pstTimeZoneCfg);

unsigned char DrvDispIfDeviceGetInstance(long unsigned int u32DeviceId, void **pDevCtx);

unsigned char DrvDispIfDeviceGetDisplayInfo(void *pDevCtx, MHAL_DISP_DisplayInfo_t *pstDisplayInfo);

unsigned char DrvDispIfDeviceSetPqConfig(void *pDevCtx, MHAL_DISP_PqConfig_t *pstPqCfg);

unsigned char DrvDispIfDeviceGetHwCount(long unsigned int *pu32Count);

unsigned char DrvDispIfSetDeviceConfig(long unsigned int u32DevId, MHAL_DISP_DeviceConfig_t *pstDevCfg);

unsigned char DrvDispIfGetDeviceConfig(long unsigned int u32DevId, MHAL_DISP_DeviceConfig_t *pstDevCfg);

unsigned char DrvDispIfClkOn(void);

unsigned char DrvDispIfClkOff(void);

unsigned char DrvDispIfGetClk(void *pDevCtx, unsigned char *pbEn, long unsigned int *pu32ClkRate, long unsigned int u32ClkNum);

unsigned char DrvDispIfSetClk(void *pDevCtx, unsigned char *pbEn, long unsigned int *pu32ClkRate, long unsigned int u32ClkNum);

unsigned char DrvDispIfSetRegAccessConfig(void *pDevCtx, MHAL_DISP_RegAccessConfig_t *pstRegAccessCfg);

unsigned char DrvDispIfSetRegFlipConfig(void *pDevCtx, MHAL_DISP_RegFlipConfig_t *pstRegFlipCfg);

unsigned char DrvDispIfSetRegWaitDoneConfig(void *pDevCtx, MHAL_DISP_RegWaitDoneConfig_t *pstRegWaitDoneCfg);

unsigned char DrvDispIfSetCmdqInterfaceConfig(long unsigned int u32DevId, MHAL_DISP_CmdqInfConfig_t *pstCmdqInfCfg);

unsigned char DrvDispIfVideoLayerCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, long unsigned int u32LayerId, void **pVidLayerCtx);

unsigned char DrvDispIfVideoLayerDestoryInstance(void *pVidLayerCtx);

unsigned char DrvDispIfVideoLayerEnable(void *pVidLayerCtx, unsigned char bEnable);

unsigned char DrvDispIfVideoLayerBind(void *pVidLayerCtx, void *pDevCtx);

unsigned char DrvDispIfVideoLayerUnBind(void *pVidLayerCtx, void *pDevCtx);

unsigned char DrvDispIfVideoLayerSetAttr(void *pVidLayerCtx, MHAL_DISP_VideoLayerAttr_t *pstAttr);

unsigned char DrvDispIfVideoLayerBufferFire(void *pVidLayerCtx);

unsigned char DrvDispIfVideoLayerCheckBufferFired(void *pVidLayerCtx);

unsigned char DrvDispIfVideoLayerSetCompress(void *pVidLayerCtx, MHAL_DISP_CompressAttr_t *pstCompressAttr);

unsigned char DrvDispIfVideoLayerSetPriority(void *pVidLayerCtx, long unsigned int u32Priority);

unsigned char DrvDispIfVideoLayerGetHwCount(long unsigned int *pu32Count);

unsigned char DrvDispIfInputPortCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, void *pVidLayerCtx, long unsigned int u32PortId, void **pCtx);

unsigned char DrvDispIfInputPortDestroyInstance(void *pInputPortCtx);

unsigned char DrvDispIfInputPortFlip(void *pInputPortCtx, MHAL_DISP_VideoFrameData_t *pstVideoFrameData);

unsigned char DrvDispIfInputPortEnable(void *pInputPortCtx, unsigned char bEnable);

unsigned char DrvDispIfInputPortSetAttr(void *pInputPortCtx, MHAL_DISP_InputPortAttr_t *pstAttr);

unsigned char DrvDispIfInputPortShow(void *pInputPortCtx);

unsigned char DrvDispIfInputPortHide(void *pInputPortCtx);

unsigned char DrvDispIfInputPortAttrBegin(void *pVidLayerCtx);

unsigned char DrvDispIfInputPortAttrEnd(void *pVidLayerCtx);

unsigned char DrvDispIfInputPortRotate(void *pInputPortCtx, MHAL_DISP_RotateConfig_t *pstRotateCfg);

unsigned char DrvDispIfInputPortSetCropAttr(void *pInputPortCtx, MHAL_DISP_VidWinRect_t *pstCropAttr);

unsigned char DrvDispIfInputPortSetRingBuffAttr(void *pInputPortCtx, MHAL_DISP_RingBufferAttr_t *pstRingBufAttr);

unsigned char DrvDispIfInputPortGetHwCount(long unsigned int u32VidLayerId, long unsigned int *pu32Count);

unsigned char DrvDispIfInputPortSetImiAddr(void *pInputPortCtx, long unsigned int u32ImiAddr);

unsigned char DrvDispIfSetDbgLevel(void *p);

unsigned char DrvDispIfDmaCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, long unsigned int u32DmaId, void **pDmaCtx);

unsigned char DrvDispIfDmaDestoryInstance(void *pDmaCtx);

unsigned char DrvDispIfDmaBind(void *pDmaCtx, MHAL_DISP_DmaBindConfig_t *pstDmaBindCfg);

unsigned char DrvDispIfDmaUnBind(void *pDmaCtx, MHAL_DISP_DmaBindConfig_t *pstDmaBindCfg);

unsigned char DrvDispIfDmaSetAttr(void *pDmaCtx, MHAL_DISP_DmaAttrConfig_t *pstDmaAttrCfg);

unsigned char DrvDispIfDmaSetBufferAttr(void *pDmaCtx, MHAL_DISP_DmaBufferAttrConfig_t *pstDmaBufferAttrCfg);

#endif
