#include "cam_os_wrapper.h"
#include "../../pub/mhal_vif_datatype.h"
#include "../../inc/drv_vif.h"
#include "../../inc/drv_vif_frame_handler.h"
#include "../../../common/drv_ms_isp_general_vif.h"
#include "../../inc/vif_common.h"
#include "../../inc/vif_log.h"
#include "../../../hal/mercury6/pub/hal_vif.h"
#include "../../pub/drv_isp_vif.h"

Dma_idxInfo dma_info[16];
u8 uUpdateAddr[16];
u8 uUpdateField[16][8];

void *pFuncGetPts = NULL;

static inline u32 getTimer0Value(void)
{
    return 0;
}

static inline u8 FillFieldID(s16 read_idx, u16 idx, VifRingBufShm_t *ptr)
{
    static u8 pre_id[16];
    u32 chn = idx >> 4;

    ptr[idx].data[read_idx].eFieldType = HalVif_Bt656Field(chn);
    if (pre_id[idx] == ptr[idx].data[read_idx].eFieldType)
    {
        ptr[idx].eFieldIdErr++;
    }
    pre_id[idx] = ptr[idx].data[read_idx].eFieldType;
    return 0;
}

static inline u8 CheckNextQueueFrame(s16 read_idx, u16 idx, VifRingBufShm_t *ptr)
{
    u8 ret = 0;

    if (ptr[idx].data[(read_idx + 1) & 0x7].nStatus == 0)
    {
        if ((ptr[idx].data[(read_idx + 1) & 0x7].nPhyBufAddrY_L >> 31) == (ptr[idx].data[read_idx & 0x7].nPhyBufAddrY_L >> 31))
            ret = 1;
        else
            VIFLOG(VIF_LOG_LV_DBG, "Not supported buffer from different miu\n");
    }
    return ret;
}

static inline u8 CheckFrameAddr(u32 addr)
{
    u8 ret = 1;

    if ((addr & 0x7FFFFFFF) == 0)
        ret = 0;
    return ret;
}

static inline u8 FiledModeTrigger(u16 idx, s16 read_idx, VifRingBufShm_t *pstRingBuf)
{
    u32 nDevID, nChnID, nPhyChn;

    DrvVifIsp_RawStorePipeTrigger(DrvVifIsp_GetHandle(), idx);
    DrvVif_GetPhyChnByPipe(idx, &nPhyChn);
    HalVif_PhyChn2ChnID(nPhyChn, &nChnID);
    HalVif_ChnID2DevID(nChnID, &nDevID);
    DrvVif_SetSkipStartFrame(nDevID, 1);
    uUpdateField[idx][read_idx] = 0;
    return 0;
}

s32 DrvVifFrameHandlerInit(void)
{
    u32 i;

    for (i = 0; i < 16; i++)
    {
        dma_info[i].bitMask = 0;
        dma_info[i].bitMaskShift = 0;
        uUpdateAddr[i] = 0;
    }
    return 0;
}

