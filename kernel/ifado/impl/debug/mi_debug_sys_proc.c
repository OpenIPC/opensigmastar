#include <linux/kernel.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "../sys/mi_sys_local.h"
#include "mi_debug.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../sys/mi_sys_inferGraph.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../sys/mi_sys_buf_mgr.h"
#include "../sys/mi_sys_adaptor_heap.h"
#include "../sys/hal_common/hashtable.h"
#include "../sys/hal_common/hal_cmdq_reg.h"
#include "../sys/hal_common/hal_cmdq_misc.h"
#include "../sys/hal_common/drvcmdq_stat.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "../sys/mi_sys_chunk.h"
#include "../sys/mi_sys_modparam.h"
#include "../sys/mi_sys_mma_heap.h"
#include "../sys/mi_sys_cmdq.h"
#include "../sys/mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "../sys/mi_sys_proc.h"
#include "../sys/mi_sys_mprotect.h"
#include "../sys/mi_sys_common_param.h"
#include "../sys/mi_sys_meta_heap.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "drv_miu.h"
#include "hal_debug.h"
#include "mi_debug_util.h"
#include "mi_debug_sys_proc.h"

#define SYS_PROC_LINE_LEN      256
#define SYS_PROC_ARG_MAX       20
#define SYS_PROC_META_SIZE     0x100
#define SYS_PROC_META_COUNT    0x80
#define SYS_PROC_MIU_ARG_NUM   7
#define SYS_PROC_MIU_LINE_LEN  256
#define SYS_PROC_CACHE_LINE    64
#define SYS_PROC_FILE_NAME_LEN 80
#define SYS_PROC_DUMP_FLAGS    (CAM_FS_O_WRONLY | CAM_FS_O_CREAT | CAM_FS_O_TRUNC)
#define SYS_PROC_CHUNK_DASHES  "          ------------------------------------------------------------------------------------------------------------------"

typedef struct
{
    MI_S32 (*OnDumpAllocatorAttr)(MI_SYS_DEBUG_HANDLE_t, void *);
    MI_S32 (*OnAllocatorExecCmd)(MI_SYS_DEBUG_HANDLE_t, allocator_echo_cmd_info_t *, void *);
} mi_sys_AllocatorProcfsOps_t;

typedef struct
{
    char *cmd;
    MI_U8 arg_num;
    FreeMemFunc freeMemFunc;
} MI_SYS_FreeLxMem_Cmd_t;

typedef struct
{
    MI_BOOL bInitFlag;
    mi_sys_ModuleDevProcfsOps_t *Ops;
} mi_sys_ModuleDevDbgParamOps_t;

typedef struct MI_SYS_DEBUG_CmdqBuf_s
{
    MI_PHY phyAddr;
    MI_U32 u32Size;
    MI_S32 s32CmdqId;
    MI_S32 s32Pid;
    MI_U8 u8DevId;
    char szModName[16];
    MI_BOOL bUsed;
    struct MI_SYS_DEBUG_CmdqBuf_s *pstPrev;
    struct MI_SYS_DEBUG_CmdqBuf_s *pstNext;
} MI_SYS_DEBUG_CmdqBuf_t;

MI_U32 MI_Debug_FreeReservedArea(ss_phys_addr_t start, ss_phys_addr_t end, int poison, const char *s);

MI_SYS_ModRefDbgParam_t *g_pstSysModRefDbgParam;

static mi_sys_ModuleDevDbgParamOps_t g_stModDebugParam[E_MI_MODULE_ID_MAX];

static char g_mmaHeapFile[SYS_PROC_LINE_LEN];

MI_S32 MI_SYS_Proc_Debug_Register(MI_ModuleId_e eModuleId, mi_sys_ModuleDevProcfsOps_t *pRegFunc, void ***pModParam)
{
    mi_sys_ModuleDevDbgParamOps_t *pstParam;

    MI_BUG_ON(78, eModuleId >= E_MI_MODULE_ID_MAX);
    pstParam = &g_stModDebugParam[eModuleId];
    if (pModParam)
        *pModParam = &g_pstSysModRefDbgParam->pModParam[eModuleId];
    if (!pRegFunc)
        return MI_ERR_SYS_FAILED;
    pstParam->Ops = CamOsMemAlloc(sizeof(*pstParam->Ops));
    if (!pstParam->Ops)
    {
        DBG_ERR(90, "fail to alloc mem\n");
        return MI_ERR_SYS_FAILED;
    }
    CamOsMemset(pstParam->Ops, 0, sizeof(*pstParam->Ops));
    CamOsMemcpy(pstParam->Ops, pRegFunc, sizeof(*pstParam->Ops));
    if (!pstParam->bInitFlag)
    {
        if (pstParam->Ops->OnDbgHalInit)
            pstParam->Ops->OnDbgHalInit();
        pstParam->bInitFlag = TRUE;
    }
    return MI_SUCCESS;
}

void MI_SYS_Proc_Debug_UnRegister(MI_ModuleId_e eModuleId)
{
    mi_sys_ModuleDevDbgParamOps_t *pstParam;

    MI_BUG_ON(111, eModuleId >= E_MI_MODULE_ID_MAX);
    pstParam = &g_stModDebugParam[eModuleId];
    if (pstParam->bInitFlag == TRUE)
    {
        if (pstParam->Ops->OnDbgHalDeInit)
            pstParam->Ops->OnDbgHalDeInit();
        pstParam->bInitFlag = FALSE;
    }
    if (pstParam->Ops)
    {
        CamOsMemRelease(pstParam->Ops);
        pstParam->Ops = NULL;
    }
}

static void MI_SYS_Proc_Debug_OnExecCmd(MI_ModuleId_e eModuleId, MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    mi_sys_ModuleDevProcfsOps_t *pstOps = g_stModDebugParam[eModuleId].Ops;

    if (pstOps && pstOps->OnExecCmd)
        pstOps->OnExecCmd(handle, u8DevId, argc, argv, pUsrData);
    else
        DBG_WRN(139, "The eModuleId is %d,The OnExecCmd is NULL,please check whether enable debug config or not\n", eModuleId);
}

MI_S32 MI_SYS_Proc_DevOnPrintOutVprintk(MI_SYS_DEBUG_HANDLE_t handle, char *data, ...)
{
    char szLine[SYS_PROC_LINE_LEN] = {0};
    va_list args;

    va_start(args, data);
    if (CamOsVsnprintf(szLine, sizeof(szLine), data, args) >= sizeof(szLine))
    {
        szLine[SYS_PROC_LINE_LEN - 1] = '\0';
        szLine[SYS_PROC_LINE_LEN - 2] = '\n';
        szLine[SYS_PROC_LINE_LEN - 3] = '.';
        szLine[SYS_PROC_LINE_LEN - 4] = '.';
        szLine[SYS_PROC_LINE_LEN - 5] = '.';
    }
    va_end(args);
    CamOsPrintf("%s", szLine);
    return MI_SUCCESS;
}

static MI_S32 MI_SYS_Proc_DevOnPrintOutSeqWrite(MI_SYS_DEBUG_HANDLE_t handle, char *data, ...)
{
    va_list args;

    MI_BUG_ON(205, !handle.file);
    va_start(args, data);
    seq_vprintf(handle.file, data, args);
    va_end(args);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_DEBUG_DumpModule(CamProcSeqFile_t *q, mi_sys_ModuleDevProcfsOps_t *pstOps, MI_SYS_ModDev_t *pstModDev)
{
    MI_SYS_DEBUG_HANDLE_t handle = {MI_SYS_Proc_DevOnPrintOutSeqWrite, q};
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstOps->OnDumpDevAttr)
        s32Ret = pstOps->OnDumpDevAttr(handle, pstModDev->u8DevId, pstModDev->pUsrData);
    if (!s32Ret && pstOps->OnDumpChannelAttr)
        s32Ret = pstOps->OnDumpChannelAttr(handle, pstModDev->u8DevId, pstModDev->pUsrData);
    if (!s32Ret && pstOps->OnDumpInputPortAttr)
        s32Ret = pstOps->OnDumpInputPortAttr(handle, pstModDev->u8DevId, pstModDev->pUsrData);
    if (!s32Ret && pstOps->OnDumpOutPortAttr)
        s32Ret = pstOps->OnDumpOutPortAttr(handle, pstModDev->u8DevId, pstModDev->pUsrData);
    return s32Ret;
}

