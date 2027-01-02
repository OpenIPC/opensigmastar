#include <linux/mm.h>
#include <linux/sched.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_modparam.h"
#include "mi_sys_frc.h"
#include "mi_sys_dma.h"

#define DBG_ERR(line, fmt, args...) MI_SYS_Proc_Print(1, 1, "", "\033[1;31m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_WRN(line, fmt, args...) MI_SYS_Proc_Print(2, 2, "", "\033[1;33m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_ENTER(line, fmt, args...) MI_SYS_Proc_Print(3, 8, "", "\033[1;36m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_EXIT_OK(line, fmt, args...) MI_SYS_Proc_Print(3, 9, "", "\033[1;36m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_EXIT_ERR(line, fmt, args...) MI_SYS_Proc_Print(1, 10, "", "\033[1;31m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)

#define MI_SYS_BUG_ON(line, exp)                      \
    do                                                \
    {                                                 \
        if (exp)                                      \
        {                                             \
            CamOsPrintf("[%d] BUGON!\n", line);       \
            BUG();                                    \
        }                                             \
    } while (0)
#define MI_SYS_BUG(line) MI_SYS_BUG_ON(line, 1)
#define MI_SYS_POISON(line, ptr)                                   \
    do                                                             \
    {                                                              \
        int cur_size = sizeof(*(ptr));                             \
        long unsigned int *local_ptr = (long unsigned int *)(ptr); \
        while (cur_size > 0)                                       \
        {                                                          \
            *local_ptr++ = line;                                   \
            cur_size -= sizeof(long unsigned int);                 \
        }                                                          \
    } while (0)

#define _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_ 0x414c4c43
#define __MI_SYS_ALLOCATOR_MAGIC_NUM__ 0x4d414c43
#define __MI_SYS_BUF_REF_MAGIC_NUM__ 0x42554652

#define MI_SYS_ALIGN_UP(value, align) ((((value) + (align)-1) / (align)) * (align))

MI_BOOL IS_PRINT_MATCH_sys(int level, const char *file, const char *func);

extern CamOsMemCache_t g_miSysBufrefCachep;

