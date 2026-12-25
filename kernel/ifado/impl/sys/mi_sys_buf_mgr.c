#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_inferGraph.h"
#include "../common/hal_common/mhal_common.h"
#include "hal_common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_modparam.h"
#include "mi_sys_dma.h"
#include "ms_msys.h"
#include "mi_sys_local.h"

#define _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_ 0x414c4c43

#define BUF_ALIGN(value, align) ((((value) + (align)-1) / (align)) * (align))
#define BUF_ALIGN_MASK(value, align) (((value) + (align)-1) & ~((align)-1))

#define _MI_SYS_BUF_MIN(a, b) ((MI_U32)(a) < (MI_U32)(b) ? (MI_U32)(a) : (MI_U32)(b))

extern CamOsMemCache_t g_miSysBufrefCachep;
extern CamOsMemCache_t g_miSysBufAllocationCachep;

static long unsigned int _MI_SYS_Buf_CalcFrameSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_BufFrameConfig_t stFrameConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo);

void generic_allocation_on_ref(struct MI_SYS_BufferAllocation_s *pstBufAllocation)
{
    int refCnt;

    MI_SYS_BUG_ON(45, !pstBufAllocation);
    MI_SYS_BUG_ON(46, pstBufAllocation->ops.OnRef != generic_allocation_on_ref);
    MI_SYS_BUG_ON(47, pstBufAllocation->u32MagicNumber != _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_);
    refCnt = CamOsAtomicIncReturn(&pstBufAllocation->ref_cnt);

    MI_SYS_BUG_ON(50, refCnt <= 0);
}

void generic_allocation_on_unref(struct MI_SYS_BufferAllocation_s *pstBufAllocation)
{
    int refCnt;

    MI_SYS_BUG_ON(56, !pstBufAllocation);
    MI_SYS_BUG_ON(57, pstBufAllocation->ops.OnUnref != generic_allocation_on_unref);
    MI_SYS_BUG_ON(58, pstBufAllocation->u32MagicNumber != _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_);

    refCnt = CamOsAtomicDecReturn(&pstBufAllocation->ref_cnt);

    MI_SYS_BUG_ON(62, refCnt < 0);
    if (refCnt == 0)
    {
        pstBufAllocation->ops.OnRelease(pstBufAllocation);
    }
}

void generic_allocation_init(MI_SYS_BufferAllocation_t *pstBufAllocation, buf_allocation_ops_t *ops)
{
    MI_SYS_BUG_ON(72, !pstBufAllocation);
    MI_SYS_BUG_ON(73, !ops);
    MI_SYS_BUG_ON(74, !ops->OnRef || !ops->OnUnref || !ops->OnRelease);

    pstBufAllocation->u32MagicNumber = _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_;
    pstBufAllocation->ops = *ops;
    CamOsAtomicSet(&pstBufAllocation->ref_cnt, 0);
}

MI_S32 generic_allocator_on_ref(struct mi_sys_Allocator_s *pstAllocator)
{
    int refCnt;

    MI_SYS_BUG_ON(84, !pstAllocator);
    MI_SYS_BUG_ON(85, !pstAllocator->ops || pstAllocator->ops->OnRef != generic_allocator_on_ref);

    refCnt = CamOsAtomicIncReturn(&pstAllocator->ref_cnt);

    MI_SYS_BUG_ON(89, refCnt <= 0);

    return MI_SUCCESS;
}

MI_S32 generic_allocator_on_unref(struct mi_sys_Allocator_s *pstAllocator)
{
    int refCnt;

    MI_SYS_BUG_ON(96, !pstAllocator);
    MI_SYS_BUG_ON(97, !pstAllocator->ops || (pstAllocator->ops->OnUnref != generic_allocator_on_unref));

    refCnt = CamOsAtomicDecReturn(&pstAllocator->ref_cnt);

    MI_SYS_BUG_ON(101, refCnt < 0);
    if (refCnt == 0)
    {
        pstAllocator->ops->OnRelease(pstAllocator);
    }

    return MI_SUCCESS;
}

void generic_allocator_init(mi_sys_Allocator_t *pstAllocator, buf_allocator_ops_t *ops)
{
    MI_SYS_BUG_ON(110, !pstAllocator);

    MI_SYS_BUG_ON(112, !ops || !ops->OnRef || !ops->OnUnref || !ops->OnRelease || !ops->alloc || !ops->suit_bufconfig);

    pstAllocator->u32MagicNumber = __MI_SYS_ALLOCATOR_MAGIC_NUM__;
    CAM_OS_INIT_LIST_HEAD(&pstAllocator->list);
    CamOsAtomicSet(&pstAllocator->ref_cnt, 0);
    pstAllocator->ops = ops;
}

