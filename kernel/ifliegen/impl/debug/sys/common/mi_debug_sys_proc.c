#include <linux/kernel.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "drv_miu.h"
#include "hal_cmdq_misc.h"
#include "mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_sys_proc.h"
#include "mi_debug_util.h"
#include "mi_sys_adaptor_heap.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_chunk.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_common_param.h"
#include "mi_sys_frc.h"
#include "mi_sys_impl.h"
#include "mi_sys_internal.h"
#include "mi_sys_meta_heap.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_proc.h"

#define SYS_PROC_LINE_LEN      256
#define SYS_PROC_LENGTH_LEN    25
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
    MI_S32 (*OnDumpAllocatorAttr)(mi_sys_DebugHandle_t, void *);
    MI_S32 (*OnAllocatorExecCmd)(mi_sys_DebugHandle_t, mi_sys_AllocatorEchoCmdInfo_t *, void *);
} mi_sys_AllocatorProcfsOps_t;

typedef struct
{
    char *cmd;
    MI_U8 arg_num;
    FREE_MEM_FUNC freeMemFunc;
} MI_SYS_FreeLxMem_Cmd_t;

typedef struct
{
    MI_BOOL bInitFlag;
    mi_sys_ModuleDevProcfsOps_t *Ops;
} mi_sys_ModuleDevDbgParamOps_t;

MI_U32 MI_Debug_FreeReservedArea(ss_phys_addr_t start, ss_phys_addr_t end, int poison, char *s);

MI_SYS_COMMON_ModRefDbgParam_t *g_pstSysModRefDbgParam;

static mi_sys_ModuleDevDbgParamOps_t g_stModDebugParam[E_MI_MODULE_ID_MAX];

static char g_mmaHeapFile[SYS_PROC_LINE_LEN];

static CamOsAtomic_t g_stRunningCalls;

#define SYS_PROC_COUNTED_CALL(name, params, call)    \
    static void name params                          \
    {                                                \
        CamOsAtomicIncReturn(&g_stRunningCalls);     \
        call;                                        \
        CamOsAtomicDecReturn(&g_stRunningCalls);     \
    }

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

static void MI_SYS_Proc_Debug_OnExecCmd(MI_ModuleId_e eModuleId, mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    mi_sys_ModuleDevProcfsOps_t *pstOps = g_stModDebugParam[eModuleId].Ops;

    if (pstOps && pstOps->OnExecCmd)
        pstOps->OnExecCmd(handle, u8DevId, argc, argv, pUsrData);
    else
        DBG_WRN(139, "The eModuleId is %d,The OnExecCmd is NULL,please check whether enable debug config or not\n", eModuleId);
}

MI_S32 MI_SYS_Proc_DevOnPrintOutVprintk(mi_sys_DebugHandle_t handle, char *data, ...)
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