static void _MI_SYS_Proc_DevCommonRead(CamProcSeqFile_t *q, void *pData)
{
    DRV_PROC_ITEM_S *pstItem = pData;
    MI_SYS_ModDev_t *pstModDev = pstItem->pstModDev;
    mi_sys_ModuleDevProcfsOps_t *pstOps = g_stModDebugParam[pstModDev->eModuleId].Ops;
    MI_SYS_DEBUG_HANDLE_t handle = {MI_SYS_Proc_DevOnPrintOutSeqWrite, q};
    MI_S32 s32Ret;

    switch (pstModDev->eModuleId)
    {
        case E_MI_MODULE_ID_IVE:
        case E_MI_MODULE_ID_RGN:
        case E_MI_MODULE_ID_FB:
        case E_MI_MODULE_ID_HDMI:
        case E_MI_MODULE_ID_GFX:
        case E_MI_MODULE_ID_PANEL:
        case E_MI_MODULE_ID_CIPHER:
            break;
        default:
            MI_SYS_Proc_DevDumpDevCommonInfo(handle, pstModDev->u8DevId, pstModDev);
            MI_SYS_Proc_DevDumpChnCommonInfo(handle, pstModDev->u8DevId, pstModDev);
            MI_SYS_Proc_DevDumpInputportCommonInfo(handle, pstModDev->u8DevId, pstModDev);
            MI_SYS_Proc_DevDumpOutputportCommonInfo(handle, pstModDev->u8DevId, pstModDev);
            break;
    }
    DBG_INFO(357, "\n");
    if (!pstOps)
        return;
    s32Ret = _MI_SYS_DEBUG_DumpModule(q, pstOps, pstModDev);
    if (s32Ret)
        CamProcSeqPrintf(q, "debug code in %s:%d  ret=0x%x\n", __FUNCTION__, 422, s32Ret);
}

static void _MI_SYS_DEBUG_RunCmd(DRV_PROC_ITEM_S *pstItem, char *szLine)
{
    mi_sys_ModuleDevProcfsOps_t *pstOps = g_stModDebugParam[pstItem->pstModDev->eModuleId].Ops;
    MI_SYS_DEBUG_HANDLE_t handle        = {MI_SYS_Proc_DevOnPrintOutVprintk, pstItem};
    char szNone[1]                      = "";
    char *argv[SYS_PROC_ARG_MAX + 1];
    MI_U32 argc;
    MI_U32 i;

    argc = MI_DEBUG_SplitLine(szLine, argv, ARRAY_SIZE(argv));
    if (argc == 0 || argc > SYS_PROC_ARG_MAX)
    {
        DBG_ERR(222, "a command has 1 to %d words\n", SYS_PROC_ARG_MAX);
        return;
    }
    for (i = argc; i < ARRAY_SIZE(argv); i++)
        argv[i] = szNone;
    if (!strncmp(argv[0], "dump_buffer", strlen("dump_buffer")))
        return;
    if (!pstOps || !pstOps->OnExecCmd)
        DBG_WRN(476, "The eModuleId is %d,The OnExecCmd is NULL,please check if mi_debug.ko has been insmod or whether enable debug config or not\n", pstItem->pstModDev->eModuleId);
    else
        pstOps->OnExecCmd(handle, pstItem->pstModDev->u8DevId, argc, (MI_U8 **)argv, pstItem->pstModDev->pUsrData);
}

static void _MI_SYS_Proc_DevCommonWrite(char *pBuf, int nLen, void *pData)
{
    char *szLine;

    if (nLen <= 0)
        return;
    szLine = CamOsMemAlloc(nLen + 1);
    if (!szLine)
    {
        DBG_ERR(241, "fail to alloc mem\n");
        return;
    }
    MI_DEBUG_CopyLine(szLine, nLen + 1, pBuf, nLen);
    _MI_SYS_DEBUG_RunCmd(pData, szLine);
    CamOsMemRelease(szLine);
}

static COMMON_PROC_PARAM_S s_stCommonProc = {
    .pfnReadProc = _MI_SYS_Proc_DevCommonRead,
    .pfnWriteProc = _MI_SYS_Proc_DevCommonWrite,
};

