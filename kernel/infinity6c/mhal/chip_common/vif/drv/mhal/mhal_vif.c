#include "cam_os_wrapper.h"
#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_vif_datatype.h"
#include "../../hal/infinity6c/pub/vif_datatype.h"
#include "../../../ispscl/ispscl_isrcb/drv/pub/drv_ispscl_isrcb.h"
#include "../inc/drv_vif.h"
#include "../../hal/infinity6c/pub/hal_ispscl_vif.h"
#include "../inc/vif_common.h"
#include "../../hal/infinity6c/pub/hal_vif.h"
#include "../pub/drv_isp_vif.h"
#include "../inc/drv_vif_frame_handler.h"
#include "../inc/vif_log.h"

void MHal_Vif_DrvProbe(void);
void MHal_Vif_DrvRemove(void);
MS_S32 MHal_VIF_Init(void);
MS_S32 MHal_VIF_Deinit(void);
MS_S32 MHal_VIF_GroupSetConfig(MHal_VIF_GROUP nVifGroup, MHal_VIF_GroupCfg_t *pstGroupAttr, MHalAllocPhyMem_t *pstAlloc);
MS_S32 MHal_VIF_GroupEnable(MHal_VIF_GROUP nVifGroup);
MS_S32 MHal_VIF_GroupDisable(MHal_VIF_GROUP nVifGroup);
MS_S32 MHal_VIF_DevSetConfig(MHal_VIF_DEV nVifDev, MHal_VIF_DevCfg_t *pstDevAttr);
MS_S32 MHal_VIF_DevEnable(MHal_VIF_DEV nVifDev);
MS_S32 MHal_VIF_DevDisable(MHal_VIF_DEV nVifDev);
MS_S32 MHal_VIF_PipeSetConfig(MHal_VIF_DEV nVifDev, MHal_VIF_PIPE nVifPipe, MHal_VIF_PipeCfg_t *pstPipe);
MS_S32 MHal_VIF_PipeQuery(MHal_VIF_PIPE nVifPipe, MHal_VIF_DEV *pVifDev);
MS_S32 MHal_VIF_PortSetConfig(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_PortCfg_t *pstPort);
MS_S32 MHal_VIF_PortStatQuery(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_PortStat_t *pstStat);
MS_S32 MHal_VIF_QueueFrameBuffer(MHal_VIF_DEV nVifDev, MHal_VIF_PORT nVifPort, const MHal_VIF_RingBufElm_t *ptFbInfo);
MS_S32 MHal_VIF_QueryFramesInfo(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_FrameInfo_t *pFrameInfo);
MS_S32 MHal_VIF_RegisterEventCallback(MHal_VIF_DEV nVifDev, MHal_VIF_EventType_e eEventType, MHal_VIF_EventCallback_fp CallBack, u32 Param, void *pPrivateData);
MS_S32 MHal_VIF_RegisterFrameEventCallback(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_FrameEventType_e eEventType, MHal_VIF_FrameEventCallback_fp CallBack, u32 Param, void *pPrivateData);
MS_S32 MHal_VIF_DevReset(MHal_VIF_DEV nVifDev, MHal_VIF_ResetType_e eResetType);
MS_S32 MHal_VIF_RegisterGetPtsCallback(MHal_VIF_GetPts_fp pCallBack);
MS_S32 MHal_VIF_GetVIFDev2SensorPadMux(MHal_VIF_GROUP nVifGroup, MHal_VIFDev2SnrPadMux_t *pstMuxCfg);
MS_S32 MHal_VIF_InputMask(MHal_VIF_DEV nVifDev, MS_BOOL bMask);
MS_S32 MHal_VIF_GetInputMask(MHal_VIF_DEV nVifDev, MS_BOOL *bMask);
MS_U64 MHal_Vif_GetSensorFrmCnt64(MHal_VIF_DEV nVifDev);
MS_S32 MHal_VIF_PatGenCfg(u32 u32Group, MHal_VifPatGenCfg_t *tVifPatGen);
MS_S32 MHal_VIF_DataGenEnable(MHal_VIF_GROUP nVifGroup, MS_U8 Enable);
MS_S32 MHal_VIF_SetExternalConfig(MS_U32 u32SnrPad, MHal_ExternalConfigHwClass_e eHwClass, MHal_ExternalConfig_u *puExtCfg);
MS_S32 Mhal_VIF_DevSelectAFifo(MHal_VIF_DEV nVifDev, MHal_AFIFO_ID_e FifoID, bool IsMerged);
MS_S32 Mhal_VIF_DevGetAFifoID(MHal_VIF_DEV nVifDev, MHal_AFIFO_ID_e *AFifoID);
MS_S32 Mhal_VIF_GetAFifoInfo(MHal_AFIFO_ID_e AFifoID, MHal_VIF_FIFO_Info_t *FifoInfo);
MS_S32 Mhal_VIF_GetRealTimePipeSourceInfo(MHal_VIF_PIPE nVifPipe, MHal_VIF_DEV *nVifDev);

static CamOsMutex_t gVIFDevConfLock;

static CamOsMutex_t gVIFDevEnLock;

static CamOsMutex_t gVIFPortLock;

static CamOsMutex_t gVIFPipeConfLock;

static CamOsMutex_t gVIFDevResetLock;

static CamOsMutex_t gVIFInputMaskLock;

