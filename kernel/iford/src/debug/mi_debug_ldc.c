#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_os_condition.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "cam_proc_wrapper.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "cam_device_wrapper.h"
#include "mi_ldc_datatype.h"
#include "common/mi_common_rgnsub.h"
#include "../ldc/include/mi_ldc_dbgbin.h"
#include "../ldc/include/iford/mi_eptz_linux.h"
#include "../ldc/include/mi_ldc_share_datatype.h"
#include "../ldc/mi_ldc_pass.h"
#include "../ldc/mi_ldc_modparam.h"
#include "../ldc/hal/ldc/hal_common/drv_ldc.h"
#include "../ldc/hal/dis/hal_common/drv_dis_datatype.h"
#include "../ldc/mi_ldc_impl_datatype.h"
#include "../ldc/mi_ldc_debug.h"
#include "../ldc/mi_ldc_common.h"
#include "../ldc/mi_ldc_res_mgn.h"
#include "../ldc/inc/ldc_dbin.h"
#include "../ldc/include/iford/mi_ldc_bin_cfg.h"
#include "mi_debug.h"

#define LDC_DBG_OPS ((*gp_stLdcDbgRes)->pstLdcDbgOps)

#define LDC_DBG_CHN_NUM     16
#define LDC_DBG_DIS_CHN_NUM 4
#define LDC_DBG_VIEW_NUM    12
#define LDC_DBG_PASS_NUM    3
#define LDC_DBG_VIEW_ALL    0xff
#define LDC_DBG_LOCK        2
#define LDC_DBG_UNLOCK      3
#define LDC_DUMP_NAME_LEN   30
#define LDC_DUMP_PATH_LEN   128

void __weak HalMultibandProcInit(void);
void __weak HalMultibandProcDeInit(void);
void __weak HalDisProcInit(void);
void __weak HalDisProcDeInit(void);
void HalLdcProcInit(void);
void HalLdcProcDeInit(void);
static MI_S32 _MI_LDC_DEBUG_ForceTimeOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **args, void *pUsrData);
static MI_S32 _MI_LDC_DEBUG_ProcDumpAlgoBin(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **args, void *pUsrData);
static MI_S32 _MI_LDC_DEBUG_ProcDumpOutputTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **args, void *pUsrData);
static MI_S32 _MI_LDC_DEBUG_ProcDumpInputTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **args, void *pUsrData);
static MI_S32 _MI_LDC_DEBUG_ProcOnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **args, void *pUsrData);
static MI_S32 _MI_LDC_DEBUG_DisSetAlgoLogLevel(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **args, void *pUsrData);
static MI_S32 _MI_LDC_DEBUG_DisBypassAlgoResult(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **args, void *pUsrData);

MI_LDC_IMPL_DbgRes_t **gp_stLdcDbgRes;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astLdcDbgFsCmds[7] = {
    {.pu8Cmd = "help", .fpExecCmd = _MI_LDC_DEBUG_ProcOnHelp},
    {.pu8Cmd = "dumpinputtask", .fpExecCmd = _MI_LDC_DEBUG_ProcDumpInputTaskFile},
    {.pu8Cmd = "dumpoutputtask", .fpExecCmd = _MI_LDC_DEBUG_ProcDumpOutputTaskFile},
    {.pu8Cmd = "dumpalgobin", .fpExecCmd = _MI_LDC_DEBUG_ProcDumpAlgoBin},
    {.pu8Cmd = "forcetimeout", .fpExecCmd = _MI_LDC_DEBUG_ForceTimeOut},
    {.pu8Cmd = "dis_bypass", .fpExecCmd = _MI_LDC_DEBUG_DisBypassAlgoResult},
    {.pu8Cmd = "dis_loglv", .fpExecCmd = _MI_LDC_DEBUG_DisSetAlgoLogLevel},
};

static void _MI_LDC_DEBUG_DisGyroDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_LDC_IMPL_DisDevRes_t *pstDisGyroRes)
{
    MI_BUG_ON(136, !pstDisGyroRes);
    handle.OnPrintOut(handle, "%5s%6s\n","Dev","Mode");
    handle.OnPrintOut(handle, "%5u",0);
    handle.OnPrintOut(handle, "%6s","GYRO");
    handle.OnPrintOut(handle, "\n");
}

static MI_S32 _MI_LDC_DEBUG_DisDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle)
{
    MI_LDC_IMPL_ModRes_t *pstModRes;

    MI_BUG_ON(150, !handle.OnPrintOut);
    pstModRes = LDC_DBG_OPS->MI_LDC_COMMON_GetLdcModRes();
    if (pstModRes->stDisDevRes[0].u32MagicNumber == 0x56566667)
    {
        handle.OnPrintOut(handle, "\r\n------------------------  Start dump DIS DEV info ------------------------\n");
        _MI_LDC_DEBUG_DisGyroDevAttr(handle, pstModRes->stDisDevRes);
        handle.OnPrintOut(handle, "\r------------------------  End dump DIS DEV %d info ------------------------\n", 0);
    }
    return 0;
}

