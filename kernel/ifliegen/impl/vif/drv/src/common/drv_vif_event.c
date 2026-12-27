#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "hal_vif_datatype_pub.h"
#include "hal_vif_datatype.h"
#include "drv_vif_common.h"
#include "drv_vif_datatype.h"
#include "drv_vif_log.h"
#include "drv_vif_subdev.h"
#include "drv_vif_device.h"
#include "drv_wdma_isrcb.h"
#include "drv_vif_event.h"
#include "hal_vif.h"
#include "hal_vif_wdma.h"
#include "hal_vif_interrupt.h"
#include "drv_vif_devtree.h"
#include "drv_vif_utils.h"
#include "drv_vif_link.h"
#include "vif_macros.h"

VifEventHandle_t *gp_vifEventHandle;

s32 DRV_VIF_EventInit(void)
{
    VifEventHandle_t *handle = CamOsMemAlloc(sizeof(VifEventHandle_t));

    if (!handle)
        return -1;
    CamOsMemset(handle, 0, sizeof(VifEventHandle_t));
    gp_vifEventHandle = handle;
    return 0;
}

void DRV_VIF_EventDeInit(void)
{
    CamOsMemRelease(gp_vifEventHandle);
    gp_vifEventHandle = NULL;
}

s32 DRV_VIF_RegisterEventCb(u32 chn_id, VifEventType_e event_type, void *CallBack, void *pPrivateData)
{
    gp_vifEventHandle->event_cbs[chn_id].pEventCb[event_type]   = CallBack;
    gp_vifEventHandle->event_cbs[chn_id].pEventData[event_type] = pPrivateData;
    return 0;
}

s32 DRV_VIF_UnRegisterEventCb(u32 chn_id, VifEventType_e event_type)
{
    gp_vifEventHandle->event_cbs[chn_id].pEventCb[event_type]   = NULL;
    gp_vifEventHandle->event_cbs[chn_id].pEventData[event_type] = NULL;
    return 0;
}

s32 DRV_VIF_RegisterFrameEventCb(VifSubdev_t *wdmaSd, VifFrameEventType_e event_type, void *CallBack, void *pPrivateData)
{
    u32 wdmaId = wdmaSd->subdev_id;

    gp_vifEventHandle->frame_event_cbs[wdmaId].pEventCb[event_type]   = CallBack;
    gp_vifEventHandle->frame_event_cbs[wdmaId].pEventData[event_type] = pPrivateData;
    return 0;
}

s32 DRV_VIF_UnRegisterFrameEventCb(VifSubdev_t *wdmaSd, VifFrameEventType_e event_type)
{
    u32 wdmaId = wdmaSd->subdev_id;

    gp_vifEventHandle->frame_event_cbs[wdmaId].pEventCb[event_type]   = NULL;
    gp_vifEventHandle->frame_event_cbs[wdmaId].pEventData[event_type] = NULL;
    return 0;
}

void DRV_VIF_RunEventCb(VifSubdev_t *chn_sd, VifEventType_e event_type)
{
    u32 chn_id = chn_sd->subdev_id;
    DRV_VIF_EVENT_CALLBACK_FP cb;
    void *data;

    if (chn_id >= 8 || event_type >= E_VIF_EVENT_MAX)
        return;

    cb   = gp_vifEventHandle->event_cbs[chn_id].pEventCb[event_type];
    data = gp_vifEventHandle->event_cbs[chn_id].pEventData[event_type];
    if (chn_sd->refcnt > 1)
        chn_id = DRV_VIF_VirtGetCurRealtimeChn(chn_id);
    else
        chn_id = DRV_VIF_ChnIdTransToFirstVirtChId(chn_id);
    if (cb)
        cb(chn_id, event_type, data);
}

void DRV_VIF_RunFrameEventCb(u32 wdma_id, VifFrameEventType_e event_type)
{
    DRV_VIF_FRAME_EVENT_CALLBACK_FP cb;
    void *data;

    if (wdma_id >= 3 || event_type >= E_VIF_FRAME_EVENT_MAX)
        return;

    cb   = gp_vifEventHandle->frame_event_cbs[wdma_id].pEventCb[event_type];
    data = gp_vifEventHandle->frame_event_cbs[wdma_id].pEventData[event_type];
    if (cb)
        cb(wdma_id, event_type, data);
}

