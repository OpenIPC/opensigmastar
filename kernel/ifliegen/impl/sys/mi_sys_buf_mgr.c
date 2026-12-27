#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_inferGraph.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_print.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_modparam.h"
#include "mi_sys_dma.h"
#include "ms_msys.h"
#include "mi_sys_heap.h"
#include "sys_macros.h"

#define _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_ 0x414c4c43

#define BUF_ALIGN(value, align) ((((align) + (value)-1) / (align)) * (align))
#define BUF_ALIGN_MASK(value, align) (((value) + ((align)-1)) & ~((align)-1))

#define _MI_SYS_BUF_MIN(a, b) ((MI_U32)(a) < (MI_U32)(b) ? (MI_U32)(a) : (MI_U32)(b))

extern CamOsMemCache_t gp_miSysBufrefCachep;
extern CamOsMemCache_t gp_miSysBufAllocationCachep;

static long unsigned int _MI_SYS_BUF_CalcFrameSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_BufFrameConfig_t stFrameConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, mi_sys_BufFrameSpecial_t *pstFrameDataInfo);

void MI_SYS_BUF_GenericAllocationOnRef(struct mi_sys_BufferAllocation_s *pstBufAllocation)
{
    int refCnt;

    MI_SYS_BUG_ON(45, !pstBufAllocation);
    MI_SYS_BUG_ON(46, pstBufAllocation->stOps.OnRef != MI_SYS_BUF_GenericAllocationOnRef);
    MI_SYS_BUG_ON(47, pstBufAllocation->u32MagicNumber != _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_);
    refCnt = CamOsAtomicIncReturn(&pstBufAllocation->stRefCnt);

    MI_SYS_BUG_ON(50, refCnt <= 0);
}

void MI_SYS_BUF_GenericAllocationOnUnref(struct mi_sys_BufferAllocation_s *pstBufAllocation)
{
    int refCnt;

    MI_SYS_BUG_ON(56, !pstBufAllocation);
    MI_SYS_BUG_ON(57, pstBufAllocation->stOps.OnUnref != MI_SYS_BUF_GenericAllocationOnUnref);
    MI_SYS_BUG_ON(58, pstBufAllocation->u32MagicNumber != _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_);

    refCnt = CamOsAtomicDecReturn(&pstBufAllocation->stRefCnt);

    MI_SYS_BUG_ON(62, refCnt < 0);
    if (refCnt == 0)
    {
        pstBufAllocation->stOps.OnRelease(pstBufAllocation);
    }
}

void MI_SYS_BUF_GenericAllocationInit(mi_sys_BufferAllocation_t *pstBufAllocation, mi_sys_BufAllocationOps_t *ops)
{
    MI_SYS_BUG_ON(72, !pstBufAllocation);
    MI_SYS_BUG_ON(73, !ops);
    MI_SYS_BUG_ON(74, !ops->OnRef || !ops->OnUnref || !ops->OnRelease);

    pstBufAllocation->u32MagicNumber = _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_;
    pstBufAllocation->stOps = *ops;
    CamOsAtomicSet(&pstBufAllocation->stRefCnt, 0);
}

MI_S32 MI_SYS_BUF_GenericAllocatorOnRef(struct mi_sys_Allocator_s *pstAllocator)
{
    int refCnt;

    MI_SYS_BUG_ON(84, !pstAllocator);
    MI_SYS_BUG_ON(85, !pstAllocator->pstOps || pstAllocator->pstOps->OnRef != MI_SYS_BUF_GenericAllocatorOnRef);

    refCnt = CamOsAtomicIncReturn(&pstAllocator->stRefCnt);

    MI_SYS_BUG_ON(89, refCnt <= 0);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_BUF_GenericAllocatorOnUnref(struct mi_sys_Allocator_s *pstAllocator)
{
    int refCnt;

    MI_SYS_BUG_ON(96, !pstAllocator);
    MI_SYS_BUG_ON(97, !pstAllocator->pstOps || (pstAllocator->pstOps->OnUnref != MI_SYS_BUF_GenericAllocatorOnUnref));

    refCnt = CamOsAtomicDecReturn(&pstAllocator->stRefCnt);

    MI_SYS_BUG_ON(101, refCnt < 0);
    if (refCnt == 0)
    {
        pstAllocator->pstOps->OnRelease(pstAllocator);
    }

    return MI_SUCCESS;
}

void MI_SYS_BUF_GenericAllocatorInit(mi_sys_Allocator_t *pstAllocator, mi_sys_BufAllocatorOps_t *ops)
{
    MI_SYS_BUG_ON(111, !pstAllocator);

    MI_SYS_BUG_ON(113, !ops || !ops->OnRef || !ops->OnUnref || !ops->OnRelease || !ops->alloc);

    pstAllocator->u32MagicNumber = __MI_SYS_ALLOCATOR_MAGIC_NUM__;
    CAM_OS_INIT_LIST_HEAD(&pstAllocator->stList);
    CamOsAtomicSet(&pstAllocator->stRefCnt, 0);
    pstAllocator->pstOps = ops;
}

void MI_SYS_BUF_MgrFillBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, mi_sys_BufFrameSpecial_t *pstFrameDataInfo, MI_PHY *phyaddr, MI_U8 u8AddrNum)
{
    MI_PHY addrCounter;

    MI_SYS_BUG_ON(134, !pstBufInfo);
    MI_SYS_BUG_ON(135, !pstBufConfig);
    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME || pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        MI_SYS_BUG_ON(139, !pstFrameDataInfo && pstBufConfig->bDirectBuf == FALSE);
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

        pstBufInfo->stFrameData.u32MetaDataTypeMask = pstBufConfig->stFrameCfg.u32MetaDataTypeMask;

        addrCounter = pstBufInfo->stFrameData.phyAddr[0] + pstBufInfo->stFrameData.u32BufSize;
        for (i = 0; i < 6; i++)
        {
            if ((pstBufInfo->stFrameData.u32MetaDataTypeMask & (1 << i)) >> i)
            {
                pstBufInfo->stFrameData.phyMetaDataAddr[i] = addrCounter;
                pstBufInfo->stFrameData.u32MetaDataSize[i] = pstBufConfig->stFrameCfg.u32MetaDataSize[i];
                addrCounter += pstBufConfig->stFrameCfg.u32MetaDataSize[i];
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

            pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].u32MetaDataTypeMask =
                pstBufConfig->stMultiPlaneCfg.stFrameCfgs[i].u32MetaDataTypeMask;
            addrCounter = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].phyAddr[0] + pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].u32BufSize;

            for (j = 0; j < 6; j++)
            {
                if ((pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].u32MetaDataTypeMask & (1 << j)) >> j)
                {
                    pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].phyMetaDataAddr[j] = addrCounter;
                    pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].u32MetaDataSize[j] =
                        pstBufConfig->stMultiPlaneCfg.stFrameCfgs[i].u32MetaDataSize[j];
                    addrCounter += pstBufConfig->stMultiPlaneCfg.stFrameCfgs[i].u32MetaDataSize[j];
                }
                else
                {
                    pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].phyMetaDataAddr[j] = 0;
                    pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].u32MetaDataSize[j] = 0;
                }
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
        int i;

        if (pstBufConfig->stFbcCfg.eCompressMode != E_MI_SYS_COMPRESS_MODE_IFC)
        {
            CamOsMemset(pstBufInfo, 0, sizeof(*pstBufInfo));
            pstBufInfo->eBufType = pstBufConfig->eBufType;
            pstBufInfo->u64Pts = pstBufConfig->u64TargetPts;
            memcpy(&pstBufInfo->stFbcData, &pstBufConfig->stFbcCfg, sizeof(MI_SYS_FbcData_t));
        }
        else
        {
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
                    DBG_WRN(321, "not support %d\n", pstBufConfig->stFbcCfg.ePixelFormat);
                    MI_SYS_BUG(322);
                    break;
            }

            for (i = 0; i < 2 && pstFrameDataInfo->u32Stride[i]; i++)
            {
                pstBufInfo->stFbcData.u32Stride[i] = pstFrameDataInfo->u32Stride[i];
            }
        }
    }
    else
    {
        MI_SYS_BUG(333);
    }
}

