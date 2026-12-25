#include "../scl/mi_scl_impl_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "mi_debug_sys_proc.h"

#define SCL_DEV_NUM  2
#define SCL_PORT_NUM 3
#define SCL_HW_NUM   11

#define SCL_INPUT_PIPE 10

static MI_SCL_IMPL_ModDbgParams_t **g_pstSclModDbgParam;

static MI_SCL_IMPL_ChnRes_t *MI_SCL_DEBUG_GetChn(MI_U32 u32Dev, MI_U32 u32Chn)
{
    MI_SCL_IMPL_DevRes_t *pstDev = &(*g_pstSclModDbgParam)->pstSclModRes->stDevRes[u32Dev];
    MI_SCL_IMPL_ChnRes_t *pstChn;

    if (pstDev->bCreate != TRUE || u32Chn >= sizeof(pstDev->pstChnRes) / sizeof(pstDev->pstChnRes[0]))
    {
        return NULL;
    }
    pstChn = pstDev->pstChnRes[u32Chn];
    if (pstChn == NULL || pstChn->bCreate != TRUE)
    {
        return NULL;
    }
    return pstChn;
}

static MI_U32 MI_SCL_DEBUG_GetChnNum(void)
{
    return (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32MaxChnNum + 2;
}

static MI_S32 MI_SCL_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SCL_IMPL_ModuleRes_t *     pstModRes = (*g_pstSclModDbgParam)->pstSclModRes;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstDbg    = (*g_pstSclModDbgParam)->pstModuleDbgAttr;
    MI_SCL_IMPL_IsrAttr_t *       pstIsr;
    MI_SCL_IMPL_DevRes_t *        pstDev;
    MI_U32                        i;

    DBG_OUT("\r\n-------------------------- start dump SCL module info --------------------------------\n");
    DBG_OUT("%9s%6s%9s%12s\n", "InitCnt", "chip", "version", "UseSclMask");
    DBG_OUT("%9d%6d%9d  0x%8x\n", pstModRes->u32InitCnt, pstModRes->eCurrChipIdx, pstModRes->u32ChipRevision,
            pstModRes->u32HaveUsedHWScl);
    DBG_OUT("\r\n-------------------------- end dump SCL module info --------------------------------\n");
    DBG_OUT("\r\n-------------------------- start dump SCL dev %d info --------------------------------\n", u8DevId);
    DBG_OUT("%7s%8s%5s%10s%11s%7s%9s%8s%10s%12s%7s%9s%8s%7s%8s\n", "DevID", "refcnt", "src", "sclmask", "cmdq", "IrqEn",
            "IrqMode", "Irqnum", "VsyncCnt", "CrcFailCnt", "FDCnt", "DropCnt", "LdCnt", "DVCnt", "rstcnt");
    for (i = 0; i < SCL_HW_NUM; i++)
    {
        pstIsr = &pstModRes->stSclIsrAttr[i];
        if (pstIsr->devId >= SCL_DEV_NUM || pstModRes->stDevRes[pstIsr->devId].bCreate != TRUE)
        {
            continue;
        }
        pstDev = &pstModRes->stDevRes[pstIsr->devId];
        DBG_OUT("%7d%8d%5d  0x%6x%11px%7d%9d%8d%10d%12d%7d%9d%2d,%2d,%2d%7d%8d\n", pstIsr->devId,
                pstDev->u32CreateRefCnt, i, pstDev->stSclDevAttr.u32NeedUseHWOutPortMask, pstDev->pstCmdQInf,
                pstIsr->stMhalIrqCfg.u8En, pstIsr->stMhalIrqCfg.enIrqMode, pstIsr->u32IrqNum, pstIsr->u32VsyncCnt,
                pstIsr->u32CrcFailCnt, pstIsr->u32FrameDoneCnt, pstIsr->u32FrameDropCnt, pstIsr->u32LowLatencyIsrCnt[0],
                pstIsr->u32LowLatencyIsrCnt[1], pstIsr->u32LowLatencyIsrCnt[2], pstIsr->u32DoubleVsyncCnt,
                pstDbg->stDevDbgAttr[pstIsr->devId].u32Resetcnt);
    }
    DBG_OUT("-------------------------- End dump SCL dev %d info--------------------------------\n", u8DevId);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SCL_IMPL_ChnRes_t *    pstChn;
    MI_SCL_IMPL_ChnDbgInfo_t *pstDbg;
    MI_SCL_IMPL_PipeAttr_t *  pstPipe;
    MI_SYS_WindowRect_t *     pstRect;
    MI_U32                    d;
    MI_U32                    c;

    DBG_OUT("\r\n-------------------------- start dump SCL CHN info --------------------------------\n");
    DBG_OUT("%7s%7s%7s%21s%5s%11s%10s%10s%8s%6s%7s\n", "devId", "chnId", "start", "Crop", "rot", "Size", "format",
            "compress", "Stride", "Atom", "Atom0");
    for (d = 0; d < SCL_DEV_NUM; d++)
    {
        for (c = 0; c < MI_SCL_DEBUG_GetChnNum(); c++)
        {
            pstChn = MI_SCL_DEBUG_GetChn(d, c);
            if (pstChn == NULL)
            {
                continue;
            }
            pstRect = &pstChn->stInputPortRes[0].stInputRect;
            pstPipe = &pstChn->astHalPipeRes[SCL_INPUT_PIPE].stAttr;
            DBG_OUT("%7d%7d%7d(%4d,%4d,%4d,%4d)%5d(%4d,%4d)%10d%10d%8d%6d%7d\n", d, c, pstChn->bStart, pstRect->u16X,
                    pstRect->u16Y, pstRect->u16Width, pstRect->u16Height, pstChn->stSclChnParam.eRot,
                    pstPipe->stSize.u16Width, pstPipe->stSize.u16Height, pstPipe->eFormat, pstPipe->eCompress,
                    pstChn->stInputPortRes[0].stInputBuffInfo.stPlaneBuffInfo[0].u32Stride[0],
                    CamOsAtomicRead(&pstChn->stAtomTask), pstChn->stChnDbgInfo.u32Atom0Cnt);
        }
    }

    DBG_OUT("\r\n %7s%7s%10s%20s%20s%20s%21s%22s%20s%9s%11s\n", "devId", "chnId", "PTMax/Cur", "PreCnt/MaxIv/MinIv",
            "EnqCnt/MaxIv/MinIv", "BarCnt/MaxIv/MinIv", "checkin/MaxIv/MinIv", "checkout/MaxIv/MinIv",
            "DeqCnt/MaxIv/MinIv", "DropCnt", "EnqOTNull");
    for (d = 0; d < SCL_DEV_NUM; d++)
    {
        for (c = 0; c < MI_SCL_DEBUG_GetChnNum(); c++)
        {
            pstChn = MI_SCL_DEBUG_GetChn(d, c);
            if (pstChn == NULL)
            {
                continue;
            }
            pstDbg = &pstChn->stChnDbgInfo;
            DBG_OUT("%7d%7d%5llu/%4llu", d, c, pstDbg->u64SclProcessMaxTime, pstDbg->u64SclProcessCurTime);
            DBG_OUT("%6llu/%6llu/%6llu", DBG_STAGE(pstDbg->stPrePareFuncDbg));
            DBG_OUT("%6llu/%6llu/%6llu", DBG_STAGE(pstDbg->stEnqueFuncDbg));
            DBG_OUT("%6llu/%6llu/%6llu", DBG_STAGE(pstDbg->stBarierFuncDbg));
            DBG_OUT("%7llu/%6llu/%6llu", DBG_STAGE(pstDbg->stCheckInFuncDbg));
            DBG_OUT("%8llu/%6llu/%6llu", DBG_STAGE(pstDbg->stCheckOutFuncDbg));
            DBG_OUT("%6llu/%6llu/%6llu", DBG_STAGE(pstDbg->stDequeFuncDbg));
            DBG_OUT("%9llu%11d\n", pstDbg->u64DropTaskCnt, pstDbg->u32EnqueOutTaskNullCnt);
        }
    }
    DBG_OUT("-------------------------- End dump SCL CHN info -------------------------------\n");
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SCL_IMPL_OutputRes_t *pstOut;
    MI_SCL_IMPL_PipeAttr_t * pstPipe;
    MI_SCL_IMPL_ChnRes_t *   pstChn;
    char                     szPixel[24];
    MI_U32                   d;
    MI_U32                   c;
    MI_U32                   p;

    DBG_OUT("\r\n-------------------------- start dump scl OUTPUT PORT info -----------------------\n");
    DBG_OUT("%7s%7s%8s%7s%9s%8s%11s%12s%10s%19s%9s%9s%11s%11s%8s%8s%9s%11s%5s\n", "devId", "chnId", "portId", "sclid",
            "bindtype", "Enable", "Pixel", "bMirr/flip", "Compress", "PortCrop", "OutputW", "OutputH", "Histogram",
            "MatchLine", "Stride", "GetCnt", "FailCnt", "FinishCnt", "fps");
    for (d = 0; d < SCL_DEV_NUM; d++)
    {
        for (c = 0; c < MI_SCL_DEBUG_GetChnNum(); c++)
        {
            pstChn = MI_SCL_DEBUG_GetChn(d, c);
            for (p = 0; pstChn != NULL && p < SCL_PORT_NUM; p++)
            {
                pstOut = &pstChn->stOutputPortRes[p];
                if (!pstOut->bEnable || pstOut->eMhalDmaPortId >= SCL_HW_NUM)
                {
                    continue;
                }
                pstPipe = &pstChn->astHalPipeRes[pstOut->eMhalDmaPortId].stAttr;
                DBG_OUT("%7d%7d%8d%7d%9s%8d%11s(%4d,%5d)%10d%4d,%4d,%4d,%4d%9d%9d%11d%11d%8d%8llu%9llu%11llu%6d.%02d\n",
                        d, c, p, pstOut->eMhalDmaPortId, MI_SYS_Proc_BindName(pstOut->stBindSetting.u16BindMode),
                        pstOut->bEnable,
                        MI_SYS_Proc_PixelName(pstOut->stOutPutParam.ePixelFormat, szPixel, sizeof(szPixel)),
                        pstPipe->bMirror, pstPipe->bFlip, pstOut->stOutPutParam.eCompressMode, pstPipe->stPreCrop.u16X,
                        pstPipe->stPreCrop.u16Y, pstPipe->stPreCrop.u16Width, pstPipe->stPreCrop.u16Height,
                        pstPipe->stSize.u16Width, pstPipe->stSize.u16Height, pstOut->u32QpHistogram,
                        pstPipe->u16MatchLine, pstOut->stOutputBufferInfo.stPlaneBuffInfo[0].u32Stride[0],
                        pstOut->stPortDebugInfo.u64GetOutputBufferCnt, pstOut->stPortDebugInfo.u64GetOutputBuffFailCnt,
                        pstOut->stPortDebugInfo.u64FinishOutputBufferCnt, pstOut->stPortDebugInfo.u16PortFps,
                        pstOut->stPortDebugInfo.u16FloatFps);
            }
        }
    }
    DBG_OUT("-------------------------- End dump SCL OUTPUT PORT info -------------------------\n");
    return MI_SUCCESS;
}

static mi_sys_ModuleDevProcfsOps_t g_stSclDbgOps = {
    .OnDumpDevAttr     = MI_SCL_DEBUG_OnDumpDevAttr,
    .OnDumpChannelAttr = MI_SCL_DEBUG_OnDumpChannelAttr,
    .OnDumpOutPortAttr = MI_SCL_DEBUG_OnDumpOutPortAttr,
};

void MI_DEBUG_Scl_Init(void)
{
    MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_SCL, &g_stSclDbgOps, (void ***)&g_pstSclModDbgParam);
}

void MI_DEBUG_Scl_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_SCL);
}
