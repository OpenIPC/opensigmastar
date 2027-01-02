#include <stdarg.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_inferGraph.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_print.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_frc.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_impl.h"
#include "hal_cmdq_reg.h"
#include "hal_cmdq_misc.h"
#include "mi_sys_pass.h"
#include "mi_sys_vma.h"
#include "mi_sys_proc.h"
#include "mi_sys_common_param.h"
#include "mi_common_internal.h"
#include "mi_sys_local.h"
#include "sys_macros.h"

#define MI_SYS_PROC_STR_MAX_LEN(a, b) (CamOsStrlen(a) > CamOsStrlen(b) ? CamOsStrlen(a) : CamOsStrlen(b))

typedef MI_BOOL (*IS_P_MATCH)(int, const char *, const char *);

extern struct CamOsListHead_t g_mmaHeapList;
extern int                    g_sysInitCount;

void            get_random_bytes(void *buf, int nbytes);
CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void);
CamProcEntry_t *MI_DEVICE_GetSelfDir_sys(void);

CamOsTsem_t gp_procMutexLock;
CamOsTsem_t gp_allocatorProcMutexLock;

CamProcEntry_t *gp_miProc;
CamProcEntry_t *gp_sgsProc;
CamProcEntry_t *gp_mmaProc;
CamProcEntry_t *gp_logProc;

struct CamOsListHead_t g_procItemList;
struct CamOsListHead_t g_allocatorProcItemList;

MI_SYS_DRV_HANDLE gp_hSysDrv;

MI_SYS_COMMON_ModRefDbgParam_t g_stMiSysModRefDbgParam = {
    .bEnablePrintBacktrace                       = TRUE,
    .bEnableCmdqReset                            = TRUE,
    .MI_SYS_DEBUG_ChunkFree                      = MI_SYS_CHUNK_Free,
    .MI_SYS_DEBUG_GetCurWorkingFifoInputQueueCnt = MI_SYS_PASS_GetCurWorkingFifoInputQueueCnt,
    .MI_SYS_DEBUG_GetWorkingInputTaskCnt         = MI_SYS_PASS_GetWorkingInputTaskCnt,
    .MI_SYS_DEBUG_GetLazzyRewindInputTaskCnt     = MI_SYS_PASS_GetLazzyRewindInputTaskCnt,
    .MI_SYS_DEBUG_GetWorkingOutputTaskCnt        = MI_SYS_PASS_GetWorkingOutputTaskCnt,
    .MI_SYS_DEBUG_GetFinishedOutputTaskCnt       = MI_SYS_PASS_GetFinishedOutputTaskCnt,
    .MI_SYS_DEBUG_GetDevChnInfo                  = MI_SYS_IMPL_GetDevChnInfo,
    .MI_SYS_DEBUG_VmaVmapKern                    = MI_SYS_VMA_VmapKern,
    .MI_SYS_DEBUG_VmaVunmapKern                  = MI_SYS_VMA_VunmapKern,
    .MI_SYS_DEBUG_SetInputPortFrc                = MI_SYS_IMPL_SetInputPortFrc,
    .MI_SYS_DEBUG_SetChnOutputPortUserFrc        = MI_SYS_IMPL_SetChnOutputPortUserFrc,
    .MI_SYS_DEBUG_CmdqGetBufMap                  = MI_SYS_CMDQ_GetBufMap,
    .MI_SYS_DEBUG_MProtectGetMiuInfo             = MI_SYS_MPROTECT_GetMiuInfo,
    .MI_SYS_DEBUG_CpuBusAddrToMiuOffset          = MI_SYS_MPROTECT_CpuBusAddrToMiuOffset,
};

char *g_dbgStrAffix[12] = {
    "",
    "[MI ERR] %ps[%d]: ",
    "[MI WRN] %ps[%d]: ",
    "[MI API] %ps[%d]: ",
    "[MI KMSG] %ps[%d]: ",
    "[MI INFO] %ps[%d]: ",
    "[MI DBG] %ps[%d]: ",
    "[MI TRA] %ps[%d]: ",
    ">>>%ps[%d] ",
    "<<<%ps[%d] ",
    "<<<%ps[%d] ",
    "\x1b[0m",
};