MI_BOOL MI_SYS_BUF_IsBufInfoMeetBufExtraConfigRequire(MI_SYS_BUF_Ref_t *pstBufRef, MI_SYS_FrameBufExtraConfig_t *pstFrameBufExtraConfig)
{
    MI_BOOL ret = FALSE;

    if (!pstFrameBufExtraConfig || (!pstFrameBufExtraConfig->u16BufHAlignment && !pstFrameBufExtraConfig->u16BufVAlignment))
    {
        ret = TRUE;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        if (pstFrameBufExtraConfig->u16BufHAlignment && pstBufRef->bufinfo.stFrameData.u32Stride[0] % pstFrameBufExtraConfig->u16BufHAlignment == 0
            && pstFrameBufExtraConfig->u16BufVAlignment && pstBufRef->bufinfo.stFrameData.u16Height % pstFrameBufExtraConfig->u16BufVAlignment == 0)
        {
            ret = TRUE;
        }
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        if (pstFrameBufExtraConfig->u16BufHAlignment && pstBufRef->bufinfo.stFbcData.u32Stride[0] % pstFrameBufExtraConfig->u16BufHAlignment == 0
            && pstFrameBufExtraConfig->u16BufVAlignment && pstBufRef->bufinfo.stFbcData.u16Height % pstFrameBufExtraConfig->u16BufVAlignment == 0)
        {
            ret = TRUE;
        }
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        if (pstFrameBufExtraConfig->u16BufHAlignment
            && pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[0].u16Stride[0] % pstFrameBufExtraConfig->u16BufHAlignment == 0
            && pstFrameBufExtraConfig->u16BufVAlignment
            && pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[0].u16Height % pstFrameBufExtraConfig->u16BufVAlignment == 0)
        {
            ret = TRUE;
        }
    }

    return ret;
}

MI_SYS_BUF_Ref_t *MI_SYS_BUF_CreateBufref(mi_sys_BufferAllocation_t *pstBufAllocation, MI_SYS_BufConf_t *pstBufConfig, ON_BUF_REF_REL_FUNC onRelCB, void *pCBData, MI_U16 u16ChnId)
{
    MI_SYS_BUF_Ref_t *pstBufRef;

    MI_SYS_BUG_ON(393, !pstBufAllocation);
    MI_SYS_BUG_ON(394, !pstBufConfig);

    pstBufRef = CamOsMemCacheAlloc(&gp_miSysBufrefCachep);
    if (!pstBufRef)
    {
        DBG_ERR(399, "Create BufRef Faild\n");
        return NULL;
    }

    CamOsMemset(pstBufRef, 0, sizeof(*pstBufRef));
    CAM_OS_INIT_LIST_HEAD(&pstBufRef->stList);

    pstBufRef->onRelCB = onRelCB;
    pstBufRef->pCBData = pCBData;
    pstBufRef->pstBufAllocation = pstBufAllocation;
    pstBufRef->u32MagicNumber = __MI_SYS_BUF_REF_MAGIC_NUM__;
    pstBufRef->u16ChannelId = u16ChnId;
    CamOsMemcpy(&pstBufRef->bufinfo, &pstBufAllocation->stBufInfo, sizeof(MI_SYS_BufInfo_t));
    pstBufAllocation->stOps.OnRef(pstBufAllocation);

    return pstBufRef;
}

