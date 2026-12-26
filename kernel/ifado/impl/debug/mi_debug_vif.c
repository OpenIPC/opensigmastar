#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../vif/hal/pub/hal_vif_datatype_pub.h"
#include "../vif/hal/chip/ifado/hal_vif_datatype.h"
#include "../vif/drv/pub/drv_vif_datatype.h"
#include "../vif/mi/mi_vif_impl_datatype.h"
#include "../../interface/include/debug/mi_vif_debug.h"
#include "mi_debug.h"
#include "mi_debug_util.h"
#include "hal_debug.h"

#define VIF_STAT_OUTPUT_NUM 5
#define VIF_DEV_MAX         (MI_VIF_DEV_NUM_MAX - 1)
#define VIF_PORT_MAX        (ARRAY_SIZE(((MI_VIF_IMPL_DevCtlAttr_t *)0)->stPortCtlAttr) - 1)

MI_VIF_IMPL_ModDbgParams_t **g_pstVifModDbgParam;

static const char *const g_apcIntfName[] = {
    [E_MI_VIF_MODE_BT656]              = "BT656",
    [E_MI_VIF_MODE_DIGITAL_CAMERA]     = "DIG_CAM",
    [E_MI_VIF_MODE_BT1120_STANDARD]    = "BT1120_ST",
    [E_MI_VIF_MODE_BT1120_INTERLEAVED] = "BT1120_INTE",
    [E_MI_VIF_MODE_MIPI]               = "MIPI",
    [E_MI_VIF_MODE_LVDS]               = "LVDS",
    [E_MI_VIF_MODE_MAX]                = "MAX",
};

static const char *const g_apcWorkName[] = {
    [E_MI_VIF_WORK_MODE_1MULTIPLEX] = "1MULTIPLEX",
    [E_MI_VIF_WORK_MODE_2MULTIPLEX] = "2MULTIPLEX",
    [E_MI_VIF_WORK_MODE_4MULTIPLEX] = "4MULTIPLEX",
    [E_MI_VIF_WORK_MODE_MAX]        = "MAX",
};

