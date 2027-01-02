#include "cam_os_wrapper.h"
#include <linux/mm.h>
#include <linux/sched.h>
#include <linux/mman.h>
#include <linux/scatterlist.h>
#include <linux/vmalloc.h>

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
    struct sg_table *sg_table;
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

extern CamOsMemCache_t mi_sys_bufref_cachep;
extern MI_S32 MI_SYS_Is_InsmodModule(const char *name);
extern MI_BOOL gbIsGfxOpen;
extern mi_sys_ModuleDevGfxOps_t mi_sys_gfx_ops;
extern struct MMA_BootArgs_Config mma_config[MAX_MMA_AREAS];
extern int mstar_driver_boot_mma_buffer_num;

void generic_allocation_on_ref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);
void generic_allocation_on_unref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);
void generic_allocation_init(MI_SYS_BufferAllocation_t *pstBufAllocation, buf_allocation_ops_t *ops);
MI_S32 generic_allocator_on_ref(struct mi_sys_Allocator_s *pstAllocator);
MI_S32 generic_allocator_on_unref(struct mi_sys_Allocator_s *pstAllocator);
void generic_allocator_init(mi_sys_Allocator_t *pstAllocator, buf_allocator_ops_t *ops);
void mi_sys_buf_mgr_fill_bufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameSpecial_t *pstFrameDataInfo, MI_PHY *phyaddr, MI_U8 u8AddrNum);
MI_SYS_BufRef_t *mi_sys_create_bufref(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId);
MI_SYS_BufRef_t *mi_sys_create_realtime_bufref(MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData,
                                        MI_U32 u32ChnId);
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
MI_SYS_BufferAllocation_t *mi_sys_alloc_from_allocator_collection(MI_SYS_Allocator_Collection_t *pstAllocatorCollection,
                                        MI_SYS_BufConf_t *pstBufConfig);
void mi_sys_deinit_allocator_collection(MI_SYS_Allocator_Collection_t *pstAllocatorCollection);
static unsigned long _mi_calc_sys_frame_size(MI_SYS_BufFrameConfig_t stFrameConfig, MI_SYS_FrameSpecial_t
                                        *pstFrameDataInfo);
unsigned long mi_sys_buf_mgr_get_size(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameSpecial_t *pstFrameDataInfo);
MI_SYS_USER_MAP_CTX mi_sys_buf_get_cur_user_map_ctx(void);
static inline int _mi_sys_try_get_usr_map_addr(void *key, void **pp_user_map_ptr, long unsigned int *pLen);
static inline int _mi_sys_try_unmap_usr_map(void *key);
static inline int _is_in_mi_sys_mma_heap_range(unsigned long beg_pfn, unsigned long count);
int mi_sys_check_addr_range_mapable(MI_PHY cpu_bus_addr, MI_U32 u32Size);
int mi_sys_buf_mgr_user_map(struct sg_table *sg_table, void **pp_user_map_ptr, void *key, unsigned int ops_flag);
int mi_sys_buf_mgr_user_unmap(void *key);
int mi_sys_buf_mgr_vmap_kern(struct sg_table *sg_table, void **pp_kern_map_ptr, unsigned int ops_flag);
int mi_sys_buf_mgr_vunmap_kern(void *va_in_kern);
MI_S32 mi_sys_buf_map_kern_va(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bFlushCache);
static inline void _mi_sys_QuickClearBuf(MI_GFX_Surface_t *p_dstSurf, MI_GFX_Rect_t *p_rect, MI_U32 color);
static inline void _mi_sys_clear_padding(MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_PHY u64PHYADDR, MI_U32 u32Stride,
                                        MI_U32 color);
MI_U32 _mi_clear_framebuf_pading_area(MI_SYS_FrameData_t *pstFrameData, MI_SYS_BufFrameConfig_t *pstFrameCfg);

CamOsTsem_t g_mi_sys_user_map_hash_semphore;

CamOsAtomic_t _gBufRefcount;
CamOsAtomic_t _gBufcount;

void generic_allocation_on_ref(struct MI_SYS_BufferAllocation_s *pstBufAllocation)
{
    int ref_cnt;

    MI_SYS_BUG_ON(56, !pstBufAllocation);
    MI_SYS_BUG_ON(57, pstBufAllocation->ops.OnRef != generic_allocation_on_ref);
    MI_SYS_BUG_ON(58, pstBufAllocation->u32MagicNumber != _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_);
    ref_cnt = CamOsAtomicIncReturn(&pstBufAllocation->ref_cnt);

    MI_SYS_BUG_ON(61, ref_cnt<=0);
}
EXPORT_SYMBOL(generic_allocation_on_ref);

void generic_allocation_on_unref(struct MI_SYS_BufferAllocation_s *pstBufAllocation)
{
    int ref_cnt;

    MI_SYS_BUG_ON(68, !pstBufAllocation);
    MI_SYS_BUG_ON(69, pstBufAllocation->ops.OnUnref != generic_allocation_on_unref);
    MI_SYS_BUG_ON(70, pstBufAllocation->u32MagicNumber != _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_);

    ref_cnt = CamOsAtomicDecReturn(&pstBufAllocation->ref_cnt);

    MI_SYS_BUG_ON(74, ref_cnt<0);
    if (ref_cnt == 0)
    {
        pstBufAllocation->ops.OnRelease(pstBufAllocation);
    }
}
EXPORT_SYMBOL(generic_allocation_on_unref);

void generic_allocation_init(MI_SYS_BufferAllocation_t *pstBufAllocation, buf_allocation_ops_t *ops)
{
    MI_SYS_BUG_ON(85, !pstBufAllocation);
    MI_SYS_BUG_ON(86, !ops);
    MI_SYS_BUG_ON(87, !ops->OnRef || !ops->OnUnref ||!ops->OnRelease);

    pstBufAllocation->u32MagicNumber = _MI_SYS_GENERAL_ALLOCATION_MAGIC_NUM_;
    pstBufAllocation->ops = *ops;
    CamOsAtomicSet(&pstBufAllocation->ref_cnt, 0);
}
EXPORT_SYMBOL(generic_allocation_init);

MI_S32 generic_allocator_on_ref(struct mi_sys_Allocator_s *pstAllocator)
{
    int ref_cnt;

    MI_SYS_BUG_ON(98, !pstAllocator);
    MI_SYS_BUG_ON(99, !pstAllocator->ops || pstAllocator->ops->OnRef != generic_allocator_on_ref);

    ref_cnt = CamOsAtomicIncReturn(&pstAllocator->ref_cnt);

    MI_SYS_BUG_ON(103, ref_cnt<=0);

    return MI_SUCCESS;
}
EXPORT_SYMBOL(generic_allocator_on_ref);

MI_S32 generic_allocator_on_unref(struct mi_sys_Allocator_s *pstAllocator)
{
    int ref_cnt;

    MI_SYS_BUG_ON(111, !pstAllocator);
    MI_SYS_BUG_ON(112, !pstAllocator->ops || (pstAllocator->ops->OnUnref != generic_allocator_on_unref));

    ref_cnt = CamOsAtomicDecReturn(&pstAllocator->ref_cnt);

    MI_SYS_BUG_ON(116, ref_cnt<0);
    if (ref_cnt == 0)
    {
        pstAllocator->ops->OnRelease(pstAllocator);
    }

    return MI_SUCCESS;
}
EXPORT_SYMBOL(generic_allocator_on_unref);

void generic_allocator_init(mi_sys_Allocator_t *pstAllocator, buf_allocator_ops_t *ops)
{
    MI_SYS_BUG_ON(124, !pstAllocator);

    MI_SYS_BUG_ON(126, !ops || !ops->OnRef || !ops->OnUnref || !ops->OnRelease || !ops->alloc ||!ops->suit_bufconfig);

    pstAllocator->u32MagicNumber = __MI_SYS_ALLOCATOR_MAGIC_NUM__;
    CAM_OS_INIT_LIST_HEAD(&pstAllocator->list);
    CamOsAtomicSet(&pstAllocator->ref_cnt, 0);
    pstAllocator->ops = ops;
}
EXPORT_SYMBOL(generic_allocator_init);

