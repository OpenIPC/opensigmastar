#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_ldc_datatype.h"
#include "../../mhal/include/ldc/mhal_ldc.h"
#include "../../interface/include/ldc/mi_eptz_linux.h"
#include "mi_ldc_impl_datatype.h"
#include "inc/mi_ldc_bin_cfg.h"
#include "mi_ldc_pass.h"
#include "mi_ldc_debug.h"
#include "mi_ldc_common.h"
#include "mi_ldc_drv.h"

#define LDC_DEVCFG_IN_FRAME_CNT    2
#define LDC_DEVCFG_DONE_FRAME_CNT  3
#define LDC_DEVCFG_DONE_BLOCK_CNT  4
#define LDC_DEVCFG_ISR_DONE_CNT    6
#define LDC_DEVCFG_ISR_ERR_CNT     7

#define LDC_DUMP_CHN_NUM    16
#define LDC_DUMP_VIEW_NUM   16
#define LDC_DUMP_BLK_MAX    100
#define LDC_DUMP_VIEW_ALL   0xFF
#define LDC_FILE_NAME_LEN   128
#define LDC_BLK_OFFSET(mem) (sizeof(MI_LDC_BIN_Header_t) + offsetof(MI_LDC_BIN_BlkConfig_t, mem))

extern MI_LDC_IMPL_ModRes_t g_stLdcModRes;

static MI_S32 _MI_LDC_DEBUG_ProcOnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32                 s32Ret     = MI_SUCCESS;
    MI_LDC_IMPL_ModRes_t * pstModRes  = &g_stLdcModRes;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MHAL_LDC_PARAM_INIT_T  stLdcParam = {0};

    LDC_IMPL_BUGON(193, handle.OnPrintOut == NULL);
    if (MI_LDC_COMMON_GetLdcDevInfo(u32DevId, NULL, &pstDevInfo) != MI_SUCCESS)
    {
        return MI_ERR_LDC_FAIL;
    }

    CamOsTsemDown(&pstDevInfo->stDevLock);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump LDC DEV info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%12s%8s%8s%11s%12s%13s%13s%14s\n", "DevID", "IRQ_Enable", "IsrCnt", "IsrNum", "TotBlkNum", "FramDonCnt", "cmdqif", "cvCurMalloc", "cvPeakMalloc");

    CamOsTsemDown(&pstModRes->stModLock);
    handle.OnPrintOut(handle, "%7d", u32DevId);
    handle.OnPrintOut(handle, "%12d", pstDevInfo->bEnbaleIrq);
    handle.OnPrintOut(handle, "%8d", pstDevInfo->u32IsrCnt);
    handle.OnPrintOut(handle, "%8d", pstDevInfo->u32LdcIrqNum);
    handle.OnPrintOut(handle, "%11d", pstDevInfo->u32LdcTotalBlkNum);
    handle.OnPrintOut(handle, "%12d", pstDevInfo->u32FrameDoneCnt);
    handle.OnPrintOut(handle, "%13p", pstDevInfo->pstLdcCmdQInf);
    handle.OnPrintOut(handle, "%13d", pstModRes->u32CvCurMalloc);
    handle.OnPrintOut(handle, "%14d", pstModRes->u32CvPeakMalloc);
    handle.OnPrintOut(handle, "\n");
    CamOsTsemUp(&pstModRes->stModLock);

    stLdcParam.stVerCtl.u32Size    = sizeof(MHAL_LDC_PARAM_INIT_T);
    stLdcParam.stVerCtl.u32Version = 1;

    handle.OnPrintOut(handle, "\n%14s%14s%14s%14s%14s\n", "HalInFrmCnt", "HalDoneFrmCnt", "HalDoneBlkCnt", "HalIsrDoneCnt", "HalIsrErrCnt");

    CamOsTsemDown(&pstModRes->stModLock);
    MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, LDC_DEVCFG_IN_FRAME_CNT, &stLdcParam);
    handle.OnPrintOut(handle, "%14d", stLdcParam.u32Val);
    MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, LDC_DEVCFG_DONE_FRAME_CNT, &stLdcParam);
    handle.OnPrintOut(handle, "%14d", stLdcParam.u32Val);
    MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, LDC_DEVCFG_DONE_BLOCK_CNT, &stLdcParam);
    handle.OnPrintOut(handle, "%14d", stLdcParam.u32Val);
    MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, LDC_DEVCFG_ISR_DONE_CNT, &stLdcParam);
    handle.OnPrintOut(handle, "%14d", stLdcParam.u32Val);
    MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, LDC_DEVCFG_ISR_ERR_CNT, &stLdcParam);
    handle.OnPrintOut(handle, "%14d", stLdcParam.u32Val);
    CamOsTsemUp(&pstModRes->stModLock);

    handle.OnPrintOut(handle, "\r\n-------------------------- End dump LDC dev %d info --------------------------------\n", u32DevId);

    CamOsTsemUp(&pstDevInfo->stDevLock);
    return s32Ret;
}