static void _MI_SYS_DEBUG_GetChunkUser(MI_SYS_Chunk_Info_t *pstChunk, char *szModName, MI_S32 *ps32Pid, MI_U32 u32Line)
{
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ModDev_t *pstModDev;
    MI_ModuleId_e eModId;

    *ps32Pid = -1;
    if (pstChunk->used != 1 || !pstChunk->v2Private)
        return;
    MI_BUG_ON(u32Line, MI_SYS_BUFINFO_MAGIC(pstChunk->v2Private) != __MI_SYS_BUFINFO_MAGIC_NUM__);
    pstDevChn = g_pstSysModRefDbgParam->MI_SYS_Debug_GetDevChnInfo(pstChunk->v2Private);
    if (pstDevChn)
    {
        MI_BUG_ON(u32Line + 4, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
        *ps32Pid = pstDevChn->s32Pid;
        eModId = pstDevChn->pstModDev->eModuleId;
    }
    else
    {
        MI_BUG_ON(u32Line + 10, MI_SYS_BUFINFO_MAGIC(pstChunk->v2Private) != __MI_SYS_BUFINFO_MAGIC_NUM__);
        pstModDev = MI_SYS_BUFINFO_MODDEV(pstChunk->v2Private);
        eModId = pstModDev ? pstModDev->eModuleId : E_MI_MODULE_ID_SYS;
    }
    MI_COMMON_ModuleIdToPrefixName(eModId, szModName);
}

static inline const char *_MI_SYS_DEBUG_GetChunkName(MI_SYS_Chunk_Info_t *pstChunk)
{
    if (pstChunk->used != 1)
        return "NA";
    return pstChunk->buf_name[0] ? pstChunk->buf_name : pstChunk->task_comm;
}

#define SYS_PROC_CHUNK_PRINT(bPrintk, line, fmt, args...) \
    do                                                    \
    {                                                     \
        if (bPrintk)                                      \
            CamOsPrintf(KERN_WARNING fmt, ##args);        \
        else                                              \
            DBG_KMSG(line, fmt, ##args);                  \
    } while (0)

static void MI_SYS_Chunk_DumpMgrPrintk(MI_SYS_Chunk_Mgr_t *pstChunkMgr)
{
    MI_BOOL bPrintk = CamOsAtomicRead(&g_pstSysModRefDbgParam->g_atomMmuPrintLog);
    MI_SYS_Mma_Allocator_t *pstAllocator;
    MI_SYS_Chunk_Info_t *pstChunk;
    MI_S32 s32Pid;

    MI_BUG_ON(498, !pstChunkMgr);
    if (CAM_OS_LIST_EMPTY(&pstChunkMgr->children_list))
    {
        pstAllocator = CAM_OS_CONTAINER_OF(pstChunkMgr, MI_SYS_Mma_Allocator_t, chunk_mgr);
        MI_BUG_ON(508, !pstAllocator);
        SYS_PROC_CHUNK_PRINT(bPrintk, 510, "%15s%15s%15s%15s\n", "mma heap name", "heap_base_cpu_bus_addr", "length", "chunk_mgr_avail");
        SYS_PROC_CHUNK_PRINT(bPrintk, 512, "%20s%20llx%20lx%20lx\n", pstAllocator->heap_name, pstAllocator->heap_base_cpu_bus_addr, pstAllocator->length, pstAllocator->length - pstChunkMgr->length + pstChunkMgr->avail);
    }
    else
    {
        SYS_PROC_CHUNK_PRINT(bPrintk, 518, "PrivateHeap\n");
    }
    SYS_PROC_CHUNK_PRINT(bPrintk, 520, "chunk_mgr info:\n");
    SYS_PROC_CHUNK_PRINT(bPrintk, 521, "%20s%20s%20s\n", "offset", "length", "avail");
    SYS_PROC_CHUNK_PRINT(bPrintk, 522, "%20lx%20lx%20lx\n", pstChunkMgr->offset, pstChunkMgr->length, pstChunkMgr->avail);
    SYS_PROC_CHUNK_PRINT(bPrintk, 525, "\neach chunk info:\n");
    SYS_PROC_CHUNK_PRINT(bPrintk, 526, "%20s%20s%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name", "pid", "Module");
    for (pstChunk = pstChunkMgr->chunks; pstChunk; pstChunk = pstChunk->next)
    {
        char szModName[16] = "mi_sys";

        _MI_SYS_DEBUG_GetChunkUser(pstChunk, szModName, &s32Pid, 540);
        SYS_PROC_CHUNK_PRINT(bPrintk, pstChunk->buf_name[0] ? 569 : 564, "%20lx%20lx%20x%20s%20x%20s\n", pstChunk->offset, pstChunk->length, pstChunk->used, _MI_SYS_DEBUG_GetChunkName(pstChunk), s32Pid, szModName);
    }
}

static void MI_SYS_Chunk_DumpMgr(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Chunk_Mgr_t *pstChunkMgr, void *pPrivate)
{
    MI_SYS_DevChnPrivateMMAHeap_t *pstHeap = CAM_OS_CONTAINER_OF(pstChunkMgr, MI_SYS_DevChnPrivateMMAHeap_t, privheap_chunk_mgr);
    MI_SYS_Chunk_Info_t *pstChunk;
    char szPrefix[42] = {0};
    char szStart[12] = {0};
    MI_S32 s32Pid;

    DBG_INFO(587, "pstDevChnPriMMAHeap->au8MmaName:%s.\n", pstHeap->au8MmaName);
    CamOsSprintf(szPrefix, "(%s)sub_", pstHeap->au8MmaName);
    CamOsSprintf(szStart, "%s_start", "pa");
    CamOsTsemDown(&pstChunkMgr->semlock);
    handle.OnPrintOut(handle, "\n%schunk_mgr:\n", pPrivate ? szPrefix : "main_");
    handle.OnPrintOut(handle, "%20s%20s%20s%20s%20s%20s\n", szStart, "length", "avail", "used", "HighPeak", "LowPeak");
    handle.OnPrintOut(handle, "%20llx%20lx%20lx%20lx%20lx%20lx\n", pstChunkMgr->phyBaseAddress, pstChunkMgr->length, pstChunkMgr->avail, pstChunkMgr->length - pstChunkMgr->avail, (unsigned long)CamOsAtomicRead(&pstChunkMgr->atomHighPeakSize), (unsigned long)CamOsAtomicRead(&pstChunkMgr->atomLowPeakSize));
    pstChunk = pstChunkMgr->chunks;
    handle.OnPrintOut(handle, "\n%20s\n", SYS_PROC_CHUNK_DASHES);
    handle.OnPrintOut(handle, "%20s%20s%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name", "pid", "Module");
    for (; pstChunk; pstChunk = pstChunk->next)
    {
        char szModName[16] = "mi_sys";

        _MI_SYS_DEBUG_GetChunkUser(pstChunk, szModName, &s32Pid, 616);
        handle.OnPrintOut(handle, "%20lx%20lx%20x%20s%20d%20s\n", pstChunk->offset, pstChunk->length, pstChunk->used, _MI_SYS_DEBUG_GetChunkName(pstChunk), s32Pid, szModName);
    }
    CamOsTsemUp(&pstChunkMgr->semlock);
}

static void *_MI_SYS_Mma_AllocatorVmapKernOffsetLength(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_U32 offset, MI_U32 length)
{
    MI_PHY phyAddr;
    void *pVirAddr;

    MI_BUG_ON(660, !pst_mma_allocator);
    phyAddr = pst_mma_allocator->heap_base_cpu_bus_addr + offset;
    MI_BUG_ON(675, (phyAddr & (SYS_PROC_CACHE_LINE - 1)) || (length & (SYS_PROC_CACHE_LINE - 1)));
    if (g_pstSysModRefDbgParam->MI_SYS_Vma_VmapKern(phyAddr, length, &pVirAddr, 0, TRUE))
    {
        DBG_ERR(680, " fail\n");
        return NULL;
    }
    MI_BUG_ON(683, !pVirAddr);
    return pVirAddr;
}

static int _MI_SYS_Mma_AllocatorVunmapKernOffsetLength(void *kern_vmap_ptr)
{
    return g_pstSysModRefDbgParam->MI_SYS_Vma_VunmapKern(kern_vmap_ptr);
}

static MI_S32 _MI_SYS_Mma_AllocatorProcDumpInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Mma_Allocator_t *pst_mma_allocator)
{
    struct CamOsListHead_t *pstNode;
    MI_SYS_Chunk_Mgr_t *pstChildMgr;

    MI_BUG_ON(698, !pst_mma_allocator);
    handle.OnPrintOut(handle, "heap_info:\n");
    handle.OnPrintOut(handle, "%20s%20s%20s%20s\n", "heap_name", "pa_start", "length", "avail");
    handle.OnPrintOut(handle, "%20s%20llx%20lx%20lx\n", pst_mma_allocator->heap_name, pst_mma_allocator->heap_base_cpu_bus_addr, pst_mma_allocator->length, pst_mma_allocator->length - pst_mma_allocator->chunk_mgr.length + pst_mma_allocator->chunk_mgr.avail);
    handle.OnPrintOut(handle, "heap_param:\n");
    handle.OnPrintOut(handle, "%20s%20s\n", "mmuEnable", "freeEntryNum");
    handle.OnPrintOut(handle, "%20d%20x\n", pst_mma_allocator->mmu_start_addr != 0, 0);
    CamOsMutexLock(&pst_mma_allocator->semlock);
    MI_SYS_Chunk_DumpMgr(handle, &pst_mma_allocator->chunk_mgr, NULL);
    if (g_pstSysModRefDbgParam->g_bShowPrivMmaChunk)
    {
        CAM_OS_LIST_FOR_EACH(pstNode, &pst_mma_allocator->chunk_mgr.children_list)
        {
            pstChildMgr = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_Chunk_Mgr_t, children_list);
            MI_BUG_ON(723, pstChildMgr->magic != __MI_SYS_CHUNK_MAGIC_NUM__);
            MI_BUG_ON(724, !pstChildMgr->length);
            MI_SYS_Chunk_DumpMgr(handle, pstChildMgr, pst_mma_allocator);
        }
    }
    CamOsMutexUnlock(&pst_mma_allocator->semlock);
    return MI_SUCCESS;
}

static MI_BOOL _MI_SYS_DEBUG_IsMmuUsed(void)
{
    struct CamOsListHead_t *pstNode, *pstNext;
    MI_SYS_Mma_Allocator_t *pstAllocator;

    CAM_OS_LIST_FOR_EACH_SAFE(pstNode, pstNext, g_pstSysModRefDbgParam->p_stmmaHeapList)
    {
        pstAllocator = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_Mma_Allocator_t, list);
        if (pstAllocator)
            return pstAllocator->mmu_start_addr != 0;
    }
    return FALSE;
}

static MI_SYS_DEBUG_CmdqBuf_t *_MI_SYS_DEBUG_NewCmdqBuf(void)
{
    MI_SYS_DEBUG_CmdqBuf_t *pstBuf = CamOsMemCalloc(1, sizeof(*pstBuf));

    if (!pstBuf)
        DBG_ERR(780, "fail to alloc mem\n");
    return pstBuf;
}

