#include "cam_os_wrapper.h"
#include "../../pub/mhal_vif_datatype.h"
#include "../../../hal/infinity6e/pub/vif_datatype.h"
#include "../../inc/drv_vif.h"
#include "../../inc/drv_vif_frame_handler.h"
#include "../../../common/drv_ms_isp_general_vif.h"
#include "../../inc/vif_common.h"
#include "../../inc/vif_log.h"
#include "../../../hal/infinity6e/pub/hal_vif.h"
#include "../../pub/drv_isp_vif.h"

static u8 FillFieldID(s16 read_idx, u16 idx, VifRingBufShm_t *ptr);
s32 DrvVifFrameHandlerInit(void);
s32 DrvVifFrameStartHandler(u32 idx, VifRingBufShm_t *pstRingBuf);
s32 DrvVifFramdDoneHandler(u32 idx, VifRingBufShm_t *pstRingBuf);
s32 DrvVifFrameLineCountHandler(u32 idx, VifRingBufShm_t *pstRingBuf);
void DrvVifWdmaDoneCb(void *data);

extern volatile VifRingBufShm_t *SHM_Ring;

Dma_idxInfo dma_info[6];
u8 uUpdateAddr[6];

u8 uDropFrameCnt[6];

void *pFuncGetPts = NULL;

static u8 FillFieldID(s16 read_idx, u16 idx, VifRingBufShm_t *ptr)
{
    static u8 pre_id[6];

    ptr[idx].data[read_idx].eFieldType = HalVif_Bt656Field(idx / 3);
    if (pre_id[idx] == ptr[idx].data[read_idx].eFieldType)
    {
        ptr[idx].eFieldIdErr++;
    }
    pre_id[idx] = ptr[idx].data[read_idx].eFieldType;
    return 0;
}

s32 DrvVifFrameHandlerInit(void)
{
    u8 *puVar1;
    Dma_idxInfo *pDVar2;
    int iVar3;

    iVar3 = 0;
    puVar1 = uUpdateAddr;
    pDVar2 = dma_info;
    do
    {
        iVar3 = iVar3 + 1;
        pDVar2->bitMask = 0;
        pDVar2->bitMaskShift = 0;
        *puVar1 = 0;
        puVar1 = puVar1 + 1;
        pDVar2 = pDVar2 + 1;
    } while (iVar3 != 6);
    return 0;
}

s32 DrvVifFrameStartHandler(u32 idx, VifRingBufShm_t *pstRingBuf)
{
    u32 uVar1;

    uVar1 = idx & 0xff;
    if (pstRingBuf[uVar1].nFPS_bitMap != dma_info[uVar1].bitMask)
    {
        dma_info[uVar1].bitMask = pstRingBuf[uVar1].nFPS_bitMap;
        dma_info[uVar1].bitMaskShift = 0;
    }
    VIF_PIPE_LOG(uVar1, VIF_LOG_LV_ERR, KERN_DEBUG "FS[%d]\n", idx);
    return 0;
}

s32 DrvVifFramdDoneHandler(u32 idx, VifRingBufShm_t *pstRingBuf)
{
    void (*pfnGetPts)(u64 *) = pFuncGetPts;
    u8 nReadIdx = pstRingBuf[idx].nReadIdx;
    u8 nWriteIdx = pstRingBuf[idx].nWriteIdx;
    u64 nPts;

    VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "FD[%d]\n", idx);
    pstRingBuf[idx].nFrameDoneCnt++;
    DrvVif_SetMetaDataCnt(idx, pstRingBuf[idx].nSensorCnt);
    if (nReadIdx == nWriteIdx || uUpdateAddr[idx] != 1)
        return 0;

    if (pfnGetPts)
    {
        nPts = 0;
        pfnGetPts(&nPts);
        pstRingBuf[idx].data[nReadIdx].nPTS = nPts;
    }
    else
    {
        pstRingBuf[idx].data[nReadIdx].nPTS = 0;
    }
    pstRingBuf[idx].data[nReadIdx].nStatus = 2;
    pstRingBuf[idx].data[nReadIdx].nFrameID = pstRingBuf[idx].nSensorCnt;
    pstRingBuf[idx].nReadIdx = (nReadIdx == 7) ? 0 : pstRingBuf[idx].nReadIdx + 1;
    if (uDropFrameCnt[idx])
    {
        pstRingBuf[idx].data[nReadIdx].u8DropFlag = 1;
        uDropFrameCnt[idx]--;
    }
    else
    {
        pstRingBuf[idx].data[nReadIdx].u8DropFlag = 0;
    }
    VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "FD[%d] ridx %d, u32ReadyBase %x drop %d\n", idx, nReadIdx, pstRingBuf[idx].data[nReadIdx].nPhyBufAddrY_L, pstRingBuf[idx].data[nReadIdx].u8DropFlag);
    uUpdateAddr[idx] = 0;
    return 0;
}

