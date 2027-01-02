#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_internal_rel.h"
#include "mhal_cmdq.h"
#include "../sys/mi_sys_common_param.h"
#include "dummy/mi_dummy_internal_datatype.h"
#include "mi_dummy_impl_datatype.h"
#include "mi_dummy_impl.h"

#define MI_PRINT_MATCH IS_PRINT_MATCH_dummy

MI_BOOL IS_PRINT_MATCH_dummy(int level, const char *file, const char *func);

#define DUMMY_MAX_DEV_NUM      4
#define DUMMY_MAX_CHN_NUM      8
#define DUMMY_CMDQ_TIMEOUT_GAP 2
#define DUMMY_CMDQ_EVENT       42
#define DUMMY_RAM_SIZE         0x400
#define DUMMY_CMDQ_SIZE        0x200
#define DUMMY_ISP_CMDQ_SIZE    0x176c0
#define DUMMY_MIU_CLIENT_ID    0x72
#define DUMMY_BIND_MODES       (E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_RING)

int ramSize         = DUMMY_RAM_SIZE;
int eRamTypeCfg     = E_MI_SYS_NEND_DRAM;
int cmdqtimeout_gap = DUMMY_CMDQ_TIMEOUT_GAP;
int event_cmd       = DUMMY_CMDQ_EVENT;

int eRamInDev0;
int ramSizeInDev0;
int eRamInDev1;
int ramSizeInDev1;

typedef struct MI_DUMMY_IMPL_HwTimer_s
{
    CamOsSpinlock_t timerCntSpinlock;
    MI_U16          u16TaskWoringCnt;
    MI_U32          u32TaskEnqueueFence;
    MI_U32          u32TaskDoneFence;
    MI_S32          s32TimerCnt;
    MI_U32          u32TimeMs;
} MI_DUMMY_IMPL_HwTimer_t;

typedef struct MI_DUMMY_IMPL_ChnRes_s
{
    MI_BOOL                        bStart;
    MI_U32                         u32ChnId;
    MI_SYS_BufDataType_e           eBufType;
    mi_dummy_PipeMode_e            ePipeMode;
    struct MI_DUMMY_IMPL_DevRes_s *pstDevRes;
} MI_DUMMY_IMPL_ChnRes_t;

typedef struct MI_DUMMY_IMPL_DevPassRes_s
{
    MI_U8                          u8PassId;
    mi_sys_DevPassOpsInfo_t        stDevPassOpsInfo;
    struct MI_DUMMY_IMPL_DevRes_s *pstDevRes;
} MI_DUMMY_IMPL_DevPassRes_t;

typedef struct MI_DUMMY_IMPL_DevRes_s
{
    MI_U8                      initTimes;
    MI_BOOL                    bNeedCmdq;
    MI_ModuleId_e              eModuleId;
    MI_U8                      u8DevId;
    MI_U32                     u32ChnNum;
    MI_U32                     u32ISRNum;
    CamOsTimer_t               fake_isr;
    CamOsAtomic_t              DevEnqueueTaskCnt;
    MI_DUMMY_IMPL_ChnRes_t *   pastChnRes[DUMMY_MAX_CHN_NUM];
    CamOsMemCache_t            ChnResCachep;
    MI_DUMMY_IMPL_DevPassRes_t stDevPassRes;
    MI_SYS_DRV_HANDLE          hMiDev;
    void *                     pHwTimerHandle;
    MI_DUMMY_IMPL_HwTimer_t    stHwTimer;
} MI_DUMMY_IMPL_DevRes_t;

MI_DUMMY_IMPL_DevRes_t g_stDevRes[E_MI_MODULE_ID_MAX][DUMMY_MAX_DEV_NUM];

#define DUMMY_CHECK_DEVID(line, dev)                                    \
    do                                                                  \
    {                                                                   \
        if ((dev) >= DUMMY_MAX_DEV_NUM)                                 \
        {                                                               \
            DBG_ERR(line, "DevId is invalid! DevId = %u.\n", dev);      \
            return MI_ERR_SYS_FAILED;                                   \
        }                                                               \
    } while (0)

#define DUMMY_CHECK_CHNID(line, chn)                                    \
    do                                                                  \
    {                                                                   \
        if ((chn) >= DUMMY_MAX_CHN_NUM)                         \
        {                                                               \
            DBG_ERR(line, "Chnid is invalid! Chnid = %u.\n", chn);      \
            return MI_ERR_SYS_FAILED;                                   \
        }                                                               \
    } while (0)

