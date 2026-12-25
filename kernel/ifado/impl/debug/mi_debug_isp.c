#include "../isp/mi_isp_impl_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "mi_debug_sys_proc.h"

#define ISP_CHN_NUM 3

static MI_ISP_ModDbgParams_t **g_pstIspModDbgParam;

static MI_ISP_IMPL_ChnRes_t *MI_ISP_DEBUG_GetChn(MI_U32 u32Chn)
{
    MI_ISP_IMPL_DevRes_t *pstDev = &(*g_pstIspModDbgParam)->pstIspModRes->stDevRes[0];
    MI_ISP_IMPL_ChnRes_t *pstChn;

    if (pstDev->bCreate != TRUE)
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

static MI_ISP_IMPL_PassCommonRes_t *MI_ISP_DEBUG_GetPass(MI_ISP_IMPL_ChnRes_t *pstChn)
{
    MI_ISP_ProcfsOps_t *pstOps = (*g_pstIspModDbgParam)->pstIspProcfsOps;

    if (pstChn == NULL || pstOps->OnISP_PASS_IsSkip(pstChn, 0))
    {
        return NULL;
    }
    return pstOps->OnISP_PASS_GetPassCommonRes(pstChn, 0);
}

static MI_S32 MI_ISP_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_ISP_IMPL_ModuleRes_t *pstModRes = (*g_pstIspModDbgParam)->pstIspModRes;
    MI_ISP_IMPL_DevRes_t *   pstDev    = &pstModRes->stDevRes[0];
    MI_ISP_IMPL_IsrAttr_t *  pstIsr    = &pstDev->stIspIsrAttr;

    DBG_OUT("\r\n-------------------------- start dump ISP module info --------------------------------\n");
    DBG_OUT("%9s%6s%9s\n", "InitCnt", "chip", "version");
    DBG_OUT("%9d%6d%9d\n", pstModRes->u32InitCnt, pstModRes->eCurrChipIdx, pstModRes->u32ChipRevision);
    DBG_OUT("\r\n-------------------------- end dump ISP module info --------------------------------\n");
    DBG_OUT("\r\n-------------------------- start dump ISP dev %d info --------------------------------\n", u8DevId);
    DBG_OUT("%7s%11s%9s%10s%4s%6s%5s%10s%14s%9s%12s%15s%15s%13s%8s\n", "DevId", "CreChnNum", "Devmask", "cmdq", "En",
            "Mode", "num", "VsyncCnt", "FrameDoneCnt", "DropCnt", "CrcFailCnt", "RdmaVfcFailCnt", "3dnrVfcFailCnt",
            "fifofullcnt", "rstcnt");
    if (u8DevId == 0 && pstDev->bCreate == TRUE)
    {
        DBG_OUT("%7d%11d%9d%10px%4d%6d%5d%10d%14d%9d%12d%15d%15d%13d%8d\n", u8DevId, pstDev->u8CreateChnlNum,
                pstDev->stIspDevAttr.u32DevStitchMask, pstDev->pstCmdQInf, pstIsr->bEnIrq, pstIsr->u32IrqEnMode,
                pstIsr->u32IrqNum, pstIsr->u32VsyncCnt, pstIsr->u32FrameDoneCnt, pstIsr->u32FrameDropCnt,
                pstIsr->u32CrcFailCnt, pstIsr->u32RDMAVFCFailCnt, pstIsr->u323DNRVFCFailCnt, pstIsr->u32FifoFullCnt,
                pstModRes->pstModuleDbgAttr->stDevDbgAttr[0].u32DevResetCnt);
    }
    DBG_OUT("-------------------------- End dump ISP dev %d info --------------------------------\n", u8DevId);
    return MI_SUCCESS;
}