void mi_sys_buf_mgr_fill_bufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameSpecial_t *pstFrameDataInfo, MI_PHY *phyaddr, MI_U8 u8AddrNum)
{
    MI_SYS_BUG_ON(148, !pstBufInfo);
    MI_SYS_BUG_ON(149, !pstBufConfig);
    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME)
        MI_SYS_BUG_ON(152, !pstFrameDataInfo);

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

        pstBufInfo->stFrameData.ePixelFormat = pstBufConfig->stFrameCfg.eFormat;
        pstBufInfo->stFrameData.eCompressMode = pstBufConfig->stFrameCfg.eCompressMode;
        pstBufInfo->stFrameData.eFrameScanMode = pstBufConfig->stFrameCfg.eFrameScanMode;
        pstBufInfo->stFrameData.ePhylayoutType = NORMAL_FRAME_DATA;
        pstBufInfo->stFrameData.u16Width = pstBufConfig->stFrameCfg.u16Width;
        pstBufInfo->stFrameData.u16Height = pstBufConfig->stFrameCfg.u16Height;
        pstBufInfo->stFrameData.stContentCropWindow.u16Width = pstBufConfig->stFrameCfg.u16Width;
        pstBufInfo->stFrameData.stContentCropWindow.u16Height = pstBufConfig->stFrameCfg.u16Height;
        pstBufInfo->u8CusFlag = pstBufConfig->u8CusFlag;

        for (i = 0; i < 3 && pstFrameDataInfo->u32Stride[i]; i++)
        {
            pstBufInfo->stFrameData.phyAddr[i] = phyaddr[0] + pstFrameDataInfo->phy_offset[i];
            pstBufInfo->stFrameData.u32Stride[i] = pstFrameDataInfo->u32Stride[i];
        }
        pstBufInfo->stFrameData.u32BufSize = pstFrameDataInfo->u32BufSize;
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
    else
    {
        MI_SYS_BUG_ON(238, 1);
    }
}