#define VIF_TIME_DIFF(now, last) ((now) > (last) ? (now) - (last) : (u64)-1 - (last) + (now))

void DRV_VIF_StaticIsrInfo(VifSubdevIsrStat_t *stat, VifSubDevInterruptHw_e eType)
{
    u64 ts = DRV_VIF_GetUsTimeStamp();

    if (!stat || eType >= E_VIF_SUBDEV_INTERRUPT_MAX)
        return;

    if (eType == E_VIF_SUBDEV_INTERRUPT_VS)
    {
        if (stat->u64TimeStamp[E_VIF_SUBDEV_INTERRUPT_VS])
            stat->u64FrameIntr = VIF_TIME_DIFF(ts, stat->u64TimeStamp[E_VIF_SUBDEV_INTERRUPT_VS]);
    }
    else if (eType == E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT)
    {
        if (stat->u64TimeStamp[E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT])
            stat->u64FramePeriod = VIF_TIME_DIFF(ts, stat->u64TimeStamp[E_VIF_SUBDEV_INTERRUPT_VS]);
    }
    stat->u64TimeStamp[eType] = ts;
    stat->u64IsrCnt[eType]++;
}

static void _DRV_VIF_WdmaIsrHandle(u32 swWdmaId, u32 phyWdmaId, u32 pDevId)
{
    u8 event;

    HAL_VIF_WdmaGetEvent(phyWdmaId, &event);
    if (event & E_VIF_ISP_WDMA_EVENT_LINEX_END_MEET)
        HAL_VIF_WdmaEventClr(phyWdmaId, E_VIF_ISP_WDMA_EVENT_LINEX_END_MEET);
    if (event & E_VIF_ISP_WDMA_EVENT_OVER_SIZE)
    {
        HAL_VIF_WdmaEventClr(phyWdmaId, E_VIF_ISP_WDMA_EVENT_OVER_SIZE);
        DRV_VIF_RunFrameEventCb(swWdmaId, E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE);
    }
    if (event & E_VIF_ISP_WDMA_EVENT_DOUBLE_VSYNC)
    {
        HAL_VIF_WdmaEventClr(phyWdmaId, E_VIF_ISP_WDMA_EVENT_DOUBLE_VSYNC);
        DRV_VIF_RunFrameEventCb(swWdmaId, E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC);
    }
}

void DRV_VIF_EventIspVifIsr(u32 coreId)
{
    VifSubdev_t *   chnSd     = NULL;
    u32             status    = 0;
    u16             u16IrqClr = 0;
    u16             mask      = 0;
    u32             chnId     = 0;
    VifChnParams_t *chnPa     = NULL;

    for (chnId = 0; chnId < 8; chnId++)
    {
        chnSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chnId);
        if (!chnSd || chnSd->state != E_VIF_SUBDEV_STATE_WORKING)
            continue;

        chnPa  = chnSd->subdev_priv;
        status = HAL_VIF_IspVifIntFinalStatus(chnId);
        mask   = HAL_VIF_IspVifIntMaskGet(chnId);
        status &= ~mask;
        if (!status)
            continue;

        u16IrqClr = 0;
        if (status & 0x1)
        {
            DRV_VIF_RunEventCb(chnSd, E_VIF_EVENT_FRAME_START);
            if (chnPa)
                DRV_VIF_StaticIsrInfo(&chnPa->chn_stat, E_VIF_SUBDEV_INTERRUPT_VS);
            u16IrqClr |= 0x1;
        }
        if (status & 0x2)
        {
            DRV_VIF_RunEventCb(chnSd, E_VIF_EVENT_LINE_COUNT_HIT0);
            if (chnPa)
                DRV_VIF_StaticIsrInfo(&chnPa->chn_stat, E_VIF_SUBDEV_INTERRUPT_LINE_COUNT_HIT0);
            u16IrqClr |= 0x2;
        }
        if (status & 0x4)
        {
            DRV_VIF_RunEventCb(chnSd, E_VIF_EVENT_LINE_COUNT_HIT1);
            if (chnPa)
                DRV_VIF_StaticIsrInfo(&chnPa->chn_stat, E_VIF_SUBDEV_INTERRUPT_LINE_COUNT_HIT1);
            u16IrqClr |= 0x4;
        }
        if (status & 0x8)
        {
            DRV_VIF_RunEventCb(chnSd, E_VIF_EVENT_FRAME_END);
            if (chnPa)
                DRV_VIF_StaticIsrInfo(&chnPa->chn_stat, E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT);
            u16IrqClr |= 0x8;
        }
        HAL_VIF_IspVifIntClr(chnId, u16IrqClr);
    }
}