s32 DrvVifFrameStartHandler(u32 idx, VifRingBufShm_t *pstRingBuf)
{
    s16 read_idx, write_idx;
    u32 done_base = 0;
    u32 fence_id = 0;
    u64 CurTime = 0;

    read_idx = pstRingBuf[idx].nReadIdx;
    write_idx = pstRingBuf[idx].nWriteIdx;

    pstRingBuf[idx].nFrameStartCnt++;

    DrvVif_SetMetaDataCnt(idx, pstRingBuf[idx].nSensorCnt);

    if (read_idx == write_idx)
        return 0;

    if (pstRingBuf[idx].data[read_idx].tag & 0x40)
    {
        DrvVifIsp_DMA_GetDoneBase(DrvVifIsp_GetHandle(), idx, &done_base);
        if ((done_base & 0xFF) == 0)
            uUpdateField[idx][read_idx] |= 0x2;
        else
            uUpdateField[idx][read_idx] |= 0x1;

        VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "%llu, S%d, r%d, %lx, fid%x\n", CurTime, idx, read_idx,
                     done_base, uUpdateField[idx][read_idx]);
    }
    else
    {
        DrvVifIsp_DMA_GetFenceID(DrvVifIsp_GetHandle(), idx, &fence_id);
        VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "%llu, S%d, r%d, fec%d\n", CurTime, idx, read_idx, fence_id);
    }

    if (pstRingBuf[idx].data[read_idx].nStatus == 1 && pstRingBuf[idx].data[(read_idx + 1) & 0x7].nStatus == 1)
    {
        if (pFuncGetPts)
        {
            u64 u64pts = 0;
            MHal_VIF_GetPts_fp cb = (MHal_VIF_GetPts_fp)pFuncGetPts;

            cb(&u64pts);
            pstRingBuf[idx].data[read_idx].nPTS = u64pts;
        }
        else
            pstRingBuf[idx].data[read_idx].nPTS = 0;

        if (!CheckFrameAddr(pstRingBuf[idx].data[read_idx].nPhyBufAddrY_L))
        {
            pstRingBuf[idx].data[read_idx].nStatus = 4;
        }
        else
        {
            if (pstRingBuf[idx].data[read_idx].tag & 0x40)
            {
                if (uUpdateField[idx][read_idx] == 0x3)
                    pstRingBuf[idx].data[read_idx].u8DropFlag = 0;
                else
                {
                    pstRingBuf[idx].data[read_idx].u8DropFlag = 1;
                    VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "drop \n");
                }
            }
            else
            {
                if (read_idx != fence_id)
                {
                    if (pstRingBuf[idx].nDoubleCheckFenceID[read_idx])
                        pstRingBuf[idx].data[read_idx].u8DropFlag = 1;
                    else
                    {
                        pstRingBuf[idx].nDoubleCheckFenceID[read_idx] = 1;
                        VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "FS Check 1'st rd%d  Error\n", read_idx);
                        return 0;
                    }
                }
                else
                    pstRingBuf[idx].data[read_idx].u8DropFlag = 0;

                if (pstRingBuf[idx].data[read_idx].tag & 0x80)
                {
                    DrvVifIsp_DMA_GetFenceID(DrvVifIsp_GetHandle(), idx + 1, &fence_id);
                    if (read_idx == fence_id)
                        pstRingBuf[idx].data[read_idx].u8DropFlag = 0;
                    else
                    {
                        pstRingBuf[idx].data[read_idx].u8DropFlag = 1;
                        VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "drop \n");
                    }
                }
            }
            pstRingBuf[idx].data[read_idx].nStatus = 2;
        }

        VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "rdy%d\n", read_idx);

        pstRingBuf[idx].nFrameDoneCnt++;
        pstRingBuf[idx].nDoubleCheckFenceID[read_idx] = 0;
        pstRingBuf[idx].data[read_idx].nFrameID = pstRingBuf[idx].nSensorCnt;

        if (read_idx == 7)
            pstRingBuf[idx].nReadIdx = 0;
        else
            pstRingBuf[idx].nReadIdx++;
    }
    return 0;
}

inline s32 DrvVifFramdDoneHandler(u32 idx, VifRingBufShm_t *pstRingBuf)
{
    return 0;
}