static void _MI_SYS_PROC_AllocatorRead(CamProcSeqFile_t *q, void *pData)
{
    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.stProcSem);
    if (g_stMiSysModRefDbgParam.pstAllocatorProc)
    {
        g_stMiSysModRefDbgParam.pstAllocatorProc->pfnReadProc(q, pData);
    }
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.stProcSem);
}

static void _MI_SYS_PROC_AllocatorWrite(char *pBuf, int nLen, void *pData)
{
    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.stProcSem);
    if (g_stMiSysModRefDbgParam.pstAllocatorProc)
    {
        g_stMiSysModRefDbgParam.pstAllocatorProc->pfnWriteProc(pBuf, nLen, pData);
    }
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.stProcSem);
}

static void _MI_SYS_PROC_CommonRead(CamProcSeqFile_t *q, void *pData)
{
    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.stProcSem);
    if (g_stMiSysModRefDbgParam.pstCommonProc)
    {
        g_stMiSysModRefDbgParam.pstCommonProc->pfnReadProc(q, pData);
    }
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.stProcSem);
}

static void _MI_SYS_PROC_CommonWrite(char *pBuf, int nLen, void *pData)
{
    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.stProcSem);
    if (g_stMiSysModRefDbgParam.pstCommonProc)
    {
        g_stMiSysModRefDbgParam.pstCommonProc->pfnWriteProc(pBuf, nLen, pData);
    }
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.stProcSem);
}

const char *MI_SYS_PROC_StripFileName(const char *file)
{
    int fileStrlen = CamOsStrlen(file);

    for (; fileStrlen; fileStrlen--)
    {
        if (file[fileStrlen] == '/')
        {
            fileStrlen++;
            break;
        }
    }
    return file + fileStrlen;
}

static char *_MI_SYS_PROC_Fmt(char *str, char *str1, unsigned int logv, const char *kmsgfmt, const char *color,
                              const char *fmt, const char *file, const char *func, MI_VIRT line)
{
    int len;
    int len1;
    int len2;

    CamOsSnprintf(str, 249, "%s%s%s", kmsgfmt, color ? color : "", g_dbgStrAffix[logv]);
    if (!CamOsStrncmp(func, "", 1))
    {
        func = MI_SYS_PROC_StripFileName(file);
    }
    len  = CamOsSnprintf(str1, 249, str, func, line);
    len1 = 249 - len;
    len2 = CamOsSnprintf(str1 + len, len1, "%s", fmt);
    if (color)
    {
        MI_BOOL bNewLine;

        len += (len2 >= len1) ? len1 : len2;
        bNewLine = str1[len - 1] == '\n';
        CamOsSnprintf(str1 + len - (bNewLine ? 1 : 0), 256 - len, "%s%s", g_dbgStrAffix[11], bNewLine ? "\n" : "");
    }
    return str1;
}

MI_S32 MI_SYS_PROC_Print(unsigned int level, unsigned int logv, const char *kmsgfmt, const char *color,
                         const char *fmt, void *fP_printMatch, const char *file, ...)
{
    unsigned int u32MsgLen = 0;
    const char * func;
    MI_VIRT      line;
    va_list      args;
    char *       newFmt;
    char *       token;
    char *       rest = NULL;

    if (((IS_P_MATCH)fP_printMatch)(level, "", ""))
    {
        char nLineStr[256]    = {0};
        char nLineStrTmp[256] = {0};

        va_start(args, file);
        func = va_arg(args, const char *);
        line = va_arg(args, MI_VIRT);
        CamOsSnprintf(nLineStr, sizeof(nLineStr), "%ps", func);
        rest  = nLineStr;
        token = CamOsStrsep(&rest, " ");
        if (((IS_P_MATCH)fP_printMatch)(level, file, token))
        {
            newFmt    = _MI_SYS_PROC_Fmt(nLineStr, nLineStrTmp, logv, kmsgfmt, color, fmt, file, func, line);
            u32MsgLen = CamOsVsnprintf(nLineStr, sizeof(nLineStr), newFmt, args);
            if (u32MsgLen >= sizeof(nLineStr))
            {
                nLineStr[255] = '\0';
                nLineStr[254] = '\n';
                nLineStr[253] = '.';
                nLineStr[252] = '.';
                nLineStr[251] = '.';
            }
            CamOsPrintString(nLineStr);
        }
        else
        {
            u32MsgLen = 0;
        }
        va_end(args);
    }
    return u32MsgLen;
}

