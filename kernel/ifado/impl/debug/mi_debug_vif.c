#include "../vif/mi/mi_vif_impl_datatype.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "mi_debug_sys_proc.h"

static MI_VIF_IMPL_ModDbgParams_t **g_pstVifModDbgParam;

static const char *const g_apszIntfMode[] = {"BT656", "DIG_CAM", "BT1120_ST", "BT1120_INTE", "MIPI", "LVDS", "MAX"};

static const char *const g_apszWorkMode[] = {"1MULTIPLEX", "2MULTIPLEX", "4MULTIPLEX", "MAX"};

static MI_VIF_IMPL_DevRes_t *MI_VIF_DEBUG_GetDev(MI_U32 u32Dev)
{
    MI_VIF_IMPL_ModRes_t *pstModRes = (*g_pstVifModDbgParam)->pstVifModRes;

    return &pstModRes->stGroupRes[u32Dev / MI_VIF_DEV_NUM_PER_GROUP].stDevRes[u32Dev % MI_VIF_DEV_NUM_PER_GROUP];
}

static MI_S32 MI_VIF_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VIF_IMPL_ModRes_t *    pstModRes = (*g_pstVifModDbgParam)->pstVifModRes;
    MI_VIF_IMPL_GroupRes_t *  pstGroup;
    MI_VIF_IMPL_DevRes_t *    pstDev;
    MI_VIF_IMPL_InputNode_t * pstInput;
    MI_VIF_IMPL_ChnNode_t *   pstChn;
    MI_VIF_DrvChnRes_t *      pstChnRes;
    MI_SYS_WindowRect_t *     pstRect;
    struct CamOsListHead_t *  pstNode;
    char                      szPixel[24];
    MI_U32                    i;

    DBG_OUT("\n----------------------------------dump Group Attr--------------------------------------------------\n");
    DBG_OUT("%9s%6s%6s%11s%9s%5s\n", "Group", "input", "Intf", "Work", "Clkedge", "Hdr");
    for (i = 0; i < MI_VIF_GROUP_NUM_MAX; i++)
    {
        pstGroup = &pstModRes->stGroupRes[i];
        if (pstGroup->bCreate != TRUE)
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH(pstNode, &pstGroup->stDrvInputListHead)
        {
            pstInput = CAM_OS_LIST_ENTRY(pstNode, MI_VIF_IMPL_InputNode_t, stInputListNode);
            DBG_OUT("%9d%6d%6s%11s%9d%5d\n", i, pstInput->stDrvInputRes->u32InputId,
                    DBG_NAME(g_apszIntfMode, pstGroup->stGroupAttr.eIntfMode),
                    DBG_NAME(g_apszWorkMode, pstGroup->stGroupAttr.eWorkMode), pstGroup->stGroupAttr.eClkEdge,
                    pstGroup->stGroupAttr.eHDRType);
        }
    }

    DBG_OUT("\n----------------------------------dump Dev Attr--------------------------------------------------\n");
    DBG_OUT("%5s%5s%7s%8s%8s%7s%21s%12s%8s\n", "Dev", "Chn", "FsCnt", "FsInt", "Active", "FdCnt", "incrop", "infmt",
            "capsel");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev = MI_VIF_DEBUG_GetDev(i);
        if (!pstDev->bEnable)
        {
            continue;
        }
        pstRect = &pstDev->stDevAttr.stInputRect;
        CAM_OS_LIST_FOR_EACH_PREV(pstNode, &pstDev->stDrvChnListHead)
        {
            pstChn    = CAM_OS_LIST_ENTRY(pstNode, MI_VIF_IMPL_ChnNode_t, stChnListNode);
            pstChnRes = pstChn->stDrvChnRes;
            DBG_OUT("%5d%5d%7d%8d%8d%7d(%4d,%4d,%4d,%4d)%12s%8d\n", i, pstChnRes->u32ChnId, pstChnRes->u32FramestartNum,
                    pstChnRes->u32FSInterval, pstChnRes->u32FrameActive, pstChnRes->u32FramedoneNum, pstRect->u16X,
                    pstRect->u16Y, pstRect->u16Width, pstRect->u16Height,
                    MI_SYS_Proc_PixelName(pstDev->stDevAttr.eInputPixel, szPixel, sizeof(szPixel)),
                    pstDev->stDevAttr.eField);
        }
    }

    DBG_OUT("%5s%10s%8s%8s%10s%9s%9s\n", "Dev", "AsyncCnt", "EnqCnt", "BarCnt", "CheckCnt", "DequCnt", "DropCnt");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev = MI_VIF_DEBUG_GetDev(i);
        if (pstDev->bEnable)
        {
            DBG_OUT("%5d%10d%8d%8d%10d%9d%9d\n", i, pstDev->u32AsyncOutPutTaskCnt, pstDev->u32EnqueCnt,
                    pstDev->u32BarrierCnt, pstDev->u32CheckCnt, pstDev->u32DequeCnt, pstDev->u32DropTaskCnt);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 MI_VIF_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *   pstDev;
    MI_VIF_DrvOutputRes_t *  pstOutput;
    MI_SYS_WindowRect_t *    pstRect;
    struct CamOsListHead_t * pstNode;
    MI_U32                   i;

    DBG_OUT(
        "\n-------------------------------------dump channel attr-----------------------------------------------\n");
    DBG_OUT("%6s%6s%6s%8s%5s%21s%11s%7s%10s\n", "Dev", "Port", "Chn", "Output", "Hdn", "crop", "Dest", "Pixel",
            "Compress");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev = MI_VIF_DEBUG_GetDev(i);
        if (pstDev->stPortRes[0].bEnable != TRUE)
        {
            continue;
        }
        pstRect = &pstDev->stDevAttr.stInputRect;
        CAM_OS_LIST_FOR_EACH_PREV(pstNode, &pstDev->stPortRes[0].stDrvOutputListHead)
        {
            pstOutput = CAM_OS_LIST_ENTRY(pstNode, MI_VIF_IMPL_OutputNode_t, stOutputListNode)->stDrvOutputRes;
            DBG_OUT("%6d%6d%6d%8d%5d(%4d,%4d,%4d,%4d)(%4dx%4d)%7d%10d\n", i, 0, pstOutput->u32BindChnId,
                    pstOutput->u32OutputId, pstDev->stDevAttr.bEnH2T1PMode, pstRect->u16X, pstRect->u16Y,
                    pstRect->u16Width, pstRect->u16Height, pstOutput->stOuputCfg.win.out_rect.u16Width,
                    pstOutput->stOuputCfg.win.out_rect.u16Height, pstOutput->stOuputCfg.win.out_pix_format,
                    pstOutput->stOuputCfg.compress_mode);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 MI_VIF_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VIF_IMPL_ModuleCtlAttr_t *pstCtl = (*g_pstVifModDbgParam)->pstVifModRes->pstModuleCtlAttr;
    MI_VIF_IMPL_ProcfsOps_t *    pstOps = (*g_pstVifModDbgParam)->pstVifProcfsOps;
    MI_VIF_IMPL_PortDbgInfo_t *  pstDbg;
    MI_VIF_OutputPortAttr_t *    pstAttr;
    MI_VIF_IMPL_DevRes_t *       pstDev;
    MI_VIF_IMPL_PortRes_t *      pstPort;
    MI_VIF_DrvOutputRes_t *      pstOutput;
    DRV_VIF_OutputStat_t         stStat;
    struct CamOsListHead_t *     pstNode;
    char                         szPixel[24];
    MI_U32                       i;

    DBG_OUT(
        "\n-------------------------------------dump outport attr-----------------------------------------------\n");
    DBG_OUT("%5s%6s%8s%8s%8s%8s%10s%7s%7s\n", "Dev", "Port", "Ouptput", "FsNum", "FsInt", "LCNum", "DoneNum", "Dvcnt",
            "Oscnt");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev  = MI_VIF_DEBUG_GetDev(i);
        pstPort = &pstDev->stPortRes[0];
        if (pstPort->bEnable != TRUE)
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH_PREV(pstNode, &pstPort->stDrvOutputListHead)
        {
            pstOutput = CAM_OS_LIST_ENTRY(pstNode, MI_VIF_IMPL_OutputNode_t, stOutputListNode)->stDrvOutputRes;
            DBG_OUT("%5d%6d%8d%8d%8d%8d%10d%7d%7d\n", pstDev->u8DevId, 0, pstOutput->u32OutputId,
                    pstOutput->u32EventCnt[0], pstOutput->u32FSInterval, pstOutput->u32EventCnt[2],
                    pstOutput->u32EventCnt[1], pstOutput->u32EventCnt[4], pstOutput->u32EventCnt[3]);
        }
    }

    DBG_OUT("\n%5s%6s%15s%11s%10s%6s%5s%6s%15s%10s%10s%11s%14s%5s\n", "Dev", "Port", "Cap_size", "Dest_size", "Fmt",
            "Rate", "CRC", "Atom", "MetaInfo", "OutCount", "Addr0Cnt", "FailCount", "EnqFailCount", "Fps");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev  = MI_VIF_DEBUG_GetDev(i);
        pstPort = &pstDev->stPortRes[0];
        if (pstPort->bEnable != TRUE)
        {
            continue;
        }
        pstAttr = &pstPort->stOutputPortAttr;
        pstDbg  = &pstPort->stPortDbgInfo;
        DBG_OUT("%5d%6d(%u,%u,%4u,%4u)(%4u,%4u)%10s%6d%5d%6d%15llx%10u%10llu%11u%14u%6d.%02d\n", pstDev->u8DevId, 0,
                pstAttr->stCapRect.u16X, pstAttr->stCapRect.u16Y, pstAttr->stCapRect.u16Width,
                pstAttr->stCapRect.u16Height, pstAttr->stDestSize.u16Width, pstAttr->stDestSize.u16Height,
                MI_SYS_Proc_PixelName(pstAttr->ePixFormat, szPixel, sizeof(szPixel)), pstAttr->eFrameRate,
                pstCtl->stGroupCtlAttr[i / MI_VIF_DEV_NUM_PER_GROUP]
                    .stDevCtlAttr[i % MI_VIF_DEV_NUM_PER_GROUP]
                    .stPortCtlAttr[0]
                    .bCrcEnable,
                CamOsAtomicRead(&pstPort->stAtomTask), pstPort->u64MetaInfo, pstDbg->u32FinishCnt,
                pstPort->u64Addr0Cnt, pstDbg->u32GetFailCount, pstDbg->u32EnqFailCount, pstDbg->u16PortFps,
                pstDbg->u16FloatFps);
    }

    DBG_OUT("\n%5s%6s%6s%12s%12s%12s%11s%11s\n", "Dev", "Port", "Output", "Recv_size", "Out_size", "SubOut_size",
            "FifoDepth", "WInactive");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev  = MI_VIF_DEBUG_GetDev(i);
        pstPort = &pstDev->stPortRes[0];
        if (pstPort->bEnable != TRUE || pstPort->stDrvOutputListHead.pNext == NULL
            || CAM_OS_LIST_EMPTY(&pstPort->stDrvOutputListHead))
        {
            continue;
        }
        pstNode   = pstPort->stDrvOutputListHead.pNext;
        pstOutput = CAM_OS_LIST_ENTRY(pstNode, MI_VIF_IMPL_OutputNode_t, stOutputListNode)->stDrvOutputRes;
        if (pstOutput == NULL || pstOutput->u32OutputId >= MI_VIF_OUTPUT_NUM_MAX)
        {
            continue;
        }
        CamOsMemset(&stStat, 0, sizeof(stStat));
        pstOps->OnVIF_DRVCFG_PortStatQuery(pstOutput->u32OutputId, 0, &stStat);
        DBG_OUT("%5d%6d%6d(%4u,%4u) (%4u,%4u) (%4u,%4u) %11u%11u\n", pstDev->u8DevId, 0, pstOutput->u32OutputId,
                stStat.nReceiveWidth, stStat.nReceiveHeight, stStat.nOutputWidth, stStat.nOutputHeight,
                stStat.nSubOutputWidth, stStat.nSubOutputHeight, stStat.u8WdmaActive, stStat.u8ValidCnt);
    }
    return MI_SUCCESS;
}

static mi_sys_ModuleDevProcfsOps_t g_stVifDbgOps = {
    .OnDumpDevAttr     = MI_VIF_DEBUG_OnDumpDevAttr,
    .OnDumpChannelAttr = MI_VIF_DEBUG_OnDumpChannelAttr,
    .OnDumpOutPortAttr = MI_VIF_DEBUG_OnDumpOutPortAttr,
};

void MI_DEBUG_VIF_Init(void)
{
    MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_VIF, &g_stVifDbgOps, (void ***)&g_pstVifModDbgParam);
}

void MI_DEBUG_VIF_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_VIF);
}
