#include <linux/kernel.h>
#include <linux/seq_file.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "../sys/mi_sys_local.h"
#include "mi_debug.h"
#include "sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../sys/mi_sys_inferGraph.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "../sys/mi_sys_buf_mgr.h"
#include "../sys/mi_sys_adaptor_heap.h"
#include "../sys/hal_common/hashtable.h"
#include "../sys/hal_common/hal_cmdq_reg.h"
#include "../sys/hal_common/hal_cmdq_misc.h"
#include "../sys/hal_common/drvcmdq_stat.h"
#include "sys/mi_sys_proc_fs_internal.h"
#include "../sys/mi_sys_chunk.h"
#include "../sys/mi_sys_modparam.h"
#include "../sys/mi_sys_mma_heap.h"
#include "../sys/mi_sys_cmdq.h"
#include "../sys/mi_sys_frc.h"
#include "sys/mi_sys_impl.h"
#include "../sys/mi_sys_proc.h"
#include "../sys/mi_sys_mprotect.h"
#include "../sys/mi_sys_common_param.h"
#include "../sys/mi_sys_meta_heap.h"
#include "internal/kernel/mi_common_internal.h"
#include "drv_miu.h"
#include "hal_debug.h"
#include "mi_debug_sys_proc.h"

#define SYS_PROC_LINE_LEN      256
#define SYS_PROC_ARG_MAX       20
#define SYS_PROC_META_SIZE     0x100
#define SYS_PROC_META_COUNT    0x80
#define SYS_PROC_MIU_ARG_NUM   7
#define SYS_PROC_MIU_LINE_LEN  150
#define SYS_PROC_CACHE_LINE    64
#define SYS_PROC_LOW_MEM_SIZE  0x40000000
#define SYS_PROC_HIGH_MEM_BASE 0x100000000ULL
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
    MI_U8 *arg[3];
} MI_SYS_FreeLxMem_Cmd_t;

typedef struct
{
    MI_BOOL bInitFlag;
    mi_sys_ModuleDevProcfsOps_t *Ops;
} mi_sys_ModuleDevDbgParamOps_t;

MI_SYS_ModRefDbgParam_t *g_pstSysModRefDbgParam;

static mi_sys_ModuleDevDbgParamOps_t g_stModDebugParam[46];

static char g_mmaHeapFile[256];

static __always_inline MI_BOOL _MI_SYS_DEBUG_IsArgEnd(MI_U8 u8Char)
{
    return u8Char == '\0' || u8Char == ' ' || u8Char == '\t' || u8Char == '\n' || u8Char == '\r';
}

static __always_inline void _MI_SYS_DEBUG_GetChunkUser(MI_SYS_Chunk_Info_t *pstChunk, char *szModName, MI_S32 *ps32Pid, MI_U32 u32Line)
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

static __always_inline const char *_MI_SYS_DEBUG_GetChunkName(MI_SYS_Chunk_Info_t *pstChunk)
{
    if (pstChunk->buf_name[0])
        return pstChunk->used == 1 ? pstChunk->buf_name : "NA";
    return pstChunk->used == 1 ? pstChunk->task_comm : "NA";
}

static __always_inline void _MI_SYS_DEBUG_MiuProtectHelp(void)
{
    CamOsPrintf("Parameters:\n");
    CamOsPrintf("miu_number:                0,1,2\n");
    CamOsPrintf("miu_block_id:              miu: (%d...%d) mmu: (%d...%d)\n", 0, 4, 0, -1);
    CamOsPrintf("ProtectId :                You can check in mhal_miu.c in kernel\n");
    CamOsPrintf("Start_address~End_address: The area you want to protect(Add MIU_BUS_BASE)\n");
    CamOsPrintf("\n=======================================================================\n");
}

static __always_inline void _MI_SYS_DEBUG_SqueezeSpaces(char *szText)
{
    MI_U8 u8Src, u8Dst = 0;
    MI_U8 u8Spaces = 0;

    for (u8Src = 0; szText[u8Src]; u8Src++)
    {
        if (szText[u8Src] == ' ')
            u8Spaces++;
        else
            u8Spaces = 0;
        if (u8Spaces > 1 || (u8Src == 0 && szText[0] == ' '))
            continue;
        szText[u8Dst++] = szText[u8Src];
    }
    if (u8Dst && szText[u8Dst - 1] == ' ')
        u8Dst--;
    szText[u8Dst] = '\0';
}

MI_S32 MI_SYS_Proc_Debug_Register(MI_ModuleId_e eModuleId, mi_sys_ModuleDevProcfsOps_t *pRegFunc, void ***pModParam)
{
    mi_sys_ModuleDevDbgParamOps_t *pstParam = &g_stModDebugParam[eModuleId];

    MI_BUG_ON(78, eModuleId >= E_MI_MODULE_ID_MAX);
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
    mi_sys_ModuleDevDbgParamOps_t *pstParam = &g_stModDebugParam[eModuleId];

    MI_BUG_ON(111, eModuleId >= E_MI_MODULE_ID_MAX);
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
    CamOsPrintf(szLine);
    return MI_SUCCESS;
}

static MI_S32 MI_SYS_Proc_DevOnPrintOutSeqWrite(MI_SYS_DEBUG_HANDLE_t handle, char *data, ...)
{
    va_list args;

    MI_BUG_ON(223, !handle.file);
    va_start(args, data);
    seq_vprintf(handle.file, data, args);
    va_end(args);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Proc_DevParseStringsStart(MI_U8 *pStr, MI_U8 **argv)
{
    MI_U8 *pu8End;
    MI_U8 u8Len;
    MI_U8 argc = 0;

    MI_BUG_ON(240, !pStr);
    for (;;)
    {
        while (*pStr == ' ')
            pStr++;
        for (pu8End = pStr; !_MI_SYS_DEBUG_IsArgEnd(*pu8End); pu8End++)
            ;
        u8Len = pu8End - pStr;
        if (!u8Len)
            return argc;
        argv[argc] = CamOsMemAlloc(u8Len + 1);
        MI_BUG_ON(259, !argv[argc]);
        CamOsStrncpy((char *)argv[argc], (char *)pStr, u8Len);
        argv[argc][u8Len] = '\0';
        argc++;
        pStr = pu8End;
    }
}

static MI_S32 _MI_SYS_Proc_DevParseStringsEnd(MI_U8 argc, MI_U8 **argv)
{
    MI_U32 i;

    MI_BUG_ON(279, !argc);
    for (i = 0; i < argc; i++)
    {
        MI_BUG_ON(283, !argv[i]);
        CamOsMemRelease(argv[i]);
    }
    return MI_SUCCESS;
}

static int str2val(char *str, unsigned int str_len, unsigned int *data)
{
    unsigned int base = 10;
    unsigned int value = 0;
    unsigned int i = 0;
    unsigned int digit;

    if (str[0] == '0' && (str[1] == 'x' || str[1] == 'X'))
    {
        base = 16;
        i = 2;
    }
    for (; i < str_len && (MI_U8)str[i] >= ' '; i++)
    {
        digit = (MI_U8)str[i];
        if (base == 16 && digit >= 'a')
        {
            if (digit > 'f')
                return -1;
            digit -= 'a' - 10;
        }
        else if (base == 16 && digit >= 'A')
        {
            if (digit > 'F')
                return -1;
            digit -= 'A' - 10;
        }
        else
        {
            if (digit < '0' || digit > '9')
                return -1;
            digit -= '0';
        }
        value = value * base + digit;
    }
    *data = value;
    return 0;
}

static __always_inline MI_S32 _MI_SYS_DEBUG_DumpModule(CamProcSeqFile_t *q, mi_sys_ModuleDevProcfsOps_t *pstOps, MI_SYS_ModDev_t *pstModDev)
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
    DRV_PROC_ITEM_S *            pstProcItem = pData;
    MI_SYS_DEBUG_HANDLE_t        handle      = {MI_SYS_Proc_DevOnPrintOutSeqWrite, q};
    mi_sys_ModuleDevProcfsOps_t *pstOps      = g_stModDebugParam[pstProcItem->pstModDev->eModuleId].Ops;
    MI_S32                       s32Ret      = MI_SUCCESS;

    switch (pstProcItem->pstModDev->eModuleId)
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
            MI_SYS_Proc_DevDumpDevCommonInfo(handle, pstProcItem->pstModDev->u8DevId, pstProcItem->pstModDev);
            MI_SYS_Proc_DevDumpChnCommonInfo(handle, pstProcItem->pstModDev->u8DevId, pstProcItem->pstModDev);
            MI_SYS_Proc_DevDumpInputportCommonInfo(handle, pstProcItem->pstModDev->u8DevId, pstProcItem->pstModDev);
            MI_SYS_Proc_DevDumpOutputportCommonInfo(handle, pstProcItem->pstModDev->u8DevId, pstProcItem->pstModDev);
            break;
    }
    DBG_INFO(375, "\n");
    if (!pstOps)
    {
        return;
    }
    if (pstOps->OnDumpDevAttr)
    {
        s32Ret = pstOps->OnDumpDevAttr(handle, pstProcItem->pstModDev->u8DevId, pstProcItem->pstModDev->pUsrData);
    }
    if (s32Ret == MI_SUCCESS && pstOps->OnDumpChannelAttr)
    {
        s32Ret = pstOps->OnDumpChannelAttr(handle, pstProcItem->pstModDev->u8DevId, pstProcItem->pstModDev->pUsrData);
    }
    if (s32Ret == MI_SUCCESS && pstOps->OnDumpInputPortAttr)
    {
        s32Ret = pstOps->OnDumpInputPortAttr(handle, pstProcItem->pstModDev->u8DevId, pstProcItem->pstModDev->pUsrData);
    }
    if (s32Ret == MI_SUCCESS && pstOps->OnDumpOutPortAttr)
    {
        s32Ret = pstOps->OnDumpOutPortAttr(handle, pstProcItem->pstModDev->u8DevId, pstProcItem->pstModDev->pUsrData);
    }
    if (s32Ret != MI_SUCCESS)
    {
        CamProcSeqPrintf(q, "debug code in %s:%d  ret=0x%x\n", __FUNCTION__, 440, s32Ret);
    }
}