static MI_VIF_IMPL_DevRes_t *_MI_VIF_DEBUG_GetDev(MI_U32 u32Dev)
{
    return &(*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[u32Dev / MI_VIF_DEV_NUM_PER_GROUP].stDevRes[u32Dev % MI_VIF_DEV_NUM_PER_GROUP];
}

static MI_VIF_IMPL_DevCtlAttr_t *_MI_VIF_DEBUG_GetDevCtl(MI_U32 u32Dev)
{
    MI_VIF_IMPL_ModuleCtlAttr_t *pstCtl = (*g_pstVifModDbgParam)->pstVifModRes->pstModuleCtlAttr;

    return &pstCtl->stGroupCtlAttr[u32Dev / MI_VIF_DEV_NUM_PER_GROUP].stDevCtlAttr[u32Dev % MI_VIF_DEV_NUM_PER_GROUP];
}

static MI_S32 _MI_VIF_DEBUG_DumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VIF_IMPL_InputNode_t *pstInput;
    MI_VIF_IMPL_ChnNode_t *pstChn;
    MI_VIF_IMPL_GroupRes_t *pstGroup;
    MI_VIF_IMPL_DevRes_t *pstDev;
    char szPixel[MI_DEBUG_PIXEL_NAME_LEN];
    MI_U32 i;

    handle.OnPrintOut(handle, "\n----------------------------------dump Group Attr--------------------------------------------------\n");
    handle.OnPrintOut(handle, "%9s%6s%6s%11s%9s%5s\n", "Group", "input", "Intf", "Work", "Clkedge", "Hdr");
    for (i = 0; i < MI_VIF_GROUP_NUM_MAX; i++)
    {
        pstGroup = &(*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[i];
        if (pstGroup->bCreate != TRUE)
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH_ENTRY_REVERSE(pstInput, &pstGroup->stDrvInputListHead, stInputListNode)
        {
            handle.OnPrintOut(handle, "%9d", i);
            handle.OnPrintOut(handle, "%6d", pstInput->stDrvInputRes->u32InputId);
            handle.OnPrintOut(handle, "%6s", MI_DEBUG_NAME(g_apcIntfName, pstGroup->stGroupAttr.eIntfMode));
            handle.OnPrintOut(handle, "%11s", MI_DEBUG_NAME(g_apcWorkName, pstGroup->stGroupAttr.eWorkMode));
            handle.OnPrintOut(handle, "%9d", pstGroup->stGroupAttr.eClkEdge);
            handle.OnPrintOut(handle, "%5d\n", pstGroup->stGroupAttr.eHDRType);
        }
    }
    handle.OnPrintOut(handle, "\n----------------------------------dump Dev Attr--------------------------------------------------\n");
    handle.OnPrintOut(handle, "%5s%5s%7s%8s%8s%7s%21s%12s%8s\n", "Dev", "Chn", "FsCnt", "FsInt", "Active", "FdCnt", "incrop", "infmt", "capsel");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev = _MI_VIF_DEBUG_GetDev(i);
        if (!pstDev->bEnable)
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH_ENTRY_REVERSE(pstChn, &pstDev->stDrvChnListHead, stChnListNode)
        {
            MI_DEBUG_PixelName(pstDev->stDevAttr.eInputPixel, szPixel);
            handle.OnPrintOut(handle, "%5d", i);
            handle.OnPrintOut(handle, "%5d", pstChn->stDrvChnRes->u32ChnId);
            handle.OnPrintOut(handle, "%7d", pstChn->stDrvChnRes->u32FramestartNum);
            handle.OnPrintOut(handle, "%8d", pstChn->stDrvChnRes->u32FSInterval);
            handle.OnPrintOut(handle, "%8d", pstChn->stDrvChnRes->u32FrameActive);
            handle.OnPrintOut(handle, "%7d", pstChn->stDrvChnRes->u32FramedoneNum);
            handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstDev->stDevAttr.stInputRect.u16X, pstDev->stDevAttr.stInputRect.u16Y, pstDev->stDevAttr.stInputRect.u16Width, pstDev->stDevAttr.stInputRect.u16Height);
            handle.OnPrintOut(handle, "%12s", szPixel);
            handle.OnPrintOut(handle, "%8d\n", pstDev->stDevAttr.eField);
        }
    }
    handle.OnPrintOut(handle, "%5s%10s%8s%8s%10s%9s%9s\n", "Dev", "AsyncCnt", "EnqCnt", "BarCnt", "CheckCnt", "DequCnt", "DropCnt");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev = _MI_VIF_DEBUG_GetDev(i);
        if (!pstDev->bEnable)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d", i);
        handle.OnPrintOut(handle, "%10d", pstDev->u32AsyncOutPutTaskCnt);
        handle.OnPrintOut(handle, "%8d", pstDev->u32EnqueCnt);
        handle.OnPrintOut(handle, "%8d", pstDev->u32BarrierCnt);
        handle.OnPrintOut(handle, "%10d", pstDev->u32CheckCnt);
        handle.OnPrintOut(handle, "%9d", pstDev->u32DequeCnt);
        handle.OnPrintOut(handle, "%9d\n", pstDev->u32DropTaskCnt);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_DEBUG_DumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VIF_IMPL_OutputNode_t *pstOutput;
    MI_VIF_IMPL_DevRes_t *pstDev;
    MI_VIF_IMPL_PortRes_t *pstPort;
    MI_VIF_IMPL_PortCtlAttr_t *pstCtl;
    DRV_VIF_OutputStat_t stStat;
    char szPixel[MI_DEBUG_PIXEL_NAME_LEN];
    MI_U32 u32OutputId;
    MI_U32 i;

    handle.OnPrintOut(handle, "\n-------------------------------------dump outport attr-----------------------------------------------\n");
    handle.OnPrintOut(handle, "%5s%6s%8s%8s%8s%8s%10s%7s%7s\n", "Dev", "Port", "Ouptput", "FsNum", "FsInt", "LCNum", "DoneNum", "Dvcnt", "Oscnt");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev = _MI_VIF_DEBUG_GetDev(i);
        if (pstDev->stPortRes[0].bEnable != TRUE)
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH_ENTRY_REVERSE(pstOutput, &pstDev->stPortRes[0].stDrvOutputListHead, stOutputListNode)
        {
            handle.OnPrintOut(handle, "%5d%6d%8d", pstDev->u8DevId, 0, pstOutput->stDrvOutputRes->u32OutputId);
            handle.OnPrintOut(handle, "%8d", pstOutput->stDrvOutputRes->u32EventCnt[0]);
            handle.OnPrintOut(handle, "%8d", pstOutput->stDrvOutputRes->u32FSInterval);
            handle.OnPrintOut(handle, "%8d", pstOutput->stDrvOutputRes->u32EventCnt[2]);
            handle.OnPrintOut(handle, "%10d", pstOutput->stDrvOutputRes->u32EventCnt[1]);
            handle.OnPrintOut(handle, "%7d", pstOutput->stDrvOutputRes->u32EventCnt[4]);
            handle.OnPrintOut(handle, "%7d", pstOutput->stDrvOutputRes->u32EventCnt[3]);
            handle.OnPrintOut(handle, "\n");
        }
    }
    handle.OnPrintOut(handle, "\n%5s%6s%15s%11s%10s%6s%5s%6s%15s%10s%10s%11s%14s%5s\n", "Dev", "Port", "Cap_size", "Dest_size", "Fmt", "Rate", "CRC", "Atom", "MetaInfo", "OutCount", "Addr0Cnt", "FailCount", "EnqFailCount", "Fps");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev = _MI_VIF_DEBUG_GetDev(i);
        pstCtl = &(*g_pstVifModDbgParam)->pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[i / 4].stDevCtlAttr[i % 4].stPortCtlAttr[0];
        pstPort = &pstDev->stPortRes[0];
        if (pstPort->bEnable != TRUE)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d%6d", pstDev->u8DevId, 0);
        handle.OnPrintOut(handle, "(%u,%u,%4u,%4u)", pstPort->stOutputPortAttr.stCapRect.u16X, pstPort->stOutputPortAttr.stCapRect.u16Y, pstPort->stOutputPortAttr.stCapRect.u16Width, pstPort->stOutputPortAttr.stCapRect.u16Height);
        handle.OnPrintOut(handle, "(%4u,%4u)", pstPort->stOutputPortAttr.stDestSize.u16Width, pstPort->stOutputPortAttr.stDestSize.u16Height);
        MI_DEBUG_PixelName(pstPort->stOutputPortAttr.ePixFormat, szPixel);
        handle.OnPrintOut(handle, "%10s", szPixel);
        handle.OnPrintOut(handle, "%6d", pstPort->stOutputPortAttr.eFrameRate);
        handle.OnPrintOut(handle, "%5d", pstCtl->bCrcEnable);
        handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstPort->stAtomTask));
        handle.OnPrintOut(handle, "%15llx", pstPort->u64MetaInfo);
        handle.OnPrintOut(handle, "%10u", pstPort->stPortDbgInfo.u32FinishCnt);
        handle.OnPrintOut(handle, "%10llu", pstPort->u64Addr0Cnt);
        handle.OnPrintOut(handle, "%11u", pstPort->stPortDbgInfo.u32GetFailCount);
        handle.OnPrintOut(handle, "%14u", pstPort->stPortDbgInfo.u32EnqFailCount);
        handle.OnPrintOut(handle, "%6d.%02d\n", pstPort->stPortDbgInfo.u16PortFps, pstPort->stPortDbgInfo.u16FloatFps);
    }
    handle.OnPrintOut(handle, "\n%5s%6s%6s%12s%12s%12s%11s%11s\n", "Dev", "Port", "Output", "Recv_size", "Out_size", "SubOut_size", "FifoDepth", "WInactive");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev = _MI_VIF_DEBUG_GetDev(i);
        pstPort = &pstDev->stPortRes[0];
        if (CAM_OS_LIST_EMPTY(&pstPort->stDrvOutputListHead))
        {
            continue;
        }
        pstOutput = CAM_OS_LIST_FIRST_ENTRY(&pstPort->stDrvOutputListHead, MI_VIF_IMPL_OutputNode_t, stOutputListNode);
        if (!pstOutput || !pstOutput->stDrvOutputRes || pstPort->bEnable != TRUE)
        {
            continue;
        }
        CamOsMemset(&stStat, 0, sizeof(stStat));
        u32OutputId = pstOutput->stDrvOutputRes->u32OutputId;
        if (u32OutputId >= VIF_STAT_OUTPUT_NUM)
        {
            continue;
        }
        if (!(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_PortStatQuery)
        {
            DBG_ERR(381, "GET_VIF_CallBack()->OnVIF_DRVCFG_PortStatQuery has not been registered\n");
            return E_MI_ERR_FAILED;
        }
        (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_PortStatQuery(u32OutputId, 0, &stStat);
        handle.OnPrintOut(handle, "%5d%6d%6d", pstDev->u8DevId, 0, pstOutput->stDrvOutputRes->u32OutputId);
        handle.OnPrintOut(handle, "(%4u,%4u) ", stStat.nReceiveWidth, stStat.nReceiveHeight);
        handle.OnPrintOut(handle, "(%4u,%4u) ", stStat.nOutputWidth, stStat.nOutputHeight);
        handle.OnPrintOut(handle, "(%4u,%4u) ", stStat.nSubOutputWidth, stStat.nSubOutputHeight);
        handle.OnPrintOut(handle, "%11u", stStat.u8WdmaActive);
        handle.OnPrintOut(handle, "%11u", stStat.u8ValidCnt);
        handle.OnPrintOut(handle, "\n");
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_DEBUG_DumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VIF_IMPL_OutputNode_t *pstOutput;
    MI_VIF_IMPL_DevRes_t *pstDev;
    MI_U32 i;

    handle.OnPrintOut(handle, "\n-------------------------------------dump channel attr-----------------------------------------------\n");
    handle.OnPrintOut(handle, "%6s%6s%6s%8s%5s%21s%11s%7s%10s\n", "Dev", "Port", "Chn", "Output", "Hdn", "crop", "Dest", "Pixel", "Compress");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev = _MI_VIF_DEBUG_GetDev(i);
        if (pstDev->stPortRes[0].bEnable != TRUE)
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH_ENTRY_REVERSE(pstOutput, &pstDev->stPortRes[0].stDrvOutputListHead, stOutputListNode)
        {
            handle.OnPrintOut(handle, "%6d", i);
            handle.OnPrintOut(handle, "%6d", 0);
            handle.OnPrintOut(handle, "%6d", pstOutput->stDrvOutputRes->u32BindChnId);
            handle.OnPrintOut(handle, "%8d", pstOutput->stDrvOutputRes->u32OutputId);
            handle.OnPrintOut(handle, "%5d", pstDev->stDevAttr.bEnH2T1PMode);
            handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstDev->stDevAttr.stInputRect.u16X, pstDev->stDevAttr.stInputRect.u16Y, pstDev->stDevAttr.stInputRect.u16Width, pstDev->stDevAttr.stInputRect.u16Height);
            handle.OnPrintOut(handle, "(%4dx%4d)", pstOutput->stDrvOutputRes->stOuputCfg.win.out_rect.u16Width, pstOutput->stDrvOutputRes->stOuputCfg.win.out_rect.u16Height);
            handle.OnPrintOut(handle, "%7d", pstOutput->stDrvOutputRes->stOuputCfg.win.out_pix_format);
            handle.OnPrintOut(handle, "%10d\n", pstOutput->stDrvOutputRes->stOuputCfg.compress_mode);
        }
    }
    return MI_SUCCESS;
}

