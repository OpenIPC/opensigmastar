#include "cam_os_wrapper.h"
#include "../../../hal/mercury6/pub/vif_datatype.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_vif_datatype.h"
#include "../../inc/drv_vif.h"
#include "../../inc/vif_common.h"
#include "../../inc/drv_vif_isr.h"
#include "../../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../../hal/mercury6/pub/hal_vif.h"
#include "../../inc/drv_vif_frame_handler.h"

u64 gtPrevVifIrqTs[VIF_CHANNEL_NUM];
u64 gtCurVifIrqTs[VIF_CHANNEL_NUM];
static int DrvVif_IrqUpdateTimeStamp(VIF_CHANNEL_e ch)
{
    CamOsTimespec_t tRes;

    if (ch >= VIF_CHANNEL_NUM)
        return -1;

    CamOsGetTimeOfDay(&tRes);
    gtCurVifIrqTs[ch] = tRes.nSec * 1000000000 + tRes.nNanoSec;
    return 0;
}

typedef struct
{
    u32 nVifIntCnt[9];
    u32 nFrameInterval;
} VifIntStats;
VifIntStats gVifIntStats[VIF_CHANNEL_NUM];

void DrvVif_ResetIntStats(void)
{
    memset(gVifIntStats, 0, sizeof(gVifIntStats));
}

static void _UpdataFrameInterval(VIF_CHANNEL_e eCH)
{
    gVifIntStats[eCH].nFrameInterval = gtCurVifIrqTs[eCH] - gtPrevVifIrqTs[eCH];
    gtPrevVifIrqTs[eCH] = gtCurVifIrqTs[eCH];
}

static inline u32 _GetFrameInterval(VIF_CHANNEL_e eCH)
{
    return gVifIntStats[eCH].nFrameInterval;
}

int DrvVif_IntShow(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen)
{
    char *str = sBuf;

    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t\t\t: %d\n", "Interval(ns)", _GetFrameInterval(ch));
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t\t\t: %d\n", "VREF_FALLING", gVifIntStats[ch].nVifIntCnt[0]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t\t\t: %d\n", "LINE_CNT_0", gVifIntStats[ch].nVifIntCnt[1]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t\t\t: %d\n", "LINE_CNT_1", gVifIntStats[ch].nVifIntCnt[2]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t\t\t: %d\n", "TOTAL_PIX_CNT", gVifIntStats[ch].nVifIntCnt[3]);
    return str - sBuf;
}

int DrvVif_IntGet(VIF_CHANNEL_e ch, VifIntInfo_t *pInts)
{
    pInts->u32FrameIntervalNs = _GetFrameInterval(ch);
    pInts->u32RisingCnt = gVifIntStats[ch].nVifIntCnt[0];
    pInts->u32LineCntHit0 = gVifIntStats[ch].nVifIntCnt[1];
    pInts->u32LineCntHit1 = gVifIntStats[ch].nVifIntCnt[2];
    return 0;
}

int DrvVif_ISR(VIF_CHANNEL_e eCH, void *para)
{
    struct vif_isr_para *data = (struct vif_isr_para *)para;
    unsigned int status;
    u16 irq_clr;
    u16 mask;

    status = HalVif_IrqFinalStatus(eCH);
    mask = HalVif_IrqMaskGet(eCH);
    status &= ~mask;
    if (!status)
        return 0;

    DrvVif_IrqUpdateTimeStamp(eCH);
    irq_clr = 0;

    if (status & 0x1)
    {
        if (data)
            DrvVifFrameStartHandler(eCH, data->ringbuf);
        irq_clr |= 0x1;
        DrvVif_DoVifFrameStartCb(eCH);
        ISRCB_Proc(eISRCB_ID_ISP_VIF0_FRAME_START + eCH);
        gVifIntStats[eCH].nVifIntCnt[0]++;
        _UpdataFrameInterval(eCH);
    }
    if (status & 0x2)
    {
        irq_clr |= 0x2;
        gVifIntStats[eCH].nVifIntCnt[1]++;
    }
    if (status & 0x8)
    {
        irq_clr |= 0x8;
        gVifIntStats[eCH].nVifIntCnt[3]++;
    }
    if (status & 0x10)
    {
        irq_clr |= 0x10;
        gVifIntStats[eCH].nVifIntCnt[4]++;
    }
    if (status & 0x20)
    {
        if (data)
            DrvVifFrameLineCountHandler(eCH, data->ringbuf);
        {
            u32 nDevID;
            u32 nChnID;

            HalVif_PhyChn2ChnID(eCH, &nChnID);
            HalVif_ChnID2DevID(nChnID, &nDevID);
            if (DrvVif_GetWorkMode(nDevID) == E_MHAL_VIF_WORK_MODE_REALTIME)
                DrvVif_DoVifFrameEndCb(eCH);
        }
        irq_clr |= 0x20;
        ISRCB_Proc(eISRCB_ID_ISP_VIF0_FRAME_END + eCH);
        gVifIntStats[eCH].nVifIntCnt[5]++;
        if (DrvVif_CheckMaskChange(eCH))
        {
            HalVif_SensorMask(eCH, DrvVif_GetInputMask(eCH));
            HalVif_SensorMask(eCH + 1, DrvVif_GetInputMask(eCH + 1));
            DrvVif_ClearMaskChange(eCH);
        }
    }
    if (status & 0x40)
    {
        irq_clr |= 0x40;
        DrvVif_DoVifLineCntCb(eCH);
        gVifIntStats[eCH].nVifIntCnt[6]++;
    }
    if (status & 0x100)
    {
        irq_clr |= 0x100;
        gVifIntStats[eCH].nVifIntCnt[8]++;
    }
    HalVif_IrqClr(eCH, irq_clr);
    return 0;
}