static MI_S32 MI_ISP_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_ISP_IMPL_PassDbgInfo_t *  pstDbg;
    MI_ISP_IMPL_SubChnRes_t *    pstSub;
    MI_ISP_IMPL_ChnRes_t *       pstChn;
    MI_SYS_WindowRect_t *        pstRect;
    char                         szPixel[24];
    MI_U32                       i;

    DBG_OUT("\r\n-------------------------- start dump ISP CHN info --------------------------------\n");
    DBG_OUT("%7s%7s%9s%7s%7s%8s%8s%21s%11s%10s%10s%8s%6s%7s\n", "DevId", "ChnId", "PassId", "start", "SnrId", "sync3A",
            "chnNum", "Crop", "InSize", "pixel", "Compress", "Stride", "Atom", "Atom0");
    for (i = 0; i < ISP_CHN_NUM; i++)
    {
        pstChn  = MI_ISP_DEBUG_GetChn(i);
        pstPass = MI_ISP_DEBUG_GetPass(pstChn);
        if (pstPass == NULL)
        {
            continue;
        }
        pstSub  = &pstChn->stSubChnRes[0];
        pstRect = &pstPass->stInputPortRes[0].stInputRect;
        DBG_OUT("%7d%7d%9d%7d%7d%8d%8d(%4d,%4d,%4d,%4d)(%4d,%4d)%10s%10d%8d%6d%7d\n", 0, i, 0, pstChn->bStart,
                pstChn->stIspChnAttr.u32SensorBindId, pstChn->stIspChnAttr.u32Sync3AType, pstChn->u32TotalMultiChnNum,
                pstRect->u16X, pstRect->u16Y, pstRect->u16Width, pstRect->u16Height, pstSub->stMhalIspInputCfg.u32Width,
                pstSub->stMhalIspInputCfg.u32Height,
                MI_SYS_Proc_PixelName(pstPass->stInputPortRes[0].eInputPixel, szPixel, sizeof(szPixel)),
                pstPass->stInputPortRes[0].stInputBuffInfo.eCompressMode,
                pstPass->stInputPortRes[0].stInputBuffInfo.stPlaneBuffInfo[0].u32Stride[0],
                CamOsAtomicRead(&pstPass->stAtomTask), pstPass->stPassDbgInfo.u32Atom0Cnt);
    }

    DBG_OUT("\r\n%7s%7s%5s%12s%11s%9s%11s%13s%17s%10s%10s%8s\n", "DevId", "ChnId", "Rot", "bMirr/flip", "3DNRLevel",
            "HdrMode", "HdrFusion", "HdrExposure", "Ldc(alpha/beta)", "CustMode", "CustFrom", "CustTo");
    for (i = 0; i < ISP_CHN_NUM; i++)
    {
        pstChn = MI_ISP_DEBUG_GetChn(i);
        if (pstChn == NULL)
        {
            continue;
        }
        pstSub = &pstChn->stSubChnRes[0];
        DBG_OUT("%7d%7d%5d(%4d,%5d)%11d%9d%11d%13d%4d(%5d,%5d)%10d%10d%8d\n", 0, i, pstSub->stIspChnParam.eRot,
                pstSub->stIspChnParam.bMirror, pstSub->stIspChnParam.bFlip, pstSub->stIspChnParam.e3DNRLevel,
                pstSub->stIspChnParam.eHDRType, pstSub->stIspChnParam.eHDRFusionType,
                pstSub->stIspChnParam.u16HDRExposureMask, pstSub->stIspChnParam.bLdcEnable, pstSub->stLdcAttr.s32Alpha,
                pstSub->stLdcAttr.s32Beta, pstChn->stCustSegAttr.eMode, pstChn->stCustSegAttr.eFrom,
                pstChn->stCustSegAttr.eTo);
    }

    DBG_OUT("\r\n %7s%7s%9s%10s%20s%20s%20s%21s%22s%20s%9s%11s\n", "DevId", "ChnId", "PassId", "PTMax/Cur",
            "PreCnt/MaxIv/MinIv", "EnqCnt/MaxIv/MinIv", "BarCnt/MaxIv/MinIv", "checkin/MaxIv/MinIv",
            "checkout/MaxIv/MinIv", "DeqCnt/MaxIv/MinIv", "DropCnt", "EnqOTNull");
    for (i = 0; i < ISP_CHN_NUM; i++)
    {
        pstPass = MI_ISP_DEBUG_GetPass(MI_ISP_DEBUG_GetChn(i));
        if (pstPass == NULL)
        {
            continue;
        }
        pstDbg = &pstPass->stPassDbgInfo;
        DBG_OUT("%7d%7d%9d%5llu/%4llu", 0, i, 0, pstDbg->u64IspProcessMaxTime, pstDbg->u64IspProcessCurTime);
        DBG_OUT("%6llu/%6llu/%6llu", DBG_STAGE(pstDbg->stPrePareFuncDbg));
        DBG_OUT("%6llu/%6llu/%6llu", DBG_STAGE(pstDbg->stEnqueFuncDbg));
        DBG_OUT("%6llu/%6llu/%6llu", DBG_STAGE(pstDbg->stBarierFuncDbg));
        DBG_OUT("%7llu/%6llu/%6llu", DBG_STAGE(pstDbg->stCheckInFuncDbg));
        DBG_OUT("%8llu/%6llu/%6llu", DBG_STAGE(pstDbg->stCheckOutFuncDbg));
        DBG_OUT("%6llu/%6llu/%6llu", DBG_STAGE(pstDbg->stDequeFuncDbg));
        DBG_OUT("%9llu%11d\n", pstDbg->u64DropTaskCnt, pstDbg->u32EnqueOutTaskNullCnt);
    }
    DBG_OUT("-------------------------- End dump ISP CHN info -------------------------------\n");
    return MI_SUCCESS;
}