static MI_SYS_DEBUG_CmdqBuf_t *_MI_SYS_DEBUG_NewCmdqHole(MI_PHY phyAddr, MI_U32 u32Size)
{
    MI_SYS_DEBUG_CmdqBuf_t *pstBuf = _MI_SYS_DEBUG_NewCmdqBuf();

    if (!pstBuf)
        return NULL;
    pstBuf->bUsed = FALSE;
    pstBuf->phyAddr = phyAddr;
    pstBuf->u32Size = u32Size;
    CamOsStrncpy(pstBuf->szModName, "NA", sizeof(pstBuf->szModName));
    pstBuf->s32CmdqId = -1;
    pstBuf->s32Pid = -1;
    return pstBuf;
}

static void _MI_SYS_DEBUG_InsertCmdqBuf(MI_SYS_DEBUG_CmdqBuf_t *pstPrev, MI_SYS_DEBUG_CmdqBuf_t *pstBuf)
{
    pstBuf->pstPrev = pstPrev;
    pstBuf->pstNext = pstPrev->pstNext;
    if (pstPrev->pstNext)
        pstPrev->pstNext->pstPrev = pstBuf;
    pstPrev->pstNext = pstBuf;
}

static void _MI_SYS_DEBUG_CollectCmdqBufs(MI_SYS_DEBUG_CmdqBuf_t *pstHead, MI_U32 *pu32Avail)
{
    struct CamOsListHead_t *pstNode;
    MI_SYS_DEBUG_CmdqBuf_t *pstTail = pstHead;
    MI_SYS_DEBUG_CmdqBuf_t *pstBuf;
    CmdqInterfacePriv_t *pstCmdqIf;
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_DevChn_t *pstDevChn = NULL;
    MI_U32 u32IdMask = 0;
    MI_U8 i;

    CamOsRwsemDownRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pstNode, &g_pstSysModRefDbgParam->g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_ModDev_t, listModDev);
        for (i = 0; i < pstModDev->u8DevPassNum; i++)
        {
            char szModName[16] = "mi_sys";

            pstDevPass = &pstModDev->pstDevPasses[i];
            if (!pstDevPass->pstLastCmdQ)
            {
                DBG_INFO(793, "no cmdq id ...\n");
                continue;
            }
            pstCmdqIf = ((MHAL_CMDQ_CmdqInterface_t *)pstDevPass->pstLastCmdQ->pstInterfaceData)->pCtx;
            pstBuf = _MI_SYS_DEBUG_NewCmdqBuf();
            if (!pstBuf)
                break;
            MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModName);
            CamOsStrncpy(pstBuf->szModName, szModName, sizeof(pstBuf->szModName));
            if (pstDevPass->pstLastNeedToBarrierChnPass)
                pstDevChn = pstDevPass->pstLastNeedToBarrierChnPass->pstDevChn;
            if (pstDevChn)
                pstBuf->s32Pid = pstDevChn->s32Pid;
            pstBuf->bUsed = pstCmdqIf->bUsed;
            pstBuf->phyAddr = pstCmdqIf->tCmdqBuf.BufPhy;
            pstBuf->u32Size = pstCmdqIf->tCmdqBuf.nBufSize;
            pstBuf->s32CmdqId = pstDevPass->pstLastCmdQ->s32CmdqId;
            pstBuf->u8DevId = pstModDev->u8DevId;
            _MI_SYS_DEBUG_InsertCmdqBuf(pstTail, pstBuf);
            pstTail = pstBuf;
            if (!(u32IdMask & (1 << pstBuf->s32CmdqId)))
                *pu32Avail -= pstBuf->u32Size;
            u32IdMask |= 1 << pstBuf->s32CmdqId;
        }
    }
    CamOsRwsemUpRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
}

static void _MI_SYS_DEBUG_SortCmdqBufs(MI_SYS_DEBUG_CmdqBuf_t *pstHead)
{
    MI_SYS_DEBUG_CmdqBuf_t *pstBuf, *pstNext;
    MI_BOOL bSwapped;

    do
    {
        bSwapped = FALSE;
        pstBuf = pstHead->pstNext;
        while (pstBuf && pstBuf->pstNext)
        {
            pstNext = pstBuf->pstNext;
            if (pstNext->phyAddr >= pstBuf->phyAddr)
            {
                pstBuf = pstNext;
                continue;
            }
            pstBuf->pstPrev->pstNext = pstNext;
            pstNext->pstPrev = pstBuf->pstPrev;
            pstBuf->pstNext = pstNext->pstNext;
            if (pstBuf->pstNext)
                pstBuf->pstNext->pstPrev = pstBuf;
            pstNext->pstNext = pstBuf;
            pstBuf->pstPrev = pstNext;
            bSwapped = TRUE;
        }
    } while (bSwapped);
}

static void _MI_SYS_DEBUG_FillCmdqHoles(MI_SYS_DEBUG_CmdqBuf_t *pstHead, MI_PHY phyBase, MI_U32 u32Length)
{
    MI_SYS_DEBUG_CmdqBuf_t *pstPrev = pstHead;
    MI_SYS_DEBUG_CmdqBuf_t *pstHole;
    MI_PHY phyNext = phyBase;
    MI_PHY phyEnd;

    if (!pstHead->pstNext)
        return;
    for (;;)
    {
        phyEnd = pstPrev->pstNext ? pstPrev->pstNext->phyAddr : phyBase + u32Length;
        if (phyNext < phyEnd)
        {
            pstHole = _MI_SYS_DEBUG_NewCmdqHole(phyNext, phyEnd - phyNext);
            if (!pstHole)
                return;
            _MI_SYS_DEBUG_InsertCmdqBuf(pstPrev, pstHole);
            pstPrev = pstHole;
        }
        pstPrev = pstPrev->pstNext;
        if (!pstPrev)
            return;
        phyNext = max_t(MI_PHY, phyNext, pstPrev->phyAddr + pstPrev->u32Size);
    }
}

static MI_S32 MI_SYS_Cmd_CmdqMemDumpInfo(MI_SYS_DEBUG_HANDLE_t handle)
{
    MI_SYS_DEBUG_CmdqBuf_t *pstHead, *pstBuf, *pstNext;
    MI_PHY phyBase = 0;
    MI_U32 u32Length = 0;
    MI_U32 u32Avail;
    MI_BOOL bMmu;
    char szStart[12] = {0};

    CamOsTsemDown(&g_pstSysModRefDbgParam->g_mmaListSemlock);
    bMmu = _MI_SYS_DEBUG_IsMmuUsed();
    CamOsTsemUp(&g_pstSysModRefDbgParam->g_mmaListSemlock);
    CamOsSprintf(szStart, "%s_start", bMmu ? "vpa" : "pa");
    handle.OnPrintOut(handle, "\n(CMDMEM)sub_chunk_mgr:\n");
    handle.OnPrintOut(handle, "%20s%20s%20s\n", szStart, "length", "avail");
    g_pstSysModRefDbgParam->MI_SYS_Debug_Cmdq_GetBufMap(&u32Length, &phyBase);
    u32Avail = u32Length;

    pstHead = _MI_SYS_DEBUG_NewCmdqBuf();
    if (!pstHead)
        return MI_ERR_SYS_FAILED;
    _MI_SYS_DEBUG_CollectCmdqBufs(pstHead, &u32Avail);
    _MI_SYS_DEBUG_SortCmdqBufs(pstHead);
    _MI_SYS_DEBUG_FillCmdqHoles(pstHead, phyBase, u32Length);

    handle.OnPrintOut(handle, "%20llx%20x%20x\n", phyBase, u32Length, u32Avail);
    if (pstHead->pstNext)
    {
        handle.OnPrintOut(handle, "\n%20s\n", SYS_PROC_CHUNK_DASHES);
        handle.OnPrintOut(handle, "%20s%20s%20s%20s%20s%20s\n", "offset", "length", "used_flag", "cmdq_id", "pid", "ModDev");
    }
    for (pstBuf = pstHead->pstNext; pstBuf; pstBuf = pstBuf->pstNext)
    {
        MI_PHY phyOffset = pstBuf->phyAddr - pstHead->pstNext->phyAddr;

        if (CamOsStrncmp("NA", pstBuf->szModName, CamOsStrlen(pstBuf->szModName)) == 0)
            handle.OnPrintOut(handle, "%20llx%20lx%20d%20d%20d%20s\n", phyOffset, (unsigned long)pstBuf->u32Size, pstBuf->bUsed, pstBuf->s32CmdqId, pstBuf->s32Pid, pstBuf->szModName);
        else
            handle.OnPrintOut(handle, "%20llx%20x%20d%20d%20d%20s%d\n", phyOffset, pstBuf->u32Size, pstBuf->bUsed, pstBuf->s32CmdqId, pstBuf->s32Pid, pstBuf->szModName, pstBuf->u8DevId);
    }
    for (pstBuf = pstHead; pstBuf; pstBuf = pstNext)
    {
        pstNext = pstBuf->pstNext;
        CamOsMemRelease(pstBuf);
    }
    return MI_SUCCESS;
}