static MI_VIF_IMPL_DevRes_t *_MI_VIF_DEBUG_ArgDev(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32Dev)
{
    MI_VIF_IMPL_DevRes_t *pstDev = _MI_VIF_DEBUG_GetDev(u32Dev);

    if (!pstDev->bEnable)
    {
        handle.OnPrintOut(handle, "Dev %d is not enabled\n", u32Dev);
        return NULL;
    }
    return pstDev;
}

static MI_S32 _MI_VIF_DEBUG_CmdDump(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {VIF_DEV_MAX, VIF_PORT_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_VIF_IMPL_PortDbgInfo_t *pstDbg;
    MI_U32 u32OnlyDrop = 0;
    MI_U32 u32Cnt      = 1;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val)
        || (argc > 4 && !MI_DEBUG_ParseNum((char *)argv[4], U32_MAX, &u32Cnt))
        || (argc > 5 && !MI_DEBUG_ParseNum((char *)argv[5], 1, &u32OnlyDrop)))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }
    pstDbg = &_MI_VIF_DEBUG_GetDev(au32Val[0])->stPortRes[au32Val[1]].stPortDbgInfo;
    if (!MI_DEBUG_CopyPath((char *)pstDbg->s8DumpPath, sizeof(pstDbg->s8DumpPath), (char *)argv[3]))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }
    pstDbg->bOnlyDumpDropFrame = u32OnlyDrop;
    pstDbg->u32DumpCnt         = u32Cnt;
    handle.OnPrintOut(handle, "dump dev%d port%d path:%s cnt:%d DumpDrop:%d\n", au32Val[0], au32Val[1], pstDbg->s8DumpPath, u32Cnt, u32OnlyDrop);
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_DEBUG_CmdInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {VIF_DEV_MAX, VIF_PORT_MAX, U16_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }
    _MI_VIF_DEBUG_GetDev(au32Val[0])->stPortRes[au32Val[1]].u16InitAtom = au32Val[2];
    handle.OnPrintOut(handle, "Dev %d,port%d initatom %d \n", au32Val[0], au32Val[1], au32Val[2]);
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_DEBUG_CmdEraseBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {VIF_DEV_MAX, VIF_PORT_MAX, 1};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }
    _MI_VIF_DEBUG_GetDev(au32Val[0])->stPortRes[au32Val[1]].stPortDbgInfo.bEraseBuffer = au32Val[2];
    handle.OnPrintOut(handle, "Dev %d,port%d EraseBuffer %d \n", au32Val[0], au32Val[1], au32Val[2]);
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_DEBUG_CmdDevMask(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {VIF_DEV_MAX, 1};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_VIF_IMPL_DevRes_t *pstDev;
    MI_S32 s32Ret;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }
    pstDev = _MI_VIF_DEBUG_ArgDev(handle, au32Val[0]);
    if (!pstDev)
    {
        return MI_ERR_VIF_INVALID_DEVID;
    }
    if (!au32Val[1])
    {
        pstDev->bNeedVifUnmask = TRUE;
    }
    s32Ret = (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_InputStream(au32Val[0], !au32Val[1], TRUE);
    handle.OnPrintOut(handle, "Dev %d, set mask %d, ret 0x%x\n", au32Val[0], au32Val[1], s32Ret);
    return s32Ret;
}

