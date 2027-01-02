#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mdrv_mma_heap.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "mi_vdisp_datatype.h"
#include "common/mi_common_rgnsub.h"
#include "../vdisp/sub_buf_allocator.h"
#include "mhal_common.h"
#include "cam_proc_wrapper.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal.h"
#include "cam_device_wrapper.h"
#include "cam_fs_wrapper.h"
#include "../vdisp/mi_vdisp_impl.h"
#include "mi_debug.h"

MI_S32 MI_DEBUG_VDISP_DumpOutProc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_DEBUG_VDISP_DumpInProc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_DEBUG_VDISP_SetDevPauseProc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_DEBUG_VDISP_SetChnFreeRunProc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_DEBUG_VDISP_SetChnStatusProc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_DEBUG_VDISP_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

static MI_VDISP_IMPL_ModDbgParams_t **g_pstVdispModDbgParam;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astVdispDbgFsCmds[6] = {
    {.pu8Cmd = "setchnstatus", .fpExecCmd = MI_DEBUG_VDISP_SetChnStatusProc},
    {.pu8Cmd = "setchnfreerun", .fpExecCmd = MI_DEBUG_VDISP_SetChnFreeRunProc},
    {.pu8Cmd = "setdevpause", .fpExecCmd = MI_DEBUG_VDISP_SetDevPauseProc},
    {.pu8Cmd = "dump_in", .fpExecCmd = MI_DEBUG_VDISP_DumpInProc},
    {.pu8Cmd = "dump_out", .fpExecCmd = MI_DEBUG_VDISP_DumpOutProc},
    {.pu8Cmd = "help", .fpExecCmd = MI_DEBUG_VDISP_OnHelp},
};

static __always_inline MI_U64 _MI_VDISP_DEBUG_GetTimeUs(void)
{
    CamOsTimespec_t sttime;

    CamOsMemset(&sttime, 0, sizeof(sttime));
    CamOsGetMonotonicTime(&sttime);
    return sttime.nSec * 1000000 + sttime.nNanoSec / 1000;
}

static __always_inline void _MI_VDISP_DEBUG_StartRecord(vdisp_record_meta_t *record, CamFsFd fd, MI_U8 *u8DirPath, MI_U32 u32Width, MI_U32 u32Height)
{
    record->bRecord     = TRUE;
    record->fd          = fd;
    record->phddr_cache = 0;
    record->vaddr_cache = NULL;
    CamOsSnprintf((char *)record->dump_dir, sizeof(record->dump_dir), "%s", u8DirPath);
    record->w = u32Width;
    record->h = u32Height;
}

static __always_inline void _MI_VDISP_DEBUG_StopRecord(vdisp_record_meta_t *record)
{
    if (record->fd)
    {
        CamFsClose(record->fd);
        g_mi_sys_internal_apis.mi_sys_UnVmap(record->vaddr_cache);
        g_mi_sys_internal_apis.mi_sys_MMA_Free(record->phddr_cache);
        record->fd = NULL;
    }
    record->bRecord     = FALSE;
    record->vaddr_cache = NULL;
    record->phddr_cache = 0;
}

static __always_inline void _MI_VDISP_DEBUG_PrintChnMask(MI_SYS_DEBUG_HANDLE_t handle, MI_U64 u64Mask)
{
    int i;

    for (i = 16; i > 0; i--)
    {
        if (i % 4 == 0)
        {
            handle.OnPrintOut(handle, " ");
        }
        handle.OnPrintOut(handle, "%1X", !!((u64Mask & (1ULL << (i - 1))) >> (i - 1)));
    }
}

static const char *_MI_VDISP_IMPL_DevStatus2Str(vdisp_device_status_e status)
{
    switch (status)
    {
        case E_VDISP_DEVICE_UNINIT:
            return "UnInit";
        case E_VDISP_DEVICE_INIT:
            return "Init";
        case E_VDISP_DEVICE_START:
            return "Start";
        case E_VDISP_DEVICE_STOP:
            return "Stop";
        default:
            return "Unkown";
    }
}

static const char *_MI_VDISP_IMPL_InportStatus2Str(vdisp_inputport_status_e status)
{
    switch (status)
    {
        case E_VDISP_INPUTPORT_UNINIT:
            return "UnInit";
        case E_VDISP_INPUTPORT_INIT:
            return "Init";
        case E_VDISP_INPUTPORT_ENABLED:
            return "Enabled";
        case E_VDISP_INPUTPORT_DISABLED:
            return "Disabled";
        case E_VDISP_INPUTPORT_PAUSED:
            return "Paused";
        default:
            return "Unkown";
    }
}