static void _MI_SYS_Proc_DevCommonWrite(char *pBuf, int nLen, void *pData)
{
    DRV_PROC_ITEM_S *            pstProcItem = pData;
    mi_sys_ModuleDevProcfsOps_t *pstOps      = g_stModDebugParam[pstProcItem->pstModDev->eModuleId].Ops;
    MI_SYS_DEBUG_HANDLE_t        handle      = {MI_SYS_Proc_DevOnPrintOutVprintk, pData};
    MI_U8 *                      argv[SYS_PROC_ARG_MAX];
    MI_U8                        argc;

    argc = _MI_SYS_Proc_DevParseStringsStart((MI_U8 *)pBuf, argv);
    if (CamOsStrncmp((char *)argv[0], "dump_buffer", CamOsStrlen("dump_buffer")) != 0)
    {
        if (!pstOps)
        {
            DBG_WRN(494, "The eModuleId is %d,The pstModuleProcfsOps is NULL,please check if mi_debug.ko has been insmod or whether enable debug config or not\n",
                    pstProcItem->pstModDev->eModuleId);
        }
        else if (!pstOps->OnExecCmd)
        {
            DBG_WRN(485, "The eModuleId is %d,The pstModuleProcfsOps->OnExecCmd is NULL,please check if mi_debug.ko has been insmod or whether enable debug config or not\n",
                    pstProcItem->pstModDev->eModuleId);
        }
        else
        {
            pstOps->OnExecCmd(handle, pstProcItem->pstModDev->u8DevId, argc, argv, pstProcItem->pstModDev->pUsrData);
        }
    }
    _MI_SYS_Proc_DevParseStringsEnd(argc, argv);
}

static COMMON_PROC_PARAM_S s_stCommonProc = {.pfnReadProc = _MI_SYS_Proc_DevCommonRead, .pfnWriteProc = _MI_SYS_Proc_DevCommonWrite};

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
    struct CamOsListHead_t *pos;
    MI_U32 childrenCnt = 0;
    MI_S32 s32Pid;

    MI_BUG_ON(516, !pstChunkMgr);
    CAM_OS_LIST_FOR_EACH(pos, &pstChunkMgr->children_list)
        childrenCnt++;
    if (!childrenCnt)
    {
        pstAllocator = CAM_OS_CONTAINER_OF(pstChunkMgr, MI_SYS_Mma_Allocator_t, chunk_mgr);
        MI_BUG_ON(526, !pstAllocator);
        SYS_PROC_CHUNK_PRINT(bPrintk, 528, "%15s%15s%15s%15s\n", "mma heap name", "heap_base_cpu_bus_addr", "length", "chunk_mgr_avail");
        SYS_PROC_CHUNK_PRINT(bPrintk, 530, "%20s%20llx%20lx%20lx\n", pstAllocator->heap_name, pstAllocator->heap_base_cpu_bus_addr, pstAllocator->length, pstAllocator->length - pstChunkMgr->length + pstChunkMgr->avail);
    }
    else
    {
        SYS_PROC_CHUNK_PRINT(bPrintk, 536, "PrivateHeap\n");
    }
    SYS_PROC_CHUNK_PRINT(bPrintk, 538, "chunk_mgr info:\n");
    SYS_PROC_CHUNK_PRINT(bPrintk, 539, "%20s%20s%20s\n", "offset", "length", "avail");
    SYS_PROC_CHUNK_PRINT(bPrintk, 540, "%20lx%20lx%20lx\n", pstChunkMgr->offset, pstChunkMgr->length, pstChunkMgr->avail);
    SYS_PROC_CHUNK_PRINT(bPrintk, 543, "\neach chunk info:\n");
    SYS_PROC_CHUNK_PRINT(bPrintk, 544, "%20s%20s%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name", "pid", "Module");
    for (pstChunk = pstChunkMgr->chunks; pstChunk; pstChunk = pstChunk->next)
    {
        char szModName[16] = "mi_sys";

        _MI_SYS_DEBUG_GetChunkUser(pstChunk, szModName, &s32Pid, 558);
        SYS_PROC_CHUNK_PRINT(bPrintk, pstChunk->buf_name[0] ? 587 : 582, "%20lx%20lx%20x%20s%20x%20s\n", pstChunk->offset, pstChunk->length, pstChunk->used, _MI_SYS_DEBUG_GetChunkName(pstChunk), s32Pid, szModName);
    }
}

