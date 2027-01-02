#include "cam_os_wrapper.h"
#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_impl.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "mi_sys_proc.h"
#include "hal_common/hashtable.h"
#include "hal_common/hal_cmdq_reg.h"
#include "hal_common/hal_cmdq_misc.h"
#include "hal_common/drvcmdq_stat.h"
#include "mi_sys_common_param.h"
#include "mi_sys_vma.h"
#include "mi_sys_mma.h"
#include "mi_sys_local.h"
#include "drv_miu.h"

#define MI_SYS_BUS_ALIGN_MASK 0x3fUL
#define MI_SYS_IMI_ALIGN_SIZE 0x100
#define MI_SYS_MMU_PAGE_SHIFT (15 + g_u16PageMode)
#define MI_SYS_MMU_PAGE_SIZE  (0x8000 << g_u16PageMode)
#define MMU_ENTRY_MAX_NUM     0x1000

#define MI_SYS_MMU_DEBUG_ALIGN(size)                                                              \
    (((size) + gstMiSysModParam.g_memAllocAlignSize - 1) / gstMiSysModParam.g_memAllocAlignSize \
     * gstMiSysModParam.g_memAllocAlignSize)

#define MI_SYS_HEAP_NAME_LEN(a, b) (CamOsStrlen(a) >= CamOsStrlen(b) ? CamOsStrlen(a) : CamOsStrlen(b))


extern phys_addr_t lx_mem_size;
extern phys_addr_t lx_mem2_size;
extern phys_addr_t lx_mem3_size;

MI_SYS_BufferAllocation_t *MI_SYS_Mma_AllocatorAlloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_AllocInfo_t *pstAllocInfo);
int                        MI_SYS_Mma_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig);
MI_S32                     MI_SYS_Mma_AllocatorOnRelease(mi_sys_Allocator_t *pstAllocator);
void                       MI_SYS_Mma_AllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation);
void *                     MI_SYS_Mma_AllocationMapUser(MI_SYS_BufferAllocation_t *pstAllocation);
void                       MI_SYS_Mma_AllocationUnmapUser(MI_SYS_BufferAllocation_t *pstAllocation);
void *                     MI_SYS_Mma_AllocationVmapKern(MI_SYS_BufferAllocation_t *pstAllocation);
void                       MI_SYS_Mma_AllocationVunmapKern(MI_SYS_BufferAllocation_t *pstAllocation);

MI_U16 g_u16PageMode;

static MI_SYS_Mma_Allocator_t *gp_stMmaAllocator;

MI_U32 g_mmu_entry_real_num;

MI_SYS_Chunk_Mgr_t *gp_miSysPstChunkMgr;

MI_BOOL g_bEnableMmuCbBugOn;

CamOsTsem_t     g_miSysMmaHeapPhyHashSemalock;
CamOsMemCache_t g_miSysMmaAllocationCachep;

static struct CamOsHListHead_t g_mi_sys_mma_heap_phy_hash[256];

MI_BOOL g_mmuMmaEnable;
short unsigned int *gp_kernelProtectClientId;

struct CamOsListHead_t g_mmaHeapList = CAM_OS_LIST_HEAD_INIT(g_mmaHeapList);

MI_BOOL g_bHwSupportMmu = TRUE;

void MI_SYS_Mma_CheckMmuListCoherence(MI_SYS_Mma_Allocator_t *pst_mma_allocator)
{
    int                      i;
    int                      count = 0, count1 = 0;
    MI_SYS_Mma_MmuPaSlice_t *pstMMUPASlice;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstMMUPASlice, &pst_mma_allocator->pstMmaMmuInfo->free_mmu_pa_slice_list, list)
    {
        count++;
        MI_SYS_BUG_ON(84, pstMMUPASlice->current_mmu_index != -1);
    }
    MI_SYS_BUG_ON(86, count != pst_mma_allocator->pstMmaMmuInfo->free_list_length);

    for (i = 0; i < pst_mma_allocator->pstMmaMmuInfo->real_entry_num; i++)
    {
        if (pst_mma_allocator->pstMmaMmuInfo->pstmmu_pa_slices[i].current_mmu_index >= 0)
        {
            MI_SYS_BUG_ON(92, pst_mma_allocator->pstMmaMmuInfo->pstmmu_pa_slices[i].current_mmu_index >= g_mmu_entry_real_num);
            MI_SYS_BUG_ON(93, &pst_mma_allocator->pstMmaMmuInfo->pstmmu_pa_slices[i]
                                  != pst_mma_allocator->pstMmaMmuInfo->ppstmmu_va2pa_map[pst_mma_allocator->pstMmaMmuInfo->pstmmu_pa_slices[i].current_mmu_index]);
            count1++;
        }
    }

    MI_SYS_BUG_ON(99, count + count1 != pst_mma_allocator->pstMmaMmuInfo->real_entry_num);
}

buf_allocator_ops_t g_mmaAllocatorOps = {
    .OnRef          = generic_allocator_on_ref,
    .OnUnref        = generic_allocator_on_unref,
    .OnRelease      = MI_SYS_Mma_AllocatorOnRelease,
    .alloc          = MI_SYS_Mma_AllocatorAlloc,
    .suit_bufconfig = MI_SYS_Mma_AllocatorSuitBufconfig,
};

buf_allocation_ops_t g_mmaAllocationOps = {
    .OnRef       = generic_allocation_on_ref,
    .OnUnref     = generic_allocation_on_unref,
    .OnRelease   = MI_SYS_Mma_AllocationOnRelease,
    .map_user    = MI_SYS_Mma_AllocationMapUser,
    .unmap_user  = MI_SYS_Mma_AllocationUnmapUser,
    .vmap_kern   = MI_SYS_Mma_AllocationVmapKern,
    .vunmap_kern = MI_SYS_Mma_AllocationVunmapKern,
};

MI_BOOL MI_SYS_Mma_IsEnableMMU(void)
{
    return g_bHwSupportMmu && gstMiSysModParam.bEnableMmu;
}

static MI_U16 MI_SYS_Mma_ConfigPageMode(MI_U32 u32Length, int entrySize, MI_U64 u64Size)
{
    MI_U16 u16PageMode = 3;

    if (entrySize > 0 && entrySize * 1024 == 0x100000)
    {
        return 3;
    }
    if (u64Size <= 0x80000000ULL)
    {
        u16PageMode = 2;
    }
    if (entrySize > 0 && entrySize * 1024 == 0x80000)
    {
        return u16PageMode;
    }
    if (u64Size <= 0x40000000)
    {
        u16PageMode = 1;
    }
    if (entrySize > 0 && entrySize * 1024 == 0x40000 && u32Length < 0x40000000)
    {
        return 1;
    }
    if (u64Size <= 0x10000000)
    {
        u16PageMode = 1;
    }
    else if (u64Size <= 0x20000000)
    {
        u16PageMode = 2;
    }
    if (entrySize > 0 && entrySize * 1024 == 0x20000 && u32Length < 0x20000000)
    {
        return 2;
    }
    if (u64Size <= 0x8000000)
    {
        u16PageMode = 0;
    }
    if (entrySize > 0 && entrySize * 1024 == 0x8000 && u32Length < 0x8000000)
    {
        u16PageMode = 0;
    }
    return u16PageMode;
}

MI_SYS_Mma_Allocator_t *MI_SYS_Mma_GetMainMmuAllocator(void)
{
    return gp_stMmaAllocator;
}