void MHal_Vif_DrvProbe(void)
{
    CamOsMutexInit(&gVIFDevConfLock);
    CamOsMutexInit(&gVIFDevEnLock);
    CamOsMutexInit(&gVIFPortLock);
    CamOsMutexInit(&gVIFPipeConfLock);
    CamOsMutexInit(&gVIFDevResetLock);
    CamOsMutexInit(&gVIFInputMaskLock);
}

void MHal_Vif_DrvRemove(void)
{
    CamOsMutexDestroy(&gVIFDevConfLock);
    CamOsMutexDestroy(&gVIFDevEnLock);
    CamOsMutexDestroy(&gVIFPortLock);
    CamOsMutexDestroy(&gVIFPipeConfLock);
    CamOsMutexDestroy(&gVIFDevResetLock);
    CamOsMutexDestroy(&gVIFInputMaskLock);
}

MS_S32 MHal_VIF_Init(void)
{
    MS_U32 nVifChn;

    for (nVifChn = 0; nVifChn < E_VIF_CHANNEL_NUM; nVifChn++)
    {
        DrvVifInputMask(nVifChn, 1, E_VIF_INPUT_MASK_CLIENT_MI);
    }

    DrvVifSetDefaultIntsMask();
    DrvVifSetDefaultFifoConfig();
    DrvVifSetDefaultPipeConfig();
    DrvVifIspWdmaInit(DrvVifIspGetHandle());

    return 0;
}
EXPORT_SYMBOL(MHal_VIF_Init);

MS_S32 MHal_VIF_Deinit(void)
{
    return 0;
}
EXPORT_SYMBOL(MHal_VIF_Deinit);

MS_S32 MHal_VIF_GroupSetConfig(MHal_VIF_GROUP nVifGroup, MHal_VIF_GroupCfg_t *pstGroupAttr, MHalAllocPhyMem_t *pstAlloc)
{
    MS_S32 ret = 0;

    switch (pstGroupAttr->eIntfMode)
    {
        case E_MHAL_VIF_MODE_BT656:
            ret = DrvVifGroupSetConfigBt656(nVifGroup, pstGroupAttr);

            if (ret != 0)
            {
                ret = -1;
                break;
            }

            DrvVifSetIntfMode(nVifGroup, pstGroupAttr->eIntfMode);
            DrvVifSetMultiplexMode(nVifGroup, pstGroupAttr->eMultiplexMode);
            break;
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            ret = DrvVifGroupSetConfigBt1120(nVifGroup, pstGroupAttr);

            if (ret != 0)
            {
                ret = -1;
                break;
            }

            DrvVifSetIntfMode(nVifGroup, pstGroupAttr->eIntfMode);
            DrvVifSetMultiplexMode(nVifGroup, pstGroupAttr->eMultiplexMode);
            break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
            ret = DrvVifGroupSetConfigParallel(nVifGroup, pstGroupAttr);

            if (ret != 0)
            {
                ret = -1;
                break;
            }

            DrvVifSetIntfMode(nVifGroup, pstGroupAttr->eIntfMode);
            DrvVifSetMultiplexMode(nVifGroup, E_MHAL_VIF_MULTIPLEX_MODE_MAX);
            break;
        case E_MHAL_VIF_MODE_MIPI:
        case E_MHAL_VIF_MODE_LVDS:
            ret = DrvVifGroupSetConfigMipi(nVifGroup, pstGroupAttr, pstAlloc);

            if (ret != 0)
            {
                ret = -1;
                break;
            }

            DrvVifSetIntfMode(nVifGroup, pstGroupAttr->eIntfMode);
            DrvVifSetMultiplexMode(nVifGroup, E_MHAL_VIF_MULTIPLEX_MODE_MAX);
            DrvVifSetHdrMode(nVifGroup, pstGroupAttr->eHDRMode);
            break;
        default:
            break;
    }

    return ret;
}
EXPORT_SYMBOL(MHal_VIF_GroupSetConfig);

MS_S32 MHal_VIF_GroupEnable(MHal_VIF_GROUP nVifGroup)
{
    return DrvVifGroupEnable(nVifGroup);
}
EXPORT_SYMBOL(MHal_VIF_GroupEnable);

MS_S32 MHal_VIF_GroupDisable(MHal_VIF_GROUP nVifGroup)
{
    return DrvVifGroupDisable(nVifGroup);
}
EXPORT_SYMBOL(MHal_VIF_GroupDisable);

