#include <linux/kernel.h>
#include <linux/string.h>
#include "mdrv_miu.h"

#include "cam_os_wrapper.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_sys_platform.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "mi_sys_mma.h"
#include "mi_sys_vma.h"
#include "mi_sys_cmd.h"
#include "mi_sys_common.h"

#define __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ 0x484d4d41
#define __MI_SYS_CHUNK_MAGIC_NUM__         0x48454150
#define __MI_SYS_BUFFIELD_MAGIC_NUM__      0x4d4e

#define MMU_ENTRY_MAX_NUM      4096
#define MI_SYS_MMU_PAGE_SHIFT  (15 + g_u16PageMode)
#define MI_SYS_BUS_ALIGN_MASK  0x3fUL
#define MI_SYS_IMI_ALIGN_SIZE  0x100

#define MI_SYS_CHECK_MAGIC(line, ptr, type, num)                                       \
    do                                                                                 \
    {                                                                                  \
        if (!(ptr))                                                                    \
        {                                                                              \
            CamOsPrintf("%s %d \n", __FUNCTION__, line);                               \
            BUG();                                                                     \
        }                                                                              \
        if (*(int *)(ptr) != (num))                                                    \
        {                                                                              \
            CamOsPrintf("Magic '%s' = '0x%08x'\n", #type, num);                        \
            CamOsPrintf("     current magic is '0x%08x\n", *(int *)(ptr));             \
            MI_SYS_BUG(line);                                                          \
        }                                                                              \
    } while (0)

extern long unsigned int lx_mem_size;
extern long unsigned int lx_mem2_size;
extern long unsigned int lx_mem3_size;
extern long unsigned int lx_mem_addr;
extern long unsigned int lx_mem2_addr;
extern long unsigned int lx_mem3_addr;

void   MI_SYS_Mma_CheckMmuListCoherence(MI_SYS_Mma_Allocator_t *pst_mma_allocator);
void   MI_SYS_Mma_MmuCallback(unsigned int status, short unsigned int u16PhyAddrEntry, short unsigned int u16ClientId, unsigned char u8IsWriteCmd);
MI_SYS_Mma_Allocator_t *   MI_SYS_Mma_FindAllocatorByPa(MI_PHY phy_addr, MI_BOOL bVpa);
MI_SYS_BufferAllocation_t *MI_SYS_Mma_AllocatorAlloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_AllocInfo_t *pstAllocInfo);
inline int                 MI_SYS_Mma_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig);
MI_S32                     MI_SYS_Mma_AllocatorOnRelease(mi_sys_Allocator_t *pstAllocator);
inline void                MI_SYS_Mma_AllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation);
inline void *              MI_SYS_Mma_AllocationMapUser(MI_SYS_BufferAllocation_t *pstAllocation);
inline void                MI_SYS_Mma_AllocationUnmapUser(MI_SYS_BufferAllocation_t *pstAllocation);
inline void *              MI_SYS_Mma_AllocationVmapKern(MI_SYS_BufferAllocation_t *pstAllocation);
inline void                MI_SYS_Mma_AllocationVunmapKern(MI_SYS_BufferAllocation_t *pstAllocation);
bool                       MI_SYS_Mma_IsEnableDebugMMU(void);
inline MI_S32              MI_SYS_Mma_AllocatorProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *private);
MI_S32                     MI_SYS_Mma_AllocatorProcDumpAttrForDev(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *private);

MI_BOOL g_bEnableMmuCbBugOn;

static MI_SYS_Mma_Allocator_t *gp_stMmaAllocator;

CamOsAtomic_t          g_atomMmuPrintLog;
MI_U64                 g_u64ModulePrintLog;
CamOsTsem_t            g_mmaListSemlock;
MI_BOOL                g_bShowPrivMmaChunk;
MI_U32                 g_mmu_entry_real_num;
struct CamOsListHead_t g_mmaHeapList = CAM_OS_LIST_HEAD_INIT(g_mmaHeapList);

CamOsMemCache_t g_miSysMmaAllocationCachep;

MI_U16                         g_u16PageMode;
static struct CamOsHListHead_t g_mi_sys_mma_heap_phy_hash[256];
CamOsTsem_t                    g_miSysMmaHeapPhyHashSemalock;

MI_BOOL g_mmuMmaEnable;

MI_SYS_Chunk_Mgr_t *gp_miSysPstChunkMgr;

short unsigned int *gp_kernelProtectClientId;

void MI_SYS_Mma_CheckMmuListCoherence(MI_SYS_Mma_Allocator_t *pst_mma_allocator)
{
    int                      i;
    int                      count = 0, count1 = 0;
    MI_SYS_Mma_MmuPaSlice_t *pstMMUPASlice;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstMMUPASlice, &pst_mma_allocator->pstMmaMmuInfo->free_mmu_pa_slice_list, list)
    {
        count++;
        MI_SYS_BUG_ON(87, pstMMUPASlice->current_mmu_index != -1);
    }
    MI_SYS_BUG_ON(89, count != pst_mma_allocator->pstMmaMmuInfo->free_list_length);

    for (i = 0; i < pst_mma_allocator->pstMmaMmuInfo->real_entry_num; i++)
    {
        if (pst_mma_allocator->pstMmaMmuInfo->pstmmu_pa_slices[i].current_mmu_index >= 0)
        {
            MI_SYS_BUG_ON(95, pst_mma_allocator->pstMmaMmuInfo->pstmmu_pa_slices[i].current_mmu_index >= g_mmu_entry_real_num);
            MI_SYS_BUG_ON(96, pst_mma_allocator->pstMmaMmuInfo->ppstmmu_va2pa_map[pst_mma_allocator->pstMmaMmuInfo->pstmmu_pa_slices[i].current_mmu_index]
                                  != &pst_mma_allocator->pstMmaMmuInfo->pstmmu_pa_slices[i]);
            count1++;
        }
    }

    MI_SYS_BUG_ON(102, count + count1 != pst_mma_allocator->pstMmaMmuInfo->real_entry_num);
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

MI_BOOL g_bHwSupportMmu = TRUE;

MI_BOOL MI_SYS_Mma_IsEnableMMU(void)
{
    return g_bHwSupportMmu && gstMiSysModParam.bEnableMmu;
}

static MI_U64 _MI_SYS_Mma_GetRegionEnd(MI_PHY phyCpuBusAddr, MI_U64 u64Length)
{
    if (!u64Length || u64Length == 0xffffffff)
    {
        return 0;
    }
    return mi_sys_Cpu2Miu_BusAddr(phyCpuBusAddr) + u64Length;
}