MI_S32 MI_SYS_Proc_DevOnPrintOutSeqWrite(mi_sys_DebugHandle_t handle, char *data, ...)
{
    va_list args;

    MI_BUG_ON(205, !handle.file);
    va_start(args, data);
    seq_vprintf(handle.file, data, args);
    va_end(args);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_DEBUG_DumpModule(CamProcSeqFile_t *q, mi_sys_ModuleDevProcfsOps_t *pstOps, MI_SYS_IMPL_ModDev_t *pstModDev)
{
    mi_sys_DebugHandle_t handle = {MI_SYS_Proc_DevOnPrintOutSeqWrite, q};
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
    MI_SYS_PROC_DRVItem_t *pstItem = pData;
    MI_SYS_IMPL_ModDev_t *pstModDev = pstItem->pstModDev;
    mi_sys_ModuleDevProcfsOps_t *pstOps = g_stModDebugParam[pstModDev->eModuleId].Ops;
    mi_sys_DebugHandle_t handle = {MI_SYS_Proc_DevOnPrintOutSeqWrite, q};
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

static void _MI_SYS_DEBUG_RunCmd(MI_SYS_PROC_DRVItem_t *pstItem, char *szLine)
{
    mi_sys_ModuleDevProcfsOps_t *pstOps = g_stModDebugParam[pstItem->pstModDev->eModuleId].Ops;
    mi_sys_DebugHandle_t handle        = {MI_SYS_Proc_DevOnPrintOutVprintk, pstItem};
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
    if (!pstOps)
        DBG_WRN(501, "The eModuleId is %d,The pstModuleProcfsOps is NULL,please check if mi_debug.ko has been insmod or whether enable debug config or not\n", pstItem->pstModDev->eModuleId);
    else if (!pstOps->OnExecCmd)
        DBG_WRN(492, "The eModuleId is %d,The pstModuleProcfsOps->OnExecCmd is NULL,please check if mi_debug.ko has been insmod or whether enable debug config or not\n", pstItem->pstModDev->eModuleId);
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

SYS_PROC_COUNTED_CALL(_MI_SYS_Proc_CommonRead, (CamProcSeqFile_t *q, void *pData), _MI_SYS_Proc_DevCommonRead(q, pData))
SYS_PROC_COUNTED_CALL(_MI_SYS_Proc_CommonWrite, (char *pBuf, int nLen, void *pData), _MI_SYS_Proc_DevCommonWrite(pBuf, nLen, pData))

static MI_SYS_PROC_CommonProcParam_t s_stCommonProc = {
    .pfnReadProc = _MI_SYS_Proc_CommonRead,
    .pfnWriteProc = _MI_SYS_Proc_CommonWrite,
};

static void _MI_SYS_DEBUG_GetChunkUser(MI_SYS_CHUNK_Info_t *pstChunk, char *szModName, MI_S32 *ps32Pid, MI_U32 u32Line)
{
    MI_SYS_IMPL_DevChn_t *pstDevChn;
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_ModuleId_e eModId;

    *ps32Pid = -1;
    if (pstChunk->s32Used != 1 || !pstChunk->v2Private)
        return;
    MI_BUG_ON(u32Line, MI_DEBUG_BUFINFO_ID(pstChunk->v2Private) != MI_DEBUG_BUFINFO_MAGIC);
    pstDevChn = g_pstSysModRefDbgParam->MI_SYS_DEBUG_GetDevChnInfo(pstChunk->v2Private);
    if (pstDevChn)
    {
        MI_BUG_ON(u32Line + 4, pstDevChn->u32MagicNumber != MI_DEBUG_DEVCHN_MAGIC);
        *ps32Pid = pstDevChn->s32Pid;
        eModId = pstDevChn->pstModDev->eModuleId;
    }
    else
    {
        MI_BUG_ON(u32Line + 10, MI_DEBUG_BUFINFO_ID(pstChunk->v2Private) != MI_DEBUG_BUFINFO_MAGIC);
        pstModDev = MI_DEBUG_BUFINFO_MODDEV(pstChunk->v2Private);
        eModId = pstModDev ? pstModDev->eModuleId : E_MI_MODULE_ID_SYS;
    }
    MI_COMMON_ModuleIdToPrefixName(eModId, szModName);
}

static inline const char *_MI_SYS_DEBUG_GetChunkName(MI_SYS_CHUNK_Info_t *pstChunk)
{
    if (pstChunk->s32Used != 1)
        return "NA";
    return pstChunk->au8BufName[0] ? pstChunk->au8BufName : pstChunk->au8TaskComm;
}

static void _MI_SYS_DEBUG_FormatLength(MI_VIRT vLength, char *szLength)
{
    CamOsSnprintf(szLength, SYS_PROC_LENGTH_LEN, "%lx(%lu)", vLength, vLength);
}

#define SYS_PROC_CHUNK_PRINT(bPrintk, line, fmt, args...) \
    do                                                    \
    {                                                     \
        if (bPrintk)                                      \
            CamOsPrintf(KERN_WARNING fmt, ##args);        \
        else                                              \
            DBG_KMSG(line, fmt, ##args);                  \
    } while (0)

static void MI_SYS_Chunk_DumpMgrPrintk(MI_SYS_CHUNK_Mgr_t *pstChunkMgr)
{
    MI_BOOL bPrintk = CamOsAtomicRead(&g_pstSysModRefDbgParam->stAtomMmuPrintLog);
    MI_SYS_MMA_Allocator_t *pstAllocator;
    MI_SYS_CHUNK_Info_t *pstChunk;
    char szLength[SYS_PROC_LENGTH_LEN];
    MI_S32 s32Pid;

    MI_BUG_ON(498, !pstChunkMgr);
    if (CAM_OS_LIST_EMPTY(&pstChunkMgr->stChildrenList))
    {
        pstAllocator = CAM_OS_CONTAINER_OF(pstChunkMgr, MI_SYS_MMA_Allocator_t, stChunkMgr);
        MI_BUG_ON(508, !pstAllocator);
        SYS_PROC_CHUNK_PRINT(bPrintk, 510, "%15s%15s%15s%15s\n", "mma heap name", "heap_base_phyCpuBusAddr", "length", "chunk_mgr_avail");
        SYS_PROC_CHUNK_PRINT(bPrintk, 512, "%20s%20llx%20lx%20lx\n", pstAllocator->au8HeapName, pstAllocator->phyHeapBaseCpuBusAddr, pstAllocator->vLength, pstAllocator->vLength - pstChunkMgr->vLength + pstChunkMgr->vAvail);
    }
    else
    {
        SYS_PROC_CHUNK_PRINT(bPrintk, 518, "PrivateHeap\n");
    }
    SYS_PROC_CHUNK_PRINT(bPrintk, 520, "chunk_mgr info:\n");
    SYS_PROC_CHUNK_PRINT(bPrintk, 521, "%20s%20s%20s\n", "offset", "length", "avail");
    SYS_PROC_CHUNK_PRINT(bPrintk, 522, "%20lx%20lx%20lx\n", pstChunkMgr->vOffset, pstChunkMgr->vLength, pstChunkMgr->vAvail);
    SYS_PROC_CHUNK_PRINT(bPrintk, 525, "\neach chunk info:\n");
    SYS_PROC_CHUNK_PRINT(bPrintk, 526, "%20s%25s%20s%20s%20s%20s\n", "offset", "length(hex|dec)", "used_flag", "task_name", "pid", "Module");
    for (pstChunk = pstChunkMgr->pstChunks; pstChunk; pstChunk = pstChunk->next)
    {
        char szModName[16] = "mi_sys";

        _MI_SYS_DEBUG_GetChunkUser(pstChunk, szModName, &s32Pid, 566);
        _MI_SYS_DEBUG_FormatLength(pstChunk->vLength, szLength);
        SYS_PROC_CHUNK_PRINT(bPrintk, pstChunk->au8BufName[0] ? 569 : 564, "%20lx%25s%20x%20s%20x%20s\n", pstChunk->vOffset, szLength, pstChunk->s32Used, _MI_SYS_DEBUG_GetChunkName(pstChunk), s32Pid, szModName);
    }
}

static void MI_SYS_Chunk_DumpMgr(mi_sys_DebugHandle_t handle, MI_SYS_CHUNK_Mgr_t *pstChunkMgr, void *pPrivate)
{
    MI_SYS_IMPL_DevChnPrivateMMAHeap_t *pstHeap = CAM_OS_CONTAINER_OF(pstChunkMgr, MI_SYS_IMPL_DevChnPrivateMMAHeap_t, stPrivHeapChunkMgr);
    MI_SYS_CHUNK_Info_t *pstChunk;
    char szPrefix[42] = {0};
    char szStart[12] = {0};
    char szLength[SYS_PROC_LENGTH_LEN];
    MI_S32 s32Pid;

    if (pPrivate)
    {
        DBG_INFO(623, "pstDevChnPriMMAHeap->au8MmaName:%s.\n", pstHeap->au8MmaName);
        CamOsSnprintf(szPrefix, sizeof(szPrefix), "(%s)sub_", pstHeap->au8MmaName);
    }
    CamOsSprintf(szStart, "%s_start", "pa");
    CamOsTsemDown(&pstChunkMgr->pstSemLock);
    handle.OnPrintOut(handle, "\n%schunk_mgr:\n", pPrivate ? szPrefix : "main_");
    handle.OnPrintOut(handle, "%20s%20s%20s%35s%20s%20s\n", szStart, "length", "avail", "used", "HighPeak", "LowPeak");
    handle.OnPrintOut(handle, "%20llx%20lx%20lx%35lx%20lx%20lx\n", pstChunkMgr->phyBaseAddress, pstChunkMgr->vLength, pstChunkMgr->vAvail, pstChunkMgr->vLength - pstChunkMgr->vAvail, (unsigned long)CamOsAtomicRead(&pstChunkMgr->stAtomHighPeakSize), (unsigned long)CamOsAtomicRead(&pstChunkMgr->stAtomLowPeakSize));
    pstChunk = pstChunkMgr->pstChunks;
    handle.OnPrintOut(handle, "\n%20s\n", SYS_PROC_CHUNK_DASHES);
    handle.OnPrintOut(handle, "%20s%25s%20s%35s%20s%20s\n", "offset", "length(hex|dec)", "used_flag", "task_name", "pid", "Module");
    for (; pstChunk; pstChunk = pstChunk->next)
    {
        char szModName[16] = "mi_sys";

        _MI_SYS_DEBUG_GetChunkUser(pstChunk, szModName, &s32Pid, 653);
        _MI_SYS_DEBUG_FormatLength(pstChunk->vLength, szLength);
        handle.OnPrintOut(handle, "%20lx%25s%20x%35s%20d%20s\n", pstChunk->vOffset, szLength, pstChunk->s32Used, _MI_SYS_DEBUG_GetChunkName(pstChunk), s32Pid, szModName);
    }
    CamOsTsemUp(&pstChunkMgr->pstSemLock);
}

static void *_MI_SYS_Mma_AllocatorVmapKernOffsetLength(MI_SYS_MMA_Allocator_t *pst_mma_allocator, MI_U32 offset, MI_U32 length)
{
    MI_PHY phyAddr;
    void *pVirAddr;

    MI_BUG_ON(660, !pst_mma_allocator);
    phyAddr = pst_mma_allocator->phyHeapBaseCpuBusAddr + offset;
    MI_BUG_ON(675, (phyAddr & (SYS_PROC_CACHE_LINE - 1)) || (length & (SYS_PROC_CACHE_LINE - 1)));
    if (g_pstSysModRefDbgParam->MI_SYS_DEBUG_VmaVmapKern(phyAddr, length, &pVirAddr, 0, TRUE))
    {
        DBG_ERR(680, " fail\n");
        return NULL;
    }
    MI_BUG_ON(683, !pVirAddr);
    return pVirAddr;
}

static int _MI_SYS_Mma_AllocatorVunmapKernOffsetLength(void *kern_vmap_ptr)
{
    return g_pstSysModRefDbgParam->MI_SYS_DEBUG_VmaVunmapKern(kern_vmap_ptr);
}

static MI_S32 _MI_SYS_Mma_AllocatorProcDumpInfo(mi_sys_DebugHandle_t handle, MI_SYS_MMA_Allocator_t *pst_mma_allocator)
{
    struct CamOsListHead_t *pstNode;
    MI_SYS_CHUNK_Mgr_t *pstChildMgr;

    MI_BUG_ON(698, !pst_mma_allocator);
    handle.OnPrintOut(handle, "heap_info:\n");
    handle.OnPrintOut(handle, "%20s%20s%20s%20s\n", "heap_name", "pa_start", "length", "avail");
    handle.OnPrintOut(handle, "%20s%20llx%20lx%20lx\n", pst_mma_allocator->au8HeapName, pst_mma_allocator->phyHeapBaseCpuBusAddr, pst_mma_allocator->vLength, pst_mma_allocator->vLength - pst_mma_allocator->stChunkMgr.vLength + pst_mma_allocator->stChunkMgr.vAvail);
    handle.OnPrintOut(handle, "heap_param:\n");
    handle.OnPrintOut(handle, "%20s%20s\n", "mmuEnable", "freeEntryNum");
    handle.OnPrintOut(handle, "%20d%20x\n", pst_mma_allocator->phyMmuStartAddr != 0, 0);
    CamOsMutexLock(&pst_mma_allocator->pstRtLock);
    MI_SYS_Chunk_DumpMgr(handle, &pst_mma_allocator->stChunkMgr, NULL);
    if (g_pstSysModRefDbgParam->bShowPrivMmaChunk)
    {
        CAM_OS_LIST_FOR_EACH(pstNode, &pst_mma_allocator->stChunkMgr.stChildrenList)
        {
            pstChildMgr = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_CHUNK_Mgr_t, stChildrenList);
            MI_BUG_ON(723, pstChildMgr->s32Magic != MI_DEBUG_CHUNK_MAGIC);
            MI_BUG_ON(724, !pstChildMgr->vLength);
            MI_SYS_Chunk_DumpMgr(handle, pstChildMgr, pst_mma_allocator);
        }
    }
    CamOsMutexUnlock(&pst_mma_allocator->pstRtLock);
    return MI_SUCCESS;
}

static MI_BOOL _MI_SYS_DEBUG_IsMmuUsed(void)
{
    struct CamOsListHead_t *pstNode, *pstNext;
    MI_SYS_MMA_Allocator_t *pstAllocator;

    CAM_OS_LIST_FOR_EACH_SAFE(pstNode, pstNext, g_pstSysModRefDbgParam->pstMmaHeapList)
    {
        pstAllocator = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_MMA_Allocator_t, stList);
        if (pstAllocator)
            return pstAllocator->phyMmuStartAddr != 0;
    }
    return FALSE;
}

static MI_SYS_CMDQ_BufferInfo_t *_MI_SYS_DEBUG_NewCmdqBuf(void)
{
    MI_SYS_CMDQ_BufferInfo_t *pstBuf = CamOsMemCalloc(1, sizeof(*pstBuf));

    if (!pstBuf)
        DBG_ERR(780, "fail to alloc mem\n");
    return pstBuf;
}

static MI_SYS_CMDQ_BufferInfo_t *_MI_SYS_DEBUG_NewCmdqHole(MI_PHY phyAddr, MI_U32 u32Size)
{
    MI_SYS_CMDQ_BufferInfo_t *pstBuf = _MI_SYS_DEBUG_NewCmdqBuf();

    if (!pstBuf)
        return NULL;
    pstBuf->bUsed = FALSE;
    pstBuf->phyAddr = phyAddr;
    pstBuf->length = u32Size;
    CamOsStrncpy(pstBuf->au8PrefixName, "NA", sizeof(pstBuf->au8PrefixName));
    pstBuf->s32CmdqId = -1;
    return pstBuf;
}

static void _MI_SYS_DEBUG_InsertCmdqBuf(MI_SYS_CMDQ_BufferInfo_t *pstPrev, MI_SYS_CMDQ_BufferInfo_t *pstBuf)
{
    pstBuf->pPrev = pstPrev;
    pstBuf->pNext = pstPrev->pNext;
    if (pstPrev->pNext)
        pstPrev->pNext->pPrev = pstBuf;
    pstPrev->pNext = pstBuf;
}

static MI_SYS_CMDQ_BufferInfo_t *_MI_SYS_DEBUG_GetCmdqBuf(MI_SYS_IMPL_ModDev_t *pstModDev, MI_SYS_CMDQ_Info_t *pstCmdq)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pstPriv = ((MHAL_CMDQ_CmdqInterface_t *)pstCmdq->pstInterfaceData)->pCtx;
    MI_SYS_CMDQ_BufferInfo_t *pstBuf       = _MI_SYS_DEBUG_NewCmdqBuf();

    if (!pstBuf)
        return NULL;
    CamOsStrncpy(pstBuf->au8PrefixName, "mi_sys", sizeof(pstBuf->au8PrefixName));
    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, pstBuf->au8PrefixName);
    pstBuf->bUsed = pstPriv->bUsed;
    pstBuf->phyAddr = pstPriv->tCmdqBuf.phyBufAddr;
    pstBuf->length = pstPriv->tCmdqBuf.nBufSize;
    pstBuf->s32CmdqId = pstCmdq->s32CmdqId;
    pstBuf->u8DevId = pstModDev->u8DevId;
    return pstBuf;
}

static void _MI_SYS_DEBUG_CollectCmdqBufs(MI_SYS_CMDQ_BufferInfo_t *stHead, MI_U32 *pu32Avail)
{
    MI_SYS_CMDQ_BufferInfo_t *pstTail = stHead;
    MI_SYS_CMDQ_BufferInfo_t *pstBuf;
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_SYS_CMDQ_Info_t *pstCmdq;
    MI_U32 u32IdMask = 0;
    MI_U8 i;

    CamOsRwsemDownRead(&g_pstSysModRefDbgParam->pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstModDev, &g_pstSysModRefDbgParam->stMiSysGlobalDevList, stListModDev)
    {
        for (i = 0; i < pstModDev->u8DevPassNum; i++)
        {
            CamOsTsemDown(&g_pstSysModRefDbgParam->pstLastCmdqSemLock);
            pstCmdq = pstModDev->pstDevPasses[i].pstLastCmdQ;
            pstBuf = pstCmdq ? _MI_SYS_DEBUG_GetCmdqBuf(pstModDev, pstCmdq) : NULL;
            CamOsTsemUp(&g_pstSysModRefDbgParam->pstLastCmdqSemLock);
            if (!pstBuf)
            {
                DBG_INFO(830, "no cmdq id ...\n");
                continue;
            }
            _MI_SYS_DEBUG_InsertCmdqBuf(pstTail, pstBuf);
            pstTail = pstBuf;
            if (!(u32IdMask & BIT(pstBuf->s32CmdqId & 31)))
                *pu32Avail -= pstBuf->length;
            u32IdMask |= BIT(pstBuf->s32CmdqId & 31);
        }
    }
    CamOsRwsemUpRead(&g_pstSysModRefDbgParam->pstMiSysGlobalDevListRwSemlock);
}

static void _MI_SYS_DEBUG_SortCmdqBufs(MI_SYS_CMDQ_BufferInfo_t *stHead)
{
    MI_SYS_CMDQ_BufferInfo_t *pstBuf, *pstNext;
    MI_BOOL bSwapped;

    do
    {
        bSwapped = FALSE;
        pstBuf = stHead->pNext;
        while (pstBuf && pstBuf->pNext)
        {
            pstNext = pstBuf->pNext;
            if (pstNext->phyAddr >= pstBuf->phyAddr)
            {
                pstBuf = pstNext;
                continue;
            }
            pstBuf->pPrev->pNext = pstNext;
            pstNext->pPrev = pstBuf->pPrev;
            pstBuf->pNext = pstNext->pNext;
            if (pstBuf->pNext)
                pstBuf->pNext->pPrev = pstBuf;
            pstNext->pNext = pstBuf;
            pstBuf->pPrev = pstNext;
            bSwapped = TRUE;
        }
    } while (bSwapped);
}

static void _MI_SYS_DEBUG_FillCmdqHoles(MI_SYS_CMDQ_BufferInfo_t *stHead, MI_PHY phyBase, MI_U32 u32Length)
{
    MI_SYS_CMDQ_BufferInfo_t *pstPrev = stHead;
    MI_SYS_CMDQ_BufferInfo_t *pstHole;
    MI_PHY phyNext = phyBase;
    MI_PHY phyEnd;

    if (!stHead->pNext)
        return;
    for (;;)
    {
        phyEnd = pstPrev->pNext ? pstPrev->pNext->phyAddr : phyBase + u32Length;
        if (phyNext < phyEnd)
        {
            pstHole = _MI_SYS_DEBUG_NewCmdqHole(phyNext, phyEnd - phyNext);
            if (!pstHole)
                return;
            _MI_SYS_DEBUG_InsertCmdqBuf(pstPrev, pstHole);
            pstPrev = pstHole;
        }
        pstPrev = pstPrev->pNext;
        if (!pstPrev)
            return;
        phyNext = max_t(MI_PHY, phyNext, pstPrev->phyAddr + pstPrev->length);
    }
}

static MI_S32 MI_SYS_Cmd_CmdqMemDumpInfo(mi_sys_DebugHandle_t handle)
{
    MI_SYS_CMDQ_BufferInfo_t *stHead, *pstBuf, *pstNext;
    MI_PHY phyBase = 0;
    MI_U32 u32Length = 0;
    MI_U32 u32Avail;
    MI_BOOL bMmu;
    char szStart[12] = {0};

    CamOsTsemDown(&g_pstSysModRefDbgParam->pstMmaListSemlock);
    bMmu = _MI_SYS_DEBUG_IsMmuUsed();
    CamOsTsemUp(&g_pstSysModRefDbgParam->pstMmaListSemlock);
    CamOsSprintf(szStart, "%s_start", bMmu ? "vpa" : "pa");
    handle.OnPrintOut(handle, "\n(CMDMEM)sub_chunk_mgr:\n");
    handle.OnPrintOut(handle, "%20s%20s%20s\n", szStart, "length", "avail");
    g_pstSysModRefDbgParam->MI_SYS_DEBUG_CmdqGetBufMap(&u32Length, &phyBase);
    u32Avail = u32Length;

    stHead = _MI_SYS_DEBUG_NewCmdqBuf();
    if (!stHead)
        return MI_ERR_SYS_FAILED;
    _MI_SYS_DEBUG_CollectCmdqBufs(stHead, &u32Avail);
    _MI_SYS_DEBUG_SortCmdqBufs(stHead);
    _MI_SYS_DEBUG_FillCmdqHoles(stHead, phyBase, u32Length);

    handle.OnPrintOut(handle, "%20llx%20x%20x\n", phyBase, u32Length, u32Avail);
    if (stHead->pNext)
    {
        handle.OnPrintOut(handle, "\n%20s\n", SYS_PROC_CHUNK_DASHES);
        handle.OnPrintOut(handle, "%20s%20s%20s%20s%20s\n", "offset", "length", "used_flag", "cmdq_id", "ModDev");
    }
    for (pstBuf = stHead->pNext; pstBuf; pstBuf = pstBuf->pNext)
    {
        MI_PHY phyOffset = pstBuf->phyAddr - stHead->pNext->phyAddr;

        if (CamOsStrncmp("NA", pstBuf->au8PrefixName, CamOsStrlen(pstBuf->au8PrefixName)) == 0)
            handle.OnPrintOut(handle, "%20llx%20x%20d%20d%20s\n", phyOffset, pstBuf->length, pstBuf->bUsed, pstBuf->s32CmdqId, pstBuf->au8PrefixName);
        else
            handle.OnPrintOut(handle, "%20llx%20x%20d%20d%20s%d\n", phyOffset, pstBuf->length, pstBuf->bUsed, pstBuf->s32CmdqId, pstBuf->au8PrefixName, pstBuf->u8DevId);
    }
    for (pstBuf = stHead; pstBuf; pstBuf = pstNext)
    {
        pstNext = pstBuf->pNext;
        CamOsMemRelease(pstBuf);
    }
    return MI_SUCCESS;
}

static MI_S32 MI_SYS_Mma_AllocatorProcDumpAttr(mi_sys_DebugHandle_t handle, void *private)
{
    MI_SYS_MMA_Allocator_t *pstAllocator;
    struct CamOsListHead_t *pstNode, *pstChild;

    CamOsTsemDown(&g_pstSysModRefDbgParam->pstMmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pstNode, g_pstSysModRefDbgParam->pstMmaHeapList)
    {
        pstAllocator = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_MMA_Allocator_t, stList);
        if (pstAllocator != private)
            continue;
        _MI_SYS_Mma_AllocatorProcDumpInfo(handle, pstAllocator);
        CAM_OS_LIST_FOR_EACH(pstChild, &pstAllocator->stChildrenList)
            _MI_SYS_Mma_AllocatorProcDumpInfo(handle, CAM_OS_CONTAINER_OF(pstChild, MI_SYS_MMA_Allocator_t, stList));
        break;
    }
    CamOsTsemUp(&g_pstSysModRefDbgParam->pstMmaListSemlock);
    MI_SYS_Cmd_CmdqMemDumpInfo(handle);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_DEBUG_WriteChunks(CamFsFd fd, MI_SYS_MMA_Allocator_t *pstAllocator, mi_sys_AllocatorEchoCmdInfo_t *cmd_info, MI_U8 *pu8VirAddr)
{
    MI_SYS_CHUNK_Info_t *pstChunk;
    MI_U32 u32Offset = cmd_info->offset;
    MI_U32 u32Length = cmd_info->length;
    MI_U32 u32End, u32Size;
    MI_U8 *pu8Data;

    for (pstChunk = pstAllocator->stChunkMgr.pstChunks; pstChunk; pstChunk = pstChunk->next)
    {
        u32End = pstChunk->vOffset + pstChunk->vLength;
        if (u32Offset < pstChunk->vOffset || u32Offset > u32End)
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

static MI_S32 MI_SYS_Mma_AllocatorProcExecCmd(mi_sys_DebugHandle_t handle, mi_sys_AllocatorEchoCmdInfo_t *cmd_info, void *private)
{
    MI_SYS_MMA_Allocator_t *pstAllocator = private;
    MI_U8 *pu8VirAddr;
    CamFsFd fd;
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;

    if (cmd_info->offset >= pstAllocator->vLength || !cmd_info->length || cmd_info->length > pstAllocator->vLength - cmd_info->offset)
    {
        DBG_ERR(1060, "invalid offset or length,offset=%u,length=%u   max_offset=%u\n", cmd_info->offset, cmd_info->length, (MI_U32)pstAllocator->vLength);
        return MI_ERR_SYS_FAILED;
    }
    if (((pstAllocator->phyHeapBaseCpuBusAddr + cmd_info->offset) & (SYS_PROC_CACHE_LINE - 1)) || (cmd_info->length & (SYS_PROC_CACHE_LINE - 1)))
    {
        DBG_ERR(1068, "fail,error!Not allowed vmap kern,both start addr 0x%llx and length  %x should  be  0x%xBytes aligned!!!\n", pstAllocator->phyHeapBaseCpuBusAddr + cmd_info->offset, cmd_info->length, SYS_PROC_CACHE_LINE);
        return MI_ERR_SYS_FAILED;
    }
    CamOsSnprintf((char *)&cmd_info->au8DirName[cmd_info->u32DirSize], sizeof(cmd_info->au8DirName) - cmd_info->u32DirSize, "%smma__%s__%u__%u.bin", cmd_info->au8DirName[cmd_info->u32DirSize - 1] == '/' ? "" : "/", pstAllocator->au8HeapName, cmd_info->offset, cmd_info->length);
    CamOsPrintf("%s %d  dir_and_file_name  is %s\n", __FUNCTION__, 1086, cmd_info->au8DirName);
    if (CamFsOpen(&fd, (char *)cmd_info->au8DirName, SYS_PROC_DUMP_FLAGS, 0777) != CAM_FS_OK)
    {
        DBG_ERR(1091, "open %s fail \n", cmd_info->au8DirName);
        return MI_ERR_SYS_FAILED;
    }
    CamOsMutexLock(&pstAllocator->pstRtLock);
    CamOsTsemDown(&pstAllocator->stChunkMgr.pstSemLock);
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
    CamOsTsemUp(&pstAllocator->stChunkMgr.pstSemLock);
    CamOsMutexUnlock(&pstAllocator->pstRtLock);
    CamFsClose(fd);
    return s32Ret;
}

int MI_SYS_Mma_HeapInfoShow(void)
{
    struct CamOsListHead_t *pstNode;
    MI_SYS_MMA_Allocator_t *pstAllocator;

    CamOsTsemDown(&g_pstSysModRefDbgParam->pstMmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pstNode, g_pstSysModRefDbgParam->pstMmaHeapList)
    {
        pstAllocator = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_MMA_Allocator_t, stList);
        MI_BUG_ON(1172, !pstAllocator);
        CamOsPrintf("heap_name:%s\naddr:0x%llx \nlength:0x%lx \navail:0x%lx \n", pstAllocator->au8HeapName, pstAllocator->phyHeapBaseCpuBusAddr, pstAllocator->vLength, pstAllocator->vLength - pstAllocator->stChunkMgr.vLength + pstAllocator->stChunkMgr.vAvail);
    }
    CamOsTsemUp(&g_pstSysModRefDbgParam->pstMmaListSemlock);
    return 0;
}

static MI_S32 MI_SYS_Adaptor_AllocatorProcDumpAttr(mi_sys_DebugHandle_t handle, void *private)
{
    MI_SYS_ADAPTOR_Allocator_t *pstAllocator = private;
    MI_S32 s32Ret;

    MI_BUG_ON(1191, !pstAllocator);
    MI_BUG_ON(1192, !pstAllocator->stCustOps.procfs_dump_attr);
    MI_BUG_ON(1193, !pstAllocator->pCustPrivateData);
    CamOsTsemDown(&pstAllocator->pstSemLock);
    s32Ret = pstAllocator->stCustOps.procfs_dump_attr(handle, pstAllocator->pCustPrivateData);
    CamOsTsemUp(&pstAllocator->pstSemLock);
    return s32Ret;
}

static MI_S32 MI_SYS_Adaptor_AllocatorProcExecCmd(mi_sys_DebugHandle_t handle, mi_sys_AllocatorEchoCmdInfo_t *cmd_info, void *private)
{
    MI_SYS_ADAPTOR_Allocator_t *pstAllocator = private;
    MI_S32 s32Ret;

    MI_BUG_ON(1210, !pstAllocator);
    MI_BUG_ON(1211, !pstAllocator->stCustOps.procfs_exec_cmd);
    MI_BUG_ON(1212, !pstAllocator->pCustPrivateData);
    MI_BUG_ON(1213, !cmd_info);
    CamOsTsemDown(&pstAllocator->pstSemLock);
    s32Ret = pstAllocator->stCustOps.procfs_exec_cmd(handle, cmd_info, pstAllocator->pCustPrivateData);
    CamOsTsemUp(&pstAllocator->pstSemLock);
    return s32Ret;
}

static MI_S32 MI_SYS_Meta_AllocatorProcDumpAttr(mi_sys_DebugHandle_t handle, void *private)
{
    MI_SYS_META_Allocator_t *pstAllocator = private;
    MI_SYS_META_BufAllocation_t *pstBuf;
    struct CamOsListHead_t *pstNode;
    MI_U32 u32FreeCnt = 0;

    handle.OnPrintOut(handle, "===================  start meta_info  ================================\n");
    CamOsTsemDown(&pstAllocator->pstSemLock);
    CAM_OS_LIST_FOR_EACH(pstNode, &pstAllocator->stListOfFreeAllocations)
    {
        MI_BUG_ON(1239, !pstNode);
        u32FreeCnt++;
    }
    handle.OnPrintOut(handle, "basic info:\n");
    handle.OnPrintOut(handle, "each meta data size:%d    total_count_with_metadatasize  %d    total_free_count_with_metadatasize:%u\n", SYS_PROC_META_SIZE, SYS_PROC_META_COUNT, u32FreeCnt);
    CamOsTsemUp(&pstAllocator->pstSemLock);
    handle.OnPrintOut(handle, "meta info :\n");
    handle.OnPrintOut(handle, "ref_cnt=%d  \n", CamOsAtomicRead(&pstAllocator->stdAllocator.stRefCnt));
    CamOsTsemDown(&pstAllocator->pstSemLock);
    handle.OnPrintOut(handle, "each allocation info:\n");
    handle.OnPrintOut(handle, "offset_in_pool   length    phy_addr       va_in_kern        real_used_flag\n");
    CAM_OS_LIST_FOR_EACH(pstNode, &pstAllocator->stListOfAllAllocations)
    {
        pstBuf = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_META_BufAllocation_t, stListInAllList);
        handle.OnPrintOut(handle, "0x%lx        0x%lx         0x%llx      %s             ", pstBuf->vOffsetInPool, pstBuf->vLength, pstBuf->phyCpuBusAddr, pstBuf->pVaInKern ? "yes" : "no");
        handle.OnPrintOut(handle, CAM_OS_LIST_EMPTY(&pstBuf->stListInFreeList) ? "1\n" : "0\n");
    }
    CamOsTsemUp(&pstAllocator->pstSemLock);
    handle.OnPrintOut(handle, "===================  end meta_info  ================================\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_DEBUG_WriteMeta(CamFsFd fd, MI_SYS_META_Allocator_t *pstAllocator, MI_U32 u32Offset, MI_U32 u32Length)
{
    MI_SYS_META_BufAllocation_t *pstBuf;
    struct CamOsListHead_t *pstNode;
    MI_U32 u32Expected = 0;
    MI_U32 u32End, u32Size;
    MI_S32 s32Ret;
    MI_U8 *pu8Data;

    CAM_OS_LIST_FOR_EACH(pstNode, &pstAllocator->stListOfAllAllocations)
    {
        pstBuf = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_META_BufAllocation_t, stListInAllList);
        MI_BUG_ON(1321, pstBuf->vOffsetInPool != u32Expected);
        u32Expected += pstBuf->vLength;
        u32End = pstBuf->vOffsetInPool + pstBuf->vLength;
        if (u32Offset < pstBuf->vOffsetInPool || u32Offset > u32End)
            continue;
        pu8Data = (MI_U8 *)pstBuf->pVaInKern + (u32Offset - pstBuf->vOffsetInPool);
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

static MI_S32 MI_SYS_Meta_AllocatorProcExecCmd(mi_sys_DebugHandle_t handle, mi_sys_AllocatorEchoCmdInfo_t *cmd_info, void *private)
{
    MI_SYS_META_Allocator_t *pstAllocator = private;
    MI_U32 u32PoolSize = SYS_PROC_META_SIZE * SYS_PROC_META_COUNT;
    CamFsFd fd;
    MI_S32 s32Ret;

    if (cmd_info->offset >= u32PoolSize || !cmd_info->length || cmd_info->length > u32PoolSize - cmd_info->offset)
    {
        DBG_ERR(1294, "invalid offset or length,offset=%u,length=%u   max_offset=%u\n", cmd_info->offset, cmd_info->length, u32PoolSize);
        return E_MI_ERR_FAILED;
    }
    CamOsSnprintf((char *)&cmd_info->au8DirName[cmd_info->u32DirSize], sizeof(cmd_info->au8DirName) - cmd_info->u32DirSize, "%smeta__%u__%u.bin", cmd_info->au8DirName[cmd_info->u32DirSize - 1] == '/' ? "" : "/", cmd_info->offset, cmd_info->length);
    if (CamFsOpen(&fd, (char *)cmd_info->au8DirName, SYS_PROC_DUMP_FLAGS, 0777) != CAM_FS_OK)
        return E_MI_ERR_FAILED;
    CamOsTsemDown(&pstAllocator->pstSemLock);
    s32Ret = _MI_SYS_DEBUG_WriteMeta(fd, pstAllocator, cmd_info->offset, cmd_info->length);
    CamOsTsemUp(&pstAllocator->pstSemLock);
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
    MI_SYS_PROC_AllocatorItem_t *pstItem = pData;
    mi_sys_DebugHandle_t handle = {MI_SYS_Proc_DevOnPrintOutSeqWrite, q};

    if (pstItem->eAllocatorProcType >= E_ALLOCATOR_PROC_MAX)
    {
        MI_SYS_PROC_BugOn(1474);
        return;
    }
    g_AllocatorProcOps[pstItem->eAllocatorProcType].OnDumpAllocatorAttr(handle, pstItem->pAllocatorPrivateData);
}

static void _MI_SYS_Proc_DevAllocatorWriteHelp(mi_sys_DebugHandle_t handle)
{
    handle.OnPrintOut(handle, "Allocator echo command only support help command and the below dump data command:\n");
    handle.OnPrintOut(handle, "  echo path offset length > /proc/mi_modules/mi_modulename/mi_modulenamedeviceid  \n");
    handle.OnPrintOut(handle, "       path is absolute path,not include file name.\n");
    handle.OnPrintOut(handle, "            offset is logical offset in this allocator that dump data start.\n");
    handle.OnPrintOut(handle, "                   length means how much data will be dumpped.\n");
    handle.OnPrintOut(handle, "       modulename like vpe,disp ; deviceid like 0,1,2 .\n");
}

static MI_BOOL _MI_SYS_DEBUG_ParseAllocatorCmd(char **apcArg, mi_sys_AllocatorEchoCmdInfo_t *pstCmd)
{
    pstCmd->u32DirSize = strlen(apcArg[0]);
    if (apcArg[0][0] != '/' || pstCmd->u32DirSize > sizeof(pstCmd->au8DirName) - SYS_PROC_FILE_NAME_LEN)
    {
        DBG_ERR(1540, "need an absolute path of up to %d characters! you can \"echo help >\" for help \n", (int)sizeof(pstCmd->au8DirName) - SYS_PROC_FILE_NAME_LEN);
        return FALSE;
    }
    CamOsMemcpy(pstCmd->au8DirName, apcArg[0], pstCmd->u32DirSize + 1);
    if (!MI_DEBUG_ParseNum(apcArg[1], U32_MAX, &pstCmd->offset) || !MI_DEBUG_ParseNum(apcArg[2], U32_MAX, &pstCmd->length))
    {
        DBG_ERR(1565, "offset or length is invalid! you can \"echo help >\" for help \n");
        return FALSE;
    }
    return TRUE;
}

static void _MI_SYS_DEBUG_RunAllocatorCmd(MI_SYS_PROC_AllocatorItem_t *pstItem, char *szLine, mi_sys_AllocatorEchoCmdInfo_t *pstCmd)
{
    mi_sys_DebugHandle_t handle = {MI_SYS_Proc_DevOnPrintOutVprintk, pstItem};
    char *apcArg[3];

    if (MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg)) != ARRAY_SIZE(apcArg))
    {
        _MI_SYS_Proc_DevAllocatorWriteHelp(handle);
        return;
    }
    if (_MI_SYS_DEBUG_ParseAllocatorCmd(apcArg, pstCmd))
        g_AllocatorProcOps[pstItem->eAllocatorProcType].OnAllocatorExecCmd(handle, pstCmd, pstItem->pAllocatorPrivateData);
}

static void _MI_SYS_Proc_DevAllocatorWrite(char *pBuf, int nLen, void *pData)
{
    MI_SYS_PROC_AllocatorItem_t *pstItem = pData;
    mi_sys_AllocatorEchoCmdInfo_t *pstCmd;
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

SYS_PROC_COUNTED_CALL(_MI_SYS_Proc_AllocatorRead, (CamProcSeqFile_t *q, void *pData), _MI_SYS_Proc_AllocatorReadProc(q, pData))
SYS_PROC_COUNTED_CALL(_MI_SYS_Proc_AllocatorWrite, (char *pBuf, int nLen, void *pData), _MI_SYS_Proc_DevAllocatorWrite(pBuf, nLen, pData))

static MI_SYS_PROC_CommonProcParam_t s_stAllocatorProc = {
    .pfnReadProc = _MI_SYS_Proc_AllocatorRead,
    .pfnWriteProc = _MI_SYS_Proc_AllocatorWrite,
};

static void _MI_SYS_DEBUG_MiuProtectHelp(void)
{
    CamOsPrintf("\n====================================================================================\n");
    CamOsPrintf("Usage:  ------------------------------------------------------------------------------\n");
    CamOsPrintf("set_miu_block3_status miu_number miu_block_id ProtectId Start_address End_address 1/0-\n");
    CamOsPrintf("Parameters:\n");
    CamOsPrintf("miu_number:                0,1,2\n");
    CamOsPrintf("miu_block_id:              miu: (%d...%d) mmu: (%d...%d)\n", 0, 7, 0, -1);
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

    g_pstSysModRefDbgParam->MI_SYS_DEBUG_MProtectGetMiuInfo(&bMiuProtect, &bKprotect, NULL);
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
    s32Ret = g_miSysInternalApis.mi_sys_SetMiuProtect(u32Miu, u32Block, argv[3], u64Start, u64End, u32Enable);
    if (s32Ret)
        CamOsPrintf("\nSet miu Fail!!! ret =:%d\n", s32Ret);
    else
        CamOsPrintf("\nSet miu Success!!!\n");
}

static void _MI_SYS_Mprotect_KprotectStatus(CamProcSeqFile_t *m, void *pData)
{
    MI_BOOL bMiuProtect = FALSE;
    MI_BOOL bKprotect = FALSE;
    MI_SYS_MPROTECT_Ranges_t *pstRanges;
    MI_SYS_MPROTECT_Range_t *pstRange;
    struct CamOsListHead_t *pstNode;
    unsigned int miu = 0;
    unsigned long offset = 0;
    MI_U16 *pu16ClientId;
    char *szClient;

    g_pstSysModRefDbgParam->MI_SYS_DEBUG_MProtectGetMiuInfo(&bMiuProtect, &bKprotect, &pstRanges);
    if (!bMiuProtect)
        return;
    CamProcSeqPrintf(m, "===================  start miu_protect_info  ================================\n");
    if (!bKprotect)
        CamProcSeqPrintf(m, "Miu protect Mma Heap disabled\n");
    if (lx_mem_size != (phys_addr_t)-1)
    {
        g_pstSysModRefDbgParam->MI_SYS_DEBUG_CpuBusAddrToMiuOffset(lx_mem_addr, &miu, &offset);
        CamProcSeqPrintf(m, "LX :\n");
        CamProcSeqPrintf(m, "cpu_start_addr:0x%llx    size:0x%llx\n", (MI_U64)lx_mem_addr, (MI_U64)lx_mem_size);
    }
    CamProcSeqPrintf(m, "\n\nmiu_index   miuBlockIndex   start_cpu_bus_pa   length\n");
    pstRanges += miu;
    CamOsMutexLock(&pstRanges->pstMutexLock);
    CAM_OS_LIST_FOR_EACH(pstNode, &pstRanges->stListHead)
    {
        pstRange = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_MPROTECT_Range_t, stListNode);
        CamProcSeqPrintf(m, "\n\n%15s%15s%25s%25s%20s\n", "miu_index", "miuBlockIndex", "start_cpu_bus_pa", "end_cpu_bus_pa", "length");
        CamProcSeqPrintf(m, "Hex: %10x%15x%25llx%25llx%20llx\n", miu, pstRange->u8MiuBlockIndex, pstRange->phyStartCpuBusPa, pstRange->phyStartCpuBusPa + pstRange->u64Length, pstRange->u64Length);
        CamProcSeqPrintf(m, "\n");
        CamProcSeqPrintf(m, "    MmuProtect IP white list:\n");
        pu16ClientId = drv_miu_protect_list(pstRange->u8MiuBlockIndex, NULL);
        CamProcSeqPrintf(m, "%15s%40s\n", "clientId", "name");
        for (; pu16ClientId && *pu16ClientId; pu16ClientId++)
        {
            CamProcSeqPrintf(m, "%13s%02x", "0x", *pu16ClientId);
            szClient = drv_miu_client_id_to_name(*pu16ClientId, TRUE);
            CamProcSeqPrintf(m, "%40s", szClient ? szClient : "error");
            CamProcSeqPrintf(m, "\n");
        }
    }
    CamOsMutexUnlock(&pstRanges->pstMutexLock);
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
    if (*g_pstSysModRefDbgParam->ps32SysInitCnt > 1 && !CAM_OS_LIST_EMPTY(&g_pstSysModRefDbgParam->stMiSysGlobalDevList))
    {
        CAM_OS_LIST_FOR_EACH(pstNode, &g_pstSysModRefDbgParam->stMiSysGlobalDevList)
            CamOsPrintf("pstModDev:%d not exit! Cannot free mma memory.\n", CAM_OS_CONTAINER_OF(pstNode, MI_SYS_IMPL_ModDev_t, stListModDev)->eModuleId);
        return MI_ERR_SYS_NOITEM;
    }
    for (i = 0; i < sgs_driver_boot_mma_buffer_num; i++)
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
    return g_miSysInternalApis.mi_sys_FreeMmapReservedArea(pszArg[0]);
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

SYS_PROC_COUNTED_CALL(_MI_SYS_Proc_DumpChunkMgr, (MI_SYS_CHUNK_Mgr_t *pstMgr), MI_SYS_Chunk_DumpMgrPrintk(pstMgr))
SYS_PROC_COUNTED_CALL(_MI_SYS_Proc_DumpFrcOutputport, (MI_SYS_IMPL_OutputPort_t *pstPort), MI_SYS_Dump_Frc_Outputport(pstPort))
SYS_PROC_COUNTED_CALL(_MI_SYS_Proc_DumpFrcInputport, (MI_SYS_IMPL_InputPort_t *pstPort), MI_SYS_Dump_Frc_Inputport(pstPort))

void MI_SYS_Proc_Debug_Init(void)
{
    g_pstSysModRefDbgParam = g_miSysInternalApis.mi_sys_DebugGetRefDbgParam();
    g_pstSysModRefDbgParam->pstCommonProc = &s_stCommonProc;
    g_pstSysModRefDbgParam->pstAllocatorProc = &s_stAllocatorProc;
    g_pstSysModRefDbgParam->MI_SYS_DUMP_ChunkMgrPrintk = _MI_SYS_Proc_DumpChunkMgr;
    g_pstSysModRefDbgParam->MI_SYS_DUMP_FrcOutputport = _MI_SYS_Proc_DumpFrcOutputport;
    g_pstSysModRefDbgParam->MI_SYS_DUMP_FrcInputport = _MI_SYS_Proc_DumpFrcInputport;
    g_miSysInternalApis.mi_sys_DebugOnExecCmd = MI_SYS_Proc_Debug_OnExecCmd;
    if (!CamProcCreate("miu_protect", g_pstSysModRefDbgParam->pstMmaProc, _MI_SYS_Mprotect_KprotectStatus, _MI_SYS_Mprotect_MiuProtectWrite, NULL))
        DBG_ERR(1977, "failed to create procfs file miu_protect.\n");
    CamProcCreate("reserve_2_free", g_pstSysModRefDbgParam->pstSysDevProc, _MI_SYS_IMPL_file_show, _MI_SYS_IMPL_FreeLxMem_write, g_mmaHeapFile);
}

void MI_SYS_Proc_Debug_Deinit(void)
{
    CamOsRwsemDownWrite(&g_pstSysModRefDbgParam->stProcSem);
    g_pstSysModRefDbgParam->pstAllocatorProc = NULL;
    g_pstSysModRefDbgParam->pstCommonProc = NULL;
    CamOsRwsemUpWrite(&g_pstSysModRefDbgParam->stProcSem);
    g_pstSysModRefDbgParam->MI_SYS_DUMP_ChunkMgrPrintk = NULL;
    g_pstSysModRefDbgParam->MI_SYS_DUMP_FrcInputport = NULL;
    g_pstSysModRefDbgParam->MI_SYS_DUMP_FrcOutputport = NULL;
    g_miSysInternalApis.mi_sys_DebugOnExecCmd = NULL;
    do
    {
        CamOsMsSleep(10);
    } while (CamOsAtomicRead(&g_stRunningCalls));
    CamProcRemoveEntry("miu_protect", g_pstSysModRefDbgParam->pstMmaProc);
    CamProcRemoveEntry("reserve_2_free", g_pstSysModRefDbgParam->pstSysDevProc);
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