static MI_S32 _MI_LDC_DEBUG_DisDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_LDC_ChnDISAttr_t *pstDisAttr;
    MI_BOOL bStart           = FALSE;
    MI_U8 u8DisModeStr[4][9] = {"None", "GME-6DOF", "GME-8DOF", "GYRO"};
    MI_U8 u8DisSceneStr[2][5] = {"FIX", "MOVE"};
    MI_U32 u32ChnId;

    for (u32ChnId = 0; u32ChnId < LDC_DBG_DIS_CHN_NUM; u32ChnId++)
    {
        if (LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u32ChnId, LDC_DBG_LOCK))
        {
            return MI_ERR_LDC_FAIL;
        }
        pstChnInfo = LDC_DBG_OPS->MI_LDC_COMMON_GetLdcChnInfo(u8DevId, u32ChnId);
        if (!pstChnInfo)
        {
            LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u32ChnId, LDC_DBG_UNLOCK);
            continue;
        }
        if (!pstChnInfo->stDisInfo.bCreated)
        {
            LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(pstChnInfo, 0, 0, LDC_DBG_UNLOCK);
            continue;
        }
        if (!bStart)
        {
            handle.OnPrintOut(handle, "\r\n------------------------  Start dump DIS CHN info ------------------------\n");
        }
        handle.OnPrintOut(handle, "%7s%10s%9s%13s%10s%11s%11s%10s%14s%14s\n", "ChnId", "bCreated", "disMode", "cmdqif", "motionLv", "sceneType",
                          "cropRatio", "sliceNum", "focalLengthX", "focalLengthY");
        if (pstChnInfo->stDisInfo.pstDisDevRes)
        {
            handle.OnPrintOut(handle, "%7u", u32ChnId);
            handle.OnPrintOut(handle, "%10u", pstChnInfo->stDisInfo.bCreated);
            handle.OnPrintOut(handle, "%9s", u8DisModeStr[pstChnInfo->pstDisPool->stDisalgoAttr.eDisMode]);
            handle.OnPrintOut(handle, "%13p", pstChnInfo->stDisInfo.pstDisDevRes->pstDisCmdQInf);
            pstDisAttr = &pstChnInfo->pstInternalChnParam->stViewPara[0].stDisAttr;
            handle.OnPrintOut(handle, "%10u", pstDisAttr->eMotionLevel);
            pstDisAttr = &pstChnInfo->pstInternalChnParam->stViewPara[0].stDisAttr;
            handle.OnPrintOut(handle, "%11s", u8DisSceneStr[pstDisAttr->eSceneType]);
            pstDisAttr = &pstChnInfo->pstInternalChnParam->stViewPara[0].stDisAttr;
            handle.OnPrintOut(handle, "%11u", pstDisAttr->u8CropRatio);
            pstDisAttr = &pstChnInfo->pstInternalChnParam->stViewPara[0].stDisAttr;
            handle.OnPrintOut(handle, "%10u", pstDisAttr->u32UserSliceNum);
            pstDisAttr = &pstChnInfo->pstInternalChnParam->stViewPara[0].stDisAttr;
            handle.OnPrintOut(handle, "%14u", pstDisAttr->u32FocalLengthX);
            pstDisAttr = &pstChnInfo->pstInternalChnParam->stViewPara[0].stDisAttr;
            handle.OnPrintOut(handle, "%14u", pstDisAttr->u32FocalLengthY);
        }
        handle.OnPrintOut(handle, "\n");
        handle.OnPrintOut(handle, "%9s%11s%13s\n", "TaskCnt", "HwDoneCnt", "AlgoDoneCnt");
        if (pstChnInfo->pstDisPool)
        {
            handle.OnPrintOut(handle, "%9d", (MI_U8)pstChnInfo->pstDisPool->s8SubmitNum);
            handle.OnPrintOut(handle, "%11d", (MI_U8)pstChnInfo->pstDisPool->s8WrSeqNum);
            handle.OnPrintOut(handle, "%13d", (MI_U8)pstChnInfo->pstDisPool->s8RdSeqNum);
        }
        handle.OnPrintOut(handle, "\n");
        LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(pstChnInfo, 0, 0, LDC_DBG_UNLOCK);
        handle.OnPrintOut(handle, "\r------------------------  End dump DIS CHN %d info ------------------------\n", u32ChnId);
        bStart = TRUE;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_DEBUG_ProcOnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo;
    MI_S32 s32Val;
    u32 u32Val;
    DRV_LDC_PARAM_INIT_T stLdcParam;

    u32Val = u8DevId;
    stLdcParam.u32Val = 0;
    stLdcParam.pVal = NULL;
    MI_BUG_ON(261, !handle.OnPrintOut);
    if ((*gp_stLdcDbgRes)->pstLdcModRes->u8InitCnt != 0)
    {
        CamOsTsemDown((*gp_stLdcDbgRes)->pstLdcModRes->stDevLock + u32Val);
    }
    pstDevInfo = LDC_DBG_OPS->MI_LDC_COMMON_GetLdcDevInfo(u8DevId, NULL);
    if (!pstDevInfo)
    {
        if ((*gp_stLdcDbgRes)->pstLdcModRes->u8InitCnt != 0)
        {
            CamOsTsemUp((*gp_stLdcDbgRes)->pstLdcModRes->stDevLock + u32Val);
        }
        handle.OnPrintOut(handle, "device has been destroyed\n");
        s32Val = MI_ERR_LDC_DEV_NOT_CREATE;
    }
    else
    {
        handle.OnPrintOut(handle, "\r\n-------------------------- start dump LDC DEV info --------------------------------\n" );
        handle.OnPrintOut(handle, "%7s%12s%8s%8s%11s%12s%13s\n", "DevId", "IRQ_Enable", "IsrCnt", "IsrNum", "TotBlkNum", "FramDonCnt", "Cmdqif");
        handle.OnPrintOut(handle, "%7d", u32Val);
        handle.OnPrintOut(handle, "%12d", pstDevInfo->bEnbaleIrq);
        handle.OnPrintOut(handle, "%8d", pstDevInfo->u32IsrCnt);
        handle.OnPrintOut(handle, "%8d", pstDevInfo->u32LdcIrqNum);
        handle.OnPrintOut(handle, "%11d", pstDevInfo->u32LdcTotalBlkNum);
        handle.OnPrintOut(handle, "%12d", pstDevInfo->u32FrameDoneCnt);
        handle.OnPrintOut(handle, "%13p", pstDevInfo->pstLdcCmdQInf);
        handle.OnPrintOut(handle, "\n");
        handle.OnPrintOut(handle, "\n%14s%14s%14s%14s%14s%14s%13s\n", "ClkMhz", "HalInFrmCnt", "HalDoneFrmCnt", "HalDoneBlkCnt", "HalIsrDoneCnt", "HalIsrErrCnt", "ProcessTime");
        LDC_DBG_OPS->DRV_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 8, &stLdcParam);
        handle.OnPrintOut(handle, "%14d", stLdcParam.u32Val);
        LDC_DBG_OPS->DRV_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 2, &stLdcParam);
        handle.OnPrintOut(handle, "%14d", stLdcParam.u32Val);
        LDC_DBG_OPS->DRV_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 3, &stLdcParam);
        handle.OnPrintOut(handle, "%14d", stLdcParam.u32Val);
        LDC_DBG_OPS->DRV_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 4, &stLdcParam);
        handle.OnPrintOut(handle, "%14d", stLdcParam.u32Val);
        LDC_DBG_OPS->DRV_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 6, &stLdcParam);
        handle.OnPrintOut(handle, "%14d", stLdcParam.u32Val);
        LDC_DBG_OPS->DRV_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 7, &stLdcParam);
        handle.OnPrintOut(handle, "%14d", stLdcParam.u32Val);
        LDC_DBG_OPS->DRV_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 10, &stLdcParam);
        handle.OnPrintOut(handle, "%13d", stLdcParam.u32Val);
        if ((*gp_stLdcDbgRes)->pstLdcModRes->u8InitCnt != 0)
        {
            CamOsTsemUp((*gp_stLdcDbgRes)->pstLdcModRes->stDevLock + u32Val);
        }
        handle.OnPrintOut(handle, "\r\n\n-------------------------- End dump LDC dev %d info --------------------------------\n", u32Val);
        _MI_LDC_DEBUG_DisDumpDevAttr(handle);
        s32Val = 0;
    }
    return s32Val;
}