static void MI_SYS_Chunk_DumpMgr(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Chunk_Mgr_t *pstChunkMgr, void *pPrivate)
{
    MI_SYS_Mma_Allocator_t *pstMmaMainAllocator = pPrivate;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap;
    MI_SYS_Chunk_Info_t *chunk;
    char fatherName[42] = {0};
    char addr[12] = {0};
    MI_BOOL bMmuEnable;
    int pid;

    if (!pstMmaMainAllocator)
    {
        bMmuEnable = CAM_OS_CONTAINER_OF(pstChunkMgr, MI_SYS_Mma_Allocator_t, chunk_mgr)->bEnableMmu;
    }
    else
    {
        bMmuEnable = pstMmaMainAllocator->bEnableMmu;
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pstChunkMgr, MI_SYS_DevChnPrivateMMAHeap_t, privheap_chunk_mgr);
        DBG_INFO(615, "pstDevChnPriMMAHeap->au8MmaName:%s.\n", pstDevChnPriMMAHeap->au8MmaName);
        CamOsSprintf(fatherName, "(%s)sub_", pstDevChnPriMMAHeap->au8MmaName);
    }
    CamOsSprintf(addr, "%s_start", bMmuEnable ? "vpa" : "pa");
    CamOsTsemDown(&pstChunkMgr->semlock);
    handle.OnPrintOut(handle, "\n%schunk_mgr:\n", pstMmaMainAllocator ? fatherName : "main_");
    handle.OnPrintOut(handle, "%20s%20s%20s%20s%20s%20s\n", addr, "length", "avail", "used", "HighPeak", "LowPeak");
    handle.OnPrintOut(handle, "%20llx%20lx%20lx%20lx%20lx%20lx\n", pstChunkMgr->phyBaseAddress, pstChunkMgr->length, pstChunkMgr->avail, pstChunkMgr->length - pstChunkMgr->avail,
                      (unsigned long)CamOsAtomicRead(&pstChunkMgr->atomHighPeakSize), (unsigned long)CamOsAtomicRead(&pstChunkMgr->atomLowPeakSize));
    chunk = pstChunkMgr->chunks;
    handle.OnPrintOut(handle, "\n%20s\n", SYS_PROC_CHUNK_DASHES);
    handle.OnPrintOut(handle, "%20s%20s%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name", "pid", "Module");
    for (; chunk; chunk = chunk->next)
    {
        char prefixName[16] = "mi_sys";

        _MI_SYS_DEBUG_GetChunkUser(chunk, prefixName, &pid, 645);
        handle.OnPrintOut(handle, "%20lx%20lx%20x%20s%20d%20s\n", chunk->offset, chunk->length, chunk->used, _MI_SYS_DEBUG_GetChunkName(chunk), pid, prefixName);
    }
    CamOsTsemUp(&pstChunkMgr->semlock);
}

static void *_MI_SYS_Mma_AllocatorVmapKernOffsetLength(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_U32 offset, MI_U32 length)
{
    unsigned long long startAddr;
    void *kernVmapPtr;

    MI_BUG_ON(689, !pst_mma_allocator);
    startAddr = pst_mma_allocator->heap_base_cpu_bus_addr + offset;
    if (!CamOsStrncmp(mi_sys_GetPlatformName(), "TIRAMISU", CamOsStrlen("TIRAMISU")) && CamOsMemPhysToMiu(startAddr) >= SYS_PROC_LOW_MEM_SIZE)
    {
        startAddr = CamOsMemPhysToMiu(startAddr) + SYS_PROC_HIGH_MEM_BASE;
    }
    MI_BUG_ON(704, (startAddr & (SYS_PROC_CACHE_LINE - 1)) || (length & (SYS_PROC_CACHE_LINE - 1)));
    if (g_pstSysModRefDbgParam->MI_SYS_Vma_VmapKern(startAddr, length, &kernVmapPtr, 0, TRUE))
    {
        DBG_ERR(709, " fail\n");
        return NULL;
    }
    MI_BUG_ON(712, !kernVmapPtr);
    return kernVmapPtr;
}

static int _MI_SYS_Mma_AllocatorVunmapKernOffsetLength(void *kern_vmap_ptr)
{
    return g_pstSysModRefDbgParam->MI_SYS_Vma_VunmapKern(kern_vmap_ptr);
}

static MI_S32 _MI_SYS_Mma_AllocatorProcDumpInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Mma_Allocator_t *pst_mma_allocator)
{
    struct CamOsListHead_t *pos;
    MI_SYS_Chunk_Mgr_t *pstChunkMgr;

    MI_BUG_ON(727, !pst_mma_allocator);
    handle.OnPrintOut(handle, "heap_info:\n");
    handle.OnPrintOut(handle, "%20s%20s%20s%20s\n", "heap_name", "pa_start", "length", "avail");
    handle.OnPrintOut(handle, "%20s%20llx%20lx%20lx\n", pst_mma_allocator->heap_name, pst_mma_allocator->heap_base_cpu_bus_addr, pst_mma_allocator->length,
                      pst_mma_allocator->length - pst_mma_allocator->chunk_mgr.length + pst_mma_allocator->chunk_mgr.avail);
    handle.OnPrintOut(handle, "heap_param:\n");
    handle.OnPrintOut(handle, "%20s%20s\n", "mmuEnable", "freeEntryNum");
    handle.OnPrintOut(handle, "%20d%20x\n", pst_mma_allocator->mmu_start_addr != 0,
                      pst_mma_allocator->bEnableMmu ? pst_mma_allocator->pstMmaMmuInfo->free_list_length : 0);
    CamOsTsemDown(&pst_mma_allocator->semlock);
    MI_SYS_Chunk_DumpMgr(handle, &pst_mma_allocator->chunk_mgr, NULL);
    if (g_pstSysModRefDbgParam->g_bShowPrivMmaChunk)
    {
        CAM_OS_LIST_FOR_EACH(pos, &pst_mma_allocator->chunk_mgr.children_list)
        {
            pstChunkMgr = CAM_OS_CONTAINER_OF(pos, MI_SYS_Chunk_Mgr_t, children_list);
            MI_SYS_CHUNK_ASSERT_MAGIC(753, pstChunkMgr, MI_SYS_Chunk_Mgr_t);
            MI_BUG_ON(754, !pstChunkMgr->length);
            MI_SYS_Chunk_DumpMgr(handle, pstChunkMgr, pst_mma_allocator);
        }
    }
    CamOsTsemUp(&pst_mma_allocator->semlock);
    return MI_SUCCESS;
}

static __always_inline MI_BOOL _MI_SYS_DEBUG_IsMmuUsed(void)
{
    struct CamOsListHead_t *pos, *q;
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;

    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, g_pstSysModRefDbgParam->p_stmmaHeapList)
    {
        pstMmaAllocator = CAM_OS_CONTAINER_OF(pos, MI_SYS_Mma_Allocator_t, list);
        if (pstMmaAllocator)
            return pstMmaAllocator->mmu_start_addr != 0;
    }
    return FALSE;
}

static __always_inline MI_SYS_CmdqBufferInfo_t *_MI_SYS_DEBUG_NewCmdqBuf(void)
{
    MI_SYS_CmdqBufferInfo_t *pstBuf = CamOsMemAlloc(sizeof(*pstBuf));

    CamOsMemset(pstBuf, 0, sizeof(*pstBuf));
    return pstBuf;
}

static __always_inline void _MI_SYS_DEBUG_SetCmdqHole(MI_SYS_CmdqBufferInfo_t *pstBuf)
{
    CamOsStrncpy(pstBuf->prefix_name, "NA", sizeof(pstBuf->prefix_name));
    pstBuf->s32CmdqId = -1;
    pstBuf->s32Pid    = -1;
}

