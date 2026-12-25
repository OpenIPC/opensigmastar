#include <linux/seq_file.h>
#include <linux/string.h>

#include "mi_debug.h"
#include "mi_debug_sys_proc.h"
#include "../sys/mi_sys_adaptor_heap.h"
#include "../sys/mi_sys_cmdq.h"
#include "../sys/mi_sys_meta_heap.h"
#include "../sys/mi_sys_mma_heap.h"
#include "../sys/hal_common/hal_cmdq_misc.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "drv_miu.h"

#define BUFINFO_MAGIC_NUM  0x4d4e
#define META_POOL_SIZE     0x8000
#define META_DATA_SIZE_MAX 0x100


typedef struct
{
    MI_BOOL                      bHalInit;
    mi_sys_ModuleDevProcfsOps_t *pstOps;
} MI_SYS_ModuleDevDbgOps_t;

typedef struct
{
    MI_PHY   phyAddr;
    MI_U32   u32Length;
    MI_S32   s32CmdqId;
    MI_S32   s32Pid;
    MI_U8    u8DevId;
    MI_U8    u8Used;
    char     szModule[32];
} MI_SYS_CmdqBufEntry_t;

MI_SYS_ModRefDbgParam_t *g_pstSysModRefDbgParam;

static MI_SYS_ModuleDevDbgOps_t g_astModuleDbgOps[E_MI_MODULE_ID_MAX];
static CamOsRwsem_t             g_stDbgRwsem;

MI_S32 MI_SYS_Proc_Debug_Register(MI_ModuleId_e eModuleId, mi_sys_ModuleDevProcfsOps_t *pRegFunc, void ***pModParam)
{
    MI_SYS_ModuleDevDbgOps_t *pstReg;

    if (eModuleId >= E_MI_MODULE_ID_MAX || !pRegFunc)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pModParam)
    {
        *pModParam = &g_pstSysModRefDbgParam->pModParam[eModuleId];
    }
    pstReg = &g_astModuleDbgOps[eModuleId];
    if (!pstReg->bHalInit && pRegFunc->OnDbgHalInit)
    {
        pRegFunc->OnDbgHalInit();
    }
    pstReg->bHalInit = TRUE;
    pstReg->pstOps   = pRegFunc;
    return MI_SUCCESS;
}

void MI_SYS_Proc_Debug_UnRegister(MI_ModuleId_e eModuleId)
{
    MI_SYS_ModuleDevDbgOps_t *pstReg;

    if (eModuleId >= E_MI_MODULE_ID_MAX)
    {
        return;
    }
    pstReg = &g_astModuleDbgOps[eModuleId];
    if (pstReg->pstOps && pstReg->pstOps->OnDbgHalDeInit)
    {
        pstReg->pstOps->OnDbgHalDeInit();
    }
    pstReg->bHalInit = FALSE;
    pstReg->pstOps   = NULL;
}

