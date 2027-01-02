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
#define __MI_SYS_CHUNK_MGR_MAGIC_NUM__ 0x37382631
#ifndef __MI_SYS_MAGIC_NUM__
#define __MI_SYS_MAGIC_NUM__ 0x4d535953
#endif

#define MMU_ENTRY_MAX_NUM 1024
#define MMU_ENTRY_SHIFT 18
#define MMU_ENTRY_SIZE (1UL << MMU_ENTRY_SHIFT)
#define MMU_REGION_SHIFT 28
#define MMU_REGION_SIZE (1UL << MMU_REGION_SHIFT)

void generic_allocation_on_ref(MI_SYS_BufferAllocation_t *pstBufAllocation);
void generic_allocation_on_unref(MI_SYS_BufferAllocation_t *pstBufAllocation);
MI_S32 generic_allocator_on_ref(mi_sys_Allocator_t *pstAllocator);
MI_S32 generic_allocator_on_unref(mi_sys_Allocator_t *pstAllocator);

void _MI_SYS_Check_MMU_List_Coherence(mi_sys_mma_allocator_t *pst_mma_allocator);
extern struct CamOsListHead_t mi_sys_global_dev_list;
void _MI_SYS_DumpModuleDebugInfo(void);
void _MI_SYS_MMU_Callback(unsigned int status, short unsigned int u16PhyAddrEntry, short unsigned int u16ClientId, unsigned char u8IsWriteCmd);
mi_sys_mma_allocator_t *mi_sys_mma_allocator_create(const char *mma_heap_name, long long unsigned int cpu_bus_addr, long unsigned int length);
static inline void mi_sys_mma_allocator_free_allocation(mi_sys_mma_allocator_t *pst_mma_allocator, mi_sys_mma_buf_allocation_t *pst_mma_allocation);
MI_SYS_BufferAllocation_t *mi_sys_mma_find_allocation_by_pa(long unsigned int phy_addr);
MI_SYS_BufferAllocation_t *mi_sys_mma_allocator_alloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name,
                                        MI_SYS_BufConf_t *pstBufConfig);
int mi_sys_mma_allocator_suit_bufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig);
MI_S32 mi_sys_mma_allocator_on_release(mi_sys_Allocator_t *pstAllocator);
void mi_sys_mma_allocation_on_release(MI_SYS_BufferAllocation_t *pst_allocation);
static inline void *mi_sys_mma_allocator_map_usr(mi_sys_mma_allocator_t *pst_mma_allocator, mi_sys_mma_buf_allocation_t *pst_mma_allocation);
static inline void mi_sys_mma_allocator_unmap_usr(mi_sys_mma_allocator_t *pst_mma_allocator, mi_sys_mma_buf_allocation_t *pst_mma_allocation);
void *mi_sys_mma_allocation_map_user(MI_SYS_BufferAllocation_t *pstAllocation);
void mi_sys_mma_allocation_unmap_user(MI_SYS_BufferAllocation_t *pstAllocation);
MI_SYS_BufferAllocation_t *mi_sys_alloc_from_mma_allocators(const char *mma_heap_name, const char *buf_name,
                                        MI_SYS_BufConf_t *pstBufConfig, void *pPrivate);
static inline void *mi_sys_mma_allocator_vmap_kern(mi_sys_mma_allocator_t *pst_mma_allocator, mi_sys_mma_buf_allocation_t *pst_mma_allocation);
void *mi_sys_mma_allocation_vmap_kern(MI_SYS_BufferAllocation_t *pstAllocation);
void mi_sys_mma_allocation_vunmap_kern(MI_SYS_BufferAllocation_t *pstAllocation);
static inline void *mi_sys_mma_allocator_vmap_kern_offset_length(mi_sys_mma_allocator_t *pst_mma_allocator, MI_U32 offset, MI_U32 length);
static inline int mi_sys_mma_allocator_vunmap_kern_offset_length(void *kern_vmap_ptr);
static MI_S32 _mi_sys_mma_allocator_proc_dump_info(MI_SYS_DEBUG_HANDLE_t handle, mi_sys_mma_allocator_t *pst_mma_allocator);
MI_S32 mi_sys_mma_allocator_proc_dump_attr(MI_SYS_DEBUG_HANDLE_t handle, void *private);
MI_S32 mi_sys_mma_allocator_proc_exec_cmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private);
static int mma_heap_info_show(struct seq_file *m, void *v);

bool bEnableMmu = 1;
module_param(bEnableMmu, bool, 0644);
MODULE_PARM_DESC(bEnableMmu, "enable/disable multi step scaling func");

CamOsTsem_t g_mma_list_semlock;
struct CamOsListHead_t g_mma_heap_list = CAM_OS_LIST_HEAD_INIT(g_mma_heap_list);

CamOsMemCache_t mi_sys_mma_allocation_cachep;

static struct CamOsHListHead_t g_mi_sys_mma_heap_phy_hash[256];
CamOsTsem_t g_mi_sys_mma_heap_phy_hash_semalock;
MI_BOOL g_mmu_mma_enable;

void _MI_SYS_Check_MMU_List_Coherence(mi_sys_mma_allocator_t *pst_mma_allocator)
{
    int i;
    int count = 0, count1 = 0;
    MMU_MMA_PA_Slice_t *pstMMUPASlice;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstMMUPASlice, &pst_mma_allocator->free_mmu_pa_slice_list, list)
    {
        count++;
        MI_SYS_BUG_ON(86, pstMMUPASlice->current_mmu_index != -1);
    }

    MI_SYS_BUG_ON(88, count != pst_mma_allocator->free_list_length);

    for (i = 0; i < pst_mma_allocator->real_entry_num; i++)
    {
        if (pst_mma_allocator->mmu_pa_slices[i].current_mmu_index >= 0)
        {
            MI_SYS_BUG_ON(94, pst_mma_allocator->mmu_pa_slices[i].current_mmu_index>=MMU_ENTRY_MAX_NUM);
            MI_SYS_BUG_ON(95, pst_mma_allocator->mmu_va2pa_map[pst_mma_allocator->mmu_pa_slices[i].current_mmu_index] != &pst_mma_allocator->mmu_pa_slices[i]);
            count1++;
        }
    }

    MI_SYS_BUG_ON(100, count+count1 !=pst_mma_allocator->real_entry_num);
}