static char *_MI_LDC_DEBUG_TransLdcMode2Str(MI_S32 mode)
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
        case LDC_MODE_DOORBELL:
            return "doorbell";
        default:
            return "unknown";
    }
}

static MI_S32 _MI_LDC_DEBUG_DumpChnTableInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U16 u16ChnId)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_LDC_RES_ViewRes_t *pstLdcViewRes;
    MI_LDC_BIN_Config_t *pstLdcViewBin;
    MI_LDC_BIN_Header_t *pstHeader;
    MI_LDC_BIN_BlkConfig_t *pstBlk;
    MI_U32 u32ChnId, u32ViewId, u32BlkId;

    handle.OnPrintOut(handle, "\nLDC Table Info:\n");
    for (u32ChnId = 0; u32ChnId < LDC_DBG_CHN_NUM; u32ChnId++)
    {
        pstLdcViewRes = NULL;
        if (LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u32ChnId, LDC_DBG_LOCK))
        {
            return MI_ERR_LDC_FAIL;
        }
        pstChnInfo = LDC_DBG_OPS->MI_LDC_COMMON_GetLdcChnInfo(u8DevId, u32ChnId);
        if (!pstChnInfo)
        {
            LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u32ChnId, LDC_DBG_UNLOCK);
            continue;
        }
        if (LDC_DBG_OPS->MI_LDC_RES_CopySuitableViewRes(pstChnInfo, (void **)&pstLdcViewRes, 0))
        {
            handle.OnPrintOut(handle, "Get chn[%d] ViewResources fail\n", u32ChnId);
            LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(pstChnInfo, 0, 0, LDC_DBG_UNLOCK);
            continue;
        }
        for (u32ViewId = 0; u32ViewId < LDC_DBG_VIEW_NUM; u32ViewId++)
        {
            if (!pstLdcViewRes || !pstLdcViewRes->stLdcViewInfo[u32ViewId].stLdcViewBinInfo.pVirAddr)
            {
                continue;
            }
            pstLdcViewBin = pstLdcViewRes->stLdcViewInfo[u32ViewId].stLdcViewBinInfo.pVirAddr;
            pstHeader     = &pstLdcViewBin->stHeader;
            handle.OnPrintOut(handle, "%7s%8s%6s%9s\n", "ChnId", "ViewId", "Mode", "NumRuns");
            handle.OnPrintOut(handle, "%7d", u32ChnId);
            handle.OnPrintOut(handle, "%8d", pstHeader->u32Id);
            handle.OnPrintOut(handle, "%6s", _MI_LDC_DEBUG_TransLdcMode2Str(pstHeader->stPreHeader.mode));
            handle.OnPrintOut(handle, "%9d", pstHeader->u32NumRuns);
            handle.OnPrintOut(handle, "\n%21s%21s%21s%13s\n", "InSize", "ViewSize", "OutSize", "ViewTime");
            handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstHeader->stLdcInputImage.u16StartX, pstHeader->stLdcInputImage.u16StartY,
                              pstHeader->stLdcInputImage.u16Width, pstHeader->stLdcInputImage.u16Height);
            handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstHeader->stLdcOutputImage.u16StartX, pstHeader->stLdcOutputImage.u16StartY,
                              pstHeader->stLdcOutputImage.u16Width, pstHeader->stLdcOutputImage.u16Height);
            handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstHeader->stSclOutImage.u16StartX, pstHeader->stSclOutImage.u16StartY,
                              pstHeader->stSclOutImage.u16Width, pstHeader->stSclOutImage.u16Height);
            handle.OnPrintOut(handle, "%11lluus", LDC_DBG_OPS->MI_LDC_COMMON_TimeDiff(&pstChnInfo->stDebug.stViewTime[u32ViewId]));
            handle.OnPrintOut(handle, "\n");
            if (pstHeader->u32NumRuns > 100)
            {
                handle.OnPrintOut(handle, "\nchn %d, view %d, blk num %d too much, procfs no support, printk to kmsg(debug level) \n", u32ChnId, u32ViewId,
                                  pstHeader->u32NumRuns);
                CamOsPrintf(KERN_DEBUG "\n====> ViewIndex:%d:\n", u32ViewId);
                CamOsPrintf(KERN_DEBUG "\n%9s%9s%21s%21s%21s%11s\n", "BlkId", "INV", "InBlk", "OutBlk", "SclBlk", "DeltaXY");
                for (u32BlkId = 0; u32BlkId < pstHeader->u32NumRuns; u32BlkId++)
                {
                    pstBlk = &pstLdcViewBin->stBlkConf[u32BlkId];
                    CamOsPrintf(KERN_DEBUG "(%07d)(%07d)(%04d,%04d,%04d,%04d)(%04d,%04d,%04d,%04d)(%04d,%04d,%04d,%04d)(%04d,%04d)\n", u32BlkId,
                                pstBlk->u8DirectInv, pstBlk->stInBlock.u16StartX, pstBlk->stInBlock.u16StartY, pstBlk->stInBlock.u16Width,
                                pstBlk->stInBlock.u16Height, pstBlk->stOutBlock.u16StartX, pstBlk->stOutBlock.u16StartY, pstBlk->stOutBlock.u16Width,
                                pstBlk->stOutBlock.u16Height, pstBlk->stSclBlock.u16StartX, pstBlk->stSclBlock.u16StartY, pstBlk->stSclBlock.u16Width,
                                pstBlk->stSclBlock.u16Height, pstBlk->stDeltaBase.u8DeltaBaseX, pstBlk->stDeltaBase.u8DeltaBaseY);
                }
                CamOsPrintf(KERN_DEBUG "\n");
                continue;
            }
            handle.OnPrintOut(handle, "\n%9s%9s%21s%21s%21s%11s\n", "BlkId", "INV", "InBlk", "OutBlk", "SclBlk", "DeltaXY");
            for (u32BlkId = 0; u32BlkId < pstHeader->u32NumRuns; u32BlkId++)
            {
                pstBlk = &pstLdcViewBin->stBlkConf[u32BlkId];
                handle.OnPrintOut(handle, "(%07d)", u32BlkId);
                handle.OnPrintOut(handle, "(%07d)", pstBlk->u8DirectInv);
                handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstBlk->stInBlock.u16StartX, pstBlk->stInBlock.u16StartY,
                                  pstBlk->stInBlock.u16Width, pstBlk->stInBlock.u16Height);
                handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstBlk->stOutBlock.u16StartX, pstBlk->stOutBlock.u16StartY,
                                  pstBlk->stOutBlock.u16Width, pstBlk->stOutBlock.u16Height);
                handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstBlk->stSclBlock.u16StartX, pstBlk->stSclBlock.u16StartY,
                                  pstBlk->stSclBlock.u16Width, pstBlk->stSclBlock.u16Height);
                handle.OnPrintOut(handle, "(%04d,%04d)", pstBlk->stDeltaBase.u8DeltaBaseX, pstBlk->stDeltaBase.u8DeltaBaseY);
                handle.OnPrintOut(handle, "\n");
            }
            handle.OnPrintOut(handle, "\n");
        }
        LDC_DBG_OPS->MI_LDC_RES_ReleaseViewRes(pstChnInfo, pstLdcViewRes);
        LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(pstChnInfo, 0, 0, LDC_DBG_UNLOCK);
    }
    return MI_SUCCESS;
}