MI_U64 MI_SYS_Mma_GetAddrLimit(MI_PHY pa)
{
    struct CamOsListHead_t *pos;
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;
    MI_U64                  u64End;
    MI_U64                  u64Limit = 1;

    if (g_mmuMmaEnable && pa >= MI_SYS_MMU_BASE_ADDR)
    {
        return MI_SYS_MMU_BASE_ADDR + (MI_U64)g_mmu_entry_real_num * MI_SYS_MMU_PAGE_SIZE;
    }

    u64End = _MI_SYS_Mma_GetRegionEnd(lx_mem_addr, lx_mem_size);
    u64End = max(u64End, _MI_SYS_Mma_GetRegionEnd(lx_mem2_addr, lx_mem2_size));
    u64End = max(u64End, _MI_SYS_Mma_GetRegionEnd(lx_mem3_addr, lx_mem3_size));

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        u64End = max(u64End, _MI_SYS_Mma_GetRegionEnd(pstMmaAllocator->heap_base_cpu_bus_addr, pstMmaAllocator->length));
    }
    CamOsTsemUp(&g_mmaListSemlock);

    while (u64Limit < u64End)
    {
        u64Limit <<= 1;
    }
    return u64Limit;
}

MI_SYS_Mma_Allocator_t *MI_SYS_Mma_GetMainMmuAllocator(void)
{
    return gp_stMmaAllocator;
}

void MI_SYS_Mma_MmuCallback(unsigned int status, short unsigned int u16PhyAddrEntry, short unsigned int u16ClientId, unsigned char u8IsWriteCmd)
{
    char client_name[24] = {0};

    if (u8IsWriteCmd)
        MDrv_MIU_ClientIdToName(u16ClientId, client_name);
    else
        MDrv_MIU_RClientIdToName(u16ClientId, client_name);

    DBG_WRN(229, "[%s] Status=0x%x, PhyAddr=0x%llx, ClientId=0x%x,Name=%s IsWrite=%d \n\n", __FUNCTION__, status,
            (MI_U64)((MI_U32)u16PhyAddrEntry * MI_SYS_MMU_PAGE_SIZE + MI_SYS_MMU_BASE_ADDR), u16ClientId, client_name, u8IsWriteCmd);

    if (CamOsAtomicRead(&g_atomMmuPrintLog) && gp_miSysPstChunkMgr)
        MI_SYS_Chunk_DumpMgrPrintk(gp_miSysPstChunkMgr);

    MI_SYS_BUG_ON(240, g_bEnableMmuCbBugOn);
}

MI_U64 MI_SYS_Mma_MmapTotalSize(void)
{
    MI_U64 u64RetTotalSize;

    u64RetTotalSize = (lx_mem_size == 0xffffffff ? 0 : lx_mem_size);
    u64RetTotalSize += (lx_mem2_size == 0xffffffff ? 0 : lx_mem2_size);
    u64RetTotalSize += (lx_mem3_size == 0xffffffff ? 0 : lx_mem3_size);

    return u64RetTotalSize;
}

