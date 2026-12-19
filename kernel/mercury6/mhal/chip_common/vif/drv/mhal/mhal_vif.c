#include "cam_os_wrapper.h"
#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_vif_datatype.h"
#include "../../hal/mercury6/pub/vif_datatype.h"
#include "../inc/drv_vif.h"
#include "../../hal/mercury6/pub/hal_ispscl_vif.h"
#include "../inc/vif_common.h"
#include "../inc/vif_log.h"
#include "../../common/drv_ms_isp_general_vif.h"
#include "../../hal/mercury6/pub/hal_vif.h"
#include "../pub/drv_isp_vif.h"

static CamOsMutex_t gVIFDevConfLock;

static CamOsMutex_t gVIFDevEnLock;

static CamOsMutex_t gVIFPortLock;

MS_S32 MHal_VIF_Init(void)
{
    MS_U32 nVifChn;

    CamOsMutexInit(&gVIFDevConfLock);
    CamOsMutexInit(&gVIFDevEnLock);
    CamOsMutexInit(&gVIFPortLock);

    for (nVifChn = 0; nVifChn < 16; nVifChn++)
    {
        DrvVif_InputMask(nVifChn, 1, VifInputMaskClientMI);
    }

    DrvVif_SetDefaultIntsMask();

    DrvVif_SetDefaultPipeConfig();

    return 0;
}

inline MS_S32 MHal_VIF_Deinit(void)
{
    return 0;
}

MS_S32 MHal_VIF_Reset(void)
{
    return MHal_VIF_Deinit();
}

MS_S32 MHal_VIF_GroupSetConfig(MHal_VIF_GROUP nVifGroup, MHal_VIF_GroupCfg_t *pstGroupAttr, MHalAllocPhyMem_t *pstAlloc)
{
    MS_S32 ret = 0;

    switch (pstGroupAttr->eIntfMode)
    {
        case E_MHAL_VIF_MODE_BT656:
            ret = DrvVif_GroupSetConfig_BT656(nVifGroup, pstGroupAttr);
            if (ret != 0)
            {
                ret = -1;
                break;
            }
            DrvVif_SetIntfMode(nVifGroup, pstGroupAttr->eIntfMode);
            DrvVif_SetMultiplexMode(nVifGroup, pstGroupAttr->eMultiplexMode);
            break;
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            ret = DrvVif_GroupSetConfig_BT1120(nVifGroup, pstGroupAttr);
            if (ret != 0)
            {
                ret = -1;
                break;
            }
            DrvVif_SetIntfMode(nVifGroup, pstGroupAttr->eIntfMode);
            DrvVif_SetMultiplexMode(nVifGroup, pstGroupAttr->eMultiplexMode);
            break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
            ret = DrvVif_GroupSetConfig_Parallel(nVifGroup, pstGroupAttr);
            if (ret != 0)
            {
                ret = -1;
                break;
            }
            DrvVif_SetIntfMode(nVifGroup, pstGroupAttr->eIntfMode);
            DrvVif_SetMultiplexMode(nVifGroup, E_MHAL_VIF_MULTIPLEX_MODE_MAX);
            break;
        case E_MHAL_VIF_MODE_MIPI:
            ret = DrvVif_GroupSetConfig_MIPI(nVifGroup, pstGroupAttr, pstAlloc);
            if (ret != 0)
            {
                ret = -1;
                break;
            }
            DrvVif_SetIntfMode(nVifGroup, pstGroupAttr->eIntfMode);
            DrvVif_SetMultiplexMode(nVifGroup, E_MHAL_VIF_MULTIPLEX_MODE_MAX);
            DrvVif_SetHdrMode(nVifGroup, pstGroupAttr->eHDRMode);
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "Invaild device interface mode\n");
            break;
    }

    return ret;
}

MS_S32 MHal_VIF_GroupEnable(MHal_VIF_GROUP nVifGroup)
{
    return DrvVif_GroupEnable(nVifGroup);
}

MS_S32 MHal_VIF_GroupDisable(MHal_VIF_GROUP nVifGroup)
{
    return DrvVif_GroupDisable(nVifGroup);
}

