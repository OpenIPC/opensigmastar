#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../../hal/pub/hal_vif_datatype_pub.h"
#include "../../../hal/chip/iford/hal_vif_datatype.h"
#include "../../inc/drv_vif_common.h"
#include "../../pub/drv_vif_datatype.h"
#include "../../inc/drv_vif_log.h"
#include "../../inc/drv_vif_subdev.h"
#include "../../inc/drv_vif_device.h"
#include "../../pub/drv_wdma_isrcb.h"
#include "../../inc/drv_vif_event.h"
#include "../../../hal/chip/iford/hal_vif_wdma.h"
#include "../../../hal/pub/hal_vif_interrupt.h"
#include "../../inc/drv_vif_devtree.h"
#include "../../inc/drv_vif_utils.h"
#include "../../inc/drv_vif_link.h"

#define VIF_ISRCB_NUM 3

VifEventHandle_t *g_VifEventHandle;

VifEventCBInfo_t g_ispscl_cbs[eISRCB_ID_ISPSCL_MAX * VIF_ISRCB_NUM];

static void DRV_VIF_ISRCB_Proc(u32 core_id, ISPSCL_ISRCB_ID_e eID)
{
    int i;

    for (i = 0; i < VIF_ISRCB_NUM; i++)
    {
        VifEventCBInfo_t *info = &g_VifEventHandle->ispscl_cbs[core_id * eISRCB_ID_ISPSCL_MAX + eID * VIF_ISRCB_NUM + i];

        if (info->fpISRCB)
            info->fpISRCB(info->pData, info->pDevId);
    }
}

s32 DRV_VIF_EventInit(void)
{
    VifEventHandle_t *handle = CamOsMemAlloc(sizeof(VifEventHandle_t));

    if (!handle)
        return -1;
    CamOsMemset(handle, 0, sizeof(VifEventHandle_t));
    handle->ispscl_cbs = g_ispscl_cbs;
    g_VifEventHandle   = handle;
    return 0;
}

void DRV_VIF_EventDeInit(void)
{
    CamOsMemRelease(g_VifEventHandle);
    g_VifEventHandle = NULL;
}

ISPSCL_ISRCB_Handle ISPSCL_ISRCB_RegisterCallback(u32 core_id, ISPSCL_ISRCB_ID_e eID, ISPSCL_ISRCB_fp fpCB, void *pData, void *pDevId)
{
    int i;

    if (!g_VifEventHandle)
        return NULL;
    if (core_id)
        return NULL;

    for (i = 0; i < VIF_ISRCB_NUM; i++)
    {
        if (!g_VifEventHandle->ispscl_cbs[eID * VIF_ISRCB_NUM + i].fpISRCB)
        {
            g_VifEventHandle->ispscl_cbs[eID * VIF_ISRCB_NUM + i].pData   = pData;
            g_VifEventHandle->ispscl_cbs[eID * VIF_ISRCB_NUM + i].fpISRCB = fpCB;
            g_VifEventHandle->ispscl_cbs[eID * VIF_ISRCB_NUM + i].pDevId  = pDevId;
            return &g_VifEventHandle->ispscl_cbs[eID * VIF_ISRCB_NUM + i];
        }
    }
    return NULL;
}

void ISPSCL_ISRCB_UnRegisterCallback(ISPSCL_ISRCB_Handle hHnd)
{
    if (g_VifEventHandle && hHnd)
        CamOsMemset(hHnd, 0, sizeof(VifEventCBInfo_t));
}

s32 DRV_VIF_RegisterEventCb(u32 chn_id, DRV_VIF_EventType_e event_type, void *CallBack, void *pPrivateData)
{
    g_VifEventHandle->event_cbs[chn_id].pEventCb[event_type]   = CallBack;
    g_VifEventHandle->event_cbs[chn_id].pEventData[event_type] = pPrivateData;
    return 0;
}

s32 DRV_VIF_UnRegisterEventCb(u32 chn_id, DRV_VIF_EventType_e event_type)
{
    g_VifEventHandle->event_cbs[chn_id].pEventCb[event_type]   = NULL;
    g_VifEventHandle->event_cbs[chn_id].pEventData[event_type] = NULL;
    return 0;
}

s32 DRV_VIF_RegisterFrameEventCb(VifSubdev_t *wdma_sd, DRV_VIF_FrameEventType_e event_type, void *CallBack, void *pPrivateData)
{
    g_VifEventHandle->frame_event_cbs[wdma_sd->subdev_id].pEventCb[event_type]   = CallBack;
    g_VifEventHandle->frame_event_cbs[wdma_sd->subdev_id].pEventData[event_type] = pPrivateData;
    return 0;
}