MI_S32 MI_DUMMY_IMPL_UTDemo(unsigned int data)
{
    CamOsPrintf("CALL %s success, data = %d\n", __FUNCTION__, data);
    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_Insmod(void)
{
    CamOsMemset(g_stDevRes, 0, sizeof(g_stDevRes));

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_MsDelay(MI_U32 ms)
{
    CamOsMsDelay(ms);
    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_CreateChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    DUMMY_CHECK_DEVID(142, u32DevId);
    DUMMY_CHECK_CHNID(143, u32Chnid);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    if (pstDevRes->u32ChnNum >= DUMMY_MAX_CHN_NUM)
    {
        DBG_ERR(149, "max chn num[%d] has been created\n", pstDevRes->u32ChnNum);
        return MI_ERR_SYS_FAILED;
    }
    if (pstDevRes->pastChnRes[u32Chnid])
    {
        DBG_WRN(156, "chn[%d] has been created\n", u32Chnid);
        return MI_SUCCESS;
    }
    pstDevRes->pastChnRes[u32Chnid] = CamOsMemCacheAlloc(&pstDevRes->ChnResCachep);
    if (!pstDevRes->pastChnRes[u32Chnid])
    {
        DBG_ERR(164, "chn[%d] alloc chnres failed\n", u32Chnid);
        return MI_ERR_SYS_FAILED;
    }
    pstChnRes = pstDevRes->pastChnRes[u32Chnid];
    CamOsMemset(pstChnRes, 0, sizeof(*pstChnRes));
    pstChnRes->u32ChnId  = u32Chnid;
    pstChnRes->pstDevRes = pstDevRes;
    pstDevRes->u32ChnNum++;
    DBG_EXIT_OK(175, "");

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_DestroyChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    DUMMY_CHECK_DEVID(185, u32DevId);
    DUMMY_CHECK_CHNID(186, u32Chnid);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    pstChnRes = pstDevRes->pastChnRes[u32Chnid];
    if (!pstChnRes)
    {
        DBG_ERR(194, "devid:%d, Chnid:%d is not create\n", u32DevId, u32Chnid);
        return MI_ERR_SYS_FAILED;
    }
    if (pstChnRes->bStart == TRUE)
    {
        DBG_ERR(201, "devid:%d, Chnid:%d is busy\n", u32DevId, u32Chnid);
        s32Ret = MI_ERR_SYS_FAILED;
        goto EXIT;
    }
    CamOsMemCacheFree(&pstDevRes->ChnResCachep, pstChnRes);
    pstDevRes->pastChnRes[u32Chnid] = NULL;
    pstDevRes->u32ChnNum--;

EXIT:
    DBG_EXIT_OK(210, "");

    return s32Ret;
}

MI_S32 MI_DUMMY_IMPL_StartChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    DUMMY_CHECK_DEVID(220, u32DevId);
    DUMMY_CHECK_CHNID(221, u32Chnid);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    pstChnRes = pstDevRes->pastChnRes[u32Chnid];
    if (!pstChnRes)
    {
        DBG_ERR(229, "devid:%d, Chnid:%d is not create\n", u32DevId, u32Chnid);
        return MI_ERR_SYS_FAILED;
    }
    if (!pstChnRes->bStart)
    {
        g_mi_sys_internal_apis.mi_sys_EnableOutputPort(pstDevRes->hMiDev, u32Chnid, 0, 0);
        g_mi_sys_internal_apis.mi_sys_EnableInputPort(pstDevRes->hMiDev, u32Chnid, 0, 0);
        g_mi_sys_internal_apis.mi_sys_EnableChannel(pstDevRes->hMiDev, u32Chnid);
        pstChnRes->bStart = TRUE;
    }
    else
    {
        DBG_ERR(243, "devid:%d, Chnid:%d is start\n", u32DevId, u32Chnid);
    }
    DBG_EXIT_OK(246, "");

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_StopChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    DUMMY_CHECK_DEVID(256, u32DevId);
    DUMMY_CHECK_CHNID(257, u32Chnid);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    pstChnRes = pstDevRes->pastChnRes[u32Chnid];
    if (!pstChnRes)
    {
        DBG_ERR(265, "devid:%d, Chnid:%d is not create\n", u32DevId, u32Chnid);
        return MI_ERR_SYS_FAILED;
    }
    if (pstChnRes->bStart == TRUE)
    {
        g_mi_sys_internal_apis.mi_sys_DisableChannel(pstDevRes->hMiDev, u32Chnid);
        g_mi_sys_internal_apis.mi_sys_DisableOutputPort(pstDevRes->hMiDev, u32Chnid, 0, 0, 0);
        g_mi_sys_internal_apis.mi_sys_DisableInputPort(pstDevRes->hMiDev, u32Chnid, 0, 0, 0);
        pstChnRes->bStart = FALSE;
    }
    else
    {
        DBG_ERR(279, "devid:%d, Chnid:%d is stop\n", u32DevId, u32Chnid);
    }
    DBG_EXIT_OK(282, "");

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_SetChnParam(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid,
                                 mi_dummy_ChnParams_t *pstChnParams)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    MI_BUG_ON(293, !pstChnParams);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    pstChnRes = pstDevRes->pastChnRes[u32Chnid];
    MI_BUG_ON(297, !pstChnRes);
    pstChnRes->eBufType  = pstChnParams->eBufType;
    pstChnRes->ePipeMode = pstChnParams->ePipeMode;

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_PrivateAllocBuf(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid, MI_U8 *u8MmaName,
                                     MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr,
                                     MI_SYS_AllocInfo_t *pstAllocInfo)
{
    MI_S32                  s32Ret;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;


    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc2(pstDevRes->hMiDev, u32Chnid, u8MmaName, u8BufName,
                                                                u32blkSize, phyAddr, pstAllocInfo);
    DBG_EXIT_OK(315, "");

    return s32Ret;
}

MI_S32 MI_DUMMY_IMPL_PrivateFreeBuf(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid, MI_PHY phyAddr)
{
    MI_S32                  s32Ret;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;


    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pstDevRes->hMiDev, u32Chnid, phyAddr);
    DBG_EXIT_OK(327, "");

    return s32Ret;
}

MI_S32 MI_DUMMY_IMPL_SetMiuProtect(MI_U8 *pu8MmaHeapName, MI_U32 *pu32ClientId, MI_U32 u32ClientIdNum, MI_S32 flag)
{
    MI_S32 s32Ret;
    MI_U32 au32ClientId[1] = {DUMMY_MIU_CLIENT_ID};

    if (*pu32ClientId && u32ClientIdNum)
        s32Ret = g_mi_sys_internal_apis.mi_sys_setMiuProtectMMa(pu8MmaHeapName, pu32ClientId, u32ClientIdNum, flag);
    else
        s32Ret = g_mi_sys_internal_apis.mi_sys_setMiuProtectMMa(pu8MmaHeapName, au32ClientId, 1, flag);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(357, "Fail to enable  mma miu protection\n");
        return E_MI_ERR_FAILED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_SetOutputPortBufExtConf(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U32 u32PortId,
                                             MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_BOOL bClearWholeBuf)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;

    DUMMY_CHECK_DEVID(372, u32DevId);
    DUMMY_CHECK_CHNID(373, u32ChnId);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    g_mi_sys_internal_apis.mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, u32ChnId, 0, u32PortId, pstBufExtraConf);
    if (bClearWholeBuf == TRUE)
        g_mi_sys_internal_apis.mi_sys_SetOutputPortBufClearConf(pstDevRes->hMiDev, u32ChnId, 0, u32PortId, TRUE);

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_SetInputPortBufExtConf(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U32 u32PortId,
                                            MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_BOOL bClearWholeBuf)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;

    DUMMY_CHECK_DEVID(391, u32DevId);
    DUMMY_CHECK_CHNID(392, u32ChnId);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, u32ChnId, 0, u32PortId, pstBufExtraConf);
    if (bClearWholeBuf == TRUE)
        g_mi_sys_internal_apis.mi_sys_SetInputPortBufClearConf(pstDevRes->hMiDev, u32ChnId, 0, u32PortId, TRUE);

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_ConfigCmdqTimeoutTag(MI_S32 s32CmdqTimeoutGapConfig, MI_S32 s32EventCmdConfig)
{
    cmdqtimeout_gap = s32CmdqTimeoutGapConfig;
    event_cmd       = s32EventCmdConfig;

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_SetRambufConfig(MI_S32 s32RamSizeConfig, MI_S32 s32RamTypeCfg)
{
    ramSize     = s32RamSizeConfig;
    eRamTypeCfg = s32RamTypeCfg;

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_GetRambufStatus(MI_U8 u8DevId, MI_S32 *ps32RamSize, MI_S32 *ps32RamType)
{
    switch (u8DevId)
    {
        case 0:
            *ps32RamSize = ramSizeInDev0;
            *ps32RamType = eRamInDev0;
            break;
        case 1:
            *ps32RamSize = ramSizeInDev1;
            *ps32RamType = eRamInDev1;
            break;
        default:
            return MI_ERR_SYS_INVALID_DEVID;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_DUMMY_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_DUMMY_IMPL_CMD(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_BOOL _MI_DUMMY_IMPL_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MI_U32 *pu32CmdqSize,
                                         void *pUsrData)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;

    if (!pstDevRes->bNeedCmdq)
        return TRUE;
    if (pstDevRes->eModuleId == E_MI_MODULE_ID_ISP)
        *pu32CmdqSize = DUMMY_ISP_CMDQ_SIZE;
    else
        *pu32CmdqSize = DUMMY_CMDQ_SIZE;

    return FALSE;
}

static mi_sys_TaskPrepareRes_e _MI_DUMMY_IMPL_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                                   mi_sys_ChnInputTaskInfo_t *       pstInputTask,
                                                                   mi_sys_ChnTaskOutBufConfig_t *    pstBufConfig,
                                                                   void *                            pUsrData)
{
    MI_SYS_BufInfo_t *            pstInputPortBufInfo;
    MI_SYS_FrameData_t *          pstFrameData;
    MI_SYS_FrameDataMultiPlane_t *pstFrameDataMultiPlan;
    MI_SYS_FbcData_t *            pstFbcData;
    MI_U16                        u16ChnId;
    MI_U8                         u8PortId  = 0;
    MI_DUMMY_IMPL_DevRes_t *      pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;
    mi_sys_TaskPrepareRes_e       s32Ret    = E_MI_SYS_TASK_PREPARE_SUCCESS;

    MI_BUG_ON(495, !pstInputTask);
    MI_BUG_ON(496, !pstBufConfig);
    MI_BUG_ON(497, !pstDevRes);

    u16ChnId            = pstInputTask->u16ChnId;
    pstInputPortBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MI_BUG_ON(501, !pstInputPortBufInfo);
    pstBufConfig->bNeedAllocOutputBuf[u8PortId] = TRUE;

    if (!pstDevRes->hMiDev || !pstDevRes->pastChnRes[u16ChnId])
    {
        s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    switch (pstDevRes->pastChnRes[u16ChnId]->ePipeMode)
    {
        case E_MI_DUMMY_PIPEMODE_CMDQ:
            break;
        case E_MI_DUMMY_PIPEMODE_HWTIMER:
            if (pstDevRes->pastChnRes[u16ChnId]->eBufType == E_MI_SYS_BUFDATA_FBC)
            {
                pstFbcData = &pstInputPortBufInfo->stFbcData;
                MI_BUG_ON(523, !pstFbcData);
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].eBufType     = pstDevRes->pastChnRes[u16ChnId]->eBufType;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].u64TargetPts = pstInputPortBufInfo->u64Pts;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFbcCfg.ePixelFormat  = pstFbcData->ePixelFormat;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFbcCfg.u16Width      = pstFbcData->u16Width;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFbcCfg.u16Height     = pstFbcData->u16Height;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFbcCfg.eCompressMode = pstFbcData->eCompressMode;
            }
            else if (pstDevRes->pastChnRes[u16ChnId]->eBufType == E_MI_SYS_BUFDATA_FRAME)
            {
                pstFrameData = &pstInputPortBufInfo->stFrameData;
                MI_BUG_ON(536, !pstFrameData);
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].eBufType     = pstDevRes->pastChnRes[u16ChnId]->eBufType;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].u64TargetPts = pstInputPortBufInfo->u64Pts;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFormat   = pstFrameData->ePixelFormat;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Width  = pstFrameData->u16Width;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Height = pstFrameData->u16Height;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFrameScanMode = pstFrameData->eFrameScanMode;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eCompressMode  = pstFrameData->eCompressMode;
            }
            else
            {
                DBG_WRN(550, "dummy param: u16ChnId=%d, eBufType=%d error\n", u16ChnId,
                        pstDevRes->pastChnRes[u16ChnId]->eBufType);
            }
            break;
        default:
            if (pstDevRes->eModuleId == E_MI_MODULE_ID_VDEC && pstDevRes->pastChnRes[u16ChnId]->eBufType == E_MI_SYS_BUFDATA_META)
            {
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].eBufType          = E_MI_SYS_BUFDATA_META;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].u32Flags          = MI_SYS_MAP_VA;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMetaCfg.u32Size = pstInputPortBufInfo->stRawData.u32BufSize;
                DBG_INFO(565, "u8PortId[%u] stMetaCfg.u32Size=%u\n", u8PortId,
                         pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMetaCfg.u32Size);
                goto EXIT;
            }

            if (pstInputPortBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
            {
                pstFrameData = &pstInputPortBufInfo->stFrameData;
                MI_BUG_ON(573, !pstFrameData);
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].eBufType                  = E_MI_SYS_BUFDATA_FRAME;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].u64TargetPts              = pstInputPortBufInfo->u64Pts;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFormat        = pstFrameData->ePixelFormat;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFrameScanMode = pstFrameData->eFrameScanMode;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Width       = pstFrameData->u16Width;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Height      = pstFrameData->u16Height;
                DBG_INFO(584,
                         "u8PortId[%u] eBufType[%u] eFormat[%u] eFrameScanMode[%u] u16Width[%u] u16Height[%u] "
                         "u64TargetPts[0x%llx]\n",
                         u8PortId, pstBufConfig->astOutputPortPerfBufConfig[u8PortId].eBufType,
                         pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFormat,
                         pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFrameScanMode,
                         pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Width,
                         pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Height,
                         pstBufConfig->astOutputPortPerfBufConfig[u8PortId].u64TargetPts);
            }
            else if (pstInputPortBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
            {
                int i;

                pstFrameDataMultiPlan = &pstInputPortBufInfo->stFrameDataMultiPlane;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].eBufType     = E_MI_SYS_BUFDATA_MULTIPLANE;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].u64TargetPts = pstInputPortBufInfo->u64Pts;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMultiPlaneCfg.u8SubPlaneNum =
                    pstFrameDataMultiPlan->u8SubPlaneNum;
                MI_BUG_ON(602, !pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMultiPlaneCfg.u8SubPlaneNum);
                for (i = 0; i < pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMultiPlaneCfg.u8SubPlaneNum; i++)
                {
                    pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMultiPlaneCfg.stFrameCfgs[i].u16Height =
                        pstFrameDataMultiPlan->stSubPlanes[i].u16Height;
                    pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMultiPlaneCfg.stFrameCfgs[i].u16Width =
                        pstFrameDataMultiPlan->stSubPlanes[i].u16Width;
                    pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMultiPlaneCfg.stFrameCfgs[i].eFrameScanMode =
                        E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                    pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMultiPlaneCfg.stFrameCfgs[i].eFormat =
                        pstFrameDataMultiPlan->stSubPlanes[i].ePixelFormat;
                    pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMultiPlaneCfg.stFrameCfgs[i].eCompressMode =
                        pstFrameDataMultiPlan->stSubPlanes[i].eCompressMode;
                }
            }
            else if (pstInputPortBufInfo->eBufType == E_MI_SYS_BUFDATA_FBC)
            {
                pstFbcData = &pstInputPortBufInfo->stFbcData;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].eBufType     = E_MI_SYS_BUFDATA_FBC;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].u64TargetPts = pstInputPortBufInfo->u64Pts;
                CamOsMemcpy(&pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFbcCfg, pstFbcData,
                            sizeof(pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFbcCfg));
            }
            else if (pstInputPortBufInfo->eBufType == E_MI_SYS_BUFDATA_RAW)
            {
                MI_SYS_RawData_t *pstRaw = &pstInputPortBufInfo->stRawData;

                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].eBufType         = E_MI_SYS_BUFDATA_RAW;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].u64TargetPts     = pstInputPortBufInfo->u64Pts;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stRawCfg.u32Size = pstRaw->u32BufSize;
                DBG_INFO(637, "support eBufType %d.\n", pstInputPortBufInfo->eBufType);
            }
            else
            {
                DBG_WRN(641, "not support eBufType %d.\n", pstInputPortBufInfo->eBufType);
                return E_MI_SYS_TASK_PREPARE_DROP;
            }
            break;
    }