static __always_inline MI_SYS_CmdqBufferInfo_t *_MI_SYS_DEBUG_CollectCmdqBufs(MI_U32 *pu32Avail)
{
    MI_SYS_CmdqBufferInfo_t *pstHead = _MI_SYS_DEBUG_NewCmdqBuf();
    MI_SYS_CmdqBufferInfo_t *pstTail = pstHead;
    MI_SYS_CmdqBufferInfo_t *pstBuf;
    MI_SYS_DevChn_t *pstDevChn = NULL;
    char prefixName[16]        = "mi_sys";
    MI_U32 u32CmdqIdMark       = 0;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqIf;
    CmdqInterfacePriv_t *pstCmdqPriv;
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_DevPass_t *pstDevPass;
    struct CamOsListHead_t *pos;
    MI_U8 i;

    CamOsRwsemDownRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_pstSysModRefDbgParam->g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        for (i = 0; i < pstModDev->u8DevPassNum; i++)
        {
            pstDevPass = &pstModDev->pstDevPasses[i];
            if (!pstDevPass->pstLastCmdQ)
            {
                DBG_INFO(823, "no cmdq id ...\n");
                continue;
            }
            pstBuf = _MI_SYS_DEBUG_NewCmdqBuf();
            MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, prefixName);
            CamOsStrncpy(pstBuf->prefix_name, prefixName, sizeof(pstBuf->prefix_name));
            if (pstDevPass->pstLastNeedToBarrierChnPass)
                pstDevChn = pstDevPass->pstLastNeedToBarrierChnPass->pstDevChn;
            if (pstDevChn)
                pstBuf->s32Pid = pstDevChn->s32Pid;
            pstCmdqIf         = pstDevPass->pstLastCmdQ->pstInterfaceData;
            pstCmdqPriv       = pstCmdqIf->pCtx;
            pstBuf->bUsed     = pstCmdqPriv->bUsed;
            pstBuf->phy_addr  = pstCmdqPriv->tCmdqBuf.BufPhy;
            pstBuf->length    = pstCmdqPriv->tCmdqBuf.nBufSize;
            pstBuf->s32CmdqId = pstDevPass->pstLastCmdQ->s32CmdqId;
            pstBuf->u8DevId   = pstModDev->u8DevId;
            pstTail->pNext    = pstBuf;
            pstBuf->pPrev     = pstTail;
            pstTail           = pstBuf;
            if (!(u32CmdqIdMark & (1 << pstDevPass->pstLastCmdQ->s32CmdqId)))
                *pu32Avail -= pstCmdqPriv->tCmdqBuf.nBufSize;
            u32CmdqIdMark |= 1 << pstDevPass->pstLastCmdQ->s32CmdqId;
        }
    }
    CamOsRwsemUpRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    return pstHead;
}

static __always_inline void _MI_SYS_DEBUG_SortCmdqBufs(MI_SYS_CmdqBufferInfo_t *pstHead)
{
    MI_SYS_CmdqBufferInfo_t *pstBuf = pstHead->pNext;
    MI_SYS_CmdqBufferInfo_t *pstNext;
    MI_BOOL bExchange = FALSE;

    while (pstBuf)
    {
        if (!pstBuf->pNext)
        {
            pstBuf = pstHead->pNext;
            if (!bExchange)
                break;
            bExchange = FALSE;
        }
        pstNext = pstBuf->pNext;
        if (pstNext->phy_addr >= pstBuf->phy_addr)
        {
            pstBuf = pstNext;
            continue;
        }
        pstBuf->pPrev->pNext = pstNext;
        pstBuf->pNext        = pstNext->pNext;
        if (pstBuf->pNext)
            pstBuf->pNext->pPrev = pstBuf;
        pstNext->pPrev = pstBuf->pPrev;
        pstNext->pNext = pstBuf;
        pstBuf->pPrev  = pstNext;
        bExchange      = TRUE;
    }
}

static __always_inline void _MI_SYS_DEBUG_FillCmdqHoles(MI_SYS_CmdqBufferInfo_t *pstHead, MI_PHY phyStart, MI_U32 u32TotalSize)
{
    MI_SYS_CmdqBufferInfo_t *pstBuf = pstHead->pNext;
    MI_SYS_CmdqBufferInfo_t *pstNext, *pstHole;

    while (pstBuf && pstBuf->pNext)
    {
        pstNext = pstBuf->pNext;
        if (pstBuf->phy_addr + pstBuf->length < pstNext->phy_addr || phyStart < pstHead->pNext->phy_addr)
        {
            pstHole        = _MI_SYS_DEBUG_NewCmdqBuf();
            pstHole->bUsed = FALSE;
            if (phyStart < pstHead->pNext->phy_addr)
            {
                pstHole->phy_addr     = phyStart;
                pstHole->length       = pstHead->pNext->phy_addr - phyStart;
                pstHole->pPrev        = pstHead;
                pstHole->pNext        = pstHead->pNext;
                pstHead->pNext->pPrev = pstHole;
                pstHead->pNext        = pstHole;
            }
            else
            {
                pstHole->length      = pstBuf->pNext->phy_addr - pstBuf->phy_addr - pstBuf->length;
                pstHole->phy_addr    = pstBuf->phy_addr + pstBuf->length;
                pstHole->pPrev       = pstBuf;
                pstHole->pNext       = pstBuf->pNext;
                pstBuf->pNext->pPrev = pstHole;
                pstBuf->pNext        = pstHole;
                pstBuf               = pstHole->pNext;
            }
            _MI_SYS_DEBUG_SetCmdqHole(pstHole);
            pstNext = pstBuf;
        }
        pstBuf = pstNext;
        if (!pstBuf->pNext)
        {
            pstHole        = _MI_SYS_DEBUG_NewCmdqBuf();
            pstHole->bUsed = FALSE;
            _MI_SYS_DEBUG_SetCmdqHole(pstHole);
            pstHole->length   = phyStart + u32TotalSize - pstBuf->length - pstBuf->phy_addr;
            pstHole->phy_addr = pstBuf->phy_addr + pstBuf->length;
            pstBuf->pNext     = pstHole;
            pstHole->pPrev    = pstBuf;
            pstBuf            = pstHole;
        }
    }
}

static MI_S32 MI_SYS_Cmd_CmdqMemDumpInfo(MI_SYS_DEBUG_HANDLE_t handle)
{
    MI_SYS_CmdqBufferInfo_t *pstCmdqBufInfoHead, *pstCmdqBufInfo;
    struct CamOsListHead_t miSysCmdqBufList;
    MI_PHY cmdqBufPhyAddrStart = 0;
    MI_U32 cmdqFreeBufSzie     = 0;
    char addr[12]              = {0};
    MI_U32 cmdqTotalBufSzie;
    MI_BOOL bEnableMmu;

    CamOsTsemDown(&g_pstSysModRefDbgParam->g_mmaListSemlock);
    bEnableMmu = _MI_SYS_DEBUG_IsMmuUsed();
    CamOsTsemUp(&g_pstSysModRefDbgParam->g_mmaListSemlock);
    CamOsSprintf(addr, "%s_start", bEnableMmu ? "vpa" : "pa");
    handle.OnPrintOut(handle, "\n(CMDMEM)sub_chunk_mgr:\n");
    handle.OnPrintOut(handle, "%20s%20s%20s\n", addr, "length", "avail");
    CAM_OS_INIT_LIST_HEAD(&miSysCmdqBufList);
    g_pstSysModRefDbgParam->MI_SYS_Debug_Cmdq_GetBufMap(&cmdqFreeBufSzie, &cmdqBufPhyAddrStart);
    cmdqTotalBufSzie = cmdqFreeBufSzie;

    pstCmdqBufInfoHead = _MI_SYS_DEBUG_CollectCmdqBufs(&cmdqFreeBufSzie);
    _MI_SYS_DEBUG_SortCmdqBufs(pstCmdqBufInfoHead);
    _MI_SYS_DEBUG_FillCmdqHoles(pstCmdqBufInfoHead, cmdqBufPhyAddrStart, cmdqTotalBufSzie);

    handle.OnPrintOut(handle, "%20llx%20x%20x\n", cmdqBufPhyAddrStart, cmdqTotalBufSzie, cmdqFreeBufSzie);
    pstCmdqBufInfo = pstCmdqBufInfoHead->pNext;
    if (pstCmdqBufInfo)
    {
        handle.OnPrintOut(handle, "\n%20s\n", SYS_PROC_CHUNK_DASHES);
        handle.OnPrintOut(handle, "%20s%20s%20s%20s%20s%20s\n", "offset", "length", "used_flag", "cmdq_id", "pid", "ModDev");
    }
    for (; pstCmdqBufInfo; pstCmdqBufInfo = pstCmdqBufInfo->pNext)
    {
        if (CamOsStrncmp("NA", pstCmdqBufInfo->prefix_name, CamOsStrlen(pstCmdqBufInfo->prefix_name)) == 0)
            handle.OnPrintOut(handle, "%20llx%20lx%20d%20d%20d%20s\n", pstCmdqBufInfo->phy_addr - pstCmdqBufInfoHead->pNext->phy_addr,
                              (unsigned long)pstCmdqBufInfo->length, pstCmdqBufInfo->bUsed, pstCmdqBufInfo->s32CmdqId, pstCmdqBufInfo->s32Pid,
                              pstCmdqBufInfo->prefix_name);
        else
            handle.OnPrintOut(handle, "%20llx%20x%20d%20d%20d%20s%d\n", pstCmdqBufInfo->phy_addr - pstCmdqBufInfoHead->pNext->phy_addr,
                              pstCmdqBufInfo->length, pstCmdqBufInfo->bUsed, pstCmdqBufInfo->s32CmdqId, pstCmdqBufInfo->s32Pid, pstCmdqBufInfo->prefix_name,
                              pstCmdqBufInfo->u8DevId);
    }
    while (pstCmdqBufInfoHead)
    {
        pstCmdqBufInfo = pstCmdqBufInfoHead->pNext;
        CamOsMemRelease(pstCmdqBufInfoHead);
        pstCmdqBufInfoHead = pstCmdqBufInfo;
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
        MI_BUG_ON(1065, !pstAllocator);
        _MI_SYS_Mma_AllocatorProcDumpInfo(handle, CAM_OS_CONTAINER_OF(pstNode, MI_SYS_Mma_Allocator_t, list));
    }
    MI_SYS_Cmd_CmdqMemDumpInfo(handle);
    return MI_SUCCESS;
}