static __always_inline char *_MI_LDC_DEBUG_WorkModeName(mi_ldc_ChnParam_t *pstChnParam)
{
    switch (pstChnParam->eWorkMode)
    {
        case MI_LDC_WORKMODE_LDC:
            return pstChnParam->bCustom ? "CusLdc" : "ldc";
        case MI_LDC_WORKMODE_LUT:
            return "lut";
        case MI_LDC_WORKMODE_DIS:
            return "dis";
        case MI_LDC_WORKMODE_PMF:
            return "pmf";
        case MI_LDC_WORKMODE_STITCH:
            return pstChnParam->bCustom ? "CusSti" : "stitch";
        case MI_LDC_WORKMODE_NIR:
            return pstChnParam->bCustom ? "CusNir" : "nir";
        case MI_LDC_WORKMODE_DPU:
            return pstChnParam->bCustom ? "CusDpu" : "dpu";
        case MI_LDC_WORKMODE_LDC_HORIZONTAL:
            return "ldcx";
        case MI_LDC_WORKMODE_DIS_LDC:
            return "dis+ldc";
        default:
            return "Unknown";
    }
}

static MI_S32 _MI_LDC_DEBUG_ProcOnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_U32 u32ChnId, u32PassId;
    MI_S32 s32Ret;

    MI_BUG_ON(741, !handle.OnPrintOut);
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump LDC CHN info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%10s%8s%8s%8s%7s%7s%10s%11s%6s\n", "ChnId", "Workmode", "Status", "InputW", "InputH", "Pixel", "Stride", "InBufCnt",
                      "InTodoCnt", "Atom");
    for (u32ChnId = 0; u32ChnId < LDC_DBG_CHN_NUM; u32ChnId++)
    {
        if (LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u32ChnId, LDC_DBG_LOCK))
        {
            return MI_ERR_LDC_FAIL;
        }
        pstChnInfo = LDC_DBG_OPS->MI_LDC_COMMON_GetLdcChnInfo(u8DevId, u32ChnId);
        if (!pstChnInfo)
        {
            LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u32ChnId, LDC_DBG_UNLOCK);
            continue;
        }
        handle.OnPrintOut(handle, "%7d", u32ChnId);
        handle.OnPrintOut(handle, "%10s", _MI_LDC_DEBUG_WorkModeName(pstChnInfo->pstInternalChnParam));
        handle.OnPrintOut(handle, "%8d", pstChnInfo->eStatus);
        handle.OnPrintOut(handle, "%8d", pstChnInfo->stSrcWin.u16Width);
        handle.OnPrintOut(handle, "%8d", pstChnInfo->stSrcWin.u16Height);
        handle.OnPrintOut(handle, "%7d", pstChnInfo->stSrcWin.ePixelFormat);
        handle.OnPrintOut(handle, "%7d", pstChnInfo->stSrcWin.u32Stride[0]);
        handle.OnPrintOut(handle, "%10llu", pstChnInfo->u64GetInputBufferCnt);
        handle.OnPrintOut(handle, "%11llu", pstChnInfo->u64GetInputBufferTodoCnt);
        handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstChnInfo->stAtomTask));
        handle.OnPrintOut(handle, "\n");
        LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(pstChnInfo, 0, 0, LDC_DBG_UNLOCK);
    }
    handle.OnPrintOut(handle, "\n");
    handle.OnPrintOut(handle, "\n%11s%11s%11s%11s%11s\n", "PassId", "PreTEnq", "EnqTDeq", "Process", "ClrPad");
    for (u32ChnId = 0; u32ChnId < LDC_DBG_CHN_NUM; u32ChnId++)
    {
        if (LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u32ChnId, LDC_DBG_LOCK))
        {
            return MI_ERR_LDC_FAIL;
        }
        pstChnInfo = LDC_DBG_OPS->MI_LDC_COMMON_GetLdcChnInfo(u8DevId, u32ChnId);
        if (!pstChnInfo)
        {
            LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u32ChnId, LDC_DBG_UNLOCK);
            continue;
        }
        for (u32PassId = 0; u32PassId < LDC_DBG_PASS_NUM; u32PassId++)
        {
            handle.OnPrintOut(handle, "%9d", u32PassId);
            handle.OnPrintOut(handle, "%9lluus", LDC_DBG_OPS->MI_LDC_COMMON_TimeDiff(&pstChnInfo->stDebug.stPrepareDoneTime[u32PassId]));
            handle.OnPrintOut(handle, "%9lluus", LDC_DBG_OPS->MI_LDC_COMMON_TimeDiff(&pstChnInfo->stDebug.stFrameDoneTime[u32PassId]));
            handle.OnPrintOut(handle, "%9lluus", LDC_DBG_OPS->MI_LDC_COMMON_TimeDiff(&pstChnInfo->stDebug.stProcessTime[u32PassId]));
            handle.OnPrintOut(handle, "%9lluus", LDC_DBG_OPS->MI_LDC_COMMON_TimeDiff(&pstChnInfo->stDebug.stLdcClearPadding[u32PassId]));
            handle.OnPrintOut(handle, "\n");
        }
        LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(pstChnInfo, 0, 0, LDC_DBG_UNLOCK);
    }
    s32Ret = _MI_LDC_DEBUG_DumpChnTableInfo(handle, u8DevId, u32ChnId);
    handle.OnPrintOut(handle, "\r\n-------------------------- End dump LDC CHN info -------------------------------\n");
    _MI_LDC_DEBUG_DisDumpChannelAttr(handle, u8DevId);
    return s32Ret;
}

static MI_S32 _MI_LDC_DEBUG_ProcOnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return 0;
}