void MI_SYS_BUF_GenericAllocationOnRelease(struct mi_sys_BufferAllocation_s *pstBufAllocation)
{
    CamOsMemCacheFree(&gp_miSysBufAllocationCachep, pstBufAllocation);
}

mi_sys_BufAllocationOps_t g_realtimeAllocationOps = {
    .OnRef = MI_SYS_BUF_GenericAllocationOnRef,
    .OnUnref = MI_SYS_BUF_GenericAllocationOnUnref,
    .OnRelease = MI_SYS_BUF_GenericAllocationOnRelease,
};

MI_SYS_BUF_Ref_t *MI_SYS_BUF_CreateRealtimeBufref(MI_SYS_BufConf_t *pstBufConfig, ON_BUF_REF_REL_FUNC onRelCB, void *pCBData, MI_U16 u16ChnId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_BUF_Ref_t *pstBufRef;
    mi_sys_BufferAllocation_t *pstBufAllocation;

    MI_SYS_BUG_ON(434, !pstBufConfig);
    MI_SYS_BUG_ON(435, !pstBufExtraConf);

    MI_SYS_BUG_ON(437, pstBufConfig->eBufType != E_MI_SYS_BUFDATA_FRAME && pstBufConfig->eBufType != E_MI_SYS_BUFDATA_MULTIPLANE);

    pstBufRef = CamOsMemCacheAlloc(&gp_miSysBufrefCachep);
    if (!pstBufRef)
    {
        return NULL;
    }

    pstBufAllocation = CamOsMemCacheAlloc(&gp_miSysBufAllocationCachep);
    if (!pstBufAllocation)
    {
        CamOsMemCacheFree(&gp_miSysBufrefCachep, pstBufRef);
        return NULL;
    }
    CamOsMemset(pstBufAllocation, 0, sizeof(*pstBufAllocation));
    MI_SYS_BUF_GenericAllocationInit(pstBufAllocation, &g_realtimeAllocationOps);
    pstBufAllocation->stOps.OnRef(pstBufAllocation);

    CamOsMemset(pstBufRef, 0, sizeof(*pstBufRef));
    CAM_OS_INIT_LIST_HEAD(&pstBufRef->stList);
    pstBufRef->u32MagicNumber = __MI_SYS_BUF_REF_MAGIC_NUM__;
    pstBufRef->onRelCB = onRelCB;
    pstBufRef->pCBData = pCBData;
    pstBufRef->pstBufAllocation = pstBufAllocation;
    pstBufRef->u16ChannelId = u16ChnId;
    pstBufRef->bufinfo.u64Pts = pstBufConfig->u64TargetPts;

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        mi_sys_BufFrameSpecial_t stFrameDataInfo;

        CamOsMemset(&stFrameDataInfo, 0, sizeof(stFrameDataInfo));
        if (!_MI_SYS_BUF_CalcFrameSize(pstBufConfig, pstBufConfig->stFrameCfg, pstBufExtraConf, &stFrameDataInfo))
        {
            CamOsMemCacheFree(&gp_miSysBufAllocationCachep, pstBufAllocation);
            CamOsMemCacheFree(&gp_miSysBufrefCachep, pstBufRef);
            return NULL;
        }
        pstBufRef->bufinfo.eBufType = E_MI_SYS_BUFDATA_FRAME;
        pstBufRef->bufinfo.stFrameData.ePhylayoutType = REALTIME_FRAME_DATA;
        pstBufRef->bufinfo.stFrameData.eTileMode = E_MI_SYS_FRAME_TILE_MODE_NONE;
        pstBufRef->bufinfo.stFrameData.ePixelFormat = pstBufConfig->stFrameCfg.eFormat;
        pstBufRef->bufinfo.stFrameData.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
        pstBufRef->bufinfo.stFrameData.eFrameScanMode = pstBufConfig->stFrameCfg.eFrameScanMode;
        pstBufRef->bufinfo.stFrameData.eFieldType = E_MI_SYS_FIELDTYPE_NONE;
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

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;

        if (pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum > MI_SYS_MAX_SUB_PLANE_CNT)
        {
            CamOsMemCacheFree(&gp_miSysBufAllocationCachep, pstBufAllocation);
            CamOsMemCacheFree(&gp_miSysBufrefCachep, pstBufRef);
            return NULL;
        }
        pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum = pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum;
        pstBufRef->bufinfo.eBufType = E_MI_SYS_BUFDATA_MULTIPLANE;
        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            MI_SYS_FrameDataSubPlane_t *pstSubPlane = &pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i];

            pstSubPlane->ePhySignalType = REALTIME_FRAME_DATA;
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
        }
    }

    return pstBufRef;
}

MI_S32 MI_SYS_BUF_MgrFillHwRingBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_PHY phyAddr, MI_U32 u32BufSize, mi_sys_BufFrameSpecial_t *pstFrameDataInfo)
{
    MI_SYS_BUG_ON(532, !pstBufConfig);
    MI_SYS_BUG_ON(533, !pstFrameDataInfo);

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
        pstBufInfo->stFrameData.u16RingBufRealTotalHeight = 0;

        u32YSize = BUF_ALIGN(u32BufSize * 2 / 3, pstFrameDataInfo->u32Stride[0]);

        pstBufInfo->stFrameData.u32BufSize = u32BufSize;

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
                pstBufInfo->stFbcData.u32FbcTableSize[0] = (u32BufSize - pstBufInfo->stFbcData.u32BufSize) * 4 / 5;
                pstBufInfo->stFbcData.u32FbcTableSize[1] = (u32BufSize - pstBufInfo->stFbcData.u32BufSize) / 5;
                pstBufInfo->stFbcData.phyFbcTableAddr[0] = phyAddr + pstBufInfo->stFbcData.u32BufSize;
                pstBufInfo->stFbcData.phyFbcTableAddr[1] = pstBufInfo->stFbcData.phyFbcTableAddr[0] + pstBufInfo->stFbcData.u32FbcTableSize[0];
                break;
            default:
                DBG_WRN(598, "not support %d\n", pstBufConfig->stFbcCfg.ePixelFormat);
                MI_SYS_BUG(599);
                break;
        }

        for (i = 0; i < 2 && pstFrameDataInfo->u32Stride[i]; i++)
        {
            pstBufInfo->stFbcData.u32Stride[i] = pstFrameDataInfo->u32Stride[i];
        }
    }

    return MI_SUCCESS;
}

