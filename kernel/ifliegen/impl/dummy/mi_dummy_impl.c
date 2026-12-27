#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_proc_fs_internal.h"
#include "mhal_cmdq.h"
#include "mi_dummy_internal_datatype.h"
#include "mi_dummy_impl_datatype.h"
#include "mi_dummy_impl.h"
#include "mi_sys_common_param.h"
#include "mi_module_define.h"

#define DUMMY_MAX_DEV_NUM          4
#define DUMMY_MAX_CHN_NUM          32
#define DUMMY_MAX_PORT_NUM         1
#define DUMMY_CMDQ_TIMEOUT_GAP     2
#define DUMMY_CMDQ_EVENT           42
#define DUMMY_CMDQ_SIZE            0x200
#define DUMMY_ISP_CMDQ_SIZE        0x176c0
#define DUMMY_MIU_CLIENT_ID        0x71
#define DUMMY_BUSY_RETRY_CNT       20
#define DUMMY_BIND_MODES           (E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_RING)

int g_cmdqtimeoutGap = DUMMY_CMDQ_TIMEOUT_GAP;
int g_eventCmd       = DUMMY_CMDQ_EVENT;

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
    MI_BOOL                         bStart;
    MI_BOOL                         bIsUserFifoHasbuf;
    MI_U32                          u32ChnId;
    MI_SYS_BufDataType_e            eBufType;
    mi_dummy_PipeMode_e             ePipeMode;
    mi_sys_PollFile_t *             pstPollFile;
    struct MI_DUMMY_IMPL_DevRes_s * pstDevRes;
    mi_sys_FrameRate_t              astInputPortFrameRate[DUMMY_MAX_PORT_NUM];
    mi_sys_FrameRate_t              astOutputPortFrameRate[DUMMY_MAX_PORT_NUM];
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

MI_S32  MI_DUMMY_IMPL_UTDemo(unsigned int data);
MI_BOOL MI_DUMMY_IMPL_CmdqIsSwFenceDone(MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ, MI_U16 u16SWFence);

MI_DUMMY_IMPL_DevRes_t g_stDevRes[E_MI_MODULE_ID_MAX][DUMMY_MAX_DEV_NUM];
static MI_U8           g_u8ModRefCnt;

#define DUMMY_CHECK_DEVID(line, dev)                                    \
    do                                                                  \
    {                                                                   \
        if ((dev) >= DUMMY_MAX_DEV_NUM)                                 \
        {                                                               \
            DBG_ERR(line, "DevId is invalid! DevId = %u.\n", dev);      \
            return MI_ERR_SYS_FAILED;                                   \
        }                                                               \
    } while (0)

#define DUMMY_CHECK_MODID(line, mod)                                    \
    do                                                                  \
    {                                                                   \
        if ((MI_U32)(mod) >= E_MI_MODULE_ID_MAX)                        \
        {                                                               \
            DBG_ERR(line, "ModId is invalid! ModId = %u.\n", mod);      \
            return MI_ERR_SYS_FAILED;                                   \
        }                                                               \
    } while (0)