void DRV_VIF_EventIspDmaIsr(u32 coreId)
{
    u32              phyWdmaId = 0, swWdmaId = 0, afifoId = 0;
    u32              finalStatus = 0;
    VifSubdev_t *    wdmaSd      = NULL;
    VifWdmaParams_t *wdmaSdPa    = NULL;

    for (swWdmaId = 0; swWdmaId < 3; swWdmaId++)
    {
        wdmaSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_WDMA, swWdmaId);
        if (!wdmaSd || wdmaSd->state != E_VIF_SUBDEV_STATE_WORKING)
            continue;

        wdmaSdPa    = wdmaSd->subdev_priv;
        phyWdmaId   = DRV_VIF_SwIdMappingPhyId(swWdmaId, 1, 4, 7);
        finalStatus = HAL_VIF_IspDmaGetIntStatus1(phyWdmaId);
        if (finalStatus & 0x4)
        {
            HAL_VIF_IspDmaMaskClear1(phyWdmaId, 0x4);
            _DRV_VIF_WdmaIsrHandle(swWdmaId, phyWdmaId, coreId);
            DRV_VIF_RunFrameEventCb(swWdmaId, E_VIF_FRAME_EVENT_WDMA_FRAME_START);
            DRV_VIF_StaticIsrInfo(&wdmaSdPa->wdma_stat, E_VIF_SUBDEV_INTERRUPT_VS);
        }
        if (finalStatus & 0x2)
        {
            HAL_VIF_IspDmaMaskClear1(phyWdmaId, 0x2);
            DRV_VIF_RunFrameEventCb(swWdmaId, E_VIF_FRAME_EVENT_WDMA_LINE_CNT);
            DRV_VIF_StaticIsrInfo(&wdmaSdPa->wdma_stat, E_VIF_SUBDEV_INTERRUPT_LINE_COUNT_HIT0);
        }
        if (finalStatus & 0x1)
        {
            HAL_VIF_IspDmaMaskClear1(phyWdmaId, 0x1);
            _DRV_VIF_WdmaIsrHandle(swWdmaId, phyWdmaId, coreId);
            DRV_VIF_RunFrameEventCb(swWdmaId, E_VIF_FRAME_EVENT_WDMA_DONE);
            DRV_VIF_StaticIsrInfo(&wdmaSdPa->wdma_stat, E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT);
        }
    }

    for (afifoId = 0; afifoId < 4; afifoId++)
    {
        if (HAL_VIF_IspDmaGetIntStatus5() & (1 << afifoId))
        {
            HAL_VIF_IspDmaMaskClear5(1 << afifoId);
            HAL_VIF_GetPipeRawFetchMode();
            DRV_VIF_LinkResetByAff(afifoId);
        }
    }

    finalStatus = HAL_VIF_IspDmaGetIntStatus3();
    if (finalStatus & 0x1)
    {
        VifSubdev_t *   staSd   = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_STA_WDMA, 0);
        VifStaParams_t *staSdPa = staSd->subdev_priv;

        DRV_VIF_StaticIsrInfo(&staSdPa->sta_stat, E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT);
        HAL_VIF_IspDmaMaskClear3(0x1);
    }
    if (finalStatus & 0x2)
    {
        VifSubdev_t *   staSd   = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_STA_WDMA, 1);
        VifStaParams_t *staSdPa = staSd->subdev_priv;

        DRV_VIF_StaticIsrInfo(&staSdPa->sta_stat, E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT);
        HAL_VIF_IspDmaMaskClear3(0x2);
    }
    if (finalStatus & 0x4)
    {
        VifSubdev_t *   staSd   = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_STA_WDMA, 2);
        VifStaParams_t *staSdPa = staSd->subdev_priv;

        DRV_VIF_StaticIsrInfo(&staSdPa->sta_stat, E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT);
        HAL_VIF_IspDmaMaskClear3(0x4);
    }
    if (finalStatus & 0x8)
    {
        VifSubdev_t *   staSd   = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_STA_WDMA, 3);
        VifStaParams_t *staSdPa = staSd->subdev_priv;

        DRV_VIF_StaticIsrInfo(&staSdPa->sta_stat, E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT);
        HAL_VIF_IspDmaMaskClear3(0x8);
    }
}

