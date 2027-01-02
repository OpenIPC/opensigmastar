#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_inferGraph.h"
#include "../common/hal_common/mhal_common.h"
#include "hal_common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_frc.h"
#include "mi_sys_mprotect.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_cmdq.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "hal_common/hashtable.h"
#include "hal_common/hal_cmdq_reg.h"
#include "hal_common/hal_cmdq_misc.h"
#include "hal_common/drvcmdq_stat.h"
#include "mi_sys_pass.h"
#include "mi_sys_vma.h"
#include "mi_sys_proc.h"
#include "mi_sys_common_param.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "mi_sys_local.h"

#define MI_SYS_PROC_STR_MAX_LEN(a, b) (CamOsStrlen(a) > CamOsStrlen(b) ? CamOsStrlen(a) : CamOsStrlen(b))

typedef MI_BOOL (*IS_P_MATCH)(int, const char *, const char *);

extern struct CamOsListHead_t g_mmaHeapList;
extern int                    g_sysInitCount;

void            get_random_bytes(void *buf, int nbytes);
CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void);
CamProcEntry_t *MI_DEVICE_GetSelfDir_sys(void);

static CamOsTsem_t s_proc_mutex_lock;
static CamOsTsem_t s_allocator_proc_mutex_lock;

CamProcEntry_t *g_pCMPI_proc;
CamProcEntry_t *g_pSigmastar_proc;
CamProcEntry_t *g_pMma_proc;
CamProcEntry_t *g_pLog_proc;

static struct CamOsListHead_t s_proc_item_list;
static struct CamOsListHead_t s_allocator_proc_item_list;

MI_SYS_DRV_HANDLE gp_hSysDrv;

MI_SYS_ModRefDbgParam_t g_stMiSysModRefDbgParam = {
    .MI_SYS_Debug_Chunk_Free                     = MI_SYS_Chunk_Free,
    .MI_SYS_Debug_GetCurWorkingFifoInputQueueCnt = MI_SYS_Pass_GetCurWorkingFifoInputQueueCnt,
    .MI_SYS_Debug_GetWorkingInputTaskCnt         = MI_SYS_Pass_GetWorkingInputTaskCnt,
    .MI_SYS_Debug_GetLazzyRewindInputTaskCnt     = MI_SYS_Pass_GetLazzyRewindInputTaskCnt,
    .MI_SYS_Debug_GetWorkingOutputTaskCnt        = MI_SYS_Pass_GetWorkingOutputTaskCnt,
    .MI_SYS_Debug_GetFinishedOutputTaskCnt       = MI_SYS_Pass_GetFinishedOutputTaskCnt,
    .MI_SYS_Debug_GetDevChnInfo                  = MI_SYS_IMPL_GetDevChnInfo,
    .MI_SYS_Vma_VmapKern                         = MI_SYS_Vma_VmapKern,
    .MI_SYS_Vma_VunmapKern                       = MI_SYS_Vma_VunmapKern,
    .MI_SYS_Debug_SetInputPortFrc                = MI_SYS_IMPL_SetInputPortFrc,
    .MI_SYS_Debug_SetChnOutputPortUserFrc        = MI_SYS_IMPL_SetChnOutputPortUserFrc,
    .MI_SYS_Debug_Cmdq_GetBufMap                 = MI_SYS_Cmdq_GetBufMap,
    .MI_SYS_Debug_MProtect_GetMiuInfo            = MI_SYS_MProtect_GetMiuInfo,
    .MI_SYS_Debug_CpuBusAddrToMiuOffset          = MI_SYS_Mprotect_CpuBusAddrToMiuOffset,
};