buf_allocator_ops_t mma_allocator_ops = {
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

void _MI_SYS_DumpModuleDebugInfo(void)
{
    char argv1[8] = "/bin/sh";
    char argv2[100] = "\0";
    char modStr[20];
    char *argv[4] = {argv1, "-c", argv2, NULL};
    int result;
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pListCurDev;
    static char *envp[] = {"HOME=/", "TERM=linux", "PATH=/sbin:/usr/sbin:/bin:/usr/bin", "LD_LIBRARY_PATH=/lib", NULL};

    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pListCurDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        if (pListCurDev)
        {
            MI_SYS_BUG_ON(188, pListCurDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
            _MI_SYS_IMPL_ModuleIdToPrefixName(pListCurDev->eModuleId, modStr);
            sprintf(argv2, "cat /proc/mi_modules/%s/%s%d %s", modStr, modStr, pListCurDev->u32DevId, ">> /mnt/debug.log");
            result = call_usermodehelper(argv1, argv, envp, UMH_NO_WAIT);
        }
    }

    if (g_mmu_mma_enable)
    {
        sprintf(argv2, "cat /proc/mi_modules/mi_sys_mma/%s %s", "MMU_MMA", ">> /mnt/debug.log");
        result = call_usermodehelper(argv1, argv, envp, UMH_NO_WAIT);
    }

    sprintf(argv2, "cat /proc/mi_modules/mi_sys_mma/%s %s", "mma_heap_name0", ">> /mnt/debug.log");
    result = call_usermodehelper(argv1, argv, envp, UMH_NO_WAIT);

    sprintf(argv2, "/config/riu_r %x %s", 0x123b, ">> /mnt/debug.log");
    result = call_usermodehelper(argv1, argv, envp, UMH_NO_WAIT);
}

void _MI_SYS_MMU_Callback(unsigned int status, short unsigned int u16PhyAddrEntry, short unsigned int u16ClientId, unsigned char u8IsWriteCmd)
{
    MI_BOOL bCheckClientId = TRUE;

    _MI_SYS_DumpModuleDebugInfo();

    if (bCheckClientId)
    {
        DBG_WRN(236, "[%s] Status=0x%x, PhyAddrEntry=0x%x, ClientId=0x%x, IsWrite=%d \n\n", __FUNCTION__, status,
                u16PhyAddrEntry, u16ClientId, u8IsWriteCmd);
    }
}

mi_sys_mma_allocator_t *mi_sys_mma_allocator_create(const char *mma_heap_name, long long unsigned int cpu_bus_addr, long unsigned int length)
{
    mi_sys_mma_allocator_t *pst_mma_allocator;
    mi_sys_mma_allocator_t *tmp_pst_mma_allocator;
    int ret;
    struct CamOsListHead_t *pos;
    long unsigned int real_chunk_size = length;
    mi_sys_AllocatorProcfsOps_t Ops;
    MI_BOOL bEnable;
    short unsigned int nRegion, nReplaceRegion = 3;

    MI_SYS_BUG_ON(261, cpu_bus_addr & ~PAGE_MASK);
    MI_SYS_BUG_ON(262, length & ~PAGE_MASK);
    MI_SYS_BUG_ON(263, !length);

    CamOsTsemDown(&g_mma_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mma_heap_list)
    {
        tmp_pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        if (tmp_pst_mma_allocator->heap_name[0] && mma_heap_name)
        {
            if (!strncmp(tmp_pst_mma_allocator->heap_name, mma_heap_name, strlen(mma_heap_name))
                && cpu_bus_addr == tmp_pst_mma_allocator->heap_base_cpu_bus_addr
                && length == tmp_pst_mma_allocator->length)
            {
                DBG_ERR(276, "mma heap already exist! mma_heap_name=%s   cpu_bus_addr=0x%llx   length=0x%lx\n",
                        mma_heap_name, cpu_bus_addr, length);
                CamOsTsemUp(&g_mma_list_semlock);
                return NULL;
            }
        }
    }
    CamOsTsemUp(&g_mma_list_semlock);

    pst_mma_allocator = (mi_sys_mma_allocator_t *)CamOsMemAlloc(sizeof(mi_sys_mma_allocator_t));
    if (!pst_mma_allocator)
    {
        DBG_ERR(287, " fail\n");
        return NULL;
    }
    memset(pst_mma_allocator, 0, sizeof(mi_sys_mma_allocator_t));

    nRegion = ((MI_U32)mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr) & 0x7fffffff) >> MMU_REGION_SHIFT;
    if (nRegion < nReplaceRegion
               && (MI_U32)mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr) + length <= (nRegion + 1) * MMU_REGION_SIZE)
        bEnable = TRUE;
    else
        bEnable = FALSE;

    if (!strncmp("mma_heap_codec", mma_heap_name, strlen(mma_heap_name))
        || !strncmp("mma_heap_ipu", mma_heap_name, strlen(mma_heap_name)))
    {
        bEnable = FALSE;
    }

    if (bEnableMmu && bEnable && !g_mmu_mma_enable
        && (!strncmp("MMU_MMA", mma_heap_name, strlen(mma_heap_name)) || strcmp(Chip_Get_Platform_Name(), "I2M")))
    {
        int i;
        MI_S32 s32ret;

        length = ((cpu_bus_addr + length) & ~(MMU_ENTRY_SIZE - 1)) - ((cpu_bus_addr + MMU_ENTRY_SIZE - 1) & ~(MMU_ENTRY_SIZE - 1));
        cpu_bus_addr = (cpu_bus_addr + MMU_ENTRY_SIZE - 1) & ~(long long unsigned int)(MMU_ENTRY_SIZE - 1);

        MDrv_MMU_Reset();
        MDrv_MMU_SetPageSize(1);
        s32ret = MDrv_MMU_SetRegion(nReplaceRegion, nRegion);
        if (s32ret)
        {
            s32ret = MDrv_MMU_SetRegion(nRegion, nRegion);
            MI_SYS_BUG_ON(318, s32ret);
            nReplaceRegion = nRegion;
        }
        MDrv_MMU_CallbackFunc(_MI_SYS_MMU_Callback);

        pst_mma_allocator->first_entry = (mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr) >> MMU_ENTRY_SHIFT) & (MMU_ENTRY_MAX_NUM - 1);
        pst_mma_allocator->real_entry_num = length >> MMU_ENTRY_SHIFT;
        CAM_OS_INIT_LIST_HEAD(&pst_mma_allocator->free_mmu_pa_slice_list);
        pst_mma_allocator->free_list_length = pst_mma_allocator->real_entry_num;
        pst_mma_allocator->mmu_start_addr = nReplaceRegion << MMU_REGION_SHIFT;

        for (i = 0; i < MMU_ENTRY_MAX_NUM; i++)
        {
            CamOsAtomicSet(&pst_mma_allocator->mmu_va_entry_refcnt[i], 0);
            pst_mma_allocator->mmu_va2pa_map[i] = NULL;
            pst_mma_allocator->mmu_pa_slices[i].current_mmu_index = -1;
            if (i < pst_mma_allocator->real_entry_num)
            {
                pst_mma_allocator->mmu_pa_slices[i].phy_addr = mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr) + i * MMU_ENTRY_SIZE;
                CAM_OS_LIST_ADD_TAIL(&pst_mma_allocator->mmu_pa_slices[i].list, &pst_mma_allocator->free_mmu_pa_slice_list);
            }
            else
            {
                CAM_OS_INIT_LIST_HEAD(&pst_mma_allocator->mmu_pa_slices[i].list);
                pst_mma_allocator->mmu_pa_slices[i].phy_addr = -1;
            }
        }

        g_mmu_mma_enable = TRUE;
        real_chunk_size = MMU_REGION_SIZE;
        MDrv_MMU_Enable(1);
    }

    generic_allocator_init(&pst_mma_allocator->stdAllocator, &mma_allocator_ops);
    pst_mma_allocator->u32MagicNumber = __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__;
    pst_mma_allocator->heap_base_cpu_bus_addr = cpu_bus_addr;
    pst_mma_allocator->length = length;
    CamOsTsemInit(&pst_mma_allocator->semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pst_mma_allocator->children_list);

    if (mma_heap_name)
    {
        strncpy(pst_mma_allocator->heap_name, mma_heap_name, sizeof(pst_mma_allocator->heap_name));
        pst_mma_allocator->heap_name[sizeof(pst_mma_allocator->heap_name) - 1] = 0;
    }
    else
    {
        pst_mma_allocator->heap_name[0] = 0;
    }

    ret = mi_sys_init_chunk(&pst_mma_allocator->chunk_mgr, real_chunk_size);
    if (ret)
    {
        CamOsMemRelease(pst_mma_allocator);
        DBG_ERR(374, "mi_sys_init_chunk fail\n");
        return NULL;
    }

    pst_mma_allocator->stdAllocator.ops->OnRef(&pst_mma_allocator->stdAllocator);

    if (mma_heap_name)
    {
        Ops.OnDumpAllocatorAttr = mi_sys_mma_allocator_proc_dump_attr;
        Ops.OnAllocatorExecCmd = mi_sys_mma_allocator_proc_exec_cmd;
        ret = mi_sys_allocator_proc_create((MI_U8 *)mma_heap_name, &Ops, (void *)pst_mma_allocator);
        MI_SYS_BUG_ON(386, ret != MI_SUCCESS);
    }
    else
    {
        DBG_INFO(390, "mma_heap_name is NULL,do nothing about proc fs!\n");
    }

    return pst_mma_allocator;
}