static MI_S32 _MI_LDC_DEBUG_ProcOnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_S32 s32Val;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_U16 u16Val;
    char *pcVal;
    MI_SYS_PixelFormat_e ePixelFormat;
    char *pcVal2;
    u32 u32Val;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo2;
    int v0_00;

    MI_BUG_ON(833, !handle.OnPrintOut);
    v0_00 = 0;
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump LDC OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%7s%8s%9s%7s%9s%9s%15s%13s%18s%5s%8s\n", "ChnId", "PortId", "PlaneId", "Pixel", "OutputW", "OutputH", "GetOputBufCnt", "FailOBufCnt", "FinishOputBufCnt", "FPS", "OVTcnt");
    do
    {
        u16Val = (MI_U16)v0_00;
        s32Val = LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u16Val, 2);
        if (s32Val != 0)
        {
            return MI_ERR_LDC_FAIL;
        }
        pstChnInfo = LDC_DBG_OPS->MI_LDC_COMMON_GetLdcChnInfo(u8DevId, u16Val);
        if (!pstChnInfo)
        {
            LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u16Val, 3);
        }
        else
        {
            pstChnInfo2 = pstChnInfo;
            for (u32Val = 0; (u32Val < pstChnInfo->stOutPortInfo[0].u32PlaneNum && (u32Val != 8)); u32Val++)
            {
                if ((u32Val & 0xff) == 0)
                {
                    handle.OnPrintOut(handle, "%7d", v0_00);
                    pcVal = "%8d";
                    pcVal2 = NULL;
                }
                else
                {
                    handle.OnPrintOut(handle, "%7s", " ");
                    pcVal2 = " ";
                    pcVal = "%8s";
                }
                handle.OnPrintOut(handle, pcVal, pcVal2);
                handle.OnPrintOut(handle, "%9d", u32Val);
                ePixelFormat = pstChnInfo2->stOutPortInfo[0].stPortMode.ePixelFmt;
                switch (ePixelFormat)
                {
                    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                        pcVal2 = "420SP";
                        break;
                    case E_MI_SYS_PIXEL_FRAME_GRAY8:
                        pcVal2 = "GRAY";
                        break;
                    case E_MI_SYS_PIXEL_FRAME_ARGB8888:
                        pcVal2 = "ARGB";
                        break;
                    case E_MI_SYS_PIXEL_FRAME_BGRA8888:
                        pcVal2 = "BGRA";
                        break;
                    case E_MI_SYS_PIXEL_FRAME_ABGR8888:
                        pcVal2 = "ABGR";
                        break;
                    default:
                        pcVal2 = "ERR";
                        break;
                }
                handle.OnPrintOut(handle, "%7s", pcVal2);
                handle.OnPrintOut(handle, "%9d", (u32)pstChnInfo2->stOutPortInfo[0].stPortMode.u16Width);
                handle.OnPrintOut(handle, "%9d", (u32)pstChnInfo2->stOutPortInfo[0].stPortMode.u16Height);
                if ((u32Val & 0xff) == 0)
                {
                    handle.OnPrintOut(handle, "%15llu", pstChnInfo->stOutPortInfo[0].u64GetOutputBufferCnt);
                    handle.OnPrintOut(handle, "%13llu", pstChnInfo->stOutPortInfo[0].u64GetOutputBuffFailCnt);
                    handle.OnPrintOut(handle, "%18llu", pstChnInfo->stOutPortInfo[0].u64FinishOutputBufferCnt);
                    handle.OnPrintOut(handle, "%5d", (u32)pstChnInfo->stOutPortInfo[0].u16PortFps);
                    handle.OnPrintOut(handle, "%8llu", pstChnInfo->stOutPortInfo[0].u64OverTimeCnt);
                }
                pstChnInfo2 = (MI_LDC_IMPL_ChnInfo_t *)&pstChnInfo2->bAttached;
                handle.OnPrintOut(handle, "\n");
            }
            LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(pstChnInfo, 0, 0, LDC_DBG_UNLOCK);
        }
        v0_00++;
    } while (v0_00 != 0x10);
    handle.OnPrintOut(handle, "\r\n-------------------------- End dump LDC OUTPUT PORT info -------------------------\n");
    return 0;
}

static MI_S32 _MI_LDC_DEBUG_DisBypassAlgoResult(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_U16 u16Val;
    u32 u32Val;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    u32 u32Val2;
    MI_S32 s32Val;

    MI_BUG_ON(906, !handle.OnPrintOut);
    if (argc == 3)
    {
        u32Val = CamOsStrtoul((char *)args[1], NULL, 10);
        u16Val = (MI_U16)u32Val;
        s32Val = LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u16Val, 2);
        if (s32Val == 0)
        {
            pstChnInfo = LDC_DBG_OPS->MI_LDC_COMMON_GetLdcChnInfo(u8DevId, u16Val);
            if (!pstChnInfo)
            {
                LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u16Val, 3);
                s32Val = MI_ERR_LDC_CHN_NOT_CREATE;
            }
            else
            {
                u32Val2 = CamOsStrtoul((char *)args[2], NULL, 10);
                ((pstChnInfo->pstDisPool)->stDisalgoAttr).bGMEBypass = u32Val2 != 0;
                handle.OnPrintOut(handle, "dev[%d] chn[%d] bypass[%u] dis algo result\n", u8DevId, u32Val & 0xffff, (u32)(u32Val2 != 0));
                LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(pstChnInfo, 0, 0, LDC_DBG_UNLOCK);
                s32Val = 0;
            }
        }
        else
        {
            s32Val = MI_ERR_LDC_DEV_NOT_CREATE;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", (u32)argc);
        s32Val = MI_ERR_LDC_ILLEGAL_PARAM;
    }
    return s32Val;
}

static MI_S32 _MI_LDC_DEBUG_DisSetAlgoLogLevel(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    char **argv = (char **)args;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_LDC_IMPL_DisDevRes_t *pstDisDevRes;
    MI_U32 u32LogLevel;
    MI_U16 u16ChnId;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_BUG_ON(948, !handle.OnPrintOut);
    if (argc != 3)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    u16ChnId = CamOsStrtoul(argv[1], NULL, 10);
    if (LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u16ChnId, LDC_DBG_LOCK))
    {
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }
    pstChnInfo = LDC_DBG_OPS->MI_LDC_COMMON_GetLdcChnInfo(u8DevId, u16ChnId);
    if (!pstChnInfo)
    {
        LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u16ChnId, LDC_DBG_UNLOCK);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }
    pstDisDevRes = pstChnInfo->stDisInfo.pstDisDevRes;
    if (!pstDisDevRes || pstDisDevRes->u32MagicNumber != 0x56566667)
    {
        handle.OnPrintOut(handle, "The Dis modules is not create\n");
        s32Ret = MI_ERR_LDC_DEV_NOT_CREATE;
        goto exit;
    }
    u32LogLevel = CamOsStrtol(argv[2], NULL, 10);
    if (pstDisDevRes->eDisMode >= MI_LDC_DIS_GYRO)
    {
        pstChnInfo->pstDisPool->stDisalgoAttr.s32EisLogLevel = u32LogLevel;
    }
    else if (u32LogLevel <= 3)
    {
        pstChnInfo->pstDisPool->stDisalgoAttr.u8LogLevel = u32LogLevel;
    }
    else
    {
        handle.OnPrintOut(handle, "dev[%d] chn[%d] logLv[%d] set fail!!!!!\n", u8DevId, u16ChnId, u32LogLevel);
        goto exit;
    }
    handle.OnPrintOut(handle, "dev[%d] chn[%d] logLv[%d] set success\n", u8DevId, u16ChnId, u32LogLevel);