static MI_S32 _MI_SYS_Proc_DevOnPrintOutSeqWrite(MI_SYS_DEBUG_HANDLE_t handle, char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    seq_vprintf(handle.file, fmt, args);
    va_end(args);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Proc_DevOnPrintOutVprintk(MI_SYS_DEBUG_HANDLE_t handle, char *fmt, ...)
{
    char    szLine[256];
    va_list args;

    va_start(args, fmt);
    CamOsVsnprintf(szLine, sizeof(szLine), fmt, args);
    va_end(args);
    CamOsPrintf("%s", szLine);
    return MI_SUCCESS;
}

static MI_BOOL _MI_SYS_Proc_DevHasCommonInfo(MI_ModuleId_e eModuleId)
{
    switch (eModuleId)
    {
        case E_MI_MODULE_ID_IVE:
        case E_MI_MODULE_ID_RGN:
        case E_MI_MODULE_ID_FB:
        case E_MI_MODULE_ID_HDMI:
        case E_MI_MODULE_ID_GFX:
        case E_MI_MODULE_ID_PANEL:
        case E_MI_MODULE_ID_CIPHER:
            return FALSE;
        default:
            return TRUE;
    }
}

static void _MI_SYS_Proc_DevCommonRead(CamProcSeqFile_t *q, void *pData)
{
    MI_SYS_DEBUG_HANDLE_t        handle    = {.OnPrintOut = _MI_SYS_Proc_DevOnPrintOutSeqWrite, .file = q};
    MI_SYS_ModDev_t *            pstModDev = ((DRV_PROC_ITEM_S *)pData)->pstModDev;
    mi_sys_ModuleDevProcfsOps_t *pstOps;
    MI_S32 (*apfnDump[4])(MI_SYS_DEBUG_HANDLE_t, MI_U8, void *);
    MI_S32 s32Ret;
    MI_U32 i;

    CamOsRwsemDownRead(&g_stDbgRwsem);
    pstOps = pstModDev->eModuleId < E_MI_MODULE_ID_MAX ? g_astModuleDbgOps[pstModDev->eModuleId].pstOps : NULL;
    if (_MI_SYS_Proc_DevHasCommonInfo(pstModDev->eModuleId))
    {
        MI_SYS_Proc_DevDumpDevCommonInfo(handle, pstModDev->u8DevId, pstModDev);
        MI_SYS_Proc_DevDumpChnCommonInfo(handle, pstModDev->u8DevId, pstModDev);
        MI_SYS_Proc_DevDumpInputportCommonInfo(handle, pstModDev->u8DevId, pstModDev);
        MI_SYS_Proc_DevDumpOutputportCommonInfo(handle, pstModDev->u8DevId, pstModDev);
    }
    if (pstOps)
    {
        apfnDump[0] = pstOps->OnDumpDevAttr;
        apfnDump[1] = pstOps->OnDumpChannelAttr;
        apfnDump[2] = pstOps->OnDumpInputPortAttr;
        apfnDump[3] = pstOps->OnDumpOutPortAttr;
        for (i = 0; i < 4; i++)
        {
            s32Ret = apfnDump[i] ? apfnDump[i](handle, pstModDev->u8DevId, pstModDev->pUsrData) : MI_SUCCESS;
            if (s32Ret != MI_SUCCESS)
            {
                CamProcSeqPrintf(q, "%s: step %d of module %d returned 0x%x\n", __FUNCTION__, i, pstModDev->eModuleId, s32Ret);
                break;
            }
        }
    }
    CamOsRwsemUpRead(&g_stDbgRwsem);
}

static void _MI_SYS_Proc_NoCommand(char *pBuf, int nLen, void *pData)
{
    CamOsPrintf("mi_debug: this module only reads the status, it has no commands\n");
}

static void _MI_SYS_Chunk_DumpLine(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Chunk_Info_t *pstChunk)
{
    MI_SYS_DevChn_t *pstChn;
    MI_SYS_ModDev_t *pstModDev;
    MI_ModuleId_e    eModuleId    = E_MI_MODULE_ID_SYS;
    MI_S32           s32Pid       = -1;
    char             szModule[32] = "mi_sys";
    char *           pszName      = "NA";

    if (pstChunk->used == 1)
    {
        pszName = pstChunk->buf_name[0] ? pstChunk->buf_name : pstChunk->task_comm;
        if ((pstChunk->v2Private & 0xffff) == BUFINFO_MAGIC_NUM)
        {
            pstChn = g_pstSysModRefDbgParam->MI_SYS_Debug_GetDevChnInfo(pstChunk->v2Private);
            if (pstChn)
            {
                s32Pid    = pstChn->s32Pid;
                eModuleId = pstChn->pstModDev->eModuleId;
            }
            else
            {
                pstModDev = (MI_SYS_ModDev_t *)(MI_VIRT)(pstChunk->v2Private >> 32);
                eModuleId = pstModDev ? pstModDev->eModuleId : E_MI_MODULE_ID_SYS;
            }
            MI_COMMON_ModuleIdToPrefixName(eModuleId, szModule);
        }
    }
    DBG_OUT("%20lx%20lx%20x%20s%20d%20s\n", pstChunk->offset, pstChunk->length, pstChunk->used, pszName, s32Pid, szModule);
}

void MI_SYS_Chunk_DumpMgr(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Chunk_Mgr_t *pstChunkMgr, MI_SYS_Mma_Allocator_t *pstParent)
{
    MI_SYS_Chunk_Info_t *pstChunk;
    char                 szName[48] = "main_";

    if (pstParent)
    {
        CamOsSnprintf(szName, sizeof(szName), "(%s)sub_", (char *)CAM_OS_CONTAINER_OF(pstChunkMgr, MI_SYS_DevChnPrivateMMAHeap_t, privheap_chunk_mgr)->au8MmaName);
    }
    CamOsTsemDown(&pstChunkMgr->semlock);
    DBG_OUT("\n%schunk_mgr:\n", szName);
    DBG_OUT("%20s%20s%20s%20s%20s%20s\n", "pa_start", "length", "avail", "used", "HighPeak", "LowPeak");
    DBG_OUT("%20llx%20lx%20lx%20lx%20lx%20lx\n", pstChunkMgr->phyBaseAddress, pstChunkMgr->length, pstChunkMgr->avail, pstChunkMgr->length - pstChunkMgr->avail, (long)CamOsAtomicRead(&pstChunkMgr->atomHighPeakSize), (long)CamOsAtomicRead(&pstChunkMgr->atomLowPeakSize));
    DBG_OUT("\n%20s\n", "          ------------------------------------------------------------------------------------------------------------------");
    DBG_OUT("%20s%20s%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name", "pid", "Module");
    for (pstChunk = pstChunkMgr->chunks; pstChunk; pstChunk = pstChunk->next)
    {
        _MI_SYS_Chunk_DumpLine(handle, pstChunk);
    }
    CamOsTsemUp(&pstChunkMgr->semlock);
}

static void _MI_SYS_Mma_DumpHeap(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Mma_Allocator_t *pstAllocator)
{
    MI_SYS_Chunk_Mgr_t *pstChunkMgr;

    DBG_OUT("heap_info:\n");
    DBG_OUT("%20s%20s%20s%20s\n", "heap_name", "pa_start", "length", "avail");
    DBG_OUT("%20s%20llx%20lx%20lx\n", pstAllocator->heap_name, pstAllocator->heap_base_cpu_bus_addr, pstAllocator->length, pstAllocator->length - pstAllocator->chunk_mgr.length + pstAllocator->chunk_mgr.avail);
    DBG_OUT("heap_param:\n");
    DBG_OUT("%20s%20s\n", "mmuEnable", "freeEntryNum");
    DBG_OUT("%20d%20x\n", pstAllocator->mmu_start_addr ? 1 : 0, 0);
    CamOsMutexLock(&pstAllocator->semlock);
    MI_SYS_Chunk_DumpMgr(handle, &pstAllocator->chunk_mgr, NULL);
    if (g_pstSysModRefDbgParam->g_bShowPrivMmaChunk)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstChunkMgr, &pstAllocator->chunk_mgr.children_list, children_list)
        {
            MI_SYS_Chunk_DumpMgr(handle, pstChunkMgr, pstAllocator);
        }
    }
    CamOsMutexUnlock(&pstAllocator->semlock);
}