#define DUMMY_CHECK_CHNID(line, chn)                                    \
    do                                                                  \
    {                                                                   \
        if ((MI_U32)(chn) >= DUMMY_MAX_CHN_NUM)                         \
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

static void _MI_DUMMY_IMPL_ProcTest(CamProcSeqFile_t *pSeqFile, void *pPrivData)
{
    MI_U32 i;
    MI_U8 *u8PrintArray = CamOsMemAlloc(5000);

    if (!u8PrintArray)
        return;
    for (i = 0; i < 4999; i++)
    {
        if (i % 20)
            u8PrintArray[i] = 'A';
        else
            u8PrintArray[i] = '\n';
    }
    u8PrintArray[4999] = 0;
    CamProcSeqPrintf(pSeqFile, "%s\n", u8PrintArray);
    CamOsMemRelease(u8PrintArray);
}

MI_S32 MI_DUMMY_IMPL_Insmod(void)
{
    CamProcEntry_t *pstDummyRootDir = MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_DUMMY);
    CamProcEntry_t *pTmpEntry       = CamProcCreate("dummy_proc_test", pstDummyRootDir, _MI_DUMMY_IMPL_ProcTest, NULL, NULL);

    if (!pTmpEntry)
        DBG_WRN(153, "create dummy_proc_test failed!\n");
    CamOsMemset(g_stDevRes, 0, sizeof(g_stDevRes));

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_MsDelay(MI_U32 ms)
{
    CamOsMsDelay(ms);
    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_GetStream(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32ChnId)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    DUMMY_CHECK_MODID(__LINE__, eModuleId);
    DUMMY_CHECK_DEVID(__LINE__, u32DevId);
    DUMMY_CHECK_CHNID(__LINE__, u32ChnId);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    pstChnRes = pstDevRes->pastChnRes[u32ChnId];
    DBG_INFO(174, "get stream ok\n");
    if (!pstChnRes)
    {
        DBG_WRN(177, "chnRes is NULL!\n");
        return E_MI_ERR_UNEXIST;
    }
    pstChnRes->bIsUserFifoHasbuf = FALSE;

    return MI_SUCCESS;
}

static mi_sys_PollFlag_e _MI_DUMMY_IMPL_PollFdState(mi_sys_PollFile_t *pPollFile)
{
    mi_sys_PollFlag_e       ePollFlag = E_MI_COMMON_POLL_NOT_READY;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    if (!pPollFile)
        return ePollFlag;
    pstChnRes = (MI_DUMMY_IMPL_ChnRes_t *)pPollFile->private;
    if (!pstChnRes || !pstChnRes->pstPollFile)
        return ePollFlag;
    if (pstChnRes->bIsUserFifoHasbuf)
        ePollFlag = E_MI_COMMON_FRAME_READY_FOR_READ;

    return ePollFlag;
}

static void _MI_DUMMY_IMPL_ReleaseFd(mi_sys_PollFile_t *pPollFile)
{
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    MI_BUG_ON(210, !pPollFile);
    pstChnRes = (MI_DUMMY_IMPL_ChnRes_t *)pPollFile->private;
    if (pstChnRes && pstChnRes->pstPollFile)
        pstChnRes->pstPollFile = NULL;
}

MI_S32 MI_DUMMY_IMPL_GetPoll(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate, MI_S32 s32Fd)
{
    MI_S32                  s32Ret;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    DUMMY_CHECK_MODID(__LINE__, pstChnPort->eModId);
    DUMMY_CHECK_DEVID(227, pstChnPort->u32DevId);
    DUMMY_CHECK_CHNID(228, pstChnPort->u32ChnId);

    pstDevRes = &g_stDevRes[pstChnPort->eModId][pstChnPort->u32DevId];
    if (pstDevRes->u32ChnNum >= DUMMY_MAX_CHN_NUM)
    {
        DBG_ERR(234, "wrong chn num[%d]\n", pstDevRes->u32ChnNum);
        return MI_ERR_SYS_FAILED;
    }
    pstChnRes = pstDevRes->pastChnRes[pstChnPort->u32ChnId];
    if (!pstChnRes)
    {
        DBG_WRN(239, "dev%u chn%u is not created.\n", pstChnPort->u32DevId, pstChnPort->u32ChnId);
        return MI_ERR_SYS_UNEXIST;
    }
    s32Ret = MI_SYS_POLL_GetPoll(&pstChnRes->pstPollFile, _MI_DUMMY_IMPL_PollFdState, _MI_DUMMY_IMPL_ReleaseFd,
                                 pstChnRes, s32Fd);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;
    *pPrivate = pstChnRes->pstPollFile;

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_CreateChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    DUMMY_CHECK_MODID(__LINE__, eModuleId);
    DUMMY_CHECK_DEVID(265, u32DevId);
    DUMMY_CHECK_CHNID(266, u32Chnid);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    if (pstDevRes->u32ChnNum >= DUMMY_MAX_CHN_NUM)
    {
        DBG_ERR(272, "max chn num[%d] has been created\n", pstDevRes->u32ChnNum);
        return MI_ERR_SYS_FAILED;
    }
    if (pstDevRes->pastChnRes[u32Chnid])
    {
        DBG_WRN(279, "chn[%d] has been created\n", u32Chnid);
        return MI_SUCCESS;
    }
    pstDevRes->pastChnRes[u32Chnid] = CamOsMemCacheAlloc(&pstDevRes->ChnResCachep);
    if (!pstDevRes->pastChnRes[u32Chnid])
    {
        DBG_ERR(287, "chn[%d] alloc chnres failed\n", u32Chnid);
        return MI_ERR_SYS_FAILED;
    }
    pstChnRes = pstDevRes->pastChnRes[u32Chnid];
    CamOsMemset(pstChnRes, 0, sizeof(*pstChnRes));
    pstChnRes->u32ChnId  = u32Chnid;
    pstChnRes->pstDevRes = pstDevRes;
    pstDevRes->u32ChnNum++;
    DBG_EXIT_OK(298, "");

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_DestroyChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    DUMMY_CHECK_MODID(__LINE__, eModuleId);
    DUMMY_CHECK_DEVID(308, u32DevId);
    DUMMY_CHECK_CHNID(309, u32Chnid);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    pstChnRes = pstDevRes->pastChnRes[u32Chnid];
    if (!pstChnRes)
    {
        DBG_ERR(317, "devid:%d, Chnid:%d is not create\n", u32DevId, u32Chnid);
        return MI_ERR_SYS_FAILED;
    }
    if (pstChnRes->pstPollFile)
    {
        MI_SYS_POLL_ReleasePollFd(&pstChnRes->pstPollFile);
        pstChnRes->pstPollFile = NULL;
    }
    if (pstChnRes->bStart == TRUE)
    {
        DBG_ERR(330, "devid:%d, Chnid:%d is busy\n", u32DevId, u32Chnid);
        s32Ret = MI_ERR_SYS_FAILED;
        goto EXIT;
    }
    CamOsMemCacheFree(&pstDevRes->ChnResCachep, pstChnRes);
    pstDevRes->pastChnRes[u32Chnid] = NULL;
    pstDevRes->u32ChnNum--;

EXIT:
    DBG_EXIT_OK(339, "");

    return s32Ret;
}

MI_S32 MI_DUMMY_IMPL_StartChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    DUMMY_CHECK_MODID(__LINE__, eModuleId);
    DUMMY_CHECK_DEVID(349, u32DevId);
    DUMMY_CHECK_CHNID(350, u32Chnid);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    pstChnRes = pstDevRes->pastChnRes[u32Chnid];
    if (!pstChnRes)
    {
        DBG_ERR(358, "devid:%d, Chnid:%d is not create\n", u32DevId, u32Chnid);
        return MI_ERR_SYS_FAILED;
    }
    if (!pstChnRes->bStart)
    {
        g_miSysInternalApis.mi_sys_EnableOutputPort(pstDevRes->hMiDev, u32Chnid, 0, 0);
        g_miSysInternalApis.mi_sys_EnableInputPort(pstDevRes->hMiDev, u32Chnid, 0, 0);
        g_miSysInternalApis.mi_sys_EnableChannel(pstDevRes->hMiDev, u32Chnid);
        pstChnRes->bStart = TRUE;
    }
    else
    {
        DBG_ERR(372, "devid:%d, Chnid:%d is start\n", u32DevId, u32Chnid);
    }
    DBG_EXIT_OK(375, "");

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_StopChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    DUMMY_CHECK_MODID(__LINE__, eModuleId);
    DUMMY_CHECK_DEVID(385, u32DevId);
    DUMMY_CHECK_CHNID(386, u32Chnid);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    pstChnRes = pstDevRes->pastChnRes[u32Chnid];
    if (!pstChnRes)
    {
        DBG_ERR(394, "mod%d devid:%d, Chnid:%d is not create\n", eModuleId, u32DevId, u32Chnid);
        return MI_ERR_SYS_FAILED;
    }
    if (pstChnRes->bStart == TRUE)
    {
        g_miSysInternalApis.mi_sys_DisableChannel(pstDevRes->hMiDev, u32Chnid);
        g_miSysInternalApis.mi_sys_DisableOutputPort(pstDevRes->hMiDev, u32Chnid, 0, 0, 0);
        g_miSysInternalApis.mi_sys_DisableInputPort(pstDevRes->hMiDev, u32Chnid, 0, 0, 0);
        pstChnRes->bStart = FALSE;
    }
    else
    {
        DBG_ERR(408, "devid:%d, Chnid:%d is stop\n", u32DevId, u32Chnid);
    }
    DBG_EXIT_OK(411, "");

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_SetChnParam(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid,
                                 mi_dummy_ChnParams_t *pstChnParams)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    MI_BUG_ON(422, !pstChnParams);
    DUMMY_CHECK_MODID(__LINE__, eModuleId);
    DUMMY_CHECK_DEVID(__LINE__, u32DevId);
    DUMMY_CHECK_CHNID(__LINE__, u32Chnid);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    pstChnRes = pstDevRes->pastChnRes[u32Chnid];
    if (!pstChnRes)
    {
        DBG_ERR(426, "devid:%d, Chnid:%d is not create\n", u32DevId, u32Chnid);
        return MI_ERR_SYS_UNEXIST;
    }
    pstChnRes->eBufType  = pstChnParams->eBufType;
    pstChnRes->ePipeMode = pstChnParams->ePipeMode;

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_PrivateAllocBuf(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid, MI_U8 *u8MmaName,
                                     MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr,
                                     mi_sys_AllocInfo_t *pstAllocInfo)
{
    MI_S32                  s32Ret;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;

    DUMMY_CHECK_MODID(__LINE__, eModuleId);
    DUMMY_CHECK_DEVID(__LINE__, u32DevId);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    if (!pstDevRes->hMiDev)
        return MI_ERR_SYS_NOT_INIT;
    s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc2(pstDevRes->hMiDev, u32Chnid, u8MmaName, u8BufName,
                                                                u32blkSize, phyAddr, pstAllocInfo);
    DBG_EXIT_OK(444, "");

    return s32Ret;
}

MI_S32 MI_DUMMY_IMPL_PrivateFreeBuf(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid, MI_PHY phyAddr)
{
    MI_S32                  s32Ret;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;

    DUMMY_CHECK_MODID(__LINE__, eModuleId);
    DUMMY_CHECK_DEVID(__LINE__, u32DevId);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    if (!pstDevRes->hMiDev)
        return MI_ERR_SYS_NOT_INIT;
    s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pstDevRes->hMiDev, u32Chnid, phyAddr);
    DBG_EXIT_OK(456, "");

    return s32Ret;
}