void MI_SYS_BUF_ReleaseBufref(MI_SYS_BUF_Ref_t *pstBufRef)
{
    MI_SYS_BUG_ON(613, !CAM_OS_LIST_EMPTY(&pstBufRef->stList));
    MI_SYS_BUG_ON(614, pstBufRef->u32MagicNumber != __MI_SYS_BUF_REF_MAGIC_NUM__);

    if (pstBufRef->onRelCB)
    {
        pstBufRef->onRelCB(pstBufRef, pstBufRef->pCBData);
    }
    if (pstBufRef->pstBufAllocation)
    {
        pstBufRef->pstBufAllocation->stOps.OnUnref(pstBufRef->pstBufAllocation);
    }

    if (pstBufRef->pstBufParaInfo && !CamOsAtomicDecReturn(&pstBufRef->pstBufParaInfo->stRefCnt))
    {
        CamOsRwsemDeinit(&pstBufRef->pstBufParaInfo->pstRwSem);
        CamOsMemRelease(pstBufRef->pstBufParaInfo);
        pstBufRef->pstBufParaInfo = NULL;
    }

    CamOsMemCacheFree(&gp_miSysBufrefCachep, pstBufRef);
}

MI_SYS_BUF_Ref_t *MI_SYS_BUF_DupBufref(MI_SYS_BUF_Ref_t *pstBufRef, ON_BUF_REF_REL_FUNC onRelCB, void *pCBData, MI_U16 u16ChnId)
{
    MI_SYS_BUF_Ref_t *pstDuppedBufRef;

    MI_SYS_BUG_ON(638, NULL == pstBufRef);

    pstDuppedBufRef = CamOsMemCacheAlloc(&gp_miSysBufrefCachep);
    if (!pstDuppedBufRef)
    {
        DBG_ERR(643, " fail\n");
        return NULL;
    }
    CamOsMemcpy(pstDuppedBufRef, pstBufRef, sizeof(*pstDuppedBufRef));
    CAM_OS_INIT_LIST_HEAD(&pstDuppedBufRef->stList);

    pstDuppedBufRef->onRelCB = onRelCB;
    pstDuppedBufRef->pCBData = pCBData;
    pstDuppedBufRef->u16ChannelId = u16ChnId;
    pstDuppedBufRef->pstSrcBufRef = pstBufRef;

    if (pstDuppedBufRef->pstBufAllocation)
    {
        pstDuppedBufRef->pstBufAllocation->stOps.OnRef(pstDuppedBufRef->pstBufAllocation);
    }
    else
    {
        MI_SYS_BUG_ON(660, pstBufRef->bufinfo.eBufType != E_MI_SYS_BUFDATA_MULTIPLANE
                               && (pstBufRef->bufinfo.eBufType != E_MI_SYS_BUFDATA_FRAME || pstBufRef->bufinfo.stFrameData.ePhylayoutType != REALTIME_FRAME_DATA
                                   || pstBufRef->bufinfo.stFrameData.p64VirAddr[0] != MI_SYS_REALTIME_MAGIC_PADDR));
    }

    if (pstDuppedBufRef->pstBufParaInfo)
    {
        CamOsAtomicIncReturn(&pstDuppedBufRef->pstBufParaInfo->stRefCnt);
    }

    return pstDuppedBufRef;
}

void MI_SYS_BUF_InitBufQueue(MI_SYS_BUF_Queue_t *pstQueue, MI_ModuleId_e eModuleId, MI_SYS_BUF_QueueId_e eQueueId, unsigned char device_id, unsigned char channel_id, unsigned char pass_id, unsigned char port, unsigned char io)
{
    MI_SYS_BUG_ON(683, !pstQueue);
    CAM_OS_INIT_LIST_HEAD(&pstQueue->stList);
    pstQueue->s32QueueBufCount = 0;
    CamOsMutexInit(&pstQueue->pstMutexLock);
    pstQueue->eModuleId = eModuleId;
    pstQueue->eQueueId = eQueueId;
    CamOsConditionInit(&pstQueue->pstDumpBufferWq);
}

void MI_SYS_BUF_DeinitBufQueue(MI_SYS_BUF_Queue_t *pstQueue)
{
    MI_SYS_BUG_ON(694, !pstQueue);
    CamOsConditionDeinit(&pstQueue->pstDumpBufferWq);
    CamOsMutexDestroy(&pstQueue->pstMutexLock);
}

void MI_SYS_BUF_AddToQueueTail(MI_SYS_BUF_Ref_t *pstBufRef, MI_SYS_BUF_Queue_t *pstQueue)
{
    MI_SYS_BUG_ON(701, !pstQueue || !pstBufRef);

    MI_SYS_BUG_ON(703, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->pstMutexLock);

    MI_SYS_BUG_ON(706, !CAM_OS_LIST_EMPTY(&pstBufRef->stList));
    CAM_OS_LIST_ADD_TAIL(&pstBufRef->stList, &pstQueue->stList);
    pstBufRef->bIsDumped = FALSE;
    pstQueue->bDumpBufferWqCond = TRUE;
    pstQueue->s32QueueBufCount++;
    MI_SYS_BUG_ON(711, pstQueue->s32QueueBufCount <= 0);

    CamOsMutexUnlock(&pstQueue->pstMutexLock);
}