void MI_SYS_Buf_MgrFillBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo, MI_PHY *phyaddr, MI_U8 u8AddrNum)
{
    MI_PHY addrCounter;

    MI_SYS_BUG_ON(133, !pstBufInfo);
    MI_SYS_BUG_ON(134, !pstBufConfig);
    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME || pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        MI_SYS_BUG_ON(138, !pstFrameDataInfo && pstBufConfig->bDirectBuf == FALSE);
    }

    CamOsMemset(pstBufInfo, 0, sizeof(*pstBufInfo));

    pstBufInfo->eBufType = pstBufConfig->eBufType;
    pstBufInfo->u64Pts = pstBufConfig->u64TargetPts;
    pstBufInfo->bEndOfStream = FALSE;
    pstBufInfo->bUsrBuf = FALSE;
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
            pstBufInfo->stFrameData.eTileMode = E_MI_SYS_FRAME_TILE_MODE_NONE;
            pstBufInfo->stFrameData.ePixelFormat = pstBufConfig->stFrameCfg.eFormat;
            pstBufInfo->stFrameData.eCompressMode = pstBufConfig->stFrameCfg.eCompressMode;
            pstBufInfo->stFrameData.eFrameScanMode = pstBufConfig->stFrameCfg.eFrameScanMode;
            pstBufInfo->stFrameData.eFieldType = E_MI_SYS_FIELDTYPE_NONE;
            pstBufInfo->stFrameData.ePhylayoutType = NORMAL_FRAME_DATA;
            pstBufInfo->stFrameData.u16Width = pstBufConfig->stFrameCfg.u16Width;
            pstBufInfo->stFrameData.u16Height = pstBufConfig->stFrameCfg.u16Height;

            for (i = 0; i < 3; i++)
            {
                pstBufInfo->stFrameData.phyAddr[i] = pstBufConfig->stFrameMetaCfg.phyAddr[i];
                pstBufInfo->stFrameData.p64VirAddr[i] = pstBufConfig->stFrameMetaCfg.p64VirAddr[i];
                pstBufInfo->stFrameData.u32Stride[i] = pstBufConfig->stFrameMetaCfg.u32Stride[i];
            }
            pstBufInfo->stFrameData.u32BufSize = pstBufConfig->stFrameMetaCfg.u32BufSize;

            pstBufInfo->stFrameData.stContentCropWindow.u16X = 0;
            pstBufInfo->stFrameData.stContentCropWindow.u16Y = 0;
            pstBufInfo->stFrameData.stContentCropWindow.u16Width = pstBufConfig->stFrameCfg.u16Width;
            pstBufInfo->stFrameData.stContentCropWindow.u16Height = pstBufConfig->stFrameCfg.u16Height;
        }
        else
        {
            pstBufInfo->stFrameData.eTileMode = E_MI_SYS_FRAME_TILE_MODE_NONE;
            pstBufInfo->stFrameData.ePixelFormat = pstBufConfig->stFrameCfg.eFormat;
            pstBufInfo->stFrameData.eCompressMode = pstBufConfig->stFrameCfg.eCompressMode;
            pstBufInfo->stFrameData.eFrameScanMode = pstBufConfig->stFrameCfg.eFrameScanMode;
            pstBufInfo->stFrameData.eFieldType = E_MI_SYS_FIELDTYPE_NONE;
            pstBufInfo->stFrameData.ePhylayoutType = NORMAL_FRAME_DATA;
            pstBufInfo->stFrameData.u16Width = pstBufConfig->stFrameCfg.u16Width;
            pstBufInfo->stFrameData.u16Height = pstBufConfig->stFrameCfg.u16Height;
            pstBufInfo->stFrameData.stContentCropWindow.u16X = 0;
            pstBufInfo->stFrameData.stContentCropWindow.u16Y = 0;
            pstBufInfo->stFrameData.stContentCropWindow.u16Width = pstBufConfig->stFrameCfg.u16Width;
            pstBufInfo->stFrameData.stContentCropWindow.u16Height = pstBufConfig->stFrameCfg.u16Height;

            for (i = 0; i < 3 && pstFrameDataInfo->u32Stride[i]; i++)
            {
                pstBufInfo->stFrameData.phyAddr[i] = phyaddr[0] + pstFrameDataInfo->u32PhyOffset[i];
                pstBufInfo->stFrameData.u32Stride[i] = pstFrameDataInfo->u32Stride[i];
            }
            pstBufInfo->stFrameData.u32BufSize = pstFrameDataInfo->u32BufSize;
        }

        addrCounter = pstBufInfo->stFrameData.phyAddr[0] + pstBufInfo->stFrameData.u32BufSize;
        pstBufInfo->stFrameData.u32MetaDataTypeMask = pstBufConfig->stFrameCfg.u32MetaDataTypeMask;
        for (i = 0; i < 4; i++)
        {
            if ((pstBufInfo->stFrameData.u32MetaDataTypeMask & (1 << i)) >> i)
            {
                pstBufInfo->stFrameData.phyMetaDataAddr[i] = addrCounter;
                addrCounter += pstBufConfig->stFrameCfg.u32MetaDataSize[i];
                pstBufInfo->stFrameData.u32MetaDataSize[i] = pstBufConfig->stFrameCfg.u32MetaDataSize[i];
            }
            else
            {
                pstBufInfo->stFrameData.phyMetaDataAddr[i] = 0;
                pstBufInfo->stFrameData.u32MetaDataSize[i] = 0;
            }
        }
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i, j;

        for (i = 0; i < u8AddrNum; i++)
        {
            pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].ePixelFormat =
                pstBufConfig->stMultiPlaneCfg.stFrameCfgs[i].eFormat;
            pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].eCompressMode =
                pstBufConfig->stMultiPlaneCfg.stFrameCfgs[i].eCompressMode;

            pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].u16Width =
                pstBufConfig->stMultiPlaneCfg.stFrameCfgs[i].u16Width;
            pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].u16Height =
                pstBufConfig->stMultiPlaneCfg.stFrameCfgs[i].u16Height;
            pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum = pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum;
            pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].u32BufSize = pstFrameDataInfo[i].u32BufSize;
            for (j = 0; j < 2 && pstFrameDataInfo[i].u32Stride[j]; j++)
            {
                pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].phyAddr[j] =
                    phyaddr[i] + pstFrameDataInfo[i].u32PhyOffset[j];
                pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].u16Stride[j] = pstFrameDataInfo[i].u32Stride[j];
            }
            pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].ePhySignalType = NORMAL_FRAME_DATA;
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
            pstBufInfo->stFbcData.u16RingBufStartLine = 0;
            pstBufInfo->stFbcData.u16RingBufEndLine = 0;
            pstBufInfo->stFbcData.u16RingHeapTotalLines = 0;
            pstBufInfo->stFbcData.phyAddr[0] = phyaddr[0];
            pstBufInfo->stFbcData.phyAddr[1] = phyaddr[0] + pstFrameDataInfo->u32PhyOffset[1];

            switch (pstBufConfig->stFbcCfg.ePixelFormat)
            {
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                    pstBufInfo->stFbcData.u32BufSize = pstFrameDataInfo->u32PhyOffset[1] * 3 / 2;
                    pstBufInfo->stFbcData.u32FbcTableSize[0] = (pstFrameDataInfo->u32BufSize - pstBufInfo->stFbcData.u32BufSize) * 4 / 5;
                    pstBufInfo->stFbcData.u32FbcTableSize[1] = (pstFrameDataInfo->u32BufSize - pstBufInfo->stFbcData.u32BufSize) / 5;
                    pstBufInfo->stFbcData.phyFbcTableAddr[0] = phyaddr[0] + pstBufInfo->stFbcData.u32BufSize;
                    pstBufInfo->stFbcData.phyFbcTableAddr[1] = pstBufInfo->stFbcData.phyFbcTableAddr[0] + pstBufInfo->stFbcData.u32FbcTableSize[0];
                    break;
                default:
                    DBG_WRN(295, "not support %d\n", pstBufConfig->stFbcCfg.ePixelFormat);
                    MI_SYS_BUG(296);
                    break;
            }

            for (i = 0; i < 2 && pstFrameDataInfo->u32Stride[i]; i++)
            {
                pstBufInfo->stFbcData.u32Stride[i] = pstFrameDataInfo->u32Stride[i];
            }
        }
        else
        {
            CamOsMemset(pstBufInfo, 0, sizeof(*pstBufInfo));
            pstBufInfo->eBufType = pstBufConfig->eBufType;
            pstBufInfo->u64Pts = pstBufConfig->u64TargetPts;
            memcpy(&pstBufInfo->stFbcData, &pstBufConfig->stFbcCfg, sizeof(MI_SYS_FbcData_t));
        }
    }
    else
    {
        MI_SYS_BUG(307);
    }
}

MI_BOOL MI_SYS_Buf_IsBufInfoMeetBufExtraConfigRequire(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstFrameBufExtraConfig)
{
    MI_BOOL ret = FALSE;

    if (!pstFrameBufExtraConfig)
    {
        return TRUE;
    }
    if (!pstFrameBufExtraConfig->u16BufHAlignment && !pstFrameBufExtraConfig->u16BufVAlignment)
    {
        ret = TRUE;
    }

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        if (pstFrameBufExtraConfig->u16BufHAlignment
            && pstBufConfig->stFrameCfg.u16Width % pstFrameBufExtraConfig->u16BufHAlignment == 0
            && pstFrameBufExtraConfig->u16BufVAlignment
            && pstBufConfig->stFrameCfg.u16Height % pstFrameBufExtraConfig->u16BufVAlignment == 0)
        {
            ret = TRUE;
        }
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        if (pstFrameBufExtraConfig->u16BufHAlignment
            && pstBufConfig->stFbcCfg.u16Width % pstFrameBufExtraConfig->u16BufHAlignment == 0
            && pstFrameBufExtraConfig->u16BufVAlignment
            && pstBufConfig->stFbcCfg.u16Height % pstFrameBufExtraConfig->u16BufVAlignment == 0)
        {
            ret = TRUE;
        }
    }
    else
    {
        ret = FALSE;
    }

    return ret;
}

MI_SYS_Buf_Ref_t *MI_SYS_Buf_CreateBufref(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U16 u16ChnId, MI_SYS_Buf_ParaInfo_t *pstBufParaInfo)
{
    MI_SYS_Buf_Ref_t *pstBufRef;

    MI_SYS_BUG_ON(356, !pstBufAllocation);
    MI_SYS_BUG_ON(357, !pstBufConfig);

    pstBufRef = CamOsMemCacheAlloc(&g_miSysBufrefCachep);
    if (!pstBufRef)
    {
        DBG_ERR(362, "Create BufRef Faild\n");
        return NULL;
    }

    CamOsMemset(pstBufRef, 0, sizeof(*pstBufRef));
    CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);

    pstBufRef->onRelCB = onRelCB;
    pstBufRef->pCBData = pCBData;
    pstBufRef->pstBufAllocation = pstBufAllocation;
    pstBufRef->u32MagicNumber = __MI_SYS_BUF_REF_MAGIC_NUM__;
    pstBufRef->u16ChannelId = u16ChnId;
    CamOsMemcpy(&pstBufRef->bufinfo, &pstBufAllocation->stBufInfo, sizeof(MI_SYS_BufInfo_t));
    pstBufAllocation->ops.OnRef(pstBufAllocation);

    if (pstBufParaInfo)
    {
        CamOsAtomicIncReturn(&pstBufParaInfo->RefCnt);
        pstBufRef->pstBufParaInfo = pstBufParaInfo;
    }

    return pstBufRef;
}

static void generic_allocation_on_release(struct MI_SYS_BufferAllocation_s *pstBufAllocation)
{
    CamOsMemCacheFree(&g_miSysBufAllocationCachep, pstBufAllocation);
}

static buf_allocation_ops_t g_stGenericAllocationOps = {
    .OnRef = generic_allocation_on_ref,
    .OnUnref = generic_allocation_on_unref,
    .OnRelease = generic_allocation_on_release,
};