int DrvVif_ITU_TDM_ISR(VIF_CHANNEL_e eCH, void *para)
{
    struct vif_isr_para *data = (struct vif_isr_para *)para;
    unsigned int status;
    MHalHDRType_e eHdrType;
    u16 irq_clr;
    u16 mask;
    u32 nPipe;
    u32 ch;
    u32 nVifDev, nVifGroup;

    for (ch = 0; ch < VIF_CHANNEL_NUM; ch++)
    {
        if (DrvVif_GetPhyChnStatus(ch) != 1)
            continue;

        status = HalVif_ITU_TDM_IrqFinalStatus(ch);
        mask = HalVif_ITU_TDM_IrqMaskGet(ch);
        status &= ~mask;
        if (!status)
            continue;

        DrvVif_IrqUpdateTimeStamp(ch);
        irq_clr = 0;

        if (status & 0x1)
        {
            DrvVif_GetPipeByPhyChn(ch, &nPipe);
            if (!DrvVif_GetISR_MIPI_HDR(ch))
            {
                if (nPipe != 0xff && data)
                {
                    if (DrvVif_GetPipe2PortStatus(nPipe, 0))
                        DrvVifFrameStartHandler(nPipe, data->ringbuf);
                    if (DrvVif_GetPipe2PortStatus(nPipe, 1))
                        DrvVifFrameStartHandler(nPipe + 8, data->ringbuf);
                }
                if (!DrvVif_GetSkipStartFrame(ch))
                {
                    DrvVif_DoVifFrameStartCb(ch);
                    ISRCB_Proc(eISRCB_ID_ISP_VIF0_FRAME_START + ch);
                }
                else
                {
                    DrvVif_SetSkipStartFrame(ch, 0);
                }
            }
            else if ((ch % 4) == 1)
            {
                DrvVif_GetPipeByPhyChn(ch - 1, &nPipe);
                if (nPipe != 0xff && data)
                {
                    if (DrvVif_GetPipe2PortStatus(nPipe, 0))
                        DrvVifFrameStartHandler(nPipe, data->ringbuf);
                    if (DrvVif_GetPipe2PortStatus(nPipe, 1))
                        DrvVifFrameStartHandler(nPipe + 8, data->ringbuf);
                }
                DrvVif_DoVifFrameStartCb(ch - 1);
                ISRCB_Proc(eISRCB_ID_ISP_VIF0_FRAME_START + ch - 1);
            }
            irq_clr |= 0x1;
            _UpdataFrameInterval(ch);
            gVifIntStats[ch].nVifIntCnt[0]++;
        }
        if (status & 0x2)
        {
            DrvVif_GetPipeByPhyChn(ch, &nPipe);
            if (DrvVif_CheckMaskChange(ch))
            {
                if (HalVif_ChnID2DevID(ch, &nVifDev) || HalVif_DevID2GroupID(nVifDev, &nVifGroup))
                    return -1;
                eHdrType = DrvVif_GetHdrMode(nVifGroup);
                if ((ch % 4) == 0 && eHdrType != E_MHAL_HDR_TYPE_OFF)
                {
                    HalVif_SensorMask(ch, DrvVif_GetInputMask(ch));
                    HalVif_SensorMask(ch + 1, DrvVif_GetInputMask(ch + 1));
                }
                DrvVif_ClearMaskChange(ch);
            }
            if (nPipe != 0xff && data)
            {
                if (DrvVif_GetPipe2PortStatus(nPipe, 0))
                    DrvVifFrameLineCountHandler(nPipe, data->ringbuf);
                if (DrvVif_GetPipe2PortStatus(nPipe, 1))
                    DrvVifFrameLineCountHandler(nPipe + 8, data->ringbuf);
            }
            irq_clr |= 0x2;
            ISRCB_Proc(eISRCB_ID_ISP_VIF0_FRAME_END + ch);
            gVifIntStats[ch].nVifIntCnt[1]++;
        }
        if (status & 0x4)
        {
            irq_clr |= 0x4;
            DrvVif_DoVifLineCntCb(ch);
            gVifIntStats[ch].nVifIntCnt[2]++;
        }
        if (status & 0x8)
        {
            irq_clr |= 0x8;
            gVifIntStats[ch].nVifIntCnt[3]++;
        }
        HalVif_ITU_TDM_IrqClr(ch, irq_clr);
    }
    return 0;
}
