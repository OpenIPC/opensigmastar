#include "cam_os_wrapper.h"
#include "../../../hal/infinity6c/pub/vif_datatype.h"
#include "../../../../ispscl/ispscl_isrcb/drv/pub/drv_ispscl_isrcb.h"
#include "../../inc/drv_vif.h"
#include "../../inc/vif_common.h"
#include "../../../hal/infinity6c/pub/hal_vif.h"
#include "../../inc/drv_vif_frame_handler.h"

typedef struct
{
    u32 nVifIntCnt[5];
    u32 nFrameInterval;
} VifIntStats_t;

static inline int _DrvVifIrqUpdateTimeStamp(VifChannel_e ch);
void DrvVifResetIntStats(void);
static inline void _UpdataFrameInterval(VifChannel_e eCH);
static inline u32 _GetFrameInterval(VifChannel_e eCH);
int DrvVifIntShow(VifChannel_e ch, char *sBuf, unsigned int nStrLen);
int DrvVifIntGet(VifChannel_e ch, VifIntInfo_t *pInts);
int DrvVifItuTdmIsr(VifChannel_e eCH, void *para);

u64 g_au64PrevVifIrqTs[12];

u64 g_au64CurVifIrqTs[12];

static inline int _DrvVifIrqUpdateTimeStamp(VifChannel_e ch)
{
    CamOsTimespec_t tRes;

    if (ch >= E_VIF_CHANNEL_NUM)
    {
        return -1;
    }

    CamOsGetTimeOfDay(&tRes);
    g_au64CurVifIrqTs[ch] = tRes.nSec * 1000000000 + tRes.nNanoSec;

    return 0;
}

VifIntStats_t g_astVifIntStats[12];

void DrvVifResetIntStats(void)
{
    memset(g_astVifIntStats, 0, sizeof(g_astVifIntStats));
}

static inline void _UpdataFrameInterval(VifChannel_e eCH)
{
    g_astVifIntStats[eCH].nFrameInterval = g_au64CurVifIrqTs[eCH] - g_au64PrevVifIrqTs[eCH];
    g_au64PrevVifIrqTs[eCH]              = g_au64CurVifIrqTs[eCH];
}

static inline u32 _GetFrameInterval(VifChannel_e eCH)
{
    return g_astVifIntStats[eCH].nFrameInterval;
}

int DrvVifIntShow(VifChannel_e ch, char *sBuf, unsigned int nStrLen)
{
    char *str = sBuf;

    if (ch < E_VIF_CHANNEL_NUM)
    {
        str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t\t\t: %d\n", "Interval(ns)", _GetFrameInterval(ch));
        str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t\t\t: %d\n", "VREF_FALLING",
                             g_astVifIntStats[ch].nVifIntCnt[0]);
        str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t\t\t: %d\n", "LINE_CNT_0",
                             g_astVifIntStats[ch].nVifIntCnt[1]);
        str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t\t\t: %d\n", "LINE_CNT_1",
                             g_astVifIntStats[ch].nVifIntCnt[2]);
        str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t\t\t: %d\n", "TOTAL_PIX_CNT",
                             g_astVifIntStats[ch].nVifIntCnt[3]);
    }

    return str - sBuf;
}

int DrvVifIntGet(VifChannel_e ch, VifIntInfo_t *pInts)
{
    if (ch < E_VIF_CHANNEL_NUM)
    {
        pInts->u32FrameIntervalNs = _GetFrameInterval(ch);
        pInts->u32RisingCnt       = g_astVifIntStats[ch].nVifIntCnt[0];
        pInts->u32LineCntHit0     = g_astVifIntStats[ch].nVifIntCnt[1];
        pInts->u32LineCntHit1     = g_astVifIntStats[ch].nVifIntCnt[2];
    }

    return 0;
}
EXPORT_SYMBOL(DrvVifIntGet);

int DrvVifItuTdmIsr(VifChannel_e eCH, void *para)
{
    u32 status;
    u16 u16IrqClr;
    u16 mask;
    u32 ch;
    u32 u32CoreId = 0;
    u32 u32IsrCbCh;
    u32 nPipe;

    for (ch = 0; ch < E_VIF_CHANNEL_NUM; ch++)
    {
        if (DrvVifGetPhyChnStatus(ch) != 1)
        {
            continue;
        }

        status = HalVifItuTdmIrqFinalStatus(ch);
        mask   = HalVifItuTdmIrqMaskGet(ch);
        status &= ~mask;
        if (!status)
        {
            continue;
        }

        _DrvVifIrqUpdateTimeStamp(ch);
        u16IrqClr  = 0;
        u32IsrCbCh = ch;

        if (status & 0x1)
        {
            if (!DrvVifGetIsrMipiHdr(ch))
            {
                if (DrvVifGetPipeByPhyChn(ch, &nPipe) == 0)
                {
                    DrvVifFrameStartHandler(nPipe);
                }
                if (!DrvVifGetSkipStartFrame(ch))
                {
                    DrvVifRunEventCb(ch, E_VIF_EVENT_FRAME_START_INT_CB);
                    ISPSCL_ISRCB_Proc(u32CoreId, eISRCB_ID_ISPSCL_VIF0_FRAME_START + u32IsrCbCh);
                }
                else
                {
                    DrvVifSetSkipStartFrame(ch, 0);
                }
            }
            else if ((ch % 4) == 1)
            {
                if (DrvVifGetPipeByPhyChn(ch - 1, &nPipe) == 0)
                {
                    DrvVifFrameStartHandler(nPipe);
                }
                DrvVifRunEventCb(ch - 1, E_VIF_EVENT_FRAME_START_INT_CB);
                ISPSCL_ISRCB_Proc(u32CoreId, eISRCB_ID_ISPSCL_VIF0_FRAME_START + u32IsrCbCh - 1);
            }
            u16IrqClr |= 0x1;
            _UpdataFrameInterval(ch);
            g_astVifIntStats[ch].nVifIntCnt[0]++;
        }
        if (status & 0x2)
        {
            if ((ch % 4) == 0 && DrvVifCheckMaskChange(ch))
            {
                HalVifSensorMask(ch, DrvVifGetInputMask(ch));
                HalVifSensorMask(ch + 1, DrvVifGetInputMask(ch + 1));
                DrvVifClearMaskChange(ch);
            }
            u16IrqClr |= 0x2;
            ISPSCL_ISRCB_Proc(u32CoreId, eISRCB_ID_ISPSCL_VIF0_FRAME_END + u32IsrCbCh);
            g_astVifIntStats[ch].nVifIntCnt[1]++;
        }
        if (status & 0x4)
        {
            u16IrqClr |= 0x4;
            DrvVifRunEventCb(ch, E_VIF_EVENT_LINE_CNT1_INT_CB);
            g_astVifIntStats[ch].nVifIntCnt[2]++;
        }
        if (status & 0x8)
        {
            u16IrqClr |= 0x8;
            g_astVifIntStats[ch].nVifIntCnt[3]++;
        }
        HalVifItuTdmIrqClr(ch, u16IrqClr);
    }

    return 0;
}