static inline char *_MI_LDC_DEBUG_TransLdcMode2Str(MI_S32 mode)
{
    switch (mode)
    {
        case LDC_MODE_4R_CM:
            return "4R_CM";
        case LDC_MODE_4R_WM:
            return "4R_WM";
        case LDC_MODE_1R:
            return "1R";
        case LDC_MODE_2P_CM:
            return "2P_CM";
        case LDC_MODE_1P_CM:
            return "1P_CM";
        case LDC_MODE_1P_WM:
            return "1P_WM";
        case LDC_MODE_1O:
            return "1O";
        case LDC_MODE_1R_WM:
            return "1R_WM";
        case LDC_MODE_2P_DM:
            return "2P_DM";
        case LDC_MODE_RSC:
            return "RSC";
        case LDC_MODE_1P_DM:
            return "1P_DM";
        case LDC_MODE_CYLINDER:
            return "cylinder";
        case LDC_MODE_STITCH:
            return "stitch";
        case LDC_MODE_MAP2BIN:
            return "map2bin";
        case LDC_MODE_ST_STITCH:
            return "st_stitch";
        default:
            return "unknown";
    }
}

static MI_S32 _MI_LDC_DEBUG_ProcOnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32                 u32ChnId;
    MI_S32                 s32Ret     = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U32                 u32BlkId;
    MI_U8                  u8ViewId;

    LDC_IMPL_BUGON(296, pUsrData == NULL);
    LDC_IMPL_BUGON(297, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump LDC CHN info --------------------------------\n");

    for (u32ChnId = 0; u32ChnId < LDC_DUMP_CHN_NUM; u32ChnId++)
    {
        if (MI_LDC_COMMON_GetLdcChnInfo(u32DevId, u32ChnId, &pstChnInfo) != MI_SUCCESS)
        {
            continue;
        }

        handle.OnPrintOut(handle, "%7s%10s%8s%8s%8s%7s%8s%10s%11s%6s%8s\n", "ChnId", "workmode", "status", "InputW", "InputH", "pixel", "stride", "InBufCnt", "InTodoCnt", "atom", "bypass");

        LDC_CHN_RLOCK(309, pstChnInfo);
        handle.OnPrintOut(handle, "%7d", u32ChnId);
        handle.OnPrintOut(handle, "%10s",
                          pstChnInfo->stInternalChnAttr.eMode == MI_LDC_WORKMODE_LDC        ? "ldc"
                          : pstChnInfo->stInternalChnAttr.eMode == MI_LDC_WORKMODE_LUT      ? "lut"
                          : pstChnInfo->stInternalChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO ? "dis-gyro"
                                                                                            : "Unknown");
        handle.OnPrintOut(handle, "%8d", pstChnInfo->eStatus);
        handle.OnPrintOut(handle, "%8d", pstChnInfo->stSrcWin.u16Width);
        handle.OnPrintOut(handle, "%8d", pstChnInfo->stSrcWin.u16Height);
        handle.OnPrintOut(handle, "%7d", pstChnInfo->stSrcWin.ePixelFormat);
        handle.OnPrintOut(handle, "%8d", pstChnInfo->stSrcWin.u32Stride[0]);
        handle.OnPrintOut(handle, "%10llu", pstChnInfo->u64GetInputBufferCnt);
        handle.OnPrintOut(handle, "%11llu", pstChnInfo->u64GetInputBufferTodoCnt);
        handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstChnInfo->stAtomTask));
        handle.OnPrintOut(handle, "%8d", pstChnInfo->bBypassChn);
        handle.OnPrintOut(handle, "\n");

        handle.OnPrintOut(handle, "%10s%7s%7s%7s%8s\n", "Attached", "ModId", "devId", "ChnId", "PortId");
        handle.OnPrintOut(handle, "%10d", pstChnInfo->bAttached);
        handle.OnPrintOut(handle, "%7d", pstChnInfo->stAttachedChnPort.eModId);
        handle.OnPrintOut(handle, "%7d", pstChnInfo->stAttachedChnPort.u32DevId);
        handle.OnPrintOut(handle, "%7d", pstChnInfo->stAttachedChnPort.u32ChnId);
        handle.OnPrintOut(handle, "%8d", pstChnInfo->stAttachedChnPort.u32PortId);
        handle.OnPrintOut(handle, "\n");

        handle.OnPrintOut(handle, "%11s%11s%11s%11s%11s%11s%10s\n", "EptzInit", "OneBinSz", "OneBin", "TotalBin", "LdcDone", "EnqTDeq", "BlendT");
        handle.OnPrintOut(handle, "%9lluus", MI_LDC_COMMON_TimeDiff(&pstChnInfo->stDebug.stEptzInit));
        handle.OnPrintOut(handle, "%9lluus", MI_LDC_COMMON_TimeDiff(&pstChnInfo->stDebug.stOneBincalcSize));
        handle.OnPrintOut(handle, "%9lluus", MI_LDC_COMMON_TimeDiff(&pstChnInfo->stDebug.stOneBinGenTime));
        handle.OnPrintOut(handle, "%9lluus", MI_LDC_COMMON_TimeDiff(&pstChnInfo->stDebug.stBinGenTotalTime));
        handle.OnPrintOut(handle, "%9lluus", MI_LDC_COMMON_TimeDiff(&pstChnInfo->stDebug.stPrepareDoneTime));
        handle.OnPrintOut(handle, "%9lluus", MI_LDC_COMMON_TimeDiff(&pstChnInfo->stDebug.stFrameDoneTime));
        handle.OnPrintOut(handle, "%9lluus", MI_LDC_COMMON_TimeDiff(&pstChnInfo->stDebug.stLdcDoneTime));
        handle.OnPrintOut(handle, "%8lluus", MI_LDC_COMMON_TimeDiff(&pstChnInfo->stDebug.stBlendingTime));
        handle.OnPrintOut(handle, "\n");
        LDC_CHN_RUNLOCK(342, pstChnInfo);
    }

    handle.OnPrintOut(handle, "\nLDC Table Info:\n");

    for (u32ChnId = 0; u32ChnId < LDC_DUMP_CHN_NUM; u32ChnId++)
    {
        if (MI_LDC_COMMON_GetLdcChnInfo(u32DevId, u32ChnId, &pstChnInfo) != MI_SUCCESS)
        {
            continue;
        }

        LDC_CHN_RLOCK(353, pstChnInfo);

        for (u8ViewId = 0; u8ViewId < LDC_DUMP_VIEW_NUM; u8ViewId++)
        {
            MI_LDC_IMPL_ViewRes_t *pstLdcViewRes = MI_LDC_DRV_GetNewViewRes(pstChnInfo);

            if (pstLdcViewRes == NULL || pstLdcViewRes->stLdcViewInfo[u8ViewId].stLdcViewBinInfo.pVirAddr == NULL)
            {
                continue;
            }

            if (pstLdcViewRes->eType == E_MI_LDC_MAP_TYPE_MAPXY)
            {
                MI_LDC_BIN_Config_t *pstLdcViewBin = (MI_LDC_BIN_Config_t *)pstLdcViewRes->stLdcViewInfo[u8ViewId].stLdcViewBinInfo.pVirAddr;

                handle.OnPrintOut(handle, "%7s%8s%6s%9s%8s%8s%6s\n", "ChnId", "viewId", "mode", "NumRuns", "ImgFmt", "OpMode", "flip");
                handle.OnPrintOut(handle, "%7d", u32ChnId);
                handle.OnPrintOut(handle, "%8d", pstLdcViewBin->stMapXy.stHeader.u32Id);
                handle.OnPrintOut(handle, "%12s", _MI_LDC_DEBUG_TransLdcMode2Str(pstLdcViewBin->stMapXy.stHeader.stPreHeader.mode));
                handle.OnPrintOut(handle, "%9d", pstLdcViewBin->stMapXy.stHeader.u32NumRuns);
                handle.OnPrintOut(handle, "%8d", pstLdcViewBin->stMapXy.stHeader.eImgFmt);
                handle.OnPrintOut(handle, "%8d", pstLdcViewBin->stMapXy.stHeader.eOpMode);
                handle.OnPrintOut(handle, "%6d", pstLdcViewBin->stMapXy.stHeader.eFlipMode);

                handle.OnPrintOut(handle, "\n%20s%20s%20s%13s\n", "InSize", "ViewSize", "OutSize", "ViewTime");
                handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstLdcViewBin->stMapXy.stHeader.stLdcInputImage.u16StartX, pstLdcViewBin->stMapXy.stHeader.stLdcInputImage.u16StartY, pstLdcViewBin->stMapXy.stHeader.stLdcInputImage.u16Width, pstLdcViewBin->stMapXy.stHeader.stLdcInputImage.u16Height);
                handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstLdcViewBin->stMapXy.stHeader.stLdcOutputImage.u16StartX, pstLdcViewBin->stMapXy.stHeader.stLdcOutputImage.u16StartY, pstLdcViewBin->stMapXy.stHeader.stLdcOutputImage.u16Width, pstLdcViewBin->stMapXy.stHeader.stLdcOutputImage.u16Height);
                handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstLdcViewBin->stMapXy.stHeader.stSclOutImage.u16StartX, pstLdcViewBin->stMapXy.stHeader.stSclOutImage.u16StartY, pstLdcViewBin->stMapXy.stHeader.stSclOutImage.u16Width, pstLdcViewBin->stMapXy.stHeader.stSclOutImage.u16Height);
                handle.OnPrintOut(handle, "(%10lluus)", MI_LDC_COMMON_TimeDiff(&pstChnInfo->stDebug.stViewTime[u8ViewId]));
                handle.OnPrintOut(handle, "\n");

                if (pstLdcViewBin->stMapXy.stHeader.u32NumRuns > LDC_DUMP_BLK_MAX)
                {
                    handle.OnPrintOut(handle, "chn %d, view %d, blk num %d too much, procfs no support \n", u32ChnId, u8ViewId, pstLdcViewBin->stMapXy.stHeader.u32NumRuns);
                    continue;
                }

                handle.OnPrintOut(handle, "\n%20s%20s%20s%12s%12s%10s%9s\n", "InBlk", "OutBlk", "SclBlk", "XYScale", "DeltaXY", "Crop-En", "BlkTime");
                for (u32BlkId = 0; u32BlkId < pstLdcViewBin->stMapXy.stHeader.u32NumRuns; u32BlkId++)
                {
                    handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stInBlock.u16StartX, pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stInBlock.u16StartY, pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stInBlock.u16Width, pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stInBlock.u16Height);
                    handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stOutBlock.u16StartX, pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stOutBlock.u16StartY, pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stOutBlock.u16Width, pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stOutBlock.u16Height);
                    handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stSclBlock.u16StartX, pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stSclBlock.u16StartY, pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stSclBlock.u16Width, pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stSclBlock.u16Height);
                    handle.OnPrintOut(handle, "(%04d,%04d)", pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stScale.u8XScale, pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stScale.u8YScale);
                    handle.OnPrintOut(handle, "(%04d,%04d)", pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stDeltaBase.u8DeltaBaseX, pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].stDeltaBase.u8DeltaBaseY);
                    handle.OnPrintOut(handle, "(%04d)", pstLdcViewBin->stMapXy.stBlkConf[u32BlkId].bOutCropEn);
                    handle.OnPrintOut(handle, "(%07lluus)", u32BlkId < ARRAY_SIZE(pstChnInfo->stDebug.stTrigToDoneTime[u8ViewId]) ? MI_LDC_COMMON_TimeDiff(pstChnInfo->stDebug.stTrigToDoneTime[u8ViewId] + u32BlkId) : 0);
                    handle.OnPrintOut(handle, "\n");
                }
            }
            else if (pstLdcViewRes->eType == E_MI_LDC_MAP_TYPE_MAPX)
            {
                MI_LDC_BIN_Config_t *pstLdcViewBin = (MI_LDC_BIN_Config_t *)pstLdcViewRes->stLdcViewInfo[u8ViewId].stLdcViewBinInfo.pVirAddr;

                handle.OnPrintOut(handle, "%7s%6s%13s%5s%5s%6s%6s\n", "ChnId", "Grid", "MapFixPoint", "InW", "InH", "OutW", "OutH");
                handle.OnPrintOut(handle, "%7d", u32ChnId);
                handle.OnPrintOut(handle, "%6d", pstLdcViewBin->stMapX.stHeader.u32MapGridBits);
                handle.OnPrintOut(handle, "%13d", pstLdcViewBin->stMapX.stHeader.u32MapFixPointBits);
                handle.OnPrintOut(handle, "%5d", pstLdcViewBin->stMapX.stHeader.u32CropImage_w);
                handle.OnPrintOut(handle, "%5d", pstLdcViewBin->stMapX.stHeader.u32CropImage_h);
                handle.OnPrintOut(handle, "%6d", pstLdcViewBin->stMapX.stHeader.u32LdcImage_w);
                handle.OnPrintOut(handle, "%6d", pstLdcViewBin->stMapX.stHeader.u32LdcImage_h);
                handle.OnPrintOut(handle, "\n");
            }
            else
            {
                handle.OnPrintOut(handle, "\r\nUnknwon BIN Type:%d\n", pstLdcViewRes->eType);
            }
        }

        LDC_CHN_RUNLOCK(457, pstChnInfo);
    }

    handle.OnPrintOut(handle, "\r\n-------------------------- End dump LDC CHN info -------------------------------\n");
    return s32Ret;
}