/* give the MMU entries of one plane back, with semlock held */
static void mi_sys_mma_allocator_unmap_entries(mi_sys_mma_allocator_t *pst_mma_allocator, long unsigned int offset_in_heap, long unsigned int length)
{
    if (pst_mma_allocator->real_entry_num
        && (!strncmp("MMU_MMA", pst_mma_allocator->heap_name, strlen(pst_mma_allocator->heap_name))
            || strcmp(Chip_Get_Platform_Name(), "I2M")))
    {
        int i;
        long unsigned int mmu_entry_begidx, mmu_entry_endidx;

        mmu_entry_begidx = offset_in_heap >> MMU_ENTRY_SHIFT;
        mmu_entry_endidx = (offset_in_heap + length) >> MMU_ENTRY_SHIFT;
        if (!((offset_in_heap + length) & (MMU_ENTRY_SIZE - 1)))
        {
            mmu_entry_endidx--;
        }

        for (i = mmu_entry_begidx; i <= mmu_entry_endidx; i++)
        {
            int ret;

            ret = CamOsAtomicDecReturn(&pst_mma_allocator->mmu_va_entry_refcnt[i]);
            MI_SYS_BUG_ON(434, ret<0);
            if (ret == 0)
            {
                MMU_MMA_PA_Slice_t *pstMMUPASlice = pst_mma_allocator->mmu_va2pa_map[i];

                MI_SYS_BUG_ON(438, pstMMUPASlice==NULL || pstMMUPASlice->current_mmu_index!=i);
                MDrv_MMU_UnMap(i);
                CAM_OS_LIST_ADD(&pstMMUPASlice->list, &pst_mma_allocator->free_mmu_pa_slice_list);
                pstMMUPASlice->current_mmu_index = -1;
                pst_mma_allocator->free_list_length++;
            }
        }
    }
}

static inline void mi_sys_mma_allocator_free_allocation(mi_sys_mma_allocator_t *pst_mma_allocator, mi_sys_mma_buf_allocation_t *pst_mma_allocation)
{
    int ret;
    MI_U8 u8bufcnt = 0;

    MI_SYS_BUG_ON(403, !pst_mma_allocation);

    do
    {
        ret = mi_sys_buf_mgr_user_unmap((void *)(pst_mma_allocation + u8bufcnt));

        CamOsTsemDown(&pst_mma_allocator->semlock);
        mi_sys_free_chunk(&pst_mma_allocator->chunk_mgr, pst_mma_allocation->offset_in_heap[u8bufcnt]);

        mi_sys_mma_allocator_unmap_entries(pst_mma_allocator, pst_mma_allocation->offset_in_heap[u8bufcnt], pst_mma_allocation->length);
        CamOsTsemUp(&pst_mma_allocator->semlock);

        if (pst_mma_allocation->kern_vmap_ptr[u8bufcnt])
        {
            mi_sys_buf_mgr_vunmap_kern((void *)pst_mma_allocation->kern_vmap_ptr[u8bufcnt]);
        }

        u8bufcnt++;
    } while (u8bufcnt < pst_mma_allocation->bufCnt);

    CamOsTsemDown(&g_mi_sys_mma_heap_phy_hash_semalock);
    CAM_OS_HASH_DEL(&pst_mma_allocation->hentry);
    CamOsTsemUp(&g_mi_sys_mma_heap_phy_hash_semalock);

    MI_SYS_FILL_LINE(468, pst_mma_allocation);
    CamOsMemCacheFree(&mi_sys_mma_allocation_cachep, pst_mma_allocation);

    pst_mma_allocator->stdAllocator.ops->OnUnref(&pst_mma_allocator->stdAllocator);
}

MI_SYS_BufferAllocation_t *mi_sys_mma_find_allocation_by_pa(long unsigned int phy_addr)
{
    mi_sys_mma_buf_allocation_t *pst_mma_allocation;
    long long unsigned int cpu_bus_addr = mi_sys_Miu2Cpu_BusAddr(phy_addr);

    CamOsTsemDown(&g_mi_sys_mma_heap_phy_hash_semalock);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_mma_heap_phy_hash, pst_mma_allocation, hentry, phy_addr)
    {
        if (pst_mma_allocation->stdBufAllocation.bMmuAddr)
        {
            if (phy_addr != pst_mma_allocation->offset_in_heap[0] + pst_mma_allocation->pstMMAAllocator->mmu_start_addr)
                continue;
        }
        else if (cpu_bus_addr != pst_mma_allocation->offset_in_heap[0] + pst_mma_allocation->pstMMAAllocator->heap_base_cpu_bus_addr)
        {
            continue;
        }

        CamOsTsemUp(&g_mi_sys_mma_heap_phy_hash_semalock);

        return &pst_mma_allocation->stdBufAllocation;
    }

    CamOsTsemUp(&g_mi_sys_mma_heap_phy_hash_semalock);
    return NULL;
}