MS_S32 MHal_VIF_DevSetConfig(MHal_VIF_DEV nVifDev, MHal_VIF_DevCfg_t *pstDevAttr)
{
    DrvVifContext_t *pDrvVifCtx = DrvVifGetCtx();
    s32 ret = 0;
    u32 nVifGroup;
    u8 u8VifPatternMode;
    MHal_VIF_IntfMode_e eIntfMode;
    MHalHDRType_e eHdrType;
    VifPatGenCfg_t tVifPatCfg;

    CamOsMutexLock(&gVIFDevConfLock);

    if (HalVifDevId2GroupId(nVifDev, &nVifGroup) != 0)
    {
        CamOsMutexUnlock(&gVIFDevConfLock);
        return -1;
    }

    eIntfMode = DrvVifGetIntfMode(nVifGroup);
    eHdrType = DrvVifGetHdrMode(nVifGroup);
    u8VifPatternMode = pDrvVifCtx->u8VifPatternMode[nVifGroup];

    if (pstDevAttr->OnFrameLineCount)
    {
        DrvVifLineCnt1(nVifDev, pstDevAttr->u32FrameModeLineCount);
        DrvVifRegisterEventCb(nVifDev, E_VIF_EVENT_LINE_CNT1_INT_CB, pstDevAttr->OnFrameLineCount, 0, NULL);
    }

    switch (eIntfMode)
    {
        case E_MHAL_VIF_MODE_BT656:
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            ret = DrvVifDevSetConfigBt656(nVifDev, pstDevAttr);
            break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
            ret = DrvVifDevSetConfigParallel(nVifDev, pstDevAttr);
            break;
        case E_MHAL_VIF_MODE_MIPI:
        case E_MHAL_VIF_MODE_LVDS:
            ret = DrvVifDevSetConfigMipi(nVifDev, pstDevAttr);
            break;
        default:
            break;
    }

    if (u8VifPatternMode && eHdrType == E_MHAL_HDR_TYPE_OFF)
    {
        if (pstDevAttr->ePixFormat == E_MHAL_PIXEL_FRAME_YUV422_YUYV || pstDevAttr->ePixFormat == E_MHAL_PIXEL_FRAME_YUV422_UYVY
            || pstDevAttr->ePixFormat == E_MHAL_PIXEL_FRAME_YUV422_YVYU || pstDevAttr->ePixFormat == E_MHAL_PIXEL_FRAME_YUV422_VYUY)
        {
            tVifPatCfg.eInputFmt = E_VIF_SENSOR_INPUT_FORMAT_YUV422;
            tVifPatCfg.eBayerID = E_VIF_RGRG_GBGB;
        }
        else if (pstDevAttr->ePixFormat == E_MHAL_PIXEL_FRAME_RGB_BAYER_RG)
        {
            tVifPatCfg.eInputFmt = E_VIF_SENSOR_INPUT_FORMAT_RGB;
            tVifPatCfg.eBayerID = E_VIF_RGRG_GBGB;
        }
        else if (pstDevAttr->ePixFormat == E_MHAL_PIXEL_FRAME_RGB_BAYER_GR)
        {
            tVifPatCfg.eInputFmt = E_VIF_SENSOR_INPUT_FORMAT_RGB;
            tVifPatCfg.eBayerID = E_VIF_GRGR_BGBG;
        }
        else if (pstDevAttr->ePixFormat == E_MHAL_PIXEL_FRAME_RGB_BAYER_BG)
        {
            tVifPatCfg.eInputFmt = E_VIF_SENSOR_INPUT_FORMAT_RGB;
            tVifPatCfg.eBayerID = E_VIF_BGBG_GRGR;
        }
        else if (pstDevAttr->ePixFormat == E_MHAL_PIXEL_FRAME_RGB_BAYER_GB)
        {
            tVifPatCfg.eInputFmt = E_VIF_SENSOR_INPUT_FORMAT_RGB;
            tVifPatCfg.eBayerID = E_VIF_GBGB_RGRG;
        }
        else
        {
            CamOsMutexUnlock(&gVIFDevConfLock);
            return -1;
        }

        tVifPatCfg.nWidth = pstDevAttr->stCapRect.u16Width;
        tVifPatCfg.nHeight = pstDevAttr->stCapRect.u16Height;
        tVifPatCfg.nColorPer = 0;

        if (pstDevAttr->eDataPrec == E_MHAL_DATA_PRECISION_8BPP)
        {
            tVifPatCfg.eSensorFormat_e = E_VIF_SENSOR_FORMAT_8BIT;
        }
        else if (pstDevAttr->eDataPrec == E_MHAL_DATA_PRECISION_10BPP)
        {
            tVifPatCfg.eSensorFormat_e = E_VIF_SENSOR_FORMAT_10BIT;
        }
        else if (pstDevAttr->eDataPrec == E_MHAL_DATA_PRECISION_12BPP)
        {
            tVifPatCfg.eSensorFormat_e = E_VIF_SENSOR_FORMAT_12BIT;
        }
        else
        {
            tVifPatCfg.eSensorFormat_e = E_VIF_SENSOR_FORMAT_16BIT;
        }

        if (pDrvVifCtx->multiplex_mode[nVifGroup] == E_MHAL_VIF_MULTIPLEX_MODE_2CH)
        {
            tVifPatCfg.nChn = 2;
        }
        else if (pDrvVifCtx->multiplex_mode[nVifGroup] == E_MHAL_VIF_MULTIPLEX_MODE_4CH)
        {
            tVifPatCfg.nChn = 4;
        }
        else
        {
            tVifPatCfg.nChn = 1;
        }

        tVifPatCfg.nFieldModeEnable = (pDrvVifCtx->eFrameScanMode[nVifGroup] == E_MHAL_FRAME_SCAN_MODE_INTERLACE) ? 1 : 0;
        DrvVifPatGenCfg(nVifGroup, &tVifPatCfg, E_VIF_ENABLE);
    }

    CamOsMutexUnlock(&gVIFDevConfLock);

    return ret;
}
EXPORT_SYMBOL(MHal_VIF_DevSetConfig);

MS_S32 MHal_VIF_DevEnable(MHal_VIF_DEV nVifDev)
{
    s32 ret;

    CamOsMutexLock(&gVIFDevEnLock);
    ret = DrvVifDevEnable(nVifDev);
    CamOsMutexUnlock(&gVIFDevEnLock);

    return ret ? -1 : 0;
}
EXPORT_SYMBOL(MHal_VIF_DevEnable);

MS_S32 MHal_VIF_DevDisable(MHal_VIF_DEV nVifDev)
{
    s32 ret;

    CamOsMutexLock(&gVIFDevEnLock);
    ret = DrvVifDevDisable(nVifDev);
    CamOsMutexUnlock(&gVIFDevEnLock);

    return ret ? -1 : 0;
}
EXPORT_SYMBOL(MHal_VIF_DevDisable);

