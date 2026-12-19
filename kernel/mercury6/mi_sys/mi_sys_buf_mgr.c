#include <linux/mm.h>
#include <linux/sched.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_buf_mgr.h"
#include "mi_gfx_datatype.h"
#include "mi_sys_ext_gfx.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"
#include "mdrv_mma_heap.h"
#include "mi_sys_debug.h"

#define _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_ 0x414c4c43
#define __MI_SYS_ALLOCATOR_MAGIC_NUM__ 0x4d414c43
#define __MI_SYS_BUF_REF_MAGIC_NUM__ 0x42554652
#define __MI_SYS_COLLECTION_MAGIC_NUM__ 0x4d434f4c
#define MI_SYS_USR_MAP_REC_MAGIC 0x4d524543

#define MI_SYS_ALIGN_UP(value, align) ((((value) + (align) - 1) / (align)) * (align))

typedef struct MI_SYS_MMAP_PARAM_s
{
    void *key;
    unsigned long vm_start;
    unsigned long vm_end;
    unsigned long content_map_offset;
    unsigned long content_map_len;
    unsigned int skip;
} MI_SYS_MMAP_PARAM_t;

typedef struct mi_sys_user_map_record_s
{
    struct CamOsHListNode_t hentry;
    MI_U32 u32MagicNumber;
    void *key;
    struct file *file;
    MI_BOOL bBoundChk;
    void *mapped_addr;
    unsigned long mapped_length;
    void *user_addr;
    unsigned long user_addr_len;
    MI_SYS_USER_MAP_CTX usr_process_ctx;
    CamOsAtomic_t ref_cnt;
} mi_sys_user_map_record_t;

extern CamOsMemCache_t g_miSysBufrefCachep;
extern MI_U32 g_miSysGfxOpenRef;
extern mi_sys_ModuleDevGfxOps_t mi_sys_gfx_ops;
extern struct MMA_BootArgs_Config mma_config[MAX_MMA_AREAS];
extern int mstar_driver_boot_mma_buffer_num;