s32 DRV_VIF_UnRegisterFrameEventCb(VifSubdev_t *wdma_sd, DRV_VIF_FrameEventType_e event_type)
{
    g_VifEventHandle->frame_event_cbs[wdma_sd->subdev_id].pEventCb[event_type]   = NULL;
    g_VifEventHandle->frame_event_cbs[wdma_sd->subdev_id].pEventData[event_type] = NULL;
    return 0;
}

void DRV_VIF_RunEventCb(u32 chn_id, DRV_VIF_EventType_e event_type)
{
    DRV_VIF_EventCallback_fp cb;
    void *data;

    if (chn_id >= 8 || event_type >= E_VIF_EVENT_MAX)
        return;

    cb   = g_VifEventHandle->event_cbs[chn_id].pEventCb[event_type];
    data = g_VifEventHandle->event_cbs[chn_id].pEventData[event_type];
    if (cb)
        cb(chn_id, event_type, data);
}

void DRV_VIF_RunFrameEventCb(u32 wdma_id, DRV_VIF_FrameEventType_e event_type)
{
    DRV_VIF_FrameEventCallback_fp cb;
    void *data;

    if (wdma_id >= 3 || event_type >= E_VIF_FRAME_EVENT_MAX)
        return;

    cb   = g_VifEventHandle->frame_event_cbs[wdma_id].pEventCb[event_type];
    data = g_VifEventHandle->frame_event_cbs[wdma_id].pEventData[event_type];
    if (cb)
        cb(wdma_id, event_type, data);
}

static inline void DRV_VIF_WdmaIsrHandle(u32 sw_wdma_id, u32 phy_wdma_id, u32 pDevId)
{
    u8 event;

    HAL_VIF_WdmaGetEvent(phy_wdma_id, &event);
    if (event & E_VIF_ISP_WDMA_EVENT_LINEX_END_MEET)
        HAL_VIF_WdmaEventClr(phy_wdma_id, E_VIF_ISP_WDMA_EVENT_LINEX_END_MEET);
    if (event & E_VIF_ISP_WDMA_EVENT_OVER_SIZE)
    {
        HAL_VIF_WdmaEventClr(phy_wdma_id, E_VIF_ISP_WDMA_EVENT_OVER_SIZE);
        DRV_VIF_RunFrameEventCb(sw_wdma_id, E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE);
    }
    if (event & E_VIF_ISP_WDMA_EVENT_DOUBLE_VSYNC)
    {
        HAL_VIF_WdmaEventClr(phy_wdma_id, E_VIF_ISP_WDMA_EVENT_DOUBLE_VSYNC);
        DRV_VIF_RunFrameEventCb(sw_wdma_id, E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC);
    }
}

void DRV_VIF_StaticIsrInfo(subdev_isr_stat_t *stat, VifSubDevInterruptHw_e eType)
{
    u64 ts = DRV_VIF_GetUsTimeStamp();

    if (!stat || eType >= E_VIF_SUBDEV_INTERRUPT_MAX)
        return;

    if (eType == E_VIF_SUBDEV_INTERRUPT_VS && stat->u64TimeStamp[E_VIF_SUBDEV_INTERRUPT_VS])
    {
        u64 last = stat->u64TimeStamp[E_VIF_SUBDEV_INTERRUPT_VS];

        stat->u64FrameIntr = ts > last ? ts - last : ts + ~last;
    }
    else if (eType == E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT && stat->u64TimeStamp[E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT])
    {
        u64 start = stat->u64TimeStamp[E_VIF_SUBDEV_INTERRUPT_VS];

        stat->u64FramePeriod = ts > start ? ts - start : ts + ~start;
    }
    stat->u64TimeStamp[eType] = ts;
    stat->u64IsrCnt[eType]++;
}

void DRV_VIF_EventIspVifIsr(u32 core_id)
{
    u32 chn;

    for (chn = 0; chn < 8; chn++)
    {
        VifSubdev_t *sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chn);
        chn_params *priv;
        u32 status, clr = 0;

        if (!sd || sd->state != E_VIF_SUBDEV_STATE_WORKING)
            continue;

        priv   = sd->subdev_priv;
        status = HAL_VIF_IspVifIntFinalStatus(chn);
        status &= ~HAL_VIF_IspVifIntMaskGet(chn);
        if (!status)
            continue;

        if (status & 1)
        {
            DRV_VIF_RunEventCb(chn, E_VIF_EVENT_FRAME_START);
            DRV_VIF_ISRCB_Proc(core_id, eISRCB_ID_ISPSCL_VIF0_FRAME_START + chn);
            if (priv)
                DRV_VIF_StaticIsrInfo(&priv->chn_stat, E_VIF_SUBDEV_INTERRUPT_VS);
            clr |= 1;
        }
        if (status & 2)
        {
            DRV_VIF_RunEventCb(chn, E_VIF_EVENT_LINE_COUNT_HIT0);
            if (priv)
                DRV_VIF_StaticIsrInfo(&priv->chn_stat, E_VIF_SUBDEV_INTERRUPT_LINE_COUNT_HIT0);
            clr |= 2;
        }
        if (status & 4)
        {
            DRV_VIF_RunEventCb(chn, E_VIF_EVENT_LINE_COUNT_HIT1);
            if (priv)
                DRV_VIF_StaticIsrInfo(&priv->chn_stat, E_VIF_SUBDEV_INTERRUPT_LINE_COUNT_HIT1);
            clr |= 4;
        }
        if (status & 8)
        {
            DRV_VIF_RunEventCb(chn, E_VIF_EVENT_FRAME_END);
            DRV_VIF_ISRCB_Proc(core_id, eISRCB_ID_ISPSCL_VIF0_FRAME_END + chn);
            if (priv)
                DRV_VIF_StaticIsrInfo(&priv->chn_stat, E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT);
            clr |= 8;
        }
        HAL_VIF_IspVifIntClr(chn, clr);
    }
}