MI_SYS_Buf_Ref_t *MI_SYS_Buf_CreateRealtimeBufref(MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U16 u16ChnId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_ParaInfo_t *pstBufParaInfo)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_BufferAllocation_t *pstBufAllocation;

    MI_SYS_BUG_ON(403, !pstBufConfig);
    MI_SYS_BUG_ON(404, !pstBufExtraConf);

    MI_SYS_BUG_ON(406, pstBufConfig->eBufType != E_MI_SYS_BUFDATA_FRAME && pstBufConfig->eBufType != E_MI_SYS_BUFDATA_MULTIPLANE);

    pstBufRef = CamOsMemCacheAlloc(&g_miSysBufrefCachep);
    if (!pstBufRef)
    {
        return NULL;
    }

    pstBufAllocation = CamOsMemCacheAlloc(&g_miSysBufAllocationCachep);
    if (!pstBufAllocation)
    {
        CamOsMemCacheFree(&g_miSysBufrefCachep, pstBufRef);
        return NULL;
    }
    CamOsMemset(pstBufAllocation, 0, sizeof(*pstBufAllocation));
    generic_allocation_init(pstBufAllocation, &g_stGenericAllocationOps);
    pstBufAllocation->ops.OnRef(pstBufAllocation);

    CamOsMemset(pstBufRef, 0, sizeof(*pstBufRef));
    CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);
    pstBufRef->u32MagicNumber = __MI_SYS_BUF_REF_MAGIC_NUM__;
    pstBufRef->onRelCB = onRelCB;
    pstBufRef->pCBData = pCBData;
    pstBufRef->pstBufAllocation = pstBufAllocation;
    pstBufRef->u16ChannelId = u16ChnId;
    pstBufRef->bufinfo.u64Pts = pstBufConfig->u64TargetPts;

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_SYS_Buf_FrameSpecial_t stFrameDataInfo;

        if (!_MI_SYS_Buf_CalcFrameSize(pstBufConfig, pstBufConfig->stFrameCfg, pstBufExtraConf, &stFrameDataInfo))
        {
            CamOsMemCacheFree(&g_miSysBufAllocationCachep, pstBufAllocation);
            CamOsMemCacheFree(&g_miSysBufrefCachep, pstBufRef);
            return NULL;
        }
        pstBufRef->bufinfo.eBufType = E_MI_SYS_BUFDATA_FRAME;
        pstBufRef->bufinfo.stFrameData.eTileMode = E_MI_SYS_FRAME_TILE_MODE_NONE;
        pstBufRef->bufinfo.stFrameData.ePixelFormat = pstBufConfig->stFrameCfg.eFormat;
        pstBufRef->bufinfo.stFrameData.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
        pstBufRef->bufinfo.stFrameData.eFrameScanMode = pstBufConfig->stFrameCfg.eFrameScanMode;
        pstBufRef->bufinfo.stFrameData.eFieldType = E_MI_SYS_FIELDTYPE_NONE;
        pstBufRef->bufinfo.stFrameData.ePhylayoutType = REALTIME_FRAME_DATA;
        pstBufRef->bufinfo.stFrameData.u16Width = pstBufConfig->stFrameCfg.u16Width;
        pstBufRef->bufinfo.stFrameData.u16Height = pstBufConfig->stFrameCfg.u16Height;
        pstBufRef->bufinfo.stFrameData.p64VirAddr[0] = MI_SYS_REALTIME_MAGIC_PADDR;
        pstBufRef->bufinfo.stFrameData.p64VirAddr[1] = MI_SYS_REALTIME_MAGIC_PADDR;
        pstBufRef->bufinfo.stFrameData.p64VirAddr[2] = MI_SYS_REALTIME_MAGIC_PADDR;
        pstBufRef->bufinfo.stFrameData.phyAddr[0] = MI_SYS_REALTIME_MAGIC_PADDR;
        pstBufRef->bufinfo.stFrameData.phyAddr[1] = MI_SYS_REALTIME_MAGIC_PADDR;
        pstBufRef->bufinfo.stFrameData.phyAddr[2] = MI_SYS_REALTIME_MAGIC_PADDR;
        pstBufRef->bufinfo.stFrameData.u32Stride[0] = stFrameDataInfo.u32Stride[0];
        pstBufRef->bufinfo.stFrameData.u32Stride[1] = stFrameDataInfo.u32Stride[1];
        pstBufRef->bufinfo.stFrameData.u32Stride[2] = stFrameDataInfo.u32Stride[2];
        pstBufRef->bufinfo.stFrameData.u32BufSize = 0;
        pstBufRef->bufinfo.stFrameData.u16RingBufRealTotalHeight = 0;

        pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16X = 0;
        pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16Y = 0;
        pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16Height = pstBufConfig->stFrameCfg.u16Height;
        pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16Width = pstBufConfig->stFrameCfg.u16Width;
        pstBufRef->bufinfo.stFrameData.u32MetaDataTypeMask = pstBufConfig->stFrameCfg.u32MetaDataTypeMask;
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;

        if (pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum > MI_SYS_MAX_SUB_PLANE_CNT)
        {
            CamOsMemCacheFree(&g_miSysBufAllocationCachep, pstBufAllocation);
            CamOsMemCacheFree(&g_miSysBufrefCachep, pstBufRef);
            return NULL;
        }
        pstBufRef->bufinfo.eBufType = E_MI_SYS_BUFDATA_MULTIPLANE;
        pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum = pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum;
        for (i = 0; i < pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum; i++)
        {
            MI_SYS_FrameDataSubPlane_t *pstSubPlane = &pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i];

            pstSubPlane->ePixelFormat = pstBufConfig->stMultiPlaneCfg.stFrameCfgs[i].eFormat;
            pstSubPlane->eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
            pstSubPlane->u64FrameId = i;
            pstSubPlane->u16Width = pstBufConfig->stMultiPlaneCfg.stFrameCfgs[i].u16Width;
            pstSubPlane->u16Height = pstBufConfig->stMultiPlaneCfg.stFrameCfgs[i].u16Height;
            pstSubPlane->p64VirAddr[0] = MI_SYS_REALTIME_MAGIC_PADDR;
            pstSubPlane->p64VirAddr[1] = MI_SYS_REALTIME_MAGIC_PADDR;
            pstSubPlane->phyAddr[0] = MI_SYS_REALTIME_MAGIC_PADDR;
            pstSubPlane->phyAddr[1] = MI_SYS_REALTIME_MAGIC_PADDR;
            pstSubPlane->u16Stride[0] = 0;
            pstSubPlane->u16Stride[1] = 0;
            pstSubPlane->u32BufSize = 0;
            pstSubPlane->ePhySignalType = REALTIME_FRAME_DATA;
        }
    }

    if (pstBufParaInfo)
    {
        CamOsAtomicIncReturn(&pstBufParaInfo->RefCnt);
        pstBufRef->pstBufParaInfo = pstBufParaInfo;
    }

    return pstBufRef;
}

MI_SYS_Buf_Ref_t *MI_SYS_Buf_CreateMetaBufref(MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U16 u16ChnId)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    void *pVirAddr;
    MI_PHY phyAddr;

    MI_SYS_BUG_ON(507, !pstBufConfig);
    MI_SYS_BUG_ON(508, pstBufConfig->eBufType != E_MI_SYS_BUFDATA_META);

    if (pstBufConfig->stMetaCfg.u32Size > 0x1000)
    {
        DBG_ERR(512, "stMetaCfg.u32Size is greater than PAGE_SIZE\n");
        return NULL;
    }

    pstBufRef = CamOsMemCacheAlloc(&g_miSysBufrefCachep);
    if (!pstBufRef)
    {
        return NULL;
    }

    pVirAddr = CamOsMemAlloc(pstBufConfig->stMetaCfg.u32Size);
    if (!pVirAddr)
    {
        CamOsMemCacheFree(&g_miSysBufrefCachep, pstBufRef);
        return NULL;
    }
    phyAddr = CamOsMemVirtToPhys(pVirAddr);

    CamOsMemset(pstBufRef, 0, sizeof(*pstBufRef));
    CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);
    pstBufRef->u32MagicNumber = __MI_SYS_BUF_REF_MAGIC_NUM__;
    pstBufRef->onRelCB = onRelCB;
    pstBufRef->pCBData = pCBData;
    pstBufRef->pstBufAllocation = NULL;
    pstBufRef->u16ChannelId = u16ChnId;
    pstBufRef->bufinfo.stMetaData.u32Size = pstBufConfig->stMetaCfg.u32Size;
    pstBufRef->bufinfo.stMetaData.pVirAddr = pVirAddr;
    pstBufRef->bufinfo.stMetaData.phyAddr = phyAddr;
    pstBufRef->bufinfo.eBufType = E_MI_SYS_BUFDATA_META;
    pstBufRef->bufinfo.u64Pts = pstBufConfig->u64TargetPts;
    DBG_INFO(544, "al:%p", pstBufRef->bufinfo.stMetaData.pVirAddr);

    return pstBufRef;
}