inline void generic_allocation_on_ref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);
void generic_allocation_on_unref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);
void generic_allocation_init(MI_SYS_BufferAllocation_t *pstBufAllocation, buf_allocation_ops_t *ops);
inline MI_S32 generic_allocator_on_ref(struct mi_sys_Allocator_s *pstAllocator);
inline MI_S32 generic_allocator_on_unref(struct mi_sys_Allocator_s *pstAllocator);
void generic_allocator_init(mi_sys_Allocator_t *pstAllocator, buf_allocator_ops_t *ops);
void MI_SYS_Buf_MgrFillBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo, MI_PHY *phyaddr, MI_U8 u8AddrNum);
MI_SYS_Buf_Ref_t *MI_SYS_Buf_CreateBufref(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId);
MI_SYS_Buf_Ref_t *MI_SYS_Buf_CreateRealtimeBufref(MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_Buf_MgrFillHwRingBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_PHY phyAddr, MI_U32 u32BufSize, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo);
void MI_SYS_Buf_ReleaseBufref(MI_SYS_Buf_Ref_t *pstBufRef);
MI_SYS_Buf_Ref_t *MI_SYS_Buf_DupBufref(MI_SYS_Buf_Ref_t *pstBufRef, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId);
void MI_SYS_Buf_InitBufQueue(MI_SYS_Buf_Queue_t *pstQueue);
void MI_SYS_Buf_DeinitBufQueue(MI_SYS_Buf_Queue_t *pstQueue);
void MI_SYS_Buf_AddToQueueHead(MI_SYS_Buf_Ref_t *pstBufRef, MI_SYS_Buf_Queue_t *pstQueue);
void MI_SYS_Buf_AddToQueueTail(MI_SYS_Buf_Ref_t *pstBufRef, MI_SYS_Buf_Queue_t *pstQueue);
MI_SYS_Buf_Ref_t *MI_SYS_Buf_RemoveFromQueueHead(MI_SYS_Buf_Queue_t *pstQueue);
MI_SYS_Buf_Ref_t *MI_SYS_Buf_RemoveFromQueueTail(MI_SYS_Buf_Queue_t *pstQueue);
void MI_SYS_Buf_RemoveFromQueue(MI_SYS_Buf_Ref_t *pstBufRef, MI_SYS_Buf_Queue_t *pstQueue);
MI_U64 MI_SYS_Buf_CalcBufSizeInQueue(MI_SYS_Buf_Queue_t *pstQueue);
static long unsigned int _MI_SYS_Buf_CalcFrameSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_BufFrameConfig_t stFrameConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo);
static inline MI_S32 _MI_SYS_Buf_CalcIfcFrameSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo);
long unsigned int MI_SYS_Buf_MgrGetSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo);
MI_SYS_USER_MAP_CTX MI_SYS_Buf_GetCurUserMapCtx(void);
static inline void _MI_SYS_Buf_ClearPadding(MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_PHY u64PHYADDR, MI_U32 u32Stride, MI_U32 color);
MI_U32 MI_SYS_Buf_ClearFramebufPadingArea(MI_SYS_FrameData_t *pstFrameData, MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

CamOsAtomic_t g_bufRefcount;
CamOsAtomic_t g_bufcount;

inline void generic_allocation_on_ref(struct MI_SYS_BufferAllocation_s *pstBufAllocation)
{
    int refCnt;

    MI_SYS_BUG_ON(47, !pstBufAllocation);
    MI_SYS_BUG_ON(48, pstBufAllocation->ops.OnRef != generic_allocation_on_ref);
    MI_SYS_BUG_ON(49, pstBufAllocation->u32MagicNumber != _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_);
    refCnt = CamOsAtomicIncReturn(&pstBufAllocation->ref_cnt);

    MI_SYS_BUG_ON(52, refCnt <= 0);
}

void generic_allocation_on_unref(struct MI_SYS_BufferAllocation_s *pstBufAllocation)
{
    int refCnt;

    MI_SYS_BUG_ON(59, !pstBufAllocation);
    MI_SYS_BUG_ON(60, pstBufAllocation->ops.OnUnref != generic_allocation_on_unref);
    MI_SYS_BUG_ON(61, pstBufAllocation->u32MagicNumber != _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_);

    refCnt = CamOsAtomicDecReturn(&pstBufAllocation->ref_cnt);

    MI_SYS_BUG_ON(65, refCnt < 0);
    if (refCnt == 0)
    {
        pstBufAllocation->ops.OnRelease(pstBufAllocation);
    }
}

void generic_allocation_init(MI_SYS_BufferAllocation_t *pstBufAllocation, buf_allocation_ops_t *ops)
{
    MI_SYS_BUG_ON(76, !pstBufAllocation);
    MI_SYS_BUG_ON(77, !ops);
    MI_SYS_BUG_ON(78, !ops->OnRef || !ops->OnUnref || !ops->OnRelease);

    pstBufAllocation->u32MagicNumber = _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_;
    pstBufAllocation->ops = *ops;
    CamOsAtomicSet(&pstBufAllocation->ref_cnt, 0);
}

inline MI_S32 generic_allocator_on_ref(struct mi_sys_Allocator_s *pstAllocator)
{
    int refCnt;

    MI_SYS_BUG_ON(89, !pstAllocator);
    MI_SYS_BUG_ON(90, !pstAllocator->ops || pstAllocator->ops->OnRef != generic_allocator_on_ref);

    refCnt = CamOsAtomicIncReturn(&pstAllocator->ref_cnt);

    MI_SYS_BUG_ON(94, refCnt <= 0);

    return MI_SUCCESS;
}

inline MI_S32 generic_allocator_on_unref(struct mi_sys_Allocator_s *pstAllocator)
{
    int refCnt;

    MI_SYS_BUG_ON(102, !pstAllocator);
    MI_SYS_BUG_ON(103, !pstAllocator->ops || (pstAllocator->ops->OnUnref != generic_allocator_on_unref));

    refCnt = CamOsAtomicDecReturn(&pstAllocator->ref_cnt);

    MI_SYS_BUG_ON(107, refCnt < 0);
    if (refCnt == 0)
    {
        pstAllocator->ops->OnRelease(pstAllocator);
    }

    return MI_SUCCESS;
}

void generic_allocator_init(mi_sys_Allocator_t *pstAllocator, buf_allocator_ops_t *ops)
{
    MI_SYS_BUG_ON(117, !pstAllocator);

    MI_SYS_BUG_ON(119, !ops || !ops->OnRef || !ops->OnUnref || !ops->OnRelease || !ops->alloc || !ops->suit_bufconfig);

    pstAllocator->u32MagicNumber = __MI_SYS_ALLOCATOR_MAGIC_NUM__;
    CAM_OS_INIT_LIST_HEAD(&pstAllocator->list);
    CamOsAtomicSet(&pstAllocator->ref_cnt, 0);
    pstAllocator->ops = ops;
}

void MI_SYS_Buf_MgrFillBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo, MI_PHY *phyaddr, MI_U8 u8AddrNum)
{
    MI_SYS_BUG_ON(140, !pstBufInfo);
    MI_SYS_BUG_ON(141, !pstBufConfig);
    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME || pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        MI_SYS_BUG_ON(145, !pstFrameDataInfo && pstBufConfig->bDirectBuf == FALSE);
    }

    memset(pstBufInfo, 0, sizeof(*pstBufInfo));

    pstBufInfo->eBufType = pstBufConfig->eBufType;
    pstBufInfo->u64Pts = pstBufConfig->u64TargetPts;
    pstBufInfo->bCrcCheck = pstBufConfig->bCrcCheck;

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        pstBufInfo->stRawData.u32BufSize = pstBufConfig->stRawCfg.u32Size;
        pstBufInfo->stRawData.phyAddr = phyaddr[0];
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        int i;

        if (pstBufConfig->bDirectBuf == TRUE)
        {
            pstBufInfo->stFrameData.ePixelFormat = pstBufConfig->stFrameCfg.eFormat;
            pstBufInfo->stFrameData.eCompressMode = pstBufConfig->stFrameCfg.eCompressMode;
            pstBufInfo->stFrameData.eFrameScanMode = pstBufConfig->stFrameCfg.eFrameScanMode;
            pstBufInfo->stFrameData.ePhylayoutType = NORMAL_FRAME_DATA;
            pstBufInfo->stFrameData.u16Width = pstBufConfig->stFrameCfg.u16Width;
            pstBufInfo->stFrameData.u16Height = pstBufConfig->stFrameCfg.u16Height;

            for (i = 0; i < 3; i++)
            {
                pstBufInfo->stFrameData.phyAddr[i] = pstBufConfig->stFrameMetaCfg.phyAddr[i];
                pstBufInfo->stFrameData.pVirAddr[i] = pstBufConfig->stFrameMetaCfg.pVirAddr[i];
                pstBufInfo->stFrameData.u32Stride[i] = pstBufConfig->stFrameMetaCfg.u32Stride[i];
            }
            pstBufInfo->stFrameData.u32BufSize = pstBufConfig->stFrameMetaCfg.u32BufSize;
        }
        else
        {
            pstBufInfo->stFrameData.ePixelFormat = pstBufConfig->stFrameCfg.eFormat;
            pstBufInfo->stFrameData.eCompressMode = pstBufConfig->stFrameCfg.eCompressMode;
            pstBufInfo->stFrameData.eFrameScanMode = pstBufConfig->stFrameCfg.eFrameScanMode;
            pstBufInfo->stFrameData.ePhylayoutType = NORMAL_FRAME_DATA;
            pstBufInfo->stFrameData.u16Width = pstBufConfig->stFrameCfg.u16Width;
            pstBufInfo->stFrameData.u16Height = pstBufConfig->stFrameCfg.u16Height;
            pstBufInfo->stFrameData.stContentCropWindow.u16Width = pstBufConfig->stFrameCfg.u16Width;
            pstBufInfo->stFrameData.stContentCropWindow.u16Height = pstBufConfig->stFrameCfg.u16Height;

            for (i = 0; i < 3 && pstFrameDataInfo->u32Stride[i]; i++)
            {
                pstBufInfo->stFrameData.phyAddr[i] = phyaddr[0] + pstFrameDataInfo->phy_offset[i];
                pstBufInfo->stFrameData.u32Stride[i] = pstFrameDataInfo->u32Stride[i];
            }
            pstBufInfo->stFrameData.u32BufSize = pstFrameDataInfo->u32BufSize;
        }
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i, j;

        for (i = 0; i < u8AddrNum; i++)
        {
            pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].ePixelFormat =
                pstBufConfig->stMultiPlaneCfg.stFrameCfg.eFormat;
            pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].eCompressMode =
                pstBufConfig->stMultiPlaneCfg.stFrameCfg.eCompressMode;

            pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].u16Width =
                pstBufConfig->stMultiPlaneCfg.stFrameCfg.u16Width;
            pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].u16Height =
                pstBufConfig->stMultiPlaneCfg.stFrameCfg.u16Height;
            pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum = pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum;
            pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].u32BufSize = pstFrameDataInfo->u32BufSize;
            for (j = 0; j < 2 && pstFrameDataInfo->u32Stride[j]; j++)
            {
                pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].phyAddr[j] =
                    phyaddr[i] + pstFrameDataInfo->phy_offset[j];
                pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].u16Stride[j] = pstFrameDataInfo->u32Stride[j];
            }
        }
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META)
    {
        pstBufInfo->stMetaData.u32Size = pstBufConfig->stMetaCfg.u32Size;
        pstBufInfo->stMetaData.phyAddr = phyaddr[0];
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        if (pstBufConfig->stFbcCfg.eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            int i;

            pstBufInfo->stFbcData.eTileMode = pstBufConfig->stFbcCfg.eTileMode;
            pstBufInfo->stFbcData.u16Height = pstBufConfig->stFbcCfg.u16Height;
            pstBufInfo->stFbcData.u16Width = pstBufConfig->stFbcCfg.u16Width;
            pstBufInfo->stFbcData.eCompressMode = pstBufConfig->stFbcCfg.eCompressMode;
            pstBufInfo->stFbcData.ePhylayoutType = NORMAL_FRAME_DATA;
            pstBufInfo->stFbcData.ePixelFormat = pstBufConfig->stFbcCfg.ePixelFormat;
            pstBufInfo->stFbcData.phyAddr[0] = phyaddr[0];
            pstBufInfo->stFbcData.phyAddr[1] = phyaddr[0] + pstFrameDataInfo->phy_offset[1];

            switch (pstBufConfig->stFbcCfg.ePixelFormat)
            {
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                    pstBufInfo->stFbcData.u32BufSize = pstFrameDataInfo->phy_offset[1] * 3 / 2;
                    pstBufInfo->stFbcData.u32FbcTableSize[0] = (pstFrameDataInfo->u32BufSize - pstBufInfo->stFbcData.u32BufSize) * 4 / 5;
                    pstBufInfo->stFbcData.u32FbcTableSize[1] = (pstFrameDataInfo->u32BufSize - pstBufInfo->stFbcData.u32BufSize) / 5;
                    pstBufInfo->stFbcData.phyFbcTableAddr[0] = phyaddr[0] + pstBufInfo->stFbcData.u32BufSize;
                    pstBufInfo->stFbcData.phyFbcTableAddr[1] = pstBufInfo->stFbcData.phyFbcTableAddr[0] + pstBufInfo->stFbcData.u32FbcTableSize[0];
                    break;
                default:
                    DBG_WRN(279, "not support %d\n", pstBufConfig->stFbcCfg.ePixelFormat);
                    MI_SYS_BUG(280);
                    break;
            }

            for (i = 0; i < 2 && pstFrameDataInfo->u32Stride[i]; i++)
            {
                pstBufInfo->stFbcData.u32Stride[i] = pstFrameDataInfo->u32Stride[i];
            }
        }
        else
        {
            memset(pstBufInfo, 0, sizeof(*pstBufInfo));
            pstBufInfo->eBufType = pstBufConfig->eBufType;
            pstBufInfo->u64Pts = pstBufConfig->u64TargetPts;
            memcpy(&pstBufInfo->stFbcData, &pstBufConfig->stFbcCfg, sizeof(MI_SYS_FbcData_t));
        }
    }
    else
    {
        MI_SYS_BUG_ON(291, 1);
    }
}