static MI_S32 _MI_VIF_DEBUG_CmdEnablePort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {VIF_DEV_MAX, VIF_PORT_MAX, 1};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_VIF_IMPL_ProcfsOps_t *pstOps = (*g_pstVifModDbgParam)->pstVifProcfsOps;
    MI_S32 s32Ret;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }
    s32Ret = au32Val[2] ? pstOps->OnVIF_IMPL_EnableOutputPort(au32Val[0], au32Val[1]) : pstOps->OnVIF_IMPL_DisableOutputPort(au32Val[0], au32Val[1]);
    handle.OnPrintOut(handle, "Dev %d,port %d set ben %d, ret 0x%x\n", au32Val[0], au32Val[1], au32Val[2], s32Ret);
    return s32Ret;
}

static MI_S32 _MI_VIF_DEBUG_CmdCfgPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {
        VIF_DEV_MAX, VIF_PORT_MAX, U16_MAX, U16_MAX, U16_MAX, U16_MAX, U16_MAX, U16_MAX, E_MI_SYS_PIXEL_FRAME_FORMAT_MAX - 1,
        E_MI_SYS_COMPRESS_MODE_BUTT - 1};
    MI_VIF_IMPL_ProcfsOps_t *pstOps = (*g_pstVifModDbgParam)->pstVifProcfsOps;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_VIF_OutputPortAttr_t stAttr;
    MI_S32 s32Ret;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }
    CamOsMemset(&stAttr, 0, sizeof(stAttr));
    stAttr.stCapRect.u16X       = au32Val[2];
    stAttr.stCapRect.u16Y       = au32Val[3];
    stAttr.stCapRect.u16Width   = au32Val[4];
    stAttr.stCapRect.u16Height  = au32Val[5];
    stAttr.stDestSize.u16Width  = au32Val[6];
    stAttr.stDestSize.u16Height = au32Val[7];
    stAttr.ePixFormat           = au32Val[8];
    stAttr.eCompressMode        = au32Val[9];
    handle.OnPrintOut(handle, "Dev %d,port %d crop(%d,%d,%d,%d),dest(%d,%d) pixel %d compress %d\n", au32Val[0], au32Val[1], au32Val[2],
                      au32Val[3], au32Val[4], au32Val[5], au32Val[6], au32Val[7], au32Val[8], au32Val[9]);
    s32Ret = pstOps->OnVIF_IMPL_DisableOutputPort(au32Val[0], au32Val[1]);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = pstOps->OnVIF_IMPL_SetOutputPortAttr(au32Val[0], au32Val[1], &stAttr);
    }
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = pstOps->OnVIF_IMPL_EnableOutputPort(au32Val[0], au32Val[1]);
    }
    if (s32Ret)
    {
        handle.OnPrintOut(handle, "cfgport failed, ret 0x%x\n", s32Ret);
    }
    return s32Ret;
}