MI_S32 MI_SYS_Buf_MgrFillHwRingBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_PHY phyAddr, MI_U32 u32BufSize, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo)
{
    MI_SYS_BUG_ON(552, !pstBufConfig);
    MI_SYS_BUG_ON(553, !pstFrameDataInfo);

    CamOsMemset(pstBufInfo, 0, sizeof(*pstBufInfo));

    pstBufInfo->eBufType = pstBufConfig->eBufType;
    pstBufInfo->u64Pts = pstBufConfig->u64TargetPts;
    pstBufInfo->bEndOfStream = FALSE;
    pstBufInfo->bUsrBuf = FALSE;
    pstBufInfo->bCrcCheck = pstBufConfig->bCrcCheck;

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_U32 i;
        MI_U32 u32YSize;

        pstBufInfo->stFrameData.ePhylayoutType = RINGBUF_FRAME_DATA;
        pstBufInfo->stFrameData.eTileMode = E_MI_SYS_FRAME_TILE_MODE_NONE;
        pstBufInfo->stFrameData.ePixelFormat = pstBufConfig->stFrameCfg.eFormat;
        pstBufInfo->stFrameData.eCompressMode = pstBufConfig->stFrameCfg.eCompressMode;
        pstBufInfo->stFrameData.eFrameScanMode = pstBufConfig->stFrameCfg.eFrameScanMode;
        pstBufInfo->stFrameData.u16Width = pstBufConfig->stFrameCfg.u16Width;
        pstBufInfo->stFrameData.u16Height = pstBufConfig->stFrameCfg.u16Height;
        pstBufInfo->stFrameData.u32BufSize = u32BufSize;
        pstBufInfo->stFrameData.u16RingBufRealTotalHeight = 0;

        u32YSize = u32BufSize * 2 / 3;
        u32YSize = BUF_ALIGN(u32YSize, pstFrameDataInfo->u32Stride[0]);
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
        pstBufInfo->stFbcData.u16RingBufStartLine = 0;
        pstBufInfo->stFbcData.u16RingBufEndLine = 0;
        pstBufInfo->stFbcData.u16RingHeapTotalLines = 0;
        pstBufInfo->stFbcData.phyAddr[0] = phyAddr;
        pstBufInfo->stFbcData.phyAddr[1] = phyAddr + pstFrameDataInfo->u32PhyOffset[1];

        switch (pstBufConfig->stFbcCfg.ePixelFormat)
        {
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                pstBufInfo->stFbcData.u32BufSize = pstFrameDataInfo->u32PhyOffset[1] * 3 / 2;
                pstBufInfo->stFbcData.phyFbcTableAddr[0] = phyAddr + pstBufInfo->stFbcData.u32BufSize;
                pstBufInfo->stFbcData.u32FbcTableSize[0] = (u32BufSize - pstBufInfo->stFbcData.u32BufSize) * 4 / 5;
                pstBufInfo->stFbcData.phyFbcTableAddr[1] = pstBufInfo->stFbcData.phyFbcTableAddr[0] + pstBufInfo->stFbcData.u32FbcTableSize[0];
                pstBufInfo->stFbcData.u32FbcTableSize[1] = (u32BufSize - pstBufInfo->stFbcData.u32BufSize) / 5;
                break;
            default:
                DBG_WRN(617, "not support %d\n", pstBufConfig->stFbcCfg.ePixelFormat);
                MI_SYS_BUG(618);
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
    MI_SYS_BUG_ON(632, !CAM_OS_LIST_EMPTY(&pstBufRef->list));
    MI_SYS_BUG_ON(633, pstBufRef->u32MagicNumber != __MI_SYS_BUF_REF_MAGIC_NUM__);

    if (pstBufRef->onRelCB)
    {
        pstBufRef->onRelCB(pstBufRef, pstBufRef->pCBData);
    }
    if (pstBufRef->pstBufAllocation)
    {
        pstBufRef->pstBufAllocation->ops.OnUnref(pstBufRef->pstBufAllocation);
    }

    if (pstBufRef->pstBufParaInfo && !CamOsAtomicDecReturn(&pstBufRef->pstBufParaInfo->RefCnt))
    {
        CamOsRwsemDeinit(&pstBufRef->pstBufParaInfo->RwSem);
        CamOsMemRelease(pstBufRef->pstBufParaInfo);
    }

    CamOsMemCacheFree(&g_miSysBufrefCachep, pstBufRef);
}

MI_SYS_Buf_Ref_t *MI_SYS_Buf_DupBufref(MI_SYS_Buf_Ref_t *pstBufRef, OnBufRefRelFunc onRelCB, void *pCBData, MI_U16 u16ChnId)
{
    MI_SYS_Buf_Ref_t *pstDuppedBufRef;

    MI_SYS_BUG_ON(656, NULL == pstBufRef);

    pstDuppedBufRef = CamOsMemCacheAlloc(&g_miSysBufrefCachep);
    if (!pstDuppedBufRef)
    {
        DBG_ERR(661, " fail\n");
        return NULL;
    }
    CamOsMemcpy(pstDuppedBufRef, pstBufRef, sizeof(*pstDuppedBufRef));
    CAM_OS_INIT_LIST_HEAD(&pstDuppedBufRef->list);

    pstDuppedBufRef->onRelCB = onRelCB;
    pstDuppedBufRef->pCBData = pCBData;
    pstDuppedBufRef->u16ChannelId = u16ChnId;
    pstDuppedBufRef->pstSrcBufRef = pstBufRef;

    if (pstDuppedBufRef->pstBufAllocation)
    {
        pstDuppedBufRef->pstBufAllocation->ops.OnRef(pstDuppedBufRef->pstBufAllocation);
    }
    else
    {
        MI_SYS_BUG_ON(682, pstBufRef->bufinfo.eBufType != E_MI_SYS_BUFDATA_MULTIPLANE && pstBufRef->bufinfo.eBufType != E_MI_SYS_BUFDATA_META
                               && (pstBufRef->bufinfo.eBufType != E_MI_SYS_BUFDATA_FRAME || pstBufRef->bufinfo.stFrameData.ePhylayoutType != REALTIME_FRAME_DATA
                                   || pstBufRef->bufinfo.stFrameData.p64VirAddr[0] != MI_SYS_REALTIME_MAGIC_PADDR));
    }

    if (pstDuppedBufRef->pstBufParaInfo)
    {
        CamOsAtomicIncReturn(&pstDuppedBufRef->pstBufParaInfo->RefCnt);
    }

    return pstDuppedBufRef;
}

void MI_SYS_Buf_InitBufQueue(MI_SYS_Buf_Queue_t *pstQueue, MI_ModuleId_e eModuleId, MI_SYS_QueueId_e eQueueId, unsigned char device_id, unsigned char channel_id, unsigned char pass_id, unsigned char port, unsigned char io)
{
    MI_SYS_BUG_ON(700, !pstQueue);
    CAM_OS_INIT_LIST_HEAD(&pstQueue->list);
    pstQueue->queue_buf_count = 0;
    CamOsMutexInit(&pstQueue->mtx);
    pstQueue->module_id = eModuleId;
    pstQueue->queue_id = eQueueId;
    CamOsConditionInit(&pstQueue->dump_buffer_wq);
}

void MI_SYS_Buf_DeinitBufQueue(MI_SYS_Buf_Queue_t *pstQueue)
{
    MI_SYS_BUG_ON(711, !pstQueue);
    CamOsConditionDeinit(&pstQueue->dump_buffer_wq);
    CamOsMutexDestroy(&pstQueue->mtx);
}

void MI_SYS_Buf_AddToQueueHead(MI_SYS_Buf_Ref_t *pstBufRef, MI_SYS_Buf_Queue_t *pstQueue)
{
    MI_SYS_BUG_ON(718, !pstQueue || !pstBufRef);

    MI_SYS_BUG_ON(720, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    MI_SYS_BUG_ON(723, !CAM_OS_LIST_EMPTY(&pstBufRef->list));
    CAM_OS_LIST_ADD(&pstBufRef->list, &pstQueue->list);

    pstBufRef->is_dumped = FALSE;
    pstQueue->dump_buffer_wq_cond = TRUE;
    pstQueue->queue_buf_count++;

    MI_SYS_BUG_ON(730, pstQueue->queue_buf_count <= 0);

    CamOsMutexUnlock(&pstQueue->mtx);
}

void MI_SYS_Buf_AddToQueueTail(MI_SYS_Buf_Ref_t *pstBufRef, MI_SYS_Buf_Queue_t *pstQueue)
{
    MI_SYS_BUG_ON(736, !pstQueue || !pstBufRef);

    MI_SYS_BUG_ON(738, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    MI_SYS_BUG_ON(741, !CAM_OS_LIST_EMPTY(&pstBufRef->list));
    CAM_OS_LIST_ADD_TAIL(&pstBufRef->list, &pstQueue->list);
    pstBufRef->is_dumped = FALSE;
    pstQueue->dump_buffer_wq_cond = TRUE;
    pstQueue->queue_buf_count++;
    MI_SYS_BUG_ON(746, pstQueue->queue_buf_count <= 0);

    CamOsMutexUnlock(&pstQueue->mtx);
}

MI_SYS_Buf_Ref_t *MI_SYS_Buf_RemoveFromQueueHead(MI_SYS_Buf_Queue_t *pstQueue)
{
    MI_SYS_Buf_Ref_t *pstBufRef = NULL;

    MI_SYS_BUG_ON(754, !pstQueue);

    MI_SYS_BUG_ON(756, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    if (CAM_OS_LIST_EMPTY(&pstQueue->list))
    {
        MI_SYS_BUG_ON(761, pstQueue->queue_buf_count != 0);
    }
    else
    {
        pstBufRef = CAM_OS_LIST_FIRST_ENTRY(&pstQueue->list, MI_SYS_Buf_Ref_t, list);
        CAM_OS_LIST_DEL(&pstBufRef->list);
        CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);

        MI_SYS_BUG_ON(769, pstQueue->queue_buf_count <= 0);
        pstQueue->queue_buf_count--;
    }

    CamOsMutexUnlock(&pstQueue->mtx);

    return pstBufRef;
}

MI_SYS_Buf_Ref_t *MI_SYS_Buf_RemoveFromQueueTail(MI_SYS_Buf_Queue_t *pstQueue)
{
    MI_SYS_Buf_Ref_t *pstBufRef = NULL;

    MI_SYS_BUG_ON(780, !pstQueue);

    MI_SYS_BUG_ON(782, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    if (CAM_OS_LIST_EMPTY(&pstQueue->list))
    {
        MI_SYS_BUG_ON(787, pstQueue->queue_buf_count != 0);
    }
    else
    {
        pstBufRef = CAM_OS_LIST_LAST_ENTRY(&pstQueue->list, MI_SYS_Buf_Ref_t, list);
        CAM_OS_LIST_DEL(&pstBufRef->list);
        CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);

        MI_SYS_BUG_ON(795, pstQueue->queue_buf_count <= 0);
        pstQueue->queue_buf_count--;
    }

    CamOsMutexUnlock(&pstQueue->mtx);

    return pstBufRef;
}

void MI_SYS_Buf_RemoveFromQueue(MI_SYS_Buf_Ref_t *pstBufRef, MI_SYS_Buf_Queue_t *pstQueue)
{
    int found = 0;
    struct CamOsListHead_t *pos;

    MI_SYS_BUG_ON(806, !pstQueue);
    MI_SYS_BUG_ON(807, !pstBufRef);

    MI_SYS_BUG_ON(809, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    CAM_OS_LIST_FOR_EACH(pos, &pstQueue->list)
    {
        if (pos == &pstBufRef->list)
        {
            found = 1;
            break;
        }
    }

    MI_SYS_BUG_ON(820, !found);
    MI_SYS_BUG_ON(821, pstQueue->queue_buf_count <= 0);
    pstQueue->queue_buf_count--;
    CAM_OS_LIST_DEL(&pstBufRef->list);
    CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);

    CamOsMutexUnlock(&pstQueue->mtx);
}

static long unsigned int _MI_SYS_Buf_CalcFrameSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_BufFrameConfig_t stFrameConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo)
{
    MI_U16 u16Width = stFrameConfig.u16Width;
    MI_U16 u16Height = stFrameConfig.u16Height;
    long unsigned int size = 0;

    MI_SYS_BUG_ON(840, !pstBufExtraConf);

    if (!u16Width || !u16Height)
    {
        DBG_ERR(843, "stFrameConfig u16Width:%d, u16Height:%d !\n", u16Width, u16Height);
        return 0;
    }

    CamOsMemset(pstFrameDataInfo, 0, sizeof(*pstFrameDataInfo));
    if (stFrameConfig.eFrameScanMode >= E_MI_SYS_FRAME_SCAN_MODE_MAX)
    {
        DBG_ERR(854, "eFrameScanMode %d err\n", stFrameConfig.eFrameScanMode);
        return 0;
    }
    if (stFrameConfig.eCompressMode >= E_MI_SYS_COMPRESS_MODE_BUTT)
    {
        DBG_ERR(861, "eCompressMode %d err\n", stFrameConfig.eCompressMode);
        return 0;
    }

    if (E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == stFrameConfig.eFormat
        || E_MI_SYS_PIXEL_FRAME_YUV422_UYVY == stFrameConfig.eFormat
        || E_MI_SYS_PIXEL_FRAME_YUV422_YVYU == stFrameConfig.eFormat
        || E_MI_SYS_PIXEL_FRAME_YUV422_VYUY == stFrameConfig.eFormat)
    {
        u16Width = CAM_OS_ALIGN_UP(u16Width, 2);

        size = BUF_ALIGN(u16Width * 2U, pstBufExtraConf->u16BufHAlignment);
        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
        if (stFrameConfig.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
        {
            size = (size + 63) / 64 * 48;
            size = BUF_ALIGN(size, pstBufExtraConf->u16BufCompressAlignment);
            pstFrameDataInfo->u32Stride[0] = size;
            size = size * u16Height;
        }
        else if (stFrameConfig.eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC0)
        {
            MI_U32 u32AlignWidth = CAM_OS_ALIGN_UP(u16Width, 8);

            size = CAM_OS_ALIGN_UP(BUF_ALIGN(u32AlignWidth, 6) / 6, 16) * 6;
            pstFrameDataInfo->u32Stride[0] = size;
            size = BUF_ALIGN(u32AlignWidth * u16Height + 96, size);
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
        size = BUF_ALIGN(u16Width * 4U, pstBufExtraConf->u16BufHAlignment);
        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_RGB888 == stFrameConfig.eFormat || E_MI_SYS_PIXEL_FRAME_BGR888 == stFrameConfig.eFormat)
    {
        size = BUF_ALIGN(u16Width * 3U, pstBufExtraConf->u16BufHAlignment);
        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_RGB565 == stFrameConfig.eFormat
             || E_MI_SYS_PIXEL_FRAME_ARGB1555 == stFrameConfig.eFormat
             || E_MI_SYS_PIXEL_FRAME_ARGB4444 == stFrameConfig.eFormat)
    {
        size = BUF_ALIGN(u16Width * 2U, pstBufExtraConf->u16BufHAlignment);
        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_I2 == stFrameConfig.eFormat)
    {
        size = (u16Width + 3U) / 4;

        size = BUF_ALIGN(size, pstBufExtraConf->u16BufHAlignment);
        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_I4 == stFrameConfig.eFormat)
    {
        size = (u16Width + 1U) / 2;

        size = BUF_ALIGN(size, pstBufExtraConf->u16BufHAlignment);
        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_I8 == stFrameConfig.eFormat)
    {
        size = BUF_ALIGN(u16Width, pstBufExtraConf->u16BufHAlignment);
        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 == stFrameConfig.eFormat)
    {
        size = BUF_ALIGN(u16Width, pstBufExtraConf->u16BufHAlignment);
        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        pstFrameDataInfo->u32Stride[1] = size;
        pstFrameDataInfo->u32PhyOffset[1] = size * u16Height;
        size = pstFrameDataInfo->u32PhyOffset[1] * 2;
    }
    else if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 == stFrameConfig.eFormat
             || E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 == stFrameConfig.eFormat
             || E_MI_SYS_PIXEL_FRAME_GRAY8 == stFrameConfig.eFormat)
    {
        u16Height = CAM_OS_ALIGN_UP(u16Height, 2);
        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);

        size = BUF_ALIGN(u16Width, pstBufExtraConf->u16BufHAlignment);

        if (stFrameConfig.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
        {
            size = (size + 63) / 64 * 48;
            size = BUF_ALIGN(size, pstBufExtraConf->u16BufCompressAlignment);
        }
        else if (stFrameConfig.eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            size = CAM_OS_ALIGN_UP(size, 128);
            u16Height = CAM_OS_ALIGN_UP(u16Height, 8);
        }

        pstFrameDataInfo->u32Stride[0] = size;
        pstFrameDataInfo->u32Stride[1] = size;
        pstFrameDataInfo->u32PhyOffset[1] = size * u16Height;

        size = size * (u16Height + BUF_ALIGN(u16Height / 2, pstBufExtraConf->u16BufChromaAlignment));
    }
    else if (E_MI_SYS_PIXEL_FRAME_YUV_TILE_420 == stFrameConfig.eFormat)
    {
        size = BUF_ALIGN(u16Width * 3 / 2, pstBufExtraConf->u16BufHAlignment);
        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR == stFrameConfig.eFormat)
    {
        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
        u16Width = CAM_OS_ALIGN_UP(u16Width, 2);
        size = BUF_ALIGN(u16Width, pstBufExtraConf->u16BufHAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        pstFrameDataInfo->u32Stride[1] = size / 2;
        pstFrameDataInfo->u32Stride[2] = pstFrameDataInfo->u32Stride[1];
        pstFrameDataInfo->u32PhyOffset[1] = size * u16Height;
        pstFrameDataInfo->u32PhyOffset[2] = pstFrameDataInfo->u32PhyOffset[1] + pstFrameDataInfo->u32PhyOffset[1] / 2;

        size = size * (u16Height + BUF_ALIGN(u16Height, pstBufExtraConf->u16BufChromaAlignment));
    }
    else if (E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR == stFrameConfig.eFormat)
    {
        u16Height = CAM_OS_ALIGN_UP(u16Height, 2);
        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
        u16Width = CAM_OS_ALIGN_UP(u16Width, 2);
        size = BUF_ALIGN(u16Width, pstBufExtraConf->u16BufHAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        pstFrameDataInfo->u32Stride[1] = size / 2;
        pstFrameDataInfo->u32Stride[2] = pstFrameDataInfo->u32Stride[1];
        pstFrameDataInfo->u32PhyOffset[1] = size * u16Height;
        pstFrameDataInfo->u32PhyOffset[2] = pstFrameDataInfo->u32PhyOffset[1] + pstFrameDataInfo->u32PhyOffset[1] / 4;

        size = size * (u16Height + BUF_ALIGN(u16Height / 2, pstBufExtraConf->u16BufChromaAlignment));
    }
    else if (E_MI_SYS_PIXEL_FRAME_FBC_420 == stFrameConfig.eFormat)
    {
        u16Height = CAM_OS_ALIGN_UP(u16Height, 2);
        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);

        size = BUF_ALIGN(u16Width, pstBufExtraConf->u16BufHAlignment);

        pstFrameDataInfo->u32Stride[0] = size;
        pstFrameDataInfo->u32Stride[1] = size;
        pstFrameDataInfo->u32PhyOffset[1] = size * u16Height;

        size = (size + BUF_ALIGN(size / 2, pstBufExtraConf->u16BufChromaAlignment)) * u16Height;
    }
    else if (stFrameConfig.eFormat >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_8BPP, E_MI_SYS_PIXEL_BAYERID_RG)
             && stFrameConfig.eFormat <= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_8BPP, E_MI_SYS_PIXEL_RGBIR_I1))
    {
        MI_U8 denomt = 16;

        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
        size = _MI_SYS_BUF_MIN(((u16Width + denomt - 1) / denomt) * 16, 0xFFF0);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (stFrameConfig.eFormat >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, E_MI_SYS_PIXEL_BAYERID_RG)
             && stFrameConfig.eFormat <= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, E_MI_SYS_PIXEL_RGBIR_I1))
    {
        if (stFrameConfig.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
        {
            u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
            size = BUF_ALIGN(u16Width, pstBufExtraConf->u16BufHAlignment);
            pstFrameDataInfo->u32Stride[0] = size;
            size = size * u16Height;
        }
        else
        {
            MI_U8 denomt = 64;

            u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
            size = _MI_SYS_BUF_MIN(((u16Width + denomt - 1) / denomt) * 80, 0xFFF0);
            pstFrameDataInfo->u32Stride[0] = size;
            size = size * u16Height;
        }
    }
    else if (stFrameConfig.eFormat >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_12BPP, E_MI_SYS_PIXEL_BAYERID_RG)
             && stFrameConfig.eFormat <= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_12BPP, E_MI_SYS_PIXEL_RGBIR_I1))
    {
        if (stFrameConfig.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
        {
            u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
            size = BUF_ALIGN(u16Width, pstBufExtraConf->u16BufHAlignment);
            pstFrameDataInfo->u32Stride[0] = size;
            size = size * u16Height;
        }
        else
        {
            MI_U8 denomt = 32;

            u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
            size = _MI_SYS_BUF_MIN(((u16Width + denomt - 1) / denomt) * 48, 0xFFF0);
            pstFrameDataInfo->u32Stride[0] = size;
            size = size * u16Height;
        }
    }
    else if (stFrameConfig.eFormat >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_14BPP, E_MI_SYS_PIXEL_BAYERID_RG)
             && stFrameConfig.eFormat <= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_16BPP, E_MI_SYS_PIXEL_RGBIR_I1))
    {
        MI_U8 denomt = 8;

        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
        size = _MI_SYS_BUF_MIN(((u16Width + denomt - 1) / denomt) * 16, 0xFFF0);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else
    {
        DBG_ERR(1134, "pixel format %d err\n", stFrameConfig.eFormat);
        return 0;
    }

    if (!size || (MI_U64)pstFrameDataInfo->u32Stride[0] * u16Height * 2 > 0xffffffffULL)
    {
        DBG_ERR(1138, "stFrameConfig u16Width:%d, u16Height:%d !\n", stFrameConfig.u16Width, stFrameConfig.u16Height);
        return 0;
    }

    if (pstBufConfig->bCrcCheck)
    {
        MI_U32 u32LumaSize, u32ChromaSize;

        if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 == stFrameConfig.eFormat
            || E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 == stFrameConfig.eFormat
            || E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 == stFrameConfig.eFormat
            || E_MI_SYS_PIXEL_FRAME_GRAY8 == stFrameConfig.eFormat
            || E_MI_SYS_PIXEL_FRAME_FBC_420 == stFrameConfig.eFormat)
        {
            u32LumaSize = CAM_OS_ALIGN_UP(pstFrameDataInfo->u32PhyOffset[1], 8);
            u32ChromaSize = CAM_OS_ALIGN_UP(size - pstFrameDataInfo->u32PhyOffset[1], 8);
            pstFrameDataInfo->u32PhyOffset[1] = u32LumaSize + 16;
            size = pstFrameDataInfo->u32PhyOffset[1] + u32ChromaSize + 16;
        }
        else if (E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR == stFrameConfig.eFormat
                 || E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR == stFrameConfig.eFormat)
        {
            u32LumaSize = CAM_OS_ALIGN_UP(pstFrameDataInfo->u32PhyOffset[1], 8);
            u32ChromaSize = CAM_OS_ALIGN_UP(pstFrameDataInfo->u32PhyOffset[2] - pstFrameDataInfo->u32PhyOffset[1], 8);
            size = CAM_OS_ALIGN_UP(size - pstFrameDataInfo->u32PhyOffset[2], 8);
            pstFrameDataInfo->u32PhyOffset[1] = u32LumaSize + 16;
            pstFrameDataInfo->u32PhyOffset[2] = pstFrameDataInfo->u32PhyOffset[1] + u32ChromaSize + 16;
            size = pstFrameDataInfo->u32PhyOffset[2] + size + 16;
        }
        else
        {
            size = CAM_OS_ALIGN_UP(size, 8) + 16;
        }
    }

    size += pstBufExtraConf->u16BufExtraSize;
    pstFrameDataInfo->u32BufSize = size;

    if (stFrameConfig.u32MetaDataTypeMask)
    {
        int i;

        for (i = 0; i < 4; i++)
        {
            if ((stFrameConfig.u32MetaDataTypeMask & (1 << i)) >> i)
            {
                if (!stFrameConfig.u32MetaDataSize[i])
                {
                    DBG_ERR(1187, "u32MetaDataSize[%d] is 0", i);
                }
                if (size + stFrameConfig.u32MetaDataSize[i] < size)
                {
                    DBG_ERR(1187, "u32MetaDataSize[%d] is %u", i, stFrameConfig.u32MetaDataSize[i]);
                    return 0;
                }
                size += stFrameConfig.u32MetaDataSize[i];
            }
        }
    }
    return size;
}