MI_SYS_Buf_Ref_t *MI_SYS_Buf_CreateBufref(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId)
{
    MI_SYS_Buf_Ref_t *pstBufRef;

    MI_SYS_BUG_ON(300, !pstBufAllocation);
    MI_SYS_BUG_ON(301, !pstBufConfig);

    pstBufRef = CamOsMemCacheAlloc(&g_miSysBufrefCachep);
    if (!pstBufRef)
    {
        DBG_ERR(306, "Create BufRef Faild\n");
        return NULL;
    }

    memset(pstBufRef, 0, sizeof(*pstBufRef));
    CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);

    pstBufRef->onRelCB = onRelCB;
    pstBufRef->pCBData = pCBData;
    pstBufRef->pstBufAllocation = pstBufAllocation;
    pstBufRef->u32MagicNumber = __MI_SYS_BUF_REF_MAGIC_NUM__;
    pstBufRef->u32ChannelId = u32ChnId;
    memcpy(&pstBufRef->bufinfo, &pstBufAllocation->stBufInfo, sizeof(MI_SYS_BufInfo_t));
    pstBufAllocation->ops.OnRef(pstBufAllocation);

    return pstBufRef;
}

MI_SYS_Buf_Ref_t *MI_SYS_Buf_CreateRealtimeBufref(MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_Buf_FrameSpecial_t stFrameDataInfo;

    MI_SYS_BUG_ON(330, !pstBufConfig);
    MI_SYS_BUG_ON(331, !pstBufExtraConf);

    MI_SYS_BUG_ON(333, pstBufConfig->eBufType != E_MI_SYS_BUFDATA_FRAME);

    pstBufRef = CamOsMemCacheAlloc(&g_miSysBufrefCachep);
    if (!pstBufRef)
    {
        return NULL;
    }

    if (!_MI_SYS_Buf_CalcFrameSize(pstBufConfig, pstBufConfig->stFrameCfg, pstBufExtraConf, &stFrameDataInfo))
    {
        CamOsMemCacheFree(&g_miSysBufrefCachep, pstBufRef);
        return NULL;
    }

    memset(pstBufRef, 0, sizeof(*pstBufRef));
    CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);
    pstBufRef->u32MagicNumber = __MI_SYS_BUF_REF_MAGIC_NUM__;
    pstBufRef->onRelCB = onRelCB;
    pstBufRef->pCBData = pCBData;
    pstBufRef->pstBufAllocation = NULL;
    pstBufRef->u32ChannelId = u32ChnId;
    pstBufRef->bufinfo.eBufType = E_MI_SYS_BUFDATA_FRAME;
    pstBufRef->bufinfo.u64Pts = pstBufConfig->u64TargetPts;
    pstBufRef->bufinfo.bEndOfStream = FALSE;
    pstBufRef->bufinfo.bUsrBuf = FALSE;

    pstBufRef->bufinfo.stFrameData.ePixelFormat = pstBufConfig->stFrameCfg.eFormat;
    pstBufRef->bufinfo.stFrameData.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    pstBufRef->bufinfo.stFrameData.eFrameScanMode = pstBufConfig->stFrameCfg.eFrameScanMode;
    pstBufRef->bufinfo.stFrameData.ePhylayoutType = REALTIME_FRAME_DATA;
    pstBufRef->bufinfo.stFrameData.u16Width = pstBufConfig->stFrameCfg.u16Width;
    pstBufRef->bufinfo.stFrameData.u16Height = pstBufConfig->stFrameCfg.u16Height;
    pstBufRef->bufinfo.stFrameData.pVirAddr[0] = MI_SYS_REALTIME_MAGIC_VADDR;
    pstBufRef->bufinfo.stFrameData.pVirAddr[1] = MI_SYS_REALTIME_MAGIC_VADDR;
    pstBufRef->bufinfo.stFrameData.pVirAddr[2] = MI_SYS_REALTIME_MAGIC_VADDR;
    pstBufRef->bufinfo.stFrameData.phyAddr[0] = MI_SYS_REALTIME_MAGIC_PADDR;
    pstBufRef->bufinfo.stFrameData.phyAddr[1] = MI_SYS_REALTIME_MAGIC_PADDR;
    pstBufRef->bufinfo.stFrameData.phyAddr[2] = MI_SYS_REALTIME_MAGIC_PADDR;
    pstBufRef->bufinfo.stFrameData.u32Stride[0] = stFrameDataInfo.u32Stride[0];
    pstBufRef->bufinfo.stFrameData.u32Stride[1] = stFrameDataInfo.u32Stride[1];
    pstBufRef->bufinfo.stFrameData.u32Stride[2] = stFrameDataInfo.u32Stride[2];
    pstBufRef->bufinfo.stFrameData.u32BufSize = 0;

    pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16X = 0;
    pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16Y = 0;
    pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16Height = pstBufConfig->stFrameCfg.u16Height;
    pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16Width = pstBufConfig->stFrameCfg.u16Width;

    return pstBufRef;
}

