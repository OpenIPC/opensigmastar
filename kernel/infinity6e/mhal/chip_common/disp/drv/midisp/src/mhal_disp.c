#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../../../include/disp/mhal_disp_datatype.h"
#include "../../../hal/pub/disp_debug.h"
#include "../../disp/pub/drv_disp_if.h"
#include "cam_os_wrapper.h"
#include "../../disp/inc/drv_disp_irq.h"
#include "../../../../../include/disp/mhal_disp.h"

MS_BOOL MHAL_DISP_InitPanelConfig(MHAL_DISP_PanelConfig_t *pstPanelConfig, MS_U8 u8Size);
MS_BOOL MHAL_DISP_InitMmapConfig(MHAL_DISP_MmapType_e eMmType, MHAL_DISP_MmapInfo_t *pstMmapInfo);
MS_BOOL MHAL_DISP_DeviceCreateInstance(const MHAL_DISP_AllocPhyMem_t *pstAlloc, const MS_U32 u32DeviceId, void **pDevCtx);
MS_BOOL MHAL_DISP_DeviceDestroyInstance(void *pDevCtx);
MS_BOOL MHAL_DISP_DeviceEnable(void *pDevCtx, const MS_BOOL bEnable);
MS_BOOL MHAL_DISP_DeviceSetBackGroundColor(void *pDevCtx, const MS_U32 u32BgColor);
MS_BOOL MHAL_DISP_DeviceAddOutInterface(void *pDevCtx, const MS_U32 u32Interface);
MS_BOOL MHAL_DISP_DeviceSetOutputTiming(void *pDevCtx, const MS_U32 u32Interface, const MHAL_DISP_DeviceTimingInfo_t *pstTimingInfo);
MS_BOOL MHAL_DISP_DeviceSetColorTempeture(void *pDevCtx, const MHAL_DISP_ColorTempeture_t *pstColorTempInfo);
MS_BOOL MHAL_DISP_DeviceSetCvbsParam(void *pDevCtx, const MHAL_DISP_CvbsParam_t *pstCvbsInfo);
MS_BOOL MHAL_DISP_DeviceSetHdmiParam(void *pDevCtx, const MHAL_DISP_HdmiParam_t *pstHdmiInfo);
MS_BOOL MHAL_DISP_DeviceSetLcdParam(void *pDevCtx, const MHAL_DISP_LcdParam_t *pstLcdInfo);
MS_BOOL MHAL_DISP_DeviceSetGammaParam(void *pDevCtx, const MHAL_DISP_GammaParam_t *pstGammaInfo);
MS_BOOL MHAL_DISP_DeviceSetVgaParam(void *pDevCtx, const MHAL_DISP_VgaParam_t *pstVgaInfo);
MS_BOOL MHAL_DISP_DeviceAttach(const void *pSrcDevCtx, const void *pDstDevCtx);
MS_BOOL MHAL_DISP_DeviceDetach(const void *pSrcDevCtx, const void *pDstDevCtx);
MS_BOOL MHAL_DISP_DeviceSetTimeZoneConfig(void *pDevCtx, MHAL_DISP_TimeZoneConfig_t *pstTimeZoneCfg);
MS_BOOL MHAL_DISP_DeviceGetTimeZone(void *pDevCtx, MHAL_DISP_TimeZone_t *pstTimeZone);
MS_BOOL MHAL_DISP_DeviceGetDisplayInfo(void *pDevCtx, MHAL_DISP_DisplayInfo_t *pstDisplayInfo);
MS_BOOL MHAL_DISP_DeviceGetInstance(MS_U32 u32DeviceId, void **pDevCtx);
MS_BOOL MHAL_DISP_DeviceSetPqConfig(void *pDevCtx, MHAL_DISP_PqConfig_t *pstPqCfg);
MS_BOOL MHAL_DISP_VideoLayerCreateInstance(const MHAL_DISP_AllocPhyMem_t *pstAlloc, const MS_U32 u32LayerId, void **pVidLayerCtx);
MS_BOOL MHAL_DISP_VideoLayerDestoryInstance(void *pVidLayerCtx);
MS_BOOL MHAL_DISP_VideoLayerEnable(void *pVidLayerCtx, const MS_BOOL bEnable);
MS_BOOL MHAL_DISP_VideoLayerBind(void *pVidLayerCtx, void *pDevCtx);
MS_BOOL MHAL_DISP_VideoLayerUnBind(void *pVidLayerCtx, void *pDevCtx);
MS_BOOL MHAL_DISP_VideoLayerSetAttr(void *pVidLayerCtx, const MHAL_DISP_VideoLayerAttr_t *pstAttr);
MS_BOOL MHAL_DISP_VideoLayerBufferFire(void *pVidLayerCtx);
MS_BOOL MHAL_DISP_VideoLayerCheckBufferFired(void *pVidLayerCtx);
MS_BOOL MHAL_DISP_VideoLayerSetCompress(void *pVidLayerCtx, const MHAL_DISP_CompressAttr_t *pstCompressAttr);
MS_BOOL MHAL_DISP_VideoLayerSetPriority(void *pVidLayerCtx, const MS_U32 u32Priority);
MS_BOOL MHAL_DISP_InputPortCreateInstance(const MHAL_DISP_AllocPhyMem_t *pstAlloc, void *pVidLayerCtx, const MS_U32 u32PortId, void **pCtx);
MS_BOOL MHAL_DISP_InputPortDestroyInstance(const void *pInputPortCtx);
MS_BOOL MHAL_DISP_InputPortFlip(void *pInputPortCtx, MHAL_DISP_VideoFrameData_t *pstVideoFrameBuffer);
MS_BOOL MHAL_DISP_InputPortEnable(void *pInputPortCtx, const MS_BOOL bEnable);
MS_BOOL MHAL_DISP_InputPortSetAttr(void *pInputPortCtx, const MHAL_DISP_InputPortAttr_t *pstAttr);
MS_BOOL MHAL_DISP_InputPortShow(void *pInputPortCtx);
MS_BOOL MHAL_DISP_InputPortHide(void *pInputPortCtx);
MS_BOOL MHAL_DISP_InputPortAttrBegin(void *pVidLayerCtx);
MS_BOOL MHAL_DISP_InputPortAttrEnd(void *pVidLayerCtx);
MS_BOOL MHAL_DISP_InputPortRotate(void *pInputPortCtx, MHAL_DISP_RotateConfig_t *pstRotateCfg);
MS_BOOL MHAL_DISP_InputPortSetCropAttr(void *pInputPortCtx, MHAL_DISP_VidWinRect_t *pstWinRect);
MS_BOOL MHAL_DISP_InputPortSetRingBuffAttr(void *pInputPortCtx, MHAL_DISP_RingBufferAttr_t *pstRingBufAttr);
MS_BOOL MHAL_DISP_DmaCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, MS_U32 u32DmaId, void **pDmaCtx);
MS_BOOL MHAL_DISP_DmaDestoryInstance(void *pDmaCtx);
MS_BOOL MHAL_DISP_DmaBind(void *pDmaCtx, MHAL_DISP_DmaBindConfig_t *pstDmaBindCfg);
MS_BOOL MHAL_DISP_DmaUnBind(void *pDmaCtx, MHAL_DISP_DmaBindConfig_t *pstDmaBindCfg);
MS_BOOL MHAL_DISP_DmaSetAttr(void *pDmaCtx, MHAL_DISP_DmaAttrConfig_t *pstDmaAttrCfg);
MS_BOOL MHAL_DISP_DmaSetBufferAttr(void *pDmaCtx, MHAL_DISP_DmaBufferAttrConfig_t *pstDmaBufferAttrCfg);
MS_BOOL MHAL_DISP_EnableDmaIrq(void *pDmaCtx, MS_U32 u32DevIrq, MS_BOOL bEnable);
MS_BOOL MHAL_DISP_ClearDmaInterrupt(void *pDmaCtx, void *pData);
MS_BOOL MHAL_DISP_GetDmaIrqFlag(void *pDmaCtx, MHAL_DISP_IRQFlag_t *pstIrqFlag);
MS_BOOL MHAL_DISP_GetDmaIrq(void *pDmaCtx, MS_U32 *pu32DevIrq);
MS_BOOL MHAL_DISP_DbgLevel(void *p);
MS_BOOL MHAL_DISP_EnableDevIrq(void *pDevCtx, MS_U32 u32DevIrq, MS_BOOL bEnable);
MS_BOOL MHAL_DISP_ClearDevInterrupt(void *pDevCtx, void *pData);
MS_BOOL MHAL_DISP_GetDevIrqFlag(void *pDevCtx, MHAL_DISP_IRQFlag_t *pstIrqFlag);
MS_BOOL MHAL_DISP_GetDevIrq(void *pDevCtx, MS_U32 *pu32DevIrq);
MS_BOOL MHAL_DISP_SetRegAccessConfig(void *pDevCtx, MHAL_DISP_RegAccessConfig_t *pstRegAccessCfg);
MS_BOOL MHAL_DISP_SetRegFlipConfig(void *pDevCtx, MHAL_DISP_RegFlipConfig_t *pstRegAccessCfg);
MS_BOOL MHAL_DISP_SetRegWaitDoneConfig(void *pDevCtx, MHAL_DISP_RegWaitDoneConfig_t *pstRegWaitDoneCfg);
#define __MHAL_DISP_C__