static MI_S32 MI_SYS_Mma_AllocatorProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    MI_SYS_Mma_Allocator_t *pstAllocator = private;
    struct CamOsListHead_t *pstNode;

    _MI_SYS_Mma_AllocatorProcDumpInfo(handle, pstAllocator);
    CAM_OS_LIST_FOR_EACH(pstNode, &pstAllocator->children_list)
    {
        MI_BUG_ON(1035, !pstAllocator);
        _MI_SYS_Mma_AllocatorProcDumpInfo(handle, CAM_OS_CONTAINER_OF(pstNode, MI_SYS_Mma_Allocator_t, list));
    }
    MI_SYS_Cmd_CmdqMemDumpInfo(handle);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_DEBUG_WriteChunks(CamFsFd fd, MI_SYS_Mma_Allocator_t *pstAllocator, allocator_echo_cmd_info_t *cmd_info, MI_U8 *pu8VirAddr)
{
    MI_SYS_Chunk_Info_t *pstChunk;
    MI_U32 u32Offset = cmd_info->offset;
    MI_U32 u32Length = cmd_info->length;
    MI_U32 u32End, u32Size;
    MI_U8 *pu8Data;

    for (pstChunk = pstAllocator->chunk_mgr.chunks; pstChunk; pstChunk = pstChunk->next)
    {
        u32End = pstChunk->offset + pstChunk->length;
        if (u32Offset < pstChunk->offset || u32Offset > u32End)
            continue;
        pu8Data = pu8VirAddr + (u32Offset - cmd_info->offset);
        if (u32Length <= u32End - u32Offset)
            return CamFsWrite(fd, pu8Data, u32Length) == u32Length ? MI_SUCCESS : MI_ERR_SYS_FAILED;
        u32Size = u32End - u32Offset;
        if (CamFsWrite(fd, pu8Data, u32Size) != u32Size)
            return MI_ERR_SYS_FAILED;
        u32Offset += u32Size;
        u32Length -= u32Size;
    }
    DBG_ERR(1153, "error,fail,should not return from here\n");
    return MI_ERR_SYS_FAILED;
}

static MI_S32 MI_SYS_Mma_AllocatorProcExecCmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private)
{
    MI_SYS_Mma_Allocator_t *pstAllocator = private;
    MI_U8 *pu8VirAddr;
    CamFsFd fd;
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;

    if (cmd_info->offset >= pstAllocator->length || !cmd_info->length || cmd_info->length > pstAllocator->length - cmd_info->offset)
    {
        DBG_ERR(1060, "invalid offset or length,offset=%u,length=%u   max_offset=%u\n", cmd_info->offset, cmd_info->length, (MI_U32)pstAllocator->length);
        return MI_ERR_SYS_FAILED;
    }
    if (((pstAllocator->heap_base_cpu_bus_addr + cmd_info->offset) & (SYS_PROC_CACHE_LINE - 1)) || (cmd_info->length & (SYS_PROC_CACHE_LINE - 1)))
    {
        DBG_ERR(1068, "fail,error!Not allowed vmap kern,both start addr 0x%llx and length  %x should  be  0x%xBytes aligned!!!\n", pstAllocator->heap_base_cpu_bus_addr + cmd_info->offset, cmd_info->length, SYS_PROC_CACHE_LINE);
        return MI_ERR_SYS_FAILED;
    }
    CamOsSnprintf((char *)&cmd_info->dir_name[cmd_info->dir_size], sizeof(cmd_info->dir_name) - cmd_info->dir_size, "%smma__%s__%u__%u.bin", cmd_info->dir_name[cmd_info->dir_size - 1] == '/' ? "" : "/", pstAllocator->heap_name, cmd_info->offset, cmd_info->length);
    CamOsPrintf("%s %d  dir_and_file_name  is %s\n", __FUNCTION__, 1086, cmd_info->dir_name);
    if (CamFsOpen(&fd, (char *)cmd_info->dir_name, SYS_PROC_DUMP_FLAGS, 0777) != CAM_FS_OK)
    {
        DBG_ERR(1091, "open %s fail \n", cmd_info->dir_name);
        return MI_ERR_SYS_FAILED;
    }
    CamOsMutexLock(&pstAllocator->semlock);
    CamOsTsemDown(&pstAllocator->chunk_mgr.semlock);
    pu8VirAddr = _MI_SYS_Mma_AllocatorVmapKernOffsetLength(pstAllocator, cmd_info->offset, cmd_info->length);
    if (pu8VirAddr)
    {
        s32Ret = _MI_SYS_DEBUG_WriteChunks(fd, pstAllocator, cmd_info, pu8VirAddr);
        _MI_SYS_Mma_AllocatorVunmapKernOffsetLength(pu8VirAddr);
    }
    else
    {
        DBG_ERR(1101, "mi_sys_mma_allocator_vmap_kern_offset_length fail\n");
    }
    CamOsTsemUp(&pstAllocator->chunk_mgr.semlock);
    CamOsMutexUnlock(&pstAllocator->semlock);
    CamFsClose(fd);
    return s32Ret;
}

int MI_SYS_Mma_HeapInfoShow(void)
{
    struct CamOsListHead_t *pstNode;
    MI_SYS_Mma_Allocator_t *pstAllocator;

    CamOsTsemDown(&g_pstSysModRefDbgParam->g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pstNode, g_pstSysModRefDbgParam->p_stmmaHeapList)
    {
        pstAllocator = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_Mma_Allocator_t, list);
        MI_BUG_ON(1172, !pstAllocator);
        CamOsPrintf("heap_name:%s\naddr:0x%llx \nlength:0x%lx \navail:0x%lx \n", pstAllocator->heap_name, pstAllocator->heap_base_cpu_bus_addr, pstAllocator->length, pstAllocator->length - pstAllocator->chunk_mgr.length + pstAllocator->chunk_mgr.avail);
    }
    CamOsTsemUp(&g_pstSysModRefDbgParam->g_mmaListSemlock);
    return 0;
}

static MI_S32 MI_SYS_Adaptor_AllocatorProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    MI_SYS_Adaptor_Allocator_t *pstAllocator = private;
    MI_S32 s32Ret;

    MI_BUG_ON(1191, !pstAllocator);
    MI_BUG_ON(1192, !pstAllocator->stCustOps.procfs_dump_attr);
    MI_BUG_ON(1193, !pstAllocator->pCustPrivateData);
    CamOsTsemDown(&pstAllocator->semlock);
    s32Ret = pstAllocator->stCustOps.procfs_dump_attr(handle, pstAllocator->pCustPrivateData);
    CamOsTsemUp(&pstAllocator->semlock);
    return s32Ret;
}

static MI_S32 MI_SYS_Adaptor_AllocatorProcExecCmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private)
{
    MI_SYS_Adaptor_Allocator_t *pstAllocator = private;
    MI_S32 s32Ret;

    MI_BUG_ON(1210, !pstAllocator);
    MI_BUG_ON(1211, !pstAllocator->stCustOps.procfs_exec_cmd);
    MI_BUG_ON(1212, !pstAllocator->pCustPrivateData);
    MI_BUG_ON(1213, !cmd_info);
    CamOsTsemDown(&pstAllocator->semlock);
    s32Ret = pstAllocator->stCustOps.procfs_exec_cmd(handle, cmd_info, pstAllocator->pCustPrivateData);
    CamOsTsemUp(&pstAllocator->semlock);
    return s32Ret;
}