MI_SYS_BUF_Ref_t *MI_SYS_BUF_RemoveFromQueueHead(MI_SYS_BUF_Queue_t *pstQueue)
{
    MI_SYS_BUF_Ref_t *pstBufRef = NULL;

    MI_SYS_BUG_ON(719, !pstQueue);

    MI_SYS_BUG_ON(721, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->pstMutexLock);

    if (CAM_OS_LIST_EMPTY(&pstQueue->stList))
    {
        MI_SYS_BUG_ON(726, pstQueue->s32QueueBufCount != 0);
    }
    else
    {
        pstBufRef = CAM_OS_LIST_FIRST_ENTRY(&pstQueue->stList, MI_SYS_BUF_Ref_t, stList);
        CAM_OS_LIST_DEL(&pstBufRef->stList);
        CAM_OS_INIT_LIST_HEAD(&pstBufRef->stList);

        MI_SYS_BUG_ON(734, pstQueue->s32QueueBufCount <= 0);
        pstQueue->s32QueueBufCount--;
    }

    CamOsMutexUnlock(&pstQueue->pstMutexLock);

    return pstBufRef;
}

MI_SYS_BUF_Ref_t *MI_SYS_BUF_RemoveFromQueueTail(MI_SYS_BUF_Queue_t *pstQueue)
{
    MI_SYS_BUF_Ref_t *pstBufRef = NULL;

    MI_SYS_BUG_ON(745, !pstQueue);

    MI_SYS_BUG_ON(747, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->pstMutexLock);

    if (CAM_OS_LIST_EMPTY(&pstQueue->stList))
    {
        MI_SYS_BUG_ON(752, pstQueue->s32QueueBufCount != 0);
    }
    else
    {
        pstBufRef = CAM_OS_LIST_LAST_ENTRY(&pstQueue->stList, MI_SYS_BUF_Ref_t, stList);
        CAM_OS_LIST_DEL(&pstBufRef->stList);
        CAM_OS_INIT_LIST_HEAD(&pstBufRef->stList);

        MI_SYS_BUG_ON(760, pstQueue->s32QueueBufCount <= 0);
        pstQueue->s32QueueBufCount--;
    }

    CamOsMutexUnlock(&pstQueue->pstMutexLock);

    return pstBufRef;
}

void MI_SYS_BUF_RemoveFromQueue(MI_SYS_BUF_Ref_t *pstBufRef, MI_SYS_BUF_Queue_t *pstQueue)
{
    int found = 0;
    struct CamOsListHead_t *pos;

    MI_SYS_BUG_ON(771, !pstQueue);
    MI_SYS_BUG_ON(772, !pstBufRef);

    MI_SYS_BUG_ON(774, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->pstMutexLock);

    CAM_OS_LIST_FOR_EACH(pos, &pstQueue->stList)
    {
        if (pos == &pstBufRef->stList)
        {
            found = 1;
            break;
        }
    }

    MI_SYS_BUG_ON(785, !found);
    MI_SYS_BUG_ON(786, pstQueue->s32QueueBufCount <= 0);
    pstQueue->s32QueueBufCount--;
    CAM_OS_LIST_DEL(&pstBufRef->stList);
    CAM_OS_INIT_LIST_HEAD(&pstBufRef->stList);

    CamOsMutexUnlock(&pstQueue->pstMutexLock);
}