void DRV_VIF_EventIspDmaIsr(u32 core_id)
{
    IspDmaIntResult_t result;
    u32 i;

    CamOsMemset(&result, 0, sizeof(result));
    HAL_VIF_IspDmaIsr(&result);

    for (i = 0; i < 3; i++)
    {
        VifSubdev_t *sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_WDMA, i);
        wdma_params *priv;
        u32 phy_id;

        if (!sd || sd->state != E_VIF_SUBDEV_STATE_WORKING)
            continue;

        priv   = sd->subdev_priv;
        phy_id = DRV_VIF_SwIdMappingPhyId(i, 2, 4, 0x13);
        if (result.IspDmaIntResultWQ6 & (1 << i))
        {
            DRV_VIF_WdmaIsrHandle(i, phy_id, core_id);
            DRV_VIF_RunFrameEventCb(i, E_VIF_FRAME_EVENT_WDMA_FRAME_START);
            if (priv)
                DRV_VIF_StaticIsrInfo(&priv->wdma_stat, E_VIF_SUBDEV_INTERRUPT_VS);
            DRV_VIF_ISRCB_Proc(core_id, eISRCB_ID_ISPSCL_WDMA0_FRAME_START + phy_id);
        }
        if (result.IspDmaIntResultWQ2 & (1 << i))
        {
            DRV_VIF_RunFrameEventCb(i, E_VIF_FRAME_EVENT_WDMA_LINE_CNT);
            if (priv)
                DRV_VIF_StaticIsrInfo(&priv->wdma_stat, E_VIF_SUBDEV_INTERRUPT_LINE_COUNT_HIT0);
            DRV_VIF_ISRCB_Proc(core_id, eISRCB_ID_ISPSCL_WDMA0_HIT_LINE_CNT + phy_id);
        }
        if (result.IspDmaIntResultWQ & (1 << i))
        {
            DRV_VIF_WdmaIsrHandle(i, phy_id, core_id);
            DRV_VIF_RunFrameEventCb(i, E_VIF_FRAME_EVENT_WDMA_DONE);
            if (priv)
                DRV_VIF_StaticIsrInfo(&priv->wdma_stat, E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT);
            DRV_VIF_ISRCB_Proc(core_id, eISRCB_ID_ISPSCL_WDMA0_DONE + phy_id);
        }
    }

    for (i = 0; i < 4; i++)
    {
        VifSubdev_t *sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_AFIFO, i);

        if (result.IspDmaIntResultWQ5 & (1 << i))
        {
            if (sd)
            {
                afifo_params *priv = sd->subdev_priv;

                if (priv)
                {
                    priv->ffcnt++;
                    priv->ffTimeStamp = DRV_VIF_GetUsTimeStamp();
                }
            }
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("[VIF] AFIFO %d FIFOFULL", i);
            DRV_VIF_LinkResetByAff(i);
        }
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
    chn_params *priv;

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
    wdma_params *priv;

    if (wdma >= 3)
        return 0;
    sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_WDMA, wdma);
    if (!sd || sd->state != E_VIF_SUBDEV_STATE_WORKING)
        return 0;

    priv = sd->subdev_priv;
    CamProcSeqPrintf(m, "== VIF WDMA-%d(%d) p%d aff%d ==\n", wdma, DRV_VIF_SwIdMappingPhyId(wdma, 2, 4, 0x13), priv->src_pipe_id, priv->src_fifo_id);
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

s32 DRV_VIF_ShowAffIsrStat(u32 aff, void *m)
{
    VifSubdev_t *sd;
    afifo_params *priv;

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

int DRV_VIF_EventIsr(u32 core_id, enum vif_irq_type irq_type)
{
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