static MI_S32 MI_SYS_Meta_AllocatorProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    MI_SYS_Meta_Allocator_t *pstAllocator = private;
    MI_SYS_Meta_BufAllocation_t *pstBuf;
    struct CamOsListHead_t *pstNode;
    MI_U32 u32FreeCnt = 0;

    handle.OnPrintOut(handle, "===================  start meta_info  ================================\n");
    CamOsTsemDown(&pstAllocator->semlock);
    CAM_OS_LIST_FOR_EACH(pstNode, &pstAllocator->list_of_free_allocations)
    {
        MI_BUG_ON(1239, !pstNode);
        u32FreeCnt++;
    }
    handle.OnPrintOut(handle, "basic info:\n");
    handle.OnPrintOut(handle, "each meta data size:%d    total_count_with_metadatasize  %d    total_free_count_with_metadatasize:%u\n", SYS_PROC_META_SIZE, SYS_PROC_META_COUNT, u32FreeCnt);
    CamOsTsemUp(&pstAllocator->semlock);
    handle.OnPrintOut(handle, "meta info :\n");
    handle.OnPrintOut(handle, "ref_cnt=%d  \n", CamOsAtomicRead(&pstAllocator->stdAllocator.ref_cnt));
    CamOsTsemDown(&pstAllocator->semlock);
    handle.OnPrintOut(handle, "each allocation info:\n");
    handle.OnPrintOut(handle, "offset_in_pool   length    phy_addr       va_in_kern        real_used_flag\n");
    CAM_OS_LIST_FOR_EACH(pstNode, &pstAllocator->list_of_all_allocations)
    {
        pstBuf = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_Meta_BufAllocation_t, list_in_all_list);
        handle.OnPrintOut(handle, "0x%lx        0x%lx         0x%llx      %p             ", pstBuf->offset_in_pool, pstBuf->length, pstBuf->cpu_bus_addr, pstBuf->va_in_kern);
        handle.OnPrintOut(handle, CAM_OS_LIST_EMPTY(&pstBuf->list_in_free_list) ? "1\n" : "0\n");
    }
    CamOsTsemUp(&pstAllocator->semlock);
    handle.OnPrintOut(handle, "===================  end meta_info  ================================\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_DEBUG_WriteMeta(CamFsFd fd, MI_SYS_Meta_Allocator_t *pstAllocator, MI_U32 u32Offset, MI_U32 u32Length)
{
    MI_SYS_Meta_BufAllocation_t *pstBuf;
    struct CamOsListHead_t *pstNode;
    MI_U32 u32Expected = 0;
    MI_U32 u32End, u32Size;
    MI_S32 s32Ret;
    MI_U8 *pu8Data;

    CAM_OS_LIST_FOR_EACH(pstNode, &pstAllocator->list_of_all_allocations)
    {
        pstBuf = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_Meta_BufAllocation_t, list_in_all_list);
        MI_BUG_ON(1321, pstBuf->offset_in_pool != u32Expected);
        u32Expected += pstBuf->length;
        u32End = pstBuf->offset_in_pool + pstBuf->length;
        if (u32Offset < pstBuf->offset_in_pool || u32Offset > u32End)
            continue;
        pu8Data = (MI_U8 *)pstBuf->va_in_kern + (u32Offset - pstBuf->offset_in_pool);
        if (u32Length <= u32End - u32Offset)
        {
            s32Ret = CamFsWrite(fd, pu8Data, u32Length);
            if (s32Ret == u32Length)
                return MI_SUCCESS;
            DBG_ERR(1335, "fail   ret=0x%x, length=0x%x\n", s32Ret, u32Length);
            return E_MI_ERR_FAILED;
        }
        u32Size = u32End - u32Offset;
        s32Ret = CamFsWrite(fd, pu8Data, u32Size);
        if (s32Ret != u32Size)
        {
            DBG_ERR(1350, "fail   ret=0x%x, this length=0x%x\n", s32Ret, u32Size);
            return E_MI_ERR_FAILED;
        }
        u32Offset += u32Size;
        u32Length -= u32Size;
    }
    DBG_ERR(1367, "error,fail,should not return from here\n");
    return E_MI_ERR_FAILED;
}

static MI_S32 MI_SYS_Meta_AllocatorProcExecCmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private)
{
    MI_SYS_Meta_Allocator_t *pstAllocator = private;
    MI_U32 u32PoolSize = SYS_PROC_META_SIZE * SYS_PROC_META_COUNT;
    CamFsFd fd;
    MI_S32 s32Ret;

    if (cmd_info->offset >= u32PoolSize || !cmd_info->length || cmd_info->length > u32PoolSize - cmd_info->offset)
    {
        DBG_ERR(1294, "invalid offset or length,offset=%u,length=%u   max_offset=%u\n", cmd_info->offset, cmd_info->length, u32PoolSize);
        return E_MI_ERR_FAILED;
    }
    CamOsSnprintf((char *)&cmd_info->dir_name[cmd_info->dir_size], sizeof(cmd_info->dir_name) - cmd_info->dir_size, "%smeta__%u__%u.bin", cmd_info->dir_name[cmd_info->dir_size - 1] == '/' ? "" : "/", cmd_info->offset, cmd_info->length);
    if (CamFsOpen(&fd, (char *)cmd_info->dir_name, SYS_PROC_DUMP_FLAGS, 0777) != CAM_FS_OK)
        return E_MI_ERR_FAILED;
    CamOsTsemDown(&pstAllocator->semlock);
    s32Ret = _MI_SYS_DEBUG_WriteMeta(fd, pstAllocator, cmd_info->offset, cmd_info->length);
    CamOsTsemUp(&pstAllocator->semlock);
    CamFsClose(fd);
    return s32Ret;
}

static mi_sys_AllocatorProcfsOps_t g_AllocatorProcOps[E_ALLOCATOR_PROC_MAX] = {
    {MI_SYS_Mma_AllocatorProcDumpAttr, MI_SYS_Mma_AllocatorProcExecCmd},
    {MI_SYS_Adaptor_AllocatorProcDumpAttr, MI_SYS_Adaptor_AllocatorProcExecCmd},
    {MI_SYS_Meta_AllocatorProcDumpAttr, MI_SYS_Meta_AllocatorProcExecCmd},
};

static void _MI_SYS_Proc_AllocatorReadProc(CamProcSeqFile_t *q, void *pData)
{
    ALLOCATOR_PROC_ITEM_S *pstItem = pData;
    MI_SYS_DEBUG_HANDLE_t handle = {MI_SYS_Proc_DevOnPrintOutSeqWrite, q};

    if (pstItem->eAllocatorProcType >= E_ALLOCATOR_PROC_MAX)
    {
        MI_SYS_Proc_BugOn(1474);
        return;
    }
    g_AllocatorProcOps[pstItem->eAllocatorProcType].OnDumpAllocatorAttr(handle, pstItem->allocator_private_data);
}

static void _MI_SYS_Proc_DevAllocatorWriteHelp(MI_SYS_DEBUG_HANDLE_t handle)
{
    handle.OnPrintOut(handle, "Allocator echo command only support help command and the below dump data command:\n");
    handle.OnPrintOut(handle, "  echo path offset length > /proc/mi_modules/mi_modulename/mi_modulenamedeviceid  \n");
    handle.OnPrintOut(handle, "       path is absolute path,not include file name.\n");
    handle.OnPrintOut(handle, "            offset is logical offset in this allocator that dump data start.\n");
    handle.OnPrintOut(handle, "                   length means how much data will be dumpped.\n");
    handle.OnPrintOut(handle, "       modulename like vpe,disp ; deviceid like 0,1,2 .\n");
}