static long unsigned int _MI_SYS_BUF_CalcFrameSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_BufFrameConfig_t stFrameConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, mi_sys_BufFrameSpecial_t *pstFrameDataInfo)
{
    MI_U16 u16Width = stFrameConfig.u16Width;
    MI_U16 u16Height = stFrameConfig.u16Height;
    long unsigned int size = 0;

    MI_SYS_BUG_ON(807, !pstBufExtraConf);

    if (!u16Width || !u16Height)
    {
        DBG_ERR(810, "stFrameConfig u16Width:%d, u16Height:%d !\n", u16Width, u16Height);
        return 0;
    }

    CamOsMemset(pstFrameDataInfo, 0, sizeof(*pstFrameDataInfo));
    if (stFrameConfig.eFrameScanMode >= E_MI_SYS_FRAME_SCAN_MODE_MAX)
    {
        DBG_ERR(821, "eFrameScanMode %d err\n", stFrameConfig.eFrameScanMode);
        return 0;
    }
    if (stFrameConfig.eCompressMode >= E_MI_SYS_COMPRESS_MODE_BUTT)
    {
        DBG_ERR(828, "eCompressMode %d err\n", stFrameConfig.eCompressMode);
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
        }
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;

        if (stFrameConfig.eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC0)
        {
            MI_U32 u32AlignWidth = CAM_OS_ALIGN_UP(u16Width, 8);

            size = CAM_OS_ALIGN_UP(BUF_ALIGN(u32AlignWidth, 6) / 6, 16) * 6;
            pstFrameDataInfo->u32Stride[0] = size;
            size = BUF_ALIGN(u32AlignWidth * u16Height + 96, size);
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
             || E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 == stFrameConfig.eFormat)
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
        size = _MI_SYS_BUF_MIN((u16Width + denomt - 1) / denomt, 0xFFF) * 16;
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
        size = _MI_SYS_BUF_MIN((u16Width + denomt - 1) / denomt, 0xFFF) * 16;
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_GRAY8 == stFrameConfig.eFormat)
    {
        u16Height = BUF_ALIGN(u16Height, pstBufExtraConf->u16BufVAlignment);
        size = BUF_ALIGN(u16Width, pstBufExtraConf->u16BufHAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else
    {
        DBG_ERR(1091, "pixel format %d err\n", stFrameConfig.eFormat);
        return 0;
    }

    if (!size || (MI_U64)pstFrameDataInfo->u32Stride[0] * u16Height * 2 > 0xffffffffULL)
    {
        DBG_ERR(1091, "stFrameConfig u16Width:%d, u16Height:%d !\n", stFrameConfig.u16Width, stFrameConfig.u16Height);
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
            u32LumaSize = pstFrameDataInfo->u32PhyOffset[1];
            pstFrameDataInfo->u32PhyOffset[1] = CAM_OS_ALIGN_UP(u32LumaSize, 8) + 16;
            size = pstFrameDataInfo->u32PhyOffset[1] + CAM_OS_ALIGN_UP(size - u32LumaSize, 8) + 16;
        }
        else if (E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR == stFrameConfig.eFormat
                 || E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR == stFrameConfig.eFormat)
        {
            u32LumaSize = pstFrameDataInfo->u32PhyOffset[1];
            u32ChromaSize = pstFrameDataInfo->u32PhyOffset[2] - pstFrameDataInfo->u32PhyOffset[1];
            pstFrameDataInfo->u32PhyOffset[1] = CAM_OS_ALIGN_UP(u32LumaSize, 8) + 16;
            pstFrameDataInfo->u32PhyOffset[2] = pstFrameDataInfo->u32PhyOffset[1] + CAM_OS_ALIGN_UP(u32ChromaSize, 8) + 16;
            size = pstFrameDataInfo->u32PhyOffset[2] + CAM_OS_ALIGN_UP(size - u32LumaSize - u32ChromaSize, 8) + 16;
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

        for (i = 0; i < 6; i++)
        {
            if ((stFrameConfig.u32MetaDataTypeMask & (1 << i)) >> i)
            {
                if (!stFrameConfig.u32MetaDataSize[i])
                {
                    DBG_ERR(1143, "u32MetaDataSize[%d] is 0", i);
                }
                if (size + stFrameConfig.u32MetaDataSize[i] < size)
                {
                    DBG_ERR(1143, "u32MetaDataSize[%d] is %u", i, stFrameConfig.u32MetaDataSize[i]);
                    return 0;
                }
                size += stFrameConfig.u32MetaDataSize[i];
            }
        }
    }
    return size;
}

static MI_S32 _MI_SYS_BUF_CalcIfcFrameSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, mi_sys_BufFrameSpecial_t *pstFrameDataInfo)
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
                u32YSize = (((u16Height + 7) / 8) * ((u16Width + 127) / 128)) << 10;
                u32UvSize = (((u16Width + 127) / 128) * ((u16Height + 7) / 8)) << 10 >> 10 << 9;
                u32YHeadSize = ((((u16Width + 127) / 128) * ((u16Height + 7) / 8)) << 14) / 256;
                u32UvHeadSize = ((((u16Width + 127) / 128) * ((u16Height + 7) / 8)) << 14) / 1024;
            }
            pstFrameDataInfo->u32Stride[0] = u16Width;
            pstFrameDataInfo->u32Stride[1] = u16Width;
            pstFrameDataInfo->u32PhyOffset[1] = u32YSize;
            break;
        default:
            DBG_WRN(1220, "not support %d\n", pstBufConfig->stFbcCfg.ePixelFormat);
            return 0;
    }

    u32BufSize = u32YSize + u32UvSize + u32YHeadSize + u32UvHeadSize;
    pstFrameDataInfo->u32BufSize = u32BufSize;

    return u32BufSize;
}

long unsigned int MI_SYS_BUF_MgrGetSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, mi_sys_BufFrameSpecial_t *pstFrameDataInfo, MI_U8 u8FrameCnt)
{
    long unsigned int sizeToAlloc = 0;

    MI_SYS_BUG_ON(1243, !pstBufConfig);
    MI_SYS_BUG_ON(1244, !pstBufExtraConf);

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        sizeToAlloc = pstBufConfig->stRawCfg.u32Size;
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        sizeToAlloc = _MI_SYS_BUF_CalcFrameSize(pstBufConfig, pstBufConfig->stFrameCfg, pstBufExtraConf, pstFrameDataInfo);
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META)
    {
        sizeToAlloc = pstBufConfig->stMetaCfg.u32Size;
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        MI_SYS_BUG_ON(1260, u8FrameCnt >= MI_SYS_MAX_SUB_PLANE_CNT);
        sizeToAlloc = _MI_SYS_BUF_CalcFrameSize(pstBufConfig, pstBufConfig->stMultiPlaneCfg.stFrameCfgs[u8FrameCnt], pstBufExtraConf, pstFrameDataInfo);
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        if (pstBufConfig->stFbcCfg.eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            sizeToAlloc = _MI_SYS_BUF_CalcIfcFrameSize(pstBufConfig, pstBufExtraConf, pstFrameDataInfo);
        }
        else
        {
            sizeToAlloc = pstBufConfig->stFbcCfg.u32BufSize;
        }
    }
    else
    {
        DBG_ERR(1277, "eBufType:%d not error !\n", pstBufConfig->eBufType);
        return 0;
    }

    if (sizeToAlloc == 0 || sizeToAlloc == -1)
    {
        DBG_ERR(1283, "sizeToAlloc:%d !\n", sizeToAlloc);
        return 0;
    }

    return BUF_ALIGN(sizeToAlloc, CamOsGetCacheLineSize());
}