EXIT:
    DBG_INFO(650, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_DUMMY_IMPL_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t * pstMHALCMDQ,
                                                          mi_sys_ChnInputTaskInfo_t * pstInputTask,
                                                          mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U16                  u16ChnId;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;
    mi_sys_TaskStatus_e     s32Ret    = E_MI_SYS_TASK_RUNING;
    MI_SYS_BufInfo_t *      pstInputPortBufInfo;
    MI_SYS_BufInfo_t *      pstOutputPortBufInfo;

    MI_BUG_ON(665, !pstInputTask);
    MI_BUG_ON(666, !pUsrData);
    MI_BUG_ON(667, !pstDevRes);

    if (!pstOutputTask)
        return E_MI_SYS_TASK_DROP;

    DBG_INFO(674, "DevId:%d.\n", pstDevRes->u8DevId);
    DBG_INFO(675, "InputTask eRam:%d, phyRamAddr:0x%llx, u32RamSize:%d.\n", pstInputTask->eRam, pstInputTask->phyRamAddr,
             pstInputTask->u32RamSize);
    DBG_INFO(677, "OutputTask eRam:%d, phyRamAddr:0x%llx, u32RamSize:%d.\n", pstOutputTask->eRam,
             pstOutputTask->phyRamAddr, pstOutputTask->u32RamSize);
    DBG_INFO(679, "pstOutputTask(0x%px).\n", pstOutputTask);
    if (pstDevRes->u8DevId == 0)
    {
        eRamInDev0    = pstOutputTask->eRam;
        ramSizeInDev0 = pstOutputTask->u32RamSize;
    }
    else if (pstDevRes->u8DevId == 1)
    {
        eRamInDev1    = pstInputTask->eRam;
        ramSizeInDev1 = pstInputTask->u32RamSize;
    }

    u16ChnId            = pstInputTask->u16ChnId;
    pstInputPortBufInfo = pstInputTask->pastInputPortBufInfo[0];
    if (!pstInputPortBufInfo)
    {
        DBG_ERR(695, "Chn[%u] Invalid Input buffer, skip input frame\n", u16ChnId);
        return E_MI_SYS_TASK_DROP;
    }
    if (!pstDevRes->hMiDev || !pstDevRes->pastChnRes[u16ChnId])
        return E_MI_SYS_TASK_DROP;

    switch (pstDevRes->pastChnRes[u16ChnId]->ePipeMode)
    {
        case E_MI_DUMMY_PIPEMODE_CMDQ:
            break;
        case E_MI_DUMMY_PIPEMODE_HWTIMER:
            pstDevRes->stHwTimer.u32TaskEnqueueFence++;
            pstInputTask->pInputTaskDrvPrivData   = (void *)(MI_VIRT)pstDevRes->stHwTimer.u32TaskEnqueueFence;
            pstOutputTask->pOutputTaskDrvPrivData = (void *)(MI_VIRT)pstDevRes->stHwTimer.u32TaskEnqueueFence;
            CamOsSpinLockIrqSave(&pstDevRes->stHwTimer.timerCntSpinlock);
            pstDevRes->stHwTimer.u16TaskWoringCnt++;
            if (pstDevRes->stHwTimer.u16TaskWoringCnt == 1)
            {
                CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
                g_mi_sys_internal_apis.mi_sys_ModTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle,
                                                    pstDevRes->stHwTimer.u32TimeMs, pstDevRes->stHwTimer.s32TimerCnt);
                g_mi_sys_internal_apis.mi_sys_EnableTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle);
            }
            else
            {
                CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
            }
            break;
        case E_MI_DUMMY_PIPEMODE_CMDQTIMEOUT:
        {
            static int enter_times = 0;

            enter_times++;
            if (enter_times >= cmdqtimeout_gap)
            {
                MI_S32              s32CmdQRet;
                MHAL_CMDQ_EventId_e enCmdqEvent = event_cmd;

                enter_times = 0;
                s32CmdQRet   = pstMHALCMDQ->MHAL_CMDQ_CmdqAddWaitEventCmd(pstMHALCMDQ, enCmdqEvent);
                if (s32CmdQRet != MI_SUCCESS)
                    DBG_ERR(747, "[%s @ %d] CmdqAddWaitEventCmd Fail\n", __FUNCTION__, 747);
            }
            break;
        }
        default:
            if (pstDevRes->eModuleId == E_MI_MODULE_ID_VDEC
                     && pstDevRes->pastChnRes[u16ChnId]->eBufType == E_MI_SYS_BUFDATA_META)
            {
                pstOutputPortBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
                if (!pstOutputPortBufInfo)
                {
                    DBG_ERR(761, "Chn[%u] Invalid Output buffer, skip input frame\n", u16ChnId);
                    s32Ret = E_MI_SYS_TASK_DROP;
                }
                else if (pstInputPortBufInfo->stRawData.pVirAddr && pstOutputPortBufInfo->stMetaData.pVirAddr)
                {
                    CamOsMemcpy(pstOutputPortBufInfo->stMetaData.pVirAddr, pstInputPortBufInfo->stRawData.pVirAddr,
                                pstOutputPortBufInfo->stMetaData.u32Size);
                }
            }
            pstOutputTask->pOutputTaskDrvPrivData = pstInputTask->pInputTaskDrvPrivData = (void *)(MI_VIRT)pstDevRes->u32ISRNum;
            break;
    }

    MI_BUG_ON(777, CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt) < 0);
    CamOsAtomicIncReturn(&pstDevRes->DevEnqueueTaskCnt);
    DBG_INFO(779, "ret[0x%x]\n", s32Ret);
    if (pstDevRes && pstDevRes->initTimes && CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt) > 0)
    {
        pstDevRes->u32ISRNum++;
        g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0, -1, FALSE);
    }

    return s32Ret;
}