MI_SYS_BufRef_t *mi_sys_create_bufref(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId)
{
    MI_SYS_BufRef_t *pstBufRef;

    MI_SYS_BUG_ON(249, !pstBufAllocation);
    MI_SYS_BUG_ON(250, !pstBufConfig);

    pstBufRef = CamOsMemCacheAlloc(&mi_sys_bufref_cachep);
    if (!pstBufRef)
    {
        DBG_ERR(255, "Create BufRef Faild\n");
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

MI_SYS_BufRef_t *mi_sys_create_realtime_bufref(MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData,
                                        MI_U32 u32ChnId)
{
    MI_SYS_BufRef_t *pstBufRef;

    MI_SYS_BUG_ON(275, !pstBufConfig);

    MI_SYS_BUG_ON(276, pstBufConfig->eBufType!=E_MI_SYS_BUFDATA_FRAME);

    pstBufRef = CamOsMemCacheAlloc(&mi_sys_bufref_cachep);
    if (!pstBufRef)
    {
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
    pstBufRef->bufinfo.stFrameData.u32Stride[0] = 0x46414b45;
    pstBufRef->bufinfo.stFrameData.u32Stride[1] = 0x46414b45;
    pstBufRef->bufinfo.stFrameData.u32Stride[2] = 0x46414b45;
    pstBufRef->bufinfo.stFrameData.u32BufSize = 0;

    pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16X = 0;
    pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16Y = 0;
    pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16Height = pstBufConfig->stFrameCfg.u16Height;
    pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16Width = pstBufConfig->stFrameCfg.u16Width;
    pstBufRef->bufinfo.u8CusFlag = pstBufConfig->u8CusFlag;

    return pstBufRef;
}

void mi_sys_release_bufref(MI_SYS_BufRef_t *pstBufRef)
{
    MI_SYS_BUG_ON(323, !CAM_OS_LIST_EMPTY(&pstBufRef->list));
    MI_SYS_BUG_ON(324, pstBufRef->u32MagicNumber != __MI_SYS_BUF_REF_MAGIC_NUM__);

    if (pstBufRef->onRelCB)
    {
        pstBufRef->onRelCB(pstBufRef, pstBufRef->pCBData);
    }
    if (pstBufRef->pstBufAllocation)
    {
        pstBufRef->pstBufAllocation->ops.OnUnref(pstBufRef->pstBufAllocation);
    }

    MI_SYS_FILL_LINE(333, pstBufRef);
    CamOsMemCacheFree(&mi_sys_bufref_cachep, pstBufRef);
}

MI_SYS_BufRef_t *mi_sys_dup_bufref(MI_SYS_BufRef_t *pstBufRef, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId)
{
    MI_SYS_BufRef_t *pstDuppedBufRef;

    MI_SYS_BUG_ON(341, NULL == pstBufRef);

    pstDuppedBufRef = CamOsMemCacheAlloc(&mi_sys_bufref_cachep);
    if (!pstDuppedBufRef)
    {
        DBG_ERR(346, " fail\n");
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
        MI_SYS_BUG_ON(363, pstBufRef->bufinfo.eBufType!=E_MI_SYS_BUFDATA_FRAME || pstBufRef->bufinfo.stFrameData.ePhylayoutType != REALTIME_FRAME_DATA || pstBufRef->bufinfo.stFrameData.pVirAddr[0] != MI_SYS_REALTIME_MAGIC_VADDR);
    }

    return pstDuppedBufRef;
}

void mi_sys_init_buf_queue(MI_SYS_BufferQueue_t *pstQueue, MI_ModuleId_e eModuleId, MI_SYS_QueueId_e eQueueId, unsigned char device_id, unsigned char channel_id, unsigned char pass_id, unsigned char port, unsigned char io)
{
    MI_SYS_BUG_ON(373, !pstQueue);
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
    MI_SYS_BUG_ON(393, !pstQueue|| !pstBufRef);

    MI_SYS_BUG_ON(395, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    MI_SYS_BUG_ON(398, !CAM_OS_LIST_EMPTY(&pstBufRef->list));
    CAM_OS_LIST_ADD(&pstBufRef->list, &pstQueue->list);

    pstBufRef->is_dumped = FALSE;
    pstQueue->dump_buffer_wq_cond = TRUE;
    pstQueue->queue_buf_count++;

    MI_SYS_BUG_ON(405, pstQueue->queue_buf_count<=0);

    CamOsMutexUnlock(&pstQueue->mtx);
}

void mi_sys_add_to_queue_tail(MI_SYS_BufRef_t *pstBufRef, MI_SYS_BufferQueue_t *pstQueue)
{
    MI_SYS_BUG_ON(436, !pstQueue|| !pstBufRef);

    MI_SYS_BUG_ON(438, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    MI_SYS_BUG_ON(441, !CAM_OS_LIST_EMPTY(&pstBufRef->list));
    CAM_OS_LIST_ADD_TAIL(&pstBufRef->list, &pstQueue->list);
    pstBufRef->is_dumped = FALSE;
    pstQueue->dump_buffer_wq_cond = TRUE;
    pstQueue->queue_buf_count++;
    MI_SYS_BUG_ON(446, pstQueue->queue_buf_count<=0);

    CamOsMutexUnlock(&pstQueue->mtx);
}

MI_SYS_BufRef_t *mi_sys_remove_from_queue_head(MI_SYS_BufferQueue_t *pstQueue)
{
    MI_SYS_BufRef_t *pstBufRef = NULL;

    MI_SYS_BUG_ON(493, !pstQueue);

    MI_SYS_BUG_ON(495, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    if (CAM_OS_LIST_EMPTY(&pstQueue->list))
    {
        MI_SYS_BUG_ON(500, pstQueue->queue_buf_count != 0);
    }
    else
    {
        pstBufRef = CAM_OS_LIST_FIRST_ENTRY(&pstQueue->list, MI_SYS_BufRef_t, list);
        CAM_OS_LIST_DEL(&pstBufRef->list);
        CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);

        MI_SYS_BUG_ON(508, pstQueue->queue_buf_count<=0);
        pstQueue->queue_buf_count--;
    }

    CamOsMutexUnlock(&pstQueue->mtx);

    return pstBufRef;
}

MI_SYS_BufRef_t *mi_sys_remove_from_queue_tail(MI_SYS_BufferQueue_t *pstQueue)
{
    MI_SYS_BufRef_t *pstBufRef = NULL;

    MI_SYS_BUG_ON(554, !pstQueue);

    MI_SYS_BUG_ON(556, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    if (CAM_OS_LIST_EMPTY(&pstQueue->list))
    {
        MI_SYS_BUG_ON(561, pstQueue->queue_buf_count != 0);
    }
    else
    {
        pstBufRef = CAM_OS_LIST_LAST_ENTRY(&pstQueue->list, MI_SYS_BufRef_t, list);
        CAM_OS_LIST_DEL(&pstBufRef->list);
        CAM_OS_INIT_LIST_HEAD(&pstBufRef->list);

        MI_SYS_BUG_ON(569, pstQueue->queue_buf_count<=0);
        pstQueue->queue_buf_count--;
    }

    CamOsMutexUnlock(&pstQueue->mtx);

    return pstBufRef;
}

void mi_sys_remove_from_queue(MI_SYS_BufRef_t *pstBufRef, MI_SYS_BufferQueue_t *pstQueue)
{
    int found = 0;
    struct CamOsListHead_t *pos;

    MI_SYS_BUG_ON(611, !pstQueue);
    MI_SYS_BUG_ON(612, !pstBufRef);

    MI_SYS_BUG_ON(614, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);

    CAM_OS_LIST_FOR_EACH(pos, &pstQueue->list)
    {
        if (pos == &pstBufRef->list)
        {
            found = 1;
            break;
        }
    }

    MI_SYS_BUG_ON(625, !found);
    MI_SYS_BUG_ON(626, pstQueue->queue_buf_count<=0);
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

    MI_SYS_BUG_ON(676, !pstQueue);

    MI_SYS_BUG_ON(678, CamOsInInterrupt() == CAM_OS_OK);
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
        else
        {
            MI_SYS_BUG_ON(698, 1);
        }
    }

    MI_SYS_BUG_ON(701, pstQueue->queue_buf_count<0);
    CamOsMutexUnlock(&pstQueue->mtx);

    return totalBufSizeInQueue;
}

MI_S32 mi_sys_attach_allocator_to_collection(mi_sys_Allocator_t *pstAllocator, MI_SYS_Allocator_Collection_t *pstAllocatorCollection)
{
    MI_SYS_AllocatorRef_t *pstAllocatorRef;
    MI_SYS_AllocatorRef_t *tmp_pstAllocatorRef;
    struct CamOsListHead_t *pos;
    int count = 0;

    MI_SYS_BUG_ON(714, !pstAllocator);
    MI_SYS_BUG_ON(715, !pstAllocatorCollection);
    MI_SYS_BUG_ON(716, pstAllocatorCollection->u32MagicNumber != __MI_SYS_COLLECTION_MAGIC_NUM__);
    pstAllocatorRef = CamOsMemAlloc(sizeof(MI_SYS_AllocatorRef_t));
    if (!pstAllocatorRef)
    {
        DBG_ERR(720, " fail\n");
        return MI_ERR_SYS_NOMEM;
    }

    pstAllocatorRef->pstAllocator = pstAllocator;
    MI_SYS_BUG_ON(725, !pstAllocatorRef->pstAllocator->ops || !pstAllocatorRef->pstAllocator->ops->OnRef);
    pstAllocatorRef->pstAllocator->ops->OnRef(pstAllocatorRef->pstAllocator);
    CamOsTsemDown(&pstAllocatorCollection->semlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstAllocatorCollection->list)
    {
        tmp_pstAllocatorRef = CAM_OS_LIST_ENTRY(pos, MI_SYS_AllocatorRef_t, list);
        MI_SYS_BUG_ON(731, tmp_pstAllocatorRef->pstAllocator==NULL || tmp_pstAllocatorRef->pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

        count++;
        MI_SYS_BUG_ON(734, pstAllocatorCollection->collection_size < count);
        if (tmp_pstAllocatorRef->pstAllocator == pstAllocator)
        {
            CamOsTsemUp(&pstAllocatorCollection->semlock);
            MI_SYS_BUG_ON(738, !tmp_pstAllocatorRef->pstAllocator->ops || !tmp_pstAllocatorRef->pstAllocator->ops->OnUnref);
            tmp_pstAllocatorRef->pstAllocator->ops->OnUnref(tmp_pstAllocatorRef->pstAllocator);
            CamOsMemRelease(pstAllocatorRef);
            return MI_SUCCESS;
        }
    }

    MI_SYS_BUG_ON(744, count != pstAllocatorCollection->collection_size);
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

    MI_SYS_BUG_ON(757, !pstAllocator);
    MI_SYS_BUG_ON(758, !pstAllocatorCollection);
    MI_SYS_BUG_ON(759, pstAllocatorCollection->u32MagicNumber != __MI_SYS_COLLECTION_MAGIC_NUM__);

    CamOsTsemDown(&pstAllocatorCollection->semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &pstAllocatorCollection->list)
    {
        pstAllocatorRef = CAM_OS_LIST_ENTRY(pos, MI_SYS_AllocatorRef_t, list);
        MI_SYS_BUG_ON(765, pstAllocatorRef->pstAllocator==NULL || pstAllocatorRef->pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

        count++;
        MI_SYS_BUG_ON(768, pstAllocatorCollection->collection_size < count);

        if (pstAllocatorRef->pstAllocator == pstAllocator)
        {
            CAM_OS_LIST_DEL(pos);
            pstAllocatorCollection->collection_size--;

            CamOsTsemUp(&pstAllocatorCollection->semlock);

            MI_SYS_BUG_ON(777, !pstAllocatorRef->pstAllocator->ops || !pstAllocatorRef->pstAllocator->ops->OnUnref);
            pstAllocatorRef->pstAllocator->ops->OnUnref(pstAllocatorRef->pstAllocator);
            CamOsMemRelease(pstAllocatorRef);

            return MI_SUCCESS;
        }
    }

    MI_SYS_BUG_ON(784, count != pstAllocatorCollection->collection_size);
    CamOsTsemUp(&pstAllocatorCollection->semlock);
    DBG_ERR(786, "fail \n");
    return MI_ERR_SYS_UNEXIST;
}

void mi_sys_init_allocator_collection(MI_SYS_Allocator_Collection_t *pstAllocatorCollection)
{
    MI_SYS_BUG_ON(792, !pstAllocatorCollection);
    CAM_OS_INIT_LIST_HEAD(&pstAllocatorCollection->list);
    pstAllocatorCollection->collection_size = 0;
    pstAllocatorCollection->u32MagicNumber = __MI_SYS_COLLECTION_MAGIC_NUM__;
    CamOsTsemInit(&pstAllocatorCollection->semlock, 1);
}

MI_SYS_BufferAllocation_t *mi_sys_alloc_from_allocator_collection(MI_SYS_Allocator_Collection_t *pstAllocatorCollection,
                                        MI_SYS_BufConf_t *pstBufConfig)
{
    MI_SYS_AllocatorRef_t *pstAllocatorRef;
    struct CamOsListHead_t *pos;
    int count = 0;
    int suitBest = (int)0x80000000;
    mi_sys_Allocator_t *pstAllocatorSuitBest = NULL;
    int suitCur;
    MI_SYS_BufferAllocation_t *allocation;

    MI_SYS_BUG_ON(809, !pstAllocatorCollection);
    MI_SYS_BUG_ON(810, pstAllocatorCollection->u32MagicNumber != __MI_SYS_COLLECTION_MAGIC_NUM__);
    MI_SYS_BUG_ON(811, !pstBufConfig);

    CamOsTsemDown(&pstAllocatorCollection->semlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstAllocatorCollection->list)
    {
        pstAllocatorRef = CAM_OS_LIST_ENTRY(pos, MI_SYS_AllocatorRef_t, list);
        MI_SYS_BUG_ON(817, pstAllocatorRef->pstAllocator==NULL || pstAllocatorRef->pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

        count++;
        MI_SYS_BUG_ON(820, pstAllocatorCollection->collection_size < count);
        MI_SYS_BUG_ON(821, !pstAllocatorRef->pstAllocator->ops || !pstAllocatorRef->pstAllocator->ops->suit_bufconfig);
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
    MI_SYS_BUG_ON(834, count != pstAllocatorCollection->collection_size);
    CamOsTsemUp(&pstAllocatorCollection->semlock);

    if (pstAllocatorSuitBest)
    {
        allocation = pstAllocatorSuitBest->ops->alloc(pstAllocatorSuitBest, "allocator_collection", pstBufConfig);

        pstAllocatorSuitBest->ops->OnUnref(pstAllocatorSuitBest);
        return allocation;
    }

    return NULL;
}

void mi_sys_deinit_allocator_collection(MI_SYS_Allocator_Collection_t *pstAllocatorCollection)
{
    MI_SYS_AllocatorRef_t *pstAllocatorRef;

    MI_SYS_BUG_ON(853, !pstAllocatorCollection);
    MI_SYS_BUG_ON(854, pstAllocatorCollection->u32MagicNumber != __MI_SYS_COLLECTION_MAGIC_NUM__);

    CamOsTsemDown(&pstAllocatorCollection->semlock);
    while (!CAM_OS_LIST_EMPTY(&pstAllocatorCollection->list))
    {
        MI_SYS_BUG_ON(859, pstAllocatorCollection->collection_size <= 0);
        pstAllocatorRef = CAM_OS_LIST_FIRST_ENTRY(&pstAllocatorCollection->list, MI_SYS_AllocatorRef_t, list);
        MI_SYS_BUG_ON(861, pstAllocatorRef->pstAllocator==NULL || pstAllocatorRef->pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

        CAM_OS_LIST_DEL(&pstAllocatorRef->list);
        pstAllocatorCollection->collection_size--;

        MI_SYS_BUG_ON(867, !pstAllocatorRef->pstAllocator->ops || !pstAllocatorRef->pstAllocator->ops->OnUnref);
        pstAllocatorRef->pstAllocator->ops->OnUnref(pstAllocatorRef->pstAllocator);
        CamOsMemRelease(pstAllocatorRef);
    }
    MI_SYS_BUG_ON(871, pstAllocatorCollection->collection_size);
    CamOsTsemUp(&pstAllocatorCollection->semlock);
    CamOsTsemDeinit(&pstAllocatorCollection->semlock);
}

static unsigned long _mi_calc_sys_frame_size(MI_SYS_BufFrameConfig_t stFrameConfig, MI_SYS_FrameSpecial_t
                                        *pstFrameDataInfo)
{
    MI_U16 u16Width = stFrameConfig.u16Width;
    MI_U16 u16Height = stFrameConfig.u16Height;
    long unsigned int size = 0;

    MI_SYS_BUG_ON(886, !u16Width || !u16Height);

    memset(pstFrameDataInfo, 0, sizeof(*pstFrameDataInfo));

    if (E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == stFrameConfig.eFormat
        || E_MI_SYS_PIXEL_FRAME_YUV422_UYVY == stFrameConfig.eFormat
        || E_MI_SYS_PIXEL_FRAME_YUV422_YVYU == stFrameConfig.eFormat
        || E_MI_SYS_PIXEL_FRAME_YUV422_VYUY == stFrameConfig.eFormat)
    {
        u16Width = MI_SYS_ALIGN_UP(u16Width, 2);

        size = MI_SYS_ALIGN_UP(u16Width * 2U, stFrameConfig.stFrameBufExtraConf.u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_ARGB8888 == stFrameConfig.eFormat
             || E_MI_SYS_PIXEL_FRAME_ABGR8888 == stFrameConfig.eFormat
             || E_MI_SYS_PIXEL_FRAME_BGRA8888 == stFrameConfig.eFormat)
    {
        size = MI_SYS_ALIGN_UP(u16Width * 4U, stFrameConfig.stFrameBufExtraConf.u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_RGB565 == stFrameConfig.eFormat
             || E_MI_SYS_PIXEL_FRAME_ARGB1555 == stFrameConfig.eFormat
             || E_MI_SYS_PIXEL_FRAME_ARGB4444 == stFrameConfig.eFormat)
    {
        size = MI_SYS_ALIGN_UP(u16Width * 2U, stFrameConfig.stFrameBufExtraConf.u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_I2 == stFrameConfig.eFormat)
    {
        size = (u16Width + 3U) / 4;

        size = MI_SYS_ALIGN_UP(size, stFrameConfig.stFrameBufExtraConf.u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_I4 == stFrameConfig.eFormat)
    {
        size = (u16Width + 1U) / 2;

        size = MI_SYS_ALIGN_UP(size, stFrameConfig.stFrameBufExtraConf.u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_I8 == stFrameConfig.eFormat)
    {
        size = MI_SYS_ALIGN_UP(u16Width, stFrameConfig.stFrameBufExtraConf.u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 == stFrameConfig.eFormat)
    {
        size = MI_SYS_ALIGN_UP(u16Width, stFrameConfig.stFrameBufExtraConf.u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        pstFrameDataInfo->u32Stride[1] = size;
        pstFrameDataInfo->phy_offset[1] = size * u16Height;
        size = pstFrameDataInfo->phy_offset[1] * 2;
    }
    else if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 == stFrameConfig.eFormat
             || E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 == stFrameConfig.eFormat)
    {
        u16Height = MI_SYS_ALIGN_UP(u16Height, 2);
        u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);

        size = MI_SYS_ALIGN_UP(u16Width, stFrameConfig.stFrameBufExtraConf.u16BufHAlignment);

        pstFrameDataInfo->u32Stride[0] = size;
        pstFrameDataInfo->u32Stride[1] = size;
        pstFrameDataInfo->phy_offset[1] = size * u16Height;

        size = size * (u16Height + MI_SYS_ALIGN_UP(u16Height / 2, stFrameConfig.stFrameBufExtraConf.u16BufChromaAlignment));
    }
    else if (E_MI_SYS_PIXEL_FRAME_YUV_MST_420 == stFrameConfig.eFormat)
    {
        size = MI_SYS_ALIGN_UP(u16Width * 3 / 2, stFrameConfig.stFrameBufExtraConf.u16BufHAlignment);
        u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE1_H264 == stFrameConfig.eFormat)
    {
        u16Height = MI_SYS_ALIGN_UP(u16Height, 16);
        u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
        u16Width = MI_SYS_ALIGN_UP(u16Width, 16);
        size = MI_SYS_ALIGN_UP(u16Width, stFrameConfig.stFrameBufExtraConf.u16BufHAlignment);

        pstFrameDataInfo->u32Stride[0] = size;
        pstFrameDataInfo->u32Stride[1] = size;
        pstFrameDataInfo->phy_offset[1] = size * u16Height;
        size = size * u16Height * 3 / 2;
    }
    else if (E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE2_H265 == stFrameConfig.eFormat)
    {
        u16Width = MI_SYS_ALIGN_UP(u16Width, 32);
        u16Height = MI_SYS_ALIGN_UP(u16Height, 32);
        u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
        size = MI_SYS_ALIGN_UP(u16Width, stFrameConfig.stFrameBufExtraConf.u16BufHAlignment);

        pstFrameDataInfo->u32Stride[0] = size;
        pstFrameDataInfo->u32Stride[1] = size;
        pstFrameDataInfo->phy_offset[1] = size * u16Height;
        size = size * u16Height * 3 / 2;
    }
    else if (E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE3_H265 == stFrameConfig.eFormat)
    {
        u16Width = MI_SYS_ALIGN_UP(u16Width, 32);
        u16Height = MI_SYS_ALIGN_UP(u16Height, 32);
        u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
        size = MI_SYS_ALIGN_UP(u16Width, stFrameConfig.stFrameBufExtraConf.u16BufHAlignment);

        pstFrameDataInfo->u32Stride[0] = size;
        pstFrameDataInfo->u32Stride[1] = size;
        pstFrameDataInfo->phy_offset[1] = size * u16Height;
        size = size * u16Height * 3 / 2;
    }
    else if (stFrameConfig.eFormat >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_8BPP, E_MI_SYS_PIXEL_BAYERID_RG)
             && stFrameConfig.eFormat <= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_8BPP, E_MI_SYS_PIXEL_RGBIR_I1))
    {
        MI_U8 denomt = 16;

        u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
        size = min_t(MI_U32, (u16Width + denomt - 1) / denomt, 0xFFF) * 16;
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else if (stFrameConfig.eFormat >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, E_MI_SYS_PIXEL_BAYERID_RG)
             && stFrameConfig.eFormat <= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, E_MI_SYS_PIXEL_RGBIR_I1))
    {
        if (stFrameConfig.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
        {
            u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
            size = MI_SYS_ALIGN_UP(u16Width, stFrameConfig.stFrameBufExtraConf.u16BufHAlignment);
            pstFrameDataInfo->u32Stride[0] = size;
            size = size * u16Height;
        }
        else
        {
            MI_U8 denomt = 64;

            u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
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
            u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
            size = MI_SYS_ALIGN_UP(u16Width, stFrameConfig.stFrameBufExtraConf.u16BufHAlignment);
            pstFrameDataInfo->u32Stride[0] = size;
            size = size * u16Height;
        }
        else
        {
            MI_U8 denomt = 32;

            u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
            size = min_t(MI_U32, ((u16Width + denomt - 1) / denomt) * 48, 0xFFF0);
            pstFrameDataInfo->u32Stride[0] = size;
            size = size * u16Height;
        }
    }
    else if (stFrameConfig.eFormat >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_14BPP, E_MI_SYS_PIXEL_BAYERID_RG)
             && stFrameConfig.eFormat <= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_16BPP, E_MI_SYS_PIXEL_RGBIR_I1))
    {
        MI_U8 denomt = 8;

        u16Height = MI_SYS_ALIGN_UP(u16Height, stFrameConfig.stFrameBufExtraConf.u16BufVAlignment);
        size = min_t(MI_U32, (u16Width + denomt - 1) / denomt, 0xFFF) * 16;
        pstFrameDataInfo->u32Stride[0] = size;
        size = size * u16Height;
    }
    else
    {
        DBG_ERR(1084, "pixel format %d err\n", stFrameConfig.eFormat);
        MI_SYS_BUG_ON(1085, 1);
    }

    MI_SYS_BUG_ON(1088, !size);
    pstFrameDataInfo->u32BufSize = size;
    return size;
}

unsigned long mi_sys_buf_mgr_get_size(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameSpecial_t *pstFrameDataInfo)
{
    long unsigned int size_to_alloc = 0;

    MI_SYS_BUG_ON(1098, !pstBufConfig);
    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        size_to_alloc = pstBufConfig->stRawCfg.u32Size;
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        size_to_alloc = _mi_calc_sys_frame_size(pstBufConfig->stFrameCfg, pstFrameDataInfo);
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META)
    {
        size_to_alloc = pstBufConfig->stMetaCfg.u32Size;
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        size_to_alloc = _mi_calc_sys_frame_size(pstBufConfig->stMultiPlaneCfg.stFrameCfg, pstFrameDataInfo);
    }
    else
    {
        MI_SYS_BUG_ON(1117, 1);
    }

    MI_SYS_BUG_ON(1120, !size_to_alloc);

    return size_to_alloc;
}

MI_SYS_USER_MAP_CTX mi_sys_buf_get_cur_user_map_ctx(void)
{
    return (MI_SYS_USER_MAP_CTX)current->mm;
}

static struct CamOsHListHead_t g_mi_sys_user_map_addr_hash[256];

int mi_sys_user_mmap_fault(struct vm_area_struct *vma, struct vm_fault *vmf)
{
    mi_sys_user_map_record_t *pUsrMapRecord;

    MI_SYS_BUG_ON(1165, !vma);
    pUsrMapRecord = vma->vm_private_data;
    MI_SYS_BUG_ON(1168, !pUsrMapRecord);
    MI_SYS_BUG_ON(1169, pUsrMapRecord->u32MagicNumber != MI_SYS_USR_MAP_REC_MAGIC);

    printk(KERN_ERR "mi_sys_user_mmap_fault (at %p), rec\n", vmf->virtual_address);
    printk(KERN_ERR " valid range[%p~%p]\n", pUsrMapRecord->user_addr, pUsrMapRecord->user_addr + pUsrMapRecord->user_addr_len);
    printk(KERN_ERR " boundary range[%p~%p]\n", pUsrMapRecord->mapped_addr, pUsrMapRecord->mapped_addr + pUsrMapRecord->mapped_length);
    return VM_FAULT_SIGBUS;
}

static CamOsAtomic_t g_mapped_cnt;
static void mi_sys_user_mmap_close(struct vm_area_struct *vma)
{
    int val;
    mi_sys_user_map_record_t *pUsrMapRecord = vma->vm_private_data;

    MI_SYS_BUG_ON(1184, !pUsrMapRecord);
    MI_SYS_BUG_ON(1185, pUsrMapRecord->u32MagicNumber != MI_SYS_USR_MAP_REC_MAGIC);

    CamOsTsemDown(&g_mi_sys_user_map_hash_semphore);
    CAM_OS_HASH_DEL(&pUsrMapRecord->hentry);
    CamOsTsemUp(&g_mi_sys_user_map_hash_semphore);

    MI_SYS_BUG_ON(1191, vma->vm_start != (unsigned long)pUsrMapRecord->mapped_addr);
    MI_SYS_BUG_ON(1192, vma->vm_end- vma->vm_start != pUsrMapRecord->mapped_length);
    MI_SYS_FILL_LINE(1193, pUsrMapRecord);
    CamOsMemRelease(pUsrMapRecord);

    val = CamOsAtomicDecReturn(&g_mapped_cnt);
    MI_SYS_BUG_ON(1197, val <0);
}

static const struct vm_operations_struct mi_sys_usrmap_vm_ops = {
    .close = mi_sys_user_mmap_close,
    .fault = mi_sys_user_mmap_fault,
};

int mi_sys_userdev_mmap(MI_SYS_MMAP_PARAM_t *pstMmapParam, struct vm_area_struct *vma)
{
    struct scatterlist *sg;
    int i;
    int ret;
    struct sg_table *sg_table;
    unsigned long addr;
    mi_sys_user_map_record_t *pUsrMapRecord;
    unsigned long mapped_len = 0;

    MI_SYS_BUG_ON(1217, !vma);
    MI_SYS_BUG_ON(1218, !pstMmapParam);
    sg_table = pstMmapParam->sg_table;
    MI_SYS_BUG_ON(1221, !sg_table);

    CamOsTsemDown(&g_mi_sys_user_map_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_user_map_addr_hash, pUsrMapRecord, hentry, (u32)pstMmapParam->key)
    {
        if (pUsrMapRecord->key == pstMmapParam->key && pUsrMapRecord->usr_process_ctx == mi_sys_buf_get_cur_user_map_ctx())
        {
            /* another thread of the program was faster */
            CamOsTsemUp(&g_mi_sys_user_map_hash_semphore);
            return -EEXIST;
        }
    }

    pUsrMapRecord = CamOsMemAlloc(sizeof(mi_sys_user_map_record_t));
    if (!pUsrMapRecord)
    {
        CamOsTsemUp(&g_mi_sys_user_map_hash_semphore);
        return -ENOSPC;
    }

    pUsrMapRecord->u32MagicNumber = MI_SYS_USR_MAP_REC_MAGIC;
    CamOsAtomicSet(&pUsrMapRecord->ref_cnt, 0);

    MI_SYS_BUG_ON(1244, pstMmapParam->content_map_offset & ~PAGE_MASK);
    MI_SYS_BUG_ON(1245, pstMmapParam->content_map_len==0 || (pstMmapParam->content_map_len & ~PAGE_MASK));
    MI_SYS_BUG_ON(1246, vma->vm_pgoff != 0);
    MI_SYS_BUG_ON(1247, vma->vm_start+pstMmapParam->content_map_offset >= vma->vm_end);
    MI_SYS_BUG_ON(1248, vma->vm_start+pstMmapParam->content_map_offset+pstMmapParam->content_map_len > vma->vm_end);

    addr = vma->vm_start + pstMmapParam->content_map_offset;
    for_each_sg(sg_table->sgl, sg, sg_table->nents, i)
    {
        struct page *page = sg_page(sg);
        unsigned long remainder = vma->vm_end - addr;
        unsigned long len = sg->length;

        len = min(len, remainder);
        ret = remap_pfn_range(vma, addr, page_to_pfn(page), len, vma->vm_page_prot);
        if (ret)
        {
            DBG_ERR(1263, "remap_pfn_range fail\n");
            CamOsTsemUp(&g_mi_sys_user_map_hash_semphore);
            MI_SYS_FILL_LINE(1265, pUsrMapRecord);
            CamOsMemRelease(pUsrMapRecord);
            return -ENOSPC;
        }
        addr += len;
        mapped_len += len;
        if (addr >= vma->vm_end)
            break;
    }
    MI_SYS_BUG_ON(1277, mapped_len != pstMmapParam->content_map_len);

    vma->vm_private_data = pUsrMapRecord;
    vma->vm_ops = &mi_sys_usrmap_vm_ops;
    vma->vm_flags |= VM_DONTCOPY;

    pUsrMapRecord->mapped_addr = (void *)vma->vm_start;
    pUsrMapRecord->mapped_length = vma->vm_end - vma->vm_start;
    pUsrMapRecord->user_addr = (void *)(vma->vm_start + pstMmapParam->content_map_offset);
    pUsrMapRecord->user_addr_len = pstMmapParam->content_map_len;
    pUsrMapRecord->usr_process_ctx = mi_sys_buf_get_cur_user_map_ctx();
    pUsrMapRecord->key = pstMmapParam->key;
    CamOsAtomicIncReturn(&g_mapped_cnt);

    CAM_OS_HASH_ADD(g_mi_sys_user_map_addr_hash, &pUsrMapRecord->hentry, (u32)pUsrMapRecord->key);
    CamOsTsemUp(&g_mi_sys_user_map_hash_semphore);
    return 0;
}

static inline int _mi_sys_try_get_usr_map_addr(void *key, void **pp_user_map_ptr, long unsigned int *pLen)
{
    mi_sys_user_map_record_t *pUsrMapRecord;

    CamOsTsemDown(&g_mi_sys_user_map_hash_semphore);

    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_user_map_addr_hash, pUsrMapRecord, hentry, (u32)key)
    {
        MI_SYS_BUG_ON(1308, pUsrMapRecord->u32MagicNumber != MI_SYS_USR_MAP_REC_MAGIC);
        if (pUsrMapRecord->key == key && pUsrMapRecord->usr_process_ctx == mi_sys_buf_get_cur_user_map_ctx())
        {
            *pp_user_map_ptr = pUsrMapRecord->user_addr;
            *pLen = pUsrMapRecord->user_addr_len;
            CamOsAtomicIncReturn(&pUsrMapRecord->ref_cnt);
            CamOsTsemUp(&g_mi_sys_user_map_hash_semphore);
            return MI_SUCCESS;
        }
    }

    *pp_user_map_ptr = NULL;
    CamOsTsemUp(&g_mi_sys_user_map_hash_semphore);
    return MI_ERR_SYS_UNEXIST;
}

static inline int _mi_sys_try_unmap_usr_map(void *key)
{
    mi_sys_user_map_record_t *pUsrMapRecord;
    unsigned long mapped_addr, mapped_length;
    int ret, ref_cnt;

    CamOsTsemDown(&g_mi_sys_user_map_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_user_map_addr_hash, pUsrMapRecord, hentry, (u32)key)
    {
        MI_SYS_BUG_ON(1331, pUsrMapRecord->u32MagicNumber != MI_SYS_USR_MAP_REC_MAGIC);
        if (pUsrMapRecord->key == key && pUsrMapRecord->usr_process_ctx == mi_sys_buf_get_cur_user_map_ctx())
        {
            /* another thread can unmap the memory, which frees the record */
            ref_cnt = CamOsAtomicDecReturn(&pUsrMapRecord->ref_cnt);
            mapped_addr = (unsigned long)pUsrMapRecord->mapped_addr;
            mapped_length = pUsrMapRecord->mapped_length;
            CamOsTsemUp(&g_mi_sys_user_map_hash_semphore);
            if (ref_cnt <= 0)
            {
                CamOsMiuPipeFlush();
                down_write(&current->mm->mmap_sem);
                ret = do_munmap(mi_sys_buf_get_cur_user_map_ctx(), mapped_addr, mapped_length);
                up_write(&current->mm->mmap_sem);
                MI_SYS_BUG_ON(1347, ret);
            }
            return MI_SUCCESS;
        }
    }
    CamOsTsemUp(&g_mi_sys_user_map_hash_semphore);
    return MI_ERR_SYS_UNEXIST;
}

static inline int _is_in_mi_sys_mma_heap_range(unsigned long beg_pfn, unsigned long count)
{
    int i;
    MI_PHY beg_cpu_bus_addr;
    MI_PHY end_cpu_bus_addr;

    MI_SYS_BUG_ON(1365, count ==0 || beg_pfn+count<=beg_pfn);
    MI_SYS_BUG_ON(1366, mstar_driver_boot_mma_buffer_num > MAX_MMA_AREAS);

    beg_cpu_bus_addr = beg_pfn << PAGE_SHIFT;
    end_cpu_bus_addr = (beg_pfn + count) << PAGE_SHIFT;

    for (i = 0; i < mstar_driver_boot_mma_buffer_num; i++)
    {
        if (mma_config[i].size == 0)
            continue;
        if (beg_cpu_bus_addr >= mma_config[i].reserved_start
            && end_cpu_bus_addr <= mma_config[i].reserved_start + mma_config[i].size)
            return 1;
    }

    return 0;
}

int mi_sys_check_page_range_mapable(unsigned long pfn, long count)
{
    MI_SYS_BUG_ON(1386, count <= 0);

    if (_is_in_mi_sys_mma_heap_range(pfn, count))
        return 1;

    while (count > 0)
    {
        if (pfn_valid(pfn) && !_is_in_mi_sys_mma_heap_range(pfn, 1))
            return 0;
        pfn++;
        count--;
    }

    return 1;
}

static int mi_sys_map_sg_table(struct sg_table *sg_table, void **pp_virt_addr, unsigned int ops_flag, void *key)
{
    unsigned long populate;
    struct scatterlist *sg;
    int i;
    int total_len = 0;
    MI_SYS_MMAP_PARAM_t *stMapParam;
    struct vm_area_struct *vma;

    stMapParam = CamOsMemAlloc(sizeof(MI_SYS_MMAP_PARAM_t));
    if (!stMapParam)
    {
        *pp_virt_addr = NULL;
        DBG_ERR(1418, "kmalloc fail\n");
        return MI_ERR_SYS_FAILED;
    }

    for_each_sg(sg_table->sgl, sg, sg_table->nents, i)
    {
        total_len += sg->length;
        if (!(ops_flag & 0x1))
        {
            if (!mi_sys_check_page_range_mapable(page_to_pfn(sg_page(sg)), sg->length >> PAGE_SHIFT))
            {
                DBG_ERR(1431, "mi_sys_check_page_range_mapable failed\n");
                CamOsMemRelease(stMapParam);
                MI_SYS_BUG_ON(1433, 1);
            }
        }
    }
    MI_SYS_BUG_ON(1439, total_len == 0);

    stMapParam->key = key;
    stMapParam->sg_table = sg_table;
    stMapParam->content_map_offset = 0;
    stMapParam->content_map_len = total_len;
    stMapParam->skip = 0;
    if (ops_flag & 0x2)
        stMapParam->skip |= 0x2;

    down_write(&current->mm->mmap_sem);
    *pp_virt_addr = (void *)do_mmap(NULL, 0, total_len, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_NORESERVE, 0, 0, &populate);
    if (IS_ERR_OR_NULL(*pp_virt_addr))
        goto fail;

    vma = find_vma(current->mm, (unsigned long)*pp_virt_addr);
    if (!vma || (unsigned long)*pp_virt_addr < vma->vm_start)
        goto fail;

    if (mi_sys_userdev_mmap(stMapParam, vma))
        goto fail;
    up_write(&current->mm->mmap_sem);
    CamOsMemRelease(stMapParam);
    return MI_SUCCESS;

fail:
    DBG_ERR(1473, "[thread:%s pid:%d] *pp_virt_addr:%p, vma:%p, total_len:%d, maybe mmap leak!!!\n", current->comm, current->pid, *pp_virt_addr, vma, total_len);
    if (!IS_ERR(*pp_virt_addr) && *pp_virt_addr)
        do_munmap(current->mm, (unsigned long)*pp_virt_addr, total_len);
    *pp_virt_addr = NULL;
    up_write(&current->mm->mmap_sem);
    CamOsMemRelease(stMapParam);
    return MI_ERR_SYS_BUSY;
}

int mi_sys_buf_mgr_user_map(struct sg_table *sg_table, void **pp_user_map_ptr, void *key, unsigned int ops_flag)
{
    int ret, map_ret;
    unsigned long total_len;
    struct scatterlist *sg;
    int i;

    MI_SYS_BUG_ON(1491, !sg_table);

    ret = _mi_sys_try_get_usr_map_addr(key, pp_user_map_ptr, &total_len);
    if (ret != MI_SUCCESS)
    {
        map_ret = mi_sys_map_sg_table(sg_table, pp_user_map_ptr, ops_flag, key);
        ret = _mi_sys_try_get_usr_map_addr(key, pp_user_map_ptr, &total_len);
        if (ret != MI_SUCCESS)
        {
            if (map_ret != MI_SUCCESS)
                ret = map_ret;
            goto RET;
        }
    }

    for_each_sg(sg_table->sgl, sg, sg_table->nents, i)
        total_len -= sg->length;
    MI_SYS_BUG_ON(1512, total_len);

RET:
    if (!(ops_flag & 0x2))
    {
        sg_free_table(sg_table);
        CamOsMemRelease(sg_table);
    }
    return ret;
}

int mi_sys_buf_mgr_user_unmap(void *key)
{
    return _mi_sys_try_unmap_usr_map(key);
}

int mi_sys_buf_mgr_vmap_kern(struct sg_table *sg_table, void **pp_kern_map_ptr, unsigned int ops_flag)
{
    struct scatterlist *sg;
    int page_count = 0;
    struct page **pages;
    int i, j, k;

    MI_SYS_BUG_ON(1561, !sg_table);
    MI_SYS_BUG_ON(1562, !pp_kern_map_ptr);
    *pp_kern_map_ptr = NULL;

    for_each_sg(sg_table->sgl, sg, sg_table->nents, i)
    {
        page_count += sg->length >> PAGE_SHIFT;
        if (!(ops_flag & 0x1))
        {
            if (!mi_sys_check_page_range_mapable(page_to_pfn(sg_page(sg)), sg->length >> PAGE_SHIFT))
            {
                DBG_ERR(1572, "mi_sys_check_page_range_mapable failed \n");
                MI_SYS_BUG_ON(1573, 1);
            }
        }
    }
    MI_SYS_BUG_ON(1579, !page_count);

    pages = vmalloc(sizeof(struct page *) * page_count);
    if (!pages)
    {
        DBG_ERR(1583, "vmalloc fail\n");
        return MI_ERR_SYS_NOBUF;
    }

    k = 0;
    for_each_sg(sg_table->sgl, sg, sg_table->nents, i)
    {
        page_count = PAGE_ALIGN(sg->length) >> PAGE_SHIFT;
        for (j = 0; j < page_count; j++)
            pages[k++] = sg_page(sg) + j;
    }

    *pp_kern_map_ptr = vmap(pages, k, VM_MAP, PAGE_KERNEL);
    vfree(pages);
    if (!*pp_kern_map_ptr)
    {
        DBG_ERR(1599, "vmap fail\n");
        return MI_ERR_SYS_FAILED;
    }

    return MI_SUCCESS;
}

int mi_sys_buf_mgr_vunmap_kern(void *va_in_kern)
{
    MI_SYS_BUG_ON(1626, !va_in_kern);
    CamOsMiuPipeFlush();
    CamOsPhyMemUnMap(va_in_kern, 0);

    return MI_SUCCESS;
}

MI_S32 mi_sys_buf_mgr_flush_inv_cache(void *va, unsigned long len)
{
    if (len == 0)
    {
        DBG_WRN(1653, "len is 0,may give wrong parameter!");
        return MI_ERR_SYS_FAILED;
    }

    if ((unsigned long)va >= PAGE_OFFSET)
    {
        CamOsMemFlush(va, len);
    }
    else if (current->mm)
    {
        CamOsMemFlush(va, len);
        CamOsMiuPipeFlush();
    }

    return MI_SUCCESS;
}

MI_S32 mi_sys_buf_map_kern_va(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bFlushCache)
{
    MI_SYS_BUG_ON(1798, !pstBufAllocation);
    MI_SYS_BUG_ON(1799, !pstBufInfo);

    switch (pstBufInfo->eBufType)
    {
        case E_MI_SYS_BUFDATA_RAW:
            if (pstBufInfo->stRawData.pVirAddr)
            {
                MI_SYS_BUG_ON(1810, (unsigned long )pstBufInfo->stRawData.pVirAddr<(unsigned long )PAGE_OFFSET);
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
            DBG_ERR(1833, "doen't support map frame at this time because mapping frame will waste too much kernel va space\n");
            MI_SYS_BUG_ON(1834, 1);
            break;
        case E_MI_SYS_BUFDATA_META:
            if (pstBufInfo->stMetaData.pVirAddr)
            {
                MI_SYS_BUG_ON(1863, (unsigned long )pstBufInfo->stMetaData.pVirAddr<(unsigned long )PAGE_OFFSET);
                return MI_SUCCESS;
            }
            pstBufInfo->stMetaData.pVirAddr = pstBufAllocation->ops.vmap_kern(pstBufAllocation);

            MI_SYS_BUG_ON(1872, !pstBufInfo->stMetaData.pVirAddr);
            break;
        case E_MI_SYS_BUFDATA_MULTIPLANE:
            DBG_ERR(1875, "doen't support map frame at this time because mapping frame will waste too much kernel va space\n");
            MI_SYS_BUG_ON(1876, 1);
            break;
        default:
            MI_SYS_BUG_ON(1915, 1);
    }

    return MI_SUCCESS;
}

static inline void _mi_sys_QuickClearBuf(MI_GFX_Surface_t *p_dstSurf, MI_GFX_Rect_t *p_rect, MI_U32 color)
{
    MI_U16 u16Fence;

    MI_SYS_BUG_ON(1935, !mi_sys_gfx_ops.MI_GFX_QuickFillFunc);
    MI_SYS_BUG_ON(1936, !mi_sys_gfx_ops.MI_GFX_WaitAllDoneFunc);

    mi_sys_gfx_ops.MI_GFX_QuickFillFunc(p_dstSurf, p_rect, color, &u16Fence);
    mi_sys_gfx_ops.MI_GFX_WaitAllDoneFunc(FALSE, u16Fence);
}

static inline void _mi_sys_clear_padding(MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_PHY u64PHYADDR, MI_U32 u32Stride,
                                        MI_U32 color)
{
    MI_U32 u32XEnd = 0;
    MI_U32 u32YEnd = 0;

    if (MI_SYS_Is_InsmodModule("gfx"))
    {
        if (!gbIsGfxOpen)
        {
            MI_SYS_BUG_ON(1958, !mi_sys_gfx_ops.MI_GFX_OpenFunc);
            if (mi_sys_gfx_ops.MI_GFX_OpenFunc() != MI_SUCCESS)
                MI_SYS_BUG_ON(1960, 1);
            gbIsGfxOpen = TRUE;
        }
    }
    else
    {
        DBG_INFO(1968, "use msys_dma_fill.\n");
    }

    {
        MI_GFX_Surface_t dstSurf;
        MI_GFX_Rect_t rect;

        switch (pstFrameCfg->eFormat)
        {
            case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
                dstSurf.eColorFmt = E_MI_GFX_FMT_YUV422;
                break;
            case E_MI_SYS_PIXEL_FRAME_ARGB8888:
                dstSurf.eColorFmt = E_MI_GFX_FMT_ARGB8888;
                break;
            case E_MI_SYS_PIXEL_FRAME_ABGR8888:
                dstSurf.eColorFmt = E_MI_GFX_FMT_ABGR8888;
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
                break;
        }

        u32XEnd = MI_SYS_ALIGN_UP(pstFrameCfg->u16Width, pstFrameCfg->stFrameBufExtraConf.u16BufHAlignment);
        u32YEnd = MI_SYS_ALIGN_UP(pstFrameCfg->u16Height, pstFrameCfg->stFrameBufExtraConf.u16BufVAlignment);

        if (pstFrameCfg->stFrameBufExtraConf.bClearPadding >> 4)
        {
            u32XEnd = min(u32XEnd, u32Stride);

            if (!gbIsGfxOpen)
            {
                if (u32XEnd && u32YEnd)
                {
                    MI_SYS_IMPL_MemsetPa(u64PHYADDR, color, u32XEnd * u32YEnd);
                    DBG_INFO(2020, "MemsetPa:(%llx 0x%x %u %u)\n", u64PHYADDR, color, u32XEnd, u32YEnd);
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
                    if (!gbIsGfxOpen)
                    {
                        MI_U32 i = 0, offset = 0, size = 0;
                        void *pVirAddr = mi_sys_Vmap(u64PHYADDR, u32Stride * u32YEnd, FALSE);

                        size = u32XEnd - pstFrameCfg->u16Width;
                        for (i = 0; i < u32YEnd; i++)
                        {
                            offset = i * u32Stride + pstFrameCfg->u16Width;
                            memset(pVirAddr + offset, color & 0xFF, size);
                        }
                        mi_sys_UnVmap(pVirAddr);

                        DBG_INFO(2077, "MemsetPa:(%llx 0x%x %u %u)\n", u64PHYADDR, color, u32Stride, u32YEnd - pstFrameCfg->u16Height);
                    }
                    else
                    {
                        dstSurf.phyAddr = u64PHYADDR;
                        dstSurf.u32Width = u32XEnd;
                        dstSurf.u32Height = u32YEnd - pstFrameCfg->u16Height;
                        dstSurf.u32Stride = u32Stride;

                        rect.s32Xpos = pstFrameCfg->u16Width;
                        rect.s32Ypos = 0;
                        rect.u32Width = u32XEnd - pstFrameCfg->u16Width;
                        rect.u32Height = pstFrameCfg->u16Height;
                        _mi_sys_QuickClearBuf(&dstSurf, &rect, color);
                    }
                }
            }

            if (u32YEnd > pstFrameCfg->u16Height)
            {
                if (!gbIsGfxOpen)
                {
                    if (u32Stride)
                    {
                        MI_SYS_IMPL_MemsetPa(u64PHYADDR + pstFrameCfg->u16Height * u32Stride, color,
                                             u32Stride * (u32YEnd - pstFrameCfg->u16Height));
                        DBG_INFO(2112, "MemsetPa:(%llx 0x%x %u %u)\n", u64PHYADDR, color, u32Stride, u32YEnd - pstFrameCfg->u16Height);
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

MI_U32 _mi_clear_framebuf_pading_area(MI_SYS_FrameData_t *pstFrameData, MI_SYS_BufFrameConfig_t *pstFrameCfg)
{
    MI_SYS_BufFrameConfig_t stFrameCfg0, stFrameCfg1;

    MI_SYS_BUG_ON(2149, pstFrameData->u16Width != pstFrameCfg->u16Width);
    MI_SYS_BUG_ON(2150, pstFrameData->u16Height != pstFrameCfg->u16Height);
    MI_SYS_BUG_ON(2151, pstFrameData->ePixelFormat != pstFrameCfg->eFormat);

    if (pstFrameData->eTileMode != E_MI_SYS_FRAME_TILE_MODE_NONE)
    {
        return MI_ERR_SYS_FAILED;
    }

    memcpy(&stFrameCfg0, pstFrameCfg, sizeof(MI_SYS_BufFrameConfig_t));
    memcpy(&stFrameCfg1, pstFrameCfg, sizeof(MI_SYS_BufFrameConfig_t));
    switch (pstFrameCfg->eFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 2;
            _mi_sys_clear_padding(&stFrameCfg0, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 4;
            _mi_sys_clear_padding(&stFrameCfg0, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            stFrameCfg0.u16Width = pstFrameCfg->u16Width * 2;
            _mi_sys_clear_padding(&stFrameCfg0, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            _mi_sys_clear_padding(&stFrameCfg0, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFrameCfg->u16Width;
            stFrameCfg1.u16Height = pstFrameCfg->u16Height;
            _mi_sys_clear_padding(&stFrameCfg1, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            _mi_sys_clear_padding(&stFrameCfg0, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);

            stFrameCfg1.u16Width = pstFrameCfg->u16Width;
            stFrameCfg1.u16Height = pstFrameCfg->u16Height / 2;
            stFrameCfg1.stFrameBufExtraConf.u16BufVAlignment = pstFrameCfg->stFrameBufExtraConf.u16BufVAlignment / 2;
            _mi_sys_clear_padding(&stFrameCfg1, pstFrameData->phyAddr[1], pstFrameData->u32Stride[1], 0x80808080);
            break;
        default:
            stFrameCfg0.u16Width = pstFrameData->u32Stride[0];
            _mi_sys_clear_padding(&stFrameCfg0, pstFrameData->phyAddr[0], pstFrameData->u32Stride[0], 0);
            break;
    }

    return MI_SUCCESS;
}