#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif

MS_BOOL MHAL_DISP_InitPanelConfig(MHAL_DISP_PanelConfig_t *pstPanelConfig, MS_U8 u8Size)
{
    MS_BOOL bRet = TRUE;

    if (pstPanelConfig == NULL || u8Size == 0)
    {
        DISP_ERR("%s %d, pstPanelConfig or u8Size is Null\n", __FUNCTION__, 33);
        bRet = FALSE;
    }
    else if (DrvDispIfInitPanelConfig(pstPanelConfig, u8Size) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Init PanelConfig Fail\n", __FUNCTION__, 41);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_InitMmapConfig(MHAL_DISP_MmapType_e eMmType, MHAL_DISP_MmapInfo_t *pstMmapInfo)
{
    MS_BOOL bRet = TRUE;

    return bRet;
}

MS_BOOL MHAL_DISP_DeviceCreateInstance(const MHAL_DISP_AllocPhyMem_t *pstAlloc, const MS_U32 u32DeviceId, void **pDevCtx)
{
    MS_BOOL bRet = TRUE;

    if (pstAlloc == NULL)
    {
        DISP_ERR("%s %d, pstAlloc is Null\n", __FUNCTION__, 59);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceCreateInstance((MHAL_DISP_AllocPhyMem_t *)pstAlloc, u32DeviceId, pDevCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, CreateInstance Fail\n", __FUNCTION__, 67);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceDestroyInstance(void *pDevCtx)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL)
    {
        DISP_ERR("%s %d, pDevCtx is Null\n", __FUNCTION__, 79);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceDestroyInstance(pDevCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, DestroyInstance Fail\n", __FUNCTION__, 87);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceEnable(void *pDevCtx, const MS_BOOL bEnable)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL)
    {
        DISP_ERR("%s %d, pDevCtx is Null\n", __FUNCTION__, 99);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceEnable(pDevCtx, bEnable ? TRUE : FALSE) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, DeviceEnable Fail\n", __FUNCTION__, 107);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceSetBackGroundColor(void *pDevCtx, const MS_U32 u32BgColor)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL)
    {
        DISP_ERR("%s %d, pDevCtx is Null\n", __FUNCTION__, 119);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceSetBackGroundColor(pDevCtx, u32BgColor) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, SetBackGroundColor Fail\n", __FUNCTION__, 127);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceAddOutInterface(void *pDevCtx, const MS_U32 u32Interface)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL)
    {
        DISP_ERR("%s %d, pDevCtx is Null\n", __FUNCTION__, 139);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceAddOutInterface(pDevCtx, u32Interface) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, AddOutInterface Fail\n", __FUNCTION__, 147);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceSetOutputTiming(void *pDevCtx, const MS_U32 u32Interface, const MHAL_DISP_DeviceTimingInfo_t *pstTimingInfo)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL || pstTimingInfo == NULL)
    {
        DISP_ERR("%s %d, pDevCtx is Null\n", __FUNCTION__, 160);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceSetOutputTiming(pDevCtx, u32Interface, (MHAL_DISP_DeviceTimingInfo_t *)pstTimingInfo) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, SetOutputTiming Fail\n", __FUNCTION__, 168);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceSetColorTempeture(void *pDevCtx, const MHAL_DISP_ColorTempeture_t *pstColorTempInfo)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL || pstColorTempInfo == NULL)
    {
        DISP_ERR("%s %d, pDevCtx  or pstColorTempInfo is Null\n", __FUNCTION__, 180);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceSetColortemp(pDevCtx, (MHAL_DISP_ColorTempeture_t *)pstColorTempInfo) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Set ColorTemp Fail\n", __FUNCTION__, 188);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceSetCvbsParam(void *pDevCtx, const MHAL_DISP_CvbsParam_t *pstCvbsInfo)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL || pstCvbsInfo == NULL)
    {
        DISP_ERR("%s %d, pDevCtx  or pstCvbsInfo is Null\n", __FUNCTION__, 199);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceSetCvbsParam(pDevCtx, (MHAL_DISP_CvbsParam_t *)pstCvbsInfo) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Set CvbsParam Fail\n", __FUNCTION__, 207);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceSetHdmiParam(void *pDevCtx, const MHAL_DISP_HdmiParam_t *pstHdmiInfo)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL || pstHdmiInfo == NULL)
    {
        DISP_ERR("%s %d, pDevCtx  or pstHdmiInfo is Null\n", __FUNCTION__, 218);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceSetHdmiParam(pDevCtx, (MHAL_DISP_HdmiParam_t *)pstHdmiInfo) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Set HdmiParam Fail\n", __FUNCTION__, 226);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceSetLcdParam(void *pDevCtx, const MHAL_DISP_LcdParam_t *pstLcdInfo)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL || pstLcdInfo == NULL)
    {
        DISP_ERR("%s %d, pDevCtx  or pstLcdInfo is Null\n", __FUNCTION__, 237);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceSetLcdParam(pDevCtx, (MHAL_DISP_LcdParam_t *)pstLcdInfo) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Set LcdParam Fail\n", __FUNCTION__, 245);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceSetGammaParam(void *pDevCtx, const MHAL_DISP_GammaParam_t *pstGammaInfo)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL || pstGammaInfo == NULL)
    {
        DISP_ERR("%s %d, pDevCtx  or pstGammaInfo is Null\n", __FUNCTION__, 256);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceSetGammaParam(pDevCtx, (MHAL_DISP_GammaParam_t *)pstGammaInfo) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Set GammaParam Fail\n", __FUNCTION__, 264);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceSetVgaParam(void *pDevCtx, const MHAL_DISP_VgaParam_t *pstVgaInfo)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL || pstVgaInfo == NULL)
    {
        DISP_ERR("%s %d, pDevCtx  or pstVgaInfo is Null\n", __FUNCTION__, 275);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceSetVgaParam(pDevCtx, (MHAL_DISP_VgaParam_t *)pstVgaInfo) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Set VgaParam Fail\n", __FUNCTION__, 283);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceAttach(const void *pSrcDevCtx, const void *pDstDevCtx)
{
    MS_BOOL bRet = TRUE;

    if (pSrcDevCtx == NULL || pDstDevCtx == NULL)
    {
        DISP_ERR("%s %d, pSrcDevCtx  or pDstDevCtx is Null\n", __FUNCTION__, 295);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceAttach((void *)pSrcDevCtx, (void *)pDstDevCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Device Attach Fail \n", __FUNCTION__, 303);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceDetach(const void *pSrcDevCtx, const void *pDstDevCtx)
{
    MS_BOOL bRet = TRUE;

    if (pSrcDevCtx == NULL || pDstDevCtx == NULL)
    {
        DISP_ERR("%s %d, pSrcDevCtx  or pDstDevCtx is Null\n", __FUNCTION__, 314);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceDetach((void *)pSrcDevCtx, (void *)pDstDevCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Get Device Detach Fail \n", __FUNCTION__, 322);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceSetTimeZoneConfig(void *pDevCtx, MHAL_DISP_TimeZoneConfig_t *pstTimeZoneCfg)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL)
    {
        DISP_ERR("%s %d, pDevCtx is Null\n", __FUNCTION__, 333);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceSetTimeZoneConfig(pDevCtx, pstTimeZoneCfg) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Set Device TimeZone Fail \n", __FUNCTION__, 341);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceGetTimeZone(void *pDevCtx, MHAL_DISP_TimeZone_t *pstTimeZone)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL)
    {
        DISP_ERR("%s %d, pDevCtx is Null\n", __FUNCTION__, 352);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceGetTimeZone(pDevCtx, pstTimeZone) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Device TimeZone Fail \n", __FUNCTION__, 360);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceGetDisplayInfo(void *pDevCtx, MHAL_DISP_DisplayInfo_t *pstDisplayInfo)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL)
    {
        DISP_ERR("%s %d, pDevCtx is Null\n", __FUNCTION__, 371);
        bRet = FALSE;
    }
    else if (DrvDispIfDeviceGetDisplayInfo(pDevCtx, pstDisplayInfo) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Device DisplayInfo Fail \n", __FUNCTION__, 379);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DeviceGetInstance(MS_U32 u32DeviceId, void **pDevCtx)
{
    u8 uVar1;

    uVar1 = DrvDispIfDeviceGetInstance(u32DeviceId,pDevCtx);
    if (uVar1 != 0)
        return uVar1 != 0;
    CamOsPrintf("\x1b[1;31m%s %d, Device DisplayInfo Fail \n\x1b[m", __FUNCTION__, 0x187);
    return uVar1 != 0;
}

MS_BOOL MHAL_DISP_DeviceSetPqConfig(void *pDevCtx, MHAL_DISP_PqConfig_t *pstPqCfg)
{
    u8 uVar1;

    uVar1 = DrvDispIfDeviceSetPqConfig(pDevCtx,pstPqCfg);
    if (uVar1 != 0)
        return uVar1 != 0;
    CamOsPrintf("\x1b[1;31m%s %d, Device DisplayInfo Fail \n\x1b[m", __FUNCTION__, 0x193);
    return uVar1 != 0;
}

MS_BOOL MHAL_DISP_VideoLayerCreateInstance(const MHAL_DISP_AllocPhyMem_t *pstAlloc, const MS_U32 u32LayerId, void **pVidLayerCtx)
{
    MS_BOOL bRet = TRUE;

    if (pstAlloc == NULL)
    {
        DISP_ERR("%s %d, pstAlloc is Null\n", __FUNCTION__, 413);
        bRet = FALSE;
    }
    else if (DrvDispIfVideoLayerCreateInstance((MHAL_DISP_AllocPhyMem_t *)pstAlloc, u32LayerId, pVidLayerCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, CreateInstance Fail\n", __FUNCTION__, 421);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_VideoLayerDestoryInstance(void *pVidLayerCtx)
{
    MS_BOOL bRet = TRUE;

    if (pVidLayerCtx == NULL)
    {
        DISP_ERR("%s %d, pVidLayerCtx is Null\n", __FUNCTION__, 433);
        bRet = FALSE;
    }
    else if (DrvDispIfVideoLayerDestoryInstance(pVidLayerCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, DestoryInstance Fail\n", __FUNCTION__, 441);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_VideoLayerEnable(void *pVidLayerCtx, const MS_BOOL bEnable)
{
    MS_BOOL bRet = TRUE;

    if (pVidLayerCtx == NULL)
    {
        DISP_ERR("%s %d, pVidLayerCtx is Null\n", __FUNCTION__, 454);
        bRet = FALSE;
    }
    else if (DrvDispIfVideoLayerEnable(pVidLayerCtx, bEnable ? TRUE : FALSE) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, VideoLayerEnable Fail\n", __FUNCTION__, 462);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_VideoLayerBind(void *pVidLayerCtx, void *pDevCtx)
{
    MS_BOOL bRet = TRUE;

    if (pVidLayerCtx == NULL || pDevCtx == NULL)
    {
        DISP_ERR("%s %d, pVidLayerCtx or PDevCtx is Null\n", __FUNCTION__, 474);
        bRet = FALSE;
    }
    else if (DrvDispIfVideoLayerBind(pVidLayerCtx, pDevCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, VideoLyaer Bind Fail\n", __FUNCTION__, 482);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_VideoLayerUnBind(void *pVidLayerCtx, void *pDevCtx)
{
    MS_BOOL bRet = TRUE;

    if (pVidLayerCtx == NULL || pDevCtx == NULL)
    {
        DISP_ERR("%s %d, pVidLayerCtx or PDevCtx is Null\n", __FUNCTION__, 494);
        bRet = FALSE;
    }
    else if (DrvDispIfVideoLayerUnBind(pVidLayerCtx, pDevCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, VideoLyaer UnBind Fail\n", __FUNCTION__, 502);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_VideoLayerSetAttr(void *pVidLayerCtx, const MHAL_DISP_VideoLayerAttr_t *pstAttr)
{
    MS_BOOL bRet = TRUE;

    if (pVidLayerCtx == NULL || pstAttr == NULL)
    {
        DISP_ERR("%s %d, pVidLayerCtx or pstAttr is Null\n", __FUNCTION__, 514);
        bRet = FALSE;
    }
    else if (DrvDispIfVideoLayerSetAttr(pVidLayerCtx, (MHAL_DISP_VideoLayerAttr_t *)pstAttr) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, VideoLyaer SetAttr Fail\n", __FUNCTION__, 522);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_VideoLayerBufferFire(void *pVidLayerCtx)
{
    MS_BOOL bRet = TRUE;

    if (pVidLayerCtx == NULL)
    {
        DISP_ERR("%s %d, pVidLayerCtx is Null\n", __FUNCTION__, 534);
        bRet = FALSE;
    }
    else if (DrvDispIfVideoLayerBufferFire(pVidLayerCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, VideoLyaer BufferFire Fail\n", __FUNCTION__, 542);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_VideoLayerCheckBufferFired(void *pVidLayerCtx)
{
    MS_BOOL bRet = TRUE;

    if (pVidLayerCtx == NULL)
    {
        DISP_ERR("%s %d, pVidLayerCtx is Null\n", __FUNCTION__, 554);
        bRet = FALSE;
    }
    else if (DrvDispIfVideoLayerCheckBufferFired(pVidLayerCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, VideoLyaer Check BufferFire Fail\n", __FUNCTION__, 562);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_VideoLayerSetCompress(void *pVidLayerCtx, const MHAL_DISP_CompressAttr_t *pstCompressAttr)
{
    MS_BOOL bRet = TRUE;

    if (pVidLayerCtx == NULL || pstCompressAttr == NULL)
    {
        DISP_ERR("%s %d, pVidLayerCtx or pstCompressAttr is Null\n", __FUNCTION__, 575);
        bRet = FALSE;
    }
    else if (DrvDispIfVideoLayerSetCompress(pVidLayerCtx, (MHAL_DISP_CompressAttr_t *)pstCompressAttr) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, VideoLyaer SetComporess Fail\n", __FUNCTION__, 583);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_VideoLayerSetPriority(void *pVidLayerCtx, const MS_U32 u32Priority)
{
    MS_BOOL bRet = TRUE;

    if (pVidLayerCtx == NULL)
    {
        DISP_ERR("%s %d, pVidLayerCtx is Null\n", __FUNCTION__, 596);
        bRet = FALSE;
    }
    else if (DrvDispIfVideoLayerSetPriority(pVidLayerCtx, u32Priority) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, VideoLyaer SetPriority Fail\n", __FUNCTION__, 604);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_InputPortCreateInstance(const MHAL_DISP_AllocPhyMem_t *pstAlloc, void *pVidLayerCtx, const MS_U32 u32PortId, void **pCtx)
{
    MS_BOOL bRet = TRUE;

    if (pstAlloc == NULL || pVidLayerCtx == NULL)
    {
        DISP_ERR("%s %d, pstAlloc or pVidLayerCtx is Null\n", __FUNCTION__, 615);
        bRet = FALSE;
    }
    else if (DrvDispIfInputPortCreateInstance((MHAL_DISP_AllocPhyMem_t *)pstAlloc, pVidLayerCtx, (u32)u32PortId, pCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, CreateInstance Fail\n", __FUNCTION__, 624);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_InputPortDestroyInstance(const void *pInputPortCtx)
{
    MS_BOOL bRet = TRUE;

    if (pInputPortCtx == NULL)
    {
        DISP_ERR("%s %d, pInputPortCtx is Null\n", __FUNCTION__, 636);
        bRet = FALSE;
    }
    else if (DrvDispIfInputPortDestroyInstance((void *)pInputPortCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, DestoryInstance Fail\n", __FUNCTION__, 644);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_InputPortFlip(void *pInputPortCtx, MHAL_DISP_VideoFrameData_t *pstVideoFrameBuffer)
{
    MS_BOOL bRet = TRUE;

    if (pInputPortCtx == NULL || pstVideoFrameBuffer == NULL)
    {
        DISP_ERR("%s %d, pInputPortCtx or pstVideoFrameBuffer is Null\n", __FUNCTION__, 656);
        bRet = FALSE;
    }
    else if (DrvDispIfInputPortFlip(pInputPortCtx, pstVideoFrameBuffer) == FALSE)
    {
        bRet = FALSE;
        DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, InputPort Flip Fail\n", __FUNCTION__, 664);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_InputPortEnable(void *pInputPortCtx, const MS_BOOL bEnable)
{
    MS_BOOL bRet = TRUE;

    if (pInputPortCtx == NULL)
    {
        DISP_ERR("%s %d, pInputPortCtx is Null\n", __FUNCTION__, 677);
        bRet = FALSE;
    }
    else if (DrvDispIfInputPortEnable(pInputPortCtx, bEnable ? TRUE : FALSE) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, InputPort Enable Fail\n", __FUNCTION__, 685);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_InputPortSetAttr(void *pInputPortCtx, const MHAL_DISP_InputPortAttr_t *pstAttr)
{
    MS_BOOL bRet = TRUE;

    if (pInputPortCtx == NULL || pstAttr == NULL)
    {
        DISP_ERR("%s %d, pInputPortCtx or pstAttr is Null\n", __FUNCTION__, 698);
        bRet = FALSE;
    }
    else if (DrvDispIfInputPortSetAttr(pInputPortCtx, (MHAL_DISP_InputPortAttr_t *)pstAttr) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, InputPort SetAttr Fail\n", __FUNCTION__, 706);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_InputPortShow(void *pInputPortCtx)
{
    MS_BOOL bRet = TRUE;

    if (pInputPortCtx == NULL)
    {
        DISP_ERR("%s %d, pInputPortCtx is Null\n", __FUNCTION__, 718);
        bRet = FALSE;
    }
    else if (DrvDispIfInputPortShow(pInputPortCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, InputPort Show Fail\n", __FUNCTION__, 726);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_InputPortHide(void *pInputPortCtx)
{
    MS_BOOL bRet = TRUE;

    if (pInputPortCtx == NULL)
    {
        DISP_ERR("%s %d, pInputPortCtx is Null\n", __FUNCTION__, 738);
        bRet = FALSE;
    }
    else if (DrvDispIfInputPortHide(pInputPortCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, InputPort Hide Fail\n", __FUNCTION__, 746);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_InputPortAttrBegin(void *pVidLayerCtx)
{
    MS_BOOL bRet = TRUE;

    if (pVidLayerCtx == NULL)
    {
        DISP_ERR("%s %d, pVidLayerCtx is Null\n", __FUNCTION__, 760);
        bRet = FALSE;
    }
    else if (DrvDispIfInputPortAttrBegin(pVidLayerCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, InputPort AttrBegin Fail\n", __FUNCTION__, 768);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_InputPortAttrEnd(void *pVidLayerCtx)
{
    MS_BOOL bRet = TRUE;

    if (pVidLayerCtx == NULL)
    {
        DISP_ERR("%s %d, pVidLayerCtx is Null\n", __FUNCTION__, 780);
        bRet = FALSE;
    }
    else if (DrvDispIfInputPortAttrEnd(pVidLayerCtx) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, InputPort AttrEnd Fail\n", __FUNCTION__, 788);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_InputPortRotate(void *pInputPortCtx, MHAL_DISP_RotateConfig_t *pstRotateCfg)
{
    MS_BOOL bRet = TRUE;

    if (pInputPortCtx == NULL)
    {
        DISP_ERR("%s %d, pInputPortCtx is Null\n", __FUNCTION__, 800);
        bRet = FALSE;
    }
    else if (DrvDispIfInputPortRotate(pInputPortCtx, pstRotateCfg) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, InputPort Rotate Fail\n", __FUNCTION__, 808);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_InputPortSetCropAttr(void *pInputPortCtx, MHAL_DISP_VidWinRect_t *pstWinRect)
{
    MS_BOOL bRet = TRUE;

    if (pInputPortCtx == NULL)
    {
        DISP_ERR("%s %d, pInputPortCtx is Null\n", __FUNCTION__, 821);
        bRet = FALSE;
    }
    else if (DrvDispIfInputPortSetCropAttr(pInputPortCtx, pstWinRect) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, InputPort Rotate Fail\n", __FUNCTION__, 829);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_InputPortSetRingBuffAttr(void *pInputPortCtx, MHAL_DISP_RingBufferAttr_t *pstRingBufAttr)
{
    MS_BOOL bRet = TRUE;

    if (pInputPortCtx == NULL)
    {
        DISP_ERR("%s %d, pInputPortCtx is Null\n", __FUNCTION__, 841);
        bRet = FALSE;
    }
    else if (DrvDispIfInputPortSetRingBuffAttr(pInputPortCtx, pstRingBufAttr) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, InputPort RingBuffAttr Fail\n", __FUNCTION__, 849);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DmaCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, MS_U32 u32DmaId, void **pDmaCtx)
{
    u8 uVar1;

    uVar1 = DrvDispIfDmaCreateInstance(pstAlloc,u32DmaId,pDmaCtx);
    if (uVar1 != 0)
        return uVar1 != 0;
    CamOsPrintf("\x1b[1;31m%s %d, CreateInstance Fail\n\x1b[m", __FUNCTION__, 0x35e);
    return uVar1 != 0;
}

MS_BOOL MHAL_DISP_DmaDestoryInstance(void *pDmaCtx)
{
    u8 uVar1;

    uVar1 = DrvDispIfDmaDestoryInstance(pDmaCtx);
    if (uVar1 != 0)
        return uVar1 != 0;
    CamOsPrintf("\x1b[1;31m%s %d, DestoryInstance Fail\n\x1b[m", __FUNCTION__, 0x369);
    return uVar1 != 0;
}

MS_BOOL MHAL_DISP_DmaBind(void *pDmaCtx, MHAL_DISP_DmaBindConfig_t *pstDmaBindCfg)
{
    u8 uVar1;

    uVar1 = DrvDispIfDmaBind(pDmaCtx,pstDmaBindCfg);
    if (uVar1 != 0)
        return uVar1 != 0;
    CamOsPrintf("\033[1;31m%s %d, Device Bind Dma Fail \n\033[m", __FUNCTION__, 0x374);
    return uVar1 != 0;
}

MS_BOOL MHAL_DISP_DmaUnBind(void *pDmaCtx, MHAL_DISP_DmaBindConfig_t *pstDmaBindCfg)
{
    MS_BOOL bRet = TRUE;

    if (DrvDispIfDmaUnBind(pDmaCtx, pstDmaBindCfg) != FALSE)
        return bRet;
    bRet = FALSE;
    DISP_ERR("%s %d, Device UnBind Dma Fail \n", __FUNCTION__, 895);
    return bRet;
}

MS_BOOL MHAL_DISP_DmaSetAttr(void *pDmaCtx, MHAL_DISP_DmaAttrConfig_t *pstDmaAttrCfg)
{
    MS_BOOL bRet = TRUE;

    if (DrvDispIfDmaSetAttr(pDmaCtx, pstDmaAttrCfg) != FALSE)
        return bRet;
    bRet = FALSE;
    DISP_ERR("%s %d, Device SetDmaAttr Fail \n", __FUNCTION__, 907);
    return bRet;
}

MS_BOOL MHAL_DISP_DmaSetBufferAttr(void *pDmaCtx, MHAL_DISP_DmaBufferAttrConfig_t *pstDmaBufferAttrCfg)
{
    MS_BOOL bRet = TRUE;

    if (DrvDispIfDmaSetBufferAttr(pDmaCtx, pstDmaBufferAttrCfg) != FALSE)
        return bRet;
    bRet = FALSE;
    DISP_ERR("%s %d, Device SetDmaBufferAttr Fail \n", __FUNCTION__, 918);
    return bRet;
}

MS_BOOL MHAL_DISP_EnableDmaIrq(void *pDmaCtx, MS_U32 u32DevIrq, MS_BOOL bEnable)
{
    MS_BOOL bRet = TRUE;

    if (pDmaCtx == NULL)
    {
        DISP_ERR("%s %d, Ctx is Null\n", __FUNCTION__, 930);
        bRet = FALSE;
    }
    else if (DrvDispIrqEnable(pDmaCtx, u32DevIrq, bEnable ? TRUE : FALSE) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Set EnableIrq Fail \n", __FUNCTION__, 938);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_ClearDmaInterrupt(void *pDmaCtx, void *pData)
{
    MS_BOOL bRet = TRUE;

    if (pDmaCtx == NULL)
    {
        DISP_ERR("%s %d, Ctx is Null\n", __FUNCTION__, 950);
        bRet = FALSE;
    }
    else if (DrvDispIrqClear(pDmaCtx, pData) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Clear Irq Fail \n", __FUNCTION__, 958);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_GetDmaIrqFlag(void *pDmaCtx, MHAL_DISP_IRQFlag_t *pstIrqFlag)
{
    MS_BOOL bRet = TRUE;

    if (pDmaCtx == NULL)
    {
        DISP_ERR("%s %d, Ctx is Null\n", __FUNCTION__, 971);
        bRet = FALSE;
    }
    else if (DrvDispIrqGetFlag(pDmaCtx, pstIrqFlag) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Clear Irq Fail \n", __FUNCTION__, 979);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_GetDmaIrq(void *pDmaCtx, MS_U32 *pu32DevIrq)
{
    MS_BOOL bRet = TRUE;

    if (pDmaCtx == NULL)
    {
        DISP_ERR("%s %d, Ctx is Null\n", __FUNCTION__, 992);
        bRet = FALSE;
    }
    else if (DrvDispIrqGetIsrNum(pDmaCtx, (long unsigned int *)pu32DevIrq) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Clear Irq Fail \n", __FUNCTION__, 1000);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_DbgLevel(void *p)
{
    MS_BOOL bRet = TRUE;

    if (p == NULL)
    {
        DISP_ERR("%s %d, p is Null\n", __FUNCTION__, 1012);
        bRet = FALSE;
    }
    else if (DrvDispIfSetDbgLevel(p) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Set DebugLevel Fail \n", __FUNCTION__, 1020);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_EnableDevIrq(void *pDevCtx, MS_U32 u32DevIrq, MS_BOOL bEnable)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL)
    {
        DISP_ERR("%s %d, Ctx is Null\n", __FUNCTION__, 1034);
        bRet = FALSE;
    }
    else if (DrvDispIrqEnable(pDevCtx, u32DevIrq, bEnable ? TRUE : FALSE) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Set EnableIrq Fail \n", __FUNCTION__, 1042);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_ClearDevInterrupt(void *pDevCtx, void *pData)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL)
    {
        DISP_ERR("%s %d, Ctx is Null\n", __FUNCTION__, 1054);
        bRet = FALSE;
    }
    else if (DrvDispIrqClear(pDevCtx, pData) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Clear Irq Fail \n", __FUNCTION__, 1062);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_GetDevIrqFlag(void *pDevCtx, MHAL_DISP_IRQFlag_t *pstIrqFlag)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL)
    {
        DISP_ERR("%s %d, Ctx is Null\n", __FUNCTION__, 1075);
        bRet = FALSE;
    }
    else if (DrvDispIrqGetFlag(pDevCtx, pstIrqFlag) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Clear Irq Fail \n", __FUNCTION__, 1083);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_GetDevIrq(void *pDevCtx, MS_U32 *pu32DevIrq)
{
    MS_BOOL bRet = TRUE;

    if (pDevCtx == NULL)
    {
        DISP_ERR("%s %d, Ctx is Null\n", __FUNCTION__, 1096);
        bRet = FALSE;
    }
    else if (DrvDispIrqGetIsrNum(pDevCtx, (long unsigned int *)pu32DevIrq) == FALSE)
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Clear Irq Fail \n", __FUNCTION__, 1104);
    }
    return bRet;
}

MS_BOOL MHAL_DISP_SetRegAccessConfig(void *pDevCtx, MHAL_DISP_RegAccessConfig_t *pstRegAccessCfg)
{
    MS_BOOL bRet = TRUE;

    if (DrvDispIfSetRegAccessConfig(pDevCtx, pstRegAccessCfg) != FALSE)
        return bRet;
    bRet = FALSE;
    DISP_ERR("%s %d, Device SetRegAccess Fail \n", __FUNCTION__, 1116);
    return bRet;
}

MS_BOOL MHAL_DISP_SetRegFlipConfig(void *pDevCtx, MHAL_DISP_RegFlipConfig_t *pstRegAccessCfg)
{
    MS_BOOL bRet = TRUE;

    if (DrvDispIfSetRegFlipConfig(pDevCtx, pstRegAccessCfg) != FALSE)
        return bRet;
    bRet = FALSE;
    DISP_ERR("%s %d, Device SetRegFlip Fail \n", __FUNCTION__, 1127);
    return bRet;
}

MS_BOOL MHAL_DISP_SetRegWaitDoneConfig(void *pDevCtx, MHAL_DISP_RegWaitDoneConfig_t *pstRegWaitDoneCfg)
{
    MS_BOOL bRet = TRUE;

    if (DrvDispIfSetRegWaitDoneConfig(pDevCtx, pstRegWaitDoneCfg) != FALSE)
        return bRet;
    bRet = FALSE;
    DISP_ERR("%s %d, Device SetRegWaitDone Fail \n", __FUNCTION__, 1138);
    return bRet;
}