static MI_S32 _MI_SYS_Buf_CalcIfcFrameSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo)
{
    MI_U16 u16Height = pstBufConfig->stFbcCfg.u16Height;
    MI_U16 u16Width = pstBufConfig->stFbcCfg.u16Width;
    MI_U8 u8Ratio = 1;
    MI_U32 u32YSize = 0, u32UvSize = 0, u32YHeadSize = 0, u32UvHeadSize = 0, u32BufSize;

    CamOsMemset(pstFrameDataInfo, 0, sizeof(*pstFrameDataInfo));

    switch (pstBufConfig->stFbcCfg.ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            u16Height = CAM_OS_ALIGN_UP(u16Height, 32);
            u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
            u16Width = CAM_OS_ALIGN_UP(u16Width, 32);
            u16Width = BUF_ALIGN(u16Width, pstBufExtraConf->u16BufHAlignment);

            if (pstBufConfig->stFbcCfg.u16RingHeapTotalLines && pstBufConfig->stFbcCfg.u16RingHeapTotalLines < pstBufConfig->stFbcCfg.u16Height)
            {
                u8Ratio = (pstBufConfig->stFbcCfg.u16Height > pstBufConfig->stFbcCfg.u16RingHeapTotalLines * 4) ? 4 : 1;
                u32UvSize = BUF_ALIGN_MASK((((u16Width + 127) / 128) * ((u16Height + 7) / 8)) << 10 >> 10 << 9, (MI_U32)(u8Ratio == 4 ? 4 : pstBufConfig->stFbcCfg.u16Height))
                            / (u8Ratio == 4 ? 4 : pstBufConfig->stFbcCfg.u16Height) * (u8Ratio == 4 ? 1 : pstBufConfig->stFbcCfg.u16RingHeapTotalLines);
                u32UvSize = CAM_OS_ALIGN_UP(u32UvSize, 16);
                u32YSize = u32UvSize * 2;
                u32UvHeadSize = BUF_ALIGN_MASK((((u16Width + 127) / 128) * ((u16Height + 7) / 8) << 14) / 1024, (MI_U32)(u8Ratio == 4 ? 4 : pstBufConfig->stFbcCfg.u16Height)) * 2
                                / (u8Ratio == 4 ? 4 : pstBufConfig->stFbcCfg.u16Height) * (u8Ratio == 4 ? 1 : pstBufConfig->stFbcCfg.u16RingHeapTotalLines);
                u32UvHeadSize = CAM_OS_ALIGN_UP(u32UvHeadSize, 16);
                u32YHeadSize = u32UvHeadSize * 4;
            }
            else
            {
                u32UvSize = (((u16Width + 127) / 128) * ((u16Height + 7) / 8)) << 10 >> 10 << 9;
                u32YSize = u32UvSize * 2;
                u32YHeadSize = ((((u16Width + 127) / 128) * ((u16Height + 7) / 8)) << 14) / 256;
                u32UvHeadSize = ((((u16Width + 127) / 128) * ((u16Height + 7) / 8)) << 14) / 1024;
            }
            pstFrameDataInfo->u32Stride[0] = u16Width;
            pstFrameDataInfo->u32Stride[1] = u16Width;
            pstFrameDataInfo->u32PhyOffset[1] = u32YSize;
            break;
        default:
            DBG_WRN(1252, "not support %d\n", pstBufConfig->stFbcCfg.ePixelFormat);
            return 0;
    }

    u32BufSize = u32YSize + u32UvSize + u32YHeadSize + u32UvHeadSize;
    pstFrameDataInfo->u32BufSize = u32BufSize;

    return u32BufSize;
}

