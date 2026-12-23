#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/wait.h>
#include <linux/uaccess.h>

#include "mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_inferenceGraph.h"
#include "mi_sys_chunk_impl.h"
#include "mi_sys_mma_heap_impl.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"
#include "mi_syscfg_datatype.h"
#include "mi_syscfg.h"
#include "mdrv_miu.h"
#include "mi_sys_debug.h"

#define __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ 0x484d4d41
#ifndef __MI_SYS_ALLOCATOR_MAGIC_NUM__
#define __MI_SYS_ALLOCATOR_MAGIC_NUM__ 0x4d414c43
#endif
#ifndef __MI_SYS_CHUNK_MAGIC_NUM__
#define __MI_SYS_CHUNK_MAGIC_NUM__ 0x48454150
#endif
#ifndef __MI_SYS_BUFINFO_MAGIC_NUM__
#define __MI_SYS_BUFINFO_MAGIC_NUM__ 0x4d4e000000000000ULL
#define MI_SYS_MAGIC_NUM(x) ((x) & 0xffff000000000000ULL)
#endif

#define IMI_ALIGN_MASK (~(256UL - 1))
#define MMU_ENTRY_MAX_NUM 1024
#define MI_SYS_MMU_PAGE_SHIFT (17 + u16PageMode)
#define MI_SYS_MMU_PAGE_SIZE (0x20000 << u16PageMode)

extern long unsigned int lx_mem_size;
extern long unsigned int lx_mem2_size;
extern long unsigned int lx_mem3_size;
extern CamOsTsem_t g_miSysGlobalSramInfo;
extern CamOsCondition_t mi_sys_SramWaitCond;
extern MI_BOOL g_bSramChange;

void generic_allocation_on_ref(MI_SYS_BufferAllocation_t *pstBufAllocation);
void generic_allocation_on_unref(MI_SYS_BufferAllocation_t *pstBufAllocation);
MI_S32 generic_allocator_on_ref(mi_sys_Allocator_t *pstAllocator);
MI_S32 generic_allocator_on_unref(mi_sys_Allocator_t *pstAllocator);

void _MI_SYS_Check_MMU_List_Coherence(mi_sys_mma_allocator_t *pst_mma_allocator);
inline void _MI_SYS_MMU_Callback(unsigned int status, short unsigned int u16PhyAddrEntry, short unsigned int u16ClientId, unsigned char u8IsWriteCmd);
inline MI_U32 mi_sys_mmapTotalSize(void);
MI_S32 mi_sys_mma_ConfigPageMode(MI_U32 u32Length);
mi_sys_mma_allocator_t *mi_sys_mma_allocator_create(const char *mma_heap_name, long long unsigned int cpu_bus_addr, long unsigned int length);
MI_S32 mi_sys_mma_allocator_destory(mi_sys_mma_allocator_t *pst_mma_allocator);
static inline void mi_sys_mma_allocator_free_allocation(mi_sys_mma_allocator_t *pst_mma_allocator, mi_sys_mma_buf_allocation_t *pst_mma_allocation);
MI_SYS_BufferAllocation_t *mi_sys_mma_find_allocation_by_pa(long unsigned int phy_addr);
MI_S32 mi_sys_mma_exchange_bufinfo(MI_SYS_BufferAllocation_t *pstBufferAllocation, MI_U64 u64Private);
MI_SYS_BufferAllocation_t *mi_sys_mma_allocator_alloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
inline int mi_sys_mma_allocator_suit_bufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig);
MI_S32 mi_sys_mma_allocator_on_release(mi_sys_Allocator_t *pstAllocator);
void mi_sys_mma_allocation_on_release(MI_SYS_BufferAllocation_t *pst_allocation);
static inline void *mi_sys_mma_allocator_map_usr(mi_sys_mma_allocator_t *pst_mma_allocator, mi_sys_mma_buf_allocation_t *pst_mma_allocation);
static inline void mi_sys_mma_allocator_unmap_usr(mi_sys_mma_allocator_t *pst_mma_allocator, mi_sys_mma_buf_allocation_t *pst_mma_allocation);
void *mi_sys_mma_allocation_map_user(MI_SYS_BufferAllocation_t *pstAllocation);
void mi_sys_mma_allocation_unmap_user(MI_SYS_BufferAllocation_t *pstAllocation);
MI_SYS_BufferAllocation_t *mi_sys_alloc_from_mma_allocators(const char *mma_heap_name, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_U64 u64Private);
static inline void *mi_sys_mma_allocator_vmap_kern(mi_sys_mma_allocator_t *pst_mma_allocator, mi_sys_mma_buf_allocation_t *pst_mma_allocation);
void *mi_sys_mma_allocation_vmap_kern(MI_SYS_BufferAllocation_t *pstAllocation);
inline void mi_sys_mma_allocation_vunmap_kern(MI_SYS_BufferAllocation_t *pstAllocation);
static inline void *mi_sys_mma_allocator_vmap_kern_offset_length(mi_sys_mma_allocator_t *pst_mma_allocator, MI_U32 offset, MI_U32 length);
static inline int mi_sys_mma_allocator_vunmap_kern_offset_length(void *kern_vmap_ptr);
static MI_S32 _mi_sys_mma_allocator_proc_dump_info(MI_SYS_DEBUG_HANDLE_t handle, mi_sys_mma_allocator_t *pst_mma_allocator);
MI_S32 mi_sys_mma_allocator_proc_dump_attr(MI_SYS_DEBUG_HANDLE_t handle, void *private);
MI_S32 mi_sys_mma_allocator_proc_exec_cmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private);
int mma_heap_info_show(void);
MI_S32 mi_sys_mma_allocator_proc_dump_attr_for_dev(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *private);
MI_S32 MI_SYS_IMPL_DebugMmu(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

static bool bEnableMmu = 1;
static int entry_size;

MI_BOOL MI_SYS_CheckSramFlagDone(MI_SYS_ModDev_t *pstModDev);

module_param(bEnableMmu, bool, 0644);
module_param(entry_size, int, 0644);
MODULE_PARM_DESC(bEnableMmu, "enable/disable mmu");
MODULE_PARM_DESC(entry_size, "set mmu entry size");

static CamOsAtomic_t g_atomAddSizeBefore;
static CamOsAtomic_t g_atomAddSizeAfter;
static CamOsAtomic_t g_atomMmuDelayUnMap;
static mi_sys_mma_allocator_t *g_pstMmaAllocator;

CamOsAtomic_t g_atomMmuPrintLog;
CamOsTsem_t g_mmaListSemlock;
struct CamOsListHead_t g_mmaHeapList = CAM_OS_LIST_HEAD_INIT(g_mmaHeapList);

CamOsMemCache_t g_miSysMmaAllocationCachep;

static MI_U16 u16PageMode;
static struct CamOsHListHead_t g_mi_sys_mma_heap_phy_hash[256];
CamOsTsem_t g_miSysMmaHeapPhyHashSemalock;
MI_BOOL g_mmuMmaEnable;
mi_sys_chunk_mgr_t *g_miSysPstChunkMgr;

int mi_sys_buf_mgr_vmap_kern(MI_PHY phyAddr, unsigned int size, void **pp_kern_map_ptr, unsigned int ops_flag);

void _MI_SYS_Check_MMU_List_Coherence(mi_sys_mma_allocator_t *pst_mma_allocator)
{
    int i;
    int count = 0, count1 = 0;
    MMU_MMA_PA_Slice_t *pstMMUPASlice;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstMMUPASlice, &pst_mma_allocator->pstMmaMmuInfo->free_mmu_pa_slice_list, list)
    {
        count++;
        MI_SYS_BUG_ON(84, pstMMUPASlice->current_mmu_index != -1);
    }

    MI_SYS_BUG_ON(86, count != pst_mma_allocator->pstMmaMmuInfo->free_list_length);

    for (i = 0; i < pst_mma_allocator->pstMmaMmuInfo->real_entry_num; i++)
    {
        if (pst_mma_allocator->pstMmaMmuInfo->mmu_pa_slices[i].current_mmu_index >= 0)
        {
            MI_SYS_BUG_ON(92, pst_mma_allocator->pstMmaMmuInfo->mmu_pa_slices[i].current_mmu_index >= MMU_ENTRY_MAX_NUM);
            MI_SYS_BUG_ON(93, pst_mma_allocator->pstMmaMmuInfo ->mmu_va2pa_map[pst_mma_allocator->pstMmaMmuInfo->mmu_pa_slices[i].current_mmu_index] != &pst_mma_allocator->pstMmaMmuInfo->mmu_pa_slices[i]);
            count1++;
        }
    }

    MI_SYS_BUG_ON(99, count + count1 != pst_mma_allocator->pstMmaMmuInfo->real_entry_num);
}

buf_allocator_ops_t g_mmaAllocatorOps = {
    .OnRef = generic_allocator_on_ref,
    .OnUnref = generic_allocator_on_unref,
    .OnRelease = mi_sys_mma_allocator_on_release,
    .alloc = mi_sys_mma_allocator_alloc,
    .suit_bufconfig = mi_sys_mma_allocator_suit_bufconfig,
};

buf_allocation_ops_t mma_allocation_ops = {
    .OnRef = generic_allocation_on_ref,
    .OnUnref = generic_allocation_on_unref,
    .OnRelease = mi_sys_mma_allocation_on_release,
    .map_user = mi_sys_mma_allocation_map_user,
    .unmap_user = mi_sys_mma_allocation_unmap_user,
    .vmap_kern = mi_sys_mma_allocation_vmap_kern,
    .vunmap_kern = mi_sys_mma_allocation_vunmap_kern,
};

MI_BOOL g_bHwSupportMmu = TRUE;