MI_S32 MI_DEBUG_VDISP_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VDISP_IMPL_DevRes_t *dev = pUsrData;

    handle.OnPrintOut(handle, "\n");
    handle.OnPrintOut(handle, "======================================Private Vdisp%d Info ======================================\n", u8DevId);
    handle.OnPrintOut(handle, "%11s%10s\n", "DevStatus", "AllocCnt");
    handle.OnPrintOut(handle, "%11s", _MI_VDISP_IMPL_DevStatus2Str(dev->eDevStatus));
    handle.OnPrintOut(handle, "%10d", CamOsAtomicRead(&dev->allocator_cnt));
    handle.OnPrintOut(handle, "\n");
    return MI_SUCCESS;
}

MI_S32 MI_DEBUG_VDISP_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return 0;
}

MI_S32 MI_DEBUG_VDISP_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VDISP_IMPL_DevRes_t *dev = pUsrData;
    MI_VDISP_IMPL_InputChnRes_t *inputport;
    MI_S32 i;

    if (u8DevId >= 4)
    {
        DBG_ERR(107, "Invalid DevId=%d\n", u8DevId);
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    handle.OnPrintOut(handle, "------------------------------------------------------- Input Port Info ------------------------------------------------\n");
    handle.OnPrintOut(handle, "%8s%12s%6s%6s%6s%6s%11s%15s\n", "PortID", "PortStatus", "ChnX", "ChnY", "ChnW", "ChnH", "IsFreeRun", "RecvOk");
    for (i = 0; i < ARRAY_SIZE(dev->astInputChnRes); i++)
    {
        inputport = &dev->astInputChnRes[i];
        handle.OnPrintOut(handle, "%8d", i);
        handle.OnPrintOut(handle, "%12s", _MI_VDISP_IMPL_InportStatus2Str(inputport->eChnStatus));
        handle.OnPrintOut(handle, "%6d", inputport->pstInputChnAttr.u32OutX);
        handle.OnPrintOut(handle, "%6d", inputport->pstInputChnAttr.u32OutY);
        handle.OnPrintOut(handle, "%6d", inputport->pstInputChnAttr.u32OutWidth);
        handle.OnPrintOut(handle, "%6d", inputport->pstInputChnAttr.u32OutHeight);
        handle.OnPrintOut(handle, "%11d", inputport->pstInputChnAttr.s32IsFreeRun);
        handle.OnPrintOut(handle, "%15llu\n", inputport->u64RecvOk);
    }
    return MI_SUCCESS;
}

MI_S32 MI_DEBUG_VDISP_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VDISP_IMPL_DevRes_t *dev = pUsrData;
    MI_U64 idMaskArray[5]       = {0};
    MI_U64 idMaskArray1[5]      = {0};
    int flagMaskArray[5]        = {0};
    int bufid[5]                = {0};
    int bufcnt                  = 0;
    int i;

    handle.OnPrintOut(handle, "------------------------------------------------------ Output Port Info -------------------------------------------------\n");
    handle.OnPrintOut(handle, "%8s%13s%9s%10s%9s%7s%8s%15s\n", "Inited", "FrmInterval", "BgColor", "PixelFmt", "FrmRate", "Width", "Height", "SendOk");
    handle.OnPrintOut(handle, "%8d", dev->outputport.binited);
    handle.OnPrintOut(handle, "%13llu", dev->outputport.interval);
    handle.OnPrintOut(handle, "%9x", dev->outputport.attr.u32BgColor);
    handle.OnPrintOut(handle, "%10d", dev->outputport.attr.ePixelFormat);
    handle.OnPrintOut(handle, "%9d", dev->outputport.attr.u32FrmRate);
    handle.OnPrintOut(handle, "%7d", dev->outputport.attr.u32Width);
    handle.OnPrintOut(handle, "%8d", dev->outputport.attr.u32Height);
    handle.OnPrintOut(handle, "%15llu\n", dev->outputport.u64SendOk);

    CamOsMutexLock(&dev->mtx);
    (*g_pstVdispModDbgParam)->pstVdispProcfsOps->SUB_BUF_ALLOCATOR_DumpbufQ(&dev->bufqueue, idMaskArray, idMaskArray1, flagMaskArray, &bufcnt, bufid);
    handle.OnPrintOut(handle, "------------------------------------------------------ bufQ Info -------------------------------------------------\n");
    handle.OnPrintOut(handle, "%-15s %16s %45s\n", "bufId", "chn(16->0)tainted/unfinished", "   flag(SKIP/COMPLETE/FRESH)");
    while (--bufcnt >= 0)
    {
        handle.OnPrintOut(handle, "%-15d", bufid[bufcnt]);
        handle.OnPrintOut(handle, "   ");
        _MI_VDISP_DEBUG_PrintChnMask(handle, idMaskArray[bufcnt]);
        handle.OnPrintOut(handle, "           ");
        for (i = 0; i < 3; i++)
        {
            handle.OnPrintOut(handle, "%3X/", (flagMaskArray[bufcnt] & (1 << i)) >> i);
        }
        handle.OnPrintOut(handle, "\n");
        handle.OnPrintOut(handle, "                  ");
        _MI_VDISP_DEBUG_PrintChnMask(handle, idMaskArray1[bufcnt]);
        handle.OnPrintOut(handle, "\n");
    }
    CamOsMutexUnlock(&dev->mtx);
    return MI_SUCCESS;
}