MI_S32 MI_DUMMY_IMPL_SetMiuProtect(MI_U8 *pu8MmaHeapName, MI_U32 *pu32ClientId, MI_U32 u32ClientIdNum, MI_S32 flag)
{
    MI_S32 s32Ret;
    MI_U32 au32ClientId[1] = {DUMMY_MIU_CLIENT_ID};

    if (!*pu32ClientId || !u32ClientIdNum)
        s32Ret = g_miSysInternalApis.mi_sys_SetMiuProtectMma(pu8MmaHeapName, au32ClientId, 1, flag);
    else
        s32Ret = g_miSysInternalApis.mi_sys_SetMiuProtectMma(pu8MmaHeapName, pu32ClientId, u32ClientIdNum, flag);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(488, "Fail to enable  mma miu protection\n");
        return E_MI_ERR_FAILED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_SetOutputPortBufExtConf(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U32 u32PortId,
                                             MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_BOOL bClearWholeBuf)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;

    DUMMY_CHECK_MODID(__LINE__, eModuleId);
    DUMMY_CHECK_DEVID(503, u32DevId);
    DUMMY_CHECK_CHNID(504, u32ChnId);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    g_miSysInternalApis.mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, u32ChnId, 0, u32PortId, pstBufExtraConf);
    if (bClearWholeBuf == TRUE)
        g_miSysInternalApis.mi_sys_SetOutputPortBufClearConf(pstDevRes->hMiDev, u32ChnId, 0, u32PortId, TRUE);

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_SetInputPortBufExtConf(MI_ModuleId_e eModuleId, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8PortId,
                                            MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_BOOL bClearWholeBuf)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;

    DUMMY_CHECK_MODID(__LINE__, eModuleId);
    DUMMY_CHECK_DEVID(522, u8DevId);
    DUMMY_CHECK_CHNID(523, u16ChnId);

    pstDevRes = &g_stDevRes[eModuleId][u8DevId];
    g_miSysInternalApis.mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, u16ChnId, 0, u8PortId, pstBufExtraConf);
    if (bClearWholeBuf == TRUE)
        g_miSysInternalApis.mi_sys_SetInputPortBufClearConf(pstDevRes->hMiDev, u16ChnId, 0, u8PortId, TRUE);

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_ConfigCmdqTimeoutTag(MI_S32 s32CmdqTimeoutGapConfig, MI_S32 s32EventCmdConfig)
{
    g_cmdqtimeoutGap = s32CmdqTimeoutGapConfig;
    g_eventCmd       = s32EventCmdConfig;

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_GetInputPortFrameRate(MI_ModuleId_e eModuleId, MI_U8 u32DevId, MI_U16 u16ChnId, MI_U32 u32PortId,
                                           mi_sys_FrameRate_t *pstFrameRate)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    DUMMY_CHECK_MODID(__LINE__, eModuleId);
    DUMMY_CHECK_DEVID(__LINE__, u32DevId);
    DUMMY_CHECK_CHNID(__LINE__, u16ChnId);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    pstChnRes = pstDevRes->pastChnRes[u16ChnId];
    if (!pstChnRes || u32PortId >= DUMMY_MAX_PORT_NUM)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    pstFrameRate->u32Num = pstChnRes->astInputPortFrameRate[u32PortId].u32Num;
    pstFrameRate->u32Den = pstChnRes->astInputPortFrameRate[u32PortId].u32Den;

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_GetOutputPortFrameRate(MI_ModuleId_e eModuleId, MI_U8 u32DevId, MI_U16 u16ChnId, MI_U32 u32PortId,
                                            mi_sys_FrameRate_t *pstFrameRate)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    DUMMY_CHECK_MODID(__LINE__, eModuleId);
    DUMMY_CHECK_DEVID(__LINE__, u32DevId);
    DUMMY_CHECK_CHNID(__LINE__, u16ChnId);

    pstDevRes = &g_stDevRes[eModuleId][u32DevId];
    pstChnRes = pstDevRes->pastChnRes[u16ChnId];
    if (!pstChnRes || u32PortId >= DUMMY_MAX_PORT_NUM)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    pstFrameRate->u32Num = pstChnRes->astOutputPortFrameRate[u32PortId].u32Num;
    pstFrameRate->u32Den = pstChnRes->astOutputPortFrameRate[u32PortId].u32Den;

    return MI_SUCCESS;
}