static MI_S32 _MI_LDC_DEBUG_ProcOnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32                 s32Ret     = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;

    if (MI_LDC_COMMON_GetLdcDevInfo(u32DevId, NULL, &pstDevInfo) != MI_SUCCESS)
    {
        return MI_ERR_LDC_FAIL;
    }
    LDC_IMPL_BUGON(471, pUsrData == NULL);
    LDC_IMPL_BUGON(472, handle.OnPrintOut == NULL);

    return s32Ret;
}

static MI_S32 _MI_LDC_DEBUG_ProcOnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32                     s32Ret      = MI_SUCCESS;
    MI_U32                     u32ChnId    = 0;
    MI_U32                     u32OutPortId = 0;
    MI_LDC_IMPL_OutPortInfo_t *pstPortInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *    pstChnInfo  = NULL;

    LDC_IMPL_BUGON(483, pUsrData == NULL);
    LDC_IMPL_BUGON(484, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump LDC OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%7s%8s%7s%9s%9s%15s%13s%18s%5s%8s\n", "ChnId", "PortId", "Pixel", "OutputW", "OutputH", "GetOputBufCnt", "FailOBufCnt", "FinishOputBufCnt", "fps", "OVTcnt");

    for (u32ChnId = 0; u32ChnId < LDC_DUMP_CHN_NUM; u32ChnId++)
    {
        if (MI_LDC_COMMON_GetLdcChnInfo(u32DevId, u32ChnId, &pstChnInfo) != MI_SUCCESS)
        {
            continue;
        }

        LDC_CHN_RLOCK(497, pstChnInfo);

        pstPortInfo = &pstChnInfo->stOutPortInfo[u32OutPortId];
        handle.OnPrintOut(handle, "%7d", u32ChnId);
        handle.OnPrintOut(handle, "%8d", u32OutPortId);
        handle.OnPrintOut(handle, "%7d", pstPortInfo->stPortMode.ePixelFmt);
        handle.OnPrintOut(handle, "%9d", pstPortInfo->stPortMode.u16Width);
        handle.OnPrintOut(handle, "%9d", pstPortInfo->stPortMode.u16Height);
        handle.OnPrintOut(handle, "%15llu", pstPortInfo->u64GetOutputBufferCnt);
        handle.OnPrintOut(handle, "%13llu", pstPortInfo->u64GetOutputBuffFailCnt);
        handle.OnPrintOut(handle, "%18llu", pstPortInfo->u64FinishOutputBufferCnt);
        handle.OnPrintOut(handle, "%5d", pstPortInfo->u8PortFps);
        handle.OnPrintOut(handle, "%8llu", pstPortInfo->u64OverTimeCnt);
        handle.OnPrintOut(handle, "\n");
        LDC_CHN_RUNLOCK(511, pstChnInfo);
    }

    handle.OnPrintOut(handle, "\r\n-------------------------- End dump LDC OUTPUT PORT info -------------------------\n");
    return s32Ret;
}

