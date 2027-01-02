#include "cam_os_wrapper.h"
#include "../../../hal/infinity6e/pub/vif_datatype.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_vif_datatype.h"
#include "../../inc/drv_vif.h"
#include "../../inc/vif_common.h"
#include "../../inc/drv_vif_isr.h"
#include "../../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../../hal/infinity6e/pub/hal_vif.h"
#include "../../inc/drv_vif_frame_handler.h"

typedef struct
{
    u32 nVifIntCnt[9];
    u32 nFrameInterval[9];
} VifIntStats;

void DrvVif_ResetIntStats(void);
int DrvVif_IntShow(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen);
int DrvVif_IntGet(VIF_CHANNEL_e ch, VifIntInfo_t *pInts);
int DrvVif_ISR(VIF_CHANNEL_e eCH, void *para);

u64 gtPrevVifIrqTs[VIF_CHANNEL_NUM];
u64 gtCurVifIrqTs[VIF_CHANNEL_NUM];
VifIntStats gVifIntStats[VIF_CHANNEL_NUM];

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
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, nStrLen - ((int)pcVar3 - (int)sBuf), "%s\t\t\t: %d\n", "TOTAL_PIX_CNT", gVifIntStats[ch].nVifIntCnt[8]);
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
    MHalHDRType_e MVar7;
    VIF_CHANNEL_e idx;
    MHal_VIF_WorkMode_e MVar8;
    VIF_ONOFF_e VVar9;
    VifRingBufShm_t *pstRingBuf;
    u32 mask;
    u32 uVar10;
    u32 local_24;
    CamOsTimespec_t tRes;

    uVar5 = HalVif_IrqFinalStatus(eCH);
    uVar4 = HalVif_IrqMaskGet(eCH);
    uVar10 = uVar5 & ~(u32)uVar4;
    if (uVar10 == 0)
        return 0;
    if (eCH < VIF_CHANNEL_NUM)
    {
        CamOsGetTimeOfDay(&tRes);
        *(u32 *)(gtCurVifIrqTs + eCH) = tRes.nSec * 1000000000 + tRes.nNanoSec;
        *(u32 *)((int)gtCurVifIrqTs + eCH * 8 + 4) = 0;
    }
    mask = 0;
    if ((uVar10 & 1) != 0)
    {
        if (para != NULL)
            DrvVifFrameStartHandler(eCH,*(VifRingBufShm_t **)para);
        DrvVif_DoVifFrameStartCb(eCH);
        ISRCB_Proc(eCH + 8);
        gVifIntStats[eCH].nVifIntCnt[0] = gVifIntStats[eCH].nVifIntCnt[0] + 1;
        uVar1 = gtCurVifIrqTs[eCH];
        uVar6 = *(u32 *)((int)gtCurVifIrqTs + eCH * 8 + 4);
        uVar2 = gtPrevVifIrqTs[eCH];
        *(int *)(gtPrevVifIrqTs + eCH) = (int)uVar1;
        *(u32 *)((int)gtPrevVifIrqTs + eCH * 8 + 4) = uVar6;
        *(int *)((int)gVifIntStats + eCH * 0x4c + 0x24) = (int)uVar1 - (int)uVar2;
        if ((eCH == VIF_CHANNEL_0) && (uVar3 = DrvVif_CheckFrameStart_MaskChange(), uVar3 != 0))
        {
            VVar9 = DrvVif_GetInputMask(0);
            HalVif_SensorMask(VIF_CHANNEL_0,VVar9);
            VVar9 = DrvVif_GetInputMask(1);
            HalVif_SensorMask(VIF_CHANNEL_1,VVar9);
            DrvVif_ClearFrameStart_MaskChange();
        }
        mask = 1;
    }
    if (uVar10 & 0x2)
    {
        mask = mask | 2;
        gVifIntStats[eCH].nVifIntCnt[1] = gVifIntStats[eCH].nVifIntCnt[1] + 1;
    }
    if (uVar10 & 0x8)
    {
        mask = mask | 8;
        gVifIntStats[eCH].nVifIntCnt[3] = gVifIntStats[eCH].nVifIntCnt[3] + 1;
    }
    if (uVar10 & 0x10)
    {
        mask = mask | 0x10;
        gVifIntStats[eCH].nVifIntCnt[4] = gVifIntStats[eCH].nVifIntCnt[4] + 1;
    }
    if (!(uVar10 & 0x20))
        goto LAB_0004f840;
    HalVif_PhyChn2ChnID(eCH,&tRes.nSec);
    HalVif_ChnID2DevID(tRes.nSec,&local_24);
    MVar7 = DrvVif_GetHdrMode(0);
    if (MVar7 - E_MHAL_HDR_TYPE_VC < 2)
    {
        if (eCH != VIF_CHANNEL_0)
        {
            if (eCH != VIF_CHANNEL_1)
                goto LAB_0004f8ac;
            if (para == NULL)
                goto LAB_0004f7ea;
            pstRingBuf = *(VifRingBufShm_t **)para;
            idx = VIF_CHANNEL_0;
            goto LAB_0004f7e6;
        }
    }
    else
    {
    LAB_0004f8ac:
        if (para != NULL)
        {
            pstRingBuf = *(VifRingBufShm_t **)para;
            idx = eCH;
        LAB_0004f7e6:
            DrvVifFrameLineCountHandler(idx,pstRingBuf);
        }
    }
LAB_0004f7ea:
    MVar8 = DrvVif_GetWorkMode(local_24);
    if (MVar8 == E_MHAL_VIF_WORK_MODE_RAW_REALTIME)
        DrvVif_DoVifFrameEndCb(eCH);
    mask = mask | 0x20;
    ISRCB_Proc(eCH + 0xc);
    gVifIntStats[eCH].nVifIntCnt[5] = gVifIntStats[eCH].nVifIntCnt[5] + 1;
    if ((eCH == VIF_CHANNEL_1) && (uVar3 = DrvVif_CheckLineCntHit_MaskChange(), uVar3 != 0))
    {
        VVar9 = DrvVif_GetInputMask(0);
        HalVif_SensorMask(VIF_CHANNEL_0,VVar9);
        VVar9 = DrvVif_GetInputMask(1);
        HalVif_SensorMask(VIF_CHANNEL_1,VVar9);
        DrvVif_ClearLineCntHit_MaskChange();
    }
LAB_0004f840:
    if (uVar10 & 0x40)
    {
        mask = mask | 0x40;
        DrvVif_DoVifLineCntCb(eCH);
        gVifIntStats[eCH].nVifIntCnt[6] = gVifIntStats[eCH].nVifIntCnt[6] + 1;
    }
    if (uVar10 & 0x100)
    {
        mask = mask | 0x100;
        gVifIntStats[eCH].nVifIntCnt[8] = gVifIntStats[eCH].nVifIntCnt[8] + 1;
    }
    HalVif_IrqClr(eCH,mask);
    return 0;
}