static MI_S32 _MI_DUMMY_IMPL_OnHelp(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_DUMMY_IMPL_CMD(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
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

    MI_BUG_ON(627, !pstInputTask);
    MI_BUG_ON(628, !pstBufConfig);
    MI_BUG_ON(629, !pstDevRes);

    u16ChnId            = pstInputTask->u16ChnId;
    pstInputPortBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MI_BUG_ON(633, !pstInputPortBufInfo);
    pstBufConfig->bNeedAllocOutputBuf[u8PortId] = TRUE;

    if (!pstDevRes->hMiDev || !pstDevRes->pastChnRes[u16ChnId])
    {
        s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    if (pstDevRes->pastChnRes[u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_HWTIMER)
    {
        if (pstDevRes->pastChnRes[u16ChnId]->eBufType == E_MI_SYS_BUFDATA_FBC)
        {
            pstFbcData = &pstInputPortBufInfo->stFbcData;
            MI_BUG_ON(655, !pstFbcData);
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
            MI_BUG_ON(668, !pstFrameData);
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
            DBG_WRN(682, "dummy param: u16ChnId=%d, eBufType=%d error\n", u16ChnId,
                    pstDevRes->pastChnRes[u16ChnId]->eBufType);
        }
        goto EXIT;
    }

    if (pstDevRes->pastChnRes[u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_MONITOR)
    {
        static MI_U32 s_u32Count = DUMMY_BUSY_RETRY_CNT;

        pstFrameData = &pstInputPortBufInfo->stFrameData;
        MI_BUG_ON(691, !pstFrameData);
        pstBufConfig->astOutputPortPerfBufConfig[u8PortId].eBufType                  = E_MI_SYS_BUFDATA_FRAME;
        pstBufConfig->astOutputPortPerfBufConfig[u8PortId].u64TargetPts              = pstInputPortBufInfo->u64Pts;
        pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFormat        = pstFrameData->ePixelFormat;
        pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFrameScanMode = pstFrameData->eFrameScanMode;
        pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Width       = pstFrameData->u16Width;
        pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Height      = pstFrameData->u16Height;
        if (s_u32Count)
        {
            s_u32Count--;
            s32Ret = E_MI_SYS_TASK_PREPARE_BUSY;
        }
        else
        {
            s_u32Count = DUMMY_BUSY_RETRY_CNT;
        }
        goto EXIT;
    }

    if (pstDevRes->pastChnRes[u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_CMDQ)
        goto EXIT;

    if (pstDevRes->eModuleId == E_MI_MODULE_ID_VDEC && pstDevRes->pastChnRes[u16ChnId]->eBufType == E_MI_SYS_BUFDATA_META)
    {
        pstBufConfig->astOutputPortPerfBufConfig[u8PortId].eBufType          = E_MI_SYS_BUFDATA_META;
        pstBufConfig->astOutputPortPerfBufConfig[u8PortId].u32Flags          = MI_SYS_MAP_VA;
        pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMetaCfg.u32Size = pstInputPortBufInfo->stRawData.u32BufSize;
        DBG_INFO(725, "u8PortId[%u] stMetaCfg.u32Size=%u\n", u8PortId,
                 pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMetaCfg.u32Size);
        goto EXIT;
    }

    if (pstInputPortBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstFrameData = &pstInputPortBufInfo->stFrameData;
        MI_BUG_ON(733, !pstFrameData);
        pstBufConfig->astOutputPortPerfBufConfig[u8PortId].eBufType                  = E_MI_SYS_BUFDATA_FRAME;
        pstBufConfig->astOutputPortPerfBufConfig[u8PortId].u64TargetPts              = pstInputPortBufInfo->u64Pts;
        pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFormat        = pstFrameData->ePixelFormat;
        pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFrameScanMode = pstFrameData->eFrameScanMode;
        pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Width       = pstFrameData->u16Width;
        pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Height      = pstFrameData->u16Height;
        DBG_INFO(744,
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
        MI_BUG_ON(762, !pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMultiPlaneCfg.u8SubPlaneNum);
        if (pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMultiPlaneCfg.u8SubPlaneNum > MI_SYS_MAX_SUB_PLANE_CNT)
            return E_MI_SYS_TASK_PREPARE_DROP;
        for (i = 0; i < pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMultiPlaneCfg.u8SubPlaneNum; i++)
        {
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMultiPlaneCfg.stFrameCfgs[i].u16Width =
                pstFrameDataMultiPlan->stSubPlanes[i].u16Width;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stMultiPlaneCfg.stFrameCfgs[i].u16Height =
                pstFrameDataMultiPlan->stSubPlanes[i].u16Height;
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
        DBG_INFO(797, "support eBufType %d.\n", pstInputPortBufInfo->eBufType);
    }
    else
    {
        DBG_WRN(801, "not support eBufType %d.\n", pstInputPortBufInfo->eBufType);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

EXIT:
    DBG_INFO(810, "ret[0x%x]\n", s32Ret);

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

    MI_BUG_ON(825, !pstInputTask);
    MI_BUG_ON(826, !pUsrData);
    MI_BUG_ON(827, !pstDevRes);

    if (!pstOutputTask)
        return E_MI_SYS_TASK_DROP;

    u16ChnId            = pstInputTask->u16ChnId;
    pstInputPortBufInfo = pstInputTask->pastInputPortBufInfo[0];
    if (!pstInputPortBufInfo)
    {
        DBG_ERR(837, "Chn[%u] Invalid Input buffer, skip input frame\n", u16ChnId);
        return E_MI_SYS_TASK_DROP;
    }
    if (!pstDevRes->hMiDev || !pstDevRes->pastChnRes[u16ChnId])
        return E_MI_SYS_TASK_DROP;

    if (pstDevRes->pastChnRes[u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_HWTIMER)
    {
        pstDevRes->stHwTimer.u32TaskEnqueueFence++;
        pstInputTask->pInputTaskDrvPrivData   = (void *)(MI_VIRT)pstDevRes->stHwTimer.u32TaskEnqueueFence;
        pstOutputTask->pOutputTaskDrvPrivData = (void *)(MI_VIRT)pstDevRes->stHwTimer.u32TaskEnqueueFence;
        CamOsSpinLockIrqSave(&pstDevRes->stHwTimer.timerCntSpinlock);
        pstDevRes->stHwTimer.u16TaskWoringCnt++;
        if (pstDevRes->stHwTimer.u16TaskWoringCnt == 1)
        {
            CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
            g_miSysInternalApis.mi_sys_ModTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle,
                                                pstDevRes->stHwTimer.u32TimeMs, pstDevRes->stHwTimer.s32TimerCnt);
            g_miSysInternalApis.mi_sys_EnableTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle);
        }
        else
        {
            CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
        }
        goto EXIT;
    }

    if (pstDevRes->pastChnRes[u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_CMDQ)
        goto EXIT;

    if (pstDevRes->pastChnRes[u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_CMDQTIMEOUT)
    {
        static int s_enterTimes = 0;

        s_enterTimes++;
        if (s_enterTimes >= g_cmdqtimeoutGap)
        {
            MI_S32              s32CmdQRet;
            MHAL_CMDQ_EventId_e enCmdqEvent = g_eventCmd;

            s_enterTimes = 0;
            s32CmdQRet   = pstMHALCMDQ->MHAL_CMDQ_CmdqAddWaitEventCmd(pstMHALCMDQ, enCmdqEvent);
            if (s32CmdQRet != MI_SUCCESS)
                DBG_ERR(889, "[%s @ %d] CmdqAddWaitEventCmd Fail\n", __FUNCTION__, 889);
        }
        goto EXIT;
    }

    if (pstDevRes->pastChnRes[u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_MONITOR)
    {
        MI_SYS_BufFrameConfig_t      stBufFrameConf;
        MI_SYS_FrameBufExtraConfig_t stInputAlignment;
        mi_sys_BufFrameSpecial_t     stFrameDataInfo;
        static MI_BOOL               s_bSleep = FALSE;

        DBG_WRN(902, "pass: %d chn: %d", pstInputTask->u8PassId, pstInputTask->u16ChnId);
        if (!s_bSleep)
        {
            DBG_WRN(906, "Sleeping 11s is over.");
            CamOsMsSleep(11000);
            s_bSleep = TRUE;
        }
        CamOsMemset(&stInputAlignment, 0, sizeof(stInputAlignment));
        stInputAlignment.u16BufHAlignment = 4;
        stInputAlignment.u16BufVAlignment = 4;
        stInputAlignment.bClearPadding    = FALSE;
        CamOsMemset(&stBufFrameConf, 0, sizeof(stBufFrameConf));
        stBufFrameConf.eFormat        = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
        stBufFrameConf.eCompressMode  = E_MI_SYS_COMPRESS_MODE_NONE;
        stBufFrameConf.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
        stBufFrameConf.u16Width       = 1920;
        stBufFrameConf.u16Height      = 1080;
        if (!g_miSysInternalApis.mi_sys_GetFrameBufSize(&stBufFrameConf, &stInputAlignment, &stFrameDataInfo, FALSE))
        {
            DBG_ERR(926, "mi_sys_GetFrameBufSize failed");
            return E_MI_SYS_TASK_DROP;
        }
        DBG_INFO(929, "Stride[0] = %d Stride[1] = %d PhyOffset = %d", stFrameDataInfo.u32Stride[0],
                 stFrameDataInfo.u32Stride[1], stFrameDataInfo.u32PhyOffset[1]);
        g_miSysInternalApis.mi_sys_EnsureInportBkRefFifoDepth(pstDevRes->hMiDev, 0, 0, 0, 1);
        if (g_miSysInternalApis.mi_sys_NotifySyncDevConfig(pstDevRes->hMiDev, 0, 0, 100) != MI_SUCCESS)
        {
            DBG_ERR(937, "mi_sys_NotifySyncDevConfig failed");
            return E_MI_SYS_TASK_DROP;
        }
    }
    else if (pstDevRes->eModuleId == E_MI_MODULE_ID_VDEC
             && pstDevRes->pastChnRes[u16ChnId]->eBufType == E_MI_SYS_BUFDATA_META)
    {
        pstOutputPortBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
        if (!pstOutputPortBufInfo)
        {
            DBG_ERR(954, "Chn[%u] Invalid Output buffer, skip input frame\n", u16ChnId);
            s32Ret = E_MI_SYS_TASK_DROP;
        }
        else if (pstInputPortBufInfo->stRawData.pVirAddr && pstOutputPortBufInfo->stMetaData.pVirAddr)
        {
            CamOsMemcpy(pstOutputPortBufInfo->stMetaData.pVirAddr, pstInputPortBufInfo->stRawData.pVirAddr,
                        pstOutputPortBufInfo->stMetaData.u32Size);
        }
    }
    pstInputTask->pInputTaskDrvPrivData   = (void *)(MI_VIRT)pstDevRes->u32ISRNum;
    pstOutputTask->pOutputTaskDrvPrivData = (void *)(MI_VIRT)pstDevRes->u32ISRNum;

EXIT:
    MI_BUG_ON(970, CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt) < 0);
    CamOsAtomicIncReturn(&pstDevRes->DevEnqueueTaskCnt);
    DBG_INFO(972, "ret[0x%x]\n", s32Ret);
    if (pstDevRes && pstDevRes->initTimes && CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt) > 0)
    {
        pstDevRes->u32ISRNum++;
        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hMiDev, 0, -1, FALSE);
        if (pstDevRes->pastChnRes[0])
            pstDevRes->pastChnRes[0]->bIsUserFifoHasbuf = TRUE;
    }

    return s32Ret;
}

static MI_S32 _MI_DUMMY_IMPL_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                              mi_sys_ChnInputTaskInfo_t *       pstInputTask,
                                              mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_BOOL _MI_DUMMY_IMPL_CmdqIsFenceGe(MI_U16 u16FirstFence, MI_U16 u16SecondFence)
{
    if (u16FirstFence < u16SecondFence)
        return (0x10000 + u16FirstFence - u16SecondFence) < 0x8000;

    return (u16FirstFence - u16SecondFence) < 0x8000;
}

MI_BOOL MI_DUMMY_IMPL_CmdqIsSwFenceDone(MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ, MI_U16 u16SWFence)
{
    MI_U16  u16HWReadBackFence = 0;
    MS_BOOL bCMDQEmptyIdle     = FALSE;

    pstOriginalCMDQ->MHAL_CMDQ_ReadDummyRegCmdq(pstOriginalCMDQ, &u16HWReadBackFence);
    if (_MI_DUMMY_IMPL_CmdqIsFenceGe(u16HWReadBackFence, u16SWFence))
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

    MI_BUG_ON(1049, !pstInputTask);
    MI_BUG_ON(1050, !pstDevRes);
    MI_BUG_ON(1051, !pstInputTask->pastInputPortBufInfo[0]);

    if (!pstDevRes->hMiDev || !pstDevRes->pastChnRes[pstInputTask->u16ChnId])
    {
        s32Ret = E_MI_SYS_TASK_DROP;
    }
    else if (pstDevRes->pastChnRes[pstInputTask->u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_HWTIMER)
    {
        CamOsSpinLockIrqSave(&pstDevRes->stHwTimer.timerCntSpinlock);
        if (pstDevRes->stHwTimer.u32TaskDoneFence < (MI_VIRT)pstInputTask->pInputTaskDrvPrivData)
        {
            CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
            s32Ret = E_MI_SYS_TASK_RUNING;
        }
        else
        {
            CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
        }
    }
    else if (pstDevRes->pastChnRes[pstInputTask->u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_CMDQTIMEOUT)
    {
        if (MI_DUMMY_IMPL_CmdqIsSwFenceDone(pstMHALCMDQ, pstInputTask->u16TaskFence))
            DBG_INFO(1085, "pstInputTask->u16TaskFence:%d, done.\n", pstInputTask->u16TaskFence);
        else
            s32Ret = E_MI_SYS_TASK_RUNING;
    }
    else if (pstDevRes->pastChnRes[pstInputTask->u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_CMDQ)
    {
        s32Ret = E_MI_SYS_TASK_RUNING;
    }
    else if (pstDevRes->u32ISRNum > (MI_VIRT)pstInputTask->pInputTaskDrvPrivData)
    {
        DBG_INFO(1094, "pstDevRes->u32ISRNum:%u, (MI_VIRT)pstInputTask->pInputTaskDrvPrivData:%u.\n",
                 pstDevRes->u32ISRNum, (MI_VIRT)pstInputTask->pInputTaskDrvPrivData);
    }
    else
    {
        s32Ret = E_MI_SYS_TASK_RUNING;
    }
    DBG_INFO(1107, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_DUMMY_IMPL_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                          mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    mi_sys_TaskStatus_e     s32Ret    = E_MI_SYS_TASK_DONE;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;

    MI_BUG_ON(1118, !pstInputTask);
    MI_BUG_ON(1119, !pstInputTask->pastInputPortBufInfo[0]);
    MI_BUG_ON(1120, !pstDevRes);

    if (!pstDevRes->hMiDev || !pstDevRes->pastChnRes[pstInputTask->u16ChnId])
    {
        s32Ret = E_MI_SYS_TASK_DROP;
    }
    else if (pstDevRes->pastChnRes[pstInputTask->u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_HWTIMER)
    {
        CamOsSpinLockIrqSave(&pstDevRes->stHwTimer.timerCntSpinlock);
        if (pstDevRes->stHwTimer.u32TaskDoneFence < (MI_VIRT)pstInputTask->pInputTaskDrvPrivData)
        {
            CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
            s32Ret = E_MI_SYS_TASK_RUNING;
        }
        else
        {
            CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
        }
    }
    else if (pstDevRes->pastChnRes[pstInputTask->u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_MONITOR)
    {
        DBG_ERR(1150, "mod %d dev %d chn %d", pstDevRes->eModuleId, pstDevRes->u8DevId, pstDevRes->u32ChnNum);
        DBG_ERR(1151, "Dummy is going to sleep 2s");
        CamOsMsSleep(2000);
        DBG_ERR(1153, "Dummy wakes up");
    }
    else if (pstDevRes->pastChnRes[pstInputTask->u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_CMDQ)
    {
        s32Ret = E_MI_SYS_TASK_RUNING;
    }
    if (pstInputTask->pastInputPortBufInfo[0] && pstDevRes->bNeedCmdq)
        pstInputTask->pastInputPortBufInfo[0]->u64Pts = pstInputTask->u64FencePts;
    DBG_INFO(1171, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_DUMMY_IMPL_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t * pstMHALCMDQ,
                                                               mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                               MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    mi_sys_TaskStatus_e     s32Ret    = E_MI_SYS_TASK_DONE;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;

    MI_BUG_ON(1184, !pstOutputTask);
    MI_BUG_ON(1185, !pstDevRes);

    if (!pstDevRes->hMiDev || !pstDevRes->pastChnRes[pstOutputTask->u16ChnId])
    {
        s32Ret = E_MI_SYS_TASK_DROP;
    }
    else if (pstDevRes->pastChnRes[pstOutputTask->u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_HWTIMER)
    {
        CamOsSpinLockIrqSave(&pstDevRes->stHwTimer.timerCntSpinlock);
        if (pstDevRes->stHwTimer.u32TaskDoneFence < (MI_VIRT)pstOutputTask->pOutputTaskDrvPrivData)
        {
            CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
            s32Ret = E_MI_SYS_TASK_RUNING;
        }
        else
        {
            CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
        }
    }
    else if (pstDevRes->pastChnRes[pstOutputTask->u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_CMDQTIMEOUT)
    {
        if (MI_DUMMY_IMPL_CmdqIsSwFenceDone(pstMHALCMDQ, pstOutputTask->u16TaskFence))
            DBG_INFO(1219, "pstOutputTask->u16TaskFence:%d, done.\n", pstOutputTask->u16TaskFence);
        else
            s32Ret = E_MI_SYS_TASK_RUNING;
    }
    else if (pstDevRes->pastChnRes[pstOutputTask->u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_CMDQ)
    {
        s32Ret = E_MI_SYS_TASK_RUNING;
    }
    else if (pstDevRes->u32ISRNum > (MI_VIRT)pstOutputTask->pOutputTaskDrvPrivData)
    {
        CamOsAtomicDecReturn(&pstDevRes->DevEnqueueTaskCnt);
        MI_BUG_ON(1230, CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt) < 0);
    }
    DBG_INFO(1242, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_DUMMY_IMPL_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t * pstMHALCMDQ,
                                                           mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    mi_sys_TaskStatus_e     s32Ret    = E_MI_SYS_TASK_DONE;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;

    MI_BUG_ON(1253, !pstOutputTask);
    MI_BUG_ON(1254, !pstDevRes);

    if (!pstDevRes->hMiDev || !pstDevRes->pastChnRes[pstOutputTask->u16ChnId])
    {
        s32Ret = E_MI_SYS_TASK_DROP;
    }
    else if (pstDevRes->pastChnRes[pstOutputTask->u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_CMDQ)
    {
        s32Ret = E_MI_SYS_TASK_RUNING;
    }
    else if (pstDevRes->pastChnRes[pstOutputTask->u16ChnId]->ePipeMode == E_MI_DUMMY_PIPEMODE_HWTIMER)
    {
        CamOsSpinLockIrqSave(&pstDevRes->stHwTimer.timerCntSpinlock);
        if (pstDevRes->stHwTimer.u32TaskDoneFence < (MI_VIRT)pstOutputTask->pOutputTaskDrvPrivData)
        {
            CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
            s32Ret = E_MI_SYS_TASK_RUNING;
        }
        else
        {
            pstDevRes->stHwTimer.u16TaskWoringCnt--;
            if (pstDevRes->stHwTimer.u16TaskWoringCnt)
            {
                CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
                g_miSysInternalApis.mi_sys_ModTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle,
                                                    pstDevRes->stHwTimer.u32TimeMs, pstDevRes->stHwTimer.s32TimerCnt);
                g_miSysInternalApis.mi_sys_EnableTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle);
            }
            else
            {
                CamOsSpinUnlockIrqRestore(&pstDevRes->stHwTimer.timerCntSpinlock);
            }
        }
    }
    if (pstOutputTask->pastOutputPortBufInfo[0] && pstDevRes->bNeedCmdq)
        pstOutputTask->pastOutputPortBufInfo[0]->u64Pts = pstOutputTask->u64FencePts;
    DBG_INFO(1306, "ret[0x%x].\n", s32Ret);

    return s32Ret;
}

static MI_S32 _MI_DUMMY_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE      hDrvHandle,
                                                          mi_sys_BindChnPort_t * pstChnCurInputPort,
                                                          mi_sys_BindChnPort_t * pstChnPeerOutputPort,
                                                          mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_BUG_ON(1320, !pstPortBindCaps);
    pstPortBindCaps->u16ExtSupportedBindMode |= DUMMY_BIND_MODES;
    DBG_INFO(1324, "mask %u\n", pstPortBindCaps->u16ExtSupportedBindMode);

    return MI_SUCCESS;
}

static MI_S32 _MI_DUMMY_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE      hDrvHandle,
                                                           mi_sys_BindChnPort_t * pstChnCurOutputPort,
                                                           mi_sys_BindChnPort_t * pstChnPeerInputPort,
                                                           mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_BUG_ON(1338, !pstPortBindCaps);
    pstPortBindCaps->u16ExtSupportedBindMode |= DUMMY_BIND_MODES;

    return MI_SUCCESS;
}

static MI_S32 _MI_DUMMY_IMPL_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId,
                                       struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                                       void *pUsrData)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;

    DBG_INFO(1356, "DEV%d, PASS%d %s suspend success\n", pstDevRes->u8DevId, u8PassId,
             ePmMode == E_MI_SYS_NORMAL_STR ? "str" : "rtpm");

    return MI_SUCCESS;
}

static MI_S32 _MI_DUMMY_IMPL_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId,
                                      struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                                      void *pUsrData)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;

    DBG_INFO(1373, "DEV%d, PASS%d %s resume success\n", pstDevRes->u8DevId, u8PassId,
             ePmMode == E_MI_SYS_NORMAL_STR ? "str" : "rtpm");

    return MI_SUCCESS;
}

static MI_U32 _MI_DUMMY_IMPL_OnResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                            void *pUsrData)
{
    DBG_WRN(1388, "reset cmdq!\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_DUMMY_IMPL_IrqHandler(void *data)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)data;

    if (!pstDevRes || !pstDevRes->initTimes)
    {
        DBG_ERR(1407, "DevRes is null or uninit\n");
        return MI_SUCCESS;
    }
    if (CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt) > 0)
    {
        pstDevRes->u32ISRNum++;
        pstDevRes->stHwTimer.u32TaskDoneFence++;
        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hMiDev, 0, -1, FALSE);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_DUMMY_IMPL_OnDumpDevAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes = (MI_DUMMY_IMPL_DevRes_t *)pUsrData;

    handle.OnPrintOut(handle, "\r\n-------------------------- Start dump DEV  --------------------------------\n");
    handle.OnPrintOut(handle, "%10s\n", "ISRNum");
    handle.OnPrintOut(handle, "%10d\n", pstDevRes->u32ISRNum);
    handle.OnPrintOut(handle, "-------------------------- End dump DEV  -----------------------------------\n");

    return MI_SUCCESS;
}

static MI_U32 _MI_DUMMY_IMPL_OnInputPortFrcChanged(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                   mi_sys_FrameRate_t *pstFRC)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    DBG_INFO(1434, "Mod %d Dev %d Chn %d Port %d has changed Input port FRC to u32Num %d u32Den %d",
             pstChnCurInputPort->eModId, pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId,
             pstChnCurInputPort->u8PortId, pstFRC->u32Num, pstFRC->u32Den);
    pstDevRes = &g_stDevRes[pstChnCurInputPort->eModId][pstChnCurInputPort->u8DevId];
    pstChnRes = pstDevRes->pastChnRes[pstChnCurInputPort->u16ChnId];
    if (!pstChnRes || pstChnCurInputPort->u8PortId >= DUMMY_MAX_PORT_NUM)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    pstChnRes->astInputPortFrameRate[pstChnCurInputPort->u8PortId].u32Num = pstFRC->u32Num;
    pstChnRes->astInputPortFrameRate[pstChnCurInputPort->u8PortId].u32Den = pstFRC->u32Den;

    return MI_SUCCESS;
}

static MI_U32 _MI_DUMMY_IMPL_OnOutputPortFrcChanged(MI_SYS_DRV_HANDLE     hDrvHandle,
                                                    mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                    mi_sys_FrameRate_t *  pstFRC)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;
    MI_DUMMY_IMPL_ChnRes_t *pstChnRes;

    DBG_INFO(1454, "Mod %d Dev %d Chn %d Port %d has changed Output port FRC to u32Num %d u32Den %d",
             pstChnCurOutputPort->eModId, pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId,
             pstChnCurOutputPort->u8PortId, pstFRC->u32Num, pstFRC->u32Den);
    pstDevRes = &g_stDevRes[pstChnCurOutputPort->eModId][pstChnCurOutputPort->u8DevId];
    pstChnRes = pstDevRes->pastChnRes[pstChnCurOutputPort->u16ChnId];
    if (!pstChnRes || pstChnCurOutputPort->u8PortId >= DUMMY_MAX_PORT_NUM)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    pstChnRes->astOutputPortFrameRate[pstChnCurOutputPort->u8PortId].u32Num = pstFRC->u32Num;
    pstChnRes->astOutputPortFrameRate[pstChnCurOutputPort->u8PortId].u32Den = pstFRC->u32Den;

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_InitDev(MI_DUMMY_IMPL_InitParam_t *pstInitParam)
{
    mi_sys_ModuleDevInfo_t *       pstModInfo = NULL;
    MI_DUMMY_IMPL_DevRes_t *       pstDevRes;
    MI_DUMMY_IMPL_DevPassRes_t *   pstDevPassRes;
    mi_sys_ModuleDevProcfsOps_t    stModuleProcfsOps;
    MI_SYS_COMMON_ModRefDbgParam_t *pstModRefDbgParam;
    MI_S32                         s32Ret = MI_SUCCESS;

    DUMMY_CHECK_MODID(__LINE__, pstInitParam->eModuleId);
    DUMMY_CHECK_DEVID(__LINE__, pstInitParam->u32DevId);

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
        pstDevPassRes->stDevPassOpsInfo.OnInputPortFrcChanged         = _MI_DUMMY_IMPL_OnInputPortFrcChanged;
        pstDevPassRes->stDevPassOpsInfo.OnOutputPortFrcChanged        = _MI_DUMMY_IMPL_OnOutputPortFrcChanged;

        pstModInfo = CamOsMemAlloc(sizeof(*pstModInfo));
        if (!pstModInfo)
        {
            DBG_ERR(1507, "pstModInfo malloc failed!\n");
            return MI_ERR_SYS_NOMEM;
        }
        CamOsMemset(pstModInfo, 0, sizeof(*pstModInfo));
        pstModInfo->eModuleId          = pstInitParam->eModuleId;
        pstModInfo->u8DevId            = pstInitParam->u32DevId;
        pstModInfo->u8DevInputPortNum  = 1;
        pstModInfo->u8DevOutputPortNum = 1;
        pstModInfo->u16DevChnNum       = DUMMY_MAX_CHN_NUM;
        pstModInfo->u8DevPassNum       = 1;
        CamOsMemcpy(&pstModInfo->astDevPassOps[0], &pstDevPassRes->stDevPassOpsInfo, sizeof(mi_sys_DevPassOpsInfo_t));

        CamOsMemset(&stModuleProcfsOps, 0, sizeof(stModuleProcfsOps));
        stModuleProcfsOps.OnDumpDevAttr = _MI_DUMMY_IMPL_OnDumpDevAttr;
        stModuleProcfsOps.OnHelp        = _MI_DUMMY_IMPL_OnHelp;
        if (pstModInfo->eModuleId == E_MI_MODULE_ID_OS)
        {
            pstDevRes->hMiDev = g_miSysInternalApis.mi_sys_RegisterDev(pstModInfo, pstDevRes, &stModuleProcfsOps,
                                                                       MI_DEVICE_GetSelfDir_dummy());
        }
        else
        {
            pstModRefDbgParam = g_miSysInternalApis.mi_sys_DebugGetRefDbgParam();
            pstDevRes->hMiDev = g_miSysInternalApis.mi_sys_RegisterDev(
                pstModInfo, pstDevRes, pstModRefDbgParam->pModParam[pstModInfo->eModuleId], MI_DEVICE_GetSelfDir_dummy());
        }
        if (!pstDevRes->hMiDev)
        {
            DBG_ERR(1538, "Fail to register dev");
            CamOsMemRelease(pstModInfo);
            return MI_ERR_SYS_FAILED;
        }
        g_miSysInternalApis.mi_sys_RegistCommand("test", 2, _MI_DUMMY_IMPL_CMD, pstDevRes->hMiDev);
        if (CamOsMemCacheCreate(&pstDevRes->ChnResCachep, "test_chnres_cache", sizeof(MI_DUMMY_IMPL_ChnRes_t), FALSE)
            != CAM_OS_OK)
        {
            DBG_ERR(1547, "create mem cache for test chnres failed\n");
            g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevRes->hMiDev);
            pstDevRes->hMiDev = NULL;
            CamOsMemRelease(pstModInfo);
            return MI_ERR_SYS_FAILED;
        }
        CamOsAtomicSet(&pstDevRes->DevEnqueueTaskCnt, 0);
        pstDevRes->pHwTimerHandle = NULL;
        if (!pstModInfo->u8DevInputPortNum)
        {
            CamOsSpinInit(&pstDevRes->stHwTimer.timerCntSpinlock);
            s32Ret = g_miSysInternalApis.mi_sys_RegisterHwTimer(pstDevRes->hMiDev, _MI_DUMMY_IMPL_IrqHandler, pstDevRes,
                                                                33, &pstDevRes->pHwTimerHandle);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1565, "Dev%d failed to register hw timer.\n", pstDevRes->u8DevId);
                goto EXIT;
            }
            s32Ret = g_miSysInternalApis.mi_sys_EnableTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1572, "Dev%d failed to enable hw timer.\n", pstDevRes->u8DevId);
                goto EXIT;
            }
        }
    }
    else
    {
        DBG_WRN(1579, "eModuleId %d, u32DevId %d had register\n", pstInitParam->eModuleId, pstInitParam->u32DevId);
    }
    pstDevRes->initTimes++;
    DBG_INFO(1582, "[%d][%d]: initTimes:%d.\n", pstInitParam->eModuleId, pstInitParam->u32DevId, pstDevRes->initTimes);

EXIT:
    CamOsMemRelease(pstModInfo);
    if (s32Ret != MI_SUCCESS)
    {
        if (pstDevRes->pHwTimerHandle)
        {
            g_miSysInternalApis.mi_sys_UnRegisterHwTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle);
            pstDevRes->pHwTimerHandle = NULL;
        }
        g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevRes->hMiDev);
        pstDevRes->hMiDev = NULL;
        CamOsMemCacheDestroy(&pstDevRes->ChnResCachep);
    }

    return s32Ret;
}

MI_S32 MI_DUMMY_IMPL_DeInitDev(MI_ModuleId_e eModuleId, MI_U8 u8DevId)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_U16                  u16Chnid;
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;

    DUMMY_CHECK_MODID(__LINE__, eModuleId);
    DUMMY_CHECK_DEVID(__LINE__, u8DevId);

    pstDevRes = &g_stDevRes[eModuleId][u8DevId];
    if (pstDevRes->initTimes)
    {
        pstDevRes->initTimes--;
        if (!pstDevRes->initTimes)
        {
            for (u16Chnid = 0; u16Chnid < DUMMY_MAX_CHN_NUM; u16Chnid++)
            {
                if (pstDevRes->pastChnRes[u16Chnid] && pstDevRes->pastChnRes[u16Chnid]->bStart)
                    MI_DUMMY_IMPL_StopChn(eModuleId, u8DevId, u16Chnid);
                if (pstDevRes->pastChnRes[u16Chnid])
                    MI_DUMMY_IMPL_DestroyChn(eModuleId, u8DevId, u16Chnid);
            }
            pstDevRes->u32ChnNum = 0;
            pstDevRes->u32ISRNum = 0;
            if (pstDevRes->pHwTimerHandle)
            {
                g_miSysInternalApis.mi_sys_ModTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle, 1, -1);
                g_miSysInternalApis.mi_sys_DisableTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle);
                g_miSysInternalApis.mi_sys_UnRegisterHwTimer(pstDevRes->hMiDev, pstDevRes->pHwTimerHandle);
                pstDevRes->pHwTimerHandle = NULL;
            }
            s32Ret = g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevRes->hMiDev);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1630, "mi_sys_UnRegisterDev dev:%u err:0x%x\n", u8DevId, s32Ret);
                return MI_ERR_SYS_FAILED;
            }
            CamOsMemCacheDestroy(&pstDevRes->ChnResCachep);
        }
    }
    DBG_INFO(1637, "[%d][%d]: initTimes:%d, s32Ret:%d.\n", eModuleId, u8DevId, pstDevRes->initTimes, s32Ret);

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_InitDevRel(MI_DUMMY_IMPL_InitParam_t *pstInitParam)
{
    mi_sys_ModuleDevInfoRel_t *    pstModInfo = NULL;
    MI_DUMMY_IMPL_DevRes_t *       pstDevRes;
    MI_DUMMY_IMPL_DevPassRes_t *   pstDevPassRes;
    mi_sys_ModuleDevProcfsOps_t    stModuleProcfsOps;
    MI_SYS_COMMON_ModRefDbgParam_t *pstModRefDbgParam;

    DUMMY_CHECK_MODID(__LINE__, pstInitParam->eModuleId);
    DUMMY_CHECK_DEVID(__LINE__, pstInitParam->u32DevId);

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
            DBG_ERR(1679, "pstModInfo malloc failed!\n");
            return MI_ERR_SYS_NOMEM;
        }
        CamOsMemset(pstModInfo, 0, sizeof(*pstModInfo));
        pstModInfo->eModuleId       = pstInitParam->eModuleId;
        pstModInfo->u8DevId         = pstInitParam->u32DevId;
        pstModInfo->u64DevAddrRange = 0x400;

        CamOsMemset(&stModuleProcfsOps, 0, sizeof(stModuleProcfsOps));
        stModuleProcfsOps.OnDumpDevAttr = _MI_DUMMY_IMPL_OnDumpDevAttr;
        stModuleProcfsOps.OnHelp        = _MI_DUMMY_IMPL_OnHelp;
        if (pstModInfo->eModuleId == E_MI_MODULE_ID_OS)
        {
            pstDevRes->hMiDev = g_miSysInternalApis.mi_sys_RegisterDevRel(pstModInfo, pstDevRes, &stModuleProcfsOps,
                                                                          MI_DEVICE_GetSelfDir_dummy());
        }
        else
        {
            pstModRefDbgParam = g_miSysInternalApis.mi_sys_DebugGetRefDbgParam();
            pstDevRes->hMiDev = g_miSysInternalApis.mi_sys_RegisterDevRel(
                pstModInfo, pstDevRes, pstModRefDbgParam->pModParam[pstModInfo->eModuleId], MI_DEVICE_GetSelfDir_dummy());
        }
        if (!pstDevRes->hMiDev)
        {
            DBG_ERR(1706, "Fail to register dev");
            CamOsMemRelease(pstModInfo);
            return MI_ERR_SYS_FAILED;
        }
        g_miSysInternalApis.mi_sys_RegistCommand("test", 2, _MI_DUMMY_IMPL_CMD, pstDevRes->hMiDev);
        if (CamOsMemCacheCreate(&pstDevRes->ChnResCachep, "test_chnres_cache", sizeof(MI_DUMMY_IMPL_ChnRes_t), FALSE)
            != CAM_OS_OK)
        {
            DBG_ERR(1715, "create mem cache for test chnres failed\n");
            g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevRes->hMiDev);
            pstDevRes->hMiDev = NULL;
            CamOsMemRelease(pstModInfo);
            return MI_ERR_SYS_FAILED;
        }
        CamOsAtomicSet(&pstDevRes->DevEnqueueTaskCnt, 0);
        pstDevRes->pHwTimerHandle = NULL;
    }
    else
    {
        DBG_WRN(1729, "eModuleId %d, u32DevId %d had register\n", pstInitParam->eModuleId, pstInitParam->u32DevId);
    }
    pstDevRes->initTimes++;
    DBG_INFO(1732, "[%d][%d]: initTimes:%d.\n", pstInitParam->eModuleId, pstInitParam->u32DevId, pstDevRes->initTimes);
    CamOsMemRelease(pstModInfo);

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_GetModuleHeapName(MI_ModuleId_e eModuleId, MI_U8 u8DevId, MI_U8 *pu8MmaHeapName,
                                       MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize)
{
    MI_DUMMY_IMPL_DevRes_t *pstDevRes;

    DUMMY_CHECK_MODID(__LINE__, eModuleId);
    DUMMY_CHECK_DEVID(__LINE__, u8DevId);

    pstDevRes = &g_stDevRes[eModuleId][u8DevId];
    if (!pstDevRes->hMiDev)
        return MI_ERR_SYS_NOT_INIT;
    return g_miSysInternalApis.mi_sys_GetModuleMMaHeapName(pstDevRes->hMiDev, pu8MmaHeapName, u32MmaHeapNameSize,
                                                           u32MmaSize);
}

