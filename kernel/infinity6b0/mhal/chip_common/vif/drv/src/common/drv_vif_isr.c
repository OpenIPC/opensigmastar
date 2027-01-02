#include "cam_os_wrapper.h"
#include "../../../hal/infinity6b0/pub/vif_datatype.h"
#include "../../pub/mhal_vif_datatype.h"
#include "../../inc/drv_vif.h"
#include "../../inc/drv_vif_isr.h"
#include "../../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../inc/drv_vif_frame_handler.h"
#include "../../../hal/infinity6b0/pub/hal_vif.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../inc/vif_common.h"

typedef struct
{
    u32 nVifIntCnt[9];
    u32 nFrameInterval[9];
} VifIntStats;

void DrvVif_ResetIntStats(void);
int DrvVif_IntShow(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen);
int DrvVif_IntGet(VIF_CHANNEL_e ch, VifIntInfo_t *pInts);
int DrvVif_ISR(VIF_CHANNEL_e eCH, void *para);

long long unsigned int gtPrevVifIrqTs[2];
long long unsigned int gtCurVifIrqTs[2];
VifIntStats gVifIntStats[2];

void DrvVif_ResetIntStats(void)
{
    memset(gVifIntStats, 0, sizeof(gVifIntStats));
}

int DrvVif_IntShow(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen)
{
    int iVar1;
    char *pcVar3;

    iVar1 = CamOsSnprintf(sBuf, nStrLen, "%s\t\t\t: %d\n", "Interval(ns)", *(u32 *)((int)gVifIntStats + ch * 0x4c + 0x24));
    pcVar3 = sBuf + iVar1 + CamOsSnprintf(sBuf + iVar1, nStrLen - iVar1, "%s\t\t\t: %d\n", "VREF_RISING", gVifIntStats[ch].nVifIntCnt[0]);
    iVar1 = CamOsSnprintf(pcVar3, nStrLen - ((int)pcVar3 - (int)sBuf), "%s\t\t\t: %d\n", "VREF_FALLING", gVifIntStats[ch].nVifIntCnt[1]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, nStrLen - ((int)pcVar3 - (int)sBuf), "%s\t\t\t: %d\n", "LINE_CNT_0", gVifIntStats[ch].nVifIntCnt[5]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, nStrLen - ((int)pcVar3 - (int)sBuf), "%s\t\t\t: %d\n", "LINE_CNT_1", gVifIntStats[ch].nVifIntCnt[6]);
    return (int)(pcVar3 + (iVar1 - (int)sBuf));
}

int DrvVif_IntGet(VIF_CHANNEL_e ch, VifIntInfo_t *pInts)
{
    pInts->u32FrameIntervalNs = *(u32 *)((int)gVifIntStats + ch * 0x4c + 0x24);
    pInts->u32RisingCnt = gVifIntStats[ch].nVifIntCnt[0];
    pInts->u32FallingCnt = gVifIntStats[ch].nVifIntCnt[1];
    pInts->u32LineCntHit0 = gVifIntStats[ch].nVifIntCnt[5];
    pInts->u32LineCntHit1 = gVifIntStats[ch].nVifIntCnt[6];
    return 0;
}