inline void _MI_SYS_MMU_Callback(unsigned int status, short unsigned int u16PhyAddrEntry, short unsigned int u16ClientId, unsigned char u8IsWriteCmd)
{
    DBG_WRN(192, "[%s] Status=0x%x, PhyAddr=0x%llx, ClientId=0x%x, IsWrite=%d \n\n", __FUNCTION__, status,
            (MI_U64)(u16PhyAddrEntry * MI_SYS_MMU_PAGE_SIZE + 0x60000000), u16ClientId, u8IsWriteCmd);

    if (CamOsAtomicRead(&g_atomMmuPrintLog) && g_miSysPstChunkMgr)
    {
        dump_chunk_mgr_printk(g_miSysPstChunkMgr);
    }
}

inline MI_U32 mi_sys_mmapTotalSize(void)
{
    MI_U32 u32RetTotalSize;
    const MI_SYSCFG_MemoryInfo_t *pstMem = NULL;

    if (MI_SYSCFG_GetMemoryInfo(&pstMem))
    {
        return pstMem->u32TotalSize;
    }
    else
    {
        u32RetTotalSize = (lx_mem_size == -1 ? 0 : lx_mem_size);
        u32RetTotalSize += (lx_mem2_size == -1 ? 0 : lx_mem2_size);
        u32RetTotalSize += (lx_mem3_size == -1 ? 0 : lx_mem3_size);
        return u32RetTotalSize;
    }
}

MI_U16 mi_sys_mma_GetPageMode(void)
{
    return u16PageMode;
}

MI_S32 mi_sys_mma_ConfigPageMode(MI_U32 u32Length)
{
    MI_U32 u32Size = mi_sys_mmapTotalSize();

    u16PageMode = 2;

    if (entry_size > 0 && entry_size * 1024 == 512 * 1024)
    {
        return MI_SUCCESS;
    }

    if (u32Size <= 0x10000000)
    {
        u16PageMode = 1;
    }
    if (entry_size > 0 && entry_size * 1024 == 256 * 1024)
    {
        if (u32Length < 0x10000000)
        {
            u16PageMode = 1;
            return MI_SUCCESS;
        }
    }

    if (u32Size <= 0x8000000)
    {
        u16PageMode = 0;
    }
    if (entry_size > 0 && entry_size * 1024 == 128 * 1024 && u32Length < 0x8000000)
    {
        u16PageMode = 0;
        return MI_SUCCESS;
    }

    return MI_SUCCESS;
}

mi_sys_mma_allocator_t *mi_sys_mma_allocator_create(const char *mma_heap_name, long long unsigned int cpu_bus_addr,
                                                    long unsigned int length)
{
    mi_sys_mma_allocator_t *pstMmaAllocator;
    mi_sys_mma_allocator_t *tmpPstMmaAllocator;
    mi_sys_mma_allocator_t *pstFatherMmaAlloctor = NULL;
    int ret;
    struct CamOsListHead_t *pos;
    long unsigned int realChunkSize = length;
    mi_sys_AllocatorProcfsOps_t ops;

    MI_SYS_BUG_ON(281, cpu_bus_addr & ~PAGE_MASK);
    MI_SYS_BUG_ON(282, !length);
    if (!strncmp("imi_mma_heap", mma_heap_name, strlen(mma_heap_name)))
    {
        MI_SYS_BUG_ON(285, length & ~IMI_ALIGN_MASK);
    }
    else
    {
        MI_SYS_BUG_ON(289, length & ~PAGE_MASK);
    }

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
    {
        tmpPstMmaAllocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        if (tmpPstMmaAllocator->heap_name[0] && mma_heap_name)
        {
            if (!strncmp(tmpPstMmaAllocator->heap_name, mma_heap_name, strlen(mma_heap_name))
                && cpu_bus_addr == tmpPstMmaAllocator->heap_base_cpu_bus_addr
                && length == tmpPstMmaAllocator->length)
            {
                DBG_ERR(302, "mma heap already exist! mma_heap_name=%s   cpu_bus_addr=0x%llx   length=0x%lx\n",
                        mma_heap_name, cpu_bus_addr, length);
                CamOsTsemUp(&g_mmaListSemlock);
                return NULL;
            }

            if (tmpPstMmaAllocator->heap_base_cpu_bus_addr <= cpu_bus_addr
                && tmpPstMmaAllocator->heap_base_cpu_bus_addr + tmpPstMmaAllocator->length >= cpu_bus_addr + length)
            {
                pstFatherMmaAlloctor = tmpPstMmaAllocator;
                break;
            }
        }
    }
    CamOsTsemUp(&g_mmaListSemlock);

    pstMmaAllocator = (mi_sys_mma_allocator_t *)CamOsMemAlloc(sizeof(mi_sys_mma_allocator_t));
    if (!pstMmaAllocator)
    {
        DBG_ERR(320, " fail\n");
        return NULL;
    }

    memset(pstMmaAllocator, 0, sizeof(mi_sys_mma_allocator_t));

    if (g_bHwSupportMmu && bEnableMmu)
    {
        MI_BOOL bEnable;
        short unsigned int nRegion, nReplaceRegion;

        mi_sys_mma_ConfigPageMode(length);
        nRegion = (mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr) >> (27 + u16PageMode)) & (0x1f >> u16PageMode);
        nReplaceRegion = (0x60000000 >> (27 + u16PageMode)) & (0x1f >> u16PageMode);
        bEnable = (nRegion < nReplaceRegion
                   && (MI_U32)mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr) + length <= (nRegion + 1) * MI_SYS_MMU_PAGE_SIZE * MMU_ENTRY_MAX_NUM)
                      ? TRUE
                      : FALSE;

        if (strncmp("imi_mma_heap", mma_heap_name, strlen(mma_heap_name))
            && strncmp("mma_heap_codec", mma_heap_name, strlen(mma_heap_name))
            && strncmp("mma_heap_ipu", mma_heap_name, strlen(mma_heap_name)))
        {
            if (bEnable && !g_mmuMmaEnable)
            {
                int i;
                MI_S32 s32ret;

                length = ((cpu_bus_addr + length) / MI_SYS_MMU_PAGE_SIZE) * MI_SYS_MMU_PAGE_SIZE
                         - ((cpu_bus_addr + MI_SYS_MMU_PAGE_SIZE - 1) & ~(MI_SYS_MMU_PAGE_SIZE - 1));
                cpu_bus_addr = (cpu_bus_addr + MI_SYS_MMU_PAGE_SIZE - 1) & ~(MI_SYS_MMU_PAGE_SIZE - 1);

                MDrv_MMU_Reset();

                MDrv_MMU_SetPageSize(u16PageMode);
                s32ret = MDrv_MMU_SetRegion(nReplaceRegion, nRegion);
                if (s32ret)
                {
                    s32ret = MDrv_MMU_SetRegion(nRegion, nRegion);
                    MI_SYS_BUG_ON(361, s32ret);
                    nReplaceRegion = nRegion;
                }

                MDrv_MMU_CallbackFunc(_MI_SYS_MMU_Callback);

                CamOsAtomicSet(&g_atomAddSizeBefore, 0);
                CamOsAtomicSet(&g_atomAddSizeAfter, 0);
                CamOsAtomicSet(&g_atomMmuDelayUnMap, 0);
                CamOsAtomicSet(&g_atomMmuPrintLog, 0);

                pstMmaAllocator->bEnableMmu = TRUE;
                pstMmaAllocator->pstMmaMmuInfo = (mi_sys_mma_mmu_info_t *)CamOsMemAlloc(sizeof(mi_sys_mma_mmu_info_t));
                if (!pstMmaAllocator->pstMmaMmuInfo)
                {
                    CamOsMemRelease(pstMmaAllocator);
                    DBG_ERR(377, " fail\n");
                    return NULL;
                }

                memset(pstMmaAllocator->pstMmaMmuInfo, 0, sizeof(mi_sys_mma_mmu_info_t));
                pstMmaAllocator->pstMmaMmuInfo->first_entry = (mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr) >> MI_SYS_MMU_PAGE_SHIFT) & (MMU_ENTRY_MAX_NUM - 1);
                pstMmaAllocator->pstMmaMmuInfo->real_entry_num = length >> MI_SYS_MMU_PAGE_SHIFT;
                CAM_OS_INIT_LIST_HEAD(&pstMmaAllocator->pstMmaMmuInfo->free_mmu_pa_slice_list);
                pstMmaAllocator->mmu_start_addr = MI_SYS_MMU_PAGE_SIZE * nReplaceRegion * MMU_ENTRY_MAX_NUM;

                for (i = 0; i < MMU_ENTRY_MAX_NUM; i++)
                {
                    CamOsAtomicSet(&pstMmaAllocator->pstMmaMmuInfo->mmu_va_entry_refcnt[i], 0);
                    pstMmaAllocator->pstMmaMmuInfo->mmu_va2pa_map[i] = NULL;
                    pstMmaAllocator->pstMmaMmuInfo->mmu_pa_slices[i].current_mmu_index = -1;
                    pstMmaAllocator->pstMmaMmuInfo->mmu_pa_slices[i].bMmuDelayUnMmap = FALSE;
                    if (i < pstMmaAllocator->pstMmaMmuInfo->real_entry_num
                        && pstMmaAllocator->pstMmaMmuInfo->first_entry + pstMmaAllocator->pstMmaMmuInfo->real_entry_num < MMU_ENTRY_MAX_NUM)
                    {
                        pstMmaAllocator->pstMmaMmuInfo->free_list_length++;
                        pstMmaAllocator->pstMmaMmuInfo->mmu_pa_slices[i].phy_addr =
                            mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr) + i * MI_SYS_MMU_PAGE_SIZE;
                        CAM_OS_LIST_ADD_TAIL(&pstMmaAllocator->pstMmaMmuInfo->mmu_pa_slices[i].list,
                                             &pstMmaAllocator->pstMmaMmuInfo->free_mmu_pa_slice_list);
                    }
                    else
                    {
                        pstMmaAllocator->pstMmaMmuInfo->mmu_pa_slices[i].phy_addr = -1;
                        CAM_OS_INIT_LIST_HEAD(&pstMmaAllocator->pstMmaMmuInfo->mmu_pa_slices[i].list);
                    }
                }

                g_mmuMmaEnable = TRUE;
                realChunkSize = 0x8000000 << u16PageMode;
                MDrv_MMU_Enable(1);
            }
        }
    }

    generic_allocator_init(&pstMmaAllocator->stdAllocator, &g_mmaAllocatorOps);
    pstMmaAllocator->u32MagicNumber = __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__;
    pstMmaAllocator->heap_base_cpu_bus_addr = cpu_bus_addr;
    pstMmaAllocator->length = length;
    pstMmaAllocator->pstFatherMmaAllocator = pstFatherMmaAlloctor;
    if (pstFatherMmaAlloctor && g_pstMmaAllocator == pstFatherMmaAlloctor)
    {
        pstMmaAllocator->mmu_start_addr = mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr);
    }
    CamOsTsemInit(&pstMmaAllocator->semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstMmaAllocator->children_list);

    if (mma_heap_name)
    {
        strncpy(pstMmaAllocator->heap_name, mma_heap_name, sizeof(pstMmaAllocator->heap_name));
        pstMmaAllocator->heap_name[sizeof(pstMmaAllocator->heap_name) - 1] = 0;
    }
    else
    {
        pstMmaAllocator->heap_name[0] = 0;
    }

    ret = mi_sys_init_chunk(&pstMmaAllocator->chunk_mgr, realChunkSize);
    if (ret)
    {
        CamOsMemRelease(pstMmaAllocator);
        DBG_ERR(440, "mi_sys_init_chunk fail\n");
        return NULL;
    }

    if (pstMmaAllocator->bEnableMmu)
    {
        g_miSysPstChunkMgr = &pstMmaAllocator->chunk_mgr;
        g_pstMmaAllocator = pstMmaAllocator;
    }
    pstMmaAllocator->stdAllocator.ops->OnRef(&pstMmaAllocator->stdAllocator);

    if (mma_heap_name && !pstFatherMmaAlloctor)
    {
        ops.OnDumpAllocatorAttr = mi_sys_mma_allocator_proc_dump_attr;
        ops.OnAllocatorExecCmd = mi_sys_mma_allocator_proc_exec_cmd;
        ret = mi_sys_allocator_proc_create((MI_U8 *)mma_heap_name, &ops, (void *)pstMmaAllocator);
        MI_SYS_BUG_ON(457, ret != MI_SUCCESS);
    }
    else
    {
        DBG_INFO(461, "mma_heap_name is NULL,do nothing about proc fs!\n");
    }

    return pstMmaAllocator;
}