void generic_allocation_on_ref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);
void generic_allocation_on_unref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);
void generic_allocation_init(MI_SYS_BufferAllocation_t *pstBufAllocation, buf_allocation_ops_t *ops);
inline MI_S32 generic_allocator_on_ref(struct mi_sys_Allocator_s *pstAllocator);
MI_S32 generic_allocator_on_unref(struct mi_sys_Allocator_s *pstAllocator);
inline void generic_allocator_init(mi_sys_Allocator_t *pstAllocator, buf_allocator_ops_t *ops);
void mi_sys_buf_mgr_fill_bufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameSpecial_t *pstFrameDataInfo, MI_PHY *phyaddr, MI_U8 u8AddrNum);
MI_SYS_BufRef_t *mi_sys_create_bufref(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId);
MI_SYS_BufRef_t *mi_sys_create_realtime_bufref(MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
void mi_sys_release_bufref(MI_SYS_BufRef_t *pstBufRef);
MI_SYS_BufRef_t *mi_sys_dup_bufref(MI_SYS_BufRef_t *pstBufRef, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId);
void mi_sys_init_buf_queue(MI_SYS_BufferQueue_t *pstQueue, MI_ModuleId_e eModuleId, MI_SYS_QueueId_e eQueueId, unsigned char device_id, unsigned char channel_id, unsigned char pass_id, unsigned char port, unsigned char io);
void mi_sys_add_to_queue_head(MI_SYS_BufRef_t *pstBufRef, MI_SYS_BufferQueue_t *pstQueue);
void mi_sys_add_to_queue_tail(MI_SYS_BufRef_t *pstBufRef, MI_SYS_BufferQueue_t *pstQueue);
MI_SYS_BufRef_t *mi_sys_remove_from_queue_head(MI_SYS_BufferQueue_t *pstQueue);
MI_SYS_BufRef_t *mi_sys_remove_from_queue_tail(MI_SYS_BufferQueue_t *pstQueue);
void mi_sys_remove_from_queue(MI_SYS_BufRef_t *pstBufRef, MI_SYS_BufferQueue_t *pstQueue);
MI_U64 mi_sys_calc_buf_size_in_queue(MI_SYS_BufferQueue_t *pstQueue);
MI_S32 mi_sys_attach_allocator_to_collection(mi_sys_Allocator_t *pstAllocator, MI_SYS_Allocator_Collection_t *pstAllocatorCollection);
MI_S32 mi_sys_detach_allocator_from_collection(mi_sys_Allocator_t *pstAllocator, MI_SYS_Allocator_Collection_t *pstAllocatorCollection);
void mi_sys_init_allocator_collection(MI_SYS_Allocator_Collection_t *pstAllocatorCollection);
MI_SYS_BufferAllocation_t *mi_sys_alloc_from_allocator_collection(MI_SYS_Allocator_Collection_t *pstAllocatorCollection, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
void mi_sys_deinit_allocator_collection(MI_SYS_Allocator_Collection_t *pstAllocatorCollection);
static inline long unsigned int _mi_calc_sys_frame_size(MI_SYS_BufFrameConfig_t stFrameConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_FrameSpecial_t *pstFrameDataInfo);
long unsigned int mi_sys_buf_mgr_get_size(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_FrameSpecial_t *pstFrameDataInfo);
MI_SYS_USER_MAP_CTX mi_sys_buf_get_cur_user_map_ctx(void);
int mi_sys_add_record(MI_SYS_MMAP_PARAM_t *pstMmapParam);
void *mi_sys_do_map_user(MI_PHY phy_addr, MI_U32 total_len, MI_U32 b_cache);
void mi_sys_do_unmap_user(void *vir_addr, MI_U32 total_len);
static inline int _mi_sys_try_get_usr_map_addr(void *key, void **pp_user_map_ptr, long unsigned int *pLen);
static inline int _mi_sys_try_unmap_usr_map(void *key, MI_BOOL bForceUnmapAllValue);
static inline int _is_in_mi_sys_mma_heap_range(MI_PHY cpu_bus_addr, MI_U32 u32Size);
int mi_sys_check_addr_range_mapable(MI_PHY cpu_bus_addr, MI_U32 u32Size);
static inline int mi_sys_map_phy_addr(MI_PHY phy_addr, MI_U32 total_len, void **pp_virt_addr, unsigned int ops_flag, void *key);
int mi_sys_buf_mgr_user_map(MI_PHY phy_addr, MI_U32 total_len, void **pp_user_map_ptr, void *key, unsigned int ops_flag);
int mi_sys_buf_mgr_user_unmap(void *key, MI_BOOL bForceUnmapAllValue);
int mi_sys_buf_mgr_vmap_kern(MI_PHY phyAddr, unsigned int size, void **pp_kern_map_ptr, unsigned int ops_flag);
int mi_sys_buf_mgr_vunmap_kern(void *va_in_kern);
MI_S32 mi_sys_buf_map_kern_va(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bFlushCache);
static inline void _mi_sys_QuickClearBuf(MI_GFX_Surface_t *p_dstSurf, MI_GFX_Rect_t *p_rect, MI_U32 color);
static inline void _mi_sys_clear_padding(MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_PHY u64PHYADDR, MI_U32 u32Stride, MI_U32 color);
MI_U32 _mi_clear_framebuf_pading_area(MI_SYS_FrameData_t *pstFrameData, MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

CamOsTsem_t g_miSysUserMapHashSemphore;

CamOsAtomic_t g_bufRefcount;
CamOsAtomic_t g_bufcount;

void generic_allocation_on_ref(struct MI_SYS_BufferAllocation_s *pstBufAllocation)
{
    int ref_cnt;

    MI_SYS_BUG_ON(40, !pstBufAllocation);
    MI_SYS_BUG_ON(41, pstBufAllocation->ops.OnRef != generic_allocation_on_ref);
    MI_SYS_BUG_ON(42, pstBufAllocation->u32MagicNumber != _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_);
    ref_cnt = CamOsAtomicIncReturn(&pstBufAllocation->ref_cnt);

    MI_SYS_BUG_ON(45, ref_cnt <= 0);
}
EXPORT_SYMBOL(generic_allocation_on_ref);

void generic_allocation_on_unref(struct MI_SYS_BufferAllocation_s *pstBufAllocation)
{
    int ref_cnt;

    MI_SYS_BUG_ON(52, !pstBufAllocation);
    MI_SYS_BUG_ON(53, pstBufAllocation->ops.OnUnref != generic_allocation_on_unref);
    MI_SYS_BUG_ON(54, pstBufAllocation->u32MagicNumber != _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_);

    ref_cnt = CamOsAtomicDecReturn(&pstBufAllocation->ref_cnt);

    MI_SYS_BUG_ON(58, ref_cnt < 0);
    if (ref_cnt == 0)
    {
        pstBufAllocation->ops.OnRelease(pstBufAllocation);
    }
}
EXPORT_SYMBOL(generic_allocation_on_unref);

void generic_allocation_init(MI_SYS_BufferAllocation_t *pstBufAllocation, buf_allocation_ops_t *ops)
{
    MI_SYS_BUG_ON(69, !pstBufAllocation);
    MI_SYS_BUG_ON(70, !ops);
    MI_SYS_BUG_ON(71, !ops->OnRef || !ops->OnUnref || !ops->OnRelease);

    pstBufAllocation->u32MagicNumber = _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_;
    pstBufAllocation->ops = *ops;
    CamOsAtomicSet(&pstBufAllocation->ref_cnt, 0);
}
EXPORT_SYMBOL(generic_allocation_init);

inline MI_S32 generic_allocator_on_ref(struct mi_sys_Allocator_s *pstAllocator)
{
    int ref_cnt;

    MI_SYS_BUG_ON(82, !pstAllocator);
    MI_SYS_BUG_ON(83, !pstAllocator->ops || pstAllocator->ops->OnRef != generic_allocator_on_ref);

    ref_cnt = CamOsAtomicIncReturn(&pstAllocator->ref_cnt);

    MI_SYS_BUG_ON(87, ref_cnt <= 0);

    return MI_SUCCESS;
}
EXPORT_SYMBOL(generic_allocator_on_ref);

MI_S32 generic_allocator_on_unref(struct mi_sys_Allocator_s *pstAllocator)
{
    int ref_cnt;

    MI_SYS_BUG_ON(95, !pstAllocator);
    MI_SYS_BUG_ON(96, !pstAllocator->ops || (pstAllocator->ops->OnUnref != generic_allocator_on_unref));

    ref_cnt = CamOsAtomicDecReturn(&pstAllocator->ref_cnt);

    MI_SYS_BUG_ON(100, ref_cnt < 0);
    if (ref_cnt == 0)
    {
        pstAllocator->ops->OnRelease(pstAllocator);
    }

    return MI_SUCCESS;
}
EXPORT_SYMBOL(generic_allocator_on_unref);

inline void generic_allocator_init(mi_sys_Allocator_t *pstAllocator, buf_allocator_ops_t *ops)
{
    MI_SYS_BUG_ON(110, !pstAllocator);

    MI_SYS_BUG_ON(112, !ops || !ops->OnRef || !ops->OnUnref || !ops->OnRelease || !ops->alloc || !ops->suit_bufconfig);

    pstAllocator->u32MagicNumber = __MI_SYS_ALLOCATOR_MAGIC_NUM__;
    CAM_OS_INIT_LIST_HEAD(&pstAllocator->list);
    CamOsAtomicSet(&pstAllocator->ref_cnt, 0);
    pstAllocator->ops = ops;
}
EXPORT_SYMBOL(generic_allocator_init);

void mi_sys_buf_mgr_fill_bufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameSpecial_t *pstFrameDataInfo, MI_PHY *phyaddr, MI_U8 u8AddrNum)
{
    MI_SYS_BUG_ON(133, !pstBufInfo);
    MI_SYS_BUG_ON(134, !pstBufConfig);
    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME || pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        MI_SYS_BUG_ON(138, !pstFrameDataInfo && pstBufConfig->bDirectBuf == FALSE);
    }

    memset(pstBufInfo, 0, sizeof(*pstBufInfo));

    pstBufInfo->eBufType = pstBufConfig->eBufType;
    pstBufInfo->u64Pts = pstBufConfig->u64TargetPts;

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
        memset(pstBufInfo, 0, sizeof(*pstBufInfo));
        pstBufInfo->eBufType = pstBufConfig->eBufType;
        pstBufInfo->u64Pts = pstBufConfig->u64TargetPts;
        memcpy(&pstBufInfo->stFbcData, &pstBufConfig->stFbcCfg, sizeof(MI_SYS_FbcData_t));
    }
    else
    {
        MI_SYS_BUG_ON(243, 1);
    }
}