CamProcEntry_t *MI_SYS_PROC_CommonRealGetSelfDir(CamProcEntry_t *proc_dir_entry)
{
    return proc_dir_entry;
}

static MI_SYS_PROC_DRVItem_t *_MI_SYS_PROC_AddDev(char *entry_name, MI_SYS_PROC_TagProcEx_t *pFnOp,
                                                  MI_SYS_IMPL_ModDev_t *pstModDev, CamProcEntry_t *dir_entry)
{
    CamProcEntry_t *       entry;
    MI_SYS_PROC_DRVItem_t *pstProcItem;

    if (CamOsStrlen(entry_name) > 31)
    {
        return NULL;
    }

    CamOsTsemDown(&gp_procMutexLock);
    pstProcItem = CamOsMemAlloc(sizeof(MI_SYS_PROC_DRVItem_t));
    if (!pstProcItem)
    {
        CamOsTsemUp(&gp_procMutexLock);
        return NULL;
    }
    CamOsStrncpy((char *)pstProcItem->au8EntryName, entry_name, CamOsStrlen(entry_name));
    pstProcItem->au8EntryName[CamOsStrlen(entry_name)] = '\0';
    pstProcItem->read                                  = pFnOp->fnRead;
    pstProcItem->write                                 = pFnOp->fnWrite;
    pstProcItem->pstModDev                             = pstModDev; /* the file can be used as soon as it is there */
    if (dir_entry)
    {
        entry                    = CamProcCreate(entry_name, dir_entry, pstProcItem->read, pstProcItem->write, pstProcItem);
        pstProcItem->pstDirEntry = dir_entry;
    }
    else
    {
        if (CamOsStrncmp(entry_name, "mi_fb", CamOsStrlen("mi_fb")))
        {
            CamOsMemRelease(pstProcItem);
            CamOsTsemUp(&gp_procMutexLock);
            DBG_ERR(358, "fail,error! this case only support mi_fbxxx!!!\n");
            MI_SYS_BUG(359);
        }
        entry                    = CamProcCreate(entry_name, gp_miProc, pstProcItem->read, pstProcItem->write, pstProcItem);
        pstProcItem->pstDirEntry = gp_miProc;
    }
    if (!entry)
    {
        CamOsMemRelease(pstProcItem);
        CamOsTsemUp(&gp_procMutexLock);
        return NULL;
    }
    pstProcItem->entry = entry;
    CAM_OS_LIST_ADD_TAIL(&pstProcItem->stListInProc, &g_procItemList);
    CamOsTsemUp(&gp_procMutexLock);
    DBG_INFO(385, "add entry_name:%s\n", pstProcItem->au8EntryName);
    return pstProcItem;
}