static MI_S32 _MI_SYS_Mma_MapVpaToPa(MI_PHY VpaAddr, MI_U32 u32Size)
{
    MI_U32                   i;
    int                      count = 0;
    MI_U32                   u32PageSize = MI_SYS_MMU_PAGE_SIZE;
    MI_U32                   u32Offset;
    MI_U32                   mmuEntryBegidx;
    MI_U32                   mmuEntryEndidx;
    MI_SYS_Mma_MmuInfo_t *   pstMmaMmuInfo;
    MI_SYS_Mma_MmuPaSlice_t *pstMMUPASlice;

    u32Offset      = (MI_U32)VpaAddr - (MI_U32)gp_stMmaAllocator->mmu_start_addr;
    mmuEntryBegidx = u32Offset / u32PageSize;
    mmuEntryEndidx = (u32Offset + u32Size) / u32PageSize;
    DBG_INFO(231, "Map Entry[%ld,%ld] addr[0x%llx, 0x%llx]", (long)mmuEntryBegidx, (long)mmuEntryEndidx, VpaAddr, VpaAddr + u32Size);
    if (!((u32Offset + u32Size) & (u32PageSize - 1)))
    {
        mmuEntryEndidx--;
    }

    for (i = mmuEntryBegidx; i <= mmuEntryEndidx; i++)
    {
        if (!CamOsAtomicRead(&gp_stMmaAllocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt[i]))
        {
            count++;
        }
    }
    pstMmaMmuInfo = gp_stMmaAllocator->pstMmaMmuInfo;
    if (pstMmaMmuInfo->free_list_length < count)
    {
        DBG_ERR(248, "PA Slice count %d less than require count %d", gp_stMmaAllocator->pstMmaMmuInfo->free_list_length, count);
        return MI_ERR_SYS_FAILED;
    }

    for (i = mmuEntryBegidx; i <= mmuEntryEndidx; i++)
    {
        if (!CamOsAtomicRead(&gp_stMmaAllocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt[i]))
        {
            MI_SYS_BUG_ON(259, CAM_OS_LIST_EMPTY(&pstMmaMmuInfo->free_mmu_pa_slice_list));
            pstMMUPASlice = CAM_OS_LIST_FIRST_ENTRY(&pstMmaMmuInfo->free_mmu_pa_slice_list, MI_SYS_Mma_MmuPaSlice_t, list);
            CAM_OS_LIST_DEL(&pstMMUPASlice->list);
            gp_stMmaAllocator->pstMmaMmuInfo->free_list_length--;
            MI_SYS_BUG_ON(264, pstMMUPASlice < &gp_stMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices[0]
                                   || pstMMUPASlice >= &gp_stMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices[g_mmu_entry_real_num]
                                   || pstMMUPASlice->current_mmu_index >= 0);
            pstMMUPASlice->current_mmu_index = i;
            sstar_miu_mmu_map_entry(i, (pstMMUPASlice->phy_addr >> MI_SYS_MMU_PAGE_SHIFT) & (MMU_ENTRY_MAX_NUM - 1));
            gp_stMmaAllocator->pstMmaMmuInfo->ppstmmu_va2pa_map[i] = pstMMUPASlice;
        }
    }

    for (i = mmuEntryBegidx; i <= mmuEntryEndidx; i++)
    {
        CamOsAtomicIncReturn(&gp_stMmaAllocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt[i]);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Mma_UnMapVpaToPa(MI_PHY VpaAddr, MI_U32 u32Size)
{
    MI_U32                   i;
    int                      refCnt;
    MI_U32                   u32PageSize = MI_SYS_MMU_PAGE_SIZE;
    MI_U32                   u32Offset;
    MI_U32                   mmuEntryBegidx;
    MI_U32                   mmuEntryEndidx;
    MI_SYS_Mma_MmuInfo_t *   pstMmaMmuInfo;
    MI_SYS_Mma_MmuPaSlice_t *pstMMUPASlice;

    u32Offset      = (MI_U32)VpaAddr - (MI_U32)gp_stMmaAllocator->mmu_start_addr;
    mmuEntryBegidx = u32Offset / u32PageSize;
    mmuEntryEndidx = (u32Offset + u32Size) / u32PageSize;
    if (!((u32Offset + u32Size) & (u32PageSize - 1)))
    {
        mmuEntryEndidx--;
    }

    for (i = mmuEntryBegidx; i <= mmuEntryEndidx; i++)
    {
        pstMmaMmuInfo = gp_stMmaAllocator->pstMmaMmuInfo;
        refCnt        = CamOsAtomicDecReturn(&pstMmaMmuInfo->pstmmu_va_entry_refcnt[i]);
        MI_SYS_BUG_ON(304, refCnt < 0);
        if (refCnt == 0)
        {
            pstMMUPASlice = pstMmaMmuInfo->ppstmmu_va2pa_map[i];
            MI_SYS_BUG_ON(308, !pstMMUPASlice || pstMMUPASlice->current_mmu_index != i);
            sstar_miu_mmu_unmap_entry(i);
            pstMMUPASlice->current_mmu_index = -1;
            CAM_OS_LIST_ADD(&pstMMUPASlice->list, &pstMmaMmuInfo->free_mmu_pa_slice_list);
            pstMmaMmuInfo->free_list_length++;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Mma_MapVpaToPa(MI_PHY VpaAddr, MI_U32 u32Size)
{
    MI_S32 s32Ret;

    CamOsTsemDown(&gp_stMmaAllocator->semlock);
    s32Ret = _MI_SYS_Mma_MapVpaToPa(VpaAddr, u32Size);
    CamOsTsemUp(&gp_stMmaAllocator->semlock);
    return s32Ret;
}

MI_S32 MI_SYS_Mma_UnMapVpaToPa(MI_PHY VpaAddr, MI_U32 u32Size)
{
    MI_S32 s32Ret;

    CamOsTsemDown(&gp_stMmaAllocator->semlock);
    s32Ret = _MI_SYS_Mma_UnMapVpaToPa(VpaAddr, u32Size);
    CamOsTsemUp(&gp_stMmaAllocator->semlock);
    return s32Ret;
}

void MI_SYS_Mma_MmuCallback(unsigned int status, unsigned short u16PhyAddrEntry, unsigned short u16ClientId, unsigned char u8IsWriteCmd)
{
    char *client_name = sstar_miu_client_id_to_name(u16ClientId, u8IsWriteCmd);

    DBG_WRN(367, "[%s] Status=0x%x, PhyAddr=0x%llx, ClientId=0x%x,Name=%s IsWrite=%d \n\n", __FUNCTION__, status,
            (MI_U64)((MI_U32)u16PhyAddrEntry * MI_SYS_MMU_PAGE_SIZE + MI_SYS_MMU_BASE_ADDR), u16ClientId, client_name, u8IsWriteCmd);
    if (CamOsAtomicRead(&g_stMiSysModRefDbgParam.g_atomMmuPrintLog) && gp_miSysPstChunkMgr)
    {
        if (g_stMiSysModRefDbgParam.MI_SYS_Dump_ChunkMgrPrintk)
        {
            g_stMiSysModRefDbgParam.MI_SYS_Dump_ChunkMgrPrintk(gp_miSysPstChunkMgr);
        }
    }
    MI_SYS_BUG_ON(381, g_bEnableMmuCbBugOn);
}

MI_U64 MI_SYS_Mma_MmapTotalSize(void)
{
    MI_U64 u64RetTotalSize;

    u64RetTotalSize = (lx_mem_size == 0xffffffff ? 0 : lx_mem_size);
    u64RetTotalSize += (lx_mem2_size == 0xffffffff ? 0 : lx_mem2_size);
    u64RetTotalSize += (lx_mem3_size == 0xffffffff ? 0 : lx_mem3_size);
    DBG_INFO(394, "u64RetTotalSize = %llx\n", u64RetTotalSize);

    return u64RetTotalSize;
}

MI_SYS_Mma_Allocator_t *MI_SYS_Mma_AllocatorCreate(const char *mma_heap_name, long long unsigned int cpu_bus_addr, long unsigned int length)
{
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;
    MI_SYS_Mma_Allocator_t *tmpPstMmaAllocator;
    MI_SYS_Mma_Allocator_t *pstFatherMmaAlloctor = NULL;
    int                     ret;
    struct CamOsListHead_t *pos;
    long unsigned int       realChunkSize = length;

    MI_SYS_BUG_ON(420, cpu_bus_addr & MI_SYS_BUS_ALIGN_MASK);
    MI_SYS_BUG_ON(421, !length);
    DBG_INFO(423, "[%s] mmu start addr: 0x%llx gMmuStartPfn:%d\n", __FUNCTION__, MI_SYS_MMU_BASE_ADDR,
             gstMiSysModParam.gMmuStartPfn);
    if (!CamOsStrncmp("imi_mma_heap", mma_heap_name, CamOsStrlen(mma_heap_name)))
    {
        MI_SYS_BUG_ON(426, length & (MI_SYS_IMI_ALIGN_SIZE - 1));
    }
    else
    {
        MI_SYS_BUG_ON(430, length & 0xfff);
    }

    CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
    {
        tmpPstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        if (tmpPstMmaAllocator->heap_name[0] && mma_heap_name)
        {
            if (!CamOsStrncmp(tmpPstMmaAllocator->heap_name, mma_heap_name, CamOsStrlen(mma_heap_name))
                && cpu_bus_addr == tmpPstMmaAllocator->heap_base_cpu_bus_addr && length == tmpPstMmaAllocator->length)
            {
                DBG_ERR(443, "mma heap already exist! mma_heap_name=%s   cpu_bus_addr=0x%llx   length=0x%lx\n", mma_heap_name, cpu_bus_addr, length);
                CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
                return NULL;
            }
            if ((tmpPstMmaAllocator->bEnableMmu && gstMiSysModParam.g_bEnableMmuPool && CamOsStrstr(mma_heap_name, "priMma")
                 && tmpPstMmaAllocator->mmu_start_addr <= CamOsMemPhysToMiu(cpu_bus_addr)
                 && tmpPstMmaAllocator->mmu_start_addr + g_mmu_entry_real_num * MI_SYS_MMU_PAGE_SIZE >= CamOsMemPhysToMiu(cpu_bus_addr) + length)
                || (!tmpPstMmaAllocator->bEnableMmu && CamOsStrstr(mma_heap_name, "priMma")
                    && cpu_bus_addr >= tmpPstMmaAllocator->heap_base_cpu_bus_addr
                    && cpu_bus_addr + length <= tmpPstMmaAllocator->heap_base_cpu_bus_addr + tmpPstMmaAllocator->length))
            {
                pstFatherMmaAlloctor = tmpPstMmaAllocator;
                break;
            }
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);

    pstMmaAllocator = CamOsMemAlloc(sizeof(MI_SYS_Mma_Allocator_t));
    if (!pstMmaAllocator)
    {
        DBG_ERR(476, " fail\n");
        return NULL;
    }
    CamOsMemset(pstMmaAllocator, 0, sizeof(MI_SYS_Mma_Allocator_t));

    if (MI_SYS_Mma_IsEnableMMU() && !g_mmuMmaEnable)
    {
        MI_BOOL bEnable = FALSE;
        MI_U16  nRegion, nReplaceRegion;

        g_u16PageMode = MI_SYS_Mma_ConfigPageMode(length, gstMiSysModParam.entrySize, MI_SYS_Mma_MmapTotalSize());
        if (gstMiSysModParam.g_MmuDebugPageMode)
        {
            g_u16PageMode = gstMiSysModParam.g_MmuDebugPageMode;
        }
        nRegion        = (CamOsMemPhysToMiu(cpu_bus_addr) >> (27 + g_u16PageMode)) & (0x1ff >> g_u16PageMode);
        nReplaceRegion = (MI_SYS_MMU_BASE_ADDR >> (27 + g_u16PageMode)) & (0x1ff >> g_u16PageMode);
        if (nRegion < nReplaceRegion
            && (MI_S64)(nRegion + 1) * MI_SYS_MMU_PAGE_SIZE * MMU_ENTRY_MAX_NUM >= CamOsMemPhysToMiu(cpu_bus_addr) + length)
        {
            bEnable = TRUE;
        }
        else if (mma_heap_name)
        {
            CamOsPrintf(KERN_INFO "The address range of %s is arcross MIU REGUIN(nRegion:%d).\n start cpu bus addr:0x%llx, length:0x%lx.\n",
                        mma_heap_name, nRegion, CamOsMemPhysToMiu(cpu_bus_addr), length);
        }
        else
        {
            CamOsPrintf(KERN_INFO "The address range of mma_heap_name0 is arcross MIU REGUIN(nRegion:%d).\n start cpu bus addr:0x%llx, length:0x%lx.\n",
                        nRegion, CamOsMemPhysToMiu(cpu_bus_addr), length);
        }

        if ((!mma_heap_name || !CamOsStrncmp("mma_heap_name", mma_heap_name, CamOsStrlen("mma_heap_name"))) && bEnable)
        {
            int    i;
            MI_U64 mmu_vpa_length;

            length = ((cpu_bus_addr + length) / MI_SYS_MMU_PAGE_SIZE) * MI_SYS_MMU_PAGE_SIZE
                     - ((cpu_bus_addr + (MI_SYS_MMU_PAGE_SIZE - 1)) & ~(MI_SYS_MMU_PAGE_SIZE - 1));
            cpu_bus_addr = (cpu_bus_addr + (MI_SYS_MMU_PAGE_SIZE - 1)) & ~(MI_SYS_MMU_PAGE_SIZE - 1);

            if (CamOsStrlen(gstMiSysModParam.mmu_vpa_length) > 0
                && (mmu_vpa_length = CamOsStrtoull(gstMiSysModParam.mmu_vpa_length, NULL, 0)) > length)
            {
                g_mmu_entry_real_num = mmu_vpa_length / MI_SYS_MMU_PAGE_SIZE;
            }
            else
            {
                g_mmu_entry_real_num = (length >> MI_SYS_MMU_PAGE_SHIFT) * 2;
            }
            if (g_mmu_entry_real_num > MMU_ENTRY_MAX_NUM)
            {
                g_mmu_entry_real_num = MMU_ENTRY_MAX_NUM;
            }

            MI_SYS_BUG_ON(538, sstar_miu_mmu_reset());
            if (sstar_miu_mmu_set_page_size(g_u16PageMode))
            {
                DBG_ERR(543, "Can not set PageMode(%d).\n", g_u16PageMode);
                MI_SYS_BUG(544);
            }
            else
            {
                CamOsPrintf(KERN_NOTICE "success to set g_u16PageMode(%d) getPageSize(0x%x) PageSize(0x%x).\n", g_u16PageMode,
                            sstar_miu_mmu_get_page_size(), MI_SYS_MMU_PAGE_SIZE);
            }
            if (sstar_miu_mmu_set_region(nReplaceRegion, nRegion))
            {
                DBG_ERR(554, "fail to set region(%d, %d).\n", nReplaceRegion, nRegion);
                nReplaceRegion = nRegion;
                MI_SYS_BUG_ON(556, sstar_miu_mmu_set_region(nReplaceRegion, nRegion));
            }
            else
            {
                CamOsPrintf(KERN_NOTICE "Map Region vpa(%d), pa(%d).\n", nReplaceRegion, nRegion);
            }
            sstar_mmu_callback_func(MI_SYS_Mma_MmuCallback);
            CamOsAtomicSet(&g_stMiSysModRefDbgParam.g_atomMmuPrintLog, 0);
            g_stMiSysModRefDbgParam.g_u64ModulePrintLog = 0;

            pstMmaAllocator->bEnableMmu    = TRUE;
            pstMmaAllocator->pstMmaMmuInfo = CamOsMemAlloc(sizeof(MI_SYS_Mma_MmuInfo_t));
            if (!pstMmaAllocator->pstMmaMmuInfo)
            {
                CamOsMemRelease(pstMmaAllocator);
                DBG_ERR(574, " fail\n");
                return NULL;
            }
            CamOsMemset(pstMmaAllocator->pstMmaMmuInfo, 0, sizeof(MI_SYS_Mma_MmuInfo_t));
            pstMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices       = CamOsMemAlloc(g_mmu_entry_real_num * sizeof(MI_SYS_Mma_MmuPaSlice_t));
            pstMmaAllocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt = CamOsMemAlloc(g_mmu_entry_real_num * sizeof(CamOsAtomic_t));
            pstMmaAllocator->pstMmaMmuInfo->ppstmmu_va2pa_map      = CamOsMemAlloc(g_mmu_entry_real_num * sizeof(MI_SYS_Mma_MmuPaSlice_t *));
            CamOsMemset(pstMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices, 0, g_mmu_entry_real_num * sizeof(MI_SYS_Mma_MmuPaSlice_t));
            CamOsMemset(pstMmaAllocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt, 0, g_mmu_entry_real_num * sizeof(CamOsAtomic_t));
            CamOsMemset(pstMmaAllocator->pstMmaMmuInfo->ppstmmu_va2pa_map, 0, g_mmu_entry_real_num * sizeof(MI_SYS_Mma_MmuPaSlice_t *));

            pstMmaAllocator->pstMmaMmuInfo->first_entry    = (CamOsMemPhysToMiu(cpu_bus_addr) >> MI_SYS_MMU_PAGE_SHIFT) & (MMU_ENTRY_MAX_NUM - 1);
            pstMmaAllocator->pstMmaMmuInfo->real_entry_num = length >> MI_SYS_MMU_PAGE_SHIFT;
            if (pstMmaAllocator->pstMmaMmuInfo->first_entry + pstMmaAllocator->pstMmaMmuInfo->real_entry_num == MMU_ENTRY_MAX_NUM)
            {
                pstMmaAllocator->pstMmaMmuInfo->real_entry_num--;
            }
            CAM_OS_INIT_LIST_HEAD(&pstMmaAllocator->pstMmaMmuInfo->free_mmu_pa_slice_list);
            pstMmaAllocator->mmu_start_addr = (MI_S64)MI_SYS_MMU_PAGE_SIZE * nReplaceRegion * MMU_ENTRY_MAX_NUM;
            MI_SYS_BUG_ON(599, pstMmaAllocator->pstMmaMmuInfo->first_entry + pstMmaAllocator->pstMmaMmuInfo->real_entry_num > MMU_ENTRY_MAX_NUM);

            for (i = 0; i < g_mmu_entry_real_num; i++)
            {
                CamOsAtomicSet(&pstMmaAllocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt[i], 0);
                pstMmaAllocator->pstMmaMmuInfo->ppstmmu_va2pa_map[i]                  = NULL;
                pstMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices[i].current_mmu_index = -1;
                if (i < pstMmaAllocator->pstMmaMmuInfo->real_entry_num)
                {
                    pstMmaAllocator->pstMmaMmuInfo->free_list_length++;
                    pstMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices[i].phy_addr = CamOsMemPhysToMiu(cpu_bus_addr) + i * MI_SYS_MMU_PAGE_SIZE;
                    CAM_OS_LIST_ADD_TAIL(&pstMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices[i].list, &pstMmaAllocator->pstMmaMmuInfo->free_mmu_pa_slice_list);
                }
                else
                {
                    pstMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices[i].phy_addr = -1;
                    CAM_OS_INIT_LIST_HEAD(&pstMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices[i].list);
                }
            }

            g_mmuMmaEnable = TRUE;
            realChunkSize  = g_mmu_entry_real_num * MI_SYS_MMU_PAGE_SIZE;
            MI_SYS_BUG_ON(625, sstar_miu_mmu_enable(1));
        }
    }

    generic_allocator_init(&pstMmaAllocator->stdAllocator, &g_mmaAllocatorOps);
    pstMmaAllocator->u32MagicNumber         = __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__;
    pstMmaAllocator->heap_base_cpu_bus_addr = cpu_bus_addr;
    pstMmaAllocator->length                 = length;
    pstMmaAllocator->pstFatherMmaAllocator  = pstFatherMmaAlloctor;
    if (pstFatherMmaAlloctor && gp_stMmaAllocator == pstFatherMmaAlloctor)
    {
        pstMmaAllocator->mmu_start_addr = CamOsMemPhysToMiu(cpu_bus_addr);
    }
    CamOsTsemInit(&pstMmaAllocator->semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstMmaAllocator->children_list);

    if (mma_heap_name)
    {
        CamOsStrncpy(pstMmaAllocator->heap_name, mma_heap_name, sizeof(pstMmaAllocator->heap_name));
        pstMmaAllocator->heap_name[sizeof(pstMmaAllocator->heap_name) - 1] = 0;
    }
    else
    {
        pstMmaAllocator->heap_name[0] = 0;
    }

    ret = MI_SYS_Chunk_Init(&pstMmaAllocator->chunk_mgr, realChunkSize);
    if (ret)
    {
        CamOsMemRelease(pstMmaAllocator);
        DBG_ERR(654, "MI_SYS_Chunk_Init fail\n");
        return NULL;
    }

    if (mma_heap_name && !CamOsStrncmp("imi_mma_heap", mma_heap_name, CamOsStrlen(mma_heap_name)))
        pstMmaAllocator->chunk_mgr.u32BaseAlign = MI_SYS_IMI_ALIGN_SIZE;
    else
        pstMmaAllocator->chunk_mgr.u32BaseAlign = gstMiSysModParam.g_memAllocAlignSize;
    if (pstMmaAllocator->bEnableMmu)
    {
        gp_miSysPstChunkMgr                       = &pstMmaAllocator->chunk_mgr;
        gp_stMmaAllocator                         = pstMmaAllocator;
        pstMmaAllocator->bEnableMmuDebug          = gstMiSysModParam.debugMmu;
        pstMmaAllocator->chunk_mgr.phyBaseAddress = pstMmaAllocator->mmu_start_addr;
    }
    else
    {
        pstMmaAllocator->chunk_mgr.phyBaseAddress = CamOsMemPhysToMiu(pstMmaAllocator->heap_base_cpu_bus_addr);
    }
    pstMmaAllocator->stdAllocator.ops->OnRef(&pstMmaAllocator->stdAllocator);

    if (mma_heap_name && !pstFatherMmaAlloctor)
    {
        ret = MI_SYS_Proc_AllocatorCreate((MI_U8 *)mma_heap_name, (void *)pstMmaAllocator, E_ALLOCATOR_PROC_MMA);
        MI_SYS_BUG_ON(683, ret != MI_SUCCESS);
    }
    else
    {
        DBG_INFO(687, "mma_heap_name is NULL,do nothing about proc fs!\n");
    }

    return pstMmaAllocator;
}

MI_S32 MI_SYS_Mma_AllocatorDestory(MI_SYS_Mma_Allocator_t *pst_mma_allocator)
{
    int refCnt;

    MI_SYS_BUG_ON(698, !pst_mma_allocator);
    MI_SYS_BUG_ON(699, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    CAM_OS_LIST_DEL(&pst_mma_allocator->list);
    CAM_OS_INIT_LIST_HEAD(&pst_mma_allocator->list);

    if (pst_mma_allocator->heap_name[0] && !pst_mma_allocator->pstFatherMmaAllocator)
        MI_SYS_Proc_AllocatorRemove((MI_U8 *)pst_mma_allocator->heap_name);

    CamOsTsemDown(&pst_mma_allocator->semlock);
    MI_SYS_Chunk_DeInit(&pst_mma_allocator->chunk_mgr);
    CamOsTsemUp(&pst_mma_allocator->semlock);
    refCnt = CamOsAtomicDecReturn(&pst_mma_allocator->stdAllocator.ref_cnt);
    MI_SYS_BUG_ON(712, refCnt != 0);
    if (pst_mma_allocator->bEnableMmu)
    {
        sstar_miu_mmu_enable(0);
        g_mmuMmaEnable = FALSE;
        CamOsMemRelease(pst_mma_allocator->pstMmaMmuInfo->pstmmu_pa_slices);
        CamOsMemRelease(pst_mma_allocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt);
        CamOsMemRelease(pst_mma_allocator->pstMmaMmuInfo->ppstmmu_va2pa_map);
        CamOsMemRelease(pst_mma_allocator->pstMmaMmuInfo);
    }
    CamOsTsemDeinit(&pst_mma_allocator->semlock);
    CamOsMemRelease(pst_mma_allocator);

    return MI_SUCCESS;
}

void MI_SYS_Mma_AllocatorAssignEarlyInitOps(MI_SYS_Mma_Allocator_t *pstMmaAllocator)
{
}

static void _MI_SYS_Mma_AllocationFreeChunk(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_SYS_Mma_BufAllocation_t *pstMmaAllocation, MI_U8 u8bufcnt, MI_BOOL bChildrenMmaAllocator)
{
    MI_SYS_Chunk_Free(&pst_mma_allocator->chunk_mgr, pstMmaAllocation->offset_in_heap[u8bufcnt]);
    if (pstMmaAllocation->bMmuMap)
    {
        if (!bChildrenMmaAllocator)
        {
            _MI_SYS_Mma_UnMapVpaToPa((MI_PHY)pstMmaAllocation->offset_in_heap[u8bufcnt] + gp_stMmaAllocator->mmu_start_addr, pstMmaAllocation->length[u8bufcnt]);
        }
        else
        {
            _MI_SYS_Mma_UnMapVpaToPa((MI_PHY)pstMmaAllocation->offset_in_heap[u8bufcnt] + CamOsMemPhysToMiu(pst_mma_allocator->heap_base_cpu_bus_addr),
                                     pstMmaAllocation->length[u8bufcnt]);
        }
    }
}

static void _MI_SYS_Mma_AllocatorFreeAllocation(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_SYS_Mma_BufAllocation_t *pstMmaAllocation)
{
    int   ret;
    MI_U8 u8bufcnt = 0;
    MI_BOOL bChildrenMmaAllocator = FALSE;

    MI_SYS_BUG_ON(758, !pst_mma_allocator);
    MI_SYS_BUG_ON(759, !pstMmaAllocation);
    MI_SYS_BUG_ON(760, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    if (pst_mma_allocator->pstFatherMmaAllocator && pst_mma_allocator->pstFatherMmaAllocator == gp_stMmaAllocator)
    {
        bChildrenMmaAllocator = TRUE;
    }

    do
    {
        ret = MI_SYS_Vma_UserUnmap((void *)(pstMmaAllocation + u8bufcnt), TRUE);
        if (ret)
        {
            DBG_INFO(772, "%s %d\n", __FUNCTION__, 772);
        }
        if (pstMmaAllocation->kern_vmap_ptr[u8bufcnt])
            MI_SYS_Vma_VunmapKern((void *)pstMmaAllocation->kern_vmap_ptr[u8bufcnt]);

        if (bChildrenMmaAllocator)
        {
            CamOsTsemDown(&gp_stMmaAllocator->semlock);
        }
        else
        {
            CamOsTsemDown(&pst_mma_allocator->semlock);
        }
        _MI_SYS_Mma_AllocationFreeChunk(pst_mma_allocator, pstMmaAllocation, u8bufcnt, bChildrenMmaAllocator);
        if (bChildrenMmaAllocator)
        {
            CamOsTsemUp(&gp_stMmaAllocator->semlock);
        }
        else
        {
            CamOsTsemUp(&pst_mma_allocator->semlock);
        }
        u8bufcnt++;
    } while (u8bufcnt < pstMmaAllocation->bufCnt);

    CamOsTsemDown(&g_miSysMmaHeapPhyHashSemalock);
    CAM_OS_HASH_DEL(&pstMmaAllocation->hentry);
    CamOsTsemUp(&g_miSysMmaHeapPhyHashSemalock);

    CamOsMemCacheFree(&g_miSysMmaAllocationCachep, pstMmaAllocation);

    pst_mma_allocator->stdAllocator.ops->OnUnref(&pst_mma_allocator->stdAllocator);
}

MI_SYS_BufferAllocation_t *MI_SYS_Mma_FindAllocationByPa(MI_PHY phy_addr)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;
    long long unsigned int      cpuBusAddr = CamOsMemMiuToPhys(phy_addr);
    MI_U8                       u8bufcnt;

    CamOsTsemDown(&g_miSysMmaHeapPhyHashSemalock);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_mma_heap_phy_hash, pstMmaAllocation, hentry, phy_addr)
    {
        for (u8bufcnt = 0; u8bufcnt < pstMmaAllocation->bufCnt; u8bufcnt++)
        {
            if ((pstMmaAllocation->stdBufAllocation.bMmuAddr
                     ? pstMmaAllocation->offset_in_heap[u8bufcnt] + pstMmaAllocation->pstMMAAllocator->mmu_start_addr == phy_addr
                     : pstMmaAllocation->offset_in_heap[u8bufcnt] + pstMmaAllocation->pstMMAAllocator->heap_base_cpu_bus_addr == cpuBusAddr)
                || (pstMmaAllocation->pstMMAAllocator->bEnableMmuDebug
                    && pstMmaAllocation->offset_in_heap[u8bufcnt] + pstMmaAllocation->pstMMAAllocator->mmu_start_addr + pstMmaAllocation->length[u8bufcnt]
                               - MI_SYS_MMU_DEBUG_ALIGN(pstMmaAllocation->real_size[u8bufcnt])
                           == phy_addr))
            {
                CamOsTsemUp(&g_miSysMmaHeapPhyHashSemalock);
                return &pstMmaAllocation->stdBufAllocation;
            }
        }
    }
    CamOsTsemUp(&g_miSysMmaHeapPhyHashSemalock);

    return NULL;
}

MI_SYS_Mma_Allocator_t *MI_SYS_Mma_FindAllocatorByPa(MI_PHY phy_addr, MI_BOOL bVpa)
{
    struct CamOsListHead_t *pos;
    MI_SYS_Mma_Allocator_t *pstAllocator = NULL;
    MI_BOOL                 bFind        = FALSE;
    MI_PHY                  phyStart;
    MI_PHY                  phyEnd;

    CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
    {
        pstAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(872, pstAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        if (!pstAllocator->bEnableMmu && bVpa)
        {
            DBG_INFO(880, "\n");
            continue;
        }
        if (pstAllocator->bEnableMmu && bVpa)
        {
            phyStart = pstAllocator->mmu_start_addr;
            phyEnd   = pstAllocator->mmu_start_addr + ((MI_PHY)pstAllocator->chunk_mgr.offset + pstAllocator->chunk_mgr.length);
            DBG_INFO(887, "\n");
        }
        else
        {
            phyStart = CamOsMemPhysToMiu(pstAllocator->heap_base_cpu_bus_addr);
            phyEnd   = CamOsMemPhysToMiu(pstAllocator->heap_base_cpu_bus_addr + pstAllocator->length);
            DBG_INFO(893, "\n");
        }
        if (phy_addr >= phyStart && phy_addr < phyEnd)
        {
            bFind = TRUE;
            break;
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);

    if (bFind)
    {
        DBG_INFO(907, "bEnableMmu:%d, bVpa:%d, mmu:(%llx, %llx) mma:(%llx, %llx)\n", pstAllocator->bEnableMmu, bVpa, pstAllocator->mmu_start_addr,
                 pstAllocator->mmu_start_addr + ((MI_PHY)pstAllocator->chunk_mgr.offset + pstAllocator->chunk_mgr.length),
                 pstAllocator->heap_base_cpu_bus_addr, pstAllocator->heap_base_cpu_bus_addr + pstAllocator->length);
        DBG_INFO(912, "Find phy_addr:%llx bVpa:%d\n", phy_addr, bVpa);
        return pstAllocator;
    }

    CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
    {
        pstAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(923, pstAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        DBG_WRN(924, "bEnableMmu:%d, bVpa:%d, mmu:(%llx, %llx) mma:(%llx, %llx)\n", pstAllocator->bEnableMmu, bVpa, pstAllocator->mmu_start_addr,
                pstAllocator->mmu_start_addr + ((MI_PHY)pstAllocator->chunk_mgr.offset + pstAllocator->chunk_mgr.length),
                pstAllocator->heap_base_cpu_bus_addr, pstAllocator->heap_base_cpu_bus_addr + pstAllocator->length);
    }
    DBG_WRN(930, "No Find phy_addr:%llx, bVpa:%d\n", phy_addr, bVpa);
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    return NULL;
}

MI_PHY MI_SYS_Mma_Pa2Vpa(MI_PHY phyAddr)
{
    MI_PHY                   MmuPhyAddr = 0;
    MI_PHY                   miuIndex;
    MI_SYS_Mma_MmuPaSlice_t *pastMMUPASlice;
    MI_SYS_Mma_Allocator_t * pstMmaAllocator;
    MI_SYS_Mma_MmuInfo_t *   pstMmaMmuInfo;

    pstMmaAllocator = MI_SYS_Mma_FindAllocatorByPa(phyAddr, FALSE);
    if (!pstMmaAllocator)
    {
        return 0;
    }
    if (!pstMmaAllocator->bEnableMmu)
    {
        return phyAddr;
    }

    CamOsTsemDown(&pstMmaAllocator->semlock);
    pstMmaMmuInfo = pstMmaAllocator->pstMmaMmuInfo;
    MI_SYS_BUG_ON(966, !pstMmaMmuInfo);
    pastMMUPASlice = pstMmaMmuInfo->pstmmu_pa_slices;
    MI_SYS_BUG_ON(969, !pastMMUPASlice);

    miuIndex = (phyAddr - pastMMUPASlice[0].phy_addr) / MI_SYS_MMU_PAGE_SIZE;
    if (pastMMUPASlice[miuIndex].current_mmu_index != -1)
    {
        MmuPhyAddr = phyAddr + pstMmaAllocator->mmu_start_addr + pastMMUPASlice[miuIndex].current_mmu_index * MI_SYS_MMU_PAGE_SIZE
                     - pastMMUPASlice[miuIndex].phy_addr;
    }
    CamOsTsemUp(&pstMmaAllocator->semlock);
    DBG_INFO(982, "miuIndex:%d miuPhyAddr:%llx, MmuPhyAddr:%llx\n", miuIndex, phyAddr, MmuPhyAddr);

    return MmuPhyAddr;
}

MI_S32 MI_SYS_Mma_ExchangeBufInfo(MI_SYS_BufferAllocation_t *pstBufferAllocation, MI_VIRTx2 v2Private)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;
    MI_SYS_Mma_Allocator_t *    pstMmaAllocator;
    MI_U8                       u8bufcnt = 0;

    MI_SYS_BUG_ON(993, !pstBufferAllocation);
    MI_SYS_BUG_ON(994, CamOsAtomicRead(&pstBufferAllocation->ref_cnt));

    pstMmaAllocation = CAM_OS_CONTAINER_OF(pstBufferAllocation, MI_SYS_Mma_BufAllocation_t, stdBufAllocation);
    pstMmaAllocator  = pstMmaAllocation->pstMMAAllocator;

    CamOsTsemDown(&pstMmaAllocator->semlock);
    do
    {
        pstMmaAllocator->chunk_mgr.v2Private = v2Private;
        MI_SYS_Chunk_ExchangeBufinfo(&pstMmaAllocator->chunk_mgr, E_MI_SYS_EXCHANGE_BUFINFO_FOR_PHY,
                                     (void *)pstMmaAllocation->offset_in_heap[u8bufcnt]);
        u8bufcnt++;
    } while (u8bufcnt < pstMmaAllocation->bufCnt);
    CamOsTsemUp(&pstMmaAllocator->semlock);

    return MI_SUCCESS;
}

MI_SYS_BufferAllocation_t *MI_SYS_Mma_AllocatorAlloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig,
                                                     MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;
    MI_SYS_Mma_Allocator_t *    pstMmaAllocator;
    long unsigned int           size, sizeToAlloc;
    long long unsigned int      phyAddr[MI_SYS_MAX_SUB_PLANE_CNT];
    long unsigned int           offsetInHeap;
    MI_SYS_Buf_FrameSpecial_t   stFrameDataInfo[MI_SYS_MAX_SUB_PLANE_CNT];
    MI_U8                       u8FrameCnt = 0;
    int                         i;
    MI_PHY                      phyVpaAddr;
    MI_SYS_AllocInfo_t          stAllocInfo;
    MI_BOOL                     bMmuMap               = TRUE;
    MI_BOOL                     bChildrenMmaAllocator = FALSE;

    MI_SYS_BUG_ON(1030, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(1032, !pstBufConfig);
    MI_SYS_BUG_ON(1034, !pstBufExtraConf);

    CamOsMemset(&stAllocInfo, 0, sizeof(stAllocInfo));
    if (pstAllocInfo)
        stAllocInfo = *pstAllocInfo;
    if (!stAllocInfo.u32Align)
    {
        stAllocInfo.u32Align = gstMiSysModParam.g_memAllocAlignSize;
        stAllocInfo.bTail    = FALSE;
    }

    pstMmaAllocator      = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Mma_Allocator_t, stdAllocator);
    stAllocInfo.u32Align = _MI_SYS_IMPL_Lcm(stAllocInfo.u32Align, pstMmaAllocator->chunk_mgr.u32BaseAlign);

    if (pstMmaAllocator->pstFatherMmaAllocator && pstMmaAllocator->pstFatherMmaAllocator == gp_stMmaAllocator)
    {
        bChildrenMmaAllocator = TRUE;
    }
    if (bChildrenMmaAllocator)
    {
        CamOsTsemDown(&gp_stMmaAllocator->semlock);
    }
    else
    {
        CamOsTsemDown(&pstMmaAllocator->semlock);
    }
    MI_SYS_BUG_ON(1068, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
    if (pstAllocator->v2Private == 1)
    {
        pstMmaAllocator->chunk_mgr.v2Private = 0;
        bMmuMap                              = FALSE;
    }
    else
    {
        pstMmaAllocator->chunk_mgr.v2Private = pstAllocator->v2Private;
    }

    pstMmaAllocation = CamOsMemCacheAlloc(&g_miSysMmaAllocationCachep);
    if (!pstMmaAllocation)
    {
        if (bChildrenMmaAllocator)
        {
            CamOsTsemUp(&gp_stMmaAllocator->semlock);
        }
        else
        {
            CamOsTsemUp(&pstMmaAllocator->semlock);
        }
        DBG_ERR(1091, " fail\n");
        return NULL;
    }
    CamOsMemset(pstMmaAllocation, 0, sizeof(MI_SYS_Mma_BufAllocation_t));

    while (1)
    {
        size = MI_SYS_Buf_MgrGetSize(pstBufConfig, pstBufExtraConf, &stFrameDataInfo[u8FrameCnt], u8FrameCnt);
        if (!size)
        {
            DBG_ERR(1102, " fail\n");
            goto failed;
        }
        if (pstMmaAllocator->bEnableMmuDebug)
        {
            sizeToAlloc = ((size + MI_SYS_MMU_PAGE_SIZE - 1) >> MI_SYS_MMU_PAGE_SHIFT) * MI_SYS_MMU_PAGE_SIZE;
        }
        else
        {
            sizeToAlloc = (size - 1 + stAllocInfo.u32Align) / stAllocInfo.u32Align * stAllocInfo.u32Align;
        }
        pstMmaAllocation->real_size[u8FrameCnt] = size;
        DBG_INFO(1115, "%s %d   sizeToAlloc[%d]=0x%lx\n", __FUNCTION__, 1115, u8FrameCnt, sizeToAlloc);

        if (CamOsStrstr(buf_name, "priMma"))
        {
            stAllocInfo.bTail = TRUE;
            MI_SYS_Chunk_Alloc(&pstMmaAllocator->chunk_mgr, sizeToAlloc, &offsetInHeap, buf_name, &stAllocInfo);
        }
        else
        {
            stAllocInfo.bTail = FALSE;
            MI_SYS_Chunk_Alloc(&pstMmaAllocator->chunk_mgr, pstMmaAllocator->bEnableMmuDebug ? sizeToAlloc + MI_SYS_MMU_PAGE_SIZE : sizeToAlloc,
                               &offsetInHeap, buf_name, &stAllocInfo);
        }
        if (offsetInHeap >= pstMmaAllocator->chunk_mgr.length)
            goto failed;

        pstMmaAllocation->offset_in_heap[u8FrameCnt] = offsetInHeap;
        if (pstMmaAllocator->bEnableMmu || bChildrenMmaAllocator)
        {
            phyVpaAddr = pstMmaAllocator->mmu_start_addr + offsetInHeap;
            if (bMmuMap)
            {
                if (_MI_SYS_Mma_MapVpaToPa(phyVpaAddr, sizeToAlloc))
                {
                    MI_SYS_Chunk_Free(&pstMmaAllocator->chunk_mgr, pstMmaAllocation->offset_in_heap[u8FrameCnt]);
                    CamOsTsemDown(&pstMmaAllocator->chunk_mgr.semlock);
                    if (g_stMiSysModRefDbgParam.MI_SYS_Dump_ChunkMgrPrintk)
                    {
                        g_stMiSysModRefDbgParam.MI_SYS_Dump_ChunkMgrPrintk(&pstMmaAllocator->chunk_mgr);
                    }
                    CamOsTsemUp(&pstMmaAllocator->chunk_mgr.semlock);
                    goto failed;
                }
                pstMmaAllocation->bMmuMap = TRUE;
            }
            if (pstMmaAllocator->bEnableMmuDebug)
            {
                phyVpaAddr = phyVpaAddr + sizeToAlloc - MI_SYS_MMU_DEBUG_ALIGN(size);
            }
            phyAddr[u8FrameCnt]                         = phyVpaAddr;
            pstMmaAllocation->stdBufAllocation.bMmuAddr = TRUE;
        }
        else
        {
            phyAddr[u8FrameCnt]                         = CamOsMemPhysToMiu(pstMmaAllocator->heap_base_cpu_bus_addr + offsetInHeap);
            pstMmaAllocation->stdBufAllocation.bMmuAddr = FALSE;
        }
        pstMmaAllocation->length[u8FrameCnt] = sizeToAlloc;
        u8FrameCnt++;
        if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE && u8FrameCnt < pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum)
            continue;
        break;
    }

    pstMmaAllocation->pstMMAAllocator = pstMmaAllocator;
    pstMmaAllocation->bufCnt          = u8FrameCnt;
    generic_allocation_init(&pstMmaAllocation->stdBufAllocation, &g_mmaAllocationOps);
    MI_SYS_Buf_MgrFillBufinfo(&pstMmaAllocation->stdBufAllocation.stBufInfo, pstBufConfig, stFrameDataInfo, phyAddr, u8FrameCnt);
    if (bChildrenMmaAllocator)
    {
        CamOsTsemUp(&gp_stMmaAllocator->semlock);
    }
    else
    {
        CamOsTsemUp(&pstMmaAllocator->semlock);
    }

    CamOsTsemDown(&g_miSysMmaHeapPhyHashSemalock);
    CAM_OS_HASH_ADD(g_mi_sys_mma_heap_phy_hash, &pstMmaAllocation->hentry, phyAddr[0]);
    CamOsTsemUp(&g_miSysMmaHeapPhyHashSemalock);

    if (pstBufExtraConf->bClearPadding && pstMmaAllocation->stdBufAllocation.stBufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
        MI_SYS_Buf_ClearFramebufPadingArea(&pstMmaAllocation->stdBufAllocation.stBufInfo.stFrameData, &pstBufConfig->stFrameCfg, pstBufExtraConf);
    if (pstBufExtraConf->bClearPadding && pstMmaAllocation->stdBufAllocation.stBufInfo.eBufType == E_MI_SYS_BUFDATA_FBC)
        MI_SYS_Buf_ClearFbcbufPadingArea(&pstMmaAllocation->stdBufAllocation.stBufInfo.stFbcData, &pstBufConfig->stFbcCfg, pstBufExtraConf);

    DBG_INFO(1227, "%s %d  ,  phy_addr=0x%llx\n", __FUNCTION__, 1227, phyAddr[0]);
    pstAllocator->ops->OnRef(pstAllocator);

    return &pstMmaAllocation->stdBufAllocation;

failed:
    for (i = 0; i < u8FrameCnt; i++)
        _MI_SYS_Mma_AllocationFreeChunk(pstMmaAllocator, pstMmaAllocation, i, bChildrenMmaAllocator);
    CamOsMemCacheFree(&g_miSysMmaAllocationCachep, pstMmaAllocation);
    if (bChildrenMmaAllocator)
    {
        CamOsTsemUp(&gp_stMmaAllocator->semlock);
    }
    else
    {
        CamOsTsemUp(&pstMmaAllocator->semlock);
    }

    return NULL;
}

int MI_SYS_Mma_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig)
{
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;

    MI_SYS_BUG_ON(1255, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(1257, !pstBufConfig);
    pstMmaAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Mma_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(1261, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META)
        return (int)0x80000000;

    return 100;
}

MI_S32 MI_SYS_Mma_AllocatorOnRelease(mi_sys_Allocator_t *pstAllocator)
{
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;
    MI_SYS_Mma_Allocator_t *tmpPstMmaAllocator, *tmpPstMmaAllocatorChildren;
    int                     findAllocatorInHeapList = 0;
    struct CamOsListHead_t *pos, *q, *tmpPos, *tmpQ;

    MI_SYS_BUG_ON(1278, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    pstMmaAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Mma_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(1282, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(1283, CamOsAtomicRead(&pstMmaAllocator->stdAllocator.ref_cnt));
    MI_SYS_BUG_ON(1284, CAM_OS_LIST_EMPTY(&pstMmaAllocator->list));

    CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        tmpPstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        if (tmpPstMmaAllocator == pstMmaAllocator)
        {
            CAM_OS_LIST_DEL(&tmpPstMmaAllocator->list);
            CAM_OS_INIT_LIST_HEAD(&tmpPstMmaAllocator->list);
            findAllocatorInHeapList = 1;
        }
        CAM_OS_LIST_FOR_EACH_SAFE(tmpPos, tmpQ, &tmpPstMmaAllocator->children_list)
        {
            tmpPstMmaAllocatorChildren = CAM_OS_LIST_ENTRY(tmpPos, MI_SYS_Mma_Allocator_t, list);
            if (tmpPstMmaAllocatorChildren == pstMmaAllocator)
            {
                CAM_OS_LIST_DEL(&pstMmaAllocator->list);
                CAM_OS_INIT_LIST_HEAD(&pstMmaAllocator->list);
                findAllocatorInHeapList = 1;
                break;
            }
        }
        if (findAllocatorInHeapList)
            break;
    }
    MI_SYS_BUG_ON(1313, !findAllocatorInHeapList);
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);

    CamOsTsemDown(&pstMmaAllocator->semlock);
    if (pstMmaAllocator->heap_name[0] && !pstMmaAllocator->pstFatherMmaAllocator)
        MI_SYS_Proc_AllocatorRemove((MI_U8 *)pstMmaAllocator->heap_name);
    if (pstMmaAllocator->pstFatherMmaAllocator)
        MI_SYS_Mma_Free(CamOsMemPhysToMiu(pstMmaAllocator->heap_base_cpu_bus_addr));
    MI_SYS_Chunk_DeInit(&pstMmaAllocator->chunk_mgr);
    CamOsTsemUp(&pstMmaAllocator->semlock);
    CamOsTsemDeinit(&pstMmaAllocator->semlock);
    CamOsMemRelease(pstMmaAllocator);

    return MI_SUCCESS;
}

void MI_SYS_Mma_AllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;
    MI_SYS_Mma_Allocator_t *    pstMmaAllocator;

    MI_SYS_BUG_ON(1339, !pst_allocation);
    MI_SYS_BUG_ON(1340, CamOsAtomicRead(&pst_allocation->ref_cnt));

    pstMmaAllocation = CAM_OS_CONTAINER_OF(pst_allocation, MI_SYS_Mma_BufAllocation_t, stdBufAllocation);
    pstMmaAllocator  = pstMmaAllocation->pstMMAAllocator;
    MI_SYS_BUG_ON(1346, !pstMmaAllocator || pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    _MI_SYS_Mma_AllocatorFreeAllocation(pstMmaAllocator, pstMmaAllocation);
}

static void *_MI_SYS_Mma_AllocatorMapUsr(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_SYS_Mma_BufAllocation_t *pstMmaAllocation)
{
    int                    ret;
    long long unsigned int cpuBusAddr;
    long unsigned int      length;
    void *                 userMapPtr = NULL;
    MI_U8                  u8FrameCnt = 0;
    int                    i;

    MI_SYS_BUG_ON(1360, !pst_mma_allocator);
    MI_SYS_BUG_ON(1361, !pstMmaAllocation);

    do
    {
        if (pst_mma_allocator->mmu_start_addr)
            cpuBusAddr = CamOsMemMiuToPhys(pst_mma_allocator->mmu_start_addr) + pstMmaAllocation->offset_in_heap[u8FrameCnt];
        else
            cpuBusAddr = pst_mma_allocator->heap_base_cpu_bus_addr + pstMmaAllocation->offset_in_heap[u8FrameCnt];

        if (!CamOsStrncmp(mi_sys_GetPlatformName(), "TIRAMISU", CamOsStrlen("TIRAMISU")) && CamOsMemPhysToMiu(cpuBusAddr) >= MI_SYS_MMU_BASE_ADDR)
            cpuBusAddr = CamOsMemPhysToMiu(cpuBusAddr) + 0x100000000ULL;

        length = pstMmaAllocation->length[u8FrameCnt];
        MI_SYS_BUG_ON(1383, cpuBusAddr & MI_SYS_BUS_ALIGN_MASK || length & MI_SYS_BUS_ALIGN_MASK);

        ret = MI_SYS_Vma_UserMap(cpuBusAddr, length, &userMapPtr, (void *)(pstMmaAllocation + u8FrameCnt), 0);
        if (ret)
        {
            DBG_WRN(1388, "fail,error\n");
            for (i = 0; i < u8FrameCnt; i++)
            {
                MI_SYS_Vma_UserUnmap((void *)(pstMmaAllocation + i), FALSE);
                pstMmaAllocation->user_map_ptr[i] = 0;
            }
            return NULL;
        }
        if (pst_mma_allocator->bEnableMmuDebug)
        {
            userMapPtr = (void *)((unsigned long)userMapPtr + pstMmaAllocation->length[u8FrameCnt] - MI_SYS_MMU_DEBUG_ALIGN(pstMmaAllocation->real_size[u8FrameCnt]));
        }
        pstMmaAllocation->user_map_ptr[u8FrameCnt] = (long unsigned int)userMapPtr;
        u8FrameCnt++;
    } while (u8FrameCnt < pstMmaAllocation->bufCnt);

    return (void *)pstMmaAllocation->user_map_ptr;
}

static void _MI_SYS_Mma_AllocatorUnmapUsr(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_SYS_Mma_BufAllocation_t *pstMmaAllocation)
{
    int i;

    MI_SYS_BUG_ON(1414, !pst_mma_allocator);
    MI_SYS_BUG_ON(1415, !pstMmaAllocation);
    MI_SYS_BUG_ON(1416, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
    for (i = 0; i < pstMmaAllocation->bufCnt; i++)
        MI_SYS_Vma_UserUnmap((void *)(pstMmaAllocation + i), FALSE);
}

void *MI_SYS_Mma_AllocationMapUser(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;

    MI_SYS_BUG_ON(1426, !pstAllocation);
    pstMmaAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Mma_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(1428, !pstMmaAllocation->pstMMAAllocator || pstMmaAllocation->pstMMAAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    return _MI_SYS_Mma_AllocatorMapUsr(pstMmaAllocation->pstMMAAllocator, pstMmaAllocation);
}

void MI_SYS_Mma_AllocationUnmapUser(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;

    MI_SYS_BUG_ON(1435, !pstAllocation);
    pstMmaAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Mma_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(1437, !pstMmaAllocation->pstMMAAllocator || pstMmaAllocation->pstMMAAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    _MI_SYS_Mma_AllocatorUnmapUsr(pstMmaAllocation->pstMMAAllocator, pstMmaAllocation);
}

MI_SYS_BufferAllocation_t *MI_SYS_Mma_AllocFromMmaAllocators(const char *mma_heap_name, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig,
                                                             MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_AllocInfo_t *pstAllocInfo,
                                                             MI_VIRTx2 v2Private)
{
    MI_SYS_BufferAllocation_t *pstMmaAllocation = NULL;
    MI_SYS_Mma_Allocator_t *   pstMmaAllocator;
    struct CamOsListHead_t *   pos, *q;
    MI_BOOL                    checkExist = FALSE;

    MI_SYS_BUG_ON(1456, !pstBufConfig);
    MI_SYS_BUG_ON(1457, !pstBufExtraConf);

    if (mma_heap_name && mma_heap_name[0])
    {
        CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
        {
            pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
            if (!CamOsStrncmp(pstMmaAllocator->heap_name, mma_heap_name, MI_SYS_HEAP_NAME_LEN(mma_heap_name, pstMmaAllocator->heap_name)))
            {
                checkExist = TRUE;
                break;
            }
        }
        CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
        if (!checkExist)
        {
            DBG_ERR(1477, "Invalid mma_heap_name %s ,  please input real mma heap name or NULL !!!!\n", mma_heap_name);
            DBG_ERR(1478, "You can get real mma heap name from cat /proc/cmdline .\n");
            return NULL;
        }
    }

    CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    if (checkExist)
    {
        pstMmaAllocator->stdAllocator.v2Private = v2Private;
        pstMmaAllocation = MI_SYS_Mma_AllocatorAlloc(&pstMmaAllocator->stdAllocator, buf_name, pstBufConfig, pstBufExtraConf, pstAllocInfo);
        if (!pstMmaAllocation)
            DBG_ERR(1491, "Alloc buf:%s in mma fail!", buf_name);
        CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
        return pstMmaAllocation;
    }

    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        if ((!mma_heap_name || !mma_heap_name[0]) && CamOsStrncmp("MMU_MMA", pstMmaAllocator->heap_name, CamOsStrlen("MMU_MMA"))
            && CamOsStrncmp("mma_heap_codec", pstMmaAllocator->heap_name, CamOsStrlen("mma_heap_codec"))
            && CamOsStrncmp("mma_heap_ipu", pstMmaAllocator->heap_name, CamOsStrlen("mma_heap_ipu"))
            && CamOsStrncmp("mma_heap_dsp", pstMmaAllocator->heap_name, CamOsStrlen("mma_heap_dsp"))
            && CamOsStrncmp("imi_mma_heap", pstMmaAllocator->heap_name, CamOsStrlen("imi_mma_heap")))
        {
            pstMmaAllocator->stdAllocator.v2Private = v2Private;
            pstMmaAllocation = MI_SYS_Mma_AllocatorAlloc(&pstMmaAllocator->stdAllocator, buf_name, pstBufConfig, pstBufExtraConf, pstAllocInfo);
            if (pstMmaAllocation)
            {
                CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
                return pstMmaAllocation;
            }
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);

    return NULL;
}

static void *_MI_SYS_Mma_AllocatorVmapKern(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_SYS_Mma_BufAllocation_t *pstMmaAllocation)
{
    int                    ret;
    long long unsigned int startAddr;
    long unsigned int      length;
    void *                 kernVmapPtr;
    MI_U8                  u8FrameCnt = 0;
    int                    i;

    MI_SYS_BUG_ON(1540, !pst_mma_allocator);
    MI_SYS_BUG_ON(1541, !pstMmaAllocation);
    if (pstMmaAllocation->kern_vmap_ptr[0])
        return (void *)pstMmaAllocation->kern_vmap_ptr;

    do
    {
        if (pst_mma_allocator->mmu_start_addr)
            startAddr = CamOsMemMiuToPhys(pst_mma_allocator->mmu_start_addr) + pstMmaAllocation->offset_in_heap[u8FrameCnt];
        else
            startAddr = pst_mma_allocator->heap_base_cpu_bus_addr + pstMmaAllocation->offset_in_heap[u8FrameCnt];

        if (!CamOsStrncmp(mi_sys_GetPlatformName(), "TIRAMISU", CamOsStrlen("TIRAMISU")) && CamOsMemPhysToMiu(startAddr) >= MI_SYS_MMU_BASE_ADDR)
            startAddr = CamOsMemPhysToMiu(startAddr) + 0x100000000ULL;

        length = pstMmaAllocation->length[u8FrameCnt];
        MI_SYS_BUG_ON(1578, startAddr & MI_SYS_BUS_ALIGN_MASK || length & MI_SYS_BUS_ALIGN_MASK);

        ret = MI_SYS_Vma_VmapKern(startAddr, length, &kernVmapPtr, 0, TRUE);
        if (ret)
        {
            DBG_ERR(1583, " fail\n");
            goto failed;
        }
        if (pst_mma_allocator->bEnableMmuDebug)
        {
            kernVmapPtr = (void *)((unsigned long)kernVmapPtr + pstMmaAllocation->length[u8FrameCnt] - MI_SYS_MMU_DEBUG_ALIGN(pstMmaAllocation->real_size[u8FrameCnt]));
        }
        pstMmaAllocation->kern_vmap_ptr[u8FrameCnt] = (long unsigned int)kernVmapPtr;
        MI_SYS_BUG_ON(1592, !kernVmapPtr);
        u8FrameCnt++;
    } while (u8FrameCnt < pstMmaAllocation->bufCnt);

    if (u8FrameCnt == 1)
        return (void *)pstMmaAllocation->kern_vmap_ptr[0];

    return (void *)pstMmaAllocation->kern_vmap_ptr;

failed:
    for (i = 0; i < u8FrameCnt; i++)
    {
        MI_SYS_Vma_VunmapKern((void *)pstMmaAllocation->kern_vmap_ptr[i]);
        pstMmaAllocation->kern_vmap_ptr[i] = 0;
    }
    DBG_ERR(1557, " fail\n");
    return NULL;
}

void *MI_SYS_Mma_AllocationVmapKern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;

    MI_SYS_BUG_ON(1605, !pstAllocation);
    pstMmaAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Mma_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(1607, !pstMmaAllocation->pstMMAAllocator || pstMmaAllocation->pstMMAAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    return _MI_SYS_Mma_AllocatorVmapKern(pstMmaAllocation->pstMMAAllocator, pstMmaAllocation);
}

void MI_SYS_Mma_AllocationVunmapKern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_BUG_ON(1614, !pstAllocation);
    MI_SYS_BUG_ON(1615, pstAllocation->ops.vunmap_kern != g_mmaAllocationOps.vunmap_kern);
}

MI_BOOL MI_SYS_Mma_IsEnableDebugMMU(void)
{
    return gstMiSysModParam.debugMmu;
}