exit:
    LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(pstChnInfo, 0, 0, LDC_DBG_UNLOCK);
    return s32Ret;
}

static MI_S32 _MI_LDC_DEBUG_ProcOnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_BUG_ON(1253, !handle.OnPrintOut);
    handle.OnPrintOut(handle, "Support Command:\n");
    handle.OnPrintOut(handle, " Dump Input/OutPut File:\n");
    handle.OnPrintOut(handle, "\t echo dumpinputtask [chnid, passid, cnt, path] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u8DevId);
    handle.OnPrintOut(handle, "\t echo dumpoutputtask [chnid, passid, cnt, path] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u8DevId);
    handle.OnPrintOut(handle, " Dump Algo File:\n");
    handle.OnPrintOut(handle, "\t echo dumpalgobin [chnid, blk/viewid/all, path] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u8DevId);
    handle.OnPrintOut(handle, "config dis bypass algo result:\n");
    handle.OnPrintOut(handle, "\techo dis_bypass [chn_id on/off(0-off, 1-on)] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u8DevId);
    handle.OnPrintOut(handle, "set dis log level about algo:\n");
    handle.OnPrintOut(handle, "\techo dis_loglv [chn_id loglv(0:nothing 1:err 2:wrn: 3:info)] > /proc/mi_modules/mi_ldc/mi_ldc%d\n" ,u8DevId);
    return 0;
}

static MI_S32 _MI_LDC_DEBUG_ProcDumpInputTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_S32 s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
    char **argv = (char **)args;
    MI_U16 u16FileNum;
    MI_U16 u16ChnId;
    MI_U8 u8PassId;

    if (argc != 5)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    u16ChnId = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
    if (LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u16ChnId, LDC_DBG_LOCK) != MI_SUCCESS)
    {
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }
    pstChnInfo = LDC_DBG_OPS->MI_LDC_COMMON_GetLdcChnInfo(u8DevId, u16ChnId);
    if (!pstChnInfo)
    {
        LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u16ChnId, LDC_DBG_UNLOCK);
        handle.OnPrintOut(handle, "Chn %d not created.\n", u16ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }
    u8PassId = CamOsStrtoul(argv[2], NULL, 10);
    if (u8PassId >= 3)
    {
        handle.OnPrintOut(handle, "Invalid PassId %d.\n", u16ChnId);
        goto exit;
    }
    u16FileNum = CamOsStrtoul(argv[3], NULL, 10);
    if (u16FileNum == 0xffff)
    {
        handle.OnPrintOut(handle, "argv[3] is %d error[0~65535].\n", u16FileNum);
        goto exit;
    }
    pstChnInfo->stDebug.s32DumpInStrmCnt[u8PassId] = u16FileNum;
    if (CamOsStrlen(argv[4]) + LDC_DUMP_NAME_LEN > LDC_DUMP_PATH_LEN)
    {
        handle.OnPrintOut(handle, "filepath %s lenth > %d.\n", argv[4] + LDC_DUMP_NAME_LEN, LDC_DUMP_PATH_LEN);
        goto exit;
    }
    CamOsStrncpy((char *)pstChnInfo->stDebug.s8DumpInStrmPath, argv[4], LDC_DUMP_PATH_LEN - 1);
    handle.OnPrintOut(handle, "ChnID %d PassID %d DumpTaskFileNum %d filepath %s \n", u16ChnId, u8PassId, pstChnInfo->stDebug.s32DumpInStrmCnt[u8PassId], pstChnInfo->stDebug.s8DumpInStrmPath);
    s32Ret = MI_SUCCESS;
exit:
    LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(pstChnInfo, 0, 0, LDC_DBG_UNLOCK);
    return s32Ret;
}

static MI_S32 _MI_LDC_DEBUG_ProcDumpOutputTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_S32 s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
    char **argv = (char **)args;
    MI_U16 u16FileNum;
    MI_U16 u16ChnId;
    MI_U8 u8PassId;

    if (argc != 5)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    u16ChnId = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
    if (LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u16ChnId, LDC_DBG_LOCK) != MI_SUCCESS)
    {
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }
    pstChnInfo = LDC_DBG_OPS->MI_LDC_COMMON_GetLdcChnInfo(u8DevId, u16ChnId);
    if (!pstChnInfo)
    {
        LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u16ChnId, LDC_DBG_UNLOCK);
        handle.OnPrintOut(handle, "Chn %d not created.\n", u16ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }
    u8PassId = CamOsStrtoul(argv[2], NULL, 10);
    if (u8PassId >= 3)
    {
        handle.OnPrintOut(handle, "Invalid PassId %d.\n", u16ChnId);
        goto exit;
    }
    u16FileNum = CamOsStrtoul(argv[3], NULL, 10);
    if (u16FileNum == 0xffff)
    {
        handle.OnPrintOut(handle, "argv[3] is %d error[0~65535].\n", u16FileNum);
        goto exit;
    }
    pstChnInfo->stDebug.s32DumpOutStrmCnt[u8PassId] = u16FileNum;
    if (CamOsStrlen(argv[4]) + LDC_DUMP_NAME_LEN > LDC_DUMP_PATH_LEN)
    {
        handle.OnPrintOut(handle, "filepath %s lenth > %d.\n", argv[4] + LDC_DUMP_NAME_LEN, LDC_DUMP_PATH_LEN);
        goto exit;
    }
    CamOsStrncpy((char *)pstChnInfo->stDebug.s8DumpOutStrmPath, argv[4], LDC_DUMP_PATH_LEN - 1);
    handle.OnPrintOut(handle, "ChnID %d PassID %d DumpTaskFileNum %d filepath %s \n", u16ChnId, u8PassId, pstChnInfo->stDebug.s32DumpOutStrmCnt[u8PassId], pstChnInfo->stDebug.s8DumpOutStrmPath);
    s32Ret = MI_SUCCESS;
exit:
    LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(pstChnInfo, 0, 0, LDC_DBG_UNLOCK);
    return s32Ret;
}