static MI_S32 _MI_DUMMY_IMPL_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                              mi_sys_ChnInputTaskInfo_t *       pstInputTask,
                                              mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_BOOL _MI_DUMMY_Cmdq_IsFenceGe(MI_U16 u16FirstFence, MI_U16 u16SecondFence)
{
    if (u16FirstFence < u16SecondFence)
        return (MI_U32)(0x10000 + u16FirstFence - u16SecondFence) <= 0x7fff;

    return (MI_U32)(u16FirstFence - u16SecondFence) <= 0x7fff;
}

MI_BOOL MI_DUMMY_Cmdq_IsSWFenceDone(MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ, MI_U16 u16SWFence)
{
    MI_U16  u16HWReadBackFence;
    MS_BOOL bCMDQEmptyIdle;

    pstOriginalCMDQ->MHAL_CMDQ_ReadDummyRegCmdq(pstOriginalCMDQ, &u16HWReadBackFence);
    if (_MI_DUMMY_Cmdq_IsFenceGe(u16HWReadBackFence, u16SWFence))
        return TRUE;
    pstOriginalCMDQ->MHAL_CMDQ_IsCmdqEmptyIdle(pstOriginalCMDQ, &bCMDQEmptyIdle);
    if (bCMDQEmptyIdle)
    {
        pstOriginalCMDQ->MHAL_CMDQ_ReadDummyRegCmdq(pstOriginalCMDQ, &u16HWReadBackFence);
        return TRUE;
    }

    return FALSE;
}