MI_S32 mi_sys_mma_allocator_destory(mi_sys_mma_allocator_t *pst_mma_allocator)
{
    int ref_cnt;

    MI_SYS_BUG_ON(472, !pst_mma_allocator);
    MI_SYS_BUG_ON(473, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    CAM_OS_LIST_DEL(&pst_mma_allocator->list);
    CAM_OS_INIT_LIST_HEAD(&pst_mma_allocator->list);

    if (pst_mma_allocator->heap_name[0] && !pst_mma_allocator->pstFatherMmaAllocator)
        mi_sys_allocator_proc_remove_allocator((MI_U8 *)pst_mma_allocator->heap_name);

    CamOsTsemDown(&pst_mma_allocator->semlock);
    mi_sys_deinit_chunk(&pst_mma_allocator->chunk_mgr);
    CamOsTsemUp(&pst_mma_allocator->semlock);
    ref_cnt = CamOsAtomicDecReturn(&pst_mma_allocator->stdAllocator.ref_cnt);

    MI_SYS_BUG_ON(486, ref_cnt != 0);
    if (pst_mma_allocator->bEnableMmu)
    {
        MDrv_MMU_Enable(0);
        g_mmuMmaEnable = FALSE;
        CamOsMemRelease(pst_mma_allocator->pstMmaMmuInfo);
    }
    CamOsTsemDeinit(&pst_mma_allocator->semlock);
    MI_SYS_POISON(494, pst_mma_allocator);
    CamOsMemRelease(pst_mma_allocator);

    return MI_SUCCESS;
}

static inline void mi_sys_mma_allocator_free_allocation(mi_sys_mma_allocator_t *pst_mma_allocator,
                                                        mi_sys_mma_buf_allocation_t *pst_mma_allocation)
{
    int ret;
    MI_U8 u8bufcnt = 0;
    MI_BOOL bDelayUnmap;
    MI_BOOL bChildrenMmaAllocator = FALSE;

    MI_SYS_BUG_ON(508, !pst_mma_allocation);

    bDelayUnmap = CamOsAtomicRead(&g_atomMmuDelayUnMap);

    if (pst_mma_allocator->pstFatherMmaAllocator && pst_mma_allocator->pstFatherMmaAllocator == g_pstMmaAllocator)
    {
        bChildrenMmaAllocator = TRUE;
    }

    do
    {
        mi_sys_buf_mgr_user_unmap((void *)(pst_mma_allocation + u8bufcnt), TRUE);

        if (bChildrenMmaAllocator)
            CamOsTsemDown(&g_pstMmaAllocator->semlock);
        else
            CamOsTsemDown(&pst_mma_allocator->semlock);

        mi_sys_free_chunk(&pst_mma_allocator->chunk_mgr, pst_mma_allocation->offset_in_heap[u8bufcnt]);

        if (pst_mma_allocation->bMmuMap)
        {
            int i;
            long unsigned int mmuEntryBegidx, mmuEntryEndidx;
            long unsigned int offset = pst_mma_allocation->offset_in_heap[u8bufcnt];

            if (bChildrenMmaAllocator)
            {
                offset = mi_sys_Cpu2Miu_BusAddr(pst_mma_allocator->heap_base_cpu_bus_addr) + offset
                         - g_pstMmaAllocator->mmu_start_addr;
            }
            mmuEntryBegidx = offset >> MI_SYS_MMU_PAGE_SHIFT;
            mmuEntryEndidx = (offset + pst_mma_allocation->length + pst_mma_allocation->u32AddSize_before
                              + pst_mma_allocation->u32AddSize_after) >> MI_SYS_MMU_PAGE_SHIFT;
            if (!((offset + pst_mma_allocation->length + pst_mma_allocation->u32AddSize_before
                   + pst_mma_allocation->u32AddSize_after) & (MI_SYS_MMU_PAGE_SIZE - 1)))
            {
                mmuEntryEndidx--;
            }

            for (i = mmuEntryBegidx; i <= mmuEntryEndidx; i++)
            {
                int ret;

                ret = CamOsAtomicDecReturn(&g_pstMmaAllocator->pstMmaMmuInfo->mmu_va_entry_refcnt[i]);
                MI_SYS_BUG_ON(563, ret < 0);
                if (ret == 0)
                {
                    MMU_MMA_PA_Slice_t *pstMMUPASlice = g_pstMmaAllocator->pstMmaMmuInfo->mmu_va2pa_map[i];
                    MI_SYS_BUG_ON(567, pstMMUPASlice == NULL || pstMMUPASlice->current_mmu_index != i);
                    pstMMUPASlice->bMmuDelayUnMmap = bDelayUnmap;
                    if (!bDelayUnmap)
                    {
                        MDrv_MMU_UnMap(i);
                    }

                    CAM_OS_LIST_ADD(&pstMMUPASlice->list, &g_pstMmaAllocator->pstMmaMmuInfo->free_mmu_pa_slice_list);
                    pstMMUPASlice->current_mmu_index = -1;
                    g_pstMmaAllocator->pstMmaMmuInfo->free_list_length++;
                }
            }
        }

        if (bChildrenMmaAllocator)
            CamOsTsemUp(&g_pstMmaAllocator->semlock);
        else
            CamOsTsemUp(&pst_mma_allocator->semlock);

        if (pst_mma_allocation->kern_vmap_ptr[u8bufcnt])
        {
            mi_sys_buf_mgr_vunmap_kern((void *)pst_mma_allocation->kern_vmap_ptr[u8bufcnt]);
        }

        u8bufcnt++;
    } while (u8bufcnt < pst_mma_allocation->bufCnt);

    CamOsTsemDown(&g_miSysMmaHeapPhyHashSemalock);
    CAM_OS_HASH_DEL(&pst_mma_allocation->hentry);
    CamOsTsemUp(&g_miSysMmaHeapPhyHashSemalock);

    MI_SYS_POISON(602, pst_mma_allocation);
    CamOsMemCacheFree(&g_miSysMmaAllocationCachep, pst_mma_allocation);

    pst_mma_allocator->stdAllocator.ops->OnUnref(&pst_mma_allocator->stdAllocator);
}

MI_SYS_BufferAllocation_t *mi_sys_mma_find_allocation_by_pa(long unsigned int phy_addr)
{
    mi_sys_mma_buf_allocation_t *pst_mma_allocation;
    long long unsigned int cpuBusAddr = mi_sys_Miu2Cpu_BusAddr(phy_addr);

    CamOsTsemDown(&g_miSysMmaHeapPhyHashSemalock);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_mma_heap_phy_hash, pst_mma_allocation, hentry, phy_addr)
    {
        if (pst_mma_allocation->stdBufAllocation.bMmuAddr)
        {
            if (phy_addr != pst_mma_allocation->offset_in_heap[0] + pst_mma_allocation->pstMMAAllocator->mmu_start_addr
                                + pst_mma_allocation->u32AddSize_before)
                continue;
        }
        else if (cpuBusAddr != pst_mma_allocation->offset_in_heap[0] + pst_mma_allocation->pstMMAAllocator->heap_base_cpu_bus_addr)
        {
            continue;
        }

        CamOsTsemUp(&g_miSysMmaHeapPhyHashSemalock);

        return &pst_mma_allocation->stdBufAllocation;
    }

    CamOsTsemUp(&g_miSysMmaHeapPhyHashSemalock);
    return NULL;
}