long unsigned int MI_SYS_Buf_MgrGetSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo, MI_U8 u8FrameCnt)
{
    long unsigned int sizeToAlloc = 0;

    MI_SYS_BUG_ON(1275, !pstBufConfig);
    MI_SYS_BUG_ON(1276, !pstBufExtraConf);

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
        MI_SYS_BUG_ON(1291, u8FrameCnt >= MI_SYS_MAX_SUB_PLANE_CNT);
        sizeToAlloc = _MI_SYS_Buf_CalcFrameSize(pstBufConfig, pstBufConfig->stMultiPlaneCfg.stFrameCfgs[u8FrameCnt], pstBufExtraConf, pstFrameDataInfo);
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
    else
    {
        DBG_ERR(1308, "eBufType:%d not error !\n", pstBufConfig->eBufType);
        return 0;
    }

    if (!sizeToAlloc)
    {
        DBG_ERR(1314, "sizeToAlloc:%d !\n", sizeToAlloc);
    }

    return BUF_ALIGN(sizeToAlloc, CamOsGetCacheLineSize());
}

MI_U32 MI_SYS_GetFrameBufSize(MI_SYS_BufFrameConfig_t *pstFrameConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo, MI_BOOL bCrcCheck)
{
    MI_SYS_BufConf_t stBufConfig;
    MI_U32 u32Size;

    MI_SYS_BUG_ON(1325, !pstFrameConfig);
    MI_SYS_BUG_ON(1326, !pstBufExtraConf);
    MI_SYS_BUG_ON(1327, !pstFrameDataInfo);

    stBufConfig.bCrcCheck = bCrcCheck;
    u32Size = _MI_SYS_Buf_CalcFrameSize(&stBufConfig, *pstFrameConfig, pstBufExtraConf, pstFrameDataInfo);
    return BUF_ALIGN(u32Size, CamOsGetCacheLineSize());
}