static MI_U32 _MI_SYS_Cmdq_CollectBuffers(MI_SYS_CmdqBufEntry_t *pstInfo, MI_U32 u32Max)
{
    MI_SYS_ModDev_t *        pstModDev;
    MI_SYS_DevPass_t *       pstPass;
    CmdqInterfacePriv_t *    pstPriv;
    MI_SYS_CmdqBufEntry_t  stNew;
    MI_U32                 u32Num = 0;
    MI_U32                 i;
    MI_U32                 j;

    CamOsRwsemDownRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstModDev, &g_pstSysModRefDbgParam->g_miSysGlobalDevList, listModDev)
    {
        for (i = 0; i < pstModDev->u8DevPassNum && u32Num < u32Max; i++)
        {
            pstPass = &pstModDev->pstDevPasses[i];
            if (!pstPass->pstLastCmdQ || !pstPass->pstLastCmdQ->pstInterfaceData)
            {
                continue;
            }
            pstPriv = ((MHAL_CMDQ_CmdqInterface_t *)pstPass->pstLastCmdQ->pstInterfaceData)->pCtx;
            CamOsMemset(&stNew, 0, sizeof(stNew));
            stNew.phyAddr   = pstPriv->tCmdqBuf.BufPhy;
            stNew.u32Length = pstPriv->tCmdqBuf.nBufSize;
            stNew.s32CmdqId = pstPass->pstLastCmdQ->s32CmdqId;
            stNew.u8Used    = pstPriv->bUsed;
            stNew.u8DevId   = pstModDev->u8DevId;
            stNew.s32Pid    = pstPass->pstLastNeedToBarrierChnPass ? pstPass->pstLastNeedToBarrierChnPass->pstDevChn->s32Pid : 0;
            MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, stNew.szModule);
            for (j = u32Num++; j && pstInfo[j - 1].phyAddr > stNew.phyAddr; j--)
            {
                pstInfo[j] = pstInfo[j - 1];
            }
            pstInfo[j] = stNew;
        }
    }
    CamOsRwsemUpRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    return u32Num;
}