MS_S32 MHal_VIF_DevSetConfig(MHal_VIF_DEV nVifDev, MHal_VIF_DevCfg_t *pstDevAttr)
{
    s32 ret = 0;
    u32 nVifGroup;
    u32 nVifChn;
    MHal_VIF_IntfMode_e eIntfMode;

    CamOsMutexLock(&gVIFDevConfLock);

    if (HalVif_DevID2GroupID(nVifDev, &nVifGroup) != 0)
    {
        CamOsMutexUnlock(&gVIFDevConfLock);
        return -1;
    }

    if (HalVif_DevID2ChnID(nVifDev, &nVifChn) != 0)
    {
        CamOsMutexUnlock(&gVIFDevConfLock);
        return -1;
    }

    eIntfMode = DrvVif_GetIntfMode(nVifGroup);

    VIFLOG(VIF_LOG_LV_INFO, "[%s] eIntfMode %d, nVifDev %d", __FUNCTION__, eIntfMode, nVifDev);

    if (nVifChn == 12)
    {
        HalVif_FIFOMUXSelect(nVifChn, 3, 1);
    }

    if (pstDevAttr->OnFrameLineCount)
    {
        DrvVif_LineCnt1(nVifChn, pstDevAttr->u32FrameModeLineCount);
        DrvVif_RegisterLineCntCb(nVifChn, pstDevAttr->OnFrameLineCount, 0, NULL);
    }

    switch (eIntfMode)
    {
        case E_MHAL_VIF_MODE_BT656:
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            ret = DrvVif_DevSetConfig_BT656(nVifDev, pstDevAttr);
            break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
            ret = DrvVif_DevSetConfig_Parallel(nVifDev, pstDevAttr);
            break;
        case E_MHAL_VIF_MODE_MIPI:
            ret = DrvVif_DevSetConfig_MIPI(nVifDev, pstDevAttr);
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "Invaild device interface mode\n");
            break;
    }

    CamOsMutexUnlock(&gVIFDevConfLock);

    return ret;
}

MS_S32 MHal_VIF_DevEnable(MHal_VIF_DEV nVifDev)
{
    s32 ret;

    CamOsMutexLock(&gVIFDevEnLock);

    ret = DrvVif_DevEnable(nVifDev);

    CamOsMutexUnlock(&gVIFDevEnLock);

    return ret ? -1 : 0;
}

MS_S32 MHal_VIF_DevDisable(MHal_VIF_DEV nVifDev)
{
    s32 ret;

    CamOsMutexLock(&gVIFDevEnLock);

    ret = DrvVif_DevDisable(nVifDev);

    CamOsMutexUnlock(&gVIFDevEnLock);

    return ret ? -1 : 0;
}

MS_S32 MHal_VIF_PipeSetConfig(MHal_VIF_DEV nVifDev, MHal_VIF_PIPE nVifPipe, MHal_VIF_PipeCfg_t *pstPipe)
{
    return DrvVif_PipeSetConfig(nVifDev, nVifPipe, pstPipe);
}

MS_S32 MHal_VIF_PipeQuery(MHal_VIF_PIPE nVifPipe, MHal_VIF_DEV *pVifDev)
{
    return 0;
}