MI_S32 MI_DUMMY_IMPL_Init(void)
{
    g_u8ModRefCnt++;
    g_cmdqtimeoutGap = DUMMY_CMDQ_TIMEOUT_GAP;
    g_eventCmd       = DUMMY_CMDQ_EVENT;
    DBG_INFO(1755, "MI_DUMMY_IMPL_TestInit \n");
    DBG_EXIT_OK(1756, "");

    return MI_SUCCESS;
}

MI_S32 MI_DUMMY_IMPL_DeInit(void)
{
    MI_S32        s32Ret;
    MI_ModuleId_e eModuleId;
    MI_U8         u8DevId;

    if (!g_u8ModRefCnt)
    {
        DBG_WRN(1768, "already deinit\n");
        return MI_SUCCESS;
    }
    if (--g_u8ModRefCnt)
    {
        DBG_INFO(1773, "have another bin connect MI_DUMMY not Deinit\n");
        return MI_SUCCESS;
    }
    for (eModuleId = 0; eModuleId < E_MI_MODULE_ID_MAX; eModuleId++)
    {
        for (u8DevId = 0; u8DevId < DUMMY_MAX_DEV_NUM; u8DevId++)
        {
            s32Ret = MI_DUMMY_IMPL_DeInitDev(eModuleId, u8DevId);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1784, "MI_DUMMY_IMPL_TestDeInitDev eModuleId %d, dev:%u err:0x%x\n", eModuleId, u8DevId, s32Ret);
                return MI_ERR_SYS_FAILED;
            }
            DBG_INFO(1787, "deinitdev mod:%d dev:%d\n", eModuleId, u8DevId);
        }
    }
    g_cmdqtimeoutGap = DUMMY_CMDQ_TIMEOUT_GAP;
    g_eventCmd       = DUMMY_CMDQ_EVENT;

    return MI_SUCCESS;
}