MI_S32 MI_SYS_Buf_MgrFillHwRingBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_PHY phyAddr, MI_U32 u32BufSize, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo)
{
    MI_SYS_BUG_ON(384, !pstBufConfig);
    MI_SYS_BUG_ON(385, !pstFrameDataInfo);

    memset(pstBufInfo, 0, sizeof(*pstBufInfo));

    pstBufInfo->eBufType = pstBufConfig->eBufType;
    pstBufInfo->u64Pts = pstBufConfig->u64TargetPts;
    pstBufInfo->bCrcCheck = pstBufConfig->bCrcCheck;

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_U32 i;
        MI_U32 u32YSize, u32UvSize;

        pstBufInfo->stFrameData.ePhylayoutType = RINGBUF_FRAME_DATA;
        pstBufInfo->stFrameData.ePixelFormat = pstBufConfig->stFrameCfg.eFormat;
        pstBufInfo->stFrameData.eCompressMode = pstBufConfig->stFrameCfg.eCompressMode;
        pstBufInfo->stFrameData.eFrameScanMode = pstBufConfig->stFrameCfg.eFrameScanMode;
        pstBufInfo->stFrameData.u16Width = pstBufConfig->stFrameCfg.u16Width;
        pstBufInfo->stFrameData.u16Height = pstBufConfig->stFrameCfg.u16Height;
        pstBufInfo->stFrameData.u32BufSize = u32BufSize;

        u32UvSize = u32BufSize * 2 / 3;
        u32YSize = MI_SYS_ALIGN_UP(u32UvSize, pstFrameDataInfo->u32Stride[0]);
        pstBufInfo->stFrameData.phyAddr[0] = phyAddr;
        pstBufInfo->stFrameData.phyAddr[1] = phyAddr + u32YSize;

        for (i = 0; i < 3 && pstFrameDataInfo->u32Stride[i]; i++)
        {
            pstBufInfo->stFrameData.u32Stride[i] = pstFrameDataInfo->u32Stride[i];
        }
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FBC && pstBufConfig->stFbcCfg.eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        MI_U32 i;

        pstBufInfo->stFbcData.eTileMode = pstBufConfig->stFbcCfg.eTileMode;
        pstBufInfo->stFbcData.u16Height = pstBufConfig->stFbcCfg.u16Height;
        pstBufInfo->stFbcData.u16Width = pstBufConfig->stFbcCfg.u16Width;
        pstBufInfo->stFbcData.eCompressMode = pstBufConfig->stFbcCfg.eCompressMode;
        pstBufInfo->stFbcData.ePhylayoutType = RINGBUF_FRAME_DATA;
        pstBufInfo->stFbcData.ePixelFormat = pstBufConfig->stFbcCfg.ePixelFormat;
        pstBufInfo->stFbcData.phyAddr[0] = phyAddr;
        pstBufInfo->stFbcData.phyAddr[1] = phyAddr + pstFrameDataInfo->phy_offset[1];

        switch (pstBufConfig->stFbcCfg.ePixelFormat)
        {
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                pstBufInfo->stFbcData.u32BufSize = pstFrameDataInfo->phy_offset[1] * 3 / 2;
                pstBufInfo->stFbcData.phyFbcTableAddr[0] = phyAddr + pstBufInfo->stFbcData.u32BufSize;
                pstBufInfo->stFbcData.u32FbcTableSize[0] = (u32BufSize - pstBufInfo->stFbcData.u32BufSize) * 4 / 5;
                pstBufInfo->stFbcData.phyFbcTableAddr[1] = pstBufInfo->stFbcData.phyFbcTableAddr[0] + pstBufInfo->stFbcData.u32FbcTableSize[0];
                pstBufInfo->stFbcData.u32FbcTableSize[1] = (u32BufSize - pstBufInfo->stFbcData.u32BufSize) / 5;
                break;
            default:
                DBG_WRN(449, "not support %d\n", pstBufConfig->stFbcCfg.ePixelFormat);
                MI_SYS_BUG(450);
                break;
        }

        for (i = 0; i < 2 && pstFrameDataInfo->u32Stride[i]; i++)
        {
            pstBufInfo->stFbcData.u32Stride[i] = pstFrameDataInfo->u32Stride[i];
        }
    }

    return MI_SUCCESS;
}

void MI_SYS_Buf_ReleaseBufref(MI_SYS_Buf_Ref_t *pstBufRef)
{
    MI_SYS_BUG_ON(464, !CAM_OS_LIST_EMPTY(&pstBufRef->list));
    MI_SYS_BUG_ON(465, pstBufRef->u32MagicNumber != __MI_SYS_BUF_REF_MAGIC_NUM__);

    if (pstBufRef->onRelCB)
    {
        pstBufRef->onRelCB(pstBufRef, pstBufRef->pCBData);
    }
    if (pstBufRef->pstBufAllocation)
    {
        pstBufRef->pstBufAllocation->ops.OnUnref(pstBufRef->pstBufAllocation);
    }

    MI_SYS_POISON(476, pstBufRef);
    CamOsMemCacheFree(&g_miSysBufrefCachep, pstBufRef);
}

MI_SYS_Buf_Ref_t *MI_SYS_Buf_DupBufref(MI_SYS_Buf_Ref_t *pstBufRef, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId)
{
    MI_SYS_Buf_Ref_t *pstDuppedBufRef;

    MI_SYS_BUG_ON(483, NULL == pstBufRef);

    pstDuppedBufRef = CamOsMemCacheAlloc(&g_miSysBufrefCachep);
    if (!pstDuppedBufRef)
    {
        DBG_ERR(488, " fail\n");
        return NULL;
    }
    memcpy(pstDuppedBufRef, pstBufRef, sizeof(*pstDuppedBufRef));
    CAM_OS_INIT_LIST_HEAD(&pstDuppedBufRef->list);

    pstDuppedBufRef->onRelCB = onRelCB;
    pstDuppedBufRef->pCBData = pCBData;
    pstDuppedBufRef->u32ChannelId = u32ChnId;
    pstDuppedBufRef->pstSrcBufRef = pstBufRef;

    if (pstDuppedBufRef->pstBufAllocation)
    {
        pstDuppedBufRef->pstBufAllocation->ops.OnRef(pstDuppedBufRef->pstBufAllocation);
    }
    else
    {
        MI_SYS_BUG_ON(505, pstBufRef->bufinfo.eBufType != E_MI_SYS_BUFDATA_FRAME || pstBufRef->bufinfo.stFrameData.ePhylayoutType != REALTIME_FRAME_DATA || pstBufRef->bufinfo.stFrameData.pVirAddr[0] != MI_SYS_REALTIME_MAGIC_VADDR);
    }

    return pstDuppedBufRef;
}

void MI_SYS_Buf_InitBufQueue(MI_SYS_Buf_Queue_t *pstQueue)
{
    MI_SYS_BUG_ON(515, !pstQueue);
    CAM_OS_INIT_LIST_HEAD(&pstQueue->list);
    pstQueue->queue_buf_count = 0;
    CamOsMutexInit(&pstQueue->mtx);
}