MI_S32 MI_DEBUG_VDISP_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return 0;
}

MI_S32 MI_DEBUG_VDISP_SetChnStatusProc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;
    MI_S32 (*pfnEnable)(MI_VDISP_DEV, MI_VDISP_CHN);

    if (argc < 3)
    {
        DBG_ERR(225, "1.ChnID 2.Status[0/1]\n");
        return 0x1f;
    }
    u32Val = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32Val2 = CamOsStrtoul((char *)argv[2], NULL, 10);
    u32Val2 = u32Val2 & 0xff;
    handle.OnPrintOut(handle, "ChnID(%d), Status(%d)\r\n", u32Val & 0xff, u32Val2) ;
    if (u32Val2 == 1)
    {
        pfnEnable = (*g_pstVdispModDbgParam)->pstVdispProcfsOps->MI_VDISP_IMPL_EnableInputChannel;
    }
    else
    {
        if (u32Val2 != 0)
        {
            return 0;
        }
        pfnEnable = (*g_pstVdispModDbgParam)->pstVdispProcfsOps->MI_VDISP_IMPL_DisableInputChannel;
    }
    (*pfnEnable)((MI_VDISP_DEV)u8DevId, u32Val & 0xff);
    return 0;
}

MI_S32 MI_DEBUG_VDISP_SetChnFreeRunProc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;
    MI_S32 s32Val;
    MI_VDISP_InputChnAttr_t stInputPortAttr;

    CamOsMemset(&stInputPortAttr, 0, sizeof(stInputPortAttr));
    if (argc < 3)
    {
        s32Val = 0x1f;
        DBG_ERR(261, "1.ChnId 2.isFreeRun[0/1]\n");
    }
    else
    {
        u32Val = CamOsStrtoul((char *)argv[1], NULL, 10);
        u32Val2 = CamOsStrtoul((char *)argv[2], NULL, 10);
        u32Val = u32Val & 0xff;
        handle.OnPrintOut(handle, "ChnId(%d), FreeRun(%d)\r\n", u32Val, u32Val2 & 0xff);
        s32Val = (*g_pstVdispModDbgParam)->pstVdispProcfsOps->MI_VDISP_IMPL_GetInputChannelAttr(u8DevId, u32Val, &stInputPortAttr);
        if ((s32Val == 0) && (stInputPortAttr.s32IsFreeRun = u32Val2 & 0xff, s32Val = (*g_pstVdispModDbgParam)->pstVdispProcfsOps->MI_VDISP_IMPL_SetInputChannelAttr(u8DevId, u32Val, &stInputPortAttr), s32Val == 0))
        {
            DBG_INFO(276, "Vdisp set input chn attr dev(%d) chn(%d)\n", u8DevId, u32Val);
            s32Val = 0;
        }
        else
        {
            s32Val = 0;
        }
    }
    return s32Val;
}