static void _MI_SYS_Cmdq_DumpBuffers(MI_SYS_DEBUG_HANDLE_t handle)
{
    MI_SYS_CmdqBufEntry_t *pstInfo;
    MI_U32                 u32Size = 0;
    MI_PHY                 phyBase = 0;
    MI_PHY                 phyEnd;
    MI_U32                 u32Free;
    MI_U32                 u32IdMask = 0;
    MI_U32                 u32Num;
    MI_U32                 i;

    pstInfo = CamOsMemAlloc(32 * sizeof(*pstInfo));
    if (!pstInfo)
    {
        return;
    }
    g_pstSysModRefDbgParam->MI_SYS_Debug_Cmdq_GetBufMap(&u32Size, &phyBase);
    u32Num  = _MI_SYS_Cmdq_CollectBuffers(pstInfo, 32);
    u32Free = u32Size;
    if (u32Num && (pstInfo[0].phyAddr < phyBase || pstInfo[0].phyAddr >= phyBase + u32Size))
    {
        phyBase = pstInfo[0].phyAddr;
    }
    for (i = 0; i < u32Num; i++)
    {
        if (!(u32IdMask & (1 << pstInfo[i].s32CmdqId)))
        {
            u32Free -= pstInfo[i].u32Length;
        }
        u32IdMask |= 1 << pstInfo[i].s32CmdqId;
    }

    DBG_OUT("\n(CMDMEM)sub_chunk_mgr:\n");
    DBG_OUT("%20s%20s%20s\n", "pa_start", "length", "avail");
    DBG_OUT("%20llx%20x%20x\n", phyBase, u32Size, u32Free);
    if (u32Num)
    {
        DBG_OUT("\n%20s\n", "          ------------------------------------------------------------------------------------------------------------------");
        DBG_OUT("%20s%20s%20s%20s%20s%20s\n", "offset", "length", "used_flag", "cmdq_id", "pid", "ModDev");
        for (i = 0, phyEnd = phyBase; i < u32Num; i++)
        {
            if (pstInfo[i].phyAddr > phyEnd)
            {
                DBG_OUT("%20llx%20llx%20d%20d%20d%20s\n", phyEnd - phyBase, pstInfo[i].phyAddr - phyEnd, 0, -1, -1, "NA");
            }
            DBG_OUT("%20llx%20x%20d%20d%20d%20s%d\n", pstInfo[i].phyAddr - phyBase, pstInfo[i].u32Length, pstInfo[i].u8Used, pstInfo[i].s32CmdqId, pstInfo[i].s32Pid, pstInfo[i].szModule, pstInfo[i].u8DevId);
            if (pstInfo[i].phyAddr + pstInfo[i].u32Length > phyEnd)
            {
                phyEnd = pstInfo[i].phyAddr + pstInfo[i].u32Length;
            }
        }
        if (phyEnd < phyBase + u32Size)
        {
            DBG_OUT("%20llx%20llx%20d%20d%20d%20s\n", phyEnd - phyBase, phyBase + u32Size - phyEnd, 0, -1, -1, "NA");
        }
    }
    CamOsMemRelease(pstInfo);
}