s32 DrvVifFrameLineCountHandler(u32 idx, VifRingBufShm_t *pstRingBuf)
{
    u8 bVar1;
    ISP_DRV_HANDLE pvVar3;
    u8 uVar4;
    u32 uVar5;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;

    uVar8 = idx & 0xffff;
    uVar7 = (u32)pstRingBuf[idx].nReadIdx;
    bVar1 = pstRingBuf[idx].nWriteIdx;
    pstRingBuf[idx].nFrameStartCnt = pstRingBuf[idx].nFrameStartCnt + 1;
    FillFieldID(uVar7, idx, pstRingBuf);
    if (uVar7 == bVar1)
        return 0;
    uVar5 = (u32)(u8)(dma_info[idx & 0xff].bitMaskShift + 1);
    if (uVar5 == 0x20)
        uVar5 = 0;
    if ((int)((dma_info[idx & 0xff].bitMask >> uVar5) << 0x1f) < 0)
    {
        uVar4 = pstRingBuf[idx].data[uVar7].nStatus;
        if (uVar4 == 0)
        {
            pstRingBuf[idx].data[uVar7].nStatus = 1;
            *(u32 *)&pstRingBuf[idx].nSensorCnt = 1;
            *(u32 *)((int)&pstRingBuf[idx].nSensorCnt + 4) = 0;
            pvVar3 = DrvVifIsp_GetHandle();
            DrvVifIsp_WDMAMiuSel(pvVar3,idx,(u16)(pstRingBuf[idx].data[uVar7].nPhyBufAddrY_L >> 0x1f));
            pvVar3 = DrvVifIsp_GetHandle();
            DrvVifIsp_RawStorePipeUpdateAddr (pvVar3,idx,pstRingBuf[idx].data[uVar7].nPhyBufAddrY_L & 0x7fffffff);
            pvVar3 = DrvVifIsp_GetHandle();
            DrvVifIsp_RawStorePipeUpdatePitch(pvVar3,idx,(u32)pstRingBuf[idx].data[uVar7].PitchY);
            pvVar3 = DrvVifIsp_GetHandle();
            DrvVifIsp_WDMAEnable(pvVar3,idx,1);
            pvVar3 = DrvVifIsp_GetHandle();
            DrvVifIsp_RawStorePipeTrigger(pvVar3,idx);
            if ((s8)pstRingBuf[idx].data[uVar7].tag < 0)
            {
                pvVar3 = DrvVifIsp_GetHandle();
                uVar8 = idx + 1;
                DrvVifIsp_WDMAMiuSel (pvVar3,uVar8,(u16)(pstRingBuf[idx].data[uVar7].nPhyBufAddrC_L >> 0x1f));
                pvVar3 = DrvVifIsp_GetHandle();
                DrvVifIsp_RawStorePipeUpdateAddr (pvVar3,uVar8,pstRingBuf[idx].data[uVar7].nPhyBufAddrC_L & 0x7fffffff);
                pvVar3 = DrvVifIsp_GetHandle();
                DrvVifIsp_RawStorePipeUpdatePitch(pvVar3,uVar8,(u32)pstRingBuf[idx].data[uVar7].PitchY);
                pvVar3 = DrvVifIsp_GetHandle();
                DrvVifIsp_WDMAEnable(pvVar3,uVar8,1);
                pvVar3 = DrvVifIsp_GetHandle();
                DrvVifIsp_RawStorePipeTrigger(pvVar3,uVar8);
            }
            VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "LC[%d] ridx %d push addr %x\n", idx, uVar7, pstRingBuf[idx].data[uVar7].nPhyBufAddrY_L);
        }
        else if (uVar4 == 1)
        {
            uVar5 = (u32)pstRingBuf[idx].nSensorCnt;
            uVar9 = uVar7 + 1 & 7;
            *(u32 *)&pstRingBuf[idx].nSensorCnt = uVar5 + 1;
            *(u32 *)((int)&pstRingBuf[idx].nSensorCnt + 4) = (*(int *)((int)&pstRingBuf[idx].nSensorCnt + 4)) + (u32)(0xfffffffe < uVar5) & 0xffff;
            if (pstRingBuf[uVar8].data[uVar9].nStatus == 0)
            {
                if (-((int)pstRingBuf[uVar8].data[uVar9].nPhyBufAddrY_L >> 0x1f) != -((int)pstRingBuf[uVar8].data[uVar7 & 7].nPhyBufAddrY_L >> 0x1f))
                {
                    VIFLOG(VIF_LOG_LV_DBG, "Not supported buffer from different miu\n");
                }
                else
                {
                    pvVar3 = DrvVifIsp_GetHandle();
                    DrvVifIsp_WDMAMiuSel (pvVar3,idx,(u16)(pstRingBuf[idx].data[uVar9].nPhyBufAddrY_L >> 0x1f));
                    pvVar3 = DrvVifIsp_GetHandle();
                    DrvVifIsp_RawStorePipeUpdateAddr (pvVar3,idx,pstRingBuf[idx].data[uVar9].nPhyBufAddrY_L & 0x7fffffff);
                    pvVar3 = DrvVifIsp_GetHandle();
                    DrvVifIsp_RawStorePipeTrigger(pvVar3,idx);
                    if ((s8)pstRingBuf[idx].data[uVar9].tag < 0)
                    {
                        pvVar3 = DrvVifIsp_GetHandle();
                        uVar7 = idx + 1;
                        DrvVifIsp_WDMAMiuSel (pvVar3,uVar7,(u16)(pstRingBuf[idx].data[uVar9].nPhyBufAddrC_L >> 0x1f));
                        pvVar3 = DrvVifIsp_GetHandle();
                        DrvVifIsp_RawStorePipeUpdateAddr (pvVar3,uVar7,pstRingBuf[idx].data[uVar9].nPhyBufAddrC_L & 0x7fffffff);
                        pvVar3 = DrvVifIsp_GetHandle();
                        DrvVifIsp_RawStorePipeTrigger(pvVar3,uVar7);
                    }
                    VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "LC[%d] ridx %d push addr %x\n", idx, uVar9, pstRingBuf[idx].data[uVar9].nPhyBufAddrY_L);
                    if (bVar1 != uVar9)
                    {
                        uUpdateAddr[idx] = 1;
                        pstRingBuf[idx].data[uVar9].nStatus = 1;
                        uVar4 = dma_info[idx].bitMaskShift + 1;
                        if (uVar4 == ' ')
                            uVar4 = 0;
                        dma_info[idx].bitMaskShift = uVar4;
                        return 0;
                    }
                }
            }
            pstRingBuf[idx].nDropFrameCnt = pstRingBuf[idx].nDropFrameCnt + 1;
        }
    }
    uVar4 = dma_info[idx].bitMaskShift + 1;
    if (uVar4 == ' ')
        uVar4 = 0;
    dma_info[idx].bitMaskShift = uVar4;
    return 0;
}

void DrvVifWdmaDoneCb(void *data)
{
    VIF_CHANNEL_e ch;
    void *local_10;
    u32 local_c;

    ch = (VIF_CHANNEL_e)*(u8 *)data;
    DrvVifFramdDoneHandler(ch,SHM_Ring);
    HalVif_PhyChn2ChnID(ch,&local_c);
    HalVif_ChnID2DevID(local_c,(u32 *)&local_10);
    if (DrvVif_GetWorkMode((MHal_VIF_DEV)local_10) == E_MHAL_VIF_WORK_MODE_RAW_FRAMEMODE)
        DrvVif_DoVifFrameEndCb(ch);
}