static void _MI_SYS_Buf_ClearPadding(MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_PHY u64PHYADDR, MI_U32 u32Stride, MI_U32 color)
{
    MI_U32 u32XEnd = 0;
    MI_U32 u32YEnd = 0;
    MI_S32 ret = 0;
    MSYS_DMA_FILL_BILT stFillBlitConfig;

    u32XEnd = BUF_ALIGN(pstFrameCfg->u16Width, pstBufExtraConf->u16BufHAlignment);
    u32YEnd = BUF_ALIGN(pstFrameCfg->u16Height, pstBufExtraConf->u16BufVAlignment);

    if (pstBufExtraConf->bClearPadding >> 4)
    {
        u32XEnd = _MI_SYS_BUF_MIN(u32XEnd, u32Stride);
        if (u32XEnd && u32YEnd)
        {
            MI_SYS_Dma_MemsetPa(u64PHYADDR, color, u32XEnd * u32YEnd);
            DBG_INFO(1354, "MemsetPa:(%llx 0x%x %u %u)\n", u64PHYADDR, color, u32XEnd, u32YEnd);
        }
    }
    else
    {
        if (pstFrameCfg->u16Width < u32Stride)
        {
            u32XEnd = _MI_SYS_BUF_MIN(u32XEnd, u32Stride);
            if (pstFrameCfg->u16Width < u32XEnd)
            {
                CamOsMemset(&stFillBlitConfig, 0, sizeof(stFillBlitConfig));
                stFillBlitConfig.phyaddr = u64PHYADDR + pstFrameCfg->u16Width;
                stFillBlitConfig.width_dst = u32XEnd - pstFrameCfg->u16Width;
                stFillBlitConfig.lineofst_dst = u32Stride;
                stFillBlitConfig.length = stFillBlitConfig.width_dst * u32YEnd;
                stFillBlitConfig.pattern = color;
                DBG_INFO(1381, "phyaddr:%llx length:%d lineoffset_dst:%d width_dst:%d pattern:%d\n", stFillBlitConfig.phyaddr,
                         stFillBlitConfig.length, stFillBlitConfig.lineofst_dst, stFillBlitConfig.width_dst, stFillBlitConfig.pattern);
                ret = msys_dma_fill_lineoffset(&stFillBlitConfig);
                if (ret)
                {
                    DBG_ERR(1388, "Fail!");
                }
                DBG_INFO(1391, "MemsetPa:(%llx 0x%x %u %u)\n", u64PHYADDR, color, u32Stride, u32YEnd - pstFrameCfg->u16Height);
            }
        }

        if (u32Stride && u32YEnd != pstFrameCfg->u16Height)
        {
            MI_SYS_Dma_MemsetPa(u64PHYADDR + pstFrameCfg->u16Height * u32Stride, color, u32Stride * (u32YEnd - pstFrameCfg->u16Height));
            DBG_INFO(1401, "MemsetPa:(%llx 0x%x %u %u)\n", u64PHYADDR, color, u32Stride, u32YEnd - pstFrameCfg->u16Height);
        }
    }
}