static mi_sys_TaskStatus_e _MI_DUMMY_IMPL_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                              mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                              MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    mi_sys_TaskStatus_e     s32Ret    = E_MI_SYS_TASK_DONE;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;

    MI_BUG_ON(851, !pstInputTask);
    MI_BUG_ON(852, !pstDevRes);
    MI_BUG_ON(853, !pstInputTask->pastInputPortBufInfo[0]);

    if (!pstDevRes->hMiDev || !pstDevRes->pastChnRes[pstInputTask->u16ChnId])
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    switch (pstDevRes->pastChnRes[pstInputTask->u16ChnId]->ePipeMode)
    {
        case E_MI_DUMMY_PIPEMODE_CMDQ:
            s32Ret = E_MI_SYS_TASK_RUNING;
            break;
        case E_MI_DUMMY_PIPEMODE_HWTIMER:
            CamOsSpinLockIrqSave(&pstDevRes->stHwTimer.timerCntSpinlock);
            if (pstDevRes->stHwTimer.u32TaskDoneFence >= (MI_VIRT)pstInputTask->pInputTaskDrvPrivData)
            {
                CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
                s32Ret = E_MI_SYS_TASK_DONE;
            }
            else
            {
                CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
                s32Ret = E_MI_SYS_TASK_RUNING;
            }
            break;
        case E_MI_DUMMY_PIPEMODE_CMDQTIMEOUT:
            if (MI_DUMMY_Cmdq_IsSWFenceDone(pstMHALCMDQ, pstInputTask->u16TaskFence))
            {
                DBG_INFO(887, "pstInputTask->u16TaskFence:%d, done.\n", pstInputTask->u16TaskFence);
                s32Ret = E_MI_SYS_TASK_DONE;
            }
            else
            {
                s32Ret = E_MI_SYS_TASK_RUNING;
            }
            break;
        default:
            if (pstDevRes->u32ISRNum > (MI_VIRT)pstInputTask->pInputTaskDrvPrivData)
            {
                DBG_INFO(896, "pstDevRes->u32ISRNum:%u, (MI_VIRT)pstInputTask->pInputTaskDrvPrivData:%u.\n",
                         pstDevRes->u32ISRNum, (MI_VIRT)pstInputTask->pInputTaskDrvPrivData);
                s32Ret = E_MI_SYS_TASK_DONE;
            }
            else
            {
                s32Ret = E_MI_SYS_TASK_RUNING;
            }
            break;
    }