MS_S32 MHal_VIF_PortSetConfig(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_PortCfg_t *pstPort)
{
    MS_S32 ret = 0;
    MHal_VIF_IntfMode_e eIntfMode;
    u32 nVifChn, nVifDev, nVifGroup;

    VIFLOG(VIF_LOG_LV_INFO, "[%s] Pipe=%d, Port=%d\n", __FUNCTION__, nVifPipe, nVifPort);

    CamOsMutexLock(&gVIFPortLock);

    if (nVifPipe >= 8)
    {
        CamOsMutexUnlock(&gVIFPortLock);
        VIFLOG(VIF_LOG_LV_ERR, "VifPipe over range. (max %d)\n", 8);
        return -1;
    }

    if (nVifPort >= 2)
    {
        CamOsMutexUnlock(&gVIFPortLock);
        VIFLOG(VIF_LOG_LV_ERR, "VifPort over range. (max %d)\n", 2);
        return -1;
    }

    DrvVif_GetPhyChnByPipe(nVifPipe, &nVifChn);

    if (nVifChn == 0xff)
    {
        CamOsMutexUnlock(&gVIFPortLock);
        VIFLOG(VIF_LOG_LV_ERR, "[%s] Please confirm set vif pipe config first\n", __FUNCTION__);
        return -1;
    }

    if (HalVif_ChnID2DevID(nVifChn, &nVifDev) != 0)
    {
        CamOsMutexUnlock(&gVIFPortLock);
        return -1;
    }

    if (HalVif_DevID2GroupID(nVifDev, &nVifGroup) != 0)
    {
        CamOsMutexUnlock(&gVIFPortLock);
        return -1;
    }

    eIntfMode = DrvVif_GetIntfMode(nVifGroup);

    VIFLOG(VIF_LOG_LV_INFO, "[%s] VifGroup=%d, VifChn=%d, VifDev=%d, eIntfMode=%d\n", __FUNCTION__, nVifGroup, nVifChn, nVifDev, eIntfMode);

    DrvVif_SetWorkMode(nVifDev, pstPort->eWorkMode);
    DrvVif_SetPipe2PortStatus(nVifPipe, nVifPort, pstPort->u32Port_EN);

    switch (eIntfMode)
    {
        case E_MHAL_VIF_MODE_BT656:
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            ret = DrvVif_PortSetConfig_BT656(nVifPipe, nVifPort, pstPort);
            break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
            ret = DrvVif_PortSetConfig_Parallel(nVifPipe, nVifPort, pstPort);
            break;
        case E_MHAL_VIF_MODE_MIPI:
            ret = DrvVif_PortSetConfig_MIPI(nVifPipe, nVifPort, pstPort);
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "Invaild device interface mode\n");
            break;
    }

    if (ret != 0)
    {
        CamOsMutexUnlock(&gVIFPortLock);
        return -1;
    }

    if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
    {
        HalVifIspscl_YUV2B_SetRunningMode(nVifPipe, eVIF_IspSclFrameMode);
    }
    else
    {
        HalVifIspscl_YUV2B_SetRunningMode(nVifPipe, eVIF_IspSclRealtimeMode);
    }

    CamOsMutexUnlock(&gVIFPortLock);

    return ret;
}

MS_S32 MHal_VIF_PortStatQuery(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_PortStat_t *pstStat)
{
    return DrvVif_PortStatQuery(nVifPipe, nVifPort, pstStat);
}

MS_S32 MHal_VIF_QueueFrameBuffer(MHal_VIF_DEV nVifDev, MHal_VIF_PORT nVifPort, const MHal_VIF_RingBufElm_t *ptFbInfo)
{
    return DrvVif_QueueFrameBuffer(nVifDev, nVifPort, ptFbInfo);
}

MS_S32 MHal_VIF_QueryFrames(MHal_VIF_DEV nVifDev, MHal_VIF_PORT nVifPort, MS_U32 *pNumBuf)
{
    return DrvVif_QueryFrames(nVifDev, nVifPort, pNumBuf);
}

MS_S32 MHal_VIF_DequeueFrameBuffer(MHal_VIF_DEV nVifDev, MHal_VIF_PORT nVifPort, MHal_VIF_RingBufElm_t *ptFbInfo)
{
    return DrvVif_DequeueFrameBuffer(nVifDev, nVifPort, ptFbInfo);
}

MS_S32 MHal_VIF_SetMclk(MHal_VIF_GROUP nVifGroup, MHal_VIF_MclkSource_e nMclk)
{
    return DrvVif_SetMclk_Ext(nVifGroup, nMclk);
}

MS_S32 MHal_VIF_RegisterEventCallback(MHal_VIF_DEV nVifDev, MHal_VIF_EventType_e eEventType, MHal_VIF_EventCallback_fp CallBack, u32 Param, void *pPrivateData)
{
    MS_S32 ret = 0;

    switch (eEventType)
    {
        case E_VIF_EVENT_FRAME_START:
            DrvVif_RegisterFrameStartCb(nVifDev, CallBack, Param, pPrivateData);
            break;
        case E_VIF_EVENT_LINE_COUNT_HIT0:
            DrvVif_RegisterLineCntCb(nVifDev, CallBack, Param, pPrivateData);
            break;
        case E_VIF_EVENT_FRAME_END:
            DrvVif_RegisterFrameEndCb(nVifDev, CallBack, Param, pPrivateData);
            break;
        case E_VIF_EVENT_FIFO_FULL:
            DrvVif_RegisterFifoFullCb(nVifDev, CallBack, Param, pPrivateData);
            break;
        default:
            ret = -1;
            break;
    }

    return ret;
}