MI_U32 MI_SYS_Buf_ClearFramebufPadingArea(MI_SYS_FrameData_t *pstFrameData, MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_BufFrameConfig_t stFrameCfg0, stFrameCfg1, stFrameCfg2;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

    MI_SYS_BUG_ON(1416, pstFrameData->u16Width != pstFrameCfg->u16Width);
    MI_SYS_BUG_ON(1417, pstFrameData->u16Height != pstFrameCfg->u16Height);
    MI_SYS_BUG_ON(1418, pstFrameData->ePixelFormat != pstFrameCfg->eFormat);
    MI_SYS_BUG_ON(1419, !pstBufExtraConf);

    if (pstFrameData->eTileMode != E_MI_SYS_FRAME_TILE_MODE_NONE)
    {
        return MI_ERR_SYS_FAILED;
    }

    CamOsMemcpy(&stFrameCfg0, pstFrameCfg, sizeof(stFrameCfg0));
    CamOsMemcpy(&stFrameCfg1, pstFrameCfg, sizeof(stFrameCfg1));
    CamOsMemcpy(&stFrameCfg2, pstFrameCfg, sizeof(stFrameCfg2));
    CamOsMemcpy(&stBufExtraConf, pstBufExtraConf, sizeof(stBufExtraConf));
    switch (pstFrameCfg->eFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 2;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_RGB101010:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 4;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB888:
        case E_MI_SYS_PIXEL_FRAME_BGR888:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 3;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 2;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFrameCfg->u16Width;
            stFrameCfg1.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg1, pstBufExtraConf, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        case E_MI_SYS_PIXEL_FRAME_GRAY8:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFrameCfg->u16Width;
            stFrameCfg1.u16Height = pstFrameCfg->u16Height / 2;
            if (pstBufExtraConf->u16BufVAlignment != pstBufExtraConf->u16BufChromaAlignment)
            {
                stBufExtraConf.u16BufVAlignment = pstBufExtraConf->u16BufVAlignment / 2;
            }
            else
            {
                stBufExtraConf.u16BufVAlignment = pstBufExtraConf->u16BufChromaAlignment;
            }
            _MI_SYS_Buf_ClearPadding(&stFrameCfg1, &stBufExtraConf, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFrameCfg->u16Width / 2;
            stFrameCfg1.u16Height = pstFrameCfg->u16Height;
            stBufExtraConf.u16BufHAlignment = pstBufExtraConf->u16BufHAlignment / 2;
            MI_SYS_BUG_ON(1496, !stBufExtraConf.u16BufHAlignment);
            _MI_SYS_Buf_ClearPadding(&stFrameCfg1, &stBufExtraConf, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);

            stFrameCfg2.u16Width = pstFrameCfg->u16Width / 2;
            stFrameCfg2.u16Height = pstFrameCfg->u16Height;
            stBufExtraConf.u16BufHAlignment = pstBufExtraConf->u16BufHAlignment / 2;
            MI_SYS_BUG_ON(1503, !stBufExtraConf.u16BufHAlignment);
            _MI_SYS_Buf_ClearPadding(&stFrameCfg2, &stBufExtraConf, pstFrameData->phyAddr[2], pstFrameData->u32Stride[2], 0x80808080);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFrameCfg->u16Width / 2;
            stFrameCfg1.u16Height = pstFrameCfg->u16Height / 2;
            stBufExtraConf.u16BufHAlignment = pstBufExtraConf->u16BufHAlignment / 2;
            stBufExtraConf.u16BufVAlignment = pstBufExtraConf->u16BufVAlignment / 2;
            MI_SYS_BUG_ON(1517, !stBufExtraConf.u16BufHAlignment);
            MI_SYS_BUG_ON(1518, !stBufExtraConf.u16BufVAlignment);
            _MI_SYS_Buf_ClearPadding(&stFrameCfg1, &stBufExtraConf, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);

            stFrameCfg2.u16Width = pstFrameCfg->u16Width / 2;
            stFrameCfg2.u16Height = pstFrameCfg->u16Height / 2;
            stBufExtraConf.u16BufHAlignment = pstBufExtraConf->u16BufHAlignment / 2;
            stBufExtraConf.u16BufVAlignment = pstBufExtraConf->u16BufVAlignment / 2;
            MI_SYS_BUG_ON(1526, !stBufExtraConf.u16BufHAlignment);
            MI_SYS_BUG_ON(1527, !stBufExtraConf.u16BufVAlignment);
            _MI_SYS_Buf_ClearPadding(&stFrameCfg2, &stBufExtraConf, pstFrameData->phyAddr[2], pstFrameData->u32Stride[2], 0x80808080);
            break;
        default:
            stFrameCfg0.u16Width = pstFrameData->u32Stride[0];
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
    }

    return MI_SUCCESS;
}

MI_U32 MI_SYS_Buf_ClearFbcbufPadingArea(MI_SYS_FbcData_t *pstFbcData, MI_SYS_FbcDataConfig_t *pstFbcCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_BufFrameConfig_t stFrameCfg0, stFrameCfg1;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

    MI_SYS_BUG_ON(1548, pstFbcData->u16Width != pstFbcCfg->u16Width);
    MI_SYS_BUG_ON(1549, pstFbcData->u16Height != pstFbcCfg->u16Height);
    MI_SYS_BUG_ON(1550, pstFbcData->ePixelFormat != pstFbcCfg->ePixelFormat);
    MI_SYS_BUG_ON(1551, !pstBufExtraConf);

    CamOsMemset(&stFrameCfg0, 0, sizeof(stFrameCfg0));
    CamOsMemset(&stFrameCfg1, 0, sizeof(stFrameCfg1));
    CamOsMemcpy(&stBufExtraConf, pstBufExtraConf, sizeof(stBufExtraConf));
    switch (pstFbcCfg->ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            stFrameCfg0.u16Width = pstFbcCfg->u16Width;
            stFrameCfg0.u16Height = pstFbcCfg->u16Height;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFbcData->phyAddr[0], pstFbcData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFbcCfg->u16Width;
            stFrameCfg1.u16Height = pstFbcCfg->u16Height / 2;
            if (pstBufExtraConf->u16BufVAlignment != pstBufExtraConf->u16BufChromaAlignment)
            {
                stBufExtraConf.u16BufVAlignment = pstBufExtraConf->u16BufVAlignment / 2;
            }
            else
            {
                stBufExtraConf.u16BufVAlignment = pstBufExtraConf->u16BufChromaAlignment;
            }
            _MI_SYS_Buf_ClearPadding(&stFrameCfg1, &stBufExtraConf, pstFbcData->phyAddr[1], pstFbcData->u32Stride[1], 0);
            break;
        default:
            stFrameCfg0.u16Width = pstFbcData->u32Stride[0];
            stFrameCfg0.u16Height = pstFbcData->u16Height;
            _MI_SYS_Buf_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFbcData->phyAddr[0], pstFbcData->u32Stride[0], 0);
            break;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_PutModParaInfoArray(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_ModParaInfoArray_t *pstArray)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_Buf_ParaInfo_t *pstBufParaInfo;

    if (!pstBufInfo)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstBufRef = CAM_OS_CONTAINER_OF(pstBufInfo, MI_SYS_Buf_Ref_t, bufinfo);
    pstBufParaInfo = pstBufRef->pstBufParaInfo;
    if (!pstBufParaInfo)
    {
        return MI_ERR_SYS_FAILED;
    }

    CamOsRwsemDownWrite(&pstBufParaInfo->RwSem);
    CamOsMemcpy(&pstBufParaInfo->stParaInfoArray, pstArray, sizeof(*pstArray));
    pstBufParaInfo->bIsValid = TRUE;
    CamOsRwsemUpWrite(&pstBufParaInfo->RwSem);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_GetModParaInfoArray(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_ModParaInfoArray_t *pstArray)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_Buf_ParaInfo_t *pstBufParaInfo;
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pstBufInfo)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstBufRef = CAM_OS_CONTAINER_OF(pstBufInfo, MI_SYS_Buf_Ref_t, bufinfo);
    pstBufParaInfo = pstBufRef->pstBufParaInfo;
    if (!pstBufParaInfo)
    {
        return MI_ERR_SYS_UNEXIST;
    }

    CamOsRwsemDownRead(&pstBufParaInfo->RwSem);
    if (pstBufParaInfo->bIsValid)
    {
        CamOsMemcpy(pstArray, &pstBufParaInfo->stParaInfoArray, sizeof(*pstArray));
    }
    else
    {
        s32Ret = MI_ERR_SYS_UNEXIST;
    }
    CamOsRwsemUpRead(&pstBufParaInfo->RwSem);

    return s32Ret;
}