MI_S32 MI_SYS_Mma_AllocatorProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *pPrivate)
{
    MI_SYS_Mma_Allocator_t *pstAllocator = pPrivate;
    MI_SYS_Mma_Allocator_t *pstChild;

    _MI_SYS_Mma_DumpHeap(handle, pstAllocator);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChild, &pstAllocator->children_list, list)
    {
        _MI_SYS_Mma_DumpHeap(handle, pstChild);
    }
    _MI_SYS_Cmdq_DumpBuffers(handle);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Adaptor_AllocatorProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *pPrivate)
{
    MI_SYS_Adaptor_Allocator_t *pstAllocator = pPrivate;
    MI_S32                      s32Ret       = MI_SUCCESS;

    CamOsTsemDown(&pstAllocator->semlock);
    if (pstAllocator->stCustOps.procfs_dump_attr && pstAllocator->pCustPrivateData)
    {
        s32Ret = pstAllocator->stCustOps.procfs_dump_attr(handle, pstAllocator->pCustPrivateData);
    }
    CamOsTsemUp(&pstAllocator->semlock);
    return s32Ret;
}

static MI_S32 _MI_SYS_Meta_AllocatorProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *pPrivate)
{
    MI_SYS_Meta_Allocator_t *    pstAllocator = pPrivate;
    MI_SYS_Meta_BufAllocation_t *pstAllocation;
    MI_U32                     u32Free = 0;

    DBG_OUT("===================  start meta_info  ================================\n");
    CamOsTsemDown(&pstAllocator->semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstAllocation, &pstAllocator->list_of_free_allocations, list_in_free_list)
    {
        u32Free++;
    }
    DBG_OUT("basic info:\n");
    DBG_OUT("each meta data size:%d    total_count_with_metadatasize  %d    total_free_count_with_metadatasize:%u\n", META_DATA_SIZE_MAX, META_POOL_SIZE / META_DATA_SIZE_MAX, u32Free);
    DBG_OUT("meta info :\n");
    DBG_OUT("ref_cnt=%d  \n", CamOsAtomicRead(&pstAllocator->stdAllocator.ref_cnt));
    DBG_OUT("each allocation info:\n");
    DBG_OUT("offset_in_pool   length    phy_addr       va_in_kern        real_used_flag\n");
    CAM_OS_LIST_FOR_EACH_ENTRY(pstAllocation, &pstAllocator->list_of_all_allocations, list_in_all_list)
    {
        DBG_OUT("0x%lx        0x%lx         0x%llx      %px             ", pstAllocation->offset_in_pool, pstAllocation->length, pstAllocation->cpu_bus_addr, pstAllocation->va_in_kern);
        DBG_OUT(CAM_OS_LIST_EMPTY(&pstAllocation->list_in_free_list) ? "1\n" : "0\n");
    }
    CamOsTsemUp(&pstAllocator->semlock);
    DBG_OUT("===================  end meta_info  ================================\n");
    return MI_SUCCESS;
}

static void _MI_SYS_Proc_AllocatorReadProc(CamProcSeqFile_t *q, void *pData)
{
    MI_SYS_DEBUG_HANDLE_t  handle  = {.OnPrintOut = _MI_SYS_Proc_DevOnPrintOutSeqWrite, .file = q};
    ALLOCATOR_PROC_ITEM_S *pstItem = pData;

    CamOsRwsemDownRead(&g_stDbgRwsem);
    switch (pstItem->eAllocatorProcType)
    {
        case E_ALLOCATOR_PROC_MMA:
            MI_SYS_Mma_AllocatorProcDumpAttr(handle, pstItem->allocator_private_data);
            break;
        case E_ALLOCATOR_PROC_ADAPTOR:
            _MI_SYS_Adaptor_AllocatorProcDumpAttr(handle, pstItem->allocator_private_data);
            break;
        case E_ALLOCATOR_PROC_META:
            _MI_SYS_Meta_AllocatorProcDumpAttr(handle, pstItem->allocator_private_data);
            break;
        default:
            break;
    }
    CamOsRwsemUpRead(&g_stDbgRwsem);
}