#define VIF_STATE_STR(state)                             \
    ((state) == E_VIF_SUBDEV_STATE_INVAILD   ? "INVAILD" \
     : (state) == E_VIF_SUBDEV_STATE_READY   ? "READY"   \
     : (state) == E_VIF_SUBDEV_STATE_USED    ? "USED"    \
     : (state) == E_VIF_SUBDEV_STATE_WORKING ? "WORKING" \
                                             : "UNKNOWN")

s32 DRV_VIF_ShowIsrStat(u32 ch, void *m)
{
    VifSubdev_t *sd;
    VifChnParams_t *priv;

    if (ch >= 8)
        return 0;
    sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, ch);
    if (!sd || sd->state != E_VIF_SUBDEV_STATE_WORKING)
        return 0;

    priv = sd->subdev_priv;
    CamProcSeqPrintf(m, "== VIF CH-%d ==\n", ch);
    CamProcSeqPrintf(m, "%s\t\t\t: %s \n", "CH State:", VIF_STATE_STR(sd->state));
    if (priv && sd->state == E_VIF_SUBDEV_STATE_WORKING)
    {
        CamProcSeqPrintf(m, "%s\t\t\t: %llu\n", "Interval(us)", priv->chn_stat.u64FrameIntr);
        CamProcSeqPrintf(m, "%s\t\t\t: %llu\n", "FramePeriod(us)", priv->chn_stat.u64FramePeriod);
        CamProcSeqPrintf(m, "%s\t\t\t: %llu @:%llu\n", "VREF_FALLING", priv->chn_stat.u64IsrCnt[E_VIF_SUBDEV_INTERRUPT_VS], priv->chn_stat.u64TimeStamp[E_VIF_SUBDEV_INTERRUPT_VS]);
        CamProcSeqPrintf(m, "%s\t\t\t: %llu @:%llu\n", "LINE_CNT_0", priv->chn_stat.u64IsrCnt[E_VIF_SUBDEV_INTERRUPT_LINE_COUNT_HIT0], priv->chn_stat.u64TimeStamp[E_VIF_SUBDEV_INTERRUPT_LINE_COUNT_HIT0]);
        CamProcSeqPrintf(m, "%s\t\t\t: %llu @:%llu\n", "LINE_CNT_1", priv->chn_stat.u64IsrCnt[E_VIF_SUBDEV_INTERRUPT_LINE_COUNT_HIT1], priv->chn_stat.u64TimeStamp[E_VIF_SUBDEV_INTERRUPT_LINE_COUNT_HIT1]);
        CamProcSeqPrintf(m, "%s\t\t\t: %llu @:%llu\n", "TOTAL_PIX_CNT", priv->chn_stat.u64IsrCnt[E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT], priv->chn_stat.u64TimeStamp[E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT]);
        CamProcSeqPrintf(m, "\n");
    }
    return 0;
}