MI_S32 MI_DEBUG_VDISP_SetDevPauseProc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    MI_S32 (*pfnStart)(MI_VDISP_DEV);

    if (argc < 2)
    {
        DBG_ERR(294, "1.Pause[0/1]\n");
        return 0x1f;
    }
    u32Val = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32Val = u32Val & 0xff;
    handle.OnPrintOut(handle, "u8DevId(%d), Pause(%d)\r\n", u8DevId, u32Val);
    if (u32Val == 1)
    {
        pfnStart = (*g_pstVdispModDbgParam)->pstVdispProcfsOps->MI_VDISP_IMPL_StartDev;
    }
    else
    {
        if (u32Val != 0)
        {
            return 0;
        }
        pfnStart = (*g_pstVdispModDbgParam)->pstVdispProcfsOps->MI_VDISP_IMPL_StopDev;
    }
    (*pfnStart)(u8DevId);
    return 0;
}

MI_S32 MI_DEBUG_VDISP_DumpIn(MI_VDISP_IMPL_DevRes_t *device, MI_U8 u8DevId, MI_U8 u8ChnId, MI_U8 *u8DirPath, MI_BOOL bStart)
{
    MI_VDISP_IMPL_InputChnRes_t *inputport = &device->astInputChnRes[u8ChnId];
    char szFn[128];
    MI_U64 u64Time;
    CamFsFd fd;

    if (inputport->eChnStatus == E_VDISP_INPUTPORT_UNINIT || inputport->eChnStatus == E_VDISP_INPUTPORT_DISABLED)
    {
        DBG_ERR(327, " input chn [%d] status=[%d] wrong \n", u8ChnId, inputport->eChnStatus);
        return MI_VDISP_ERR_FAIL;
    }
    if (!bStart)
    {
        _MI_VDISP_DEBUG_StopRecord(&inputport->record);
        return MI_SUCCESS;
    }
    u64Time = _MI_VDISP_DEBUG_GetTimeUs();
    CamOsSprintf(szFn, "%s/dump_in_%d_%lld_%dx%d.vdisp", u8DirPath, u8ChnId, u64Time, inputport->pstInputChnAttr.u32OutWidth,
                 inputport->pstInputChnAttr.u32OutHeight);
    if (CamFsOpen(&fd, szFn, CAM_FS_O_RDWR | CAM_FS_O_CREAT | CAM_FS_O_TRUNC, 0644) != CAM_FS_OK)
    {
        DBG_ERR(342, " open file fail \n");
        return MI_VDISP_ERR_FAIL;
    }
    _MI_VDISP_DEBUG_StartRecord(&inputport->record, fd, u8DirPath, inputport->pstInputChnAttr.u32OutWidth, inputport->pstInputChnAttr.u32OutHeight);
    return MI_SUCCESS;
}

MI_S32 MI_DEBUG_VDISP_DumpOut(MI_VDISP_IMPL_DevRes_t *device, MI_U8 u8DevId, MI_U8 u8PortId, MI_U8 *u8DirPath, MI_BOOL bStart)
{
    char szFn[128];
    MI_U64 u64Time;
    CamFsFd fd;

    if (!bStart)
    {
        _MI_VDISP_DEBUG_StopRecord(&device->outputport.record);
        return MI_SUCCESS;
    }
    u64Time = _MI_VDISP_DEBUG_GetTimeUs();
    CamOsSprintf(szFn, "%s/dump_out_%d_%lld_%dx%d.vdisp", u8DirPath, u8PortId, u64Time, device->outputport.attr.u32Width, device->outputport.attr.u32Height);
    if (CamFsOpen(&fd, szFn, CAM_FS_O_RDWR | CAM_FS_O_CREAT | CAM_FS_O_TRUNC, 0644) != CAM_FS_OK)
    {
        DBG_ERR(391, " open file fail \n");
        return MI_VDISP_ERR_FAIL;
    }
    _MI_VDISP_DEBUG_StartRecord(&device->outputport.record, fd, u8DirPath, device->outputport.attr.u32Width, device->outputport.attr.u32Height);
    return MI_SUCCESS;
}

MI_S32 MI_DEBUG_VDISP_DumpInProc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Val;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    MI_U8 *u8DirPath;
    MI_VDISP_IMPL_DevRes_t *device = pUsrData;

    if (argc < 5)
    {
        DBG_ERR(431, "1.u8DevId 2.ChnId 3.DirPath 4.Start/Stop:<1/0>\n");
        s32Val = MI_VDISP_ERR_FAIL;
    }
    else
    {
        u32Val = CamOsStrtoul((char *)argv[1], NULL, 10);
        u32Val2 = CamOsStrtoul((char *)argv[2], NULL, 10);
        u8DirPath = argv[3];
        u32Val3 = CamOsStrtoul((char *)argv[4], NULL, 10);
        CamOsMutexLock(&device->mtx);
        MI_DEBUG_VDISP_DumpIn(device, (MI_U8)u32Val, (MI_U8)u32Val2, u8DirPath, (MI_BOOL)u32Val3);
        CamOsMutexUnlock(&device->mtx);
        s32Val = 0;
    }
    return s32Val;
}