static MI_S32 _MI_VIF_DEBUG_CmdResetHw(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {VIF_DEV_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_VIF_IMPL_ProcfsOps_t *pstOps = (*g_pstVifModDbgParam)->pstVifProcfsOps;
    MI_VIF_IMPL_DevRes_t *pstDev;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }
    pstDev = _MI_VIF_DEBUG_ArgDev(handle, au32Val[0]);
    if (!pstDev)
    {
        return MI_ERR_VIF_INVALID_DEVID;
    }
    handle.OnPrintOut(handle, "Dev %d, reset\n", au32Val[0]);
    pstOps->OnVIF_IMPL_LockDev(pstDev);
    pstOps->OnVIF_DEBUG_HWReset(au32Val[0]);
    pstOps->OnVIF_IMPL_UnLockDev(pstDev);
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_DEBUG_CmdFpsTh(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {VIF_DEV_MAX, VIF_PORT_MAX, U16_MAX, U16_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_VIF_IMPL_PortDbgInfo_t *pstDbg;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }
    pstDbg                = &_MI_VIF_DEBUG_GetDev(au32Val[0])->stPortRes[au32Val[1]].stPortDbgInfo;
    pstDbg->u16FpsTh      = au32Val[2];
    pstDbg->u16FpsFloatTh = au32Val[3];
    handle.OnPrintOut(handle, "Dev %d, port %d set FpsTh %u FpsFloatTh %u\n", au32Val[0], au32Val[1], au32Val[2], au32Val[3]);
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_DEBUG_CmdPtsTh(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {VIF_DEV_MAX, VIF_PORT_MAX, U32_MAX, U32_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_VIF_IMPL_PortDbgInfo_t *pstDbg;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }
    pstDbg                      = &_MI_VIF_DEBUG_GetDev(au32Val[0])->stPortRes[au32Val[1]].stPortDbgInfo;
    pstDbg->u64PtsIntervalMinUs = au32Val[2];
    pstDbg->u64PtsIntervalMaxUs = au32Val[3];
    handle.OnPrintOut(handle, "Dev %d, port %d set pts max %u, min %u \n", au32Val[0], au32Val[1], au32Val[3], au32Val[2]);
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_DEBUG_CmdCrc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {VIF_DEV_MAX, VIF_PORT_MAX, 1};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }
    _MI_VIF_DEBUG_GetDevCtl(au32Val[0])->stPortCtlAttr[au32Val[1]].bCrcEnable = au32Val[2];
    handle.OnPrintOut(handle, "Dev %d, port %d, set CRC enable %d \n", au32Val[0], au32Val[1], au32Val[2]);
    return MI_SUCCESS;
}

static void _MI_VIF_DEBUG_StreamGroup(MI_U32 u32Group, MI_BOOL bOn)
{
    MI_VIF_IMPL_DevRes_t *pstDev;
    MI_U32 u32Dev;
    MI_U32 i;

    for (i = 0; i < MI_VIF_DEV_NUM_PER_GROUP; i++)
    {
        u32Dev = u32Group * MI_VIF_DEV_NUM_PER_GROUP + i;
        pstDev = _MI_VIF_DEBUG_GetDev(u32Dev);
        if (pstDev->bEnable != TRUE)
        {
            continue;
        }
        if (bOn)
        {
            pstDev->bNeedVifUnmask = TRUE;
        }
        (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_InputStream(u32Dev, bOn, TRUE);
    }
}

static MI_S32 _MI_VIF_DEBUG_CmdPatGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {MI_VIF_GROUP_NUM_MAX - 1, U16_MAX, U16_MAX, U8_MAX, U8_MAX, U8_MAX, 1, 1};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_VIF_IMPL_ModuleCtlAttr_t *pstCtl = (*g_pstVifModDbgParam)->pstVifModRes->pstModuleCtlAttr;
    DRV_VIF_PatGenCfg_t stPatGen;
    MI_U32 u32Group;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }
    CamOsMemset(&stPatGen, 0, sizeof(stPatGen));
    u32Group                  = au32Val[0];
    stPatGen.nWidth           = au32Val[1];
    stPatGen.nHeight          = au32Val[2];
    stPatGen.nFps             = au32Val[3];
    stPatGen.eInputFmt        = au32Val[4];
    stPatGen.nChn             = au32Val[5];
    stPatGen.nFieldModeEnable = au32Val[6];
    stPatGen.nEnable          = au32Val[7];
    handle.OnPrintOut(handle, "Group %d, pattern wxh(%u %u) fps:%u, fmt:%u, chn:%u, fieldmode:%u, nEnable:%d \n", u32Group, au32Val[1],
                      au32Val[2], au32Val[3], au32Val[4], au32Val[5], au32Val[6], au32Val[7]);
    CamOsMemcpy(&pstCtl->stGroupCtlAttr[u32Group].stOrigVifPatGen, &stPatGen, sizeof(stPatGen));
    _MI_VIF_DEBUG_StreamGroup(u32Group, FALSE);
    (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_PatGen(u32Group);
    _MI_VIF_DEBUG_StreamGroup(u32Group, TRUE);
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_DEBUG_CmdDataGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {MI_VIF_GROUP_NUM_MAX - 1, 1};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }
    handle.OnPrintOut(handle, "Group %d, datagen bEn %d \n", au32Val[0], au32Val[1]);
    (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_Datagen(au32Val[0], au32Val[1]);
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_DEBUG_CmdDebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {VIF_DEV_MAX, U32_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }
    _MI_VIF_DEBUG_GetDevCtl(au32Val[0])->u32DevDebugLevel = au32Val[1];
    handle.OnPrintOut(handle, "Dev %u, set debuglv %u \n", au32Val[0], au32Val[1]);
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_DEBUG_CmdChangeBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {VIF_DEV_MAX, VIF_PORT_MAX, U32_MAX, 1, E_MI_VIF_MODE_CONSTANT_VFC};
    MI_VIF_IMPL_ProcfsOps_t *pstOps = (*g_pstVifModDbgParam)->pstVifProcfsOps;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)] = {0};
    MI_U32 u32Num                   = min_t(MI_U32, argc - 1, ARRAY_SIZE(au32Max));
    MI_VIF_IMPL_DevRes_t *pstDev;

    if (!MI_DEBUG_ParseNums(&argv[1], u32Num, au32Max, au32Val))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }
    pstDev = _MI_VIF_DEBUG_ArgDev(handle, au32Val[0]);
    if (!pstDev)
    {
        return MI_ERR_VIF_INVALID_DEVID;
    }
    if (u32Num == ARRAY_SIZE(au32Max))
    {
        _MI_VIF_DEBUG_GetDevCtl(au32Val[0])->stPortCtlAttr[au32Val[1]].u8ChangeBufMode = au32Val[4];
    }
    pstOps->OnVIF_IMPL_LockDev(pstDev);
    pstDev->stPortRes[au32Val[1]].stPortDbgInfo.u32ChangeBufCnt = au32Val[2];
    if (au32Val[3])
    {
        pstDev->stPortRes[au32Val[1]].stPortDbgInfo.u32DumpCnt = au32Val[2];
    }
    pstOps->OnVIF_IMPL_UnLockDev(pstDev);
    handle.OnPrintOut(handle, "Dev %d, Port %d, set Change buf cnt:%u dump:%u mode:%u\n", au32Val[0], au32Val[1], au32Val[2], au32Val[3],
                      au32Val[4]);
    return MI_SUCCESS;
}