s32 DRV_VIF_ShowWdmaIsrStat(u32 wdma, void *m)
{
    VifSubdev_t *sd;
    VifWdmaParams_t *priv;

    if (wdma >= 3)
        return 0;
    sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_WDMA, wdma);
    if (!sd || sd->state != E_VIF_SUBDEV_STATE_WORKING)
        return 0;

    priv = sd->subdev_priv;
    CamProcSeqPrintf(m, "== VIF WDMA-%d(%d) p%d aff%d ==\n", wdma, DRV_VIF_SwIdMappingPhyId(wdma, 1, 4, 7), priv->src_pipe_id, priv->src_fifo_id);
    CamProcSeqPrintf(m, "%s\t\t\t: %s \n", "WDMA State:", VIF_STATE_STR(sd->state));
    if (priv && sd->state == E_VIF_SUBDEV_STATE_WORKING)
    {
        CamProcSeqPrintf(m, "%s\t\t\t: %llu @:%llu\n", "FrameStart", priv->wdma_stat.u64IsrCnt[0], priv->wdma_stat.u64TimeStamp[0]);
        CamProcSeqPrintf(m, "%s\t\t\t: %llu @:%llu\n", "LINE_CNT", priv->wdma_stat.u64IsrCnt[1], priv->wdma_stat.u64TimeStamp[1]);
        CamProcSeqPrintf(m, "%s\t\t\t: %llu @:%llu\n", "FrameDone", priv->wdma_stat.u64IsrCnt[3], priv->wdma_stat.u64TimeStamp[3]);
        CamProcSeqPrintf(m, "\n");
    }
    return 0;
}

s32 DRV_VIF_ShowStaIsrStat(u32 sta, void *m)
{
    VifSubdev_t *   staSd = NULL;
    VifStaParams_t *staPa = NULL;

    if (sta >= 4)
        return 0;
    staSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_STA_WDMA, sta);
    if (!staSd)
        return 0;
    staPa = staSd->subdev_priv;
    if (!staPa)
        return 0;

    CamProcSeqPrintf(m, "== VIF STA-%d ==\n", sta);
    CamProcSeqPrintf(m, "%s\t\t\t: %s \n", "STA State:", VIF_STATE_STR(staSd->state));
    CamProcSeqPrintf(m, "%s\t\t\t: %llu @:%llu\n", "FrameDone", staPa->sta_stat.u64IsrCnt[3], staPa->sta_stat.u64TimeStamp[3]);
    CamProcSeqPrintf(m, "\n");
    return 0;
}

s32 DRV_VIF_ShowAffIsrStat(u32 aff, void *m)
{
    VifSubdev_t *sd;
    VifAfifoParams_t *priv;

    if (aff >= 4)
        return 0;
    sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_AFIFO, aff);
    if (!sd)
        return 0;

    priv = sd->subdev_priv;
    CamProcSeqPrintf(m, "== VIF FIFO-%d ==\n", aff);
    CamProcSeqPrintf(m, "%s\t\t\t: %s \n", "Aff State:", VIF_STATE_STR(sd->state));
    if (priv)
    {
        CamProcSeqPrintf(m, "%s\t\t\t: %llu @:%llu\n", "AFF Count:", priv->ffcnt, priv->ffTimeStamp);
        CamProcSeqPrintf(m, "\n");
    }
    return 0;
}

s32 DRV_VIF_GetFrameCnt(u8 vif_group_id, u64 *frame_start_cnt, u64 *frame_end_cnt)
{
    int             ret     = 0;
    u8              u8DevId = 0;
    VifSubdev_t *   chnSd   = NULL;
    VifChnParams_t *chnPa   = NULL;

    u8DevId = vif_group_id * 4;
    if (u8DevId >= 8)
        return ret;
    chnSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, u8DevId);
    if (chnSd && chnSd->state == E_VIF_SUBDEV_STATE_WORKING)
    {
        chnPa            = chnSd->subdev_priv;
        *frame_start_cnt = chnPa->chn_stat.u64IsrCnt[E_VIF_SUBDEV_INTERRUPT_VS];
        *frame_end_cnt   = chnPa->chn_stat.u64IsrCnt[E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT];
    }
    return ret;
}

int DRV_VIF_EventIsr(u32 core_id, VifIrqType_e irq_type)
{
    if (!DRV_VIF_GetModRefCnt())
        return 0;

    switch (irq_type)
    {
        case E_VIF_IRQ_TYPE_VIF_DMA:
            DRV_VIF_EventIspDmaIsr(core_id);
            break;
        default:
            DRV_VIF_EventIspVifIsr(core_id);
            break;
    }
    return 0;
}