MI_SYS_Mma_Allocator_t *MI_SYS_Mma_AllocatorCreate(const char *mma_heap_name, long long unsigned int cpu_bus_addr, long unsigned int length)
{
    MI_SYS_Mma_Allocator_t *    pstMmaAllocator;
    MI_SYS_Mma_Allocator_t *    tmpPstMmaAllocator;
    int                         ret;
    struct CamOsListHead_t *    pos;
    long unsigned int           realChunkSize = length;
    MI_U64                      mmu_vpa_length;
    mi_sys_AllocatorProcfsOps_t ops;

    MI_SYS_BUG_ON(274, cpu_bus_addr & MI_SYS_BUS_ALIGN_MASK);
    MI_SYS_BUG_ON(275, !length);
    if (!strncmp("imi_mma_heap", mma_heap_name, strlen(mma_heap_name)))
        MI_SYS_BUG_ON(280, length & (MI_SYS_IMI_ALIGN_SIZE - 1));
    else
        MI_SYS_BUG_ON(284, length & ~PAGE_MASK);

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
    {
        tmpPstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        if (tmpPstMmaAllocator->heap_name[0] && mma_heap_name)
        {
            if (!strncmp(tmpPstMmaAllocator->heap_name, mma_heap_name, strlen(mma_heap_name))
                && cpu_bus_addr == tmpPstMmaAllocator->heap_base_cpu_bus_addr && length == tmpPstMmaAllocator->length)
            {
                DBG_ERR(297, "mma heap already exist! mma_heap_name=%s   cpu_bus_addr=0x%llx   length=0x%lx\n", mma_heap_name, cpu_bus_addr, length);
                CamOsTsemUp(&g_mmaListSemlock);
                return NULL;
            }
        }
    }
    CamOsTsemUp(&g_mmaListSemlock);

    pstMmaAllocator = CamOsMemAlloc(sizeof(MI_SYS_Mma_Allocator_t));
    if (!pstMmaAllocator)
    {
        DBG_ERR(309, " fail\n");
        return NULL;
    }
    memset(pstMmaAllocator, 0, sizeof(MI_SYS_Mma_Allocator_t));

    if (MI_SYS_Mma_IsEnableMMU() && !g_mmuMmaEnable)
    {
        MI_BOOL            bEnable;
        short unsigned int nRegion, nReplaceRegion;

        g_u16PageMode  = MI_SYS_Mma_ConfigPageMode(length, gstMiSysModParam.entrySize, MI_SYS_Mma_MmapTotalSize());
        nRegion        = (mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr) >> (27 + g_u16PageMode)) & (0x1f >> g_u16PageMode);
        nReplaceRegion = (MI_SYS_MMU_BASE_ADDR >> (27 + g_u16PageMode)) & (0x1f >> g_u16PageMode);
        if (nRegion < nReplaceRegion
            && (MI_U32)mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr) + length <= (nRegion + 1) * MI_SYS_MMU_PAGE_SIZE * MMU_ENTRY_MAX_NUM)
        {
            bEnable = TRUE;
        }
        else
        {
            CamOsPrintf(KERN_INFO "The address range of %s is arcross MIU REGUIN(nRegion:%d).\n start cpu bus addr:0x%llx, length:0x%lx.\n",
                        mma_heap_name, nRegion, mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr), length);
            bEnable = FALSE;
        }

        if (!strncmp("mma_heap_name", mma_heap_name, strlen("mma_heap_name")) && bEnable)
        {
            unsigned int i;
            MI_S32       s32ret;

            length = ((cpu_bus_addr + length) / MI_SYS_MMU_PAGE_SIZE) * MI_SYS_MMU_PAGE_SIZE
                     - ((cpu_bus_addr + MI_SYS_MMU_PAGE_SIZE - 1) & ~(MI_SYS_MMU_PAGE_SIZE - 1));
            cpu_bus_addr = (cpu_bus_addr + MI_SYS_MMU_PAGE_SIZE - 1) & ~(MI_SYS_MMU_PAGE_SIZE - 1);

            if (gstMiSysModParam.mmu_vpa_length[0]
                && (mmu_vpa_length = CamOsStrtoull(gstMiSysModParam.mmu_vpa_length, NULL, 0)) > length)
            {
                g_mmu_entry_real_num = mmu_vpa_length / MI_SYS_MMU_PAGE_SIZE;
            }
            else
            {
                g_mmu_entry_real_num = (length >> MI_SYS_MMU_PAGE_SHIFT) * 2;
            }
            if (g_mmu_entry_real_num > MMU_ENTRY_MAX_NUM)
                g_mmu_entry_real_num = MMU_ENTRY_MAX_NUM;

            MDrv_MMU_Reset();
            MDrv_MMU_SetPageSize(g_u16PageMode);
            s32ret = MDrv_MMU_SetRegion(nReplaceRegion, nRegion);
            if (s32ret)
            {
                s32ret = MDrv_MMU_SetRegion(nRegion, nRegion);
                MI_SYS_BUG_ON(372, s32ret);
                nReplaceRegion = nRegion;
            }
            MDrv_MMU_CallbackFunc(MI_SYS_Mma_MmuCallback);
            CamOsAtomicSet(&g_atomMmuPrintLog, 0);
            g_u64ModulePrintLog = 0;

            pstMmaAllocator->bEnableMmu    = TRUE;
            pstMmaAllocator->pstMmaMmuInfo = CamOsMemAlloc(sizeof(MI_SYS_Mma_MmuInfo_t));
            if (!pstMmaAllocator->pstMmaMmuInfo)
            {
                CamOsMemRelease(pstMmaAllocator);
                DBG_ERR(386, " fail\n");
                return NULL;
            }
            memset(pstMmaAllocator->pstMmaMmuInfo, 0, sizeof(MI_SYS_Mma_MmuInfo_t));
            pstMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices       = CamOsMemAlloc(g_mmu_entry_real_num * sizeof(MI_SYS_Mma_MmuPaSlice_t));
            pstMmaAllocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt = CamOsMemAlloc(g_mmu_entry_real_num * sizeof(CamOsAtomic_t));
            pstMmaAllocator->pstMmaMmuInfo->ppstmmu_va2pa_map      = CamOsMemAlloc(g_mmu_entry_real_num * sizeof(MI_SYS_Mma_MmuPaSlice_t));
            if (!pstMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices || !pstMmaAllocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt
                || !pstMmaAllocator->pstMmaMmuInfo->ppstmmu_va2pa_map)
            {
                DBG_ERR(396, " fail\n");
                goto free_mmu;
            }
            memset(pstMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices, 0, g_mmu_entry_real_num * sizeof(MI_SYS_Mma_MmuPaSlice_t));
            memset(pstMmaAllocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt, 0, g_mmu_entry_real_num * sizeof(CamOsAtomic_t));
            memset(pstMmaAllocator->pstMmaMmuInfo->ppstmmu_va2pa_map, 0, g_mmu_entry_real_num * sizeof(MI_SYS_Mma_MmuPaSlice_t));

            pstMmaAllocator->pstMmaMmuInfo->first_entry    = (mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr) >> MI_SYS_MMU_PAGE_SHIFT) & (MMU_ENTRY_MAX_NUM - 1);
            pstMmaAllocator->pstMmaMmuInfo->real_entry_num = length >> MI_SYS_MMU_PAGE_SHIFT;
            if (pstMmaAllocator->pstMmaMmuInfo->first_entry + pstMmaAllocator->pstMmaMmuInfo->real_entry_num == MMU_ENTRY_MAX_NUM)
                pstMmaAllocator->pstMmaMmuInfo->real_entry_num--;
            CAM_OS_INIT_LIST_HEAD(&pstMmaAllocator->pstMmaMmuInfo->free_mmu_pa_slice_list);
            pstMmaAllocator->mmu_start_addr = (long long)MI_SYS_MMU_PAGE_SIZE * nReplaceRegion * MMU_ENTRY_MAX_NUM;

            MI_SYS_BUG_ON(412, pstMmaAllocator->pstMmaMmuInfo->first_entry + pstMmaAllocator->pstMmaMmuInfo->real_entry_num > MMU_ENTRY_MAX_NUM);

            for (i = 0; i < g_mmu_entry_real_num; i++)
            {
                CamOsAtomicSet(&pstMmaAllocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt[i], 0);
                pstMmaAllocator->pstMmaMmuInfo->ppstmmu_va2pa_map[i]                  = NULL;
                pstMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices[i].current_mmu_index = -1;
                if (i < pstMmaAllocator->pstMmaMmuInfo->real_entry_num)
                {
                    pstMmaAllocator->pstMmaMmuInfo->free_list_length++;
                    pstMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices[i].phy_addr = mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr) + i * MI_SYS_MMU_PAGE_SIZE;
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
            MDrv_MMU_Enable(1);
        }
    }

    generic_allocator_init(&pstMmaAllocator->stdAllocator, &g_mmaAllocatorOps);
    pstMmaAllocator->u32MagicNumber         = __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__;
    pstMmaAllocator->heap_base_cpu_bus_addr = cpu_bus_addr;
    pstMmaAllocator->length                 = length;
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

    ret = MI_SYS_Chunk_Init(&pstMmaAllocator->chunk_mgr, realChunkSize);
    if (ret)
    {
        DBG_ERR(463, "MI_SYS_Chunk_Init fail\n");
        CamOsTsemDeinit(&pstMmaAllocator->semlock);
        if (pstMmaAllocator->bEnableMmu)
        {
            MDrv_MMU_Enable(0);
            g_mmuMmaEnable = FALSE;
            goto free_mmu;
        }
        CamOsMemRelease(pstMmaAllocator);
        return NULL;
    }

    if (!strncmp("imi_mma_heap", mma_heap_name, strlen(mma_heap_name)))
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
        pstMmaAllocator->chunk_mgr.phyBaseAddress = mi_sys_Cpu2Miu_BusAddr(pstMmaAllocator->heap_base_cpu_bus_addr);
    }
    pstMmaAllocator->stdAllocator.ops->OnRef(&pstMmaAllocator->stdAllocator);

    if (mma_heap_name)
    {
        ops.OnDumpAllocatorAttr = MI_SYS_Mma_AllocatorProcDumpAttr;
        ret                     = mi_sys_allocator_proc_create((MI_U8 *)mma_heap_name, &ops, (void *)pstMmaAllocator);
        MI_SYS_BUG_ON(495, ret != MI_SUCCESS);
    }

    return pstMmaAllocator;

free_mmu:
    CamOsMemRelease(pstMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices);
    CamOsMemRelease(pstMmaAllocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt);
    CamOsMemRelease(pstMmaAllocator->pstMmaMmuInfo->ppstmmu_va2pa_map);
    CamOsMemRelease(pstMmaAllocator->pstMmaMmuInfo);
    CamOsMemRelease(pstMmaAllocator);
    return NULL;
}