static void _MI_SYS_PROC_RemoveDev(char *au8EntryName)
{
    MI_SYS_PROC_DRVItem_t *item;
    MI_SYS_PROC_DRVItem_t *tmp;

    CamOsTsemDown(&gp_procMutexLock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(item, tmp, &g_procItemList, stListInProc)
    {
        if (!CamOsStrncmp((char *)item->au8EntryName, au8EntryName, CamOsStrlen(au8EntryName) + 1))
        {
            if (g_stMiSysModRefDbgParam.MI_SYS_DUMP_StopDumpQueueBuf)
            {
                g_stMiSysModRefDbgParam.MI_SYS_DUMP_StopDumpQueueBuf(item->pstModDev);
            }
            CamProcRemoveEntry((char *)item->au8EntryName, item->pstDirEntry);
            item->entry     = NULL;
            item->pstDirEntry = NULL;
            CAM_OS_LIST_DEL(&item->stListInProc);
            CamOsMemRelease(item);
        }
    }
    CamOsTsemUp(&gp_procMutexLock);
}

MI_U32 MI_SYS_PROC_GetModuleOpsDelay(MI_ModuleId_e eModuleId, MI_U8 u8DevId)
{
    MI_U16                u16Rand = 0;
    MI_U16                u16Time = 0;
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_U16                u16DelayTimeMsMin;
    MI_U16                u16DelayTimeMsMax;

    if (!CamOsAtomicRead(&g_stMiSysModRefDbgParam.stAtomInited))
    {
        goto Exit;
    }
    pstModDev = MI_SYS_IMPL_GetModDevInfoById(eModuleId, u8DevId);
    if (!pstModDev)
    {
        goto Exit;
    }
    u16DelayTimeMsMin = pstModDev->stModuleOpsDelay.u16DelayMsMin;
    u16DelayTimeMsMax = pstModDev->stModuleOpsDelay.u16DelayMsMax;
    if ((u16DelayTimeMsMin == 0 && u16DelayTimeMsMax == 0) || u16DelayTimeMsMin > u16DelayTimeMsMax)
    {
        goto Exit;
    }
    get_random_bytes(&u16Rand, sizeof(u16Rand));
    u16Time = u16Rand % (u16DelayTimeMsMax - u16DelayTimeMsMin + 1) + u16DelayTimeMsMin;
Exit:
    return u16Time;
}

MI_S32 MI_SYS_PROC_AllocatorCreate(MI_U8 *allocator_proc_name, void *allocator_private_data, MI_SYS_PROC_AllocatorType_e eType)
{
    MI_SYS_PROC_AllocatorItem_t *item;

    if (!allocator_proc_name || CamOsStrlen((char *)allocator_proc_name) > 31)
    {
        return MI_ERR_SYS_FAILED;
    }

    CamOsTsemDown(&gp_allocatorProcMutexLock);
    item = CamOsMemAlloc(sizeof(MI_SYS_PROC_AllocatorItem_t));
    if (!item)
    {
        CamOsTsemUp(&gp_allocatorProcMutexLock);
        return MI_ERR_SYS_FAILED;
    }
    CamOsStrncpy((char *)item->au8EntryName, (char *)allocator_proc_name, CamOsStrlen((char *)allocator_proc_name));
    item->au8EntryName[CamOsStrlen((char *)allocator_proc_name)] = '\0';
    item->pAllocatorPrivateData = allocator_private_data;
    item->eAllocatorProcType                                   = eType;
    if (!CamProcCreate((char *)allocator_proc_name, gp_mmaProc, _MI_SYS_PROC_AllocatorRead,
                       _MI_SYS_PROC_AllocatorWrite, item))
    {
        CamOsMemRelease(item);
        CamOsTsemUp(&gp_allocatorProcMutexLock);
        CamOsPrintf("\0013failed  to  create  procfs  file  %s.\n", allocator_proc_name);
        return MI_ERR_SYS_FAILED;
    }
    CAM_OS_LIST_ADD_TAIL(&item->stListInProc, &g_allocatorProcItemList);
    CamOsTsemUp(&gp_allocatorProcMutexLock);
    return MI_SUCCESS;
}

void MI_SYS_PROC_AllocatorDestroy(MI_U8 *allocator_proc_name)
{
    MI_SYS_PROC_AllocatorItem_t *item;
    MI_SYS_PROC_AllocatorItem_t *tmp;

    CamOsTsemDown(&gp_allocatorProcMutexLock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(item, tmp, &g_allocatorProcItemList, stListInProc)
    {
        if (!CamOsStrncmp((char *)item->au8EntryName, (char *)allocator_proc_name,
                          MI_SYS_PROC_STR_MAX_LEN((char *)item->au8EntryName, (char *)allocator_proc_name)))
        {
            CamProcRemoveEntry((char *)allocator_proc_name, gp_mmaProc);
            CAM_OS_LIST_DEL(&item->stListInProc);
            CamOsMemRelease(item);
        }
    }
    CamOsTsemUp(&gp_allocatorProcMutexLock);
}

MI_S32 MI_SYS_PROC_DrvInit(void)
{
    CAM_OS_INIT_LIST_HEAD(&g_procItemList);
    CAM_OS_INIT_LIST_HEAD(&g_allocatorProcItemList);
    CamOsRwsemInit(&g_stMiSysModRefDbgParam.stProcSem);
    CamOsTsemInit(&gp_procMutexLock, 1);
    CamOsTsemInit(&gp_allocatorProcMutexLock, 1);
    gp_sgsProc                    = CamProcMkdir("Sgs", NULL);
    gp_miProc                         = MI_DEVICE_GetProcModuleDir();
    g_stMiSysModRefDbgParam.pstCmpiProc = gp_miProc;
    gp_mmaProc                          = CamProcMkdir("mi_sys_mma", gp_miProc);
    g_stMiSysModRefDbgParam.pstMmaProc  = gp_mmaProc;
    return MI_SUCCESS;
}

void MI_SYS_PROC_DrvExit(void)
{
    CamOsTsemDeinit(&gp_procMutexLock);
    CamOsTsemDeinit(&gp_allocatorProcMutexLock);
    CamProcRemoveEntry("miu_protect", gp_mmaProc);
    CamProcRemoveEntry("mi_sys_mma", gp_miProc);
    CamProcRemoveEntry("Sgs", NULL);
}

void *MI_SYS_PROC_DebugGetRefDbgParam(void)
{
    return &g_stMiSysModRefDbgParam;
}

void MI_SYS_PROC_DebugRegister(void)
{
    mi_sys_ModuleDevInfo_t *pstModInfo;

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstModInfo)
    {
        DBG_ERR(596, "fail\n");
        return;
    }
    CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstModInfo->eModuleId                   = E_MI_MODULE_ID_SYS;
    g_stMiSysModRefDbgParam.pstMmaHeapList = &g_mmaHeapList;
    g_stMiSysModRefDbgParam.ps32SysInitCnt   = &g_sysInitCount;
    gp_hSysDrv = g_miSysInternalApis.mi_sys_RegisterDev(pstModInfo, NULL, NULL, MI_DEVICE_GetSelfDir_sys());
    if (!gp_hSysDrv)
    {
        DBG_ERR(620, "mi_sys_RegisterDev error.\n");
    }
    CamOsMemRelease(pstModInfo);
}

void MI_SYS_PROC_DebugUnRegister(void)
{
    MI_SYS_IMPL_UnRegisterDev(gp_hSysDrv);
}

void MI_SYS_PROC_DevCommonReg(MI_SYS_IMPL_ModDev_t *pstModDev, void *pModuleParam, CamProcEntry_t *proc_dir_entry)
{
    u8                      aszBuf[16];
    u8                      prefixName[10];
    MI_SYS_PROC_TagProcEx_t pfnOpt;
    MI_SYS_PROC_DRVItem_t * pProcItem;

    MI_SYS_BUG_ON(640, !pstModDev);
    MI_SYS_BUG_ON(641, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);

    CamOsMemset(aszBuf, 0, sizeof(aszBuf));
    CamOsMemset(prefixName, 0, sizeof(prefixName));
    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, (char *)prefixName);
    g_stMiSysModRefDbgParam.pModParam[pstModDev->eModuleId] = pModuleParam;
    CamOsSnprintf((char *)aszBuf, sizeof(aszBuf), "%s%d", prefixName, pstModDev->u8DevId);
    pfnOpt.fnRead  = _MI_SYS_PROC_CommonRead;
    pfnOpt.fnWrite = _MI_SYS_PROC_CommonWrite;
    pProcItem      = _MI_SYS_PROC_AddDev((char *)aszBuf, &pfnOpt, pstModDev, proc_dir_entry);
    if (!pProcItem)
    {
        DBG_ERR(660, "%s:%d  \n", __FUNCTION__, 660);
    }
}

void MI_SYS_PROC_DevCommonUnReg(MI_SYS_IMPL_ModDev_t *pstModDev)
{
    char prefix_name[10];
    char dev_name[16];

    MI_SYS_BUG_ON(674, !pstModDev);
    MI_SYS_BUG_ON(675, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);

    CamOsMemset(dev_name, 0, sizeof(dev_name));
    CamOsMemset(prefix_name, 0, sizeof(prefix_name));
    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, prefix_name);
    CamOsSnprintf(dev_name, sizeof(dev_name), "%s%d", prefix_name, pstModDev->u8DevId);
    _MI_SYS_PROC_RemoveDev(dev_name);
}

void MI_SYS_PROC_DebugInitMod(MI_ModuleId_e eModuleId, void *pstModuleParam)
{
    g_stMiSysModRefDbgParam.pModParam[eModuleId] = pstModuleParam;
}