MI_U32 MI_SYS_BUF_GetFrameBufSize(MI_SYS_BufFrameConfig_t *pstFrameConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, mi_sys_BufFrameSpecial_t *pstFrameDataInfo, MI_BOOL bCrcCheck)
{
    MI_SYS_BufConf_t stBufConfig;
    MI_U32 u32Size;

    MI_SYS_BUG_ON(1296, !pstFrameConfig);
    MI_SYS_BUG_ON(1297, !pstBufExtraConf);
    MI_SYS_BUG_ON(1298, !pstFrameDataInfo);

    stBufConfig.bCrcCheck = bCrcCheck;
    u32Size = _MI_SYS_BUF_CalcFrameSize(&stBufConfig, *pstFrameConfig, pstBufExtraConf, pstFrameDataInfo);
    return BUF_ALIGN(u32Size, CamOsGetCacheLineSize());
}

static void _MI_SYS_BUF_ClearPadding(MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_PHY u64PHYADDR, MI_U32 u32Stride, MI_U32 color)
{
    MI_U32 u32XEnd = BUF_ALIGN(pstFrameCfg->u16Width, pstBufExtraConf->u16BufHAlignment);
    MI_U32 u32YEnd = BUF_ALIGN(pstFrameCfg->u16Height, pstBufExtraConf->u16BufVAlignment);
    MI_S32 ret = 0;
    MSYS_DMA_FILL_BILT stFillBlitConfig;

    if (pstBufExtraConf->bClearPadding >> 4)
    {
        u32XEnd = _MI_SYS_BUF_MIN(u32XEnd, u32Stride);
        if (u32XEnd && u32YEnd)
        {
            MI_SYS_DMA_MemsetPa(u64PHYADDR, color, u32YEnd * u32XEnd);
            DBG_INFO(1326, "MemsetPa:(%llx 0x%x %u %u)\n", u64PHYADDR, color, u32XEnd, u32YEnd);
        }
    }
    else
    {
        if (u32Stride > pstFrameCfg->u16Width)
        {
            u32XEnd = _MI_SYS_BUF_MIN(u32XEnd, u32Stride);
            if (pstFrameCfg->u16Width < u32XEnd)
            {
                CamOsMemset(&stFillBlitConfig, 0, sizeof(stFillBlitConfig));
                stFillBlitConfig.phyaddr = u64PHYADDR + pstFrameCfg->u16Width;
                stFillBlitConfig.length = u32YEnd * (u32XEnd - pstFrameCfg->u16Width);
                stFillBlitConfig.lineofst_dst = u32Stride;
                stFillBlitConfig.width_dst = u32XEnd - pstFrameCfg->u16Width;
                stFillBlitConfig.pattern = color;
                DBG_INFO(1353, "phyaddr:%llx length:%d lineoffset_dst:%d width_dst:%d pattern:%d\n", stFillBlitConfig.phyaddr,
                         stFillBlitConfig.length, stFillBlitConfig.lineofst_dst, stFillBlitConfig.width_dst, stFillBlitConfig.pattern);
                ret = msys_dma_fill_lineoffset(&stFillBlitConfig);
                if (ret)
                {
                    DBG_ERR(1360, "Fail!");
                }
                DBG_INFO(1363, "MemsetPa:(%llx 0x%x %u %u)\n", u64PHYADDR, color, u32Stride, u32YEnd - pstFrameCfg->u16Height);
            }
        }

        if (u32Stride && u32YEnd != pstFrameCfg->u16Height)
        {
            MI_SYS_DMA_MemsetPa(u64PHYADDR + pstFrameCfg->u16Height * u32Stride, color, u32Stride * (u32YEnd - pstFrameCfg->u16Height));
            DBG_INFO(1373, "MemsetPa:(%llx 0x%x %u %u)\n", u64PHYADDR, color, u32Stride, u32YEnd - pstFrameCfg->u16Height);
        }
    }
}

MI_U32 MI_SYS_BUF_ClearFramebufPadingArea(MI_SYS_FrameData_t *pstFrameData, MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_BufFrameConfig_t stFrameCfg0, stFrameCfg1, stFrameCfg2;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    MI_U32 u32Color;

    MI_SYS_BUG_ON(1389, pstFrameData->u16Width != pstFrameCfg->u16Width);
    MI_SYS_BUG_ON(1390, pstFrameData->u16Height != pstFrameCfg->u16Height);
    MI_SYS_BUG_ON(1391, pstFrameData->ePixelFormat != pstFrameCfg->eFormat);
    MI_SYS_BUG_ON(1392, !pstBufExtraConf);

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
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            u32Color = pstFrameCfg->eFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV   ? 0x80008000
                       : pstFrameCfg->eFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY ? 0x00800080
                       : pstFrameCfg->eFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU ? 0x80008000
                       : pstFrameCfg->eFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY ? 0x00800080
                                                                                  : 0;
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 2;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_BUF_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], u32Color);
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
        case E_MI_SYS_PIXEL_FRAME_RGB101010:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 4;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_BUF_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB888:
        case E_MI_SYS_PIXEL_FRAME_BGR888:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 3;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_BUF_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 2;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_BUF_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_BUF_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFrameCfg->u16Width;
            stFrameCfg1.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_BUF_ClearPadding(&stFrameCfg1, pstBufExtraConf, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_BUF_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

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
            _MI_SYS_BUF_ClearPadding(&stFrameCfg1, &stBufExtraConf, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_BUF_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFrameCfg->u16Width / 2;
            stFrameCfg1.u16Height = pstFrameCfg->u16Height;
            stBufExtraConf.u16BufHAlignment = pstBufExtraConf->u16BufHAlignment / 2;
            MI_SYS_BUG_ON(1481, !stBufExtraConf.u16BufHAlignment);
            _MI_SYS_BUF_ClearPadding(&stFrameCfg1, &stBufExtraConf, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);

            stFrameCfg2.u16Width = pstFrameCfg->u16Width / 2;
            stFrameCfg2.u16Height = pstFrameCfg->u16Height;
            stBufExtraConf.u16BufHAlignment = pstBufExtraConf->u16BufHAlignment / 2;
            _MI_SYS_BUF_ClearPadding(&stFrameCfg2, &stBufExtraConf, pstFrameData->phyAddr[2], pstFrameData->u32Stride[2], 0x80808080);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width;
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_BUF_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFrameCfg->u16Width / 2;
            stFrameCfg1.u16Height = pstFrameCfg->u16Height / 2;
            stBufExtraConf.u16BufHAlignment = pstBufExtraConf->u16BufHAlignment / 2;
            stBufExtraConf.u16BufVAlignment = pstBufExtraConf->u16BufVAlignment / 2;
            MI_SYS_BUG_ON(1501, !stBufExtraConf.u16BufHAlignment);
            MI_SYS_BUG_ON(1502, !stBufExtraConf.u16BufVAlignment);
            _MI_SYS_BUF_ClearPadding(&stFrameCfg1, &stBufExtraConf, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);

            stFrameCfg2.u16Width = pstFrameCfg->u16Width / 2;
            stFrameCfg2.u16Height = pstFrameCfg->u16Height / 2;
            stBufExtraConf.u16BufHAlignment = pstBufExtraConf->u16BufHAlignment / 2;
            stBufExtraConf.u16BufVAlignment = pstBufExtraConf->u16BufVAlignment / 2;
            _MI_SYS_BUF_ClearPadding(&stFrameCfg2, &stBufExtraConf, pstFrameData->phyAddr[2], pstFrameData->u32Stride[2], 0x80808080);
            break;
        default:
            stFrameCfg0.u16Width = pstFrameData->u32Stride[0];
            stFrameCfg0.u16Height = pstFrameCfg->u16Height;
            _MI_SYS_BUF_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
    }

    return MI_SUCCESS;
}