MI_SYS_BufRef_t *mi_sys_create_bufref(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId)
{
    MI_SYS_BufRef_t *pstBufRef;

    MI_SYS_BUG_ON(252, !pstBufAllocation);
    MI_SYS_BUG_ON(253, !pstBufConfig);

    pstBufRef = CamOsMemCacheAlloc(&g_miSysBufrefCachep);
    if (!pstBufRef)
    {
        DBG_ERR(258, "Create BufRef Faild\n");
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

MI_SYS_BufRef_t *mi_sys_create_realtime_bufref(MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_FrameSpecial_t stFrameDataInfo;

    MI_SYS_BUG_ON(280, !pstBufConfig);
    MI_SYS_BUG_ON(281, !pstBufExtraConf);

    MI_SYS_BUG_ON(283, pstBufConfig->eBufType != E_MI_SYS_BUFDATA_FRAME);

    pstBufRef = CamOsMemCacheAlloc(&g_miSysBufrefCachep);
    if (!pstBufRef)
    {
        return NULL;
    }

    _mi_calc_sys_frame_size(pstBufConfig->stFrameCfg, pstBufExtraConf, &stFrameDataInfo);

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

void mi_sys_release_bufref(MI_SYS_BufRef_t *pstBufRef)
{
    MI_SYS_BUG_ON(333, !CAM_OS_LIST_EMPTY(&pstBufRef->list));
    MI_SYS_BUG_ON(334, pstBufRef->u32MagicNumber != __MI_SYS_BUF_REF_MAGIC_NUM__);

    if (pstBufRef->onRelCB)
    {
        pstBufRef->onRelCB(pstBufRef, pstBufRef->pCBData);
    }
    if (pstBufRef->pstBufAllocation)
    {
        pstBufRef->pstBufAllocation->ops.OnUnref(pstBufRef->pstBufAllocation);
    }

    MI_SYS_POISON(345, pstBufRef);
    CamOsMemCacheFree(&g_miSysBufrefCachep, pstBufRef);
}

MI_SYS_BufRef_t *mi_sys_dup_bufref(MI_SYS_BufRef_t *pstBufRef, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId)
{
    MI_SYS_BufRef_t *pstDuppedBufRef;

    MI_SYS_BUG_ON(353, NULL == pstBufRef);

    pstDuppedBufRef = CamOsMemCacheAlloc(&g_miSysBufrefCachep);
    if (!pstDuppedBufRef)
    {
        DBG_ERR(358, " fail\n");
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
        MI_SYS_BUG_ON(375, pstBufRef->bufinfo.eBufType != E_MI_SYS_BUFDATA_FRAME || pstBufRef->bufinfo.stFrameData.ePhylayoutType != REALTIME_FRAME_DATA || pstBufRef->bufinfo.stFrameData.pVirAddr[0] != MI_SYS_REALTIME_MAGIC_VADDR);
    }

    return pstDuppedBufRef;
}

void mi_sys_init_buf_queue(MI_SYS_BufferQueue_t *pstQueue, MI_ModuleId_e eModuleId, MI_SYS_QueueId_e eQueueId, unsigned char device_id, unsigned char channel_id, unsigned char pass_id, unsigned char port, unsigned char io)
{
    MI_SYS_BUG_ON(387, !pstQueue);
    CAM_OS_INIT_LIST_HEAD(&pstQueue->list);
    pstQueue->queue_buf_count = 0;
    CamOsMutexInit(&pstQueue->mtx);

    pstQueue->module_id = eModuleId;
    pstQueue->queue_id = eQueueId;
    pstQueue->device_id = device_id;
    pstQueue->channel_id = channel_id;
    pstQueue->pass_id = pass_id;
    pstQueue->port = port;
    pstQueue->io = io;
    CamOsConditionInit(&pstQueue->dump_buffer_wq);
}

void mi_sys_add_to_queue_head(MI_SYS_BufRef_t *pstBufRef, MI_SYS_BufferQueue_t *pstQueue)
{
    MI_SYS_BUG_ON(407, !pstQueue || !pstBufRef);

    MI_SYS_BUG_ON(409, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    MI_SYS_BUG_ON(412, !CAM_OS_LIST_EMPTY(&pstBufRef->list));
    CAM_OS_LIST_ADD(&pstBufRef->list, &pstQueue->list);

    pstBufRef->is_dumped = FALSE;
    pstQueue->dump_buffer_wq_cond = TRUE;
    pstQueue->queue_buf_count++;

    MI_SYS_BUG_ON(419, pstQueue->queue_buf_count <= 0);

    CamOsMutexUnlock(&pstQueue->mtx);
}

void mi_sys_add_to_queue_tail(MI_SYS_BufRef_t *pstBufRef, MI_SYS_BufferQueue_t *pstQueue)
{
    MI_SYS_BUG_ON(450, !pstQueue || !pstBufRef);

    MI_SYS_BUG_ON(452, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    MI_SYS_BUG_ON(455, !CAM_OS_LIST_EMPTY(&pstBufRef->list));
    CAM_OS_LIST_ADD_TAIL(&pstBufRef->list, &pstQueue->list);
    pstBufRef->is_dumped = FALSE;
    pstQueue->dump_buffer_wq_cond = TRUE;
    pstQueue->queue_buf_count++;
    MI_SYS_BUG_ON(460, pstQueue->queue_buf_count <= 0);

    CamOsMutexUnlock(&pstQueue->mtx);
}

MI_SYS_BufRef_t *mi_sys_remove_from_queue_head(MI_SYS_BufferQueue_t *pstQueue)
{
    MI_SYS_BufRef_t *pstBufRef = NULL;

    MI_SYS_BUG_ON(507, !pstQueue);

    MI_SYS_BUG_ON(509, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    if (CAM_OS_LIST_EMPTY(&pstQueue->list))
    {
        MI_SYS_BUG_ON(514, pstQueue->queue_buf_count != 0);
    }
    else
    {
        pstBufRef = CAM_OS_LIST_FIRST_ENTRY(&pstQueue->list, MI_SYS_BufRef_t, list);
        CAM_OS_LIST_DEL(&pstBufRef->list);
        CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);

        MI_SYS_BUG_ON(522, pstQueue->queue_buf_count <= 0);
        pstQueue->queue_buf_count--;
    }

    CamOsMutexUnlock(&pstQueue->mtx);

    return pstBufRef;
}

MI_SYS_BufRef_t *mi_sys_remove_from_queue_tail(MI_SYS_BufferQueue_t *pstQueue)
{
    MI_SYS_BufRef_t *pstBufRef = NULL;

    MI_SYS_BUG_ON(568, !pstQueue);

    MI_SYS_BUG_ON(570, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    if (CAM_OS_LIST_EMPTY(&pstQueue->list))
    {
        MI_SYS_BUG_ON(575, pstQueue->queue_buf_count != 0);
    }
    else
    {
        pstBufRef = CAM_OS_LIST_LAST_ENTRY(&pstQueue->list, MI_SYS_BufRef_t, list);
        CAM_OS_LIST_DEL(&pstBufRef->list);
        CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);

        MI_SYS_BUG_ON(583, pstQueue->queue_buf_count <= 0);
        pstQueue->queue_buf_count--;
    }

    CamOsMutexUnlock(&pstQueue->mtx);

    return pstBufRef;
}

void mi_sys_remove_from_queue(MI_SYS_BufRef_t *pstBufRef, MI_SYS_BufferQueue_t *pstQueue)
{
    int found = 0;
    struct CamOsListHead_t *pos;

    MI_SYS_BUG_ON(625, !pstQueue);
    MI_SYS_BUG_ON(626, !pstBufRef);

    MI_SYS_BUG_ON(628, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    CAM_OS_LIST_FOR_EACH(pos, &pstQueue->list)
    {
        if (pos == &pstBufRef->list)
        {
            found = 1;
            break;
        }
    }

    MI_SYS_BUG_ON(639, !found);
    MI_SYS_BUG_ON(640, pstQueue->queue_buf_count <= 0);
    pstQueue->queue_buf_count--;
    CAM_OS_LIST_DEL(&pstBufRef->list);
    CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);

    CamOsMutexUnlock(&pstQueue->mtx);
}

MI_U64 mi_sys_calc_buf_size_in_queue(MI_SYS_BufferQueue_t *pstQueue)
{
    struct CamOsListHead_t *pos;
    MI_SYS_BufRef_t *pstBufRef;
    MI_U64 totalBufSizeInQueue;

    MI_SYS_BUG_ON(688, !pstQueue);

    MI_SYS_BUG_ON(690, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);
    totalBufSizeInQueue = 0;
    CAM_OS_LIST_FOR_EACH(pos, &pstQueue->list)
    {
        pstBufRef = CAM_OS_LIST_ENTRY(pos, MI_SYS_BufRef_t, list);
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
            DBG_WRN(719, "Current eBufType:%d not support!\n", pstBufRef->bufinfo.eBufType);
        }
    }

    MI_SYS_BUG_ON(722, pstQueue->queue_buf_count < 0);
    CamOsMutexUnlock(&pstQueue->mtx);

    return totalBufSizeInQueue;
}

MI_S32 mi_sys_attach_allocator_to_collection(mi_sys_Allocator_t *pstAllocator, MI_SYS_Allocator_Collection_t *pstAllocatorCollection)
{
    MI_SYS_AllocatorRef_t *pstAllocatorRef;
    MI_SYS_AllocatorRef_t *tmp_pstAllocatorRef;
    struct CamOsListHead_t *pos;
    int count = 0;

    MI_SYS_BUG_ON(736, !pstAllocator);
    MI_SYS_BUG_ON(737, !pstAllocatorCollection);
    MI_SYS_BUG_ON(738, pstAllocatorCollection->u32MagicNumber != __MI_SYS_COLLECTION_MAGIC_NUM__);
    pstAllocatorRef = CamOsMemAlloc(sizeof(MI_SYS_AllocatorRef_t));
    if (!pstAllocatorRef)
    {
        DBG_ERR(742, " fail\n");
        return MI_ERR_SYS_NOMEM;
    }

    pstAllocatorRef->pstAllocator = pstAllocator;
    MI_SYS_BUG_ON(747, !pstAllocatorRef->pstAllocator->ops || !pstAllocatorRef->pstAllocator->ops->OnRef);
    pstAllocatorRef->pstAllocator->ops->OnRef(pstAllocatorRef->pstAllocator);
    CamOsTsemDown(&pstAllocatorCollection->semlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstAllocatorCollection->list)
    {
        tmp_pstAllocatorRef = CAM_OS_LIST_ENTRY(pos, MI_SYS_AllocatorRef_t, list);
        MI_SYS_BUG_ON(753, tmp_pstAllocatorRef->pstAllocator == NULL || tmp_pstAllocatorRef->pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

        count++;
        MI_SYS_BUG_ON(756, pstAllocatorCollection->collection_size < count);
        if (tmp_pstAllocatorRef->pstAllocator == pstAllocator)
        {
            CamOsTsemUp(&pstAllocatorCollection->semlock);
            MI_SYS_BUG_ON(760, !tmp_pstAllocatorRef->pstAllocator->ops || !tmp_pstAllocatorRef->pstAllocator->ops->OnUnref);
            tmp_pstAllocatorRef->pstAllocator->ops->OnUnref(tmp_pstAllocatorRef->pstAllocator);
            CamOsMemRelease(pstAllocatorRef);
            return MI_SUCCESS;
        }
    }

    MI_SYS_BUG_ON(766, count != pstAllocatorCollection->collection_size);
    CAM_OS_LIST_ADD_TAIL(&pstAllocatorRef->list, &pstAllocatorCollection->list);
    pstAllocatorCollection->collection_size++;
    CamOsTsemUp(&pstAllocatorCollection->semlock);
    return MI_SUCCESS;
}

MI_S32 mi_sys_detach_allocator_from_collection(mi_sys_Allocator_t *pstAllocator, MI_SYS_Allocator_Collection_t *pstAllocatorCollection)
{
    MI_SYS_AllocatorRef_t *pstAllocatorRef;
    struct CamOsListHead_t *pos, *q;
    int count = 0;

    MI_SYS_BUG_ON(780, !pstAllocator);
    MI_SYS_BUG_ON(781, !pstAllocatorCollection);
    MI_SYS_BUG_ON(782, pstAllocatorCollection->u32MagicNumber != __MI_SYS_COLLECTION_MAGIC_NUM__);

    CamOsTsemDown(&pstAllocatorCollection->semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &pstAllocatorCollection->list)
    {
        pstAllocatorRef = CAM_OS_LIST_ENTRY(pos, MI_SYS_AllocatorRef_t, list);
        MI_SYS_BUG_ON(788, pstAllocatorRef->pstAllocator == NULL || pstAllocatorRef->pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

        count++;
        MI_SYS_BUG_ON(791, pstAllocatorCollection->collection_size < count);

        if (pstAllocatorRef->pstAllocator == pstAllocator)
        {
            CAM_OS_LIST_DEL(pos);
            pstAllocatorCollection->collection_size--;

            CamOsTsemUp(&pstAllocatorCollection->semlock);

            MI_SYS_BUG_ON(801, !pstAllocatorRef->pstAllocator->ops || !pstAllocatorRef->pstAllocator->ops->OnUnref);
            pstAllocatorRef->pstAllocator->ops->OnUnref(pstAllocatorRef->pstAllocator);
            CamOsMemRelease(pstAllocatorRef);

            return MI_SUCCESS;
        }
    }

    MI_SYS_BUG_ON(808, count != pstAllocatorCollection->collection_size);
    CamOsTsemUp(&pstAllocatorCollection->semlock);
    DBG_ERR(810, "fail \n");
    return MI_ERR_SYS_UNEXIST;
}

void mi_sys_init_allocator_collection(MI_SYS_Allocator_Collection_t *pstAllocatorCollection)
{
    MI_SYS_BUG_ON(816, !pstAllocatorCollection);
    CAM_OS_INIT_LIST_HEAD(&pstAllocatorCollection->list);
    pstAllocatorCollection->collection_size = 0;
    pstAllocatorCollection->u32MagicNumber = __MI_SYS_COLLECTION_MAGIC_NUM__;
    CamOsTsemInit(&pstAllocatorCollection->semlock, 1);
}

MI_SYS_BufferAllocation_t *mi_sys_alloc_from_allocator_collection(MI_SYS_Allocator_Collection_t *pstAllocatorCollection, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_AllocatorRef_t *pstAllocatorRef;
    struct CamOsListHead_t *pos;
    int count = 0;
    int suitBest = (int)0x80000000;
    mi_sys_Allocator_t *pstAllocatorSuitBest = NULL;
    int suitCur;
    MI_SYS_BufferAllocation_t *allocation;

    MI_SYS_BUG_ON(835, !pstAllocatorCollection);
    MI_SYS_BUG_ON(836, pstAllocatorCollection->u32MagicNumber != __MI_SYS_COLLECTION_MAGIC_NUM__);
    MI_SYS_BUG_ON(837, !pstBufConfig);
    MI_SYS_BUG_ON(838, !pstBufExtraConf);

    CamOsTsemDown(&pstAllocatorCollection->semlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstAllocatorCollection->list)
    {
        pstAllocatorRef = CAM_OS_LIST_ENTRY(pos, MI_SYS_AllocatorRef_t, list);
        MI_SYS_BUG_ON(844, pstAllocatorRef->pstAllocator == NULL || pstAllocatorRef->pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

        count++;
        MI_SYS_BUG_ON(847, pstAllocatorCollection->collection_size < count);
        MI_SYS_BUG_ON(848, !pstAllocatorRef->pstAllocator->ops || !pstAllocatorRef->pstAllocator->ops->suit_bufconfig);
        suitCur = pstAllocatorRef->pstAllocator->ops->suit_bufconfig(pstAllocatorRef->pstAllocator, pstBufConfig);
        if (suitCur > suitBest)
        {
            if (pstAllocatorSuitBest)
            {
                pstAllocatorSuitBest->ops->OnUnref(pstAllocatorSuitBest);
            }
            pstAllocatorSuitBest = pstAllocatorRef->pstAllocator;
            pstAllocatorSuitBest->ops->OnRef(pstAllocatorSuitBest);
            suitBest = suitCur;
        }
    }
    MI_SYS_BUG_ON(861, count != pstAllocatorCollection->collection_size);
    CamOsTsemUp(&pstAllocatorCollection->semlock);

    if (pstAllocatorSuitBest)
    {
        allocation = pstAllocatorSuitBest->ops->alloc(pstAllocatorSuitBest, "allocator_collection", pstBufConfig, pstBufExtraConf);

        pstAllocatorSuitBest->ops->OnUnref(pstAllocatorSuitBest);
        return allocation;
    }

    return NULL;
}

void mi_sys_deinit_allocator_collection(MI_SYS_Allocator_Collection_t *pstAllocatorCollection)
{
    MI_SYS_AllocatorRef_t *pstAllocatorRef;

    MI_SYS_BUG_ON(881, !pstAllocatorCollection);
    MI_SYS_BUG_ON(882, pstAllocatorCollection->u32MagicNumber != __MI_SYS_COLLECTION_MAGIC_NUM__);

    CamOsTsemDown(&pstAllocatorCollection->semlock);
    while (!CAM_OS_LIST_EMPTY(&pstAllocatorCollection->list))
    {
        MI_SYS_BUG_ON(887, pstAllocatorCollection->collection_size <= 0);
        pstAllocatorRef = CAM_OS_LIST_FIRST_ENTRY(&pstAllocatorCollection->list, MI_SYS_AllocatorRef_t, list);
        MI_SYS_BUG_ON(889, pstAllocatorRef->pstAllocator == NULL || pstAllocatorRef->pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

        CAM_OS_LIST_DEL(&pstAllocatorRef->list);
        pstAllocatorCollection->collection_size--;

        MI_SYS_BUG_ON(895, !pstAllocatorRef->pstAllocator->ops || !pstAllocatorRef->pstAllocator->ops->OnUnref);
        pstAllocatorRef->pstAllocator->ops->OnUnref(pstAllocatorRef->pstAllocator);
        CamOsMemRelease(pstAllocatorRef);
    }
    MI_SYS_BUG_ON(899, pstAllocatorCollection->collection_size);
    CamOsTsemUp(&pstAllocatorCollection->semlock);
    CamOsTsemDeinit(&pstAllocatorCollection->semlock);
}

static inline long unsigned int _mi_calc_sys_frame_size(MI_SYS_BufFrameConfig_t stFrameConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_FrameSpecial_t *pstFrameDataInfo)
{
    MI_U16 u16Width = stFrameConfig.u16Width;
    MI_U16 u16Height = stFrameConfig.u16Height;
    long unsigned int size = 0;

    MI_SYS_BUG_ON(915, !u16Width || !u16Height);

    memset(pstFrameDataInfo, 0, sizeof(*pstFrameDataInfo));

    if (E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == stFrameConfig.eFormat
        || E_MI_SYS_PIXEL_FRAME_YUV422_UYVY == stFrameConfig.eFormat
        || E_MI_SYS_PIXEL_FRAME_YUV422_YVYU == stFrameConfig.eFormat
        || E_MI_SYS_PIXEL_FRAME_YUV422_VYUY == stFrameConfig.eFormat)
    {
        u16Width = MI_SYS_ALIGN_UP(u16Width, 2);

        size = MI_SYS_ALIGN_UP(u16Width * 2U, pstBufExtraConf->u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, pstBufExtraConf->u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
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
    else
    {
        DBG_ERR(1131, "pixel format %d err\n", stFrameConfig.eFormat);
        MI_SYS_BUG_ON(1132, 1);
    }

    MI_SYS_BUG_ON(1135, !size);
    pstFrameDataInfo->u32BufSize = size;
    return size;
}

long unsigned int mi_sys_buf_mgr_get_size(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_FrameSpecial_t *pstFrameDataInfo)
{
    long unsigned int size_to_alloc = 0;

    MI_SYS_BUG_ON(1145, !pstBufConfig);
    MI_SYS_BUG_ON(1146, !pstBufExtraConf);
    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        size_to_alloc = pstBufConfig->stRawCfg.u32Size;
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        size_to_alloc = _mi_calc_sys_frame_size(pstBufConfig->stFrameCfg, pstBufExtraConf, pstFrameDataInfo);
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META)
    {
        size_to_alloc = pstBufConfig->stMetaCfg.u32Size;
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        size_to_alloc = _mi_calc_sys_frame_size(pstBufConfig->stMultiPlaneCfg.stFrameCfg, pstBufExtraConf, pstFrameDataInfo);
    }
    else
    {
        MI_SYS_BUG_ON(1166, 1);
    }

    MI_SYS_BUG_ON(1169, !size_to_alloc);

    return size_to_alloc;
}

MI_SYS_USER_MAP_CTX mi_sys_buf_get_cur_user_map_ctx(void)
{
    return (MI_SYS_USER_MAP_CTX)current->mm;
}

static struct CamOsHListHead_t g_mi_sys_user_map_addr_hash[256];

int mi_sys_add_record(MI_SYS_MMAP_PARAM_t *pstMmapParam)
{
    mi_sys_user_map_record_t *pUsrMapRecord;

    MI_SYS_BUG_ON(1214, !pstMmapParam);

    CamOsTsemDown(&g_miSysUserMapHashSemphore);

    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_user_map_addr_hash, pUsrMapRecord, hentry, (u32)pstMmapParam->key)
    {
        if (pUsrMapRecord->key == pstMmapParam->key
            && pUsrMapRecord->usr_process_ctx == mi_sys_buf_get_cur_user_map_ctx())
        {
            MI_SYS_BUG_ON(1223, 1);
        }
    }

    pUsrMapRecord = CamOsMemAlloc(sizeof(mi_sys_user_map_record_t));
    if (!pUsrMapRecord)
    {
        CamOsTsemUp(&g_miSysUserMapHashSemphore);
        MI_SYS_BUG_ON(1231, !pUsrMapRecord);
    }

    pUsrMapRecord->u32MagicNumber = MI_SYS_USR_MAP_REC_MAGIC;
    CamOsAtomicSet(&pUsrMapRecord->ref_cnt, 0);

    MI_SYS_BUG_ON(1237, pstMmapParam->content_map_offset & ~PAGE_MASK);
    MI_SYS_BUG_ON(1238, pstMmapParam->content_map_len == 0 || (pstMmapParam->content_map_len & ~PAGE_MASK));

    pUsrMapRecord->mapped_addr = (void *)pstMmapParam->vm_start;
    pUsrMapRecord->mapped_length = pstMmapParam->vm_end - pstMmapParam->vm_start;

    pUsrMapRecord->user_addr = (void *)(pstMmapParam->vm_start + pstMmapParam->content_map_offset);
    pUsrMapRecord->user_addr_len = pstMmapParam->content_map_len;
    pUsrMapRecord->usr_process_ctx = mi_sys_buf_get_cur_user_map_ctx();
    pUsrMapRecord->key = pstMmapParam->key;

    CAM_OS_HASH_ADD(g_mi_sys_user_map_addr_hash, &pUsrMapRecord->hentry, (u32)pUsrMapRecord->key);
    CamOsTsemUp(&g_miSysUserMapHashSemphore);

    return 0;
}

void *mi_sys_do_map_user(MI_PHY phy_addr, MI_U32 total_len, MI_U32 b_cache)
{
    return CamOsMemFromUserModeMap(phy_addr, total_len, b_cache);
}

void mi_sys_do_unmap_user(void *vir_addr, MI_U32 total_len)
{
    CamOsMemFromUserModeUnmap(vir_addr, total_len);
}

static inline int _mi_sys_try_get_usr_map_addr(void *key, void **pp_user_map_ptr, long unsigned int *pLen)
{
    mi_sys_user_map_record_t *pUsrMapRecord;

    CamOsTsemDown(&g_miSysUserMapHashSemphore);

    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_user_map_addr_hash, pUsrMapRecord, hentry, (u32)key)
    {
        MI_SYS_BUG_ON(1272, pUsrMapRecord->u32MagicNumber != MI_SYS_USR_MAP_REC_MAGIC);
        if (pUsrMapRecord->key == key && pUsrMapRecord->usr_process_ctx == mi_sys_buf_get_cur_user_map_ctx())
        {
            *pp_user_map_ptr = pUsrMapRecord->user_addr;
            *pLen = pUsrMapRecord->user_addr_len;
            CamOsAtomicIncReturn(&pUsrMapRecord->ref_cnt);
            CamOsTsemUp(&g_miSysUserMapHashSemphore);
            return MI_SUCCESS;
        }
    }

    *pp_user_map_ptr = NULL;
    CamOsTsemUp(&g_miSysUserMapHashSemphore);
    return MI_ERR_SYS_UNEXIST;
}

static inline int _mi_sys_try_unmap_usr_map(void *key, MI_BOOL bForceUnmapAllValue)
{
    mi_sys_user_map_record_t *pUsrMapRecord;
    MI_BOOL bMapRecFind = FALSE;

    CamOsTsemDown(&g_miSysUserMapHashSemphore);
RESCAN:
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_user_map_addr_hash, pUsrMapRecord, hentry, (u32)key)
    {
        MI_SYS_BUG_ON(1296, pUsrMapRecord->u32MagicNumber != MI_SYS_USR_MAP_REC_MAGIC);

        if (pUsrMapRecord->key == key)
        {
            if (bForceUnmapAllValue)
            {
                CamOsAtomicSet(&pUsrMapRecord->ref_cnt, 0);
                CAM_OS_HASH_DEL(&pUsrMapRecord->hentry);
                mi_sys_do_unmap_user(pUsrMapRecord->mapped_addr, pUsrMapRecord->mapped_length);
                MI_SYS_POISON(1307, pUsrMapRecord);
                CamOsMemRelease(pUsrMapRecord);
                bMapRecFind = TRUE;
                goto RESCAN;
            }
            else
            {
                if (pUsrMapRecord->usr_process_ctx == mi_sys_buf_get_cur_user_map_ctx())
                {
                    if (CamOsAtomicDecReturn(&pUsrMapRecord->ref_cnt) <= 0)
                    {
                        MI_SYS_BUG_ON(1329, CamOsAtomicRead(&pUsrMapRecord->ref_cnt) != 0);
                        CAM_OS_HASH_DEL(&pUsrMapRecord->hentry);
                        mi_sys_do_unmap_user(pUsrMapRecord->mapped_addr, pUsrMapRecord->mapped_length);
                        MI_SYS_POISON(1332, pUsrMapRecord);
                        CamOsMemRelease(pUsrMapRecord);
                    }
                    goto RET_SUCCESS;
                }
            }
        }
    }

    if (bMapRecFind)
    {
        goto RET_SUCCESS;
    }
    goto RET_UNEXIST;

RET_SUCCESS:
    CamOsTsemUp(&g_miSysUserMapHashSemphore);
    return MI_SUCCESS;

RET_UNEXIST:
    CamOsTsemUp(&g_miSysUserMapHashSemphore);
    return MI_ERR_SYS_UNEXIST;
}

static inline int _is_in_mi_sys_mma_heap_range(MI_PHY cpu_bus_addr, MI_U32 u32Size)
{
    int i;
    MI_PHY begCpuBusAddr;
    MI_PHY endCpuBusAddr;

    if (&mstar_driver_boot_mma_buffer_num == NULL || mma_config == NULL)
    {
        return 1;
    }

    MI_SYS_BUG_ON(1366, mstar_driver_boot_mma_buffer_num > MAX_MMA_AREAS);

    begCpuBusAddr = cpu_bus_addr;
    endCpuBusAddr = cpu_bus_addr + u32Size;

    for (i = 0; i < mstar_driver_boot_mma_buffer_num; i++)
    {
        if (mma_config[i].size == 0)
        {
            continue;
        }
        if (begCpuBusAddr >= mma_config[i].reserved_start
            && endCpuBusAddr <= mma_config[i].reserved_start + mma_config[i].size)
        {
            return 1;
        }
    }

    DBG_INFO(1383, "No found cpu_bus_addr = %llx, end_cpu_bus_addr = %llx\n", cpu_bus_addr, endCpuBusAddr);

    for (i = 0; i < mstar_driver_boot_mma_buffer_num; i++)
    {
        DBG_INFO(1387, "mma_config[%d].reserved_start = %lx, reserved_end = %lx\n", i, mma_config[i].reserved_start,
                 mma_config[i].reserved_start + mma_config[i].size);
    }

    return 0;
}

int mi_sys_check_addr_range_mapable(MI_PHY cpu_bus_addr, MI_U32 u32Size)
{
    MI_SYS_BUG_ON(1395, u32Size == 0 || cpu_bus_addr == 0);

    if (_is_in_mi_sys_mma_heap_range(cpu_bus_addr, u32Size))
    {
        return 1;
    }

    if (!pfn_valid(__phys_to_pfn(cpu_bus_addr)))
    {
        return 1;
    }

    return _is_in_mi_sys_mma_heap_range(cpu_bus_addr, u32Size);
}

static inline int mi_sys_map_phy_addr(MI_PHY phy_addr, MI_U32 total_len, void **pp_virt_addr, unsigned int ops_flag, void *key)
{
    MI_SYS_MMAP_PARAM_t *stMapParam;

    stMapParam = CamOsMemAlloc(sizeof(MI_SYS_MMAP_PARAM_t));
    if (!stMapParam)
    {
        *pp_virt_addr = NULL;
        DBG_ERR(1418, "CamOsMemAlloc fail\n");
        return MI_ERR_SYS_FAILED;
    }

    if (!(ops_flag & 0x1) && !mi_sys_check_addr_range_mapable(phy_addr, total_len))
    {
        DBG_ERR(1424, "mi_sys_check_page_range_mapable failed\n");
        CamOsMemRelease(stMapParam);
        MI_SYS_BUG_ON(1426, 1);
    }

    *pp_virt_addr = mi_sys_do_map_user(phy_addr, total_len, TRUE);

    if (!*pp_virt_addr)
    {
        goto RET_BUSY;
    }

    MI_SYS_BUG_ON(1437, total_len == 0);
    stMapParam->key = key;
    stMapParam->vm_start = (unsigned long)*pp_virt_addr;
    stMapParam->vm_end = (unsigned long)*pp_virt_addr + total_len;
    stMapParam->content_map_offset = 0;
    stMapParam->content_map_len = total_len;

    if (ops_flag & 0x2)
    {
        stMapParam->skip = 0x2;
    }
    else
    {
        stMapParam->skip = 0;
    }

    mi_sys_add_record(stMapParam);
    CamOsMemRelease(stMapParam);
    return MI_SUCCESS;

RET_BUSY:
    CamOsMemRelease(stMapParam);
    return MI_ERR_SYS_BUSY;
}

int mi_sys_buf_mgr_user_map(MI_PHY phy_addr, MI_U32 total_len, void **pp_user_map_ptr, void *key, unsigned int ops_flag)
{
    int ret;
    long unsigned int len;

    total_len = PAGE_ALIGN(total_len);

    ret = _mi_sys_try_get_usr_map_addr(key, pp_user_map_ptr, &len);
    if (ret != MI_SUCCESS)
    {
        ret = mi_sys_map_phy_addr(phy_addr, total_len, pp_user_map_ptr, ops_flag, key);
        if (ret != MI_SUCCESS)
        {
            goto RET;
        }

        ret = _mi_sys_try_get_usr_map_addr(key, pp_user_map_ptr, &len);
        MI_SYS_BUG_ON(1474, ret != MI_SUCCESS);
    }
    MI_SYS_BUG_ON(1476, len != total_len);

RET:
    return ret;
}

int mi_sys_buf_mgr_user_unmap(void *key, MI_BOOL bForceUnmapAllValue)
{
    return _mi_sys_try_unmap_usr_map(key, bForceUnmapAllValue);
}

int mi_sys_buf_mgr_vmap_kern(MI_PHY phyAddr, unsigned int size, void **pp_kern_map_ptr, unsigned int ops_flag)
{
    MI_SYS_BUG_ON(1489, !pp_kern_map_ptr);
    size = PAGE_ALIGN(size);
    *pp_kern_map_ptr = NULL;

    if (!(ops_flag & 0x1))
    {
        if (!mi_sys_check_addr_range_mapable(phyAddr, size))
        {
            DBG_ERR(1498, "mi_sys_check_addr_range_mapable failed \n");
            MI_SYS_BUG_ON(1499, 1);
        }
    }

    *pp_kern_map_ptr = CamOsMemMap(phyAddr, size, TRUE);
    if (!*pp_kern_map_ptr)
    {
        DBG_ERR(1507, "CamOsMemMap fail\n");
        return MI_ERR_SYS_FAILED;
    }

    return MI_SUCCESS;
}

int mi_sys_buf_mgr_vunmap_kern(void *va_in_kern)
{
    MI_SYS_BUG_ON(1516, !va_in_kern);
    CamOsMemUnmap(va_in_kern, 0);

    return MI_SUCCESS;
}

MI_S32 mi_sys_buf_map_kern_va(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bFlushCache)
{
    MI_SYS_BUG_ON(1524, !pstBufAllocation);
    MI_SYS_BUG_ON(1525, !pstBufInfo);

    switch (pstBufInfo->eBufType)
    {
        case E_MI_SYS_BUFDATA_RAW:
            if (pstBufInfo->stRawData.pVirAddr)
            {
                MI_SYS_BUG_ON(1536, (unsigned long)pstBufInfo->stRawData.pVirAddr < (unsigned long)PAGE_OFFSET);
                return MI_SUCCESS;
            }

            pstBufInfo->stRawData.pVirAddr = pstBufAllocation->ops.vmap_kern(pstBufAllocation);

            if (bFlushCache && pstBufInfo->stRawData.u32ContentSize)
            {
                MI_SYS_IMPL_FlushInvCache(pstBufInfo->stRawData.pVirAddr, pstBufInfo->stRawData.u32ContentSize);
            }

            if (!pstBufInfo->stRawData.pVirAddr)
            {
                return MI_ERR_SYS_FAILED;
            }
            break;
        case E_MI_SYS_BUFDATA_FRAME:
            DBG_ERR(1557, "doen't support map frame at this time because mapping frame will waste too much kernel va space\n");
            MI_SYS_BUG_ON(1559, 1);
            break;
        case E_MI_SYS_BUFDATA_META:
            if (pstBufInfo->stMetaData.pVirAddr)
            {
                MI_SYS_BUG_ON(1595, (unsigned long)pstBufInfo->stMetaData.pVirAddr < (unsigned long)PAGE_OFFSET);
                return MI_SUCCESS;
            }
            pstBufInfo->stMetaData.pVirAddr = pstBufAllocation->ops.vmap_kern(pstBufAllocation);

            MI_SYS_BUG_ON(1604, !pstBufInfo->stMetaData.pVirAddr);
            break;
        default:
            MI_SYS_BUG_ON(1607, 1);
    }

    return MI_SUCCESS;
}

static inline void _mi_sys_QuickClearBuf(MI_GFX_Surface_t *p_dstSurf, MI_GFX_Rect_t *p_rect, MI_U32 color)
{
    MI_U16 u16Fence;

    MI_SYS_BUG_ON(1622, !mi_sys_gfx_ops.MI_GFX_QuickFillFunc);
    MI_SYS_BUG_ON(1623, !mi_sys_gfx_ops.MI_GFX_WaitAllDoneFunc);

    mi_sys_gfx_ops.MI_GFX_QuickFillFunc(0, p_dstSurf, p_rect, color, &u16Fence);
    mi_sys_gfx_ops.MI_GFX_WaitAllDoneFunc(0, FALSE, u16Fence);
}

static inline void _mi_sys_clear_padding(MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_PHY u64PHYADDR, MI_U32 u32Stride, MI_U32 color)
{
    MI_U32 u32XEnd = 0;
    MI_U32 u32YEnd = 0;

    {
        MI_GFX_Surface_t dstSurf;
        MI_GFX_Rect_t rect;

        switch (pstFrameCfg->eFormat)
        {
            case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
                dstSurf.eColorFmt = E_MI_GFX_FMT_YUV422;
                break;
            case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            case E_MI_SYS_PIXEL_FRAME_ABGR8888:
                dstSurf.eColorFmt = (pstFrameCfg->eFormat == E_MI_SYS_PIXEL_FRAME_ABGR8888) ? E_MI_GFX_FMT_ABGR8888 : E_MI_GFX_FMT_ARGB8888;
                break;
            case E_MI_SYS_PIXEL_FRAME_RGB565:
            case E_MI_SYS_PIXEL_FRAME_ARGB1555:
                dstSurf.eColorFmt = E_MI_GFX_FMT_ARGB1555;
                break;
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                dstSurf.eColorFmt = E_MI_GFX_FMT_I8;
                break;
            default:
                dstSurf.eColorFmt = E_MI_GFX_FMT_I8;
                break;
        }

        u32XEnd = MI_SYS_ALIGN_UP(pstFrameCfg->u16Width, pstBufExtraConf->u16BufHAlignment);
        u32YEnd = MI_SYS_ALIGN_UP(pstFrameCfg->u16Height, pstBufExtraConf->u16BufVAlignment);

        if (pstBufExtraConf->bClearPadding >> 4)
        {
            u32XEnd = min(u32XEnd, u32Stride);

            if (!g_miSysGfxOpenRef)
            {
                if (u32XEnd && u32YEnd)
                {
                    MI_SYS_IMPL_MemsetPa(u64PHYADDR, color, u32XEnd * u32YEnd);
                    DBG_INFO(1682, "MemsetPa:(%llx 0x%x %u %u)\n", u64PHYADDR, color, u32XEnd, u32YEnd);
                }
            }
            else
            {
                dstSurf.phyAddr = u64PHYADDR;
                dstSurf.u32Width = u32XEnd;
                dstSurf.u32Height = u32YEnd;
                dstSurf.u32Stride = u32Stride;
                rect.s32Xpos = 0;
                rect.s32Ypos = 0;
                rect.u32Width = u32XEnd;
                rect.u32Height = u32YEnd;
                _mi_sys_QuickClearBuf(&dstSurf, &rect, color);
            }
        }
        else
        {
            if (pstFrameCfg->u16Width < u32Stride)
            {
                u32XEnd = min(u32XEnd, u32Stride);

                if (pstFrameCfg->u16Width < u32XEnd)
                {
                    if (!g_miSysGfxOpenRef)
                    {
                        MI_U32 i = 0, offset = 0, size = 0;
                        void *pVirAddr = mi_sys_Vmap(u64PHYADDR, u32Stride * u32YEnd, FALSE);

                        size = u32XEnd - pstFrameCfg->u16Width;
                        for (i = 0; i < u32YEnd; i++)
                        {
                            offset = i * u32Stride + pstFrameCfg->u16Width;
                            memset(pVirAddr + offset, color, size);
                        }
                        mi_sys_UnVmap(pVirAddr);

                        DBG_INFO(1729, "MemsetPa:(%llx 0x%x %u %u)\n", u64PHYADDR, color, u32XEnd - pstFrameCfg->u16Width, u32YEnd);
                    }
                    else
                    {
                        dstSurf.phyAddr = u64PHYADDR;
                        dstSurf.u32Width = u32XEnd;
                        dstSurf.u32Height = u32YEnd;
                        dstSurf.u32Stride = u32Stride;

                        rect.s32Xpos = pstFrameCfg->u16Width;
                        rect.s32Ypos = 0;
                        rect.u32Width = u32XEnd - pstFrameCfg->u16Width;
                        rect.u32Height = pstFrameCfg->u16Height;
                        _mi_sys_QuickClearBuf(&dstSurf, &rect, color);
                    }
                }
            }

            if (pstFrameCfg->u16Height < u32YEnd)
            {
                if (!g_miSysGfxOpenRef)
                {
                    if (u32Stride)
                    {
                        MI_SYS_IMPL_MemsetPa(u64PHYADDR + pstFrameCfg->u16Height * u32Stride, color,
                                             u32Stride * (u32YEnd - pstFrameCfg->u16Height));
                        DBG_INFO(1757, "MemsetPa:(%llx 0x%x %u %u)\n", u64PHYADDR, color, u32Stride, u32YEnd - pstFrameCfg->u16Height);
                    }
                }
                else
                {
                    if (u32Stride)
                    {
                        dstSurf.phyAddr = u64PHYADDR;
                        dstSurf.u32Width = pstFrameCfg->u16Width;
                        dstSurf.u32Height = u32YEnd;
                        dstSurf.u32Stride = u32Stride;
                        rect.s32Xpos = 0;
                        rect.s32Ypos = pstFrameCfg->u16Height;
                        rect.u32Width = pstFrameCfg->u16Width;
                        rect.u32Height = u32YEnd - pstFrameCfg->u16Height;
                        _mi_sys_QuickClearBuf(&dstSurf, &rect, color);
                    }
                }
            }
        }
    }
}

MI_U32 _mi_clear_framebuf_pading_area(MI_SYS_FrameData_t *pstFrameData, MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_BufFrameConfig_t stFrameCfg0, stFrameCfg1;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

    MI_SYS_BUG_ON(1789, pstFrameData->u16Width != pstFrameCfg->u16Width);
    MI_SYS_BUG_ON(1790, pstFrameData->u16Height != pstFrameCfg->u16Height);
    MI_SYS_BUG_ON(1791, pstFrameData->ePixelFormat != pstFrameCfg->eFormat);
    MI_SYS_BUG_ON(1792, !pstBufExtraConf);

    if (pstFrameData->eTileMode != E_MI_SYS_FRAME_TILE_MODE_NONE)
    {
        return MI_ERR_SYS_FAILED;
    }

    stFrameCfg0 = *pstFrameCfg;
    stFrameCfg1 = *pstFrameCfg;
    stBufExtraConf = *pstBufExtraConf;
    switch (pstFrameCfg->eFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 2;
            _mi_sys_clear_padding(&stFrameCfg0, &stBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 4;
            _mi_sys_clear_padding(&stFrameCfg0, &stBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 2;
            _mi_sys_clear_padding(&stFrameCfg0, &stBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            _mi_sys_clear_padding(&stFrameCfg0, &stBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFrameCfg->u16Width;
            stFrameCfg1.u16Height = pstFrameCfg->u16Height;
            _mi_sys_clear_padding(&stFrameCfg1, &stBufExtraConf, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            _mi_sys_clear_padding(&stFrameCfg0, &stBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFrameCfg->u16Width;
            stFrameCfg1.u16Height = pstFrameCfg->u16Height / 2;
            stBufExtraConf.u16BufVAlignment = pstBufExtraConf->u16BufVAlignment / 2;
            _mi_sys_clear_padding(&stFrameCfg1, &stBufExtraConf, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);
            break;
        default:
            stFrameCfg0.u16Width = pstFrameData->u32Stride[0];
            _mi_sys_clear_padding(&stFrameCfg0, &stBufExtraConf, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
    }

    return MI_SUCCESS;
}