MS_S32 MHal_VIF_PipeSetConfig(MHal_VIF_DEV nVifDev, MHal_VIF_PIPE nVifPipe, MHal_VIF_PipeCfg_t *pstPipe)
{
    s32 ret;

    CamOsMutexLock(&gVIFPipeConfLock);
    ret = DrvVifPipeSetConfig(nVifDev, nVifPipe, pstPipe);
    CamOsMutexUnlock(&gVIFPipeConfLock);

    return ret ? -1 : 0;
}
EXPORT_SYMBOL(MHal_VIF_PipeSetConfig);

MS_S32 MHal_VIF_PipeQuery(MHal_VIF_PIPE nVifPipe, MHal_VIF_DEV *pVifDev)
{
    u32 nVifChn;

    if (DrvVifGetPhyChnByPipe(nVifPipe, &nVifChn) != 0)
    {
        return -1;
    }

    if (HalVifChnID2DevId(nVifChn, (u32 *)pVifDev) != 0)
    {
        return -1;
    }

    return 0;
}
EXPORT_SYMBOL(MHal_VIF_PipeQuery);

MS_S32 MHal_VIF_PortSetConfig(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_PortCfg_t *pstPort)
{
    MS_S32 ret = 0;
    MHal_VIF_IntfMode_e eIntfMode;
    u32 nVifChn;
    u32 nVifDev;
    u32 nVifGroup;

    CamOsMutexLock(&gVIFPortLock);

    if ((u32)nVifPipe >= 4)
    {
        CamOsMutexUnlock(&gVIFPortLock);
        return -1;
    }

    if ((u32)nVifPort >= 2)
    {
        CamOsMutexUnlock(&gVIFPortLock);
        return -1;
    }

    DrvVifGetPhyChnByPipe(nVifPipe, &nVifChn);

    if (nVifChn == 0xFF)
    {
        CamOsMutexUnlock(&gVIFPortLock);
        return -1;
    }

    if (HalVifChnID2DevId(nVifChn, &nVifDev) != 0)
    {
        CamOsMutexUnlock(&gVIFPortLock);
        return -1;
    }

    if (HalVifDevId2GroupId(nVifDev, &nVifGroup) != 0)
    {
        CamOsMutexUnlock(&gVIFPortLock);
        return -1;
    }

    eIntfMode = DrvVifGetIntfMode(nVifGroup);
    DrvVifSetWorkMode(nVifDev, pstPort->eWorkMode);
    DrvVifSetPipe2PortStatus(nVifPipe, nVifPort, pstPort->u32Port_EN);

    switch (eIntfMode)
    {
        case E_MHAL_VIF_MODE_BT656:
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            ret = DrvVifPortSetConfigBt656(nVifPipe, nVifPort, pstPort);
            break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
            ret = DrvVifPortSetConfigParallel(nVifPipe, nVifPort, pstPort);
            break;
        case E_MHAL_VIF_MODE_MIPI:
        case E_MHAL_VIF_MODE_LVDS:
            ret = DrvVifPortSetConfigMipi(nVifPipe, nVifPort, pstPort);
            break;
        default:
            break;
    }

    if (ret != 0)
    {
        CamOsMutexUnlock(&gVIFPortLock);
        return -1;
    }

    if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
    {
        HalVifIspsclYuv2BSetRunningMode(nVifPipe, E_VIF_ISPSCL_FRAMEMODE);
    }
    else
    {
        HalVifIspsclYuv2BSetRunningMode(nVifPipe, E_VIF_ISPSCL_REALTIMEMODE);
    }

    CamOsMutexUnlock(&gVIFPortLock);

    return ret;
}
EXPORT_SYMBOL(MHal_VIF_PortSetConfig);

MS_S32 MHal_VIF_PortStatQuery(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_PortStat_t *pstStat)
{
    return DrvVifPortStatQuery(nVifPipe, nVifPort, pstStat);
}
EXPORT_SYMBOL(MHal_VIF_PortStatQuery);