void MI_SYS_Buf_DeinitBufQueue(MI_SYS_Buf_Queue_t *pstQueue)
{
    MI_SYS_BUG_ON(523, !pstQueue);
    CamOsMutexDestroy(&pstQueue->mtx);
}

void MI_SYS_Buf_AddToQueueHead(MI_SYS_Buf_Ref_t *pstBufRef, MI_SYS_Buf_Queue_t *pstQueue)
{
    MI_SYS_BUG_ON(529, !pstQueue || !pstBufRef);

    MI_SYS_BUG_ON(531, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    MI_SYS_BUG_ON(534, !CAM_OS_LIST_EMPTY(&pstBufRef->list));
    CAM_OS_LIST_ADD(&pstBufRef->list, &pstQueue->list);

    pstBufRef->is_dumped = FALSE;
    pstQueue->queue_buf_count++;

    MI_SYS_BUG_ON(540, pstQueue->queue_buf_count <= 0);

    CamOsMutexUnlock(&pstQueue->mtx);
}

void MI_SYS_Buf_AddToQueueTail(MI_SYS_Buf_Ref_t *pstBufRef, MI_SYS_Buf_Queue_t *pstQueue)
{
    MI_SYS_BUG_ON(547, !pstQueue || !pstBufRef);

    MI_SYS_BUG_ON(549, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    MI_SYS_BUG_ON(552, !CAM_OS_LIST_EMPTY(&pstBufRef->list));
    CAM_OS_LIST_ADD_TAIL(&pstBufRef->list, &pstQueue->list);
    pstBufRef->is_dumped = FALSE;
    pstQueue->queue_buf_count++;
    MI_SYS_BUG_ON(556, pstQueue->queue_buf_count <= 0);

    CamOsMutexUnlock(&pstQueue->mtx);
}

MI_SYS_Buf_Ref_t *MI_SYS_Buf_RemoveFromQueueHead(MI_SYS_Buf_Queue_t *pstQueue)
{
    MI_SYS_Buf_Ref_t *pstBufRef = NULL;

    MI_SYS_BUG_ON(565, !pstQueue);

    MI_SYS_BUG_ON(567, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    if (CAM_OS_LIST_EMPTY(&pstQueue->list))
    {
        MI_SYS_BUG_ON(572, pstQueue->queue_buf_count != 0);
    }
    else
    {
        pstBufRef = CAM_OS_LIST_FIRST_ENTRY(&pstQueue->list, MI_SYS_Buf_Ref_t, list);
        CAM_OS_LIST_DEL(&pstBufRef->list);
        CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);

        MI_SYS_BUG_ON(580, pstQueue->queue_buf_count <= 0);
        pstQueue->queue_buf_count--;
    }

    CamOsMutexUnlock(&pstQueue->mtx);

    return pstBufRef;
}

MI_SYS_Buf_Ref_t *MI_SYS_Buf_RemoveFromQueueTail(MI_SYS_Buf_Queue_t *pstQueue)
{
    MI_SYS_Buf_Ref_t *pstBufRef = NULL;

    MI_SYS_BUG_ON(592, !pstQueue);

    MI_SYS_BUG_ON(594, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    if (CAM_OS_LIST_EMPTY(&pstQueue->list))
    {
        MI_SYS_BUG_ON(599, pstQueue->queue_buf_count != 0);
    }
    else
    {
        pstBufRef = CAM_OS_LIST_LAST_ENTRY(&pstQueue->list, MI_SYS_Buf_Ref_t, list);
        CAM_OS_LIST_DEL(&pstBufRef->list);
        CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);

        MI_SYS_BUG_ON(607, pstQueue->queue_buf_count <= 0);
        pstQueue->queue_buf_count--;
    }

    CamOsMutexUnlock(&pstQueue->mtx);

    return pstBufRef;
}

void MI_SYS_Buf_RemoveFromQueue(MI_SYS_Buf_Ref_t *pstBufRef, MI_SYS_Buf_Queue_t *pstQueue)
{
    int found = 0;
    struct CamOsListHead_t *pos;

    MI_SYS_BUG_ON(619, !pstQueue);
    MI_SYS_BUG_ON(620, !pstBufRef);

    MI_SYS_BUG_ON(622, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    CAM_OS_LIST_FOR_EACH(pos, &pstQueue->list)
    {
        if (pos == &pstBufRef->list)
        {
            found = 1;
            break;
        }
    }

    MI_SYS_BUG_ON(633, !found);
    MI_SYS_BUG_ON(634, pstQueue->queue_buf_count <= 0);
    pstQueue->queue_buf_count--;
    CAM_OS_LIST_DEL(&pstBufRef->list);
    CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);

    CamOsMutexUnlock(&pstQueue->mtx);
}

MI_U64 MI_SYS_Buf_CalcBufSizeInQueue(MI_SYS_Buf_Queue_t *pstQueue)
{
    struct CamOsListHead_t *pos;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_U64 totalBufSizeInQueue;

    MI_SYS_BUG_ON(650, !pstQueue);

    MI_SYS_BUG_ON(652, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);
    totalBufSizeInQueue = 0;
    CAM_OS_LIST_FOR_EACH(pos, &pstQueue->list)
    {
        pstBufRef = CAM_OS_LIST_ENTRY(pos, MI_SYS_Buf_Ref_t, list);
        if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
        {
            totalBufSizeInQueue += pstBufRef->bufinfo.stRawData.u32BufSize;
        }
        else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            totalBufSizeInQueue += pstBufRef->bufinfo.stFrameData.u32BufSize;
        }
        else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
        {
            totalBufSizeInQueue += pstBufRef->bufinfo.stMetaData.u32Size;
        }
        else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            MI_U32 i, planeNum;

            planeNum = pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum;
            for (i = 0; i < planeNum; i++)
            {
                totalBufSizeInQueue += pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize;
            }
        }
        else
        {
            DBG_WRN(683, "Current eBufType:%d not support!\n", pstBufRef->bufinfo.eBufType);
        }
    }

    CamOsMutexUnlock(&pstQueue->mtx);

    return totalBufSizeInQueue;
}