MI_U32 MI_SYS_BUF_ClearFbcbufPadingArea(MI_SYS_FbcData_t *pstFbcData, MI_SYS_FbcDataConfig_t *pstFbcCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_BufFrameConfig_t stFrameCfg0, stFrameCfg1;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

    MI_SYS_BUG_ON(1530, pstFbcData->u16Width != pstFbcCfg->u16Width);
    MI_SYS_BUG_ON(1531, pstFbcData->u16Height != pstFbcCfg->u16Height);
    MI_SYS_BUG_ON(1532, pstFbcData->ePixelFormat != pstFbcCfg->ePixelFormat);
    MI_SYS_BUG_ON(1533, !pstBufExtraConf);

    CamOsMemset(&stFrameCfg0, 0, sizeof(stFrameCfg0));
    CamOsMemset(&stFrameCfg1, 0, sizeof(stFrameCfg1));
    CamOsMemcpy(&stBufExtraConf, pstBufExtraConf, sizeof(stBufExtraConf));
    switch (pstFbcCfg->ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            stFrameCfg0.u16Width = pstFbcCfg->u16Width;
            stFrameCfg0.u16Height = pstFbcCfg->u16Height;
            _MI_SYS_BUF_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFbcData->phyAddr[0], pstFbcData->u32Stride[0], 0);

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
            _MI_SYS_BUF_ClearPadding(&stFrameCfg1, &stBufExtraConf, pstFbcData->phyAddr[1], pstFbcData->u32Stride[1], 0);
            break;
        default:
            stFrameCfg0.u16Width = pstFbcData->u32Stride[0];
            stFrameCfg0.u16Height = pstFbcData->u16Height;
            _MI_SYS_BUF_ClearPadding(&stFrameCfg0, pstBufExtraConf, pstFbcData->phyAddr[0], pstFbcData->u32Stride[0], 0);
            break;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_BUF_PutModParaInfoArray(MI_SYS_BufInfo_t *pstBufInfo, mi_sys_ModParaInfoArray_t *pstArray)
{
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_BUF_ParaInfo_t *pstBufParaInfo;

    if (!pstBufInfo)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstBufRef = CAM_OS_CONTAINER_OF(pstBufInfo, MI_SYS_BUF_Ref_t, bufinfo);
    pstBufParaInfo = pstBufRef->pstBufParaInfo;
    if (!pstBufParaInfo)
    {
        return MI_ERR_SYS_FAILED;
    }

    CamOsRwsemDownWrite(&pstBufParaInfo->pstRwSem);
    CamOsMemcpy(&pstBufParaInfo->stParaInfoArray, pstArray, sizeof(*pstArray));
    pstBufParaInfo->bIsValid = TRUE;
    CamOsRwsemUpWrite(&pstBufParaInfo->pstRwSem);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_BUF_GetModParaInfoArray(MI_SYS_BufInfo_t *pstBufInfo, mi_sys_ModParaInfoArray_t *pstArray)
{
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_BUF_ParaInfo_t *pstBufParaInfo;
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pstBufInfo)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstBufRef = CAM_OS_CONTAINER_OF(pstBufInfo, MI_SYS_BUF_Ref_t, bufinfo);
    pstBufParaInfo = pstBufRef->pstBufParaInfo;
    if (!pstBufParaInfo)
    {
        return MI_ERR_SYS_UNEXIST;
    }

    CamOsRwsemDownRead(&pstBufParaInfo->pstRwSem);
    if (pstBufParaInfo->bIsValid)
    {
        CamOsMemcpy(pstArray, &pstBufParaInfo->stParaInfoArray, sizeof(*pstArray));
    }
    else
    {
        s32Ret = MI_ERR_SYS_UNEXIST;
    }
    CamOsRwsemUpRead(&pstBufParaInfo->pstRwSem);

    return s32Ret;
}