static void _MI_SYS_Mprotect_KprotectStatus(CamProcSeqFile_t *m, void *pData)
{
    MI_BOOL                   bEnable    = FALSE;
    MI_BOOL                   bKprotect  = FALSE;
    unsigned int              u32Miu     = 0;
    long unsigned int         u32Offset  = 0;
    MI_SYS_Mprotect_Ranges_t *pstRanges  = NULL;
    MI_SYS_Mprotect_Range_t * pstRange;
    unsigned short *          pu16Id;
    char *                    pszName;

    g_pstSysModRefDbgParam->MI_SYS_Debug_MProtect_GetMiuInfo(&bEnable, &bKprotect, &pstRanges);
    if (!bEnable)
    {
        return;
    }
    CamProcSeqPrintf(m, "===================  start miu_protect_info  ================================\n");
    if (!bKprotect)
    {
        CamProcSeqPrintf(m, "Miu protect Mma Heap disabled\n");
    }
    if (lx_mem_size != (phys_addr_t)-1)
    {
        g_pstSysModRefDbgParam->MI_SYS_Debug_CpuBusAddrToMiuOffset(lx_mem_addr, &u32Miu, &u32Offset);
        CamProcSeqPrintf(m, "LX :\n");
        CamProcSeqPrintf(m, "cpu_start_addr:0x%llx    size:0x%llx\n", (MI_U64)lx_mem_addr, (MI_U64)lx_mem_size);
    }
    CamProcSeqPrintf(m, "\n\nmiu_index   miuBlockIndex   start_cpu_bus_pa   length\n");
    if (!pstRanges || u32Miu)
    {
        return;
    }
    CamOsMutexLock(&pstRanges->lock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstRange, &pstRanges->list_head, list_node)
    {
        CamProcSeqPrintf(m, "\n\n%15s%15s%25s%25s%20s\n", "miu_index", "miuBlockIndex", "start_cpu_bus_pa", "end_cpu_bus_pa", "length");
        CamProcSeqPrintf(m, "Hex: %10x%15x%25llx%25llx%20llx\n", u32Miu, pstRange->miuBlockIndex, pstRange->start_cpu_bus_pa, pstRange->start_cpu_bus_pa + pstRange->length, pstRange->length);
        CamProcSeqPrintf(m, "\n");
        CamProcSeqPrintf(m, "    MmuProtect IP white list:\n");
        CamProcSeqPrintf(m, "%15s%40s\n", "clientId", "name");
        for (pu16Id = sstar_miu_protect_list(pstRange->miuBlockIndex, 0); pu16Id && *pu16Id; pu16Id++)
        {
            pszName = sstar_miu_client_id_to_name(*pu16Id, 1);
            CamProcSeqPrintf(m, "%13s%02x%40s\n", "0x", *pu16Id, pszName ? pszName : "error");
        }
    }
    CamOsMutexUnlock(&pstRanges->lock);
}

static COMMON_PROC_PARAM_S g_stCommonProc = {
    .pfnReadProc  = _MI_SYS_Proc_DevCommonRead,
    .pfnWriteProc = _MI_SYS_Proc_NoCommand,
};

static COMMON_PROC_PARAM_S g_stAllocatorProc = {
    .pfnReadProc  = _MI_SYS_Proc_AllocatorReadProc,
    .pfnWriteProc = _MI_SYS_Proc_NoCommand,
};

void MI_SYS_Proc_Debug_Init(void)
{
    CamOsRwsemInit(&g_stDbgRwsem);
    g_pstSysModRefDbgParam                   = g_mi_sys_internal_apis.mi_sys_Debug_GetRefDbgParam();
    g_pstSysModRefDbgParam->pstAllocatorProc = &g_stAllocatorProc;
    g_pstSysModRefDbgParam->pstCommonProc    = &g_stCommonProc;
    if (!CamProcCreate("miu_protect", g_pstSysModRefDbgParam->g_pMma_proc, _MI_SYS_Mprotect_KprotectStatus, _MI_SYS_Proc_NoCommand, NULL))
    {
        CamOsPrintf("mi_debug: cannot create miu_protect\n");
    }
}

void MI_SYS_Proc_Debug_Deinit(void)
{
    CamProcRemoveEntry("miu_protect", g_pstSysModRefDbgParam->g_pMma_proc);
    g_pstSysModRefDbgParam->pstCommonProc    = NULL;
    g_pstSysModRefDbgParam->pstAllocatorProc = NULL;
    CamOsRwsemDownWrite(&g_stDbgRwsem);
    CamOsRwsemUpWrite(&g_stDbgRwsem);
    CamOsRwsemDeinit(&g_stDbgRwsem);
}