MS_S32 MHal_VIF_QueueFrameBuffer(MHal_VIF_DEV nVifDev, MHal_VIF_PORT nVifPort, const MHal_VIF_RingBufElm_t *ptFbInfo)
{
    u32 u32Pipe;
    u8 u8ValidCnt;
    u32 u32VifGroup;
    MHalHDRType_e eHdrType;
    u64 u64Addr = ptFbInfo->u64PhyAddr[0];
    u32 u32Stride = ptFbInfo->u32Stride[0];

    if (HalVifDevId2GroupId(nVifDev, &u32VifGroup) != 0)
    {
        return -1;
    }

    if (DrvVifGetPipeByPhyChn(nVifDev, &u32Pipe) != 0)
    {
        return -1;
    }

    u32Pipe = u32Pipe + nVifPort * 4;

    if (DrvVifFrameGetValidCnt(u32Pipe, &u8ValidCnt) != 0)
    {
        return -1;
    }

    if (u8ValidCnt >= 4)
    {
        return -2;
    }

    if (ptFbInfo->eFieldType == E_MHAL_FIELDTYPE_BOTH)
    {
        DrvVifIspWdmaBaseUpModeEnable(DrvVifIspGetHandle(), u32Pipe, 1);
        DrvVifIspWdma2FieldTrigEnable(DrvVifIspGetHandle(), u32Pipe, 1, 1);
        DrvVifIspWdmaUpdateFieldAddr(DrvVifIspGetHandle(), u32Pipe, u64Addr + u32Stride, ptFbInfo->u8SkipFrame);
    }
    else
    {
        DrvVifIspWdmaBaseUpModeEnable(DrvVifIspGetHandle(), u32Pipe, 0);
        DrvVifIspWdma2FieldTrigEnable(DrvVifIspGetHandle(), u32Pipe, 0, 0);
    }

    eHdrType = DrvVifGetHdrMode(u32VifGroup);

    if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL || eHdrType == E_MHAL_HDR_TYPE_LI)
    {
        u32 u32HdrPipe = DrvVifGetHdrPipe(u32Pipe);

        if (DrvVifCheckMaskStatus(nVifDev) == 0 && u8ValidCnt < 2
            && DrvVifFrameHdrInsertCheck(u32Pipe, ptFbInfo->nCropH) != 0)
        {
            return -3;
        }

        DrvVifIspWdmaEnable(DrvVifIspGetHandle(), u32HdrPipe, 1);
        DrvVifIspWdmaUpdatePitch(DrvVifIspGetHandle(), u32HdrPipe, u32Stride >> 4);
        DrvVifIspWdmaUpdateAddr(DrvVifIspGetHandle(), u32HdrPipe, u64Addr + u32Stride * ptFbInfo->nCropH,
                                ptFbInfo->u8SkipFrame);
        DrvVifIspWdmaFifoPush(DrvVifIspGetHandle(), u32HdrPipe);
    }

    DrvVifIspWdmaEnable(DrvVifIspGetHandle(), u32Pipe, 1);
    DrvVifIspWdmaSetCrcMode(DrvVifIspGetHandle(), u32Pipe, ptFbInfo->eCrcMode);

    if (ptFbInfo->eFieldType == E_MHAL_FIELDTYPE_BOTH)
    {
        DrvVifIspWdmaUpdatePitch(DrvVifIspGetHandle(), u32Pipe, u32Stride >> 3);
    }
    else
    {
        DrvVifIspWdmaUpdatePitch(DrvVifIspGetHandle(), u32Pipe, u32Stride >> 4);
    }

    DrvVifIspWdmaUpdateAddr(DrvVifIspGetHandle(), u32Pipe, u64Addr, ptFbInfo->u8SkipFrame);
    DrvVifIspWdmaFifoPush(DrvVifIspGetHandle(), u32Pipe);

    return 0;
}
EXPORT_SYMBOL(MHal_VIF_QueueFrameBuffer);

MS_S32 MHal_VIF_QueryFramesInfo(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_FrameInfo_t *pFrameInfo)
{
    u8 u8ValidCnt;
    u32 u32CurrentWrite;
    u32 u32DoneBase;
    u32 u32FinishTime;
    u64 u64CurrentWrite;
    u64 u64DoneBase;
    u8 u8TmpValidCnt;
    u32 u32TmpDoneBase;
    u8 u8WdmaInactive = 0;

    do
    {
        DrvVifFrameGetValidCnt(nVifPipe, &u8ValidCnt);

        do
        {
            DrvVifFrameGetDoneBase(nVifPipe, &u32DoneBase);
            DrvVifFrameGetDoneBase(nVifPipe, &u32TmpDoneBase);
        } while (u32DoneBase != u32TmpDoneBase);

        DrvVifFrameGetValidCnt(nVifPipe, &u8TmpValidCnt);
    } while (u8ValidCnt != u8TmpValidCnt);

    DrvVifFrameGetCurWriteAddr(nVifPipe, &u32CurrentWrite);
    DrvVifFrameGetFinishTime(nVifPipe, &u32FinishTime);
    DrvVifFrameGetWdmaInactive(nVifPipe, &u8WdmaInactive);
    u64CurrentWrite = (u64)u32CurrentWrite << 4;
    u64DoneBase = (u64)u32DoneBase << 4;
    pFrameInfo->u8ValidCnt = u8ValidCnt;
    pFrameInfo->u64CurrentWrite = u64CurrentWrite;
    pFrameInfo->u64DoneBase = u64DoneBase;
    pFrameInfo->u64Pts = DrvVifFrameGetPtsValue(nVifPipe);
    pFrameInfo->u64MetaData = DrvVifGetSensorFrmCnt64(nVifPipe) + ((u64)nVifPipe << 48);
    pFrameInfo->u8WdmaInactive = u8WdmaInactive;
    VIFPipeDbgGetEn(nVifPipe);

    return 0;
}
EXPORT_SYMBOL(MHal_VIF_QueryFramesInfo);

MS_S32 MHal_VIF_RegisterEventCallback(MHal_VIF_DEV nVifDev, MHal_VIF_EventType_e eEventType, MHal_VIF_EventCallback_fp CallBack, u32 Param, void *pPrivateData)
{
    MS_S32 ret = 0;

    switch (eEventType)
    {
        case E_VIF_EVENT_FRAME_START:
            DrvVifRegisterEventCb(nVifDev, E_VIF_EVENT_FRAME_START_INT_CB, CallBack, Param, pPrivateData);
            break;
        case E_VIF_EVENT_FRAME_END:
            DrvVifRegisterEventCb(nVifDev, E_VIF_EVENT_FRAME_END_INT_CB, CallBack, Param, pPrivateData);
            break;
        case E_VIF_EVENT_LINE_COUNT_HIT0:
            DrvVifRegisterEventCb(nVifDev, E_VIF_EVENT_LINE_CNT0_INT_CB, CallBack, Param, pPrivateData);
            break;
        case E_VIF_EVENT_LINE_COUNT_HIT1:
            DrvVifRegisterEventCb(nVifDev, E_VIF_EVENT_LINE_CNT1_INT_CB, CallBack, Param, pPrivateData);
            break;
        case E_VIF_EVENT_FIFO_FULL:
            DrvVifRegisterEventCb(nVifDev, E_VIF_EVENT_FIFO_FULL_CB, CallBack, Param, pPrivateData);
            break;
        default:
            ret = -1;
            break;
    }

    return ret;
}
EXPORT_SYMBOL(MHal_VIF_RegisterEventCallback);