MI_SYS_BufferAllocation_t *mi_sys_mma_allocator_alloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig)
{
    mi_sys_mma_buf_allocation_t *pst_mma_allocation;
    mi_sys_mma_allocator_t *pst_mma_allocator;
    long unsigned int size_to_alloc, size;
    long long unsigned int phy_addr[4];
    long unsigned int offset_in_heap;
    MI_SYS_FrameSpecial_t stFrameDataInfo;
    MI_U8 u8FrameCnt = 0;
    int ret;

    MI_SYS_BUG_ON(508, !pstAllocator || pstAllocator->u32MagicNumber!=__MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(510, !pstBufConfig);

    size = mi_sys_buf_mgr_get_size(pstBufConfig, &stFrameDataInfo);
    MI_SYS_BUG_ON(513, 0 == size);
    pst_mma_allocator = CAM_OS_CONTAINER_OF(pstAllocator, mi_sys_mma_allocator_t, stdAllocator);
    size_to_alloc = PAGE_ALIGN(size);

    CamOsTsemDown(&pst_mma_allocator->semlock);
    MI_SYS_BUG_ON(519, pst_mma_allocator->u32MagicNumber!=__MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
    pst_mma_allocator->chunk_mgr.pPrivate = pstAllocator->pPrivate;

    pst_mma_allocation = (mi_sys_mma_buf_allocation_t *)CamOsMemCacheAlloc(&mi_sys_mma_allocation_cachep);
    if (!pst_mma_allocation)
    {
        CamOsTsemUp(&pst_mma_allocator->semlock);
        DBG_ERR(527, " fail\n");
        return NULL;
    }
    memset(pst_mma_allocation, 0, sizeof(mi_sys_mma_buf_allocation_t));

    do
    {
        ret = mi_sys_alloc_chunk(&pst_mma_allocator->chunk_mgr, size_to_alloc, &offset_in_heap, buf_name, FALSE);
        if (ret)
        {
            int i;

            for (i = 0; i < u8FrameCnt; i++)
            {
                mi_sys_mma_allocator_unmap_entries(pst_mma_allocator, pst_mma_allocation->offset_in_heap[i], size_to_alloc);
                mi_sys_free_chunk(&pst_mma_allocator->chunk_mgr, pst_mma_allocation->offset_in_heap[i]);
            }
            CamOsMemCacheFree(&mi_sys_mma_allocation_cachep, pst_mma_allocation);
            CamOsTsemUp(&pst_mma_allocator->semlock);
            DBG_ERR(544, " fail\n");
            return NULL;
        }

        pst_mma_allocation->offset_in_heap[u8FrameCnt] = offset_in_heap;

        if (pst_mma_allocator->real_entry_num
            && (!strncmp("MMU_MMA", pst_mma_allocator->heap_name, strlen(pst_mma_allocator->heap_name))
                || strcmp(Chip_Get_Platform_Name(), "I2M")))
        {
            int count = 0, i;
            long unsigned int mmu_entry_begidx, mmu_entry_endidx;

            mmu_entry_begidx = offset_in_heap >> MMU_ENTRY_SHIFT;
            mmu_entry_endidx = (offset_in_heap + size_to_alloc) >> MMU_ENTRY_SHIFT;
            if (!((offset_in_heap + size_to_alloc) & (MMU_ENTRY_SIZE - 1)))
            {
                mmu_entry_endidx--;
            }

            for (i = mmu_entry_begidx; i <= mmu_entry_endidx; i++)
            {
                if (!CamOsAtomicRead(&pst_mma_allocator->mmu_va_entry_refcnt[i]))
                    count++;
            }

            if (pst_mma_allocator->free_list_length <= count)
            {
                for (i = 0; i < u8FrameCnt; i++)
                {
                    mi_sys_mma_allocator_unmap_entries(pst_mma_allocator, pst_mma_allocation->offset_in_heap[i], size_to_alloc);
                    mi_sys_free_chunk(&pst_mma_allocator->chunk_mgr, pst_mma_allocation->offset_in_heap[i]);
                }
                CamOsMemCacheFree(&mi_sys_mma_allocation_cachep, pst_mma_allocation);
                mi_sys_free_chunk(&pst_mma_allocator->chunk_mgr, offset_in_heap);
                CamOsTsemUp(&pst_mma_allocator->semlock);
                return NULL;
            }

            for (i = mmu_entry_begidx; i <= mmu_entry_endidx; i++)
            {
                if (!CamOsAtomicRead(&pst_mma_allocator->mmu_va_entry_refcnt[i]))
                {
                    MMU_MMA_PA_Slice_t *pstMMUPASlice;
                    short unsigned int u16entry;

                    MI_SYS_BUG_ON(571, CAM_OS_LIST_EMPTY(&pst_mma_allocator->free_mmu_pa_slice_list));
                    pstMMUPASlice = CAM_OS_LIST_FIRST_ENTRY(&pst_mma_allocator->free_mmu_pa_slice_list, MMU_MMA_PA_Slice_t, list);
                    CAM_OS_LIST_DEL(&pstMMUPASlice->list);
                    pst_mma_allocator->free_list_length--;
                    MI_SYS_BUG_ON(575, pstMMUPASlice<&pst_mma_allocator->mmu_pa_slices[0] ||pstMMUPASlice>=&pst_mma_allocator->mmu_pa_slices[MMU_ENTRY_MAX_NUM] || pstMMUPASlice->current_mmu_index>=0);
                    pstMMUPASlice->current_mmu_index = i;
                    u16entry = (pstMMUPASlice->phy_addr & (MMU_REGION_SIZE - 1)) >> MMU_ENTRY_SHIFT;
                    MDrv_MMU_Map(i, u16entry);
                    pst_mma_allocator->mmu_va2pa_map[i] = pstMMUPASlice;
                }
            }

            for (i = mmu_entry_begidx; i <= mmu_entry_endidx; i++)
            {
                CamOsAtomicIncReturn(&pst_mma_allocator->mmu_va_entry_refcnt[i]);
            }

            pst_mma_allocation->stdBufAllocation.bMmuAddr = TRUE;
            phy_addr[u8FrameCnt] = pst_mma_allocator->mmu_start_addr + offset_in_heap;
        }
        else
        {
            phy_addr[u8FrameCnt] = mi_sys_Cpu2Miu_BusAddr(pst_mma_allocator->heap_base_cpu_bus_addr + offset_in_heap);
            pst_mma_allocation->stdBufAllocation.bMmuAddr = FALSE;
        }

        u8FrameCnt++;
    } while (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE && u8FrameCnt < pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum);

    pst_mma_allocation->bufCnt = u8FrameCnt;
    pst_mma_allocation->length = size_to_alloc;
    pst_mma_allocation->pstMMAAllocator = pst_mma_allocator;
    generic_allocation_init(&pst_mma_allocation->stdBufAllocation, &mma_allocation_ops);
    mi_sys_buf_mgr_fill_bufinfo(&pst_mma_allocation->stdBufAllocation.stBufInfo, pstBufConfig, &stFrameDataInfo, phy_addr, u8FrameCnt);
    CamOsTsemUp(&pst_mma_allocator->semlock);

    CamOsTsemDown(&g_mi_sys_mma_heap_phy_hash_semalock);
    CAM_OS_HASH_ADD(g_mi_sys_mma_heap_phy_hash, &pst_mma_allocation->hentry, (long unsigned int)phy_addr[0]);
    CamOsTsemUp(&g_mi_sys_mma_heap_phy_hash_semalock);

    if (pstBufConfig->stFrameCfg.stFrameBufExtraConf.bClearPadding
        && pst_mma_allocation->stdBufAllocation.stBufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        _mi_clear_framebuf_pading_area(&pst_mma_allocation->stdBufAllocation.stBufInfo.stFrameData, &pstBufConfig->stFrameCfg);
    }

    pstAllocator->ops->OnRef(pstAllocator);
    return &pst_mma_allocation->stdBufAllocation;
}

int mi_sys_mma_allocator_suit_bufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig)
{
    mi_sys_mma_allocator_t *pst_mma_allocator;

    MI_SYS_BUG_ON(642, !pstAllocator || pstAllocator->u32MagicNumber!=__MI_SYS_ALLOCATOR_MAGIC_NUM__);

    MI_SYS_BUG_ON(644, !pstBufConfig);

    pst_mma_allocator = CAM_OS_CONTAINER_OF(pstAllocator, mi_sys_mma_allocator_t, stdAllocator);

    MI_SYS_BUG_ON(648, pst_mma_allocator->u32MagicNumber!=__MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META)
        return (int)0x80000000;

    return 100;
}

MI_S32 mi_sys_mma_allocator_on_release(mi_sys_Allocator_t *pstAllocator)
{
    mi_sys_mma_allocator_t *pst_mma_allocator;
    mi_sys_mma_allocator_t *tmp_pst_mma_allocator, *tmp_pst_mma_allocator_children;
    int find_allocator_in_heap_list = 0;
    struct CamOsListHead_t *pos, *q, *tmp_pos, *tmp_q;

    MI_SYS_BUG_ON(663, !pstAllocator || pstAllocator->u32MagicNumber!=__MI_SYS_ALLOCATOR_MAGIC_NUM__);

    pst_mma_allocator = CAM_OS_CONTAINER_OF(pstAllocator, mi_sys_mma_allocator_t, stdAllocator);

    MI_SYS_BUG_ON(667, pst_mma_allocator->u32MagicNumber!=__MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(668, CamOsAtomicRead(&pst_mma_allocator->stdAllocator.ref_cnt));
    MI_SYS_BUG_ON(669, CAM_OS_LIST_EMPTY(&pst_mma_allocator->list));

    CamOsTsemDown(&g_mma_list_semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mma_heap_list)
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
            tmp_pst_mma_allocator_children = CAM_OS_LIST_ENTRY(tmp_pos, mi_sys_mma_allocator_t, list);
            if (tmp_pst_mma_allocator_children == pst_mma_allocator)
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

    MI_SYS_BUG_ON(696, !find_allocator_in_heap_list);
    CamOsTsemUp(&g_mma_list_semlock);

    CamOsTsemDown(&pst_mma_allocator->semlock);

    if (pst_mma_allocator->heap_name[0])
    {
        mi_sys_allocator_proc_remove_allocator((MI_U8 *)pst_mma_allocator->heap_name);
    }

    mi_sys_deinit_chunk(&pst_mma_allocator->chunk_mgr);

    CamOsTsemUp(&pst_mma_allocator->semlock);
    CamOsTsemDeinit(&pst_mma_allocator->semlock);
    MI_SYS_FILL_LINE(710, pst_mma_allocator);
    CamOsMemRelease(pst_mma_allocator);

    return MI_SUCCESS;
}

void mi_sys_mma_allocation_on_release(MI_SYS_BufferAllocation_t *pst_allocation)
{
    mi_sys_mma_buf_allocation_t *pst_mma_allocation;
    mi_sys_mma_allocator_t *pst_mma_allocator;

    MI_SYS_BUG_ON(719, !pst_allocation);
    MI_SYS_BUG_ON(720, CamOsAtomicRead(&pst_allocation->ref_cnt));

    pst_mma_allocation = CAM_OS_CONTAINER_OF(pst_allocation, mi_sys_mma_buf_allocation_t, stdBufAllocation);

    pst_mma_allocator = pst_mma_allocation->pstMMAAllocator;

    MI_SYS_BUG_ON(726, !pst_mma_allocator || pst_mma_allocator->u32MagicNumber!=__MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    mi_sys_mma_allocator_free_allocation(pst_mma_allocator, pst_mma_allocation);
}

static inline void *mi_sys_mma_allocator_map_usr(mi_sys_mma_allocator_t *pst_mma_allocator, mi_sys_mma_buf_allocation_t *pst_mma_allocation)
{
    struct sg_table *sg_table;
    int ret;
    long long unsigned int cpu_bus_addr;
    long unsigned int length;
    void *user_map_ptr = NULL;
    MI_U8 u8FrameCnt = 0;
    int i;

    MI_SYS_BUG_ON(742, !pst_mma_allocation);

    do
    {
        sg_table = CamOsMemAlloc(sizeof(struct sg_table));
        if (!sg_table)
        {
            DBG_ERR(748, " fail\n");
            goto fail;
        }

        if (!strncmp("MMU_MMA", pst_mma_allocator->heap_name, strlen(pst_mma_allocator->heap_name)))
        {
            struct scatterlist *sg;
            long unsigned int mmu_entry_begidx, mmu_entry_endidx;

            mmu_entry_begidx = pst_mma_allocation->offset_in_heap[u8FrameCnt] >> MMU_ENTRY_SHIFT;
            mmu_entry_endidx = (pst_mma_allocation->offset_in_heap[u8FrameCnt] + pst_mma_allocation->length) >> MMU_ENTRY_SHIFT;
            if (!((pst_mma_allocation->offset_in_heap[u8FrameCnt] + pst_mma_allocation->length) & (MMU_ENTRY_SIZE - 1)))
            {
                mmu_entry_endidx--;
            }

            ret = sg_alloc_table(sg_table, mmu_entry_endidx - mmu_entry_begidx + 1, GFP_KERNEL);
            if (ret)
            {
                DBG_ERR(765, " fail\n");
                CamOsMemRelease(sg_table);
                goto fail;
            }

            sg = sg_table->sgl;
            for (i = mmu_entry_begidx; i <= mmu_entry_endidx; i++)
            {
                MMU_MMA_PA_Slice_t *pstMMUPASlice = pst_mma_allocator->mmu_va2pa_map[i];

                MI_SYS_BUG_ON(773, pstMMUPASlice==NULL || pstMMUPASlice->current_mmu_index!=i);
                cpu_bus_addr = mi_sys_Miu2Cpu_BusAddr(pstMMUPASlice->phy_addr);
                if (i == mmu_entry_begidx)
                {
                    int size = pst_mma_allocation->offset_in_heap[u8FrameCnt] & (MMU_ENTRY_SIZE - 1);

                    cpu_bus_addr += size;
                    if (pst_mma_allocation->length > MMU_ENTRY_SIZE)
                        length = MMU_ENTRY_SIZE - size;
                    else
                        length = pst_mma_allocation->length;
                }
                else if (i == mmu_entry_endidx && mmu_entry_begidx != mmu_entry_endidx)
                {
                    int size = (pst_mma_allocation->offset_in_heap[u8FrameCnt] + pst_mma_allocation->length) & 0x1ffff;

                    length = size ? size : 0x20000;
                }
                else
                {
                    length = MMU_ENTRY_SIZE;
                }

                sg_set_page(sg, pfn_to_page(__phys_to_pfn(cpu_bus_addr)), PAGE_ALIGN(length), 0);
                sg = sg_next(sg);
            }
        }
        else
        {
            ret = sg_alloc_table(sg_table, 1, GFP_KERNEL);
            if (ret)
            {
                DBG_ERR(803, " fail\n");
                CamOsMemRelease(sg_table);
                goto fail;
            }

            if (pst_mma_allocator->mmu_start_addr)
            {
                cpu_bus_addr = mi_sys_Miu2Cpu_BusAddr(pst_mma_allocator->mmu_start_addr) + pst_mma_allocation->offset_in_heap[u8FrameCnt];
            }
            else
            {
                cpu_bus_addr = pst_mma_allocator->heap_base_cpu_bus_addr + pst_mma_allocation->offset_in_heap[u8FrameCnt];
            }
            length = pst_mma_allocation->length;

            MI_SYS_BUG_ON(812, cpu_bus_addr&~PAGE_MASK || length&~PAGE_MASK);

            sg_set_page(sg_table->sgl, pfn_to_page(__phys_to_pfn(cpu_bus_addr)), PAGE_ALIGN(length), 0);
        }

        ret = mi_sys_buf_mgr_user_map(sg_table, &user_map_ptr, (void *)(pst_mma_allocation + u8FrameCnt), 0);
        if (ret)
        {
            DBG_WRN(819, "fail,error\n");
            goto fail;
        }
        pst_mma_allocation->user_map_ptr[u8FrameCnt] = (long unsigned int)user_map_ptr;
        u8FrameCnt++;
    } while (u8FrameCnt < pst_mma_allocation->bufCnt);

    if (u8FrameCnt == 1 && pst_mma_allocation->stdBufAllocation.stBufInfo.eBufType != E_MI_SYS_BUFDATA_MULTIPLANE)
        return user_map_ptr;

    return (void *)pst_mma_allocation->user_map_ptr;

fail:
    for (i = 0; i < u8FrameCnt; i++)
    {
        mi_sys_buf_mgr_user_unmap((void *)(pst_mma_allocation + i));
        pst_mma_allocation->user_map_ptr[i] = 0;
    }
    return NULL;
}

static inline void mi_sys_mma_allocator_unmap_usr(mi_sys_mma_allocator_t *pst_mma_allocator,
                                                  mi_sys_mma_buf_allocation_t *pst_mma_allocation)
{
    int i;

    MI_SYS_BUG_ON(841, !pst_mma_allocation);

    for (i = 0; i < pst_mma_allocation->bufCnt; i++)
    {
        mi_sys_buf_mgr_user_unmap((void *)(pst_mma_allocation + i));
    }
}

void *mi_sys_mma_allocation_map_user(MI_SYS_BufferAllocation_t *pstAllocation)
{
    mi_sys_mma_buf_allocation_t *pst_mma_allocation;

    MI_SYS_BUG_ON(851, !pstAllocation);
    pst_mma_allocation = CAM_OS_CONTAINER_OF(pstAllocation, mi_sys_mma_buf_allocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(853, !pst_mma_allocation->pstMMAAllocator ||pst_mma_allocation->pstMMAAllocator->u32MagicNumber !=__MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    return mi_sys_mma_allocator_map_usr(pst_mma_allocation->pstMMAAllocator, pst_mma_allocation);
}

void mi_sys_mma_allocation_unmap_user(MI_SYS_BufferAllocation_t *pstAllocation)
{
    mi_sys_mma_buf_allocation_t *pst_mma_allocation;

    MI_SYS_BUG_ON(859, !pstAllocation);
    pst_mma_allocation = CAM_OS_CONTAINER_OF(pstAllocation, mi_sys_mma_buf_allocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(861, !pst_mma_allocation->pstMMAAllocator ||pst_mma_allocation->pstMMAAllocator->u32MagicNumber !=__MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    mi_sys_mma_allocator_unmap_usr(pst_mma_allocation->pstMMAAllocator, pst_mma_allocation);
}

MI_SYS_BufferAllocation_t *mi_sys_alloc_from_mma_allocators(const char *mma_heap_name, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig, void *pPrivate)
{
    MI_SYS_BufferAllocation_t *pst_mma_allocation = NULL;
    mi_sys_mma_allocator_t *pst_mma_allocator;
    struct CamOsListHead_t *pos, *q, *pos_ch, *q_ch;
    MI_BOOL check_exist = FALSE;

    MI_SYS_BUG_ON(875, !pstBufConfig);

    if (mma_heap_name && mma_heap_name[0])
    {
        CamOsTsemDown(&g_mma_list_semlock);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mma_heap_list)
        {
            pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
            if (!strncmp(pst_mma_allocator->heap_name, mma_heap_name,
                         max(strlen(mma_heap_name), strlen(pst_mma_allocator->heap_name))))
            {
                check_exist = TRUE;
                break;
            }
        }
        CamOsTsemUp(&g_mma_list_semlock);

        if (!check_exist)
        {
            DBG_ERR(893, "Invalid mma_heap_name %s ,  please input real mma heap name or NULL !!!!\n", mma_heap_name);
            DBG_ERR(894, "You can get real mma heap name from cat /proc/cmdline .\n");
            return NULL;
        }
    }

    CamOsTsemDown(&g_mma_list_semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mma_heap_list)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);

        if (!mma_heap_name || !mma_heap_name[0])
        {
            if (strncmp(pst_mma_allocator->heap_name, "MMU_MMA", strlen("MMU_MMA"))
                     && strncmp(pst_mma_allocator->heap_name, "mma_heap_codec", strlen("mma_heap_codec"))
                     && strncmp(pst_mma_allocator->heap_name, "mma_heap_ipu", strlen("mma_heap_ipu")))
            {
                pst_mma_allocator->stdAllocator.pPrivate = pPrivate;
                pst_mma_allocation = mi_sys_mma_allocator_alloc(&pst_mma_allocator->stdAllocator, buf_name, pstBufConfig);
                if (pst_mma_allocation)
                {
                    CamOsTsemUp(&g_mma_list_semlock);
                    return pst_mma_allocation;
                }
            }
        }
        else
        {
            if (!strncmp(pst_mma_allocator->heap_name, mma_heap_name,
                         max(strlen(mma_heap_name), strlen(pst_mma_allocator->heap_name))))
            {
                pst_mma_allocator->stdAllocator.pPrivate = pPrivate;
                pst_mma_allocation = mi_sys_mma_allocator_alloc(&pst_mma_allocator->stdAllocator, buf_name, pstBufConfig);
                CamOsTsemUp(&g_mma_list_semlock);
                return pst_mma_allocation;
            }
        }
    }

    {
        MI_U32 size_to_alloc;
        MI_SYS_FrameSpecial_t stFrameDataInfo;
        mi_sys_chunk_mgr_t *pstChunkMgr;

        size_to_alloc = mi_sys_buf_mgr_get_size(pstBufConfig, &stFrameDataInfo);
        size_to_alloc = PAGE_ALIGN(size_to_alloc);

        DBG_ERR(953, "Alloc buf:%s in mma fail! size:0x%x\n", buf_name, size_to_alloc);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mma_heap_list)
        {
            pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
            CamOsTsemDown(&pst_mma_allocator->semlock);
            DBG_KMSG(958, "Heap_name:%s, Avail:0x%x\n", pst_mma_allocator->heap_name, pst_mma_allocator->chunk_mgr.avail);
            DBG_KMSG(960, "%30s%30s%30s%30s\n", "mma heap name", "heap_base_cpu_bus_addr", "length", "chunk_mgr_avail");
            DBG_KMSG(962, "%30s%30llx%30lx%30lx\n", pst_mma_allocator->heap_name, pst_mma_allocator->heap_base_cpu_bus_addr,
                     pst_mma_allocator->length, pst_mma_allocator->chunk_mgr.avail);
            dump_chunk_mgr_printk(&pst_mma_allocator->chunk_mgr);

            CAM_OS_LIST_FOR_EACH_SAFE(pos_ch, q_ch, &pst_mma_allocator->chunk_mgr.children_list)
            {
                pstChunkMgr = CAM_OS_LIST_ENTRY(pos_ch, mi_sys_chunk_mgr_t, children_list);
                MI_SYS_CHECK_MAGIC(970, pstChunkMgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MGR_MAGIC_NUM__);
                MI_SYS_BUG_ON(971, pstChunkMgr->length <= 0);
                dump_chunk_mgr_printk(pstChunkMgr);
            }
            CamOsTsemUp(&pst_mma_allocator->semlock);
        }
    }
    CamOsTsemUp(&g_mma_list_semlock);

    return NULL;
}

static inline void *mi_sys_mma_allocator_vmap_kern(mi_sys_mma_allocator_t *pst_mma_allocator, mi_sys_mma_buf_allocation_t *pst_mma_allocation)
{
    struct sg_table *sg_table;
    int ret;
    long long unsigned int start_addr;
    long unsigned int length;
    void *kern_vmap_ptr;
    MI_U8 u8FrameCnt = 0;
    int i;

    MI_SYS_BUG_ON(995, !pst_mma_allocation);
    if (pst_mma_allocation->kern_vmap_ptr[0])
        return (void *)pst_mma_allocation->kern_vmap_ptr;

    sg_table = CamOsMemAlloc(sizeof(struct sg_table));
    if (!sg_table)
    {
        DBG_ERR(1001, " fail\n");
        return NULL;
    }

    do
    {
        if (!strncmp("MMU_MMA", pst_mma_allocator->heap_name, strlen(pst_mma_allocator->heap_name)))
        {
            struct scatterlist *sg;
            long unsigned int mmu_entry_begidx, mmu_entry_endidx;

            mmu_entry_begidx = pst_mma_allocation->offset_in_heap[u8FrameCnt] >> MMU_ENTRY_SHIFT;
            mmu_entry_endidx = (pst_mma_allocation->offset_in_heap[u8FrameCnt] + pst_mma_allocation->length) >> MMU_ENTRY_SHIFT;
            if (!((pst_mma_allocation->offset_in_heap[u8FrameCnt] + pst_mma_allocation->length) & (MMU_ENTRY_SIZE - 1)))
            {
                mmu_entry_endidx--;
            }

            ret = sg_alloc_table(sg_table, mmu_entry_endidx - mmu_entry_begidx + 1, GFP_KERNEL);
            if (ret)
            {
                for (i = 0; i < u8FrameCnt; i++)
                {
                    mi_sys_buf_mgr_vunmap_kern((void *)pst_mma_allocation->kern_vmap_ptr[i]);
                }
                DBG_ERR(1023, " fail\n");
                CamOsMemRelease(sg_table);
                return NULL;
            }

            sg = sg_table->sgl;
            for (i = mmu_entry_begidx; i <= mmu_entry_endidx; i++)
            {
                MMU_MMA_PA_Slice_t *pstMMUPASlice = pst_mma_allocator->mmu_va2pa_map[i];

                MI_SYS_BUG_ON(1032, pstMMUPASlice==NULL || pstMMUPASlice->current_mmu_index!=i);
                start_addr = mi_sys_Miu2Cpu_BusAddr(pstMMUPASlice->phy_addr);
                if (i == mmu_entry_begidx)
                {
                    int size = pst_mma_allocation->offset_in_heap[u8FrameCnt] & (MMU_ENTRY_SIZE - 1);

                    start_addr += size;
                    if (pst_mma_allocation->length > MMU_ENTRY_SIZE)
                        length = MMU_ENTRY_SIZE - size;
                    else
                        length = pst_mma_allocation->length;
                }
                else if (i == mmu_entry_endidx && mmu_entry_begidx != mmu_entry_endidx)
                {
                    int size = (pst_mma_allocation->offset_in_heap[u8FrameCnt] + pst_mma_allocation->length) & 0x1ffff;

                    length = size ? size : 0x20000;
                }
                else
                {
                    length = MMU_ENTRY_SIZE;
                }

                sg_set_page(sg, pfn_to_page(__phys_to_pfn(start_addr)), PAGE_ALIGN(length), 0);
                sg = sg_next(sg);
            }
        }
        else
        {
            ret = sg_alloc_table(sg_table, 1, GFP_KERNEL);
            if (ret)
            {
                for (i = 0; i < u8FrameCnt; i++)
                {
                    mi_sys_buf_mgr_vunmap_kern((void *)pst_mma_allocation->kern_vmap_ptr[i]);
                }
                DBG_ERR(1065, " fail\n");
                CamOsMemRelease(sg_table);
                return NULL;
            }

            if (pst_mma_allocator->mmu_start_addr)
            {
                start_addr = mi_sys_Miu2Cpu_BusAddr(pst_mma_allocator->mmu_start_addr) + pst_mma_allocation->offset_in_heap[u8FrameCnt];
            }
            else
            {
                start_addr = pst_mma_allocator->heap_base_cpu_bus_addr + pst_mma_allocation->offset_in_heap[u8FrameCnt];
            }
            length = pst_mma_allocation->length;

            MI_SYS_BUG_ON(1076, start_addr&~PAGE_MASK || length&~PAGE_MASK);

            sg_set_page(sg_table->sgl, pfn_to_page(__phys_to_pfn(start_addr)), PAGE_ALIGN(length), 0);
        }

        ret = mi_sys_buf_mgr_vmap_kern(sg_table, &kern_vmap_ptr, 0);
        if (ret)
        {
            DBG_ERR(1084, " fail\n");
            return NULL;
        }
        pst_mma_allocation->kern_vmap_ptr[u8FrameCnt] = (long unsigned int)kern_vmap_ptr;
        MI_SYS_BUG_ON(1089, !kern_vmap_ptr);
        sg_free_table(sg_table);
        u8FrameCnt++;
    } while (u8FrameCnt < pst_mma_allocation->bufCnt);

    CamOsMemRelease(sg_table);

    if (u8FrameCnt == 1)
        return (void *)pst_mma_allocation->kern_vmap_ptr[0];

    return (void *)pst_mma_allocation->kern_vmap_ptr;
}

void *mi_sys_mma_allocation_vmap_kern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    mi_sys_mma_buf_allocation_t *pst_mma_allocation;

    MI_SYS_BUG_ON(1103, !pstAllocation);
    pst_mma_allocation = CAM_OS_CONTAINER_OF(pstAllocation, mi_sys_mma_buf_allocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(1105, !pst_mma_allocation->pstMMAAllocator ||pst_mma_allocation->pstMMAAllocator->u32MagicNumber !=__MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    return mi_sys_mma_allocator_vmap_kern(pst_mma_allocation->pstMMAAllocator, pst_mma_allocation);
}

void mi_sys_mma_allocation_vunmap_kern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_BUG_ON(1111, !pstAllocation);
    MI_SYS_BUG_ON(1112, pstAllocation->ops.vunmap_kern != mma_allocation_ops.vunmap_kern);
}

static inline void *mi_sys_mma_allocator_vmap_kern_offset_length(mi_sys_mma_allocator_t *pst_mma_allocator, MI_U32 offset, MI_U32 length)
{
    struct sg_table *sg_table;
    int ret;
    long long unsigned int start_addr;
    void *kern_vmap_ptr;

    MI_SYS_BUG_ON(1125, !pst_mma_allocator);

    sg_table = CamOsMemAlloc(sizeof(struct sg_table));
    if (!sg_table)
    {
        DBG_ERR(1129, " fail\n");
        return NULL;
    }

    ret = sg_alloc_table(sg_table, 1, GFP_KERNEL);
    if (ret)
    {
        DBG_ERR(1136, " fail\n");
        CamOsMemRelease(sg_table);
        return NULL;
    }

    start_addr = pst_mma_allocator->heap_base_cpu_bus_addr + offset;
    MI_SYS_BUG_ON(1143, start_addr&~PAGE_MASK || length&~PAGE_MASK);
    sg_set_page(sg_table->sgl, pfn_to_page(__phys_to_pfn(start_addr)), PAGE_ALIGN(length), 0);

    ret = mi_sys_buf_mgr_vmap_kern(sg_table, &kern_vmap_ptr, 0);
    sg_free_table(sg_table);
    CamOsMemRelease(sg_table);
    if (ret)
    {
        DBG_ERR(1152, " fail\n");
        return NULL;
    }
    MI_SYS_BUG_ON(1155, !kern_vmap_ptr);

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

    MI_SYS_BUG_ON(1172, !pst_mma_allocator);

    handle.OnPrintOut(handle, "%30s%30llx%30lx%30lx\n", pst_mma_allocator->heap_name,
                      pst_mma_allocator->heap_base_cpu_bus_addr, pst_mma_allocator->length,
                      pst_mma_allocator->length + pst_mma_allocator->chunk_mgr.avail - pst_mma_allocator->chunk_mgr.length);

    CamOsTsemDown(&pst_mma_allocator->semlock);
    dump_chunk_mgr(handle, &pst_mma_allocator->chunk_mgr);
    CAM_OS_LIST_FOR_EACH(pos, &pst_mma_allocator->chunk_mgr.children_list)
    {
        pstChunkMgr = CAM_OS_LIST_ENTRY(pos, mi_sys_chunk_mgr_t, children_list);
        MI_SYS_CHECK_MAGIC(1185, pstChunkMgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MGR_MAGIC_NUM__);
        MI_SYS_BUG_ON(1186, pstChunkMgr->length <= 0);
        dump_chunk_mgr(handle, pstChunkMgr);
    }

    CamOsTsemUp(&pst_mma_allocator->semlock);

    return MI_SUCCESS;
}

MI_S32 mi_sys_mma_allocator_proc_dump_attr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    mi_sys_mma_allocator_t *target_pst_mma_allocator = (mi_sys_mma_allocator_t *)private;
    mi_sys_mma_allocator_t *pst_mma_allocator, *tmpPst_mma_allocator;
    struct CamOsListHead_t *pos, *pos_ch;

    CamOsTsemDown(&g_mma_list_semlock);
    handle.OnPrintOut(handle, "%30s%30s%30s%30s\n", "mma heap name", "heap_base_cpu_bus_addr", "length", "chunk_mgr_avail");

    CAM_OS_LIST_FOR_EACH(pos, &g_mma_heap_list)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        MI_SYS_BUG_ON(1207, !pst_mma_allocator);
        if (pst_mma_allocator == target_pst_mma_allocator)
        {
            _mi_sys_mma_allocator_proc_dump_info(handle, pst_mma_allocator);

            CAM_OS_LIST_FOR_EACH(pos_ch, &pst_mma_allocator->children_list)
            {
                tmpPst_mma_allocator = CAM_OS_LIST_ENTRY(pos_ch, mi_sys_mma_allocator_t, list);

                _mi_sys_mma_allocator_proc_dump_info(handle, tmpPst_mma_allocator);
            }

            break;
        }
    }

    CamOsTsemUp(&g_mma_list_semlock);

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
        DBG_ERR(1244, "invalid offset or length,offset=%u,length=%u   max_offset=%u\n", cmd_info->offset,
                cmd_info->length, pst_mma_allocator->length);
        return MI_ERR_SYS_FAILED;
    }

    if ((pst_mma_allocator->heap_base_cpu_bus_addr + target_offset) & ~PAGE_MASK
        || target_length & ~PAGE_MASK)
    {
        DBG_ERR(1251, "fail,error!Not allowed vmap kern,both start addr 0x%llx and length  %x should  be  0x%xBytes aligned!!!\n",
                pst_mma_allocator->heap_base_cpu_bus_addr + cmd_info->offset, cmd_info->length, PAGE_SIZE);
        return MI_ERR_SYS_FAILED;
    }

    if (cmd_info->dir_name[cmd_info->dir_size - 1] == '/')
        sprintf((char *)cmd_info->dir_name + cmd_info->dir_size, "mma__%s__%u__%u.bin", pst_mma_allocator->heap_name,
                target_offset, target_length);
    else
        sprintf((char *)cmd_info->dir_name + cmd_info->dir_size, "/mma__%s__%u__%u.bin", pst_mma_allocator->heap_name,
                target_offset, target_length);

    CamOsPrintf("%s %d  dir_and_file_name  is %s\n", __FUNCTION__, 1264, cmd_info->dir_name);

    old_fs = get_fs();
    set_fs(KERNEL_DS);
    fp = filp_open((char *)cmd_info->dir_name, O_WRONLY | O_CREAT | O_TRUNC, 0777);
    if (IS_ERR(fp))
    {
        DBG_ERR(1271, "filp_open fail   PTR_ERR_fp = %d\n", PTR_ERR(fp));
        set_fs(old_fs);
        return MI_ERR_SYS_FAILED;
    }

    CamOsTsemDown(&pst_mma_allocator->semlock);
    CamOsTsemDown(&pst_mma_allocator->chunk_mgr.semlock);

    pVirAddr = mi_sys_mma_allocator_vmap_kern_offset_length(pst_mma_allocator, cmd_info->offset, cmd_info->length);
    if (!pVirAddr)
    {
        DBG_ERR(1282, "mi_sys_mma_allocator_vmap_kern_offset_length fail\n");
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
                    DBG_ERR(1313, "vfs_write fail\n");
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
                    DBG_ERR(1331, "vfs_write fail\n");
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
    DBG_ERR(1353, "error,fail,should not return from here\n");

    return MI_ERR_SYS_FAILED;
}

static int mma_heap_info_show(struct seq_file *m, void *v)
{
    int len = 0;
    mi_sys_mma_allocator_t *pmma_allocator;
    struct CamOsListHead_t *pos;

    CamOsTsemDown(&g_mma_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mma_heap_list)
    {
        pmma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        MI_SYS_BUG_ON(1395, !pmma_allocator);

        seq_printf(m, "mma heap name=%s   heap_base_cpu_bus_addr=0x%llx    length=0x%lx\n", pmma_allocator->heap_name,
                   pmma_allocator->heap_base_cpu_bus_addr, pmma_allocator->length);
    }
    CamOsTsemUp(&g_mma_list_semlock);

    return len;
}

int mma_heap_info_open(struct inode *inode, struct file *file)
{
    return single_open(file, mma_heap_info_show, NULL);
}