MS_S32 MHal_VIF_DevReset(MHal_VIF_DEV nVifDev, MHal_VIF_ResetType_e eResetType)
{
    MS_S32 ret = 0;
    u32 nVifChn;

    if (HalVif_DevID2ChnID(nVifDev, &nVifChn) != 0)
        return -1;

    switch (eResetType)
    {
        case E_VIF_RESET_FIFO:
            DrvVifIsp_SWReset(DrvVifIsp_GetHandle(), nVifChn);
            break;
        case E_VIF_RESET_WDMA:
            DrvVifIsp_WDMAReset(DrvVifIsp_GetHandle(), nVifChn);
            break;
        case E_VIF_RESET_FIFO_WDMA_GROUP:
            DrvVifIsp_AFIFO_WDMAReset(DrvVifIsp_GetHandle(), nVifChn);
            break;
        default:
            ret = -1;
            break;
    }

    return ret;
}

MS_S32 MHal_VIF_GroupReset(MHal_VIF_GROUP nVifGroup, MHal_VIF_GroupResetType_e eResetType)
{
    MS_S32 ret = 0;

    switch (eResetType)
    {
        case E_VIF_GROUP_RESET_AFIFO:
            DrvVifIsp_AFIFOReset(DrvVifIsp_GetHandle(), nVifGroup);
            break;
        default:
            ret = -1;
            break;
    }

    return ret;
}

MS_S32 MHal_VIF_RegisterGetPtsCallback(MHal_VIF_GetPts_fp pCallBack)
{
    extern void *pFuncGetPts;

    pFuncGetPts = pCallBack;

    return 0;
}

MS_S32 MHal_VIF_SetVIFDev2SensorPadMux(MHal_VIF_GROUP nVifGroup, MHal_VIFDev2SnrPadMux_t *pstMuxCfg)
{
    MS_U32 nVifSubDev;

    for (nVifSubDev = 0; nVifSubDev < 4; nVifSubDev++)
    {
        DrvVif_SetDev2SNRPadMap(nVifGroup, nVifGroup * 4 + nVifSubDev, pstMuxCfg->eSnrPad, pstMuxCfg->nPlaneId[nVifSubDev]);
    }

    DrvVif_SetUseDefaultPadMap(0);

    return 0;
}

MS_S32 MHal_VIF_GetVIFDev2SensorPadMux(MHal_VIF_GROUP nVifGroup, MHal_VIFDev2SnrPadMux_t *pstMuxCfg)
{
    MS_U32 nVifSubDev;
    MS_U8 nSnrPad, nPlaneId = 0;

    for (nVifSubDev = 0; nVifSubDev < 4; nVifSubDev++)
    {
        DrvVif_GetDev2SNRPadID(nVifGroup, nVifGroup * 4 + nVifSubDev, &nSnrPad, &nPlaneId);
        pstMuxCfg->eSnrPad = nSnrPad;
        pstMuxCfg->nPlaneId[nVifSubDev] = nPlaneId;
    }

    return 0;
}