int DrvVif_ISR(VIF_CHANNEL_e eCH, void *para)
{
    u64 uVar1;
    u64 uVar2;
    u8 uVar3;
    u16 uVar4;
    u32 uVar5;
    u32 uVar6;
    VIF_ONOFF_e VVar7;
    MHal_VIF_WorkMode_e MVar8;
    u32 mask;
    u32 nDevID;
    CamOsTimespec_t tRes;

    uVar5 = HalVif_IrqFinalStatus(eCH);
    uVar4 = HalVif_IrqMaskGet(eCH);
    uVar5 = uVar5 & ~(u32)uVar4;
    if (uVar5 != 0)
    {
        if (eCH < VIF_CHANNEL_NUM)
        {
            CamOsGetTimeOfDay(&tRes);
            *(u32 *)(gtCurVifIrqTs + eCH) = tRes.nSec * 1000000000 + tRes.nNanoSec;
            *(u32 *)((int)gtCurVifIrqTs + eCH * 8 + 4) = 0;
        }
        mask = 0;
        if ((uVar5 & 1) != 0)
        {
            if (para != NULL)
            {
                DrvVifFrameStartHandler(eCH,*(VifRingBufShm_t **)para);
            }
            DrvVif_DoVifFrameStartCb(eCH);
            ISRCB_Proc(eCH + 8);
            gVifIntStats[eCH].nVifIntCnt[0] = gVifIntStats[eCH].nVifIntCnt[0] + 1;
            uVar1 = gtCurVifIrqTs[eCH];
            uVar6 = *(u32 *)((int)gtCurVifIrqTs + eCH * 8 + 4);
            uVar2 = gtPrevVifIrqTs[eCH];
            *(int *)(gtPrevVifIrqTs + eCH) = (int)uVar1;
            *(u32 *)((int)gtPrevVifIrqTs + eCH * 8 + 4) = uVar6;
            *(int *)((int)gVifIntStats + eCH * 0x4c + 0x24) = (int)uVar1 - (int)uVar2;
            if ((eCH == VIF_CHANNEL_0) && (uVar3 = DrvVif_CheckMaskChange(), uVar3 != 0))
            {
                VVar7 = DrvVif_GetInputMask(0);
                HalVif_SensorMask(VIF_CHANNEL_0,VVar7);
                VVar7 = DrvVif_GetInputMask(1);
                HalVif_SensorMask(VIF_CHANNEL_1,VVar7);
                DrvVif_ClearMaskChange();
            }
            mask = 1;
        }
        if ((int)(uVar5 << 0x1e) < 0)
        {
            mask = mask | 2;
            gVifIntStats[eCH].nVifIntCnt[1] = gVifIntStats[eCH].nVifIntCnt[1] + 1;
        }
        if ((int)(uVar5 << 0x1c) < 0)
        {
            mask = mask | 8;
            gVifIntStats[eCH].nVifIntCnt[3] = gVifIntStats[eCH].nVifIntCnt[3] + 1;
        }
        if ((int)(uVar5 << 0x1b) < 0)
        {
            mask = mask | 0x10;
            gVifIntStats[eCH].nVifIntCnt[4] = gVifIntStats[eCH].nVifIntCnt[4] + 1;
        }
        if ((int)(uVar5 << 0x1a) < 0)
        {
            if (para != NULL)
            {
                DrvVifFrameLineCountHandler(eCH,*(VifRingBufShm_t **)para);
            }
            HalVif_PhyChn2ChnID(eCH,&tRes.nSec);
            HalVif_ChnID2DevID(tRes.nSec,&nDevID);
            MVar8 = DrvVif_GetWorkMode(nDevID);
            if (MVar8 == E_MHAL_VIF_WORK_MODE_RAW_REALTIME)
            {
                DrvVif_DoVifFrameEndCb(eCH);
            }
            mask = mask | 0x20;
            ISRCB_Proc(eCH + 0xc);
            gVifIntStats[eCH].nVifIntCnt[5] = gVifIntStats[eCH].nVifIntCnt[5] + 1;
        }
        if ((int)(uVar5 << 0x19) < 0)
        {
            mask = mask | 0x40;
            DrvVif_DoVifLineCntCb(eCH);
            gVifIntStats[eCH].nVifIntCnt[6] = gVifIntStats[eCH].nVifIntCnt[6] + 1;
        }
        if ((int)(uVar5 << 0x17) < 0)
        {
            mask = mask | 0x100;
            gVifIntStats[eCH].nVifIntCnt[8] = gVifIntStats[eCH].nVifIntCnt[8] + 1;
        }
        HalVif_IrqClr(eCH,mask);
    }
    return 0;
}