static MI_S32 MI_ISP_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_ISP_IMPL_PassOutputRes_t *pstOut;
    MI_ISP_IMPL_PortDebugInfo_t *pstDbg;
    MI_SYS_WindowRect_t *        pstRect;
    char                         szPixel[24];
    MI_U32                       i;
    MI_U32                       j;

    DBG_OUT("\r\n-------------------------- start dump ISP OUTPUT PORT info -----------------------\n");
    DBG_OUT("%7s%7s%9s%8s%10s%8s%10s%21s%8s%8s%9s%11s%9s%15s\n", "DevId", "ChnId", "PassId", "PortId", "bindtype",
            "Enable", "Compress", "PortCrop", "Stride", "GetCnt", "FailCnt", "FinishCnt", "fps", "Pixel");
    for (i = 0; i < ISP_CHN_NUM; i++)
    {
        pstPass = MI_ISP_DEBUG_GetPass(MI_ISP_DEBUG_GetChn(i));
        if (pstPass == NULL)
        {
            continue;
        }
        for (j = 0; j < 2; j++)
        {
            pstOut  = &pstPass->stOutputPortRes[j];
            pstDbg  = &pstOut->stPortDebugInfo;
            pstRect = &pstOut->stOutPutParam.stCropRect;
            DBG_OUT("%7d%7d%9d%8d%10s%8d%10d(%4d,%4d,%4d,%4d)%8d%8llu%9llu%11llu%6d.%02d%15s\n", 0, i, 0, j,
                    MI_SYS_Proc_BindName(pstOut->stBindSetting.u16BindMode), pstOut->bEnable,
                    pstOut->stOutPutParam.eCompressMode, pstRect->u16X, pstRect->u16Y, pstRect->u16Width,
                    pstRect->u16Height, pstOut->stOutputBuffInfo.stPlaneBuffInfo[0].u32Stride[0],
                    pstDbg->u64GetOutputBufferCnt, pstDbg->u64GetOutputBuffFailCnt, pstDbg->u64FinishOutputBufferCnt,
                    pstDbg->u16PortFps, pstDbg->u16FloatFps,
                    pstOut->bEnable
                        ? MI_SYS_Proc_PixelName(pstOut->stOutPutParam.ePixelFormat, szPixel, sizeof(szPixel))
                        : "NULL");
        }
    }
    DBG_OUT("-------------------------- End dump ISP OUTPUT PORT info -------------------------\n");
    return MI_SUCCESS;
}

static mi_sys_ModuleDevProcfsOps_t g_stIspDbgOps = {
    .OnDumpDevAttr     = MI_ISP_DEBUG_OnDumpDevAttr,
    .OnDumpChannelAttr = MI_ISP_DEBUG_OnDumpChannelAttr,
    .OnDumpOutPortAttr = MI_ISP_DEBUG_OnDumpOutPortAttr,
};

void MI_DEBUG_Isp_Init(void)
{
    MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_ISP, &g_stIspDbgOps, (void ***)&g_pstIspModDbgParam);
}

void MI_DEBUG_Isp_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_ISP);
}