static MI_S32 _MI_LDC_DEBUG_ProcDumpAlgoBin(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    char **argv = (char **)args;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_LDC_RES_ViewRes_t *pstLdcViewRes = NULL;
    MI_LDC_BIN_Config_t *pstBinConfig;
    MI_LDC_BIN_BlkConfig_t *pstBlk;
    char as8FileName[128] = {0};
    char *path;
    void *pVirAddr;
    MI_U16 u16ChnId;
    MI_U32 u32BufSize, u32ViewId, u32BlkId, u32Index;

    if (argc != 4)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    u16ChnId = CamOsStrtoul(argv[1], NULL, 10);
    if (CamOsStrncasecmp(argv[2], "all", 3) == 0)
    {
        u32ViewId = LDC_DBG_VIEW_ALL;
    }
    else
    {
        u32ViewId = CamOsStrtoul(argv[2], NULL, 10);
    }
    path = argv[3];
    CamOsSprintf(as8FileName, "/ldc_chn%d_view%02d_table.bin", u16ChnId, LDC_DBG_VIEW_NUM);
    if (CamOsStrlen(argv[3]) + CamOsStrlen(as8FileName) > sizeof(as8FileName))
    {
        handle.OnPrintOut(handle, "File Name Invalid: len (%d %d %d).\n", CamOsStrlen(as8FileName), CamOsStrlen(argv[3]), CamOsStrlen(as8FileName));
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    if (LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u16ChnId, LDC_DBG_LOCK))
    {
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }
    pstChnInfo = LDC_DBG_OPS->MI_LDC_COMMON_GetLdcChnInfo(u8DevId, u16ChnId);
    if (!pstChnInfo)
    {
        LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, u16ChnId, LDC_DBG_UNLOCK);
        handle.OnPrintOut(handle, "Chn %d not created.\n", u16ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }
    if (LDC_DBG_OPS->MI_LDC_RES_CopySuitableViewRes(pstChnInfo, (void **)&pstLdcViewRes, 0))
    {
        LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(pstChnInfo, 0, 0, LDC_DBG_UNLOCK);
        handle.OnPrintOut(handle, "Ldc Chn%d Cannot Find ViewCfg.\n", u16ChnId);
        return MI_ERR_LDC_FAIL;
    }
    for (u32Index = 0; u32Index < pstLdcViewRes->s32PrivateCnt; u32Index++)
    {
        if (pstLdcViewRes->stPrivateRes[u32Index].pVirAddr && pstLdcViewRes->stPrivateRes[u32Index].u32BufSize)
        {
            handle.OnPrintOut(handle, "Ldc Chn%d Private buff[%d] not found\n", u16ChnId, u32Index);
            continue;
        }
        if (pstChnInfo->pstInternalChnParam->eWorkMode == MI_LDC_WORKMODE_STITCH)
        {
            CamOsSprintf(as8FileName, "%s/ldc_chn%d_regionInfo.bin", path, u16ChnId);
        }
        else
        {
            CamOsSprintf(as8FileName, "%s/ldc_chn%d_private%d.bin", path, u16ChnId, u32Index);
        }
        LDC_DBG_OPS->MI_LDC_COMMON_WriteFile(as8FileName, pstLdcViewRes->stPrivateRes[u32Index].pVirAddr,
                                             pstLdcViewRes->stPrivateRes[u32Index].u32BufSize, 0);
    }
    for (u32Index = 0; u32Index < LDC_DBG_VIEW_NUM; u32Index++)
    {
        LDC_DBIN_CfgBinHeader_t stHeader = {.u32MagicNumber = 0x66666666, .u16BinCount = 1};

        pstBinConfig = pstLdcViewRes->stLdcViewInfo[u32Index].stLdcViewBinInfo.pVirAddr;
        u32BufSize   = pstLdcViewRes->stLdcViewInfo[u32Index].stLdcViewBinInfo.u32BufSize;
        if (!pstBinConfig || !u32BufSize)
        {
            if (u32ViewId == u32Index)
            {
                handle.OnPrintOut(handle, "Ldc Chn%d Cannot find view %d\n", u16ChnId, u32ViewId);
            }
            continue;
        }
        if (pstBinConfig->stHeader.u32Id != u32ViewId && u32ViewId != LDC_DBG_VIEW_ALL)
        {
            handle.OnPrintOut(handle, "Ldc Dump View:%d bypass.\n", u32Index);
            continue;
        }
        handle.OnPrintOut(handle, "Ldc Dump View:%d NumRuns:%d size:%d.\n", u32Index, pstBinConfig->stHeader.u32NumRuns, u32BufSize);
        CamOsSprintf(as8FileName, "%s/ldc_chn%d_view%d_table.bin", path, u16ChnId, u32Index);
        LDC_DBG_OPS->MI_LDC_COMMON_WriteFile(as8FileName, pstBinConfig, u32BufSize, 0);
        pVirAddr = CamOsMemCalloc(1, u32BufSize + sizeof(stHeader));
        if (pVirAddr)
        {
            stHeader.u32BufSize = u32BufSize;
            CamOsMemcpy(pVirAddr, &stHeader, sizeof(stHeader));
            CamOsMemcpy((MI_U8 *)pVirAddr + sizeof(stHeader), pstBinConfig, u32BufSize);
            CamOsSprintf(as8FileName, "%s/ldc_chn%d_view%d_table.header.bin", path, u16ChnId, u32Index);
            LDC_DBG_OPS->MI_LDC_COMMON_WriteFile(as8FileName, pVirAddr, u32BufSize + sizeof(stHeader), 0);
            CamOsMemRelease(pVirAddr);
        }
        u32BufSize = pstLdcViewRes->stLdcViewInfo[u32Index].stLdcTileBufInfo.u32BufSize;
        pVirAddr   = pstLdcViewRes->stLdcViewInfo[u32Index].stLdcTileBufInfo.pVirAddr;
        CamOsSprintf(as8FileName, "%s/ldc_chn%d_view%d_tile.bin", path, u16ChnId, u32Index);
        LDC_DBG_OPS->MI_LDC_COMMON_WriteFile(as8FileName, pVirAddr, u32BufSize, 0);
        for (u32BlkId = 0; u32BlkId < pstBinConfig->stHeader.u32NumRuns; u32BlkId++)
        {
            pstBlk = &pstBinConfig->stBlkConf[u32BlkId];
            handle.OnPrintOut(handle, "Mask(off:%d sz:%d) del(off:%d sz:%d)\n", pstBlk->stMaskDesc.u32MaskOffset, pstBlk->stMaskDesc.u32MaskSize,
                              pstBlk->stDeltaDesc.u32DeltaOffset, pstBlk->stDeltaDesc.u32DeltaSize);
            CamOsSprintf(as8FileName, "%s/ldc_chn%d_view%d_blk%d_mask_table.bin", path, u16ChnId, u32Index, u32BlkId);
            LDC_DBG_OPS->MI_LDC_COMMON_WriteFile(as8FileName, (MI_U8 *)pstBinConfig + pstBlk->stMaskDesc.u32MaskOffset,
                                                 pstBlk->stMaskDesc.u32MaskSize, 0);
            CamOsSprintf(as8FileName, "%s/ldc_chn%d_view%d_blk%d_delta_table.bin", path, u16ChnId, u32Index, u32BlkId);
            LDC_DBG_OPS->MI_LDC_COMMON_WriteFile(as8FileName, (MI_U8 *)pstBinConfig + pstBlk->stDeltaDesc.u32DeltaOffset,
                                                 pstBlk->stDeltaDesc.u32DeltaSize, 0);
        }
    }
    handle.OnPrintOut(handle, "\n");
    LDC_DBG_OPS->MI_LDC_RES_ReleaseViewRes(pstChnInfo, pstLdcViewRes);
    LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(pstChnInfo, 0, 0, LDC_DBG_UNLOCK);
    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_DEBUG_ForceTimeOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    u32 u32Val;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    u32 u32Val2;
    MI_S32 s32Val;

    if (argc == 3)
    {
        u32Val = CamOsStrtoul((char *)args[1], NULL, 10);
        u32Val = u32Val & 0xff;
        s32Val = LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(NULL, u8DevId, (MI_U16)u32Val, 2);
        if (s32Val == 0)
        {
            pstChnInfo = LDC_DBG_OPS->MI_LDC_COMMON_GetLdcChnInfo(u8DevId, (MI_U16)u32Val);
            if (!pstChnInfo)
            {
                handle.OnPrintOut(handle, "Chn %d not created.\n", u32Val);
                s32Val = MI_ERR_LDC_CHN_NOT_CREATE;
            }
            else
            {
                u32Val2 = CamOsStrtoul((char *)args[2], NULL, 10);
                u32Val2 = u32Val2 & 0xff;
                if (u32Val2 < 3)
                {
                    pstChnInfo->stDebug.bForceSetCmdqTimeOut[u32Val2] = 1;
                    handle.OnPrintOut(handle, "ChnID %d: Pass:%d ForceSetCmdqTimeOut\n", u32Val, u32Val2);
                    s32Val = 0;
                }
                else
                {
                    handle.OnPrintOut(handle, "Invalid PassId %d.\n", u32Val);
                    s32Val = MI_ERR_LDC_ILLEGAL_PARAM;
                }
            }
            LDC_DBG_OPS->MI_LDC_COMMON_ChannelLockOperate(pstChnInfo, 0, 0, LDC_DBG_UNLOCK);
        }
        else
        {
            s32Val = MI_ERR_LDC_DEV_NOT_CREATE;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", (u32)argc);
        s32Val = MI_ERR_LDC_ILLEGAL_PARAM;
    }
    return s32Val;
}

static MI_S32 _MI_LDC_DEBUG_RegisterDebugCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    int s32Val;
    char *pcVal;
    mi_sys_ModuleDevProcDbgFsCmd_t *pstModuleDevProcDbgFsCmd;
    int s32Val2;
    MI_U8 *pu8Val;
    MI_S32 (*fpCb)(MI_SYS_DEBUG_HANDLE_t, MI_U8, MI_U8, MI_U8 **, void *);

    pstModuleDevProcDbgFsCmd = g_astLdcDbgFsCmds;
    s32Val2 = 0;
    do
    {
        fpCb = pstModuleDevProcDbgFsCmd->fpExecCmd;
        if (fpCb)
        {
            pu8Val = *argv;
            pcVal = pstModuleDevProcDbgFsCmd->pu8Cmd;
            u32Val = CamOsStrlen((char *)pu8Val);
            s32Val = CamOsStrncmp((char *)pu8Val, pcVal, u32Val);
            if (s32Val == 0)
            {
                (*fpCb)(handle, u8DevId, argc, argv, pUsrData);
                return 0;
            }
        }
        s32Val2++;
        pstModuleDevProcDbgFsCmd++;
    } while (s32Val2 != 7);
    DBG_ERR(1695, "no parsed cmd\n");
    _MI_LDC_DEBUG_ProcOnHelp(handle, u8DevId, argc, argv, pUsrData);
    return 0;
}