s32 DrvVifFrameLineCountHandler(u32 idx, VifRingBufShm_t *pstRingBuf)
{
    s16 read_idx, write_idx;
    u8 empty_buf_num __maybe_unused;
    u32 nDevID, nChnID, nPhyChn;
    u64 CurTime = 0;

    read_idx = pstRingBuf[idx].nReadIdx;
    write_idx = pstRingBuf[idx].nWriteIdx;
    FillFieldID(read_idx, idx, pstRingBuf);

    if (read_idx != write_idx)
    {
        if ((pstRingBuf[idx].data[read_idx].tag & 0x40) && pstRingBuf[idx].nField2Combine[read_idx] == 1)
        {
            FiledModeTrigger(idx, read_idx, pstRingBuf);
            pstRingBuf[idx].nField2Combine[read_idx] = 0;
            VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "%llu, L%d, #\n", CurTime, idx);
            return 0;
        }

        if (pstRingBuf[idx].data[read_idx].nStatus == 0)
        {
            if (pstRingBuf[idx].nStartFrame == 0)
            {
                DrvVif_GetPhyChnByPipe(idx % 8, &nPhyChn);
                HalVif_PhyChn2ChnID(nPhyChn, &nChnID);
                HalVif_ChnID2DevID(nChnID, &nDevID);
                if (DrvVif_GetStreamMask(nDevID))
                    return 0;
                pstRingBuf[idx].nStartFrame = 1;
            }

            VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "%llu, L%d, r%d, %lx\n", CurTime, idx, read_idx,
                         pstRingBuf[idx].data[read_idx].nPhyBufAddrY_L & 0x7FFFFFFF);

            pstRingBuf[idx].data[read_idx].nStatus = 1;
            pstRingBuf[idx].nSensorCnt = (pstRingBuf[idx].nSensorCnt + 1) & 0xFFFFFFFFFFFFULL;

            DrvVifIsp_WDMAMiuSel(DrvVifIsp_GetHandle(), idx, pstRingBuf[idx].data[read_idx].nPhyBufAddrY_L >> 31);
            DrvVifIsp_RawStorePipeUpdateAddr(DrvVifIsp_GetHandle(), idx,
                                             pstRingBuf[idx].data[read_idx].nPhyBufAddrY_L & 0x7FFFFFFF);
            if (pstRingBuf[idx].data[read_idx].tag & 0x40)
            {
                DrvVifIsp_RawStorePipeUpdateFieldAddr(DrvVifIsp_GetHandle(), idx,
                                                      pstRingBuf[idx].data[read_idx].nPhyBufAddrC_L & 0x7FFFFFFF);
                pstRingBuf[idx].nField2Combine[read_idx] = 1;
                VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "%llu, L%d, r%d, addr1 %lx\n", CurTime, idx, read_idx,
                             pstRingBuf[idx].data[read_idx].nPhyBufAddrC_L & 0x7FFFFFFF);
            }
            else
                DrvVifIsp_DMA_SetFenceID(DrvVifIsp_GetHandle(), idx, read_idx);

            DrvVifIsp_RawStorePipeUpdatePitch(DrvVifIsp_GetHandle(), idx, pstRingBuf[idx].data[read_idx].PitchY);
            DrvVifIsp_WDMAEnable(DrvVifIsp_GetHandle(), idx, 1);
            DrvVifIsp_RawStorePipeTrigger(DrvVifIsp_GetHandle(), idx);
            pstRingBuf[idx].data[read_idx].u8DropFlag = 0;

            if (pstRingBuf[idx].data[read_idx].tag & 0x80)
            {
                DrvVifIsp_WDMAMiuSel(DrvVifIsp_GetHandle(), idx + 1, pstRingBuf[idx].data[read_idx].nPhyBufAddrC_L >> 31);
                DrvVifIsp_RawStorePipeUpdateAddr(DrvVifIsp_GetHandle(), idx + 1,
                                                 pstRingBuf[idx].data[read_idx].nPhyBufAddrC_L & 0x7FFFFFFF);
                DrvVifIsp_DMA_SetFenceID(DrvVifIsp_GetHandle(), idx + 1, read_idx);
                DrvVifIsp_RawStorePipeUpdatePitch(DrvVifIsp_GetHandle(), idx + 1, pstRingBuf[idx].data[read_idx].PitchY);
                DrvVifIsp_WDMAEnable(DrvVifIsp_GetHandle(), idx + 1, 1);
                DrvVifIsp_RawStorePipeTrigger(DrvVifIsp_GetHandle(), idx + 1);
            }
        }
        else if (pstRingBuf[idx].data[read_idx].nStatus == 1)
        {
            pstRingBuf[idx].nSensorCnt = (pstRingBuf[idx].nSensorCnt + 1) & 0xFFFFFFFFFFFFULL;

            if (CheckNextQueueFrame(read_idx, idx, pstRingBuf))
            {
                VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "%llu, L%d, r%d, %lx\n", CurTime, idx, (read_idx + 1) & 0x7,
                             pstRingBuf[idx].data[(read_idx + 1) & 0x7].nPhyBufAddrY_L & 0x7FFFFFFF);

                pstRingBuf[idx].data[(read_idx + 1) & 0x7].nStatus = 1;

                DrvVifIsp_WDMAMiuSel(DrvVifIsp_GetHandle(), idx,
                                     pstRingBuf[idx].data[(read_idx + 1) & 0x7].nPhyBufAddrY_L >> 31);
                DrvVifIsp_RawStorePipeUpdateAddr(DrvVifIsp_GetHandle(), idx,
                                                 pstRingBuf[idx].data[(read_idx + 1) & 0x7].nPhyBufAddrY_L & 0x7FFFFFFF);
                if (pstRingBuf[idx].data[(read_idx + 1) & 0x7].tag & 0x40)
                {
                    DrvVifIsp_RawStorePipeUpdateFieldAddr(DrvVifIsp_GetHandle(), idx,
                                                          pstRingBuf[idx].data[(read_idx + 1) & 0x7].nPhyBufAddrC_L & 0x7FFFFFFF);
                    pstRingBuf[idx].nField2Combine[(read_idx + 1) & 0x7] = 1;
                    VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "%llu, L%d, r%d, addr1 %lx\n", CurTime, idx,
                                 (read_idx + 1) & 0x7,
                                 pstRingBuf[idx].data[(read_idx + 1) & 0x7].nPhyBufAddrC_L & 0x7FFFFFFF);
                }
                else
                    DrvVifIsp_DMA_SetFenceID(DrvVifIsp_GetHandle(), idx, (read_idx + 1) & 0x7);

                DrvVifIsp_RawStorePipeUpdatePitch(DrvVifIsp_GetHandle(), idx,
                                                  pstRingBuf[idx].data[(read_idx + 1) & 0x7].PitchY);
                DrvVifIsp_RawStorePipeTrigger(DrvVifIsp_GetHandle(), idx);
                pstRingBuf[idx].data[(read_idx + 1) & 0x7].u8DropFlag = 0;

                if (pstRingBuf[idx].data[(read_idx + 1) & 0x7].tag & 0x80)
                {
                    DrvVifIsp_WDMAMiuSel(DrvVifIsp_GetHandle(), idx + 1,
                                         pstRingBuf[idx].data[(read_idx + 1) & 0x7].nPhyBufAddrC_L >> 31);
                    DrvVifIsp_RawStorePipeUpdateAddr(DrvVifIsp_GetHandle(), idx + 1,
                                                     pstRingBuf[idx].data[(read_idx + 1) & 0x7].nPhyBufAddrC_L & 0x7FFFFFFF);
                    DrvVifIsp_DMA_SetFenceID(DrvVifIsp_GetHandle(), idx + 1, (read_idx + 1) & 0x7);
                    DrvVifIsp_RawStorePipeUpdatePitch(DrvVifIsp_GetHandle(), idx + 1,
                                                      pstRingBuf[idx].data[(read_idx + 1) & 0x7].PitchY);
                    DrvVifIsp_RawStorePipeTrigger(DrvVifIsp_GetHandle(), idx + 1);
                }
            }
            else
            {
                VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "%llu, L%d, r%d, nonext\n", CurTime, idx, read_idx);

                if (pstRingBuf[idx].data[read_idx].nStatus == 1 && pstRingBuf[idx].data[(read_idx + 1) & 0x7].nStatus == 1)
                    return 0;

                DrvVifIsp_RawStorePipeUpdateAddr(DrvVifIsp_GetHandle(), idx, 0);
                if (pstRingBuf[idx].data[(read_idx + 1) & 0x7].tag & 0x40)
                {
                    DrvVifIsp_RawStorePipeUpdateFieldAddr(DrvVifIsp_GetHandle(), idx, 0);
                    DrvVifIsp_RawStorePipeTrigger(DrvVifIsp_GetHandle(), idx);
                }
                else
                    DrvVifIsp_DMA_SetFenceID(DrvVifIsp_GetHandle(), idx, 0xFF);

                if (pstRingBuf[idx].data[read_idx].tag & 0x80)
                {
                    DrvVifIsp_RawStorePipeUpdateAddr(DrvVifIsp_GetHandle(), idx + 1, 0);
                    DrvVifIsp_DMA_SetFenceID(DrvVifIsp_GetHandle(), idx + 1, 0xFF);
                }
                pstRingBuf[idx].nDropFrameCnt++;
            }
        }

        dma_info[idx].bitMaskShift++;
        if (dma_info[idx].bitMaskShift == 32)
            dma_info[idx].bitMaskShift = 0;
    }
    else
    {
        pstRingBuf[idx].nDropFrameCnt++;
        VIF_PIPE_LOG(idx, VIF_LOG_LV_ERR, KERN_DEBUG "%llu, L%d, r%d=w\n", CurTime, idx, read_idx);
    }
    return 0;
}

void DrvVifWdmaDoneCb(void *data)
{
    extern volatile VifRingBufShm_t *SHM_Ring __maybe_unused;
    u32 nDevID, nChnID, nPhyChn;
    u32 nPipeID = *(u8 *)data;

    DrvVif_GetPhyChnByPipe(nPipeID % 8, &nPhyChn);
    HalVif_PhyChn2ChnID(nPhyChn, &nChnID);
    HalVif_ChnID2DevID(nChnID, &nDevID);

    if (DrvVif_GetWorkMode(nDevID) == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
        DrvVif_DoVifFrameEndCb(nPhyChn);
}