char *dbgStrAffix[12] = {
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

static void _MI_SYS_Proc_AllocatorRead(CamProcSeqFile_t *q, void *pData)
{
    if (g_stMiSysModRefDbgParam.pstAllocatorProc)
    {
        g_stMiSysModRefDbgParam.pstAllocatorProc->pfnReadProc(q, pData);
    }
}

static void _MI_SYS_Proc_AllocatorWrite(char *pBuf, int nLen, void *pData)
{
    if (g_stMiSysModRefDbgParam.pstAllocatorProc)
    {
        g_stMiSysModRefDbgParam.pstAllocatorProc->pfnWriteProc(pBuf, nLen, pData);
    }
}

static void _MI_SYS_Proc_CommonRead(CamProcSeqFile_t *q, void *pData)
{
    if (g_stMiSysModRefDbgParam.pstCommonProc)
    {
        g_stMiSysModRefDbgParam.pstCommonProc->pfnReadProc(q, pData);
    }
}

static void _MI_SYS_Proc_CommonWrite(char *pBuf, int nLen, void *pData)
{
    if (g_stMiSysModRefDbgParam.pstCommonProc)
    {
        g_stMiSysModRefDbgParam.pstCommonProc->pfnWriteProc(pBuf, nLen, pData);
    }
}

const char *MI_SYS_Proc_StripFileName(const char *file)
{
    int len = CamOsStrlen(file);

    while (len)
    {
        if (file[len] == '/')
        {
            len++;
            break;
        }
        len--;
    }
    return file + len;
}

static char *MI_SYS_Proc_Fmt(char *str, char *str1, int logv, const char *kmsgfmt, const char *color, const char *fmt,
                             const char *file, const char *func, MI_VIRT line)
{
    int len;
    int len1;
    int left;

    CamOsSnprintf(str, 249, "%s%s%s", kmsgfmt, color ? color : "", dbgStrAffix[logv]);
    if (!CamOsStrncmp(func, "", 1))
    {
        func = MI_SYS_Proc_StripFileName(file);
    }
    len  = CamOsSnprintf(str1, 249, str, func, line);
    left = 249 - len;
    len1 = CamOsSnprintf(str1 + len, left, "%s", fmt);
    if (color)
    {
        MI_BOOL bNewLine;

        len += (len1 >= left) ? left : len1;
        bNewLine = str1[len - 1] == '\n';
        CamOsSnprintf(str1 + len - (bNewLine ? 1 : 0), 256 - len, "%s%s", dbgStrAffix[11], bNewLine ? "\n" : "");
    }
    return str1;
}

void *MI_SYS_Proc_FuncName(void)
{
    return __builtin_return_address(0);
}

void MI_SYS_Proc_BugOn(MI_U32 u32Line)
{
    CamOsPrintf("[%ps][%d] BUGON!\n", __builtin_return_address(0), u32Line);
    CamOsPanic("BUG!");
}

MI_S32 MI_SYS_Proc_Print(int level, int logv, const char *kmsgfmt, const char *color, const char *fmt,
                         void *fP_printMatch, const char *file, ...)
{
    MI_S32  len = 0;
    va_list args;
    void *  pFunc;
    MI_VIRT line;
    char *  pStr;
    char *  pFuncStr                       = NULL;
    char    nLineStr[256]  = {0};
    char    nLineStr1[256] = {0};

    if (!((IS_P_MATCH)fP_printMatch)(level, "", ""))
    {
        return 0;
    }

    va_start(args, file);
    pFunc = va_arg(args, void *);
    line  = va_arg(args, MI_VIRT);
    CamOsSnprintf(nLineStr, sizeof(nLineStr), "%ps", pFunc);
    pFuncStr = nLineStr;
    pStr     = CamOsStrsep(&pFuncStr, " ");
    if (((IS_P_MATCH)fP_printMatch)(level, file, pStr))
    {
        pStr = MI_SYS_Proc_Fmt(nLineStr, nLineStr1, logv, kmsgfmt, color, fmt, file, pFunc, line);
        CamOsMemset(nLineStr, 0, sizeof(nLineStr));
        len = CamOsVsnprintf(nLineStr, sizeof(nLineStr), pStr, args);
        if ((MI_U32)len >= sizeof(nLineStr))
        {
            nLineStr[255] = '\0';
            nLineStr[254] = '\n';
            nLineStr[253] = '.';
            nLineStr[252] = '.';
            nLineStr[251] = '.';
        }
        CamOsPrintString(nLineStr);
    }
    va_end(args);
    return len;
}

CamProcEntry_t *MI_SYS_Proc_CommonRealGetSelfDir(CamProcEntry_t *proc_dir_entry)
{
    return proc_dir_entry;
}

static DRV_PROC_ITEM_S *_MI_SYS_PROC_AddDev(char *entry_name, DRV_PROC_EX_S *pFnOp, MI_SYS_ModDev_t *pstModDev,
                                            CamProcEntry_t *dir_entry)
{
    DRV_PROC_ITEM_S *item;
    CamProcEntry_t * entry;

    if (CamOsStrlen(entry_name) > 31)
    {
        return NULL;
    }

    CamOsTsemDown(&s_proc_mutex_lock);
    item = CamOsMemAlloc(sizeof(DRV_PROC_ITEM_S));
    if (!item)
    {
        CamOsTsemUp(&s_proc_mutex_lock);
        return NULL;
    }
    CamOsStrncpy((char *)item->entry_name, entry_name, CamOsStrlen(entry_name));
    item->entry_name[CamOsStrlen(entry_name)] = '\0';
    item->read                                = pFnOp->fnRead;
    item->write                               = pFnOp->fnWrite;
    item->pstModDev                           = pstModDev; /* the file can be used as soon as it is there */
    if (dir_entry)
    {
        entry           = CamProcCreate(entry_name, dir_entry, item->read, item->write, item);
        item->dir_entry = dir_entry;
    }
    else
    {
        if (CamOsStrncmp(entry_name, "mi_fb", CamOsStrlen("mi_fb")))
        {
            CamOsMemRelease(item);
            CamOsTsemUp(&s_proc_mutex_lock);
            DBG_ERR(345, "fail,error! this case only support mi_fbxxx!!!\n");
            MI_SYS_BUG(346);
            return NULL;
        }
        entry           = CamProcCreate(entry_name, g_pCMPI_proc, item->read, item->write, item);
        item->dir_entry = g_pCMPI_proc;
    }
    if (!entry)
    {
        CamOsMemRelease(item);
        CamOsTsemUp(&s_proc_mutex_lock);
        return NULL;
    }
    item->entry = entry;
    CAM_OS_LIST_ADD_TAIL(&item->list_in_proc, &s_proc_item_list);
    CamOsTsemUp(&s_proc_mutex_lock);
    DBG_INFO(372, "add entry_name:%s\n", item->entry_name);
    return item;
}

static void _MI_SYS_PROC_RemoveDev(char *entry_name)
{
    DRV_PROC_ITEM_S *item;
    DRV_PROC_ITEM_S *tmp;

    CamOsTsemDown(&s_proc_mutex_lock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(item, tmp, &s_proc_item_list, list_in_proc)
    {
        if (!CamOsStrncmp((char *)item->entry_name, entry_name, CamOsStrlen(entry_name) + 1))
        {
            if (g_stMiSysModRefDbgParam.MI_SYS_Stop_Dump_Queuebuf)
            {
                g_stMiSysModRefDbgParam.MI_SYS_Stop_Dump_Queuebuf(item->pstModDev);
            }
            CamProcRemoveEntry((char *)item->entry_name, item->dir_entry);
            item->entry     = NULL;
            item->dir_entry = NULL;
            CAM_OS_LIST_DEL(&item->list_in_proc);
            CamOsMemRelease(item);
        }
    }
    CamOsTsemUp(&s_proc_mutex_lock);
}

MI_U32 MI_SYS_Proc_GetModuleOpsDelay(MI_ModuleId_e eModuleId, MI_U8 u8DevId)
{
    MI_SYS_ModDev_t *pstModDev = NULL;
    MI_U16           u16Random = 0;
    MI_U16           u16Min;
    MI_U16           u16Max;

    if (CamOsAtomicRead(&g_stMiSysModRefDbgParam.g_Inited))
    {
        pstModDev = _MI_SYS_IMPL_GetModDevInfoById(eModuleId, u8DevId);
        if (pstModDev)
        {
            u16Min = pstModDev->stModuleOpsDelay.u16DelayMsMin;
            u16Max = pstModDev->stModuleOpsDelay.u16DelayMsMax;
            if ((u16Min | u16Max) && u16Min <= u16Max)
            {
                get_random_bytes(&u16Random, sizeof(u16Random));
                u16Random = u16Random % (u16Max - u16Min + 1) + u16Min;
            }
        }
    }
    return u16Random;
}

MI_S32 MI_SYS_Proc_AllocatorCreate(MI_U8 *allocator_proc_name, void *allocator_private_data, ALLOCATOR_PROC_TYPE eType)
{
    ALLOCATOR_PROC_ITEM_S *item;

    if (!allocator_proc_name || CamOsStrlen((char *)allocator_proc_name) > 31)
    {
        return MI_ERR_SYS_FAILED;
    }

    CamOsTsemDown(&s_allocator_proc_mutex_lock);
    item = CamOsMemAlloc(sizeof(ALLOCATOR_PROC_ITEM_S));
    if (!item)
    {
        CamOsTsemUp(&s_allocator_proc_mutex_lock);
        return MI_ERR_SYS_FAILED;
    }
    CamOsStrncpy((char *)item->entry_name, (char *)allocator_proc_name, CamOsStrlen((char *)allocator_proc_name));
    item->entry_name[CamOsStrlen((char *)allocator_proc_name)] = '\0';
    item->allocator_private_data                               = allocator_private_data;
    item->eAllocatorProcType                                   = eType;
    if (!CamProcCreate((char *)allocator_proc_name, g_pMma_proc, _MI_SYS_Proc_AllocatorRead,
                       _MI_SYS_Proc_AllocatorWrite, item))
    {
        CamOsMemRelease(item);
        CamOsTsemUp(&s_allocator_proc_mutex_lock);
        CamOsPrintf("\0013failed  to  create  procfs  file  %s.\n", allocator_proc_name);
        return MI_ERR_SYS_FAILED;
    }
    CAM_OS_LIST_ADD_TAIL(&item->list_in_proc, &s_allocator_proc_item_list);
    CamOsTsemUp(&s_allocator_proc_mutex_lock);
    return MI_SUCCESS;
}

void MI_SYS_Proc_AllocatorRemove(MI_U8 *allocator_proc_name)
{
    ALLOCATOR_PROC_ITEM_S *item;
    ALLOCATOR_PROC_ITEM_S *tmp;

    CamOsTsemDown(&s_allocator_proc_mutex_lock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(item, tmp, &s_allocator_proc_item_list, list_in_proc)
    {
        if (!CamOsStrncmp((char *)item->entry_name, (char *)allocator_proc_name,
                          MI_SYS_PROC_STR_MAX_LEN((char *)item->entry_name, (char *)allocator_proc_name)))
        {
            CamProcRemoveEntry((char *)allocator_proc_name, g_pMma_proc);
            CAM_OS_LIST_DEL(&item->list_in_proc);
            CamOsMemRelease(item);
        }
    }
    CamOsTsemUp(&s_allocator_proc_mutex_lock);
}

MI_S32 MI_SYS_Proc_DrvInit(void)
{
    CAM_OS_INIT_LIST_HEAD(&s_proc_item_list);
    CAM_OS_INIT_LIST_HEAD(&s_allocator_proc_item_list);
    CamOsTsemInit(&s_proc_mutex_lock, 1);
    CamOsTsemInit(&s_allocator_proc_mutex_lock, 1);
    g_pSigmastar_proc                    = CamProcMkdir("Sigmastar", NULL);
    g_pCMPI_proc                         = MI_DEVICE_GetProcModuleDir();
    g_stMiSysModRefDbgParam.g_pCMPI_proc = g_pCMPI_proc;
    g_pMma_proc                          = CamProcMkdir("mi_sys_mma", g_pCMPI_proc);
    g_stMiSysModRefDbgParam.g_pMma_proc  = g_pMma_proc;
    return MI_SUCCESS;
}

void MI_SYS_Proc_DrvExit(void)
{
    CamOsTsemDeinit(&s_proc_mutex_lock);
    CamOsTsemDeinit(&s_allocator_proc_mutex_lock);
    CamProcRemoveEntry("mi_sys_mma", g_pCMPI_proc);
    CamProcRemoveEntry("Sigmastar", NULL);
}

void *MI_SYS_Debug_GetRefDbgParam(void)
{
    return &g_stMiSysModRefDbgParam;
}

void MI_SYS_Proc_DebugRegister(void)
{
    mi_sys_ModuleDevInfo_t *pstModInfo;

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstModInfo)
    {
        DBG_ERR(578, "fail\n");
        return;
    }
    CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstModInfo->eModuleId                   = E_MI_MODULE_ID_SYS;
    g_stMiSysModRefDbgParam.p_stmmaHeapList = &g_mmaHeapList;
    g_stMiSysModRefDbgParam.g_pSysInitCnt   = &g_sysInitCount;
    gp_hSysDrv = g_mi_sys_internal_apis.mi_sys_RegisterDev(pstModInfo, NULL, NULL, MI_DEVICE_GetSelfDir_sys());
    if (!gp_hSysDrv)
    {
        DBG_ERR(602, "mi_sys_RegisterDev error.\n");
    }
    CamOsMemRelease(pstModInfo);
}

void MI_SYS_Proc_DebugUnRegister(void)
{
    MI_SYS_IMPL_UnRegisterDev(gp_hSysDrv);
}

void MI_SYS_Proc_DevCommonReg(MI_SYS_ModDev_t *pstModDev, void *pModuleParam, CamProcEntry_t *proc_dir_entry)
{
    DRV_PROC_EX_S    stProcEx;
    DRV_PROC_ITEM_S *item;
    char             prefix_name[10];
    char             dev_name[16];

    MI_SYS_BUG_ON(622, !pstModDev);
    MI_SYS_BUG_ON(623, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);

    CamOsMemset(dev_name, 0, sizeof(dev_name));
    CamOsMemset(prefix_name, 0, sizeof(prefix_name));
    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, prefix_name);
    g_stMiSysModRefDbgParam.pModParam[pstModDev->eModuleId] = pModuleParam;
    CamOsSnprintf(dev_name, sizeof(dev_name), "%s%d", prefix_name, pstModDev->u8DevId);
    stProcEx.fnRead  = _MI_SYS_Proc_CommonRead;
    stProcEx.fnWrite = _MI_SYS_Proc_CommonWrite;
    item             = _MI_SYS_PROC_AddDev(dev_name, &stProcEx, pstModDev, proc_dir_entry);
    if (!item)
    {
        DBG_ERR(642, "%s:%d  \n", __FUNCTION__, 642);
    }
}

void MI_SYS_Proc_DevCommonUnReg(MI_SYS_ModDev_t *pstModDev)
{
    char prefix_name[10];
    char dev_name[16];

    MI_SYS_BUG_ON(656, !pstModDev);
    MI_SYS_BUG_ON(657, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);

    CamOsMemset(dev_name, 0, sizeof(dev_name));
    CamOsMemset(prefix_name, 0, sizeof(prefix_name));
    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, prefix_name);
    CamOsSnprintf(dev_name, sizeof(dev_name), "%s%d", prefix_name, pstModDev->u8DevId);
    _MI_SYS_PROC_RemoveDev(dev_name);
}

void MI_SYS_Proc_Debug_InitMod(MI_ModuleId_e eModuleId, void *pstModuleParam)
{
    g_stMiSysModRefDbgParam.pModParam[eModuleId] = pstModuleParam;
}