EXIT:
    DBG_INFO(909, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_DUMMY_IMPL_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                          mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    mi_sys_TaskStatus_e     s32Ret    = E_MI_SYS_TASK_DONE;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;

    MI_BUG_ON(920, !pstInputTask);
    MI_BUG_ON(921, !pstInputTask->pastInputPortBufInfo[0]);
    MI_BUG_ON(922, !pstDevRes);

    if (!pstDevRes->hMiDev || !pstDevRes->pastChnRes[pstInputTask->u16ChnId])
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    switch (pstDevRes->pastChnRes[pstInputTask->u16ChnId]->ePipeMode)
    {
        case E_MI_DUMMY_PIPEMODE_CMDQ:
            s32Ret = E_MI_SYS_TASK_RUNING;
            break;
        case E_MI_DUMMY_PIPEMODE_HWTIMER:
            CamOsSpinLockIrqSave(&pstDevRes->stHwTimer.timerCntSpinlock);
            if (pstDevRes->stHwTimer.u32TaskDoneFence >= (MI_VIRT)pstInputTask->pInputTaskDrvPrivData)
            {
                CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
                s32Ret = E_MI_SYS_TASK_DONE;
            }
            else
            {
                CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
                s32Ret = E_MI_SYS_TASK_RUNING;
            }
            break;
        default:
            break;
    }

EXIT:
    DBG_INFO(958, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_DUMMY_IMPL_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t * pstMHALCMDQ,
                                                               mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                               MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    mi_sys_TaskStatus_e     s32Ret    = E_MI_SYS_TASK_DONE;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;

    MI_BUG_ON(971, !pstOutputTask);
    MI_BUG_ON(972, !pstDevRes);

    if (!pstDevRes->hMiDev || !pstDevRes->pastChnRes[pstOutputTask->u16ChnId])
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    switch (pstDevRes->pastChnRes[pstOutputTask->u16ChnId]->ePipeMode)
    {
        case E_MI_DUMMY_PIPEMODE_CMDQ:
            s32Ret = E_MI_SYS_TASK_RUNING;
            break;
        case E_MI_DUMMY_PIPEMODE_HWTIMER:
            CamOsSpinLockIrqSave(&pstDevRes->stHwTimer.timerCntSpinlock);
            if (pstDevRes->stHwTimer.u32TaskDoneFence >= (MI_VIRT)pstOutputTask->pOutputTaskDrvPrivData)
            {
                CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
                s32Ret = E_MI_SYS_TASK_DONE;
            }
            else
            {
                CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
                s32Ret = E_MI_SYS_TASK_RUNING;
            }
            break;
        case E_MI_DUMMY_PIPEMODE_CMDQTIMEOUT:
            if (MI_DUMMY_Cmdq_IsSWFenceDone(pstMHALCMDQ, pstOutputTask->u16TaskFence))
            {
                DBG_INFO(1006, "pstOutputTask->u16TaskFence:%d, done.\n", pstOutputTask->u16TaskFence);
                s32Ret = E_MI_SYS_TASK_DONE;
            }
            else
            {
                s32Ret = E_MI_SYS_TASK_RUNING;
            }
            break;
        default:
            if (pstDevRes->u32ISRNum > (MI_VIRT)pstOutputTask->pOutputTaskDrvPrivData)
            {
                CamOsAtomicDecReturn(&pstDevRes->DevEnqueueTaskCnt);
                MI_BUG_ON(1017, CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt) < 0);
            }
            break;
    }

EXIT:
    DBG_INFO(1029, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_DUMMY_IMPL_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t * pstMHALCMDQ,
                                                           mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    mi_sys_TaskStatus_e     s32Ret    = E_MI_SYS_TASK_DONE;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;

    MI_BUG_ON(1040, !pstOutputTask);
    MI_BUG_ON(1041, !pstDevRes);

    if (!pstDevRes->hMiDev || !pstDevRes->pastChnRes[pstOutputTask->u16ChnId])
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    switch (pstDevRes->pastChnRes[pstOutputTask->u16ChnId]->ePipeMode)
    {
        case E_MI_DUMMY_PIPEMODE_CMDQ:
            s32Ret = E_MI_SYS_TASK_RUNING;
            break;
        case E_MI_DUMMY_PIPEMODE_HWTIMER:
            CamOsSpinLockIrqSave(&pstDevRes->stHwTimer.timerCntSpinlock);
            if (pstDevRes->stHwTimer.u32TaskDoneFence >= (MI_VIRT)pstOutputTask->pOutputTaskDrvPrivData)
            {
                pstDevRes->stHwTimer.u16TaskWoringCnt--;
                if (pstDevRes->stHwTimer.u16TaskWoringCnt)
                {
                    CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
                    g_mi_sys_internal_apis.mi_sys_ModTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle,
                                                           pstDevRes->stHwTimer.u32TimeMs, pstDevRes->stHwTimer.s32TimerCnt);
                    g_mi_sys_internal_apis.mi_sys_EnableTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle);
                }
                else
                {
                    CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
                }
                s32Ret = E_MI_SYS_TASK_DONE;
            }
            else
            {
                CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
                s32Ret = E_MI_SYS_TASK_RUNING;
            }
            break;
        default:
            break;
    }

EXIT:
    DBG_INFO(1088, "ret[0x%x].\n", s32Ret);

    return s32Ret;
}

static MI_S32 _MI_DUMMY_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE      hDrvHandle,
                                                          mi_sys_BindChnPort_t * pstChnCurInputPort,
                                                          mi_sys_BindChnPort_t * pstChnPeerOutputPort,
                                                          mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_BUG_ON(1102, !pstPortBindCaps);
    pstPortBindCaps->u16ExtSupportedBindMode |= DUMMY_BIND_MODES;
    DBG_INFO(1106, "mask %u\n", pstPortBindCaps->u16ExtSupportedBindMode);

    return MI_SUCCESS;
}

static MI_S32 _MI_DUMMY_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE      hDrvHandle,
                                                           mi_sys_BindChnPort_t * pstChnCurOutputPort,
                                                           mi_sys_BindChnPort_t * pstChnPeerInputPort,
                                                           mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_BUG_ON(1120, !pstPortBindCaps);
    pstPortBindCaps->u16ExtSupportedBindMode |= DUMMY_BIND_MODES;

    return MI_SUCCESS;
}

static MI_S32 _MI_DUMMY_IMPL_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId,
                                       struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                                       void *pUsrData)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;

    DBG_INFO(1139, "DEV%d, PASS%d %s suspend success\n", pstDevRes->u8DevId, u8PassId,
             ePmMode == E_MI_SYS_NORMAL_STR ? "str" : "rtpm");

    return MI_SUCCESS;
}

static MI_S32 _MI_DUMMY_IMPL_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId,
                                      struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                                      void *pUsrData)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;

    DBG_INFO(1157, "DEV%d, PASS%d %s resume success\n", pstDevRes->u8DevId, u8PassId,
             ePmMode == E_MI_SYS_NORMAL_STR ? "str" : "rtpm");

    return MI_SUCCESS;
}