MS_S32 MHal_VIF_RegisterFrameEventCallback(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_FrameEventType_e eEventType, MHal_VIF_FrameEventCallback_fp CallBack, u32 Param, void *pPrivateData)
{
    MS_S32 ret = 0;

    if ((u32)nVifPipe >= 4 || (u32)nVifPort >= 1)
    {
        return -1;
    }

    switch (eEventType)
    {
        case E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE:
            DrvVifRegisterFrameEventCb(nVifPipe, nVifPort, E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE_CB, CallBack, Param, pPrivateData);
            break;
        case E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC:
            DrvVifRegisterFrameEventCb(nVifPipe, nVifPort, E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC_CB, CallBack, Param, pPrivateData);
            break;
        case E_VIF_FRAME_EVENT_WDMA_FRAME_START:
            DrvVifRegisterFrameEventCb(nVifPipe, nVifPort, E_VIF_FRAME_EVENT_WDMA_FRAME_START_CB, CallBack, Param, pPrivateData);
            break;
        case E_VIF_FRAME_EVENT_WDMA_DONE:
            DrvVifRegisterFrameEventCb(nVifPipe, nVifPort, E_VIF_FRAME_EVENT_WDMA_DONE_CB, CallBack, Param, pPrivateData);
            break;
        case E_VIF_FRAME_EVENT_WDMA_LINE_CNT:
            DrvVifRegisterFrameEventCb(nVifPipe, nVifPort, E_VIF_FRAME_EVENT_WDMA_LINE_CNT_CB, CallBack, Param, pPrivateData);
            break;
        default:
            ret = -1;
            break;
    }

    return ret;
}
EXPORT_SYMBOL(MHal_VIF_RegisterFrameEventCallback);

MS_S32 MHal_VIF_DevReset(MHal_VIF_DEV nVifDev, MHal_VIF_ResetType_e eResetType)
{
    MS_S32 ret = 0;
    MHalHDRType_e eHdrType;
    u32 nVifGroup = 0;
    u32 u32VifPipe;
    u32 u32WaitCnt = 0;

    CamOsMutexLock(&gVIFDevResetLock);

    if (HalVifDevId2GroupId(nVifDev, &nVifGroup) != 0)
    {
        CamOsMutexUnlock(&gVIFDevResetLock);
        return -1;
    }

    eHdrType = DrvVifGetHdrMode(nVifGroup);
    DrvVifGetWorkMode(nVifDev);

    if (DrvVifGetPipeByPhyChn(nVifDev, &u32VifPipe) != 0)
    {
        CamOsMutexUnlock(&gVIFDevResetLock);
        return -1;
    }

    switch (eResetType)
    {
        case E_VIF_RESET_FIFO:
            DrvVifIspAfifoReset(DrvVifIspGetHandle(), nVifDev);
            break;
        case E_VIF_RESET_WDMA:
            ret = DrvVifIspWdmaReset(DrvVifIspGetHandle(), nVifDev);

            if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL)
            {
                DrvVifIspWdmaReset(DrvVifIspGetHandle(), nVifDev + 1);
            }

            DrvVifSetWdmaResetDone(nVifDev, 1);

            while (DrvVifGetFifoFullDrop(nVifDev))
            {
                if (++u32WaitCnt > 20000)
                {
                    DrvVifSetFifoFullDrop(nVifDev, 0);
                    ret = -1;
                    break;
                }
                CamOsUsSleep(100);
            }

            DrvVifSetWdmaResetDone(nVifDev, 0);
            break;
        case E_VIF_RESET_FIFO_WDMA_GROUP:
            DrvVifIspAfifoWdmaReset(DrvVifIspGetHandle(), nVifDev);
            break;
        default:
            ret = -1;
            break;
    }

    CamOsMutexUnlock(&gVIFDevResetLock);

    return ret;
}
EXPORT_SYMBOL(MHal_VIF_DevReset);

MS_S32 MHal_VIF_RegisterGetPtsCallback(MHal_VIF_GetPts_fp pCallBack)
{
    extern void *g_pFuncGetPts;

    g_pFuncGetPts = pCallBack;

    return 0;
}
EXPORT_SYMBOL(MHal_VIF_RegisterGetPtsCallback);

MS_S32 MHal_VIF_GetVIFDev2SensorPadMux(MHal_VIF_GROUP nVifGroup, MHal_VIFDev2SnrPadMux_t *pstMuxCfg)
{
    MS_U32 nVifSubDev;
    MS_U8 nSnrPad;
    MS_U8 nPlaneId = 0;

    for (nVifSubDev = 0; nVifSubDev < 4; nVifSubDev++)
    {
        DrvVifGetDev2SnrPadId(nVifGroup, nVifGroup * 4 + nVifSubDev, &nSnrPad, &nPlaneId);
        pstMuxCfg->eSnrPad = nSnrPad;
        pstMuxCfg->nPlaneId[nVifSubDev] = nPlaneId;
    }

    return 0;
}
EXPORT_SYMBOL(MHal_VIF_GetVIFDev2SensorPadMux);