static const MI_DEBUG_Cmd_t g_astVifCmd[] = {
    {"dump", "[devid portid /path cnt DumpDrop]", 3, _MI_VIF_DEBUG_CmdDump},
    {"initatom", "[devid portid InitAtom]", 3, _MI_VIF_DEBUG_CmdInitAtom},
    {"erasebuffer", "[devid portid bEraseBuffer]", 3, _MI_VIF_DEBUG_CmdEraseBuffer},
    {"devmask", "[devid bMask]", 2, _MI_VIF_DEBUG_CmdDevMask},
    {"enport", "[devid portid bEn]", 3, _MI_VIF_DEBUG_CmdEnablePort},
    {"cfgport", "[devid portid crop(x y width height) dest(width height) pixel compress]", 10, _MI_VIF_DEBUG_CmdCfgPort},
    {"resethw", "[devid]", 1, _MI_VIF_DEBUG_CmdResetHw},
    {"fpsth", "[devid portid FpsTh FpsFloatTh]", 4, _MI_VIF_DEBUG_CmdFpsTh},
    {"ptsth", "[devid portid ptsmin ptsmax]", 4, _MI_VIF_DEBUG_CmdPtsTh},
    {"crc", "[devid portid enable]", 3, _MI_VIF_DEBUG_CmdCrc},
    {"patgen", "[groupid w h fps fmt chn fieldEn En]", 8, _MI_VIF_DEBUG_CmdPatGen},
    {"datagen", "[groupid En]", 2, _MI_VIF_DEBUG_CmdDataGen},
    {"debuglv", "[devid level] buffer(1), check_loop(2), check_isr(4), check_flow(8), check_latency(0x80)", 2, _MI_VIF_DEBUG_CmdDebugLv},
    {"changebuf", "[devid portid changecnt (bdump mode)] once(0), once_vfs_pps(1), constant(2), constant_vfs_pps(3)", 3,
     _MI_VIF_DEBUG_CmdChangeBuf},
};

static MI_S32 _MI_VIF_DEBUG_ExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return MI_DEBUG_RunCmd(g_astVifCmd, ARRAY_SIZE(g_astVifCmd), handle, u8DevId, argc, argv, pUsrData);
}

static const mi_sys_ModuleDevProcfsOps_t g_stVifOps = {
    .OnDumpDevAttr     = _MI_VIF_DEBUG_DumpDevAttr,
    .OnDumpChannelAttr = _MI_VIF_DEBUG_DumpChannelAttr,
    .OnDumpOutPortAttr = _MI_VIF_DEBUG_DumpOutPortAttr,
    .OnExecCmd         = _MI_VIF_DEBUG_ExecCmd,
    .OnDbgHalInit      = HalVifProcInit,
    .OnDbgHalDeInit    = HalVifProcDeInit,
};

void MI_DEBUG_VIF_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_VIF, "vif", &g_stVifOps, (void ***)&g_pstVifModDbgParam);
}

void MI_DEBUG_VIF_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_VIF);
}