static MI_U32 _MI_DUMMY_IMPL_OnResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                            void *pUsrData)
{
    DBG_WRN(1167, "reset cmdq!\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_DUMMY_IMPL_IrqHandler(void *data)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)data;

    if (pstDevRes && pstDevRes->initTimes)
    {
        if (CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt) > 0)
        {
            pstDevRes->u32ISRNum++;
            pstDevRes->stHwTimer.u32TaskDoneFence++;
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0, -1, FALSE);
        }
    }
    else
    {
        DBG_ERR(1186, "DevRes is null or uninit\n");
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_DUMMY_IMPL_ConfigRamBuf(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8DevId, mi_sys_RamBufConf_t *pstRamBufCfg)
{
    if (u8DevId == 0)
    {
        pstRamBufCfg->u32RamSize  = ramSize;
        pstRamBufCfg->eRamTypeCfg = eRamTypeCfg;
    }
    else if (u8DevId == 1)
    {
        pstRamBufCfg->u32RamSize  = ramSize;
        pstRamBufCfg->eRamTypeCfg = E_MI_SYS_NEND_PREDEVBUF;
    }
    DBG_INFO(1207, "RamTypeCfg %d, alloc size %d \n", pstRamBufCfg->eRamTypeCfg, pstRamBufCfg->u32RamSize);

    return MI_SUCCESS;
}

static MI_S32 _MI_DUMMY_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;

    handle.OnPrintOut(handle, "\r\n-------------------------- Start dump DEV  --------------------------------\n");
    handle.OnPrintOut(handle, "%10s\n", "ISRNum");
    handle.OnPrintOut(handle, "%10d\n", pstDevRes->u32ISRNum);
    handle.OnPrintOut(handle, "-------------------------- End dump DEV  -----------------------------------\n");

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_InitDev(MI_DUMMY_IMPL_InitParam_t *pstInitParam)
{
    mi_sys_ModuleDevInfo_t *       pstModInfo = NULL;
    MI_DUMMY_IMPL_DevRes_t *       pstDevRes;
    MI_DUMMY_IMPL_DevPassRes_t *   pstDevPassRes;
    mi_sys_ModuleDevProcfsOps_t    stModuleProcfsOps;
    MI_SYS_ModRefDbgParam_t *pstModRefDbgParam;
    MI_S32                         s32Ret = MI_SUCCESS;


    pstDevRes = &g_stDevRes[pstInitParam->eModuleId][pstInitParam->u32DevId];
    if (!pstDevRes->initTimes)
    {
        CamOsMemset(pstDevRes, 0, sizeof(*pstDevRes));
        pstDevRes->eModuleId = pstInitParam->eModuleId;
        pstDevRes->u8DevId   = pstInitParam->u32DevId;
        pstDevRes->bNeedCmdq = pstInitParam->bNeedCmdq;

        pstDevPassRes                                                 = &pstDevRes->stDevPassRes;
        pstDevPassRes->pstDevRes                                      = pstDevRes;
        pstDevPassRes->u8PassId                                       = 0;
        pstDevPassRes->stDevPassOpsInfo.OnPreProcessInputTask         = _MI_DUMMY_IMPL_OnPreProcessInputTask;
        pstDevPassRes->stDevPassOpsInfo.EnqueueInputTask              = _MI_DUMMY_IMPL_EnqueueInputTask;
        pstDevPassRes->stDevPassOpsInfo.BarrierInputTask              = _MI_DUMMY_IMPL_BarrierInputTask;
        pstDevPassRes->stDevPassOpsInfo.CheckInputTaskStatus          = _MI_DUMMY_IMPL_CheckInputTaskStatus;
        pstDevPassRes->stDevPassOpsInfo.DequeueInputTask              = _MI_DUMMY_IMPL_DequeueInputTask;
        pstDevPassRes->stDevPassOpsInfo.CheckOutputTaskStatus         = _MI_DUMMY_IMPL_CheckOutputTaskStatus;
        pstDevPassRes->stDevPassOpsInfo.DequeueOutputTask             = _MI_DUMMY_IMPL_DequeueOutputTask;
        pstDevPassRes->stDevPassOpsInfo.OnOutputPortBufRelease        = NULL;
        pstDevPassRes->stDevPassOpsInfo.RejectCmdq                    = _MI_DUMMY_IMPL_RejectCmdq;
        pstDevPassRes->stDevPassOpsInfo.OnGetInputPortBindCapability  = _MI_DUMMY_IMPL_OnGetInputPortBindCapability;
        pstDevPassRes->stDevPassOpsInfo.OnGetOutputPortBindCapability = _MI_DUMMY_IMPL_OnGetOutputPortBindCapability;
        pstDevPassRes->stDevPassOpsInfo.OnSuspend                     = _MI_DUMMY_IMPL_OnSuspend;
        pstDevPassRes->stDevPassOpsInfo.OnResume                      = _MI_DUMMY_IMPL_OnResume;
        pstDevPassRes->stDevPassOpsInfo.OnResetDevPass                = _MI_DUMMY_IMPL_OnResetDevPass;

        pstModInfo = CamOsMemAlloc(sizeof(*pstModInfo));
        if (!pstModInfo)
        {
            DBG_ERR(1265, "pstModInfo malloc failed!\n");
            return MI_ERR_SYS_NOMEM;
        }
        CamOsMemset(pstModInfo, 0, sizeof(*pstModInfo));
        pstModInfo->eModuleId          = pstInitParam->eModuleId;
        pstModInfo->u8DevId            = pstInitParam->u32DevId;
        pstModInfo->u8DevInputPortNum  = 1;
        pstModInfo->u8DevOutputPortNum = 1;
        pstModInfo->u16DevChnNum       = DUMMY_MAX_CHN_NUM;
        pstModInfo->u8DevPassNum       = 1;
        pstModInfo->astModuleDevOps.onConfigRamBuf = _MI_DUMMY_IMPL_ConfigRamBuf;
        CamOsMemcpy(&pstModInfo->astDevPassOps[0], &pstDevPassRes->stDevPassOpsInfo, sizeof(mi_sys_DevPassOpsInfo_t));

        CamOsMemset(&stModuleProcfsOps, 0, sizeof(stModuleProcfsOps));
        stModuleProcfsOps.OnHelp        = _MI_DUMMY_IMPL_OnHelp;
        stModuleProcfsOps.OnDumpDevAttr = _MI_DUMMY_IMPL_OnDumpDevAttr;
        if (pstModInfo->eModuleId == E_MI_MODULE_ID_OS)
        {
            pstDevRes->hMiDev = g_mi_sys_internal_apis.mi_sys_RegisterDev(pstModInfo, pstDevRes, &stModuleProcfsOps,
                                                                       MI_DEVICE_GetSelfDir_dummy());
        }
        else
        {
            pstModRefDbgParam = g_mi_sys_internal_apis.mi_sys_Debug_GetRefDbgParam();
            pstDevRes->hMiDev = g_mi_sys_internal_apis.mi_sys_RegisterDev(
                pstModInfo, pstDevRes, pstModRefDbgParam->pModParam[pstModInfo->eModuleId], MI_DEVICE_GetSelfDir_dummy());
        }
        if (!pstDevRes->hMiDev)
        {
            DBG_ERR(1300, "Fail to register dev");
            CamOsMemRelease(pstModInfo);
            return MI_ERR_SYS_FAILED;
        }
        g_mi_sys_internal_apis.mi_sys_RegistCommand((MI_U8 *)"test", 2, _MI_DUMMY_IMPL_CMD, pstDevRes->hMiDev);
        if (CamOsMemCacheCreate(&pstDevRes->ChnResCachep, "test_chnres_cache", sizeof(MI_DUMMY_IMPL_ChnRes_t), FALSE)
            != CAM_OS_OK)
        {
            DBG_ERR(1309, "create mem cache for test chnres failed\n");
            CamOsMemRelease(pstModInfo);
            return MI_ERR_SYS_FAILED;
        }
        CamOsAtomicSet(&pstDevRes->DevEnqueueTaskCnt, 0);
        pstDevRes->pHwTimerHandle = NULL;
        if (!pstModInfo->u8DevInputPortNum)
        {
            CamOsSpinInit(&pstDevRes->stHwTimer.timerCntSpinlock);
            s32Ret = g_mi_sys_internal_apis.mi_sys_RegisterHwTimer(pstDevRes->hMiDev, _MI_DUMMY_IMPL_IrqHandler, pstDevRes,
                                                                33, &pstDevRes->pHwTimerHandle);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1327, "Dev%d failed to register hw timer.\n", pstDevRes->u8DevId);
                goto EXIT;
            }
            s32Ret = g_mi_sys_internal_apis.mi_sys_EnableTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1334, "Dev%d failed to enable hw timer.\n", pstDevRes->u8DevId);
                goto EXIT;
            }
        }
    }
    else
    {
        DBG_WRN(1341, "eModuleId %d, u32DevId %d had register\n", pstInitParam->eModuleId, pstInitParam->u32DevId);
    }
    pstDevRes->initTimes++;
    DBG_INFO(1344, "[%d][%d]: initTimes:%d.\n", pstInitParam->eModuleId, pstInitParam->u32DevId, pstDevRes->initTimes);
    CamOsMemRelease(pstModInfo);

    return MI_SUCCESS;