static void _MI_LDC_DbgHalProcInit(void)
{
    HalLdcProcInit();
    if (HalMultibandProcInit)
    {
        HalMultibandProcInit();
    }
    if (HalDisProcInit)
    {
        HalDisProcInit();
    }
}

static void _MI_LDC_DbgHalProcDeInit(void)
{
    HalLdcProcDeInit();
    if (HalMultibandProcDeInit)
    {
        HalMultibandProcDeInit();
    }
    if (HalDisProcDeInit)
    {
        HalDisProcDeInit();
    }
}

void MI_DEBUG_Ldc_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;
    MI_S32 s32Val;

    pRegFunc = CamOsMemAlloc(0x20);
    if (!pRegFunc)
    {
        DBG_ERR(1736, "fail to alloc mem\n");
        return;
    }
    CamOsMemset(pRegFunc, 0, 0x20);
    pRegFunc->OnDumpDevAttr = _MI_LDC_DEBUG_ProcOnDumpDevAttr;
    pRegFunc->OnDumpChannelAttr = _MI_LDC_DEBUG_ProcOnDumpChannelAttr;
    pRegFunc->OnDumpInputPortAttr = _MI_LDC_DEBUG_ProcOnDumpInputPortAttr;
    pRegFunc->OnDumpOutPortAttr = _MI_LDC_DEBUG_ProcOnDumpOutPortAttr;
    pRegFunc->OnExecCmd = _MI_LDC_DEBUG_RegisterDebugCmd;
    pRegFunc->OnDbgHalInit = _MI_LDC_DbgHalProcInit;
    pRegFunc->OnDbgHalDeInit = _MI_LDC_DbgHalProcDeInit;
    s32Val = MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_LDC, pRegFunc, (void ***)&gp_stLdcDbgRes);
    if (s32Val == 0)
    {
        if (gp_stLdcDbgRes)
        {
            CamOsMemRelease(pRegFunc);
            CamOsPrintf("\0015mi ldc debug init success\n");
            return;
        }
        CamOsMemRelease(pRegFunc);
        DBG_ERR(1764, "ldc debug param set fail\n");
    }
    else
    {
        CamOsMemRelease(pRegFunc);
        DBG_ERR(1758, "ldc debug ops register fail\n");
    }
}

void MI_DEBUG_Ldc_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_LDC);
    CamOsPrintf("\0015mi ldc debug deinit success\n");
}