MI_S32 MI_DEBUG_VDISP_DumpOutProc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Val;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    MI_U8 *u8DirPath;
    MI_VDISP_IMPL_DevRes_t *device = pUsrData;

    if (argc < 5)
    {
        DBG_ERR(456, "1.u8DevId 2.PortId 3.DirPath 4.Start/Stop:<1/0>\n");
        s32Val = MI_VDISP_ERR_FAIL;
    }
    else
    {
        u32Val = CamOsStrtoul((char *)argv[1], NULL, 10);
        u32Val2 = CamOsStrtoul((char *)argv[2], NULL, 10);
        u8DirPath = argv[3];
        u32Val3 = CamOsStrtoul((char *)argv[4], NULL, 10);
        CamOsMutexLock(&device->mtx);
        MI_DEBUG_VDISP_DumpOut(device, (MI_U8)u32Val, (MI_U8)u32Val2, u8DirPath, (MI_BOOL)u32Val3);
        CamOsMutexUnlock(&device->mtx);
        s32Val = 0;
    }
    return s32Val;
}

MI_S32 _MI_VDISP_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    int s32Val;
    mi_sys_ModuleDevProcDbgFsCmd_t *pstModuleDevProcDbgFsCmd;
    int s32Val2;
    MI_U8 *pu8Val;
    MI_S32 (*fpCb)(MI_SYS_DEBUG_HANDLE_t, MI_U8, MI_U8, MI_U8 **, void *);
    char *pcVal;

    pstModuleDevProcDbgFsCmd = g_astVdispDbgFsCmds;
    s32Val2 = 0;
    do
    {
        fpCb = pstModuleDevProcDbgFsCmd->fpExecCmd;
        if (fpCb)
        {
            pcVal = pstModuleDevProcDbgFsCmd->pu8Cmd;
            pu8Val = *argv;
            s32Val = CamOsStrlen(pcVal);
            s32Val = CamOsStrncmp((char *)pu8Val, pcVal, s32Val + 1);
            if (s32Val == 0)
            {
                (*fpCb)(handle, u8DevId, argc, argv, pUsrData);
                return 0;
            }
        }
        s32Val2++;
        pstModuleDevProcDbgFsCmd++;
    } while (s32Val2 != 6);
    DBG_ERR(499, "no parsed cmd\n");
    return 0;
}

void MI_DEBUG_VDISP_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pstVdispOps = CamOsMemAlloc(sizeof(*pstVdispOps));

    if (!pstVdispOps)
    {
        DBG_ERR(511, "fail to alloc mem\n");
        return;
    }
    CamOsMemset(pstVdispOps, 0, sizeof(*pstVdispOps));
    pstVdispOps->OnDumpDevAttr       = MI_DEBUG_VDISP_OnDumpDevAttr;
    pstVdispOps->OnDumpChannelAttr   = MI_DEBUG_VDISP_OnDumpChannelAttr;
    pstVdispOps->OnDumpInputPortAttr = MI_DEBUG_VDISP_OnDumpInputPortAttr;
    pstVdispOps->OnDumpOutPortAttr   = MI_DEBUG_VDISP_OnDumpOutPortAttr;
    pstVdispOps->OnExecCmd           = _MI_VDISP_DEBUG_ProcOnExecCmd;
    if (MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_VDISP, pstVdispOps, (void ***)&g_pstVdispModDbgParam) != MI_SUCCESS)
    {
        CamOsMemRelease(pstVdispOps);
        DBG_ERR(538, "sys debug ops register fail\n");
        return;
    }
    CamOsMemRelease(pstVdispOps);
    if (!g_pstVdispModDbgParam)
    {
        CamOsPrintf("vdisp debug param set fail\n");
        return;
    }
    CamOsPrintf("mi vdisp debug init success\n");
}

void MI_DEBUG_VDISP_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_VDISP);
    CamOsPrintf("mi vdisp debug deinit success\n");
}