static MI_S32 MI_SYS_Mma_AllocatorProcExecCmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private)
{
    MI_SYS_Mma_Allocator_t *pstMmaAllocator = private;
    MI_U32 targetOffset = cmd_info->offset;
    MI_U32 targetLength = cmd_info->length;
    MI_S32 ret = MI_ERR_SYS_FAILED;
    MI_SYS_Chunk_Info_t *chunk;
    MI_U32 u32ChunkEnd, u32Size;
    MI_U8 *pVirAddr;
    CamFsFd fd;

    if (targetOffset >= pstMmaAllocator->length || targetOffset + targetLength > pstMmaAllocator->length)
    {
        DBG_ERR(1090, "invalid offset or length,offset=%u,length=%u   max_offset=%u\n", cmd_info->offset, cmd_info->length, (MI_U32)pstMmaAllocator->length);
        return MI_ERR_SYS_FAILED;
    }
    if (((pstMmaAllocator->heap_base_cpu_bus_addr + targetOffset) & (SYS_PROC_CACHE_LINE - 1)) || (targetLength & (SYS_PROC_CACHE_LINE - 1)))
    {
        DBG_ERR(1098, "fail,error!Not allowed vmap kern,both start addr 0x%llx and length  %x should  be  0x%xBytes aligned!!!\n",
                pstMmaAllocator->heap_base_cpu_bus_addr + cmd_info->offset, cmd_info->length, 0x1000);
        return MI_ERR_SYS_FAILED;
    }
    if (cmd_info->dir_name[cmd_info->dir_size - 1] == '/')
        CamOsSprintf((char *)&cmd_info->dir_name[cmd_info->dir_size], "mma__%s__%u__%u.bin", pstMmaAllocator->heap_name, targetOffset, targetLength);
    else
        CamOsSprintf((char *)&cmd_info->dir_name[cmd_info->dir_size], "/mma__%s__%u__%u.bin", pstMmaAllocator->heap_name, targetOffset, targetLength);
    CamOsPrintf("%s %d  dir_and_file_name  is %s\n", __FUNCTION__, 1116, cmd_info->dir_name);
    if (CamFsOpen(&fd, (char *)cmd_info->dir_name, SYS_PROC_DUMP_FLAGS, 0777) != CAM_FS_OK)
    {
        DBG_ERR(1121, "open %s fail \n", cmd_info->dir_name);
        return MI_ERR_SYS_FAILED;
    }
    CamOsTsemDown(&pstMmaAllocator->semlock);
    CamOsTsemDown(&pstMmaAllocator->chunk_mgr.semlock);
    pVirAddr = _MI_SYS_Mma_AllocatorVmapKernOffsetLength(pstMmaAllocator, cmd_info->offset, cmd_info->length);
    if (!pVirAddr)
    {
        DBG_ERR(1131, "mi_sys_mma_allocator_vmap_kern_offset_length fail\n");
        CamOsTsemUp(&pstMmaAllocator->chunk_mgr.semlock);
        CamOsTsemUp(&pstMmaAllocator->semlock);
        CamFsClose(fd);
        return MI_ERR_SYS_FAILED;
    }
    for (chunk = pstMmaAllocator->chunk_mgr.chunks; chunk; chunk = chunk->next)
    {
        u32ChunkEnd = chunk->offset + chunk->length;
        if (targetOffset < chunk->offset || targetOffset > u32ChunkEnd)
            continue;
        if (targetOffset + targetLength <= u32ChunkEnd)
        {
            if (CamFsWrite(fd, pVirAddr + (targetOffset - cmd_info->offset), targetLength) == targetLength)
                ret = MI_SUCCESS;
            break;
        }
        u32Size = u32ChunkEnd - targetOffset;
        if (CamFsWrite(fd, pVirAddr + (targetOffset - cmd_info->offset), u32Size) != u32Size)
            break;
        targetOffset += u32Size;
        targetLength -= u32Size;
    }
    _MI_SYS_Mma_AllocatorVunmapKernOffsetLength(pVirAddr);
    CamOsTsemUp(&pstMmaAllocator->chunk_mgr.semlock);
    CamOsTsemUp(&pstMmaAllocator->semlock);
    CamFsClose(fd);
    if (!chunk)
        DBG_ERR(1183, "error,fail,should not return from here\n");
    return ret;
}

int MI_SYS_Mma_HeapInfoShow(void)
{
    struct CamOsListHead_t *pstNode;
    MI_SYS_Mma_Allocator_t *pstAllocator;

    CamOsTsemDown(&g_pstSysModRefDbgParam->g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pstNode, g_pstSysModRefDbgParam->p_stmmaHeapList)
    {
        pstAllocator = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_Mma_Allocator_t, list);
        MI_BUG_ON(1202, !pstAllocator);
        CamOsPrintf("heap_name:%s\naddr:0x%llx \nlength:0x%lx \navail:0x%lx \n", pstAllocator->heap_name, pstAllocator->heap_base_cpu_bus_addr, pstAllocator->length, pstAllocator->length - pstAllocator->chunk_mgr.length + pstAllocator->chunk_mgr.avail);
    }
    CamOsTsemUp(&g_pstSysModRefDbgParam->g_mmaListSemlock);
    return 0;
}

static MI_S32 MI_SYS_Adaptor_AllocatorProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    MI_SYS_Adaptor_Allocator_t *pstAllocator = private;
    MI_S32 s32Ret;

    MI_BUG_ON(1221, !pstAllocator);
    MI_BUG_ON(1222, !pstAllocator->stCustOps.procfs_dump_attr);
    MI_BUG_ON(1223, !pstAllocator->pCustPrivateData);
    CamOsTsemDown(&pstAllocator->semlock);
    s32Ret = pstAllocator->stCustOps.procfs_dump_attr(handle, pstAllocator->pCustPrivateData);
    CamOsTsemUp(&pstAllocator->semlock);
    return s32Ret;
}