static MI_BOOL _MI_SYS_DEBUG_ParseAllocatorCmd(char **apcArg, allocator_echo_cmd_info_t *pstCmd)
{
    pstCmd->dir_size = strlen(apcArg[0]);
    if (apcArg[0][0] != '/' || pstCmd->dir_size > sizeof(pstCmd->dir_name) - SYS_PROC_FILE_NAME_LEN)
    {
        DBG_ERR(1540, "need an absolute path of up to %d characters! you can \"echo help >\" for help \n", (int)sizeof(pstCmd->dir_name) - SYS_PROC_FILE_NAME_LEN);
        return FALSE;
    }
    CamOsMemcpy(pstCmd->dir_name, apcArg[0], pstCmd->dir_size + 1);
    if (!MI_DEBUG_ParseNum(apcArg[1], U32_MAX, &pstCmd->offset) || !MI_DEBUG_ParseNum(apcArg[2], U32_MAX, &pstCmd->length))
    {
        DBG_ERR(1565, "offset or length is invalid! you can \"echo help >\" for help \n");
        return FALSE;
    }
    return TRUE;
}

static void _MI_SYS_DEBUG_RunAllocatorCmd(ALLOCATOR_PROC_ITEM_S *pstItem, char *szLine, allocator_echo_cmd_info_t *pstCmd)
{
    MI_SYS_DEBUG_HANDLE_t handle = {MI_SYS_Proc_DevOnPrintOutVprintk, pstItem};
    char *apcArg[3];

    if (MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg)) != ARRAY_SIZE(apcArg))
    {
        _MI_SYS_Proc_DevAllocatorWriteHelp(handle);
        return;
    }
    if (_MI_SYS_DEBUG_ParseAllocatorCmd(apcArg, pstCmd))
        g_AllocatorProcOps[pstItem->eAllocatorProcType].OnAllocatorExecCmd(handle, pstCmd, pstItem->allocator_private_data);
}

static void _MI_SYS_Proc_DevAllocatorWrite(char *pBuf, int nLen, void *pData)
{
    ALLOCATOR_PROC_ITEM_S *pstItem = pData;
    allocator_echo_cmd_info_t *pstCmd;
    char *szLine;

    MI_BUG_ON(1511, pstItem->eAllocatorProcType >= E_ALLOCATOR_PROC_MAX);
    if (nLen <= 0)
        return;
    pstCmd = CamOsMemCalloc(1, sizeof(*pstCmd));
    szLine = CamOsMemAlloc(nLen + 1);
    if (pstCmd && szLine)
    {
        MI_DEBUG_CopyLine(szLine, nLen + 1, pBuf, nLen);
        _MI_SYS_DEBUG_RunAllocatorCmd(pstItem, szLine, pstCmd);
    }
    else
    {
        DBG_ERR(1517, "fail to alloc mem\n");
    }
    if (szLine)
        CamOsMemRelease(szLine);
    if (pstCmd)
        CamOsMemRelease(pstCmd);
}

static COMMON_PROC_PARAM_S s_stAllocatorProc = {
    .pfnReadProc = _MI_SYS_Proc_AllocatorReadProc,
    .pfnWriteProc = _MI_SYS_Proc_DevAllocatorWrite,
};

static void _MI_SYS_DEBUG_MiuProtectHelp(void)
{
    CamOsPrintf("\n====================================================================================\n");
    CamOsPrintf("Usage:  ------------------------------------------------------------------------------\n");
    CamOsPrintf("set_miu_block3_status miu_number miu_block_id ProtectId Start_address End_address 1/0-\n");
    CamOsPrintf("Parameters:\n");
    CamOsPrintf("miu_number:                0,1,2\n");
    CamOsPrintf("miu_block_id:              miu: (%d...%d) mmu: (%d...%d)\n", 0, 4, 0, -1);
    CamOsPrintf("ProtectId :                You can check in mhal_miu.c in kernel\n");
    CamOsPrintf("Start_address~End_address: The area you want to protect(Add MIU_BUS_BASE)\n");
    CamOsPrintf("\n=======================================================================\n");
}

static MI_BOOL _MI_SYS_DEBUG_ParseAddr(char *szText, MI_U64 *pu64Addr)
{
    char *szEnd = NULL;

    *pu64Addr = CamOsStrtoull(szText, &szEnd, 0);
    return szEnd != szText && *szEnd == '\0';
}

static void _MI_SYS_Mprotect_MiuProtectWrite(char *pBuf, int nLen, void *pData)
{
    MI_BOOL bMiuProtect = FALSE;
    MI_BOOL bKprotect = FALSE;
    char szLine[SYS_PROC_MIU_LINE_LEN];
    char *argv[SYS_PROC_MIU_ARG_NUM];
    MI_U32 u32Miu, u32Block, u32Enable;
    MI_U64 u64Start, u64End;
    MI_S32 s32Ret;

    g_pstSysModRefDbgParam->MI_SYS_Debug_MProtect_GetMiuInfo(&bMiuProtect, &bKprotect, NULL);
    if (!bMiuProtect)
        return;
    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    if (MI_DEBUG_SplitLine(szLine, argv, ARRAY_SIZE(argv)) != ARRAY_SIZE(argv) || strcmp(argv[0], "set_miu_block3_status")
        || !MI_DEBUG_ParseNum(argv[1], U8_MAX, &u32Miu) || !MI_DEBUG_ParseNum(argv[2], U8_MAX, &u32Block)
        || !_MI_SYS_DEBUG_ParseAddr(argv[4], &u64Start) || !_MI_SYS_DEBUG_ParseAddr(argv[5], &u64End) || u64End <= u64Start
        || !MI_DEBUG_ParseNum(argv[6], 1, &u32Enable))
    {
        _MI_SYS_DEBUG_MiuProtectHelp();
        return;
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_SetMiuProtect(u32Miu, u32Block, argv[3], u64Start, u64End, u32Enable);
    if (s32Ret)
        CamOsPrintf("\nSet miu Fail!!! ret =:0x%x\n", s32Ret);
    else
        CamOsPrintf("\nSet miu Success!!!\n");
}

static void _MI_SYS_Mprotect_KprotectStatus(CamProcSeqFile_t *m, void *pData)
{
    MI_BOOL bMiuProtect = FALSE;
    MI_BOOL bKprotect = FALSE;
    MI_SYS_Mprotect_Ranges_t *pstRanges;
    MI_SYS_Mprotect_Range_t *pstRange;
    struct CamOsListHead_t *pstNode;
    unsigned int miu = 0;
    unsigned long offset = 0;
    MI_U16 *pu16ClientId;
    char *szClient;

    g_pstSysModRefDbgParam->MI_SYS_Debug_MProtect_GetMiuInfo(&bMiuProtect, &bKprotect, &pstRanges);
    if (!bMiuProtect)
        return;
    CamProcSeqPrintf(m, "===================  start miu_protect_info  ================================\n");
    if (!bKprotect)
        CamProcSeqPrintf(m, "Miu protect Mma Heap disabled\n");
    if (lx_mem_size != (phys_addr_t)-1)
    {
        g_pstSysModRefDbgParam->MI_SYS_Debug_CpuBusAddrToMiuOffset(lx_mem_addr, &miu, &offset);
        CamProcSeqPrintf(m, "LX :\n");
        CamProcSeqPrintf(m, "cpu_start_addr:0x%llx    size:0x%llx\n", (MI_U64)lx_mem_addr, (MI_U64)lx_mem_size);
    }
    CamProcSeqPrintf(m, "\n\nmiu_index   miuBlockIndex   start_cpu_bus_pa   length\n");
    pstRanges += miu;
    CamOsMutexLock(&pstRanges->lock);
    CAM_OS_LIST_FOR_EACH(pstNode, &pstRanges->list_head)
    {
        pstRange = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_Mprotect_Range_t, list_node);
        CamProcSeqPrintf(m, "\n\n%15s%15s%25s%25s%20s\n", "miu_index", "miuBlockIndex", "start_cpu_bus_pa", "end_cpu_bus_pa", "length");
        CamProcSeqPrintf(m, "Hex: %10x%15x%25llx%25llx%20llx\n", miu, pstRange->miuBlockIndex, pstRange->start_cpu_bus_pa, pstRange->start_cpu_bus_pa + pstRange->length, pstRange->length);
        CamProcSeqPrintf(m, "\n");
        CamProcSeqPrintf(m, "    MmuProtect IP white list:\n");
        pu16ClientId = sstar_miu_protect_list(pstRange->miuBlockIndex, NULL);
        CamProcSeqPrintf(m, "%15s%40s\n", "clientId", "name");
        for (; pu16ClientId && *pu16ClientId; pu16ClientId++)
        {
            CamProcSeqPrintf(m, "%13s%02x", "0x", *pu16ClientId);
            szClient = sstar_miu_client_id_to_name(*pu16ClientId, TRUE);
            CamProcSeqPrintf(m, "%40s", szClient ? szClient : "error");
            CamProcSeqPrintf(m, "\n");
        }
    }
    CamOsMutexUnlock(&pstRanges->lock);
}