MI_S32 mi_sys_mma_exchange_bufinfo(MI_SYS_BufferAllocation_t *pstBufferAllocation, MI_U64 u64Private)
{
    mi_sys_mma_buf_allocation_t *pstMmaAllocation;
    mi_sys_mma_allocator_t *pstMmaAllocator;
    MI_U8 u8bufcnt = 0;

    MI_SYS_BUG_ON(640, !pstBufferAllocation);
    MI_SYS_BUG_ON(641, CamOsAtomicRead(&pstBufferAllocation->ref_cnt));

    pstMmaAllocation = CAM_OS_CONTAINER_OF(pstBufferAllocation, mi_sys_mma_buf_allocation_t, stdBufAllocation);

    pstMmaAllocator = pstMmaAllocation->pstMMAAllocator;

    CamOsTsemDown(&pstMmaAllocator->semlock);

    do
    {
        pstMmaAllocator->chunk_mgr.u64Private = u64Private;
        mi_sys_exchange_bufinfo_chunk(&pstMmaAllocator->chunk_mgr, E_MI_SYS_EXCHANGE_BUFINFO_FOR_PHY,
                                      (void *)pstMmaAllocation->offset_in_heap[u8bufcnt]);
        u8bufcnt++;
    } while (u8bufcnt < pstMmaAllocation->bufCnt);

    CamOsTsemUp(&pstMmaAllocator->semlock);

    return MI_SUCCESS;
}