MS_S32 MHal_VIF_InputMask(MHal_VIF_DEV nVifDev, MS_BOOL bMask)
{
    MS_S32 ret = 0;
    MHalHDRType_e eHdrType;
    MHal_VIF_WorkMode_e eWorkMode;
    u32 nVifChn = 0;
    u32 nVifGroup = 0;

    if (HalVif_DevID2GroupID(nVifDev, &nVifGroup) != 0)
        return -1;

    if (HalVif_DevID2ChnID(nVifDev, &nVifChn) != 0)
        return -1;

    if (DrvVif_CheckMaskStatus(nVifChn) == bMask)
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] Chn%d Vifmask %d, bMask %d\n", __FUNCTION__, nVifChn, DrvVif_CheckMaskStatus(nVifChn), bMask);
        return ret;
    }

    eHdrType = DrvVif_GetHdrMode(nVifGroup);
    eWorkMode = DrvVif_GetWorkMode(nVifDev);

    VIFLOG(VIF_LOG_LV_INFO, "[%s] VifDev %d, hdr mode %d, work mode %d, bMask %d\n", __FUNCTION__, nVifDev, eHdrType, eWorkMode, bMask);

    if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL
        || (eWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME && eHdrType == E_MHAL_HDR_TYPE_LI))
    {
        u32 nVifDevHdr;
        u32 nVifChnHdr;
        u8 nPlane;

        if (DrvVif_FindNextDevID(nVifDev, &nVifDevHdr, &nPlane) != 0)
        {
            VIFLOG(VIF_LOG_LV_INFO, "[%s]  dose not find next dev\n", __FUNCTION__);
            return -1;
        }

        if (HalVif_DevID2ChnID(nVifDevHdr, &nVifChnHdr) != 0)
            return -1;

        DrvVif_InputMaskFrameSync(nVifChnHdr, bMask, VifInputMaskClientMI);
        DrvVif_InputMaskFrameSync(nVifChn, bMask, VifInputMaskClientMI);

        DrvVif_TriggerMaskChange(nVifChn);
    }
    else
    {
        DrvVif_InputMask(nVifChn, bMask, VifInputMaskClientMI);
    }

    if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL
        || (eWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME && eHdrType == E_MHAL_HDR_TYPE_LI))
    {
        u32 nVifDevHdr;
        u32 nVifChnHdr;
        u8 nPlane;

        if (DrvVif_FindNextDevID(nVifDev, &nVifDevHdr, &nPlane) != 0)
        {
            VIFLOG(VIF_LOG_LV_INFO, "[%s]  dose not find next dev\n", __FUNCTION__);
            return -1;
        }

        if (HalVif_DevID2ChnID(nVifDevHdr, &nVifChnHdr) != 0)
            return -1;

        if (DrvVif_CheckInputMask(nVifChnHdr, bMask) != 0)
        {
            VIFLOG(VIF_LOG_LV_ERR, "[%s] CheckInputMask FAIL ch %d, mask %d\n", __FUNCTION__, nVifChnHdr, bMask);
            return -1;
        }
    }

    if (DrvVif_CheckInputMask(nVifChn, bMask) != 0)
    {
        VIFLOG(VIF_LOG_LV_ERR, "[%s] CheckInputMask FAIL ch %d, mask %d\n", __FUNCTION__, nVifChn, bMask);
        return -1;
    }

    return ret;
}

MS_S32 MHal_VIF_GetInputMask(MHal_VIF_DEV nVifDev, MS_BOOL *bMask)
{
    MS_S32 ret = 0;
    MHalHDRType_e eHdrType;
    MHal_VIF_WorkMode_e eWorkMode;
    u32 nMask;
    u32 nMask_hdr = 1;
    u32 nVifChn = 0;
    u32 nVifGroup = 0;

    if (HalVif_DevID2GroupID(nVifDev, &nVifGroup) != 0)
        return -1;

    if (HalVif_DevID2ChnID(nVifDev, &nVifChn) != 0)
        return -1;

    eHdrType = DrvVif_GetHdrMode(nVifGroup);
    eWorkMode = DrvVif_GetWorkMode(nVifDev);

    nMask = HalVif_GetSensorMask(nVifChn);

    if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL
        || (eWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME && eHdrType == E_MHAL_HDR_TYPE_LI))
    {
        u32 nVifDevHdr;
        u32 nVifChnHdr;
        u8 nPlane;

        if (DrvVif_FindNextDevID(nVifDev, &nVifDevHdr, &nPlane) != 0)
        {
            VIFLOG(VIF_LOG_LV_INFO, "[%s]  dose not find next dev\n", __FUNCTION__);
            return -1;
        }

        if (HalVif_DevID2ChnID(nVifDevHdr, &nVifChnHdr) != 0)
            return -1;

        nMask_hdr = HalVif_GetSensorMask(nVifChnHdr);
    }

    *bMask = nMask & nMask_hdr;

    return ret;
}

MS_U64 MHal_Vif_GetSensorFrmCnt64(MHal_VIF_DEV nVifDev)
{
    u32 nVifChn = 0;

    if (HalVif_DevID2ChnID(nVifDev, &nVifChn) != 0)
        return (MS_U64)-1;

    return DrvVif_GetSensorFrmCnt64(nVifChn);
}