MS_S32 MHal_VIF_InputMask(MHal_VIF_DEV nVifDev, MS_BOOL bMask)
{
    MS_S32 ret = 0;
    MHalHDRType_e eHdrType;
    u32 nVifChn = 0;
    u32 nVifGroup = 0;

    if (HalVifDevId2GroupId(nVifDev, &nVifGroup) != 0)
    {
        return -1;
    }

    if (HalVifDevId2ChnId(nVifDev, &nVifChn) != 0)
    {
        return -1;
    }

    if (DrvVifCheckMaskStatus(nVifChn) == bMask)
    {
        return ret;
    }

    eHdrType = DrvVifGetHdrMode(nVifGroup);
    DrvVifGetWorkMode(nVifDev);

    if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL || eHdrType == E_MHAL_HDR_TYPE_LI)
    {
        u32 nVifDevHdr;
        u32 nVifChnHdr;
        u8 nPlane;

        if (DrvVifFindNextDevId(nVifDev, &nVifDevHdr, &nPlane) != 0)
        {
            return -1;
        }

        if (HalVifDevId2ChnId(nVifDevHdr, &nVifChnHdr) != 0)
        {
            return -1;
        }

        DrvVifInputMaskFrameSync(nVifChnHdr, bMask, E_VIF_INPUT_MASK_CLIENT_MI);
        DrvVifInputMaskFrameSync(nVifChn, bMask, E_VIF_INPUT_MASK_CLIENT_MI);
        DrvVifTriggerMaskChange(nVifChn);
    }
    else
    {
        CamOsMutexLock(&gVIFInputMaskLock);
        DrvVifInputMask(nVifChn, bMask, E_VIF_INPUT_MASK_CLIENT_MI);
        CamOsMutexUnlock(&gVIFInputMaskLock);
    }

    if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL || eHdrType == E_MHAL_HDR_TYPE_LI)
    {
        u32 nVifDevHdr;
        u32 nVifChnHdr;
        u8 nPlane;

        if (DrvVifFindNextDevId(nVifDev, &nVifDevHdr, &nPlane) != 0)
        {
            return -1;
        }

        if (HalVifDevId2ChnId(nVifDevHdr, &nVifChnHdr) != 0)
        {
            return -1;
        }

        if (DrvVifCheckInputMask(nVifChnHdr, bMask) != 0)
        {
            return -1;
        }
    }

    if (DrvVifCheckInputMask(nVifChn, bMask) != 0)
    {
        return -1;
    }

    return ret;
}
EXPORT_SYMBOL(MHal_VIF_InputMask);

MS_S32 MHal_VIF_GetInputMask(MHal_VIF_DEV nVifDev, MS_BOOL *bMask)
{
    MS_S32 ret = 0;
    MHalHDRType_e eHdrType;
    MHal_VIF_WorkMode_e eWorkMode;
    u32 nMask;
    u32 u32MaskHdr = 1;
    u32 nVifChn = 0;
    u32 nVifGroup = 0;

    if (HalVifDevId2GroupId(nVifDev, &nVifGroup) != 0)
    {
        return -1;
    }

    if (HalVifDevId2ChnId(nVifDev, &nVifChn) != 0)
    {
        return -1;
    }

    eHdrType = DrvVifGetHdrMode(nVifGroup);
    eWorkMode = DrvVifGetWorkMode(nVifDev);
    nMask = HalVifGetSensorMask(nVifChn);

    if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL
        || (eWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME && eHdrType == E_MHAL_HDR_TYPE_LI))
    {
        u32 nVifDevHdr;
        u32 nVifChnHdr;
        u8 nPlane;

        if (DrvVifFindNextDevId(nVifDev, &nVifDevHdr, &nPlane) != 0)
        {
            return -1;
        }

        if (HalVifDevId2ChnId(nVifDevHdr, &nVifChnHdr) != 0)
        {
            return -1;
        }

        u32MaskHdr = HalVifGetSensorMask(nVifChnHdr);
    }

    *bMask = nMask & u32MaskHdr;

    return ret;
}
EXPORT_SYMBOL(MHal_VIF_GetInputMask);

MS_U64 MHal_Vif_GetSensorFrmCnt64(MHal_VIF_DEV nVifDev)
{
    u32 nVifChn = 0;

    if (HalVifDevId2ChnId(nVifDev, &nVifChn) != 0)
    {
        return (MS_U64)-1;
    }

    return DrvVifGetSensorFrmCnt64(nVifChn);
}
EXPORT_SYMBOL(MHal_Vif_GetSensorFrmCnt64);