static MI_SYS_BufferAllocation_t *_mi_sys_mma_allocator_alloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name,
                                                              MI_SYS_BufConf_t *pstBufConfig,
                                                              MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                                              MI_U64 u64AllocPrivate)
{
    mi_sys_mma_buf_allocation_t *pst_mma_allocation;
    mi_sys_mma_allocator_t *pst_mma_allocator;
    long unsigned int sizeToAlloc, size;
    long long unsigned int phy_addr[4];
    long unsigned int offsetInHeap;
    MI_SYS_FrameSpecial_t stFrameDataInfo;
    MI_U8 u8FrameCnt = 0;
    int ret;
    int i;
    MI_BOOL bMmuMap = TRUE;
    MI_BOOL bChildrenMmuMmaAllocator;

    MI_SYS_BUG_ON(678, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

    MI_SYS_BUG_ON(680, !pstBufConfig);

    MI_SYS_BUG_ON(682, !pstBufExtraConf);

    size = mi_sys_buf_mgr_get_size(pstBufConfig, pstBufExtraConf, &stFrameDataInfo);
    MI_SYS_BUG_ON(685, 0 == size);
    pst_mma_allocator = CAM_OS_CONTAINER_OF(pstAllocator, mi_sys_mma_allocator_t, stdAllocator);

    if (!strncmp("imi_mma_heap", pst_mma_allocator->heap_name, strlen(pst_mma_allocator->heap_name)))
    {
        sizeToAlloc = (size + 0xff) & IMI_ALIGN_MASK;
    }
    else
    {
        sizeToAlloc = PAGE_ALIGN(size);
    }

    if (pst_mma_allocator->pstFatherMmaAllocator && pst_mma_allocator->pstFatherMmaAllocator == g_pstMmaAllocator)
    {
        bChildrenMmuMmaAllocator = TRUE;
        CamOsTsemDown(&g_pstMmaAllocator->semlock);
    }
    else
    {
        bChildrenMmuMmaAllocator = FALSE;
        CamOsTsemDown(&pst_mma_allocator->semlock);
    }

    MI_SYS_BUG_ON(707, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    if (u64AllocPrivate == 1)
    {
        pst_mma_allocator->chunk_mgr.u64Private = 0;
        bMmuMap = FALSE;
    }
    else
    {
        pst_mma_allocator->chunk_mgr.u64Private = u64AllocPrivate;
    }

    pst_mma_allocation = (mi_sys_mma_buf_allocation_t *)CamOsMemCacheAlloc(&g_miSysMmaAllocationCachep);
    if (!pst_mma_allocation)
    {
        if (bChildrenMmuMmaAllocator)
            CamOsTsemUp(&g_pstMmaAllocator->semlock);
        else
            CamOsTsemUp(&pst_mma_allocator->semlock);
        DBG_ERR(726, " fail\n");
        return NULL;
    }
    memset(pst_mma_allocation, 0, sizeof(mi_sys_mma_buf_allocation_t));
    if (pst_mma_allocator->bEnableMmu)
    {
        pst_mma_allocation->u32AddSize_before = CamOsAtomicRead(&g_atomAddSizeBefore);
        pst_mma_allocation->u32AddSize_after = CamOsAtomicRead(&g_atomAddSizeAfter);
    }

    while (1)
    {
        if (!strncmp("imi_mma_heap", pst_mma_allocator->heap_name, strlen(pst_mma_allocator->heap_name)))
        {
            MI_SYS_ModDev_t *pstModDev;

            MI_SYS_BUG_ON(744, MI_SYS_MAGIC_NUM(pst_mma_allocator->chunk_mgr.u64Private) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            pstModDev = (MI_SYS_ModDev_t *)(long unsigned int)(pst_mma_allocator->chunk_mgr.u64Private >> 16);
            if (pstModDev->astModuleDevOps.AllowMoveableSram
                && !pstModDev->astModuleDevOps.AllowMoveableSram(pstModDev, pstModDev->u32DevId))
            {
                ret = mi_sys_alloc_chunk(&pst_mma_allocator->chunk_mgr, sizeToAlloc, &offsetInHeap, buf_name, TRUE);
            }
            else
            {
                ret = mi_sys_alloc_chunk(&pst_mma_allocator->chunk_mgr, sizeToAlloc, &offsetInHeap, buf_name, FALSE);
            }
        }
        else
        {
            if (pst_mma_allocation->u32AddSize_before)
            {
                pst_mma_allocation->u32AddSize_before = PAGE_ALIGN(pst_mma_allocation->u32AddSize_before);
            }
            if (pst_mma_allocation->u32AddSize_after)
            {
                pst_mma_allocation->u32AddSize_after = PAGE_ALIGN(pst_mma_allocation->u32AddSize_after);
            }
            if (strstr(buf_name, "priMma"))
            {
                ret = mi_sys_alloc_chunk(&pst_mma_allocator->chunk_mgr,
                                         sizeToAlloc + pst_mma_allocation->u32AddSize_before + pst_mma_allocation->u32AddSize_after,
                                         &offsetInHeap, buf_name, TRUE);
            }
            else
            {
                ret = mi_sys_alloc_chunk(&pst_mma_allocator->chunk_mgr,
                                         sizeToAlloc + pst_mma_allocation->u32AddSize_before + pst_mma_allocation->u32AddSize_after,
                                         &offsetInHeap, buf_name, FALSE);
            }
        }

        if (ret)
        {
            if (!strncmp("imi_mma_heap", pst_mma_allocator->heap_name, strlen(pst_mma_allocator->heap_name))
                && pst_mma_allocator->chunk_mgr.avail >= sizeToAlloc)
            {
                MI_U64 u64Private = 0;
                MI_SYS_ModDev_t *pstShareSramDev;
                MI_SYS_ModDev_t *pstMoveDev;
                MI_SYS_BufferAllocation_t *tmp;
                mi_sys_mma_buf_allocation_t *pst_mma_allocation_tmp;
                long unsigned int old_offset_in_heap = 0, new_offset_in_heap = 0;
                MI_PHY phyAddrNew, phyAddrOld;
                int retrycount = 11;
                MI_U32 u32BegTick, u32CurTick;

retry_merge:
                u64Private = 0;
                ret = mi_sys_merge_sram_chunk(&pst_mma_allocator->chunk_mgr, &u64Private, &old_offset_in_heap,
                                              &new_offset_in_heap);
                if (u64Private)
                {
                    phyAddrOld = mi_sys_Cpu2Miu_BusAddr(pst_mma_allocator->heap_base_cpu_bus_addr + old_offset_in_heap);
                    tmp = mi_sys_mma_find_allocation_by_pa(phyAddrOld);
                    MI_SYS_BUG_ON(808, !tmp);
                    MI_SYS_BUG_ON(809, CamOsAtomicRead(&tmp->ref_cnt) != 0);
                    pst_mma_allocation_tmp = CAM_OS_CONTAINER_OF(tmp, mi_sys_mma_buf_allocation_t, stdBufAllocation);
                    CamOsTsemDown(&g_miSysMmaHeapPhyHashSemalock);
                    CAM_OS_HASH_DEL(&pst_mma_allocation_tmp->hentry);
                    phyAddrNew = mi_sys_Cpu2Miu_BusAddr(pst_mma_allocator->heap_base_cpu_bus_addr + new_offset_in_heap);
                    pst_mma_allocation_tmp->offset_in_heap[0] = new_offset_in_heap;
                    tmp->stBufInfo.stRawData.phyAddr = phyAddrNew;
                    CAM_OS_HASH_ADD(g_mi_sys_mma_heap_phy_hash, &pst_mma_allocation_tmp->hentry, phyAddrNew);
                    CamOsTsemUp(&g_miSysMmaHeapPhyHashSemalock);

                    MI_SYS_BUG_ON(820, MI_SYS_MAGIC_NUM(u64Private) != __MI_SYS_BUFINFO_MAGIC_NUM__);
                    pstMoveDev = (MI_SYS_ModDev_t *)(long unsigned int)(u64Private >> 16);
                    CamOsTsemDown(&g_miSysGlobalSramInfo);
                    pstShareSramDev = pstMoveDev->stDevSramInfo.pstShareSramDev;
                    if (pstShareSramDev)
                    {
                        if (pstShareSramDev->stDevSramInfo.phySramAddr == pstMoveDev->stDevSramInfo.phySramAddr)
                        {
                            pstShareSramDev->stDevSramInfo.phySramAddr = phyAddrNew;
                            pstShareSramDev->stDevSramInfo.eSramStatus = E_MI_SYS_SRAM_WAIT_BUF_DONE;
                        }
                        else if (pstShareSramDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr
                                 == pstMoveDev->stDevSramInfo.phySramAddr)
                        {
                            pstShareSramDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr = phyAddrNew;
                            pstShareSramDev->stDevSramInfo.stUsePreDevSraminfo.eSramStatus = E_MI_SYS_SRAM_WAIT_BUF_DONE;
                        }
                    }
                    pstMoveDev->stDevSramInfo.phySramAddr = phyAddrNew;
                    pstMoveDev->stDevSramInfo.eSramStatus = E_MI_SYS_SRAM_WAIT_BUF_DONE;
                    CamOsTsemUp(&g_miSysGlobalSramInfo);
                    g_bSramChange = TRUE;

                    DBG_WRN(844, "ModuleId:%d, DevId:%d, Sram phyaddr move from 0x%lx to 0x%lx\n", pstMoveDev->eModuleId,
                            pstMoveDev->u32DevId, old_offset_in_heap, new_offset_in_heap);

                    DBG_WRN(846, "ModuleId:%d, DevId:%d enter wait, jiffies %u\n", pstMoveDev->eModuleId,
                            pstMoveDev->u32DevId, CamOsGetJiffies());
                    u32BegTick = CamOsGetJiffies();
                    if (CAM_OS_OK != CamOsConditionTimedWait(&mi_sys_SramWaitCond, MI_SYS_CheckSramFlagDone(pstMoveDev) == TRUE, 10000))
                    {
                        u32CurTick = CamOsGetJiffies();
                        DBG_ERR(854, "timer wait error module id:%d, dev id:%d, waittime %d", pstMoveDev->eModuleId,
                                pstMoveDev->u32DevId, CamOsJiffiesDiff(u32BegTick, u32CurTick));
                        MI_SYS_BUG_ON(856, 1);
                    }

                    g_bSramChange = FALSE;

                    if (ret == 0)
                    {
                        continue;
                    }

                    if (--retrycount)
                    {
                        goto retry_merge;
                    }

                    MI_SYS_BUG_ON(873, 1);
                }
                else
                {
                    goto failed;
                }
            }
            else
            {
                goto failed;
            }
        }

        if (offsetInHeap >= pst_mma_allocator->chunk_mgr.length)
            goto failed;

        pst_mma_allocation->offset_in_heap[u8FrameCnt] = offsetInHeap;

        if (pst_mma_allocator->bEnableMmu || bChildrenMmuMmaAllocator)
        {
            if (bMmuMap)
            {
                int count = 0, i;
                long unsigned int mmuEntryBegidx, mmuEntryEndidx;

                if (bChildrenMmuMmaAllocator)
                {
                    offsetInHeap = mi_sys_Cpu2Miu_BusAddr(pst_mma_allocator->heap_base_cpu_bus_addr)
                                   + offsetInHeap - g_pstMmaAllocator->mmu_start_addr;
                }

                mmuEntryBegidx = offsetInHeap >> MI_SYS_MMU_PAGE_SHIFT;
                mmuEntryEndidx = (offsetInHeap + sizeToAlloc + pst_mma_allocation->u32AddSize_before
                                  + pst_mma_allocation->u32AddSize_after) >> MI_SYS_MMU_PAGE_SHIFT;

                if (!((offsetInHeap + sizeToAlloc + pst_mma_allocation->u32AddSize_before
                       + pst_mma_allocation->u32AddSize_after) & (MI_SYS_MMU_PAGE_SIZE - 1)))
                {
                    mmuEntryEndidx--;
                }

                for (i = mmuEntryBegidx; i <= mmuEntryEndidx; i++)
                {
                    if (!CamOsAtomicRead(&g_pstMmaAllocator->pstMmaMmuInfo->mmu_va_entry_refcnt[i]))
                    {
                        count++;
                    }
                }

                if (g_pstMmaAllocator->pstMmaMmuInfo->free_list_length < count)
                {
                    CamOsPrintf(KERN_WARNING "free cnt = %d need cnt = %d free size = %lx\n",
                                g_pstMmaAllocator->pstMmaMmuInfo->free_list_length, count,
                                pst_mma_allocator->length + pst_mma_allocator->chunk_mgr.avail - pst_mma_allocator->chunk_mgr.length);
                    mi_sys_free_chunk(&pst_mma_allocator->chunk_mgr, pst_mma_allocation->offset_in_heap[u8FrameCnt]);
                    goto failed;
                }

                for (i = mmuEntryBegidx; i <= mmuEntryEndidx; i++)
                {
                    if (!CamOsAtomicRead(&g_pstMmaAllocator->pstMmaMmuInfo->mmu_va_entry_refcnt[i]))
                    {
                        MMU_MMA_PA_Slice_t *pstMMUPASlice;
                        short unsigned int u16entry;

                        MI_SYS_BUG_ON(929, CAM_OS_LIST_EMPTY(&g_pstMmaAllocator->pstMmaMmuInfo->free_mmu_pa_slice_list));

                        pstMMUPASlice = CAM_OS_LIST_FIRST_ENTRY(&g_pstMmaAllocator->pstMmaMmuInfo->free_mmu_pa_slice_list,
                                                                MMU_MMA_PA_Slice_t, list);

                        CAM_OS_LIST_DEL(&pstMMUPASlice->list);
                        g_pstMmaAllocator->pstMmaMmuInfo->free_list_length--;
                        MI_SYS_BUG_ON(935, pstMMUPASlice < &g_pstMmaAllocator->pstMmaMmuInfo->mmu_pa_slices[0] || pstMMUPASlice >= &g_pstMmaAllocator->pstMmaMmuInfo->mmu_pa_slices[MMU_ENTRY_MAX_NUM] || pstMMUPASlice->current_mmu_index >= 0);

                        pstMMUPASlice->current_mmu_index = i;
                        u16entry = (pstMMUPASlice->phy_addr >> MI_SYS_MMU_PAGE_SHIFT) & (MMU_ENTRY_MAX_NUM - 1);
                        if (pstMMUPASlice->bMmuDelayUnMmap)
                        {
                            MDrv_MMU_UnMap(i);
                        }
                        MDrv_MMU_Map(i, u16entry);

                        g_pstMmaAllocator->pstMmaMmuInfo->mmu_va2pa_map[i] = pstMMUPASlice;
                    }
                }

                for (i = mmuEntryBegidx; i <= mmuEntryEndidx; i++)
                {
                    CamOsAtomicIncReturn(&g_pstMmaAllocator->pstMmaMmuInfo->mmu_va_entry_refcnt[i]);
                }
            }

            pst_mma_allocation->stdBufAllocation.bMmuAddr = TRUE;
            pst_mma_allocation->bMmuMap = bMmuMap;
            phy_addr[u8FrameCnt] = g_pstMmaAllocator->mmu_start_addr + offsetInHeap
                                   + pst_mma_allocation->u32AddSize_before;
        }
        else
        {
            phy_addr[u8FrameCnt] = mi_sys_Cpu2Miu_BusAddr(pst_mma_allocator->heap_base_cpu_bus_addr + offsetInHeap);
            pst_mma_allocation->stdBufAllocation.bMmuAddr = bChildrenMmuMmaAllocator;
        }

        u8FrameCnt++;

        if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE && u8FrameCnt < pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum)
            continue;
        break;
    }

    pst_mma_allocation->length = sizeToAlloc;
    pst_mma_allocation->pstMMAAllocator = pst_mma_allocator;
    pst_mma_allocation->bufCnt = u8FrameCnt;
    generic_allocation_init(&pst_mma_allocation->stdBufAllocation, &mma_allocation_ops);

    mi_sys_buf_mgr_fill_bufinfo(&pst_mma_allocation->stdBufAllocation.stBufInfo, pstBufConfig, &stFrameDataInfo, phy_addr, u8FrameCnt);

    if (bChildrenMmuMmaAllocator)
        CamOsTsemUp(&g_pstMmaAllocator->semlock);
    else
        CamOsTsemUp(&pst_mma_allocator->semlock);

    CamOsTsemDown(&g_miSysMmaHeapPhyHashSemalock);
    CAM_OS_HASH_ADD(g_mi_sys_mma_heap_phy_hash, &pst_mma_allocation->hentry, (long unsigned int)phy_addr[0]);
    CamOsTsemUp(&g_miSysMmaHeapPhyHashSemalock);

    if (pstBufExtraConf->bClearPadding
        && pst_mma_allocation->stdBufAllocation.stBufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        _mi_clear_framebuf_pading_area(&pst_mma_allocation->stdBufAllocation.stBufInfo.stFrameData,
                                       &pstBufConfig->stFrameCfg, pstBufExtraConf);
    }

    DBG_INFO(1010, "%s %d  ,  phy_addr=0x%llx\n", __FUNCTION__, 1010, phy_addr[0]);

    pstAllocator->ops->OnRef(pstAllocator);
    return &pst_mma_allocation->stdBufAllocation;

failed:
    for (i = 0; i < u8FrameCnt; i++)
    {
        mi_sys_free_chunk(&pst_mma_allocator->chunk_mgr, pst_mma_allocation->offset_in_heap[i]);
    }
    CamOsMemCacheFree(&g_miSysMmaAllocationCachep, pst_mma_allocation);
    if (bChildrenMmuMmaAllocator)
        CamOsTsemUp(&g_pstMmaAllocator->semlock);
    else
        CamOsTsemUp(&pst_mma_allocator->semlock);

    return NULL;
}

MI_SYS_BufferAllocation_t *mi_sys_mma_allocator_alloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name,
                                                      MI_SYS_BufConf_t *pstBufConfig,
                                                      MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_BUG_ON(678, !pstAllocator);
    return _mi_sys_mma_allocator_alloc(pstAllocator, buf_name, pstBufConfig, pstBufExtraConf, pstAllocator->u64Private);
}

inline int mi_sys_mma_allocator_suit_bufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig)
{
    mi_sys_mma_allocator_t *pst_mma_allocator;

    MI_SYS_BUG_ON(1033, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

    MI_SYS_BUG_ON(1035, !pstBufConfig);

    pst_mma_allocator = CAM_OS_CONTAINER_OF(pstAllocator, mi_sys_mma_allocator_t, stdAllocator);

    MI_SYS_BUG_ON(1039, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META)
        return (int)0x80000000;

    return 100;
}

MI_S32 mi_sys_mma_allocator_on_release(mi_sys_Allocator_t *pstAllocator)
{
    mi_sys_mma_allocator_t *pst_mma_allocator;
    mi_sys_mma_allocator_t *tmp_pst_mma_allocator, *tmpPstMmaAllocatorChildren;
    int find_allocator_in_heap_list = 0;
    struct CamOsListHead_t *pos, *q, *tmp_pos, *tmp_q;

    MI_SYS_BUG_ON(1054, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

    pst_mma_allocator = CAM_OS_CONTAINER_OF(pstAllocator, mi_sys_mma_allocator_t, stdAllocator);

    MI_SYS_BUG_ON(1058, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(1059, CamOsAtomicRead(&pst_mma_allocator->stdAllocator.ref_cnt));
    MI_SYS_BUG_ON(1060, CAM_OS_LIST_EMPTY(&pst_mma_allocator->list));

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        tmp_pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        if (tmp_pst_mma_allocator == pst_mma_allocator)
        {
            CAM_OS_LIST_DEL(&tmp_pst_mma_allocator->list);
            CAM_OS_INIT_LIST_HEAD(&tmp_pst_mma_allocator->list);
            find_allocator_in_heap_list = 1;
        }

        CAM_OS_LIST_FOR_EACH_SAFE(tmp_pos, tmp_q, &tmp_pst_mma_allocator->children_list)
        {
            tmpPstMmaAllocatorChildren = CAM_OS_LIST_ENTRY(tmp_pos, mi_sys_mma_allocator_t, list);
            if (tmpPstMmaAllocatorChildren == pst_mma_allocator)
            {
                CAM_OS_LIST_DEL(&pst_mma_allocator->list);
                CAM_OS_INIT_LIST_HEAD(&pst_mma_allocator->list);
                find_allocator_in_heap_list = 1;
                break;
            }
        }

        if (find_allocator_in_heap_list)
            break;
    }

    MI_SYS_BUG_ON(1089, !find_allocator_in_heap_list);
    CamOsTsemUp(&g_mmaListSemlock);

    CamOsTsemDown(&pst_mma_allocator->semlock);

    if (pst_mma_allocator->heap_name[0] && !pst_mma_allocator->pstFatherMmaAllocator)
    {
        mi_sys_allocator_proc_remove_allocator((MI_U8 *)pst_mma_allocator->heap_name);
    }

    if (pst_mma_allocator->pstFatherMmaAllocator)
    {
        MI_SYS_IMPL_MmaFree(mi_sys_Cpu2Miu_BusAddr(pst_mma_allocator->heap_base_cpu_bus_addr));
    }
    mi_sys_deinit_chunk(&pst_mma_allocator->chunk_mgr);

    CamOsTsemUp(&pst_mma_allocator->semlock);
    CamOsTsemDeinit(&pst_mma_allocator->semlock);
    MI_SYS_POISON(1108, pst_mma_allocator);
    CamOsMemRelease(pst_mma_allocator);

    return MI_SUCCESS;
}

void mi_sys_mma_allocation_on_release(MI_SYS_BufferAllocation_t *pst_allocation)
{
    mi_sys_mma_buf_allocation_t *pstMmaAllocation;
    mi_sys_mma_allocator_t *pst_mma_allocator;

    MI_SYS_BUG_ON(1117, !pst_allocation);
    MI_SYS_BUG_ON(1118, CamOsAtomicRead(&pst_allocation->ref_cnt));

    pstMmaAllocation = CAM_OS_CONTAINER_OF(pst_allocation, mi_sys_mma_buf_allocation_t, stdBufAllocation);

    pst_mma_allocator = pstMmaAllocation->pstMMAAllocator;

    MI_SYS_BUG_ON(1124, !pst_mma_allocator || pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    mi_sys_mma_allocator_free_allocation(pst_mma_allocator, pstMmaAllocation);
}

static inline void *mi_sys_mma_allocator_map_usr(mi_sys_mma_allocator_t *pst_mma_allocator,
                                                 mi_sys_mma_buf_allocation_t *pst_mma_allocation)
{
    int ret;
    long long unsigned int cpuBusAddr;
    long unsigned int length;
    void *userMapPtr = NULL;
    MI_U8 u8FrameCnt = 0;
    int i;

    MI_SYS_BUG_ON(1140, !pst_mma_allocation);

    do
    {
        if (pst_mma_allocator->mmu_start_addr)
        {
            cpuBusAddr = mi_sys_Miu2Cpu_BusAddr(pst_mma_allocator->mmu_start_addr)
                         + pst_mma_allocation->offset_in_heap[u8FrameCnt];
        }
        else
        {
            cpuBusAddr = pst_mma_allocator->heap_base_cpu_bus_addr + pst_mma_allocation->offset_in_heap[u8FrameCnt];
        }

        if (!strcmp(mi_sys_GetPlatformName(), "M6") && mi_sys_Cpu2Miu_BusAddr(cpuBusAddr) >= 0x60000000)
        {
            cpuBusAddr = mi_sys_Cpu2Miu_BusAddr(cpuBusAddr) + 0x100000000ULL;
        }

        length = pst_mma_allocation->length;

        MI_SYS_BUG_ON(1162, cpuBusAddr & ~PAGE_MASK || length & ~PAGE_MASK);

        ret = mi_sys_buf_mgr_user_map(cpuBusAddr, length, &userMapPtr, (void *)(pst_mma_allocation + u8FrameCnt), 0);
        if (ret)
        {
            DBG_WRN(1167, "fail,error\n");
            for (i = 0; i < u8FrameCnt; i++)
            {
                mi_sys_buf_mgr_user_unmap((void *)(pst_mma_allocation + i), FALSE);
                pst_mma_allocation->user_map_ptr[i] = 0;
            }
            return NULL;
        }
        pst_mma_allocation->user_map_ptr[u8FrameCnt] = (long unsigned int)userMapPtr;
        u8FrameCnt++;
    } while (u8FrameCnt < pst_mma_allocation->bufCnt);

    if (u8FrameCnt == 1 && pst_mma_allocation->stdBufAllocation.stBufInfo.eBufType != E_MI_SYS_BUFDATA_MULTIPLANE)
        return userMapPtr;

    return (void *)pst_mma_allocation->user_map_ptr;
}

static inline void mi_sys_mma_allocator_unmap_usr(mi_sys_mma_allocator_t *pst_mma_allocator,
                                                  mi_sys_mma_buf_allocation_t *pst_mma_allocation)
{
    int i;

    MI_SYS_BUG_ON(1190, !pst_mma_allocation);

    for (i = 0; i < pst_mma_allocation->bufCnt; i++)
    {
        mi_sys_buf_mgr_user_unmap((void *)(pst_mma_allocation + i), FALSE);
    }
}

void *mi_sys_mma_allocation_map_user(MI_SYS_BufferAllocation_t *pstAllocation)
{
    mi_sys_mma_buf_allocation_t *pst_mma_allocation;

    MI_SYS_BUG_ON(1201, !pstAllocation);
    pst_mma_allocation = CAM_OS_CONTAINER_OF(pstAllocation, mi_sys_mma_buf_allocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(1203, !pst_mma_allocation->pstMMAAllocator || pst_mma_allocation->pstMMAAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    return mi_sys_mma_allocator_map_usr(pst_mma_allocation->pstMMAAllocator, pst_mma_allocation);
}

void mi_sys_mma_allocation_unmap_user(MI_SYS_BufferAllocation_t *pstAllocation)
{
    mi_sys_mma_buf_allocation_t *pst_mma_allocation;

    MI_SYS_BUG_ON(1210, !pstAllocation);
    pst_mma_allocation = CAM_OS_CONTAINER_OF(pstAllocation, mi_sys_mma_buf_allocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(1212, !pst_mma_allocation->pstMMAAllocator || pst_mma_allocation->pstMMAAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    mi_sys_mma_allocator_unmap_usr(pst_mma_allocation->pstMMAAllocator, pst_mma_allocation);
}

MI_SYS_BufferAllocation_t *mi_sys_alloc_from_mma_allocators(const char *mma_heap_name, const char *buf_name,
                                                            MI_SYS_BufConf_t *pstBufConfig,
                                                            MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                                            MI_U64 u64Private)
{
    MI_SYS_BufferAllocation_t *pstMmaAllocation = NULL;
    mi_sys_mma_allocator_t *pst_mma_allocator;
    struct CamOsListHead_t *pos, *q, *pos_ch, *q_ch;
    MI_BOOL checkExist = FALSE;

    MI_SYS_BUG_ON(1230, !pstBufConfig);
    MI_SYS_BUG_ON(1231, !pstBufExtraConf);

    if (mma_heap_name && mma_heap_name[0])
    {
        CamOsTsemDown(&g_mmaListSemlock);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
        {
            pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
            if (!strncmp(pst_mma_allocator->heap_name, mma_heap_name,
                         max(strlen(mma_heap_name), strlen(pst_mma_allocator->heap_name))))
            {
                checkExist = TRUE;
                break;
            }
        }
        CamOsTsemUp(&g_mmaListSemlock);
        if (!checkExist)
        {
            DBG_ERR(1250, "Invalid mma_heap_name %s ,  please input real mma heap name or NULL !!!!\n", mma_heap_name);
            DBG_ERR(1251, "You can get real mma heap name from cat /proc/cmdline .\n");
            return NULL;
        }

        pstMmaAllocation = _mi_sys_mma_allocator_alloc(&pst_mma_allocator->stdAllocator, buf_name, pstBufConfig, pstBufExtraConf,
                                                       u64Private);

        return pstMmaAllocation;
    }

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);

        if ((!mma_heap_name || !mma_heap_name[0])
            && strncmp("MMU_MMA", pst_mma_allocator->heap_name, strlen("MMU_MMA"))
            && strncmp("mma_heap_codec", pst_mma_allocator->heap_name, strlen("mma_heap_codec"))
            && strncmp("mma_heap_ipu", pst_mma_allocator->heap_name, strlen("mma_heap_ipu"))
            && strncmp("imi_mma_heap", pst_mma_allocator->heap_name, strlen("imi_mma_heap")))
        {
            pstMmaAllocation = _mi_sys_mma_allocator_alloc(&pst_mma_allocator->stdAllocator, buf_name, pstBufConfig,
                                                           pstBufExtraConf, u64Private);
            if (pstMmaAllocation)
            {
                CamOsTsemUp(&g_mmaListSemlock);
                return pstMmaAllocation;
            }
        }
    }

    {
        MI_U32 size_to_alloc;
        MI_SYS_FrameSpecial_t stFrameDataInfo;
        mi_sys_chunk_mgr_t *pstChunkMgr;

        size_to_alloc = mi_sys_buf_mgr_get_size(pstBufConfig, pstBufExtraConf, &stFrameDataInfo);
        size_to_alloc = PAGE_ALIGN(size_to_alloc);

        CamOsPrintf(KERN_WARNING "Alloc buf:%s in mma fail! size:0x%x\n", buf_name, size_to_alloc);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
        {
            pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
            CamOsTsemDown(&pst_mma_allocator->semlock);
            DBG_KMSG(1314, "Heap_name:%s, Avail:0x%x\n", pst_mma_allocator->heap_name, pst_mma_allocator->chunk_mgr.avail);

            DBG_KMSG(1316, "%30s%30s%30s%30s%30s\n", "mma heap name", "heap_base_cpu_bus_addr", "length", "chunk_mgr_avail", "mma_avail");

            DBG_KMSG(1318, "%30s%30llx%30lx%30lx%30lx\n", pst_mma_allocator->heap_name,
                     pst_mma_allocator->heap_base_cpu_bus_addr, pst_mma_allocator->length,
                     pst_mma_allocator->chunk_mgr.avail,
                     pst_mma_allocator->length + pst_mma_allocator->chunk_mgr.avail - pst_mma_allocator->chunk_mgr.length);

            dump_chunk_mgr_printk(&pst_mma_allocator->chunk_mgr);

            CAM_OS_LIST_FOR_EACH_SAFE(pos_ch, q_ch, &pst_mma_allocator->chunk_mgr.children_list)
            {
                pstChunkMgr = CAM_OS_LIST_ENTRY(pos_ch, mi_sys_chunk_mgr_t, children_list);
                MI_SYS_CHECK_MAGIC(1329, pstChunkMgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);
                MI_SYS_BUG_ON(1330, pstChunkMgr->length <= 0);

                dump_chunk_mgr_printk(pstChunkMgr);
            }

            CamOsTsemUp(&pst_mma_allocator->semlock);
        }
    }
    CamOsTsemUp(&g_mmaListSemlock);

    return NULL;
}

static inline void *mi_sys_mma_allocator_vmap_kern(mi_sys_mma_allocator_t *pst_mma_allocator,
                                                   mi_sys_mma_buf_allocation_t *pst_mma_allocation)
{
    int ret;
    long long unsigned int startAddr;
    long unsigned int length;
    void *kern_vmap_ptr;
    MI_U8 u8FrameCnt = 0;
    int i;

    MI_SYS_BUG_ON(1354, !pst_mma_allocation);
    if (pst_mma_allocation->kern_vmap_ptr[0])
    {
        if (pst_mma_allocation->bufCnt <= 1)
            return (void *)pst_mma_allocation->kern_vmap_ptr[0];
        return (void *)pst_mma_allocation->kern_vmap_ptr;
    }

    do
    {
        if (pst_mma_allocator->mmu_start_addr)
        {
            startAddr = mi_sys_Miu2Cpu_BusAddr(pst_mma_allocator->mmu_start_addr)
                        + pst_mma_allocation->offset_in_heap[u8FrameCnt];
        }
        else
        {
            startAddr = pst_mma_allocator->heap_base_cpu_bus_addr + pst_mma_allocation->offset_in_heap[u8FrameCnt];
        }

        if (!strcmp(mi_sys_GetPlatformName(), "M6") && mi_sys_Cpu2Miu_BusAddr(startAddr) >= 0x60000000)
        {
            startAddr = mi_sys_Cpu2Miu_BusAddr(startAddr) + 0x100000000ULL;
        }

        length = pst_mma_allocation->length;

        MI_SYS_BUG_ON(1390, startAddr & ~PAGE_MASK || length & ~PAGE_MASK);

        ret = mi_sys_buf_mgr_vmap_kern(startAddr, length, &kern_vmap_ptr, 0);
        if (ret)
        {
            DBG_ERR(1395, " fail\n");
            return NULL;
        }
        pst_mma_allocation->kern_vmap_ptr[u8FrameCnt] = (long unsigned int)kern_vmap_ptr;

        MI_SYS_BUG_ON(1400, !kern_vmap_ptr);
        u8FrameCnt++;
    } while (u8FrameCnt < pst_mma_allocation->bufCnt);

    if (u8FrameCnt == 1)
    {
        return (void *)pst_mma_allocation->kern_vmap_ptr[0];
    }

    return (void *)pst_mma_allocation->kern_vmap_ptr;
}

void *mi_sys_mma_allocation_vmap_kern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    mi_sys_mma_buf_allocation_t *pst_mma_allocation;

    MI_SYS_BUG_ON(1413, !pstAllocation);
    pst_mma_allocation = CAM_OS_CONTAINER_OF(pstAllocation, mi_sys_mma_buf_allocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(1415, !pst_mma_allocation->pstMMAAllocator || pst_mma_allocation->pstMMAAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    return mi_sys_mma_allocator_vmap_kern(pst_mma_allocation->pstMMAAllocator, pst_mma_allocation);
}

inline void mi_sys_mma_allocation_vunmap_kern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_BUG_ON(1422, !pstAllocation);
    MI_SYS_BUG_ON(1423, pstAllocation->ops.vunmap_kern != mma_allocation_ops.vunmap_kern);
}

static inline void *mi_sys_mma_allocator_vmap_kern_offset_length(mi_sys_mma_allocator_t *pst_mma_allocator, MI_U32 offset,
                                                                 MI_U32 length)
{
    int ret;
    long long unsigned int startAddr;
    void *kern_vmap_ptr;

    MI_SYS_BUG_ON(1435, !pst_mma_allocator);

    startAddr = pst_mma_allocator->heap_base_cpu_bus_addr + offset;
    if (!strcmp(mi_sys_GetPlatformName(), "M6") && mi_sys_Cpu2Miu_BusAddr(startAddr) >= 0x60000000)
    {
        startAddr = mi_sys_Cpu2Miu_BusAddr(startAddr) + 0x100000000ULL;
    }

    MI_SYS_BUG_ON(1450, startAddr & ~PAGE_MASK || length & ~PAGE_MASK);

    ret = mi_sys_buf_mgr_vmap_kern(startAddr, length, &kern_vmap_ptr, 0);
    if (ret)
    {
        DBG_ERR(1455, " fail\n");
        return NULL;
    }
    MI_SYS_BUG_ON(1458, !kern_vmap_ptr);

    return kern_vmap_ptr;
}

static inline int mi_sys_mma_allocator_vunmap_kern_offset_length(void *kern_vmap_ptr)
{
    return mi_sys_buf_mgr_vunmap_kern(kern_vmap_ptr);
}

static MI_S32 _mi_sys_mma_allocator_proc_dump_info(MI_SYS_DEBUG_HANDLE_t handle, mi_sys_mma_allocator_t *pst_mma_allocator)
{
    struct CamOsListHead_t *pos;
    mi_sys_chunk_mgr_t *pstChunkMgr;

    MI_SYS_BUG_ON(1475, !pst_mma_allocator);

    handle.OnPrintOut(handle, "%20s%20llx%20lx%20lx%20d%20lx%20lx%20lx%20lx\n", pst_mma_allocator->heap_name,
                      pst_mma_allocator->heap_base_cpu_bus_addr, pst_mma_allocator->length,
                      pst_mma_allocator->chunk_mgr.avail + pst_mma_allocator->length - pst_mma_allocator->chunk_mgr.length,
                      pst_mma_allocator->mmu_start_addr ? 1 : 0, CamOsAtomicRead(&g_atomAddSizeBefore),
                      CamOsAtomicRead(&g_atomAddSizeAfter), CamOsAtomicRead(&g_atomMmuDelayUnMap),
                      pst_mma_allocator->bEnableMmu ? pst_mma_allocator->pstMmaMmuInfo->free_list_length : 0);

    CamOsTsemDown(&pst_mma_allocator->semlock);
    dump_chunk_mgr(handle, &pst_mma_allocator->chunk_mgr);
    CAM_OS_LIST_FOR_EACH(pos, &pst_mma_allocator->chunk_mgr.children_list)
    {
        pstChunkMgr = CAM_OS_LIST_ENTRY(pos, mi_sys_chunk_mgr_t, children_list);
        MI_SYS_CHECK_MAGIC(1493, pstChunkMgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);
        MI_SYS_BUG_ON(1494, pstChunkMgr->length <= 0);
        dump_chunk_mgr(handle, pstChunkMgr);
    }

    CamOsTsemUp(&pst_mma_allocator->semlock);

    return MI_SUCCESS;
}

MI_S32 mi_sys_mma_allocator_proc_dump_attr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    mi_sys_mma_allocator_t *targetPstMmaAllocator = (mi_sys_mma_allocator_t *)private;
    mi_sys_mma_allocator_t *pst_mma_allocator, *tmpPstMmaAllocator;
    struct CamOsListHead_t *pos, *pos_ch;

    CamOsTsemDown(&g_mmaListSemlock);
    handle.OnPrintOut(handle, "%20s%20s%20s%20s%20s%20s%20s%20s%20s\n", "mma heap name", "heap_base_cpu_bus_addr", "length",
                      "chunk_mgr_avail", "mmuEnable", "addsize_before", "addsize_after", "bMmuDelayUnmap", "free_entry_num");

    CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        MI_SYS_BUG_ON(1516, !pst_mma_allocator);
        if (pst_mma_allocator == targetPstMmaAllocator || !targetPstMmaAllocator)
        {
            _mi_sys_mma_allocator_proc_dump_info(handle, pst_mma_allocator);

            CAM_OS_LIST_FOR_EACH(pos_ch, &pst_mma_allocator->children_list)
            {
                tmpPstMmaAllocator = CAM_OS_LIST_ENTRY(pos_ch, mi_sys_mma_allocator_t, list);

                _mi_sys_mma_allocator_proc_dump_info(handle, tmpPstMmaAllocator);
            }

            if (targetPstMmaAllocator)
                break;
        }
    }

    CamOsTsemUp(&g_mmaListSemlock);

    return MI_SUCCESS;
}

MI_S32 mi_sys_mma_allocator_proc_exec_cmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info,
                                          void *private)
{
    mi_sys_mma_allocator_t *pst_mma_allocator = (mi_sys_mma_allocator_t *)private;
    mm_segment_t old_fs;
    mi_sys_chunk_t *chunk;
    struct file *fp;
    long long unsigned int chunk_cpu_bus_addr;
    MI_PHY chunk_miu_bus_addr;
    void *pVirAddr;
    MI_U32 target_offset = cmd_info->offset;
    MI_U32 target_length = cmd_info->length;
    MI_S32 ret;

    if (target_offset >= pst_mma_allocator->length || target_offset + target_length > pst_mma_allocator->length)
    {
        DBG_ERR(1555, "invalid offset or length,offset=%u,length=%u   max_offset=%u\n", cmd_info->offset,
                cmd_info->length, pst_mma_allocator->length);
        return MI_ERR_SYS_FAILED;
    }

    if ((pst_mma_allocator->heap_base_cpu_bus_addr + target_offset) & ~PAGE_MASK
        || target_length & ~PAGE_MASK)
    {
        DBG_ERR(1563, "fail,error!Not allowed vmap kern,both start addr 0x%llx and length  %x should  be  0x%xBytes aligned!!!\n",
                pst_mma_allocator->heap_base_cpu_bus_addr + cmd_info->offset, cmd_info->length, PAGE_SIZE);
        return MI_ERR_SYS_FAILED;
    }

    if (cmd_info->dir_name[cmd_info->dir_size - 1] == '/')
        sprintf((char *)cmd_info->dir_name + cmd_info->dir_size, "mma__%s__%u__%u.bin", pst_mma_allocator->heap_name,
                target_offset, target_length);
    else
        sprintf((char *)cmd_info->dir_name + cmd_info->dir_size, "/mma__%s__%u__%u.bin", pst_mma_allocator->heap_name,
                target_offset, target_length);

    CamOsPrintf("%s %d  dir_and_file_name  is %s\n", __FUNCTION__, 1577, cmd_info->dir_name);

    old_fs = get_fs();
    set_fs(KERNEL_DS);
    fp = filp_open((char *)cmd_info->dir_name, O_WRONLY | O_CREAT | O_TRUNC, 0777);
    if (IS_ERR(fp))
    {
        DBG_ERR(1584, "filp_open fail   PTR_ERR_fp = %d\n", PTR_ERR(fp));
        set_fs(old_fs);
        return MI_ERR_SYS_FAILED;
    }

    CamOsTsemDown(&pst_mma_allocator->semlock);
    CamOsTsemDown(&pst_mma_allocator->chunk_mgr.semlock);

    pVirAddr = mi_sys_mma_allocator_vmap_kern_offset_length(pst_mma_allocator, cmd_info->offset, cmd_info->length);
    if (!pVirAddr)
    {
        DBG_ERR(1595, "mi_sys_mma_allocator_vmap_kern_offset_length fail\n");
        CamOsTsemUp(&pst_mma_allocator->chunk_mgr.semlock);
        CamOsTsemUp(&pst_mma_allocator->semlock);
        filp_close(fp, NULL);
        set_fs(old_fs);
        return MI_ERR_SYS_FAILED;
    }

    chunk = pst_mma_allocator->chunk_mgr.chunks;

    while (chunk)
    {
        chunk_cpu_bus_addr = pst_mma_allocator->heap_base_cpu_bus_addr + chunk->offset;
        chunk_miu_bus_addr = mi_sys_Cpu2Miu_BusAddr(chunk_cpu_bus_addr);

        if (chunk->offset <= target_offset && chunk->offset + chunk->length >= target_offset)
        {
            if (chunk->offset + chunk->length >= target_offset + target_length)
            {
                ret = vfs_write(fp, (char *)pVirAddr + (target_offset - cmd_info->offset), target_length, &fp->f_pos);
                mi_sys_mma_allocator_vunmap_kern_offset_length(pVirAddr);
                CamOsTsemUp(&pst_mma_allocator->chunk_mgr.semlock);
                CamOsTsemUp(&pst_mma_allocator->semlock);
                set_fs(old_fs);
                if (ret != target_length)
                {
                    DBG_ERR(1624, "vfs_write fail\n");
                    filp_close(fp, NULL);
                    return MI_ERR_SYS_FAILED;
                }

                BUG_ON(fp->f_pos != cmd_info->length);
                filp_close(fp, NULL);
                return MI_SUCCESS;
            }
            else
            {
                ret = vfs_write(fp, (char *)pVirAddr + (target_offset - cmd_info->offset),
                                chunk->offset + chunk->length - target_offset, &fp->f_pos);
                if (ret != chunk->offset + chunk->length - target_offset)
                {
                    DBG_ERR(1643, "vfs_write fail\n");
                    mi_sys_mma_allocator_vunmap_kern_offset_length(pVirAddr);
                    CamOsTsemUp(&pst_mma_allocator->chunk_mgr.semlock);
                    CamOsTsemUp(&pst_mma_allocator->semlock);
                    filp_close(fp, NULL);
                    set_fs(old_fs);
                    return MI_ERR_SYS_FAILED;
                }

                target_length = target_offset + target_length - (chunk->offset + chunk->length);
                target_offset = chunk->offset + chunk->length;
            }
        }

        chunk = chunk->next;
    }

    mi_sys_mma_allocator_vunmap_kern_offset_length(pVirAddr);
    CamOsTsemUp(&pst_mma_allocator->chunk_mgr.semlock);
    CamOsTsemUp(&pst_mma_allocator->semlock);
    filp_close(fp, NULL);
    set_fs(old_fs);
    DBG_ERR(1664, "error,fail,should not return from here\n");

    return MI_ERR_SYS_FAILED;
}

int mma_heap_info_show(void)
{
    int len = 0;
    mi_sys_mma_allocator_t *pmma_allocator;
    struct CamOsListHead_t *pos;

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
    {
        pmma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        MI_SYS_BUG_ON(1683, !pmma_allocator);

        CamOsPrintf("heap_name:%s\naddr:0x%llx \nlength:0x%lx \navail:0x%lx \n", pmma_allocator->heap_name,
                    pmma_allocator->heap_base_cpu_bus_addr, pmma_allocator->length,
                    pmma_allocator->length + pmma_allocator->chunk_mgr.avail - pmma_allocator->chunk_mgr.length);
    }
    CamOsTsemUp(&g_mmaListSemlock);

    return len;
}

MI_S32 mi_sys_mma_allocator_proc_dump_attr_for_dev(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *private)
{
    handle.OnPrintOut(handle,
                      "\n-----------------------------------mma allocator info for Devid:%d-----------------------------------\n",
                      u32DevId);

    return mi_sys_mma_allocator_proc_dump_attr(handle, private);
}

MI_S32 MI_SYS_IMPL_DebugMmu(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32AddSize = 0;
    MI_U32 u32DelayUnmap = 0;
    MI_U32 u32debuglog = 0;

    if (argc > 2)
    {
        if (!strcmp((char *)argv[1], "addsize_before"))
        {
            u32AddSize = CamOsStrtoul((char *)argv[2], NULL, 0);
            CamOsAtomicSet(&g_atomAddSizeBefore, u32AddSize);
        }
        if (!strcmp((char *)argv[1], "addsize_after"))
        {
            u32AddSize = CamOsStrtoul((char *)argv[2], NULL, 0);
            CamOsAtomicSet(&g_atomAddSizeAfter, u32AddSize);
        }
        if (!strcmp((char *)argv[1], "delay_unmap"))
        {
            u32DelayUnmap = CamOsStrtoul((char *)argv[2], NULL, 0);
            CamOsAtomicSet(&g_atomMmuDelayUnMap, u32DelayUnmap);
        }
        if (!strcmp((char *)argv[1], "debug_log"))
        {
            u32debuglog = CamOsStrtoul((char *)argv[2], NULL, 0);
            CamOsAtomicSet(&g_atomMmuPrintLog, u32debuglog);
        }
        return MI_SUCCESS;
    }
    else
    {
        handle.OnPrintOut(handle,
                          "input parameters are wrong!\nEx :echo debug_mmu [addsize_before] or [addsize_after] [size] > /proc/mi_modules/mi_sys/mi_sys0 \n");
    }

    return MI_ERR_SYS_ILLEGAL_PARAM;
}