MI_S32 MI_SYS_Mma_AllocatorDestory(MI_SYS_Mma_Allocator_t *pst_mma_allocator)
{
    int refCnt;

    MI_SYS_BUG_ON(510, !pst_mma_allocator);
    MI_SYS_BUG_ON(511, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    CAM_OS_LIST_DEL(&pst_mma_allocator->list);
    CAM_OS_INIT_LIST_HEAD(&pst_mma_allocator->list);

    if (pst_mma_allocator->heap_name[0])
        mi_sys_allocator_proc_remove_allocator((MI_U8 *)pst_mma_allocator->heap_name);

    CamOsTsemDown(&pst_mma_allocator->semlock);
    MI_SYS_Chunk_DeInit(&pst_mma_allocator->chunk_mgr);
    CamOsTsemUp(&pst_mma_allocator->semlock);
    refCnt = CamOsAtomicDecReturn(&pst_mma_allocator->stdAllocator.ref_cnt);
    MI_SYS_BUG_ON(524, refCnt != 0);

    if (pst_mma_allocator->bEnableMmu)
    {
        MDrv_MMU_Enable(0);
        MDrv_MMU_CallbackFunc(NULL);
        g_mmuMmaEnable = FALSE;
        CamOsMemRelease(pst_mma_allocator->pstMmaMmuInfo->pstmmu_pa_slices);
        CamOsMemRelease(pst_mma_allocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt);
        CamOsMemRelease(pst_mma_allocator->pstMmaMmuInfo->ppstmmu_va2pa_map);
        CamOsMemRelease(pst_mma_allocator->pstMmaMmuInfo);
    }
    CamOsTsemDeinit(&pst_mma_allocator->semlock);
    MI_SYS_FILL_LINE_NUM(535, pst_mma_allocator, sizeof(*pst_mma_allocator));
    CamOsMemRelease(pst_mma_allocator);

    return MI_SUCCESS;
}

static inline void _MI_SYS_Mma_AllocatorFreeAllocation(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_SYS_Mma_BufAllocation_t *pstMmaAllocation)
{
    MI_U8 u8bufcnt = 0;

    MI_SYS_BUG_ON(547, !pstMmaAllocation);

    do
    {
        if (pstMmaAllocation->user_map_ptr[u8bufcnt])
            MI_SYS_Vma_UserUnmap((void *)(pstMmaAllocation + u8bufcnt), TRUE);
        if (pstMmaAllocation->kern_vmap_ptr[u8bufcnt])
            MI_SYS_Vma_VunmapKern((void *)pstMmaAllocation->kern_vmap_ptr[u8bufcnt]);

        CamOsTsemDown(&pst_mma_allocator->semlock);
        MI_SYS_Chunk_Free(&pst_mma_allocator->chunk_mgr, pstMmaAllocation->offset_in_heap[u8bufcnt]);

        if (pstMmaAllocation->bMmuMap)
        {
            int               i;
            long unsigned int mmuEntryBegidx, mmuEntryEndidx;
            long unsigned int offset = pstMmaAllocation->offset_in_heap[u8bufcnt];

            mmuEntryBegidx = offset >> MI_SYS_MMU_PAGE_SHIFT;
            mmuEntryEndidx = (offset + pstMmaAllocation->length) >> MI_SYS_MMU_PAGE_SHIFT;
            if (!((offset + pstMmaAllocation->length) & (MI_SYS_MMU_PAGE_SIZE - 1)))
                mmuEntryEndidx--;

            for (i = mmuEntryBegidx; i <= mmuEntryEndidx; i++)
            {
                int ret;

                ret = CamOsAtomicDecReturn(&gp_stMmaAllocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt[i]);
                MI_SYS_BUG_ON(591, ret < 0);
                if (ret == 0)
                {
                    MI_SYS_Mma_MmuPaSlice_t *pstMMUPASlice = gp_stMmaAllocator->pstMmaMmuInfo->ppstmmu_va2pa_map[i];

                    MI_SYS_BUG_ON(595, pstMMUPASlice == NULL || pstMMUPASlice->current_mmu_index != i);
                    MDrv_MMU_UnMap(i);
                    CAM_OS_LIST_ADD(&pstMMUPASlice->list, &gp_stMmaAllocator->pstMmaMmuInfo->free_mmu_pa_slice_list);
                    pstMMUPASlice->current_mmu_index = -1;
                    gp_stMmaAllocator->pstMmaMmuInfo->free_list_length++;
                }
            }
        }
        CamOsTsemUp(&pst_mma_allocator->semlock);
        u8bufcnt++;
    } while (u8bufcnt < pstMmaAllocation->bufCnt);

    CamOsTsemDown(&g_miSysMmaHeapPhyHashSemalock);
    CAM_OS_HASH_DEL(&pstMmaAllocation->hentry);
    CamOsTsemUp(&g_miSysMmaHeapPhyHashSemalock);

    MI_SYS_FILL_LINE_NUM(617, pstMmaAllocation, sizeof(*pstMmaAllocation));
    CamOsMemCacheFree(&g_miSysMmaAllocationCachep, pstMmaAllocation);

    pst_mma_allocator->stdAllocator.ops->OnUnref(&pst_mma_allocator->stdAllocator);
}

MI_SYS_BufferAllocation_t *MI_SYS_Mma_FindAllocationByPa(MI_PHY phy_addr)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;
    long long unsigned int      cpuBusAddr = mi_sys_Miu2Cpu_BusAddr(phy_addr);

    CamOsTsemDown(&g_miSysMmaHeapPhyHashSemalock);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_mma_heap_phy_hash, pstMmaAllocation, hentry, phy_addr)
    {
        if (((pstMmaAllocation->stdBufAllocation.bMmuAddr
              && phy_addr == pstMmaAllocation->offset_in_heap[0] + pstMmaAllocation->pstMMAAllocator->mmu_start_addr)
             || (!pstMmaAllocation->stdBufAllocation.bMmuAddr
                 && cpuBusAddr == pstMmaAllocation->offset_in_heap[0] + pstMmaAllocation->pstMMAAllocator->heap_base_cpu_bus_addr))
            || (pstMmaAllocation->pstMMAAllocator->bEnableMmuDebug
                && phy_addr == pstMmaAllocation->offset_in_heap[0] + pstMmaAllocation->pstMMAAllocator->mmu_start_addr
                                   + pstMmaAllocation->length - pstMmaAllocation->real_size))
        {
            CamOsTsemUp(&g_miSysMmaHeapPhyHashSemalock);
            return &pstMmaAllocation->stdBufAllocation;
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

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
    {
        pstAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(673, pstAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        if (pstAllocator->bEnableMmu && bVpa)
        {
            phyStart = pstAllocator->mmu_start_addr;
            phyEnd   = pstAllocator->mmu_start_addr + pstAllocator->chunk_mgr.offset + pstAllocator->chunk_mgr.length;
        }
        else if (!bVpa)
        {
            phyStart = mi_sys_Cpu2Miu_BusAddr(pstAllocator->heap_base_cpu_bus_addr);
            phyEnd   = mi_sys_Cpu2Miu_BusAddr(pstAllocator->heap_base_cpu_bus_addr + pstAllocator->length);
        }
        else
        {
            continue;
        }

        if (phy_addr >= phyStart && phy_addr < phyEnd)
        {
            bFind = TRUE;
            break;
        }
    }
    CamOsTsemUp(&g_mmaListSemlock);

    if (!bFind)
    {
        CamOsTsemDown(&g_mmaListSemlock);
        CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
        {
            pstAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
            MI_SYS_BUG_ON(724, pstAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
            DBG_WRN(725, "bEnableMmu:%d, bVpa:%d, mmu:(%llx, %llx) mma:(%llx, %llx)\n", pstAllocator->bEnableMmu, bVpa, pstAllocator->mmu_start_addr,
                    pstAllocator->mmu_start_addr + pstAllocator->chunk_mgr.offset + pstAllocator->chunk_mgr.length, pstAllocator->heap_base_cpu_bus_addr,
                    pstAllocator->heap_base_cpu_bus_addr + pstAllocator->length);
        }
        DBG_WRN(731, "No Find phy_addr:%llx, bVpa:%d\n", phy_addr, bVpa);
        CamOsTsemUp(&g_mmaListSemlock);
        return NULL;
    }

    return pstAllocator;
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
        return 0;
    if (!pstMmaAllocator->bEnableMmu)
        return phyAddr;

    CamOsTsemDown(&pstMmaAllocator->semlock);
    pstMmaMmuInfo = pstMmaAllocator->pstMmaMmuInfo;
    MI_SYS_BUG_ON(767, !pstMmaMmuInfo);
    pastMMUPASlice = pstMmaMmuInfo->pstmmu_pa_slices;
    MI_SYS_BUG_ON(770, !pastMMUPASlice);

    miuIndex = (phyAddr - pastMMUPASlice[0].phy_addr) / MI_SYS_MMU_PAGE_SIZE;
    if (pastMMUPASlice[miuIndex].current_mmu_index != -1)
    {
        MmuPhyAddr = phyAddr + pstMmaAllocator->mmu_start_addr + pastMMUPASlice[miuIndex].current_mmu_index * MI_SYS_MMU_PAGE_SIZE
                     - pastMMUPASlice[miuIndex].phy_addr;
    }
    CamOsTsemUp(&pstMmaAllocator->semlock);

    return MmuPhyAddr;
}

MI_S32 MI_SYS_Mma_ExchangeBufInfo(MI_SYS_BufferAllocation_t *pstBufferAllocation, MI_VIRTx2 v2Private)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;
    MI_SYS_Mma_Allocator_t *    pstMmaAllocator;
    MI_U8                       u8bufcnt = 0;

    MI_SYS_BUG_ON(795, !pstBufferAllocation);
    MI_SYS_BUG_ON(796, CamOsAtomicRead(&pstBufferAllocation->ref_cnt));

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
    long unsigned int           sizeToAlloc, size;
    long long unsigned int      phyAddr[8];
    long unsigned int           offsetInHeap;
    MI_SYS_Buf_FrameSpecial_t   stFrameDataInfo;
    MI_U8                       u8FrameCnt = 0;
    int                         ret;
    int                         i;
    MI_BOOL                     bMmuMap     = TRUE;
    MI_SYS_AllocInfo_t          stAllocInfo = {0};

    MI_SYS_BUG_ON(833, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(835, !pstBufConfig);
    MI_SYS_BUG_ON(837, !pstBufExtraConf);

    if (pstAllocInfo)
        stAllocInfo = *pstAllocInfo;
    if (!stAllocInfo.u32Align)
    {
        stAllocInfo.bTail    = FALSE;
        stAllocInfo.u32Align = gstMiSysModParam.g_memAllocAlignSize;
    }

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE && pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum > 8)
        return NULL;
    size = MI_SYS_Buf_MgrGetSize(pstBufConfig, pstBufExtraConf, &stFrameDataInfo);
    if (0 == size)
        return NULL;
    pstMmaAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Mma_Allocator_t, stdAllocator);

    stAllocInfo.u32Align = _MI_SYS_IMPL_Lcm(stAllocInfo.u32Align, pstMmaAllocator->chunk_mgr.u32BaseAlign);
    if (pstMmaAllocator->bEnableMmuDebug)
        sizeToAlloc = ((size + MI_SYS_MMU_PAGE_SIZE - 1) >> MI_SYS_MMU_PAGE_SHIFT) * MI_SYS_MMU_PAGE_SIZE;
    else
        sizeToAlloc = (size - 1 + stAllocInfo.u32Align) / stAllocInfo.u32Align * stAllocInfo.u32Align;
    if (sizeToAlloc < size)
        return NULL;

    CamOsTsemDown(&pstMmaAllocator->semlock);
    MI_SYS_BUG_ON(869, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    pstMmaAllocator->chunk_mgr.v2Private = pstAllocator->v2Private;

    pstMmaAllocation = CamOsMemCacheAlloc(&g_miSysMmaAllocationCachep);
    if (!pstMmaAllocation)
    {
        CamOsTsemUp(&pstMmaAllocator->semlock);
        DBG_ERR(877, " fail\n");
        return NULL;
    }
    memset(pstMmaAllocation, 0, sizeof(MI_SYS_Mma_BufAllocation_t));
    pstMmaAllocation->real_size = size;

    while (1)
    {
        long unsigned int realSize = sizeToAlloc;

        if (!strncmp("imi_mma_heap", pstMmaAllocator->heap_name, strlen(pstMmaAllocator->heap_name)))
        {
            MI_SYS_ModDev_t *pstModDev;

            if ((MI_U16)pstMmaAllocator->chunk_mgr.v2Private != __MI_SYS_BUFFIELD_MAGIC_NUM__)
                goto failed;
            pstModDev = (MI_SYS_ModDev_t *)(long unsigned int)(pstMmaAllocator->chunk_mgr.v2Private >> 32);
            if (pstModDev && pstModDev->astModuleDevOps.AllowMoveableSram
                && !pstModDev->astModuleDevOps.AllowMoveableSram(pstModDev, pstModDev->u32DevId))
            {
                stAllocInfo.bTail = TRUE;
            }
        }
        else
        {
            if (strstr(buf_name, "priMma"))
            {
                stAllocInfo.bTail = TRUE;
            }
            else
            {
                stAllocInfo.bTail = FALSE;
                if (pstMmaAllocator->bEnableMmuDebug)
                    realSize += MI_SYS_MMU_PAGE_SIZE;
            }
        }
        ret = MI_SYS_Chunk_Alloc(&pstMmaAllocator->chunk_mgr, realSize, &offsetInHeap, buf_name, &stAllocInfo);
        if (ret)
        {
            if (!strncmp("imi_mma_heap", pstMmaAllocator->heap_name, strlen(pstMmaAllocator->heap_name))
                && pstMmaAllocator->chunk_mgr.avail >= sizeToAlloc)
            {
                DBG_ERR(937, "HeapAvail %d, sizeToAlloc %d\n", pstMmaAllocator->chunk_mgr.avail, sizeToAlloc);
                MI_SYS_BUG(938);
            }
            goto failed;
        }

        if (offsetInHeap >= pstMmaAllocator->chunk_mgr.length)
            goto failed;

        pstMmaAllocation->offset_in_heap[u8FrameCnt] = offsetInHeap;

        if (pstMmaAllocator->bEnableMmu)
        {
            int               count = 0, i;
            long unsigned int mmuEntryBegidx, mmuEntryEndidx;

            mmuEntryBegidx = offsetInHeap >> MI_SYS_MMU_PAGE_SHIFT;
            mmuEntryEndidx = (offsetInHeap + sizeToAlloc) >> MI_SYS_MMU_PAGE_SHIFT;
            if (!((offsetInHeap + sizeToAlloc) & (MI_SYS_MMU_PAGE_SIZE - 1)))
                mmuEntryEndidx--;

            for (i = mmuEntryBegidx; i <= mmuEntryEndidx; i++)
            {
                if (!CamOsAtomicRead(&gp_stMmaAllocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt[i]))
                    count++;
            }

            if (gp_stMmaAllocator->pstMmaMmuInfo->free_list_length < count)
            {
                CamOsPrintf(KERN_WARNING "free cnt = %d need cnt = %d free size = %lx\n", gp_stMmaAllocator->pstMmaMmuInfo->free_list_length, count,
                            pstMmaAllocator->length + pstMmaAllocator->chunk_mgr.avail - pstMmaAllocator->chunk_mgr.length);
                MI_SYS_Chunk_Free(&pstMmaAllocator->chunk_mgr, pstMmaAllocation->offset_in_heap[u8FrameCnt]);
                CamOsTsemDown(&pstMmaAllocator->chunk_mgr.semlock);
                MI_SYS_Chunk_DumpMgrPrintk(&pstMmaAllocator->chunk_mgr);
                CamOsTsemUp(&pstMmaAllocator->chunk_mgr.semlock);
                goto failed;
            }

            for (i = mmuEntryBegidx; i <= mmuEntryEndidx; i++)
            {
                if (!CamOsAtomicRead(&gp_stMmaAllocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt[i]))
                {
                    MI_SYS_Mma_MmuPaSlice_t *pstMMUPASlice;
                    short unsigned int       u16entry;

                    MI_SYS_BUG_ON(981, CAM_OS_LIST_EMPTY(&gp_stMmaAllocator->pstMmaMmuInfo->free_mmu_pa_slice_list));
                    pstMMUPASlice = CAM_OS_LIST_FIRST_ENTRY(&gp_stMmaAllocator->pstMmaMmuInfo->free_mmu_pa_slice_list, MI_SYS_Mma_MmuPaSlice_t, list);
                    CAM_OS_LIST_DEL(&pstMMUPASlice->list);
                    gp_stMmaAllocator->pstMmaMmuInfo->free_list_length--;
                    MI_SYS_BUG_ON(987, pstMMUPASlice < &gp_stMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices[0]
                                           || pstMMUPASlice >= &gp_stMmaAllocator->pstMmaMmuInfo->pstmmu_pa_slices[g_mmu_entry_real_num]
                                           || pstMMUPASlice->current_mmu_index >= 0);
                    pstMMUPASlice->current_mmu_index = i;
                    u16entry                         = (pstMMUPASlice->phy_addr >> MI_SYS_MMU_PAGE_SHIFT) & (MMU_ENTRY_MAX_NUM - 1);
                    MDrv_MMU_Map(i, u16entry);
                    gp_stMmaAllocator->pstMmaMmuInfo->ppstmmu_va2pa_map[i] = pstMMUPASlice;
                }
            }

            for (i = mmuEntryBegidx; i <= mmuEntryEndidx; i++)
                CamOsAtomicIncReturn(&gp_stMmaAllocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt[i]);

            pstMmaAllocation->stdBufAllocation.bMmuAddr = TRUE;
            pstMmaAllocation->bMmuMap                   = bMmuMap;
            if (pstMmaAllocator->bEnableMmuDebug)
            {
                phyAddr[u8FrameCnt] = gp_stMmaAllocator->mmu_start_addr + offsetInHeap + sizeToAlloc
                                      - (size + gstMiSysModParam.g_memAllocAlignSize - 1) / gstMiSysModParam.g_memAllocAlignSize
                                            * gstMiSysModParam.g_memAllocAlignSize;
            }
            else
            {
                phyAddr[u8FrameCnt] = gp_stMmaAllocator->mmu_start_addr + offsetInHeap;
            }
        }
        else
        {
            phyAddr[u8FrameCnt]                         = mi_sys_Cpu2Miu_BusAddr(pstMmaAllocator->heap_base_cpu_bus_addr + offsetInHeap);
            pstMmaAllocation->stdBufAllocation.bMmuAddr = FALSE;
        }
        u8FrameCnt++;
        if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE && u8FrameCnt < pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum)
            continue;
        break;
    }

    pstMmaAllocation->length          = sizeToAlloc;
    pstMmaAllocation->pstMMAAllocator = pstMmaAllocator;
    pstMmaAllocation->bufCnt          = u8FrameCnt;
    generic_allocation_init(&pstMmaAllocation->stdBufAllocation, &g_mmaAllocationOps);
    MI_SYS_Buf_MgrFillBufinfo(&pstMmaAllocation->stdBufAllocation.stBufInfo, pstBufConfig, &stFrameDataInfo, phyAddr, u8FrameCnt);
    CamOsTsemUp(&pstMmaAllocator->semlock);

    CamOsTsemDown(&g_miSysMmaHeapPhyHashSemalock);
    CAM_OS_HASH_ADD(g_mi_sys_mma_heap_phy_hash, &pstMmaAllocation->hentry, phyAddr[0]);
    CamOsTsemUp(&g_miSysMmaHeapPhyHashSemalock);

    if (pstBufExtraConf->bClearPadding && pstMmaAllocation->stdBufAllocation.stBufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
        MI_SYS_Buf_ClearFramebufPadingArea(&pstMmaAllocation->stdBufAllocation.stBufInfo.stFrameData, &pstBufConfig->stFrameCfg, pstBufExtraConf);

    pstAllocator->ops->OnRef(pstAllocator);

    return &pstMmaAllocation->stdBufAllocation;

failed:
    for (i = 0; i < u8FrameCnt; i++)
        MI_SYS_Chunk_Free(&pstMmaAllocator->chunk_mgr, pstMmaAllocation->offset_in_heap[i]);
    CamOsMemCacheFree(&g_miSysMmaAllocationCachep, pstMmaAllocation);
    CamOsTsemUp(&pstMmaAllocator->semlock);

    return NULL;
}

inline int MI_SYS_Mma_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig)
{
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;

    MI_SYS_BUG_ON(1090, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(1092, !pstBufConfig);
    pstMmaAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Mma_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(1096, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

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

    MI_SYS_BUG_ON(1113, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    pstMmaAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Mma_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(1117, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(1118, CamOsAtomicRead(&pstMmaAllocator->stdAllocator.ref_cnt));
    MI_SYS_BUG_ON(1119, CAM_OS_LIST_EMPTY(&pstMmaAllocator->list));

    CamOsTsemDown(&g_mmaListSemlock);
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
    MI_SYS_BUG_ON(1148, !findAllocatorInHeapList);
    CamOsTsemUp(&g_mmaListSemlock);

    CamOsTsemDown(&pstMmaAllocator->semlock);
    if (pstMmaAllocator->heap_name[0])
        mi_sys_allocator_proc_remove_allocator((MI_U8 *)pstMmaAllocator->heap_name);
    MI_SYS_Chunk_DeInit(&pstMmaAllocator->chunk_mgr);
    MI_SYS_Mma_Free(mi_sys_Cpu2Miu_BusAddr(pstMmaAllocator->heap_base_cpu_bus_addr));
    CamOsTsemUp(&pstMmaAllocator->semlock);
    CamOsTsemDeinit(&pstMmaAllocator->semlock);
    MI_SYS_FILL_LINE_NUM(1164, pstMmaAllocator, sizeof(*pstMmaAllocator));
    CamOsMemRelease(pstMmaAllocator);

    return MI_SUCCESS;
}

inline void MI_SYS_Mma_AllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;
    MI_SYS_Mma_Allocator_t *    pstMmaAllocator;

    MI_SYS_BUG_ON(1173, !pst_allocation);
    MI_SYS_BUG_ON(1174, CamOsAtomicRead(&pst_allocation->ref_cnt));

    pstMmaAllocation = CAM_OS_CONTAINER_OF(pst_allocation, MI_SYS_Mma_BufAllocation_t, stdBufAllocation);
    pstMmaAllocator  = pstMmaAllocation->pstMMAAllocator;
    MI_SYS_BUG_ON(1180, !pstMmaAllocator || pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    _MI_SYS_Mma_AllocatorFreeAllocation(pstMmaAllocator, pstMmaAllocation);
}

static inline void *_MI_SYS_Mma_AllocatorMapUsr(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_SYS_Mma_BufAllocation_t *pstMmaAllocation)
{
    int                    ret;
    long long unsigned int cpuBusAddr;
    long unsigned int      length;
    void *                 userMapPtr = NULL;
    MI_U8                  u8FrameCnt = 0;
    int                    i;

    MI_SYS_BUG_ON(1196, !pstMmaAllocation);

    do
    {
        if (pst_mma_allocator->mmu_start_addr)
            cpuBusAddr = mi_sys_Miu2Cpu_BusAddr(pst_mma_allocator->mmu_start_addr) + pstMmaAllocation->offset_in_heap[u8FrameCnt];
        else
            cpuBusAddr = pst_mma_allocator->heap_base_cpu_bus_addr + pstMmaAllocation->offset_in_heap[u8FrameCnt];

        if (!strcmp(mi_sys_GetPlatformName(), "M6") && mi_sys_Cpu2Miu_BusAddr(cpuBusAddr) >= MI_SYS_MMU_BASE_ADDR)
            cpuBusAddr = mi_sys_Cpu2Miu_BusAddr(cpuBusAddr) + 0x100000000ULL;

        length = pstMmaAllocation->length;
        MI_SYS_BUG_ON(1218, cpuBusAddr & MI_SYS_BUS_ALIGN_MASK || length & MI_SYS_BUS_ALIGN_MASK);

        ret = MI_SYS_Vma_UserMap(cpuBusAddr, length, &userMapPtr, (void *)(pstMmaAllocation + u8FrameCnt), 0);
        if (ret)
        {
            DBG_WRN(1223, "fail,error\n");
            for (i = 0; i < u8FrameCnt; i++)
            {
                MI_SYS_Vma_UserUnmap((void *)(pstMmaAllocation + i), FALSE);
                pstMmaAllocation->user_map_ptr[i] = 0;
            }
            return NULL;
        }
        if (pst_mma_allocator->bEnableMmuDebug)
            userMapPtr = userMapPtr + pstMmaAllocation->length - pstMmaAllocation->real_size;
        pstMmaAllocation->user_map_ptr[u8FrameCnt] = (long unsigned int)userMapPtr;
        u8FrameCnt++;
    } while (u8FrameCnt < pstMmaAllocation->bufCnt);

    if (u8FrameCnt == 1 && pstMmaAllocation->stdBufAllocation.stBufInfo.eBufType != E_MI_SYS_BUFDATA_MULTIPLANE)
        return userMapPtr;

    return (void *)pstMmaAllocation->user_map_ptr;
}

static inline void _MI_SYS_Mma_AllocatorUnmapUsr(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_SYS_Mma_BufAllocation_t *pstMmaAllocation)
{
    int i;

    MI_SYS_BUG_ON(1253, !pstMmaAllocation);
    for (i = 0; i < pstMmaAllocation->bufCnt; i++)
        MI_SYS_Vma_UserUnmap((void *)(pstMmaAllocation + i), FALSE);
}

inline void *MI_SYS_Mma_AllocationMapUser(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;

    MI_SYS_BUG_ON(1264, !pstAllocation);
    pstMmaAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Mma_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(1266, !pstMmaAllocation->pstMMAAllocator || pstMmaAllocation->pstMMAAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    return _MI_SYS_Mma_AllocatorMapUsr(pstMmaAllocation->pstMMAAllocator, pstMmaAllocation);
}

inline void MI_SYS_Mma_AllocationUnmapUser(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;

    MI_SYS_BUG_ON(1273, !pstAllocation);
    pstMmaAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Mma_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(1275, !pstMmaAllocation->pstMMAAllocator || pstMmaAllocation->pstMMAAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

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

    MI_SYS_BUG_ON(1294, !pstBufConfig);
    MI_SYS_BUG_ON(1295, !pstBufExtraConf);

    if (mma_heap_name && mma_heap_name[0])
    {
        CamOsTsemDown(&g_mmaListSemlock);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
        {
            pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
            if (!strncmp(pstMmaAllocator->heap_name, mma_heap_name, max(strlen(mma_heap_name), strlen(pstMmaAllocator->heap_name))))
            {
                checkExist = TRUE;
                break;
            }
        }
        CamOsTsemUp(&g_mmaListSemlock);
        if (!checkExist)
        {
            DBG_ERR(1315, "Invalid mma_heap_name %s ,  please input real mma heap name or NULL !!!!\n", mma_heap_name);
            DBG_ERR(1316, "You can get real mma heap name from cat /proc/cmdline .\n");
            return NULL;
        }
    }

    CamOsTsemDown(&g_mmaListSemlock);
    if (checkExist)
    {
        pstMmaAllocator->stdAllocator.v2Private = v2Private;
        pstMmaAllocation = MI_SYS_Mma_AllocatorAlloc(&pstMmaAllocator->stdAllocator, buf_name, pstBufConfig, pstBufExtraConf, pstAllocInfo);
        if (!pstMmaAllocation)
            DBG_ERR(1331, "Alloc buf:%s in mma fail!", buf_name);
        CamOsTsemUp(&g_mmaListSemlock);
        return pstMmaAllocation;
    }

    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        if ((!mma_heap_name || !mma_heap_name[0]) && strncmp("MMU_MMA", pstMmaAllocator->heap_name, strlen("MMU_MMA"))
            && strncmp("mma_heap_codec", pstMmaAllocator->heap_name, strlen("mma_heap_codec"))
            && strncmp("mma_heap_ipu", pstMmaAllocator->heap_name, strlen("mma_heap_ipu"))
            && strncmp("mma_heap_dsp", pstMmaAllocator->heap_name, strlen("mma_heap_dsp"))
            && strncmp("imi_mma_heap", pstMmaAllocator->heap_name, strlen("imi_mma_heap")))
        {
            pstMmaAllocator->stdAllocator.v2Private = v2Private;
            pstMmaAllocation = MI_SYS_Mma_AllocatorAlloc(&pstMmaAllocator->stdAllocator, buf_name, pstBufConfig, pstBufExtraConf, pstAllocInfo);
            if (pstMmaAllocation)
            {
                CamOsTsemUp(&g_mmaListSemlock);
                return pstMmaAllocation;
            }
        }
    }
    CamOsTsemUp(&g_mmaListSemlock);

    return NULL;
}

static inline void *_MI_SYS_Mma_AllocatorVmapKern(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_SYS_Mma_BufAllocation_t *pstMmaAllocation)
{
    int                    ret;
    long long unsigned int startAddr;
    long unsigned int      length;
    void *                 kernVmapPtr;
    MI_U8                  u8FrameCnt = 0;

    MI_SYS_BUG_ON(1385, !pstMmaAllocation);
    if (pstMmaAllocation->kern_vmap_ptr[0])
    {
        if (pstMmaAllocation->bufCnt > 1)
            return (void *)pstMmaAllocation->kern_vmap_ptr;
        return (void *)pstMmaAllocation->kern_vmap_ptr[0];
    }

    do
    {
        if (pst_mma_allocator->mmu_start_addr)
            startAddr = mi_sys_Miu2Cpu_BusAddr(pst_mma_allocator->mmu_start_addr) + pstMmaAllocation->offset_in_heap[u8FrameCnt];
        else
            startAddr = pst_mma_allocator->heap_base_cpu_bus_addr + pstMmaAllocation->offset_in_heap[u8FrameCnt];

        if (!strcmp(mi_sys_GetPlatformName(), "M6") && mi_sys_Cpu2Miu_BusAddr(startAddr) >= MI_SYS_MMU_BASE_ADDR)
            startAddr = mi_sys_Cpu2Miu_BusAddr(startAddr) + 0x100000000ULL;

        length = pstMmaAllocation->length;
        MI_SYS_BUG_ON(1421, startAddr & MI_SYS_BUS_ALIGN_MASK || length & MI_SYS_BUS_ALIGN_MASK);

        ret = MI_SYS_Vma_MapVmapKern(startAddr, length, &kernVmapPtr, 0);
        if (ret)
        {
            DBG_ERR(1426, " fail\n");
            return NULL;
        }
        if (pst_mma_allocator->bEnableMmuDebug)
            kernVmapPtr = kernVmapPtr + pstMmaAllocation->length - pstMmaAllocation->real_size;
        pstMmaAllocation->kern_vmap_ptr[u8FrameCnt] = (long unsigned int)kernVmapPtr;
        MI_SYS_BUG_ON(1435, !kernVmapPtr);
        u8FrameCnt++;
    } while (u8FrameCnt < pstMmaAllocation->bufCnt);

    if (u8FrameCnt == 1)
        return (void *)pstMmaAllocation->kern_vmap_ptr[0];

    return (void *)pstMmaAllocation->kern_vmap_ptr;
}

inline void *MI_SYS_Mma_AllocationVmapKern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;

    MI_SYS_BUG_ON(1448, !pstAllocation);
    pstMmaAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Mma_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(1450, !pstMmaAllocation->pstMMAAllocator || pstMmaAllocation->pstMMAAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    return _MI_SYS_Mma_AllocatorVmapKern(pstMmaAllocation->pstMMAAllocator, pstMmaAllocation);
}

inline void MI_SYS_Mma_AllocationVunmapKern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_BUG_ON(1457, !pstAllocation);
    MI_SYS_BUG_ON(1458, pstAllocation->ops.vunmap_kern != g_mmaAllocationOps.vunmap_kern);
}

bool MI_SYS_Mma_IsEnableDebugMMU(void)
{
    return gstMiSysModParam.debugMmu;
}

static MI_S32 _MI_SYS_Mma_AllocatorProcDumpInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Mma_Allocator_t *pst_mma_allocator)
{
    struct CamOsListHead_t *pos;
    MI_SYS_Chunk_Mgr_t *    pstChunkMgr;

    MI_SYS_BUG_ON(1473, !pst_mma_allocator);

    handle.OnPrintOut(handle, "heap_info:\n");
    handle.OnPrintOut(handle, "%20s%20s%20s%20s\n", "heap_name", "pa_start", "length", "avail");
    handle.OnPrintOut(handle, "%20s%20llx%20lx%20lx\n", pst_mma_allocator->heap_name, pst_mma_allocator->heap_base_cpu_bus_addr, pst_mma_allocator->length,
                      pst_mma_allocator->chunk_mgr.avail + pst_mma_allocator->length - pst_mma_allocator->chunk_mgr.length);
    handle.OnPrintOut(handle, "heap_param:\n");
    handle.OnPrintOut(handle, "%20s%20s\n", "mmuEnable", "freeEntryNum");
    handle.OnPrintOut(handle, "%20d%20x\n", pst_mma_allocator->mmu_start_addr ? 1 : 0,
                      pst_mma_allocator->bEnableMmu ? pst_mma_allocator->pstMmaMmuInfo->free_list_length : 0);

    CamOsTsemDown(&pst_mma_allocator->semlock);
    MI_SYS_Chunk_DumpMgr(handle, &pst_mma_allocator->chunk_mgr, NULL);
    if (g_bShowPrivMmaChunk)
    {
        CAM_OS_LIST_FOR_EACH(pos, &pst_mma_allocator->chunk_mgr.children_list)
        {
            pstChunkMgr = CAM_OS_LIST_ENTRY(pos, MI_SYS_Chunk_Mgr_t, children_list);
            MI_SYS_CHECK_MAGIC(1501, pstChunkMgr, MI_SYS_Chunk_Mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);
            MI_SYS_BUG_ON(1502, pstChunkMgr->length <= 0);
            MI_SYS_Chunk_DumpMgr(handle, pstChunkMgr, pst_mma_allocator);
        }
    }
    CamOsTsemUp(&pst_mma_allocator->semlock);

    return MI_SUCCESS;
}

inline MI_S32 MI_SYS_Mma_AllocatorProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    MI_SYS_Mma_Allocator_t *targetPstMmaAllocator = (MI_SYS_Mma_Allocator_t *)private;
    MI_SYS_Mma_Allocator_t *pstMmaAllocator, *tmpPstMmaAllocator;
    struct CamOsListHead_t *pos, *posCh;

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(1522, !pstMmaAllocator);
        if (pstMmaAllocator == targetPstMmaAllocator || !targetPstMmaAllocator)
        {
            _MI_SYS_Mma_AllocatorProcDumpInfo(handle, pstMmaAllocator);
            CAM_OS_LIST_FOR_EACH(posCh, &pstMmaAllocator->children_list)
            {
                tmpPstMmaAllocator = CAM_OS_LIST_ENTRY(posCh, MI_SYS_Mma_Allocator_t, list);
                _MI_SYS_Mma_AllocatorProcDumpInfo(handle, tmpPstMmaAllocator);
            }
            if (targetPstMmaAllocator)
                break;
        }
    }
    CamOsTsemUp(&g_mmaListSemlock);
    MI_SYS_Cmd_CmdqMemDumpInfo(handle);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Mma_AllocatorProcDumpAttrForDev(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *private)
{
    handle.OnPrintOut(handle, "\n-----------------------------------mma allocator info for Devid:%d-----------------------------------\n", u32DevId);

    return MI_SYS_Mma_AllocatorProcDumpAttr(handle, private);
}