static MI_S32 _MI_SYS_Mma_FreeHeap(MI_U8 **pszArg, MI_U32 *u32FreeMmaPageNum)
{
    struct CamOsListHead_t *pstNode;
    struct MMA_BootArgs_Config *pstConfig;
    MI_U32 u32FreedPages;
    MI_U32 u32Total = 0;
    MI_S32 i;

    if (!u32FreeMmaPageNum)
        return MI_ERR_SYS_NULL_PTR;
    if (*g_pstSysModRefDbgParam->g_pSysInitCnt > 1 && !CAM_OS_LIST_EMPTY(&g_pstSysModRefDbgParam->g_miSysGlobalDevList))
    {
        CAM_OS_LIST_FOR_EACH(pstNode, &g_pstSysModRefDbgParam->g_miSysGlobalDevList)
            CamOsPrintf("pstModDev:%d not exit! Cannot free mma memory.\n", CAM_OS_CONTAINER_OF(pstNode, MI_SYS_ModDev_t, listModDev)->eModuleId);
        return MI_ERR_SYS_NOITEM;
    }
    for (i = 0; i < mstar_driver_boot_mma_buffer_num; i++)
    {
        pstConfig = &mma_config[i];
        if (!pstConfig->reserved_start || !pstConfig->size)
            continue;
        u32FreedPages = MI_Debug_FreeReservedArea(pstConfig->reserved_start, pstConfig->reserved_start + pstConfig->size, -1, pstConfig->name);
        CamOsPrintf("free %s memory[0x%x @ 0x%x] back to kernel,return pages freed:0x%x.\n", pstConfig->name, (MI_U32)pstConfig->size, (MI_U32)pstConfig->reserved_start, u32FreedPages);
        pstConfig->reserved_start = 0;
        pstConfig->size = 0;
        u32Total += u32FreedPages;
    }
    *u32FreeMmaPageNum = u32Total;
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Mma_FreeLogoMem(MI_U8 **pszArg, MI_U32 *u32FreeMemPageNum)
{
    return g_mi_sys_internal_apis.mi_sys_FreeMMAPReservedArea(pszArg[0]);
}

static MI_SYS_FreeLxMem_Cmd_t g_pstFreeLxMemCmdTbl[] = {
    {"mmaheap2free", 0, _MI_SYS_Mma_FreeHeap},
    {"logo2free", 1, _MI_SYS_Mma_FreeLogoMem},
};

static MI_BOOL _MI_SYS_DEBUG_FreeLxMem(char **argv, MI_U32 argc)
{
    MI_SYS_FreeLxMem_Cmd_t *pstCmd;
    MI_U32 u32FreedPages = 0;
    MI_S32 s32Ret;
    MI_U32 i;

    for (i = 0; argc > 0 && i < ARRAY_SIZE(g_pstFreeLxMemCmdTbl); i++)
    {
        pstCmd = &g_pstFreeLxMemCmdTbl[i];
        if (strcmp(argv[0], pstCmd->cmd) || argc != pstCmd->arg_num + 1)
            continue;
        s32Ret = pstCmd->freeMemFunc((MI_U8 **)&argv[1], &u32FreedPages);
        CamOsPrintf("free mem page num:0x%x, ret 0x%x.\n", u32FreedPages, s32Ret);
        return TRUE;
    }
    return FALSE;
}

static void _MI_SYS_IMPL_FreeLxMem_write(char *pBuf, int nLen, void *pData)
{
    char szLine[SYS_PROC_LINE_LEN];
    char *argv[2];

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    CamOsStrncpy(pData, szLine, sizeof(szLine));
    CamOsPrintf("cmd:%s.\n", szLine);
    if (!_MI_SYS_DEBUG_FreeLxMem(argv, MI_DEBUG_SplitLine(szLine, argv, ARRAY_SIZE(argv))))
        CamOsPrintf("Please echo vaild cmd: [mmaheap2free], [logo2free memName].\n");
}

static void _MI_SYS_IMPL_file_show(CamProcSeqFile_t *m, void *pData)
{
    CamProcSeqPrintf(m, "%s\n", pData);
}

void MI_SYS_Proc_Debug_Init(void)
{
    g_pstSysModRefDbgParam = g_mi_sys_internal_apis.mi_sys_Debug_GetRefDbgParam();
    g_pstSysModRefDbgParam->pstCommonProc = &s_stCommonProc;
    g_pstSysModRefDbgParam->pstAllocatorProc = &s_stAllocatorProc;
    g_pstSysModRefDbgParam->MI_SYS_Dump_ChunkMgrPrintk = MI_SYS_Chunk_DumpMgrPrintk;
    g_pstSysModRefDbgParam->MI_SYS_Dump_Frc_Outputport = MI_SYS_Dump_Frc_Outputport;
    g_pstSysModRefDbgParam->MI_SYS_Dump_Frc_Inputport = MI_SYS_Dump_Frc_Inputport;
    g_mi_sys_internal_apis.mi_sys_Debug_OnExecCmd = MI_SYS_Proc_Debug_OnExecCmd;
    if (!CamProcCreate("miu_protect", g_pstSysModRefDbgParam->g_pMma_proc, _MI_SYS_Mprotect_KprotectStatus, _MI_SYS_Mprotect_MiuProtectWrite, NULL))
        DBG_ERR(1977, "failed to create procfs file miu_protect.\n");
    CamProcCreate("reserve_2_free", g_pstSysModRefDbgParam->g_pSysDev_proc, _MI_SYS_IMPL_file_show, _MI_SYS_IMPL_FreeLxMem_write, g_mmaHeapFile);
}

void MI_SYS_Proc_Debug_Deinit(void)
{
    g_pstSysModRefDbgParam->pstAllocatorProc = NULL;
    g_pstSysModRefDbgParam->pstCommonProc = NULL;
    g_pstSysModRefDbgParam->MI_SYS_Dump_ChunkMgrPrintk = NULL;
    g_pstSysModRefDbgParam->MI_SYS_Dump_Frc_Inputport = NULL;
    g_pstSysModRefDbgParam->MI_SYS_Dump_Frc_Outputport = NULL;
    g_mi_sys_internal_apis.mi_sys_Debug_OnExecCmd = NULL;
    CamProcRemoveEntry("miu_protect", g_pstSysModRefDbgParam->g_pMma_proc);
    CamProcRemoveEntry("reserve_2_free", g_pstSysModRefDbgParam->g_pSysDev_proc);
}

MI_S32 MI_SYS_Proc_Debug_WriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset)
{
    CamFsFd fd;
    CamFsRet_e eRet = CamFsOpen(&fd, (char *)pu8Name, CAM_FS_O_RDWR | CAM_FS_O_CREAT, 0777);

    if (eRet != CAM_FS_OK)
    {
        DBG_ERR(2010, "Open %s Faild\n", pu8Name);
        return eRet;
    }
    CamFsSeek(fd, u32Offset, CAM_FS_SEEK_SET);
    if (CamFsWrite(fd, pu8Buf, u32Len) == u32Len)
    {
        DBG_WRN(2019, "dump file %s ok len%d offset%d\n", pu8Name, u32Len, u32Offset);
    }
    else
    {
        DBG_ERR(2015, "fwrite %s fail\n", pu8Name);
        eRet = CAM_FS_FAIL;
    }
    CamFsClose(fd);
    return eRet;
}