MS_S32 MHal_VIF_PatGenCfg(u32 u32Group, MHal_VifPatGenCfg_t *tVifPatGen)
{
    VifPatGenCfg_t tVifPatCfg;

    memset(&tVifPatCfg, 0, sizeof(tVifPatCfg));

    if (tVifPatGen->eInputFmt == E_MHAL_PIXEL_FRAME_YUV422_YUYV || tVifPatGen->eInputFmt == E_MHAL_PIXEL_FRAME_YUV422_UYVY
        || tVifPatGen->eInputFmt == E_MHAL_PIXEL_FRAME_YUV422_YVYU || tVifPatGen->eInputFmt == E_MHAL_PIXEL_FRAME_YUV422_VYUY)
    {
        tVifPatCfg.eInputFmt = E_VIF_SENSOR_INPUT_FORMAT_YUV422;
        tVifPatCfg.eBayerID = E_VIF_RGRG_GBGB;
        tVifPatCfg.eSensorFormat_e = E_VIF_SENSOR_FORMAT_16BIT;
    }
    else if (tVifPatGen->eInputFmt == E_MHAL_PIXEL_FRAME_RGB_BAYER_RG)
    {
        tVifPatCfg.eInputFmt = E_VIF_SENSOR_INPUT_FORMAT_RGB;
        tVifPatCfg.eBayerID = E_VIF_RGRG_GBGB;
        tVifPatCfg.eSensorFormat_e = E_VIF_SENSOR_FORMAT_12BIT;
    }
    else if (tVifPatGen->eInputFmt == E_MHAL_PIXEL_FRAME_RGB_BAYER_GR)
    {
        tVifPatCfg.eInputFmt = E_VIF_SENSOR_INPUT_FORMAT_RGB;
        tVifPatCfg.eBayerID = E_VIF_GRGR_BGBG;
        tVifPatCfg.eSensorFormat_e = E_VIF_SENSOR_FORMAT_12BIT;
    }
    else if (tVifPatGen->eInputFmt == E_MHAL_PIXEL_FRAME_RGB_BAYER_BG)
    {
        tVifPatCfg.eInputFmt = E_VIF_SENSOR_INPUT_FORMAT_RGB;
        tVifPatCfg.eBayerID = E_VIF_BGBG_GRGR;
        tVifPatCfg.eSensorFormat_e = E_VIF_SENSOR_FORMAT_12BIT;
    }
    else if (tVifPatGen->eInputFmt == E_MHAL_PIXEL_FRAME_RGB_BAYER_GB)
    {
        tVifPatCfg.eInputFmt = E_VIF_SENSOR_INPUT_FORMAT_RGB;
        tVifPatCfg.eBayerID = E_VIF_GBGB_RGRG;
        tVifPatCfg.eSensorFormat_e = E_VIF_SENSOR_FORMAT_12BIT;
    }

    tVifPatCfg.nWidth = tVifPatGen->nWidth;
    tVifPatCfg.nHeight = tVifPatGen->nHeight;
    tVifPatCfg.nChn = tVifPatGen->nChn;
    tVifPatCfg.nEnable = tVifPatGen->nEnable;
    tVifPatCfg.nFieldModeEnable = tVifPatGen->nFieldModeEnable;

    return DrvVifPatGenCfg(u32Group, &tVifPatCfg, tVifPatCfg.nEnable);
}
EXPORT_SYMBOL(MHal_VIF_PatGenCfg);

MS_S32 MHal_VIF_DataGenEnable(MHal_VIF_GROUP nVifGroup, MS_U8 Enable)
{
    return DrvVifDataGenEnable(nVifGroup, Enable);
}
EXPORT_SYMBOL(MHal_VIF_DataGenEnable);

MS_S32 MHal_VIF_SetExternalConfig(MS_U32 u32SnrPad, MHal_ExternalConfigHwClass_e eHwClass, MHal_ExternalConfig_u *puExtCfg)
{
    DrvVifSetExternalConfig(u32SnrPad, eHwClass, puExtCfg);

    return 0;
}
EXPORT_SYMBOL(MHal_VIF_SetExternalConfig);

MS_S32 Mhal_VIF_DevSelectAFifo(MHal_VIF_DEV nVifDev, MHal_AFIFO_ID_e FifoID, bool IsMerged)
{
    DrvVif_DevSelectAFifo(nVifDev, FifoID, IsMerged);

    return 0;
}
EXPORT_SYMBOL(Mhal_VIF_DevSelectAFifo);

MS_S32 Mhal_VIF_DevGetAFifoID(MHal_VIF_DEV nVifDev, MHal_AFIFO_ID_e *AFifoID)
{
    u32 AFifo_ID = DrvVif_DevGetAFifoID(nVifDev);

    CamOsPrintf("nVifDev=%d, AFifo_ID=%d \n", nVifDev, AFifo_ID);

    if (AFifo_ID == 0)
    {
        *AFifoID = E_MHAL_AFIFO_ID_0;
    }
    else if (AFifo_ID == 1)
    {
        *AFifoID = E_MHAL_AFIFO_ID_1;
    }
    else if (AFifo_ID == 2)
    {
        *AFifoID = E_MHAL_AFIFO_ID_2;
    }
    else if (AFifo_ID == 3)
    {
        *AFifoID = E_MHAL_AFIFO_ID_3;
    }
    else
    {
        *AFifoID = E_MHAL_AFIFO_ID_NA;
    }

    return 0;
}
EXPORT_SYMBOL(Mhal_VIF_DevGetAFifoID);

MS_S32 Mhal_VIF_GetAFifoInfo(MHal_AFIFO_ID_e AFifoID, MHal_VIF_FIFO_Info_t *FifoInfo)
{
    DrvVif_GetAFifoMergeStatus(AFifoID, FifoInfo);

    return 0;
}
EXPORT_SYMBOL(Mhal_VIF_GetAFifoInfo);

MS_S32 Mhal_VIF_GetRealTimePipeSourceInfo(MHal_VIF_PIPE nVifPipe, MHal_VIF_DEV *nVifDev)
{
    *nVifDev = DrvVif_GetRealTimePipeSourceInfo(nVifPipe);

    return 0;
}
EXPORT_SYMBOL(Mhal_VIF_GetRealTimePipeSourceInfo);