EXIT:
    CamOsMemRelease(pstModInfo);
    MI_BUG_ON(1350, 1);

    return s32Ret;
}

MI_S32 MI_DUMMY_IMPL_DeInitDev(MI_ModuleId_e eModuleId, MI_U32 u32DevId)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_U16                  u16Chnid;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;


    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    if (pstDevRes->initTimes)
    {
        pstDevRes->initTimes--;
        if (!pstDevRes->initTimes)
        {
            for (u16Chnid = 0; u16Chnid < DUMMY_MAX_CHN_NUM; u16Chnid++)
            {
                if (pstDevRes->pastChnRes[u16Chnid] && pstDevRes->pastChnRes[u16Chnid]->bStart)
                    MI_DUMMY_IMPL_StopChn(eModuleId, u32DevId, u16Chnid);
                if (pstDevRes->pastChnRes[u16Chnid])
                    MI_DUMMY_IMPL_DestroyChn(eModuleId, u32DevId, u16Chnid);
            }
            pstDevRes->u32ChnNum = 0;
            pstDevRes->u32ISRNum = 0;
            if (pstDevRes->pHwTimerHandle)
            {
                g_mi_sys_internal_apis.mi_sys_ModTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle, 1, -1);
                g_mi_sys_internal_apis.mi_sys_DisableTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle);
                g_mi_sys_internal_apis.mi_sys_UnRegisterHwTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle);
                pstDevRes->pHwTimerHandle = NULL;
            }
            s32Ret = g_mi_sys_internal_apis.mi_sys_UnRegisterDev(pstDevRes->hMiDev);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1392, "mi_sys_UnRegisterDev dev:%u err:0x%x\n", u32DevId, s32Ret);
                return MI_ERR_SYS_FAILED;
            }
            CamOsMemCacheDestroy(&pstDevRes->ChnResCachep);
        }
    }
    DBG_INFO(1399, "[%d][%d]: initTimes:%d, s32Ret:%d.\n", eModuleId, u32DevId, pstDevRes->initTimes, s32Ret);

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_GetModuleHeapName(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_U8 *pu8MmaHeapName,
                                       MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;


    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    return g_mi_sys_internal_apis.mi_sys_GetModuleMMaHeapName(pstDevRes->hMiDev, pu8MmaHeapName, u32MmaHeapNameSize,
                                                           u32MmaSize);
}

MI_S32 MI_DUMMY_IMPL_Init(void)
{
    cmdqtimeout_gap = DUMMY_CMDQ_TIMEOUT_GAP;
    event_cmd       = DUMMY_CMDQ_EVENT;
    ramSize          = DUMMY_RAM_SIZE;
    eRamTypeCfg      = E_MI_SYS_NEND_DRAM;
    ramSizeInDev0    = 0;
    ramSizeInDev1    = 0;
    eRamInDev0       = 0;
    eRamInDev1       = 0;
    DBG_INFO(1438, "MI_DUMMY_IMPL_TestInit \n");
    DBG_EXIT_OK(1439, "");

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_DeInit(void)
{
    MI_S32 s32Ret;
    int    eModuleId;
    int    dev;

    for (eModuleId = 0; eModuleId < E_MI_MODULE_ID_MAX; eModuleId++)
    {
        for (dev = 0; dev < DUMMY_MAX_DEV_NUM; dev++)
        {
            s32Ret = MI_DUMMY_IMPL_DeInitDev(eModuleId, dev);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1456, "MI_DUMMY_IMPL_TestDeInitDev eModuleId %d, dev:%u err:0x%x\n", eModuleId, dev, s32Ret);
                return MI_ERR_SYS_FAILED;
            }
        }
    }
    cmdqtimeout_gap = DUMMY_CMDQ_TIMEOUT_GAP;
    event_cmd       = DUMMY_CMDQ_EVENT;
    ramSize          = DUMMY_RAM_SIZE;
    eRamTypeCfg      = E_MI_SYS_NEND_DRAM;
    ramSizeInDev0    = 0;
    ramSizeInDev1    = 0;
    eRamInDev0       = 0;
    eRamInDev1       = 0;

    return MI_SUCCESS;
}