static MI_S32 _MI_LDC_DEBUG_ProcOnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    LDC_IMPL_BUGON(526, pUsrData == NULL);
    LDC_IMPL_BUGON(527, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, " Dump ViewTable:\n");
    handle.OnPrintOut(handle, "\t echo dumptablebin [chnid, blk/viewid/all, path] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);

    return s32Ret;
}

static MI_S32 _MI_LDC_DEBUG_ProcDumpViewTableBin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    char **                argv = (char **)args;
    MI_U32                 u32ChnId;
    MI_U32                 u32BufSize;
    MI_U32                 u32ViewId;
    MI_U32                 u32BlkId;
    MI_U32                 u32Index;
    char                   as8FileName[LDC_FILE_NAME_LEN] = {0};
    char *                 path;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes;
    MI_LDC_BIN_Config_t *  pstBinConfig;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_BOOL                bDumpBlk   = FALSE;

    if (MI_LDC_COMMON_GetLdcDevInfo(u32DevId, NULL, &pstDevInfo) != MI_SUCCESS)
    {
        return MI_ERR_LDC_FAIL;
    }
    LDC_IMPL_BUGON(572, pUsrData == NULL);

    if (argc != 4)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    if (strcasecmp(argv[2], "blk") == 0)
    {
        bDumpBlk  = TRUE;
        u32ViewId = LDC_DUMP_VIEW_ALL;
    }
    else
    {
        u32ViewId = CamOsStrtoul(argv[2], NULL, 10);
    }

    path = argv[3];
    snprintf(as8FileName, sizeof(as8FileName), "/ldc_chn%d_view%02d_table.bin", 0, LDC_DUMP_VIEW_NUM);
    if (strlen(argv[3]) + strlen(as8FileName) > LDC_FILE_NAME_LEN)
    {
        handle.OnPrintOut(handle, "File Name Invalid: len (%d %d %d).\n", strlen(as8FileName), strlen(argv[3]), strlen(as8FileName));
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    u32ChnId = CamOsStrtoul(argv[1], NULL, 10);
    if (MI_LDC_COMMON_GetLdcChnInfo(u32DevId, u32ChnId, &pstChnInfo) != MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "Chn %d not created.\n", u32ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_RLOCK(614, pstChnInfo);

    pstLdcViewRes = MI_LDC_DRV_GetNewViewRes(pstChnInfo);
    if (pstLdcViewRes == NULL)
    {
        LDC_CHN_RUNLOCK(618, pstChnInfo);
        handle.OnPrintOut(handle, "Ldc Chn%d Cannot Find ViewCfg.\n", u32ChnId);
        return MI_ERR_LDC_FAIL;
    }

    for (u32Index = 0; u32Index < LDC_DUMP_VIEW_NUM; u32Index++)
    {
        u32BufSize   = pstLdcViewRes->stLdcViewInfo[u32Index].stLdcViewBinInfo.u32BufSize;
        pstBinConfig = (MI_LDC_BIN_Config_t *)pstLdcViewRes->stLdcViewInfo[u32Index].stLdcViewBinInfo.pVirAddr;

        if (pstBinConfig == NULL || u32BufSize == 0)
        {
            if (u32ViewId == u32Index)
            {
                handle.OnPrintOut(handle, "Ldc Chn%d Cannot find view %d\n", u32ChnId, u32ViewId);
            }
            continue;
        }

        if (pstLdcViewRes->eType == E_MI_LDC_MAP_TYPE_MAPXY)
        {
            if (pstBinConfig->stMapXy.stHeader.u32Id != u32ViewId && u32ViewId != LDC_DUMP_VIEW_ALL)
            {
                handle.OnPrintOut(handle, "Ladc Dump View:%d bypass.\n", u32Index);
                continue;
            }

            handle.OnPrintOut(handle, "Ldc Dump View:%d NumRuns:%d size:%d.\n", u32Index, pstBinConfig->stMapXy.stHeader.u32NumRuns, u32BufSize);

            if (bDumpBlk)
            {
                for (u32BlkId = 0; u32BlkId < pstBinConfig->stMapXy.stHeader.u32NumRuns; u32BlkId++)
                {
                    MI_U32 u32Offset = u32BlkId * sizeof(MI_LDC_BIN_BlkConfig_t);

                    handle.OnPrintOut(handle, "Mask(off:%d sz:%d) del(off:%d sz:%d) PosY(off:%d sz:%d) PosX (off:%d sz:%d)\n",
                                      u32Offset + LDC_BLK_OFFSET(stMaskTbl), 256,
                                      u32Offset + LDC_BLK_OFFSET(stDeltaTbl), 1344,
                                      u32Offset + LDC_BLK_OFFSET(stPosXTbl), 84,
                                      u32Offset + LDC_BLK_OFFSET(stPosYTbl), 64);

                    snprintf(as8FileName, sizeof(as8FileName), "%s/ldc_chn%d_view%d_blk%d_mask_table.bin", path, u32ChnId, u32Index, u32BlkId);
                    MI_LDC_COMMON_WriteFile(as8FileName, pstBinConfig->stMapXy.stBlkConf[u32BlkId].stMaskTbl, 256, 0);

                    snprintf(as8FileName, sizeof(as8FileName), "%s/ldc_chn%d_view%d_blk%d_delta_table.bin", path, u32ChnId, u32Index, u32BlkId);
                    MI_LDC_COMMON_WriteFile(as8FileName, pstBinConfig->stMapXy.stBlkConf[u32BlkId].stDeltaTbl, 1344, 0);

                    snprintf(as8FileName, sizeof(as8FileName), "%s/ldc_chn%d_view%d_blk%d_positionX_table.bin", path, u32ChnId, u32Index, u32BlkId);
                    MI_LDC_COMMON_WriteFile(as8FileName, pstBinConfig->stMapXy.stBlkConf[u32BlkId].stPosXTbl, 84, 0);

                    snprintf(as8FileName, sizeof(as8FileName), "%s/ldc_chn%d_view%d_blk%d_positionY_table.bin", path, u32ChnId, u32Index, u32BlkId);
                    MI_LDC_COMMON_WriteFile(as8FileName, pstBinConfig->stMapXy.stBlkConf[u32BlkId].stPosYTbl, 64, 0);
                }
            }
            else
            {
                snprintf(as8FileName, sizeof(as8FileName), "%s/ldc_chn%d_view%d_table.bin", path, u32ChnId, u32Index);
                MI_LDC_COMMON_WriteFile(as8FileName, pstBinConfig, u32BufSize, 0);
            }
        }

        if (pstLdcViewRes->eType == E_MI_LDC_MAP_TYPE_MAPX)
        {
            snprintf(as8FileName, sizeof(as8FileName), "%s/ldc_chn%d_view%d_deltamap.bin", path, u32ChnId, u32Index);
            MI_LDC_COMMON_WriteFile(as8FileName, pstBinConfig, u32BufSize, 0);
        }
    }

    LDC_CHN_RUNLOCK(691, pstChnInfo);
    return MI_SUCCESS;
}

MI_BOOL MI_LDC_DEBUG_BlkIsBypass(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_BIN_Header_t *pstBinHead, MI_U32 u8ViewId, MI_U32 u32BlkId, MI_U32 *pu32NumRuns)
{
    return FALSE;
}

static MI_ModuleDev_Proc_DbgFsCmd_t g_astLdcDbgFsCmds[] = {
    {"dumptablebin", _MI_LDC_DEBUG_ProcDumpViewTableBin},
};

static MI_S32 _MI_LDC_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_astLdcDbgFsCmds); i++)
    {
        if (strcmp((char *)argv[0], g_astLdcDbgFsCmds[i].pu8Cmd) == 0)
        {
            g_astLdcDbgFsCmds[i].fpExecCmd(handle, u32DevId, argc, argv, pUsrData);
        }
    }

    return MI_SUCCESS;
}

mi_sys_ModuleDevProcfsOps_t g_stModuleProcfsOps = {
    .OnDumpDevAttr       = _MI_LDC_DEBUG_ProcOnDumpDevAttr,
    .OnDumpChannelAttr   = _MI_LDC_DEBUG_ProcOnDumpChannelAttr,
    .OnDumpInputPortAttr = _MI_LDC_DEBUG_ProcOnDumpInputPortAttr,
    .OnDumpOutPortAttr   = _MI_LDC_DEBUG_ProcOnDumpOutPortAttr,
    .OnHelp              = _MI_LDC_DEBUG_ProcOnHelp,
    .OnExecCmd           = _MI_LDC_DEBUG_ProcOnExecCmd,
};