static long unsigned int _MI_SYS_Buf_CalcFrameSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_BufFrameConfig_t stFrameConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo)
{
    MI_U16 u16Width = stFrameConfig.u16Width;
    MI_U16 u16Height = stFrameConfig.u16Height;
    long unsigned int size = 0;

    MI_SYS_BUG_ON(703, !pstBufExtraConf);

    memset(pstFrameDataInfo, 0, sizeof(*pstFrameDataInfo));
    if (!u16Width || !u16Height)
    {
        return 0;
    }

    if (E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == stFrameConfig.eFormat
        || E_MI_SYS_PIXEL_FRAME_YUV422_UYVY == stFrameConfig.eFormat
        || E_MI_SYS_PIXEL_FRAME_YUV422_YVYU == stFrameConfig.eFormat
        || E_MI_SYS_PIXEL_FRAME_YUV422_VYUY == stFrameConfig.eFormat)
    {
        u16Width = MI_SYS_ALIGN_UP(u16Width, 2);

        size = MI_SYS_ALIGN_UP(u16Width * 2U, pstBufExtraConf->u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
        if (stFrameConfig.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
        {
            size = (size + 63) / 64 * 48;
            size = MI_SYS_ALIGN_UP(size, pstBufExtraConf->u16BufCompressAlignment);
            pstFrameDataInfo->u32Stride[0] = size;
            size = size * u16Height;
        }
        else if (stFrameConfig.eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC0)
        {
            MI_U32 u32AlignWidth = MI_SYS_ALIGN_UP(u16Width, 8);

            size = MI_SYS_ALIGN_UP(MI_SYS_ALIGN_UP(u32AlignWidth, 6) / 6, 16) * 6;
            pstFrameDataInfo->u32Stride[0] = size;
            size = MI_SYS_ALIGN_UP(u32AlignWidth * u16Height + 96, size);
        }
        else
        {
            pstFrameDataInfo->u32Stride[0] = size;
            size = size * u16Height;
        }
    }
    else if (E_MI_SYS_PIXEL_FRAME_ARGB8888 == stFrameConfig.eFormat
             || E_MI_SYS_PIXEL_FRAME_ABGR8888 == stFrameConfig.eFormat
             || E_MI_SYS_PIXEL_FRAME_BGRA8888 == stFrameConfig.eFormat
             || E_MI_SYS_PIXEL_FRAME_RGB101010 == stFrameConfig.eFormat)
    {
        size = MI_SYS_ALIGN_UP(u16Width * 4U, pstBufExtraConf->u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_RGB565 == stFrameConfig.eFormat
             || E_MI_SYS_PIXEL_FRAME_ARGB1555 == stFrameConfig.eFormat
             || E_MI_SYS_PIXEL_FRAME_ARGB4444 == stFrameConfig.eFormat)
    {
        size = MI_SYS_ALIGN_UP(u16Width * 2U, pstBufExtraConf->u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_I2 == stFrameConfig.eFormat)
    {
        size = (u16Width + 3U) / 4;

        size = MI_SYS_ALIGN_UP(size, pstBufExtraConf->u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_I4 == stFrameConfig.eFormat)
    {
        size = (u16Width + 1U) / 2;

        size = MI_SYS_ALIGN_UP(size, pstBufExtraConf->u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_I8 == stFrameConfig.eFormat)
    {
        size = MI_SYS_ALIGN_UP(u16Width, pstBufExtraConf->u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 == stFrameConfig.eFormat)
    {
        size = MI_SYS_ALIGN_UP(u16Width, pstBufExtraConf->u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        pstFrameDataInfo->u32Stride[1] = size;
        pstFrameDataInfo->phy_offset[1] = size * u16Height;
        size = pstFrameDataInfo->phy_offset[1] * 2;
    }
    else if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 == stFrameConfig.eFormat
             || E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 == stFrameConfig.eFormat)
    {
        u16Height = MI_SYS_ALIGN_UP(u16Height, 2);
        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);

        size = MI_SYS_ALIGN_UP(u16Width, pstBufExtraConf->u16BufHAlignment);

        if (stFrameConfig.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
        {
            size = (size + 63) / 64 * 48;
            size = MI_SYS_ALIGN_UP(size, pstBufExtraConf->u16BufCompressAlignment);
        }
        else if (stFrameConfig.eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            size = MI_SYS_ALIGN_UP(size, 128);
            u16Height = MI_SYS_ALIGN_UP(u16Height, 8);
        }

        pstFrameDataInfo->u32Stride[0] = size;
        pstFrameDataInfo->u32Stride[1] = size;
        pstFrameDataInfo->phy_offset[1] = size * u16Height;

        size = size * (u16Height + MI_SYS_ALIGN_UP(u16Height / 2, pstBufExtraConf->u16BufChromaAlignment));
    }
    else if (E_MI_SYS_PIXEL_FRAME_YUV_TILE_420 == stFrameConfig.eFormat)
    {
        size = MI_SYS_ALIGN_UP(u16Width * 3 / 2, pstBufExtraConf->u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR == stFrameConfig.eFormat)
    {
        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
        u16Width = MI_SYS_ALIGN_UP(u16Width, 2);
        size = MI_SYS_ALIGN_UP(u16Width, pstBufExtraConf->u16BufHAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        pstFrameDataInfo->u32Stride[1] = size / 2;
        pstFrameDataInfo->u32Stride[2] = pstFrameDataInfo->u32Stride[1];
        pstFrameDataInfo->phy_offset[1] = size * u16Height;
        pstFrameDataInfo->phy_offset[2] = pstFrameDataInfo->phy_offset[1] + pstFrameDataInfo->phy_offset[1] / 2;

        size = size * (u16Height + MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufChromaAlignment));
    }
    else if (E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR == stFrameConfig.eFormat)
    {
        u16Height = MI_SYS_ALIGN_UP(u16Height, 2);
        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
        u16Width = MI_SYS_ALIGN_UP(u16Width, 2);
        size = MI_SYS_ALIGN_UP(u16Width, pstBufExtraConf->u16BufHAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        pstFrameDataInfo->u32Stride[1] = size / 2;
        pstFrameDataInfo->u32Stride[2] = pstFrameDataInfo->u32Stride[1];
        pstFrameDataInfo->phy_offset[1] = size * u16Height;
        pstFrameDataInfo->phy_offset[2] = pstFrameDataInfo->phy_offset[1] + pstFrameDataInfo->phy_offset[1] / 4;

        size = size * (u16Height + MI_SYS_ALIGN_UP(u16Height / 2, pstBufExtraConf->u16BufChromaAlignment));
    }
    else if (E_MI_SYS_PIXEL_FRAME_FBC_420 == stFrameConfig.eFormat)
    {
        u16Height = MI_SYS_ALIGN_UP(u16Height, 2);
        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);

        size = MI_SYS_ALIGN_UP(u16Width, pstBufExtraConf->u16BufHAlignment);

        pstFrameDataInfo->u32Stride[0] = size;
        pstFrameDataInfo->u32Stride[1] = size;
        pstFrameDataInfo->phy_offset[1] = size * u16Height;

        size = (size + MI_SYS_ALIGN_UP(size / 2, pstBufExtraConf->u16BufChromaAlignment)) * u16Height;
    }
    else if (stFrameConfig.eFormat >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_8BPP, E_MI_SYS_PIXEL_BAYERID_RG)
             && stFrameConfig.eFormat <= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_8BPP, E_MI_SYS_PIXEL_RGBIR_I1))
    {
        MI_U8 denomt = 16;

        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
        size = min_t(MI_U32, ((u16Width + denomt - 1) / denomt) * 16, 0xFFF0);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (stFrameConfig.eFormat >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, E_MI_SYS_PIXEL_BAYERID_RG)
             && stFrameConfig.eFormat <= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, E_MI_SYS_PIXEL_RGBIR_I1))
    {
        if (stFrameConfig.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
        {
            u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
            size = MI_SYS_ALIGN_UP(u16Width, pstBufExtraConf->u16BufHAlignment);
            pstFrameDataInfo->u32Stride[0] = size;
            size = size * u16Height;
        }
        else
        {
            MI_U8 denomt = 64;

            u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
            size = min_t(MI_U32, ((u16Width + denomt - 1) / denomt) * 80, 0xFFF0);
            pstFrameDataInfo->u32Stride[0] = size;
            size = size * u16Height;
        }
    }
    else if (stFrameConfig.eFormat >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_12BPP, E_MI_SYS_PIXEL_BAYERID_RG)
             && stFrameConfig.eFormat <= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_12BPP, E_MI_SYS_PIXEL_RGBIR_I1))
    {
        if (stFrameConfig.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
        {
            u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
            size = MI_SYS_ALIGN_UP(u16Width, pstBufExtraConf->u16BufHAlignment);
            pstFrameDataInfo->u32Stride[0] = size;
            size = size * u16Height;
        }
        else
        {
            MI_U8 denomt = 32;

            u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
            size = min_t(MI_U32, ((u16Width + denomt - 1) / denomt) * 48, 0xFFF0);
            pstFrameDataInfo->u32Stride[0] = size;
            size = size * u16Height;
        }
    }
    else if (stFrameConfig.eFormat >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_14BPP, E_MI_SYS_PIXEL_BAYERID_RG)
             && stFrameConfig.eFormat <= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_16BPP, E_MI_SYS_PIXEL_RGBIR_I1))
    {
        MI_U8 denomt = 8;

        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
        size = min_t(MI_U32, ((u16Width + denomt - 1) / denomt) * 16, 0xFFF0);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_GRAY8 == stFrameConfig.eFormat)
    {
        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
        size = MI_SYS_ALIGN_UP(u16Width, pstBufExtraConf->u16BufHAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else
    {
        DBG_ERR(966, "pixel format %d err\n", stFrameConfig.eFormat);
        return 0;
    }

    if (!size || (MI_U64)pstFrameDataInfo->u32Stride[0] * u16Height * 2 > U32_MAX)
    {
        return 0;
    }

    if (pstBufConfig->bCrcCheck)
    {
        MI_U32 u32LumaSize, u32ChromaSize;

        if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 == stFrameConfig.eFormat
            || E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 == stFrameConfig.eFormat
            || E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 == stFrameConfig.eFormat
            || E_MI_SYS_PIXEL_FRAME_FBC_420 == stFrameConfig.eFormat)
        {
            u32LumaSize = MI_SYS_ALIGN_UP(pstFrameDataInfo->phy_offset[1], 8);
            u32ChromaSize = MI_SYS_ALIGN_UP(size - pstFrameDataInfo->phy_offset[1], 8);
            pstFrameDataInfo->phy_offset[1] = u32LumaSize + 16;
            size = pstFrameDataInfo->phy_offset[1] + u32ChromaSize + 16;
        }
        else if (E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR == stFrameConfig.eFormat
                 || E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR == stFrameConfig.eFormat)
        {
            u32LumaSize = MI_SYS_ALIGN_UP(pstFrameDataInfo->phy_offset[1], 8);
            u32ChromaSize = MI_SYS_ALIGN_UP(pstFrameDataInfo->phy_offset[2] - pstFrameDataInfo->phy_offset[1], 8);
            size = MI_SYS_ALIGN_UP(size - pstFrameDataInfo->phy_offset[2], 8);
            pstFrameDataInfo->phy_offset[1] = u32LumaSize + 16;
            pstFrameDataInfo->phy_offset[2] = pstFrameDataInfo->phy_offset[1] + u32ChromaSize + 16;
            size = pstFrameDataInfo->phy_offset[2] + size + 16;
        }
        else
        {
            size = MI_SYS_ALIGN_UP(size, 8) + 16;
        }
    }

    size += pstBufExtraConf->u16BufExtraSize;
    pstFrameDataInfo->u32BufSize = size;
    return size;
}

static inline MI_S32 _MI_SYS_Buf_CalcIfcFrameSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo)
{
    MI_U16 u16Height = pstBufConfig->stFbcCfg.u16Height;
    MI_U16 u16Width = pstBufConfig->stFbcCfg.u16Width;
    MI_U8 u8Ratio = 1;
    MI_U32 u32YSize, u32UvSize, u32YHeadSize, u32UvHeadSize, u32BufSize;

    memset(pstFrameDataInfo, 0, sizeof(*pstFrameDataInfo));

    switch (pstBufConfig->stFbcCfg.ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            break;
        default:
            DBG_WRN(1068, "not support %d\n", pstBufConfig->stFbcCfg.ePixelFormat);
            return 0;
    }

    u16Height = MI_SYS_ALIGN_UP(u16Height, 32);
    u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
    u16Width = MI_SYS_ALIGN_UP(u16Width, 32);
    u16Width = MI_SYS_ALIGN_UP(u16Width, pstBufExtraConf->u16BufHAlignment);

    if (pstBufConfig->stFbcCfg.u16RingHeapTotalLines && pstBufConfig->stFbcCfg.u16RingHeapTotalLines < pstBufConfig->stFbcCfg.u16Height)
    {
        u8Ratio = (pstBufConfig->stFbcCfg.u16Height > pstBufConfig->stFbcCfg.u16RingHeapTotalLines * 4) ? 4 : 1;
        u32YSize = (MI_U32)(((((u16Width + 127) / 128) * ((u16Height + 7) / 8)) << 10) >> 10 << 9) / (MI_U32)(u8Ratio == 4 ? 4 : pstBufConfig->stFbcCfg.u16Height)
                   * (u8Ratio == 4 ? 1 : pstBufConfig->stFbcCfg.u16RingHeapTotalLines);
        u32YHeadSize = (MI_U32)(((((u16Width + 127) / 128) * ((u16Height + 7) / 8)) << 14) / 1024 << 1) / (MI_U32)(u8Ratio == 4 ? 4 : pstBufConfig->stFbcCfg.u16Height)
                       * (u8Ratio == 4 ? 1 : pstBufConfig->stFbcCfg.u16RingHeapTotalLines);
    }
    else
    {
        u32YSize = ((((u16Width + 127) / 128) * ((u16Height + 7) / 8)) << 10) >> 10 << 9;
        u32YHeadSize = ((((u16Width + 127) / 128) * ((u16Height + 7) / 8)) << 15) / 1024;
    }

    u32UvSize = MI_SYS_ALIGN_UP(u32YSize, 4096);
    u32YSize = u32UvSize * 2;
    u32UvHeadSize = MI_SYS_ALIGN_UP(u32YHeadSize, 4096);
    u32YHeadSize = u32UvHeadSize * 4;
    u32BufSize = u32YSize + u32UvSize + u32YHeadSize + u32UvHeadSize;

    pstFrameDataInfo->u32Stride[0] = u16Width;
    pstFrameDataInfo->u32Stride[1] = u16Width;
    pstFrameDataInfo->phy_offset[1] = u32YSize;
    pstFrameDataInfo->u32BufSize = u32BufSize;

    return u32BufSize;
}

long unsigned int MI_SYS_Buf_MgrGetSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo)
{
    long unsigned int sizeToAlloc = 0;

    MI_SYS_BUG_ON(1081, !pstBufConfig);
    MI_SYS_BUG_ON(1082, !pstBufExtraConf);

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        sizeToAlloc = pstBufConfig->stRawCfg.u32Size;
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        sizeToAlloc = _MI_SYS_Buf_CalcFrameSize(pstBufConfig, pstBufConfig->stFrameCfg, pstBufExtraConf, pstFrameDataInfo);
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META)
    {
        sizeToAlloc = pstBufConfig->stMetaCfg.u32Size;
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        sizeToAlloc = _MI_SYS_Buf_CalcFrameSize(pstBufConfig, pstBufConfig->stMultiPlaneCfg.stFrameCfg, pstBufExtraConf, pstFrameDataInfo);
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        if (pstBufConfig->stFbcCfg.eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            sizeToAlloc = _MI_SYS_Buf_CalcIfcFrameSize(pstBufConfig, pstBufExtraConf, pstFrameDataInfo);
        }
        else
        {
            sizeToAlloc = pstBufConfig->stFbcCfg.u32BufSize;
        }
    }

    return sizeToAlloc;
}

MI_SYS_USER_MAP_CTX MI_SYS_Buf_GetCurUserMapCtx(void)
{
    return (MI_SYS_USER_MAP_CTX)current->mm;
}

static inline void _MI_SYS_Buf_ClearPadding(MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_PHY u64PHYADDR, MI_U32 u32Stride, MI_U32 color)
{
    MI_U32 u32XEnd = 0;
    MI_U32 u32YEnd = 0;

    u32XEnd = MI_SYS_ALIGN_UP(pstFrameCfg->u16Width, pstBufExtraConf->u16BufHAlignment);
    u32YEnd = MI_SYS_ALIGN_UP(pstFrameCfg->u16Height, pstBufExtraConf->u16BufVAlignment);

    if (pstBufExtraConf->bClearPadding >> 4)
    {
        u32XEnd = min(u32XEnd, u32Stride);
        if (u32XEnd && u32YEnd)
        {
            MI_SYS_Dma_MemsetPa(u64PHYADDR, color, u32XEnd * u32YEnd);
        }
    }
    else
    {
        if (pstFrameCfg->u16Width < u32Stride)
        {
            u32XEnd = min(u32XEnd, u32Stride);
            if (pstFrameCfg->u16Width < u32XEnd)
            {
                MI_U32 i = 0, offset = 0, size = 0;
                void *pVirAddr = mi_sys_Vmap(u64PHYADDR, u32Stride * u32YEnd, FALSE);

                if (!pVirAddr)
                {
                    return;
                }
                size = u32XEnd - pstFrameCfg->u16Width;
                for (i = 0; i < u32YEnd; i++)
                {
                    offset = i * u32Stride + pstFrameCfg->u16Width;
                    memset(pVirAddr + offset, (MI_U8)color, size);
                }
                mi_sys_UnVmap(pVirAddr);
            }
        }

        if (u32Stride && u32YEnd != pstFrameCfg->u16Height)
        {
            MI_SYS_Dma_MemsetPa(u64PHYADDR + pstFrameCfg->u16Height * u32Stride, color, u32Stride * (u32YEnd - pstFrameCfg->u16Height));
        }
    }
}

MI_U32 MI_SYS_Buf_ClearFramebufPadingArea(MI_SYS_FrameData_t *pstFrameData, MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_BufFrameConfig_t stFrameCfg0, stFrameCfg1, stFrameCfg2;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

    MI_SYS_BUG_ON(1204, pstFrameData->u16Width != pstFrameCfg->u16Width);
    MI_SYS_BUG_ON(1205, pstFrameData->u16Height != pstFrameCfg->u16Height);
    MI_SYS_BUG_ON(1206, pstFrameData->ePixelFormat != pstFrameCfg->eFormat);
    MI_SYS_BUG_ON(1207, !pstBufExtraConf);

    if (pstFrameData->eTileMode != E_MI_SYS_FRAME_TILE_MODE_NONE)
    {
        return MI_ERR_SYS_FAILED;
    }

    stFrameCfg0 = *pstFrameCfg;
    stFrameCfg1 = *pstFrameCfg;
    stFrameCfg2 = *pstFrameCfg;
    stBufExtraConf = *pstBufExtraConf;
    switch (pstFrameCfg->eFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 2;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_RGB101010:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 4;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 2;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFrameCfg->u16Width;
            stFrameCfg1.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg1, pstBufExtraConf, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFrameCfg->u16Width;
            stFrameCfg1.u16Height = pstFrameCfg->u16Height / 2;
            stBufExtraConf.u16BufVAlignment = pstBufExtraConf->u16BufVAlignment / 2;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg1, &stBufExtraConf, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFrameCfg->u16Width / 2;
            stFrameCfg1.u16Height = pstFrameCfg->u16Height;
            stBufExtraConf.u16BufHAlignment = pstBufExtraConf->u16BufHAlignment / 2;
            MI_SYS_BUG_ON(1277, !stBufExtraConf.u16BufHAlignment);
            _MI_SYS_Buf_ClearPadding(&stFrameCfg1, &stBufExtraConf, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);

            stFrameCfg2.u16Width = pstFrameCfg->u16Width / 2;
            stFrameCfg2.u16Height = pstFrameCfg->u16Height;
            stBufExtraConf.u16BufHAlignment = pstBufExtraConf->u16BufHAlignment / 2;
            MI_SYS_BUG_ON(1284, !stBufExtraConf.u16BufHAlignment);
            _MI_SYS_Buf_ClearPadding(&stFrameCfg2, &stBufExtraConf, pstFrameData->phyAddr[2], pstFrameData->u32Stride[2], 0x80808080);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFrameCfg->u16Width / 2;
            stFrameCfg1.u16Height = pstFrameCfg->u16Height / 2;
            stBufExtraConf.u16BufHAlignment = pstBufExtraConf->u16BufHAlignment / 2;
            stBufExtraConf.u16BufVAlignment = pstBufExtraConf->u16BufVAlignment / 2;
            MI_SYS_BUG_ON(1298, !stBufExtraConf.u16BufHAlignment);
            MI_SYS_BUG_ON(1299, !stBufExtraConf.u16BufVAlignment);
            _MI_SYS_Buf_ClearPadding(&stFrameCfg1, &stBufExtraConf, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);

            stFrameCfg2.u16Width = pstFrameCfg->u16Width / 2;
            stFrameCfg2.u16Height = pstFrameCfg->u16Height / 2;
            stBufExtraConf.u16BufHAlignment = pstBufExtraConf->u16BufHAlignment / 2;
            stBufExtraConf.u16BufVAlignment = pstBufExtraConf->u16BufVAlignment / 2;
            MI_SYS_BUG_ON(1307, !stBufExtraConf.u16BufHAlignment);
            MI_SYS_BUG_ON(1308, !stBufExtraConf.u16BufVAlignment);
            _MI_SYS_Buf_ClearPadding(&stFrameCfg2, &stBufExtraConf, pstFrameData->phyAddr[2], pstFrameData->u32Stride[2], 0x80808080);
            break;
        default:
            stFrameCfg0.u16Width = pstFrameData->u32Stride[0];
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
    }

    return MI_SUCCESS;
}