static MI_S32 MI_SYS_Adaptor_AllocatorProcExecCmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private)
{
    MI_SYS_Adaptor_Allocator_t *pstAllocator = private;
    MI_S32 s32Ret;

    MI_BUG_ON(1240, !pstAllocator);
    MI_BUG_ON(1241, !pstAllocator->stCustOps.procfs_exec_cmd);
    MI_BUG_ON(1242, !pstAllocator->pCustPrivateData);
    MI_BUG_ON(1243, !cmd_info);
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
        MI_BUG_ON(1269, !pstNode);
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
        handle.OnPrintOut(handle, "0x%lx        0x%lx         0x%llx      %px             ", pstBuf->offset_in_pool, pstBuf->length, pstBuf->cpu_bus_addr, pstBuf->va_in_kern);
        handle.OnPrintOut(handle, CAM_OS_LIST_EMPTY(&pstBuf->list_in_free_list) ? "1\n" : "0\n");
    }
    CamOsTsemUp(&pstAllocator->semlock);
    handle.OnPrintOut(handle, "===================  end meta_info  ================================\n");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Meta_AllocatorProcExecCmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private)
{
    MI_SYS_Meta_Allocator_t *pstMetaAllocator = private;
    MI_U32 u32PoolSize = SYS_PROC_META_SIZE * SYS_PROC_META_COUNT;
    MI_U32 targetOffset = cmd_info->offset;
    MI_U32 targetLength = cmd_info->length;
    MI_SYS_Meta_BufAllocation_t *pstMetaAllocation;
    unsigned long currOffset = 0;
    MI_U32 u32End, u32Size;
    struct CamOsListHead_t *pos;
    MI_U8 *pu8Data;
    CamFsFd fd;
    MI_S32 ret;

    if (targetOffset >= u32PoolSize || targetOffset + targetLength > u32PoolSize)
    {
        DBG_ERR(1324, "invalid offset or length,offset=%u,length=%u   max_offset=%u\n", cmd_info->offset, cmd_info->length, u32PoolSize);
        return E_MI_ERR_FAILED;
    }
    if (cmd_info->dir_name[cmd_info->dir_size - 1] == '/')
        CamOsSprintf((char *)&cmd_info->dir_name[cmd_info->dir_size], "meta__%u__%u.bin", targetOffset, targetLength);
    else
        CamOsSprintf((char *)&cmd_info->dir_name[cmd_info->dir_size], "/meta__%u__%u.bin", targetOffset, targetLength);
    if (CamFsOpen(&fd, (char *)cmd_info->dir_name, SYS_PROC_DUMP_FLAGS, 0777) != CAM_FS_OK)
        return E_MI_ERR_FAILED;
    CamOsTsemDown(&pstMetaAllocator->semlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstMetaAllocator->list_of_all_allocations)
    {
        pstMetaAllocation = CAM_OS_CONTAINER_OF(pos, MI_SYS_Meta_BufAllocation_t, list_in_all_list);
        MI_BUG_ON(1351, pstMetaAllocation->offset_in_pool != currOffset);
        u32End = pstMetaAllocation->offset_in_pool + pstMetaAllocation->length;
        if (targetOffset >= pstMetaAllocation->offset_in_pool && targetOffset <= u32End)
        {
            pu8Data = (MI_U8 *)pstMetaAllocation->va_in_kern + (targetOffset - pstMetaAllocation->offset_in_pool);
            if (targetOffset + targetLength <= u32End)
            {
                ret = CamFsWrite(fd, pu8Data, targetLength);
                CamOsTsemUp(&pstMetaAllocator->semlock);
                if (ret != targetLength)
                    DBG_ERR(1365, "fail   ret=0x%x, length=0x%x\n", ret, targetLength);
                CamFsClose(fd);
                return ret == targetLength ? MI_SUCCESS : E_MI_ERR_FAILED;
            }
            u32Size = u32End - targetOffset;
            ret = CamFsWrite(fd, pu8Data, u32Size);
            if (ret != u32Size)
            {
                DBG_ERR(1380, "fail   ret=0x%x, this length=0x%x\n", ret, u32Size);
                CamOsTsemUp(&pstMetaAllocator->semlock);
                CamFsClose(fd);
                return E_MI_ERR_FAILED;
            }
            targetOffset += u32Size;
            targetLength -= u32Size;
        }
        currOffset += pstMetaAllocation->length;
    }
    CamOsTsemUp(&pstMetaAllocator->semlock);
    CamFsClose(fd);
    DBG_ERR(1397, "error,fail,should not return from here\n");
    return E_MI_ERR_FAILED;
}

static mi_sys_AllocatorProcfsOps_t g_AllocatorProcOps[3] = {
    {
        .OnDumpAllocatorAttr = MI_SYS_Mma_AllocatorProcDumpAttr,
        .OnAllocatorExecCmd = MI_SYS_Mma_AllocatorProcExecCmd,
    },
    {
        .OnDumpAllocatorAttr = MI_SYS_Adaptor_AllocatorProcDumpAttr,
        .OnAllocatorExecCmd = MI_SYS_Adaptor_AllocatorProcExecCmd,
    },
    {
        .OnDumpAllocatorAttr = MI_SYS_Meta_AllocatorProcDumpAttr,
        .OnAllocatorExecCmd = MI_SYS_Meta_AllocatorProcExecCmd,
    },
};

static void _MI_SYS_Proc_AllocatorReadProc(CamProcSeqFile_t *q, void *pData)
{
    ALLOCATOR_PROC_ITEM_S *pstItem = pData;
    MI_SYS_DEBUG_HANDLE_t handle = {MI_SYS_Proc_DevOnPrintOutSeqWrite, q};

    if (pstItem->eAllocatorProcType >= E_ALLOCATOR_PROC_MAX)
    {
        MI_SYS_Proc_BugOn(1504);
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

static __always_inline MI_U8 *_MI_SYS_DEBUG_SkipSpaces(MI_U8 *pu8Text)
{
    while (*pu8Text == ' ')
        pu8Text++;
    return pu8Text;
}

static __always_inline MI_U8 *_MI_SYS_DEBUG_SkipWord(MI_U8 *pu8Text)
{
    while (*pu8Text != ' ' && *pu8Text != '\0')
        pu8Text++;
    return pu8Text;
}

static __always_inline MI_BOOL _MI_SYS_DEBUG_ParseAllocatorCmd(MI_U8 *tmpPcBuf, allocator_echo_cmd_info_t *cmdInfo)
{
    MI_U8 *tmpBuf2;

    DBG_INFO(1561, "curr tmp_pcBuf  is %s\n", tmpPcBuf);
    cmdInfo->dir_size = 0;
    while (*tmpPcBuf != ' ' && *tmpPcBuf != '\0')
    {
        cmdInfo->dir_size++;
        tmpPcBuf++;
    }
    if (cmdInfo->dir_size == 0)
    {
        DBG_ERR(1571, "dir is invalid! you can \"echo help >\" for help \n");
        return FALSE;
    }
    CamOsMemcpy(cmdInfo->dir_name, tmpPcBuf - cmdInfo->dir_size, cmdInfo->dir_size);
    DBG_INFO(1576, "dir_name  is %s\n", cmdInfo->dir_name);

    tmpPcBuf = _MI_SYS_DEBUG_SkipSpaces(tmpPcBuf);
    DBG_INFO(1579, "curr tmp_pcBuf  is %s\n", tmpPcBuf);
    tmpBuf2 = _MI_SYS_DEBUG_SkipWord(tmpPcBuf);
    if (tmpBuf2 == tmpPcBuf)
    {
        DBG_ERR(1589, "offset is invalid  you can \"echo help >\" for help \n");
        return FALSE;
    }
    if (str2val((char *)tmpPcBuf, tmpBuf2 - tmpPcBuf, &cmdInfo->offset))
    {
        DBG_ERR(1596, "get offset fail  you can \"echo help >\" for help \n");
        return FALSE;
    }
    DBG_INFO(1600, "offset is %u\n", cmdInfo->offset);

    tmpPcBuf = _MI_SYS_DEBUG_SkipSpaces(_MI_SYS_DEBUG_SkipWord(tmpBuf2));
    DBG_INFO(1603, "curr tmp_pcBuf  is %s\n", tmpPcBuf);
    tmpBuf2 = _MI_SYS_DEBUG_SkipWord(tmpPcBuf);
    if (tmpBuf2 == tmpPcBuf)
    {
        DBG_ERR(1613, "length is invalid   you can \"echo help >\" for help \n");
        return FALSE;
    }
    if (str2val((char *)tmpPcBuf, tmpBuf2 - tmpPcBuf, &cmdInfo->length))
    {
        DBG_ERR(1620, "get length fail   you can \"echo help >\" for help \n");
        return FALSE;
    }
    DBG_INFO(1624, "length is %u\n", cmdInfo->length);
    return TRUE;
}

static void _MI_SYS_Proc_DevAllocatorWrite(char *pBuf, int nLen, void *pData)
{
    ALLOCATOR_PROC_ITEM_S *item  = pData;
    ALLOCATOR_PROC_TYPE eType    = item->eAllocatorProcType;
    MI_SYS_DEBUG_HANDLE_t handle = {MI_SYS_Proc_DevOnPrintOutVprintk, item};
    MI_U8 *tmpPcBuf              = _MI_SYS_DEBUG_SkipSpaces((MI_U8 *)pBuf);
    allocator_echo_cmd_info_t *cmdInfo;

    if (eType >= E_ALLOCATOR_PROC_MAX)
    {
        MI_SYS_Proc_BugOn(1541);
        return;
    }
    cmdInfo = CamOsMemAlloc(sizeof(*cmdInfo));
    if (!cmdInfo)
    {
        DBG_ERR(1548, "%s:%d  CamOsMemAlloc fail\n", __FUNCTION__, 1548);
        return;
    }
    DBG_INFO(1551, "tmp_pcBuf  is %s\n", pBuf);
    if (CamOsStrncmp((char *)tmpPcBuf, "help", CamOsStrlen("help")) == 0)
        _MI_SYS_Proc_DevAllocatorWriteHelp(handle);
    else if (_MI_SYS_DEBUG_ParseAllocatorCmd(tmpPcBuf, cmdInfo))
        g_AllocatorProcOps[eType].OnAllocatorExecCmd(handle, cmdInfo, item->allocator_private_data);
    CamOsMemRelease(cmdInfo);
}

static COMMON_PROC_PARAM_S s_stAllocatorProc = {.pfnReadProc = _MI_SYS_Proc_AllocatorReadProc, .pfnWriteProc = _MI_SYS_Proc_DevAllocatorWrite};

static void _MI_SYS_Mprotect_MiuProtectWrite(char *pBuf, int nLen, void *pData)
{
    MI_BOOL bMiuProtect = FALSE;
    MI_BOOL bKprotect = FALSE;
    char szLine[SYS_PROC_MIU_LINE_LEN];
    char *argv[SYS_PROC_MIU_ARG_NUM];
    char *szText = szLine;
    char *szEnd = NULL;
    MI_U8 u8Miu, u8Block;
    MI_U64 u64Start, u64End;
    MI_U8 argc = 0;
    MI_S32 s32Ret;

    g_pstSysModRefDbgParam->MI_SYS_Debug_MProtect_GetMiuInfo(&bMiuProtect, &bKprotect, NULL);
    if (!bMiuProtect)
        return;
    if (!CamOsMemcpy(szLine, pBuf, min_t(MI_U32, nLen, sizeof(szLine) - 1)))
    {
        DBG_ERR(1661, "%s :%d \n", __FUNCTION__, 1630);
        return;
    }
    if (nLen <= 1)
    {
        CamOsPrintf("\n====================================================================================\n");
        CamOsPrintf("Usage:  ------------------------------------------------------------------------------\n");
        CamOsPrintf("set_miu_block_status miu_number miu_block_id ProtectId Start_address End_address 1/0-\n");
        _MI_SYS_DEBUG_MiuProtectHelp();
        return;
    }
    do
        argv[argc] = CamOsStrsep(&szText, " ");
    while (++argc < SYS_PROC_MIU_ARG_NUM && argv[argc - 1]);
    if (CamOsStrncmp(argv[0], "set_miu_block3_status", sizeof("set_miu_block3_status")))
    {
        CamOsPrintf("\n================================================================================\n");
        CamOsPrintf("Usage:  --------------------------------------------------------------------------\n");
        CamOsPrintf("set_miu_block_status miu_number Block_id ProtectId Start_address End_address 1/0-\n");
        _MI_SYS_DEBUG_MiuProtectHelp();
        return;
    }
    if (!argv[SYS_PROC_MIU_ARG_NUM - 1])
    {
        CamOsPrintf("Too few arguments!!!\n");
        return;
    }
    u8Miu = CamOsStrtoul(argv[1], &szEnd, 0);
    u8Block = CamOsStrtoul(argv[2], &szEnd, 0);
    u64Start = CamOsStrtoull(argv[4], &szEnd, 0);
    u64End = CamOsStrtoull(argv[5], &szEnd, 0);
    s32Ret = g_mi_sys_internal_apis.mi_sys_SetMiuProtect(u8Miu, u8Block, argv[3], u64Start, u64End, CamOsStrtoul(argv[6], &szEnd, 0));
    if (s32Ret)
        CamOsPrintf("\nSet miu Fail!!! ret =:%d\n", s32Ret);
    else
        CamOsPrintf("\nSet miu Success!!!\n");
}

static void _MI_SYS_Mprotect_KprotectStatus(CamProcSeqFile_t *m, void *pData)
{
    MI_BOOL                   bMiuProtectEnabled = FALSE;
    MI_BOOL                   bKprotectEnabled   = FALSE;
    MI_SYS_Mprotect_Ranges_t *pstKranges;
    MI_SYS_Mprotect_Ranges_t *pranges;
    MI_SYS_Mprotect_Range_t * range;
    unsigned long             offset      = 0;
    int                       miu_index   = 0;
    int                       lx_used_miu = -1;
    MI_U16 *                  pu16ProtectList;
    char *                    clientName;

    g_pstSysModRefDbgParam->MI_SYS_Debug_MProtect_GetMiuInfo(&bMiuProtectEnabled, &bKprotectEnabled, &pstKranges);
    if (!bMiuProtectEnabled)
    {
        return;
    }
    CamProcSeqPrintf(m, "===================  start miu_protect_info  ================================\n");
    if (!bKprotectEnabled)
    {
        CamProcSeqPrintf(m, "Miu protect Mma Heap disabled\n");
    }
    if (lx_mem_size != (phys_addr_t)-1)
    {
        g_pstSysModRefDbgParam->MI_SYS_Debug_CpuBusAddrToMiuOffset(lx_mem_addr, (unsigned int *)&miu_index, &offset);
        lx_used_miu = miu_index;
        CamProcSeqPrintf(m, "LX :\n");
        CamProcSeqPrintf(m, "cpu_start_addr:0x%llx    size:0x%llx\n", lx_mem_addr, lx_mem_size);
    }
    CamProcSeqPrintf(m, "\n\nmiu_index   miuBlockIndex   start_cpu_bus_pa   length\n");
    miu_index = lx_used_miu;
    pranges   = &pstKranges[miu_index];
    CamOsMutexLock(&pranges->lock);
    CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
    {
        CamProcSeqPrintf(m, "\n\n%15s%15s%25s%25s%20s\n", "miu_index", "miuBlockIndex", "start_cpu_bus_pa", "end_cpu_bus_pa", "length");
        CamProcSeqPrintf(m, "Hex: %10x%15x%25llx%25llx%20llx\n", miu_index, range->miuBlockIndex, range->start_cpu_bus_pa,
                         range->start_cpu_bus_pa + range->length, range->length);
        CamProcSeqPrintf(m, "\n");
        if (range->miuBlockIndex < 32)
        {
            CamProcSeqPrintf(m, "    KernelProtect IP white list:\n");
        }
        else
        {
            CamProcSeqPrintf(m, "    MmuProtect IP white list:\n");
        }
        pu16ProtectList = sstar_miu_protect_list(range->miuBlockIndex, NULL);
        CamProcSeqPrintf(m, "%15s%40s\n", "clientId", "name");
        if (!pu16ProtectList)
        {
            continue;
        }
        for (; *pu16ProtectList; pu16ProtectList++)
        {
            CamProcSeqPrintf(m, "%13s%02x", "0x", *pu16ProtectList);
            clientName = sstar_miu_client_id_to_name(*pu16ProtectList, TRUE);
            if (!clientName)
            {
                clientName = "error";
            }
            CamProcSeqPrintf(m, "%40s", clientName);
            CamProcSeqPrintf(m, "\n");
        }
    }
    CamOsMutexUnlock(&pranges->lock);
}

static MI_S32 _MI_SYS_Mma_FreeHeap(MI_U8 **pszArg, MI_U32 *u32FreeMmaPageNum)
{
    struct CamOsListHead_t *pstNode;

    if (!u32FreeMmaPageNum)
    {
        return MI_ERR_SYS_NULL_PTR;
    }
    if (*g_pstSysModRefDbgParam->g_pSysInitCnt > 1 && !CAM_OS_LIST_EMPTY(&g_pstSysModRefDbgParam->g_miSysGlobalDevList))
    {
        CAM_OS_LIST_FOR_EACH(pstNode, &g_pstSysModRefDbgParam->g_miSysGlobalDevList)
        {
            CamOsPrintf("pstModDev:%d not exit! Cannot free mma memory.\n", CAM_OS_CONTAINER_OF(pstNode, MI_SYS_ModDev_t, listModDev)->eModuleId);
        }
        return MI_ERR_SYS_NOITEM;
    }
    *u32FreeMmaPageNum = 0;
    return 0;
}

static MI_S32 _MI_SYS_Mma_FreeLogoMem(MI_U8 **pszArg, MI_U32 *u32FreeMemPageNum)
{
    return g_mi_sys_internal_apis.mi_sys_FreeMMAPReservedArea(pszArg[0]);
}

MI_SYS_FreeLxMem_Cmd_t g_pstFreeLxMemCmdTbl[2] = {
    {.cmd = "mmaheap2free", .freeMemFunc = _MI_SYS_Mma_FreeHeap},
    {.cmd = "logo2free", .arg_num = 1, .freeMemFunc = _MI_SYS_Mma_FreeLogoMem},
};

static __always_inline MI_BOOL _MI_SYS_DEBUG_FreeLxMem(char *szCmd, char **pszText)
{
    MI_SYS_FreeLxMem_Cmd_t *pstCmd;
    MI_U32 u32FreedPages = 0;
    MI_BOOL bMissing = FALSE;
    MI_U8 *pu8Arg;
    MI_U32 i;
    MI_U8 u8Arg;

    for (i = 0; i < ARRAY_SIZE(g_pstFreeLxMemCmdTbl); i++)
    {
        pstCmd = &g_pstFreeLxMemCmdTbl[i];
        DBG_INFO(1947, "pszMemName size:%d, cmd[%d] size:%d\n", CamOsStrlen(szCmd), i, CamOsStrlen(pstCmd->cmd));
        if (CamOsStrncmp(szCmd, pstCmd->cmd, CamOsStrlen(pstCmd->cmd)))
            continue;
        for (u8Arg = 0; u8Arg < pstCmd->arg_num; u8Arg++)
        {
            pu8Arg = (MI_U8 *)CamOsStrsep(pszText, " ");
            if (!pu8Arg)
            {
                bMissing = TRUE;
                break;
            }
            pstCmd->arg[u8Arg] = pu8Arg;
            CamOsPrintf("arg[%d]:%s.\n", u8Arg, pu8Arg);
        }
        pstCmd->freeMemFunc(pstCmd->arg, &u32FreedPages);
        CamOsPrintf("free mem page num:0x%x.\n", u32FreedPages);
        return !bMissing;
    }
    return FALSE;
}

void _MI_SYS_IMPL_FreeLxMem_write(char *pBuf, int nLen, void *pData)
{
    char *szText = pData;
    char *szCmd;

    if (nLen > SYS_PROC_LINE_LEN)
        nLen = SYS_PROC_LINE_LEN;
    CamOsMemcpy(szText, pBuf, nLen - 1);
    szText[nLen - 1] = '\0';
    _MI_SYS_DEBUG_SqueezeSpaces(szText);
    DBG_INFO(1939, "received cmd:%s, cmdTblNum:%d.\n", szText, ARRAY_SIZE(g_pstFreeLxMemCmdTbl));
    szCmd = CamOsStrsep(&szText, " ");
    CamOsPrintf("cmd:%s.\n", szCmd);
    if (!szCmd || !_MI_SYS_DEBUG_FreeLxMem(szCmd, &szText))
        CamOsPrintf("Please echo vaild cmd: [mmaheap2free], [logo2free memName].\n");
}

void _MI_SYS_IMPL_file_show(CamProcSeqFile_t *m, void *pData)
{
    CamProcSeqPrintf(m, "%s\n", pData);
}

void MI_SYS_Proc_Debug_Init(void)
{
    MI_SYS_ModRefDbgParam_t *pstModRefDbgParam;
    void *pVal;

    pstModRefDbgParam = g_mi_sys_internal_apis.mi_sys_Debug_GetRefDbgParam();
    pstModRefDbgParam->pstCommonProc = &s_stCommonProc;
    pstModRefDbgParam->pstAllocatorProc = &s_stAllocatorProc;
    g_pstSysModRefDbgParam = pstModRefDbgParam;
    pstModRefDbgParam->MI_SYS_Dump_ChunkMgrPrintk = MI_SYS_Chunk_DumpMgrPrintk;
    pstModRefDbgParam->MI_SYS_Stop_Dump_Queuebuf = MI_SYS_Stop_Dump_Queuebuf;
    pstModRefDbgParam->MI_SYS_Dump_Frc_Outputport = MI_SYS_Dump_Frc_Outputport;
    pstModRefDbgParam->MI_SYS_Dump_Frc_Inputport = MI_SYS_Dump_Frc_Inputport;
    g_mi_sys_internal_apis.mi_sys_Debug_OnExecCmd = MI_SYS_Proc_Debug_OnExecCmd;
    pVal = CamProcCreate("miu_protect", pstModRefDbgParam->g_pMma_proc, _MI_SYS_Mprotect_KprotectStatus, _MI_SYS_Mprotect_MiuProtectWrite, NULL);
    if (!pVal)
    {
        DBG_ERR(2008, "failed to create procfs file miu_protect.\n");
    }
    CamProcCreate("reserve_2_free", g_pstSysModRefDbgParam->g_pSysDev_proc, _MI_SYS_IMPL_file_show, _MI_SYS_IMPL_FreeLxMem_write, g_mmaHeapFile);
}

void MI_SYS_Proc_Debug_Deinit(void)
{
    g_pstSysModRefDbgParam->pstAllocatorProc = NULL;
    g_pstSysModRefDbgParam->pstCommonProc = NULL;
    g_pstSysModRefDbgParam->MI_SYS_Dump_ChunkMgrPrintk = NULL;
    g_pstSysModRefDbgParam->MI_SYS_Stop_Dump_Queuebuf = NULL;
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
        DBG_ERR(2041, "Open %s Faild\n", pu8Name);
    CamFsSeek(fd, u32Offset, CAM_FS_SEEK_SET);
    if (CamFsWrite(fd, pu8Buf, u32Len) == u32Len)
        DBG_WRN(2050, "dump file %s ok len%d offset%d\n", pu8Name, u32Len, u32Offset);
    else
        DBG_ERR(2046, "fwrite %s fail\n", pu8Name);
    CamFsClose(fd);
    return eRet;
}
