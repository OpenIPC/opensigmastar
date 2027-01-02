#include "cam_os_wrapper.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/string.h>
#include "mhal_common.h"
#include "mhal_mipitx_csi.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_mipitx_datatype.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_mipitx_impl_internal.h"
#include "mi_mipitx_impl.h"
#include "mi_print.h"
#include "mi_sys_debug.h"

#define MIPITX_MAX_CHN_NUM 1
#define DBG_ENTER(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m>>>%s[%d] \n", fmt, ##args)

struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *);
struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);

static MI_MipiTx_DevRes_t gstMipiTxDevRes;
static CamOsTsem_t stChnnMutex[MIPITX_MAX_CHN_NUM];

static MI_U32 thread_priority = 70;
module_param(thread_priority, int, 0644);
MODULE_PARM_DESC(thread_priority, "set MipiTx work thread priority");

MI_S32 mi_MipiTx_TransMiPixelToMhal(MI_SYS_PixelFormat_e eMiPixel, MhalMipiTxCsiDataType_e *peMhalPixel)
{
    switch (eMiPixel)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            *peMhalPixel = E_MHAL_MIPITX_CSI_DATA_TYPE_YUV422;
            break;
        default:
            DBG_ERR(78, "MI Pixel %d, no support \n", eMiPixel);
            *peMhalPixel = E_MHAL_MIPITX_CSI_DATA_TYPE_YUV422;
            break;
    }

    return MI_SUCCESS;
}

MI_S32 mi_MipiTx_TransMhalPixelToMI(MhalMipiTxCsiDataType_e eMhalPixel, MI_SYS_PixelFormat_e *peMiPixel)
{
    switch (eMhalPixel)
    {
        case E_MHAL_MIPITX_CSI_DATA_TYPE_YUV422:
            *peMiPixel = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
            break;
        default:
            DBG_ERR(96, "Mhal Pixel %d, no support \n", eMhalPixel);
            *peMiPixel = E_MI_SYS_PIXEL_FRAME_RGB565;
            break;
    }

    return MI_SUCCESS;
}

mi_sys_TaskPrepareRes_e _MI_MipiTx_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                         mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_MipiTx_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32AtomTask = 0;
    MI_MipiTx_DevRes_t *pstDevRes = &gstMipiTxDevRes;

    MI_SYS_BUG_ON(111, !pstBufConfig);
    MI_SYS_BUG_ON(112, !pstInputTask);

    if (pstInputTask->u32ChnId < MIPITX_MAX_CHN_NUM && pstDevRes->stChnRes[pstInputTask->u32ChnId].bCreated == TRUE)
    {
        pstChnRes = &pstDevRes->stChnRes[pstInputTask->u32ChnId];
    }
    else
    {
        DBG_ERR(116, "chn %d invalid, or not create \n", pstInputTask->u32ChnId);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    if (pstChnRes->eChnStatus != E_MI_MIPITX_CHANNEL_STATUS_START
        || pstInputTask->pastInputPortBufInfo[0]->eBufType != E_MI_SYS_BUFDATA_FRAME
        || pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
        || pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Width != pstChnRes->stChnParamCfg.u32Width
        || pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height != pstChnRes->stChnParamCfg.u32Height)
    {
        DBG_ERR(128, "chn %d, status %d, input pixel %d, in size(%d, %d), cfgsize (%d,%d) err \n", pstInputTask->u32ChnId,
                pstChnRes->eChnStatus, pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePixelFormat,
                pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Width,
                pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height, pstChnRes->stChnParamCfg.u32Width,
                pstChnRes->stChnParamCfg.u32Height);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    u32AtomTask = CamOsAtomicRead(&pstDevRes->stAtomTask);
    if (u32AtomTask >= 2)
    {
        pstDevRes->u32RewindCnt++;
        return E_MI_SYS_TASK_PREPARE_BUSY;
    }
    pstBufConfig->bNeedAllocOutputBuf[0] = FALSE;

    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}

mi_sys_TaskStatus_e _MI_MipiTx_EnqueueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_MipiTx_ChnRes_t *pstChnRes = NULL;
    MhalMipiTxCsiInputBufConfig_t stMipiTxInBufCfg;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_RUNING;
    MI_MipiTx_DevRes_t *pstDevRes = &gstMipiTxDevRes;

    memset(&stMipiTxInBufCfg, 0, sizeof(MhalMipiTxCsiInputBufConfig_t));
    MI_SYS_BUG_ON(154, !pstInputTask);

    if (pstInputTask->u32ChnId < MIPITX_MAX_CHN_NUM && pstDevRes->stChnRes[pstInputTask->u32ChnId].bCreated == TRUE)
    {
        pstChnRes = &pstDevRes->stChnRes[pstInputTask->u32ChnId];
    }
    else
    {
        DBG_ERR(158, "chn %d invalid, or not create \n", pstInputTask->u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }

    stMipiTxInBufCfg.bEn = TRUE;
    stMipiTxInBufCfg.enOutDataType = (MhalMipiTxCsiDataType_e)pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePixelFormat;
    stMipiTxInBufCfg.u32PhyStartAddr = (MI_U32)pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0];
    stMipiTxInBufCfg.u32TotalPixel = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Width
                                     * pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height;
    {
        CamOsTimespec_t stTime1;

        CamOsGetMonotonicTime(&stTime1);
        pstDevRes->u64ProcessTime = (MI_U64)stTime1.nSec * 1000000ULL + stTime1.nNanoSec / 1000;
    }
    if (pstDevRes->u64LastIsrDoneTime)
        pstDevRes->u64IsrToProTime = pstDevRes->u64ProcessTime - pstDevRes->u64LastIsrDoneTime;

    if (MhalMipiTxCsiProcess(pstChnRes->pMipiTxCtx, &stMipiTxInBufCfg) != TRUE)
    {
        DBG_ERR(184, "MhalMipiTxCsiProcess Fail \n");
        eTaskStatus = E_MI_SYS_TASK_DROP;
    }
    CamOsAtomicIncReturn(&pstDevRes->stAtomTask);
    pstDevRes->u32SendBufCnt++;

    return eTaskStatus;
}

MI_S32 _MI_MipiTx_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    return MI_SUCCESS;
}

mi_sys_TaskStatus_e _MI_MipiTx_CheckInputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                    MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_MipiTx_DevRes_t *pstDevRes = &gstMipiTxDevRes;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_RUNING;
    MI_U64 u64CurrentTime = 0;

    if (pstDevRes->u32SendBufCnt <= pstDevRes->u32IsrCnt)
    {
        CamOsTimespec_t stTime1;

        eTaskStatus = E_MI_SYS_TASK_DONE;
        CamOsGetMonotonicTime(&stTime1);
        pstDevRes->u64LastTaskDoneTime = (MI_U64)stTime1.nSec * 1000000ULL + stTime1.nNanoSec / 1000;
    }
    DBG_INFO(216, "sendbufcnt %d, isrcnt %d status %d\n", pstDevRes->u32SendBufCnt, pstDevRes->u32IsrCnt, eTaskStatus);

    {
        CamOsTimespec_t stTime1;

        CamOsGetMonotonicTime(&stTime1);
        u64CurrentTime = (MI_U64)stTime1.nSec * 1000000ULL + stTime1.nNanoSec / 1000;
    }
    if (pstDevRes->u64LastTaskDoneTime && u64CurrentTime - pstDevRes->u64LastTaskDoneTime > 3000000)
    {
        DBG_WRN(222, "lastTaskDonTime %llu, currentTime %llu, over 3s \n", pstDevRes->u64LastTaskDoneTime, u64CurrentTime);
        eTaskStatus = E_MI_SYS_TASK_DROP;
    }

    return eTaskStatus;
}

mi_sys_TaskStatus_e _MI_MipiTx_DequeueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    MI_MipiTx_DevRes_t *pstDevRes = &gstMipiTxDevRes;

    pstDevRes->u64FinishCnt++;
    if (CamOsAtomicRead(&pstDevRes->stAtomTask) == 0)
        DBG_ERR(237, "Atom ==0, err \n");
    else
        CamOsAtomicDecReturn(&pstDevRes->stAtomTask);

    return E_MI_SYS_TASK_DONE;
}

mi_sys_TaskStatus_e _MI_MipiTx_CheckOutputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                     MI_U32 u32MillsecAfterTaskEnqueuedvoid, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

mi_sys_TaskStatus_e _MI_MipiTx_DequeueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

MI_S32 _MI_MipiTx_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                               mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    return MI_SUCCESS;
}

MI_S32 _MI_MipiTx_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_MipiTx_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort,
                                  mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_MipiTx_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort,
                                    void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_MipiTx_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort,
                                   mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_MipiTx_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort,
                                     void *pUsrData)
{
    return MI_SUCCESS;
}

MI_U32 _MI_MipiTx_OnGetPassInputPortNum(void)
{
    return 1;
}

MI_U32 _MI_MipiTx_OnGetPassOutputPortNum(void)
{
    return 0;
}

MI_S32 MI_MipiTx_IMPL_CreateChannel(MI_U32 u32ChannelId, MI_MipiTx_ChannelAttr_t *pstMipiTxChAttr)
{
    MI_MipiTx_ChnRes_t *pstMipiTxChnRes = NULL;
    MhalMipiTxCsiParamConfig_t stMipiTxParam;
    MI_MipiTx_DevRes_t *pstDevRes = &gstMipiTxDevRes;
    MI_MipiTx_ChannelSwapType_e peChnSwap[5];

    memset(&stMipiTxParam, 0, sizeof(MhalMipiTxCsiParamConfig_t));
    if (pstMipiTxChAttr == NULL)
    {
        DBG_ERR(311, "NULL pointer!!!\n");
        return MI_ERR_MIPITX_NULL_PTR;
    }
    DBG_ENTER(313, "chn %d, width %d, height %d, pixel %d, lanelum %d, Dclk %d, DclkDelay %d \n", u32ChannelId, pstMipiTxChAttr->u32Width,
              pstMipiTxChAttr->u32Height, pstMipiTxChAttr->ePixFormat, pstMipiTxChAttr->eLaneNum, pstMipiTxChAttr->u32Dclk,
              pstMipiTxChAttr->u8DCLKDelay);

    if (u32ChannelId >= MIPITX_MAX_CHN_NUM)
    {
        DBG_WRN(318, "channel %d invalid \n", u32ChannelId);
        return MI_ERR_MIPITX_CHNID_INVALID;
    }
    pstMipiTxChnRes = &pstDevRes->stChnRes[u32ChannelId];
    if (pstMipiTxChnRes->bCreated == TRUE)
    {
        DBG_WRN(324, "channel %d have create \n", u32ChannelId);
        return MI_ERR_MIPITX_CHN_HAVECREATE;
    }
    if (pstDevRes->u16CreatedChnNum >= MIPITX_MAX_CHN_NUM)
    {
        DBG_WRN(330, "HaveCreat ChnNum %d >= MAX %d \n", pstDevRes->u16CreatedChnNum, MIPITX_MAX_CHN_NUM);
        return MI_ERR_MIPITX_CHNID_INVALID;
    }

    if (pstMipiTxChAttr->peChSwapType != NULL && CamOsCopyFromUpperLayer(peChnSwap, pstMipiTxChAttr->peChSwapType, sizeof(peChnSwap)))
        return MI_ERR_MIPITX_ILLEGAL_PARAM;

    CamOsTsemDown(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);
    if (MhalMipiTxCsiCreateInstance(&pstMipiTxChnRes->pMipiTxCtx) != TRUE)
    {
        DBG_ERR(340, "MhalMipiTxCsiCreateInstance  Fail \n");
        CamOsTsemUp(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);
        return MI_ERR_MIPITX_RUNFAIL;
    }

    stMipiTxParam.u32Width = pstMipiTxChAttr->u32Width;
    stMipiTxParam.u32Height = pstMipiTxChAttr->u32Height;
    stMipiTxParam.enLaneNum = (MhalMipiTxCsiLaneNum_e)pstMipiTxChAttr->eLaneNum;
    stMipiTxParam.u32Dclk = pstMipiTxChAttr->u32Dclk;
    stMipiTxParam.u8DCLKDelay = pstMipiTxChAttr->u8DCLKDelay;
    mi_MipiTx_TransMiPixelToMhal(pstMipiTxChAttr->ePixFormat, &stMipiTxParam.enOutDataType);
    if (pstMipiTxChAttr->peChSwapType == NULL)
    {
        stMipiTxParam.eCh0 = E_MHAL_MIPITX_CSI_CH_SWAP_2;
        stMipiTxParam.eCh1 = E_MHAL_MIPITX_CSI_CH_SWAP_0;
        stMipiTxParam.eCh2 = E_MHAL_MIPITX_CSI_CH_SWAP_1;
        stMipiTxParam.eCh3 = E_MHAL_MIPITX_CSI_CH_SWAP_3;
        stMipiTxParam.eCh4 = E_MHAL_MIPITX_CSI_CH_SWAP_4;
    }
    else
    {
        stMipiTxParam.eCh0 = (MhalMipiTxCsiChannelSwapType_e)peChnSwap[4];
        stMipiTxParam.eCh1 = (MhalMipiTxCsiChannelSwapType_e)peChnSwap[0];
        stMipiTxParam.eCh2 = (MhalMipiTxCsiChannelSwapType_e)peChnSwap[1];
        stMipiTxParam.eCh3 = (MhalMipiTxCsiChannelSwapType_e)peChnSwap[2];
        stMipiTxParam.eCh4 = (MhalMipiTxCsiChannelSwapType_e)peChnSwap[3];
        MI_COMMON_Print("Chn0~4, %d, %d, %d, %d %d\n", stMipiTxParam.eCh0, stMipiTxParam.eCh1, stMipiTxParam.eCh2, stMipiTxParam.eCh3,
                        stMipiTxParam.eCh4);
    }

    if (MhalMipiTxCsiSetParamConfig(pstMipiTxChnRes->pMipiTxCtx, &stMipiTxParam) != TRUE)
    {
        DBG_ERR(380, "MhalMipiTxCsiSetParamConfig  Fail \n");
        MhalMipiTxCsiDestroyInstance(pstMipiTxChnRes->pMipiTxCtx);
        CamOsTsemUp(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);
        return MI_ERR_MIPITX_RUNFAIL;
    }

    pstMipiTxChnRes->u32ChnId = u32ChannelId;
    pstMipiTxChnRes->bCreated = TRUE;
    pstMipiTxChnRes->eChnStatus = E_MI_MIPITX_CHANNEL_STATUS_INITED;
    memcpy(&pstMipiTxChnRes->stChnParamCfg, &stMipiTxParam, sizeof(MhalMipiTxCsiParamConfig_t));
    pstDevRes->u16CreatedChnNum++;
    if (pstDevRes->u16CreatedChnNum == 1)
        MHalMipiTxCsiEnableIrq(TRUE);
    CamOsTsemUp(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);

    return MI_SUCCESS;
}

MI_S32 MI_MipiTx_IMPL_DestroyChannel(MI_U32 u32ChannelId)
{
    MI_MipiTx_ChnRes_t *pstMipiTxChnRes = NULL;
    MI_MipiTx_DevRes_t *pstDevRes = &gstMipiTxDevRes;

    DBG_ENTER(406, "channel id %d \n", u32ChannelId);
    if (u32ChannelId < MIPITX_MAX_CHN_NUM && pstDevRes->stChnRes[u32ChannelId].bCreated == TRUE)
    {
        pstMipiTxChnRes = &pstDevRes->stChnRes[u32ChannelId];
    }
    else
    {
        DBG_WRN(410, "channel %d invalid, or channel not create \n", u32ChannelId);
        return MI_ERR_MIPITX_CHNID_INVALID;
    }
    if (pstMipiTxChnRes->eChnStatus != E_MI_MIPITX_CHANNEL_STATUS_STOP)
    {
        DBG_WRN(418, "channel %d, not stop \n", u32ChannelId);
        return MI_ERR_MIPITX_CHN_NOTSTOP;
    }

    CamOsTsemDown(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);
    if (MhalMipiTxCsiDestroyInstance(pstMipiTxChnRes->pMipiTxCtx) != TRUE)
    {
        DBG_ERR(426, "MhalMipiTxCsiDestroyInstance FAIL \n");
        CamOsTsemUp(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);
        return MI_ERR_MIPITX_RUNFAIL;
    }
    CamOsTsemUp(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);
    memset(pstMipiTxChnRes, 0, sizeof(MI_MipiTx_ChnRes_t));
    pstDevRes->u16CreatedChnNum--;
    if (pstDevRes->u16CreatedChnNum == 0)
        MHalMipiTxCsiEnableIrq(FALSE);

    return MI_SUCCESS;
}

MI_S32 MI_MipiTx_IMPL_GetChannelAttr(MI_U32 u32ChannelId, MI_MipiTx_ChannelAttr_t *pstMipiTxChAttr)
{
    MI_MipiTx_ChnRes_t *pstMipiTxChnRes = NULL;
    MhalMipiTxCsiParamConfig_t stMipiTxParam;
    MI_MipiTx_ChannelSwapType_e peChnSwap[5];
    MI_S32 s32Ret = MI_SUCCESS;

    memset(&stMipiTxParam, 0, sizeof(MhalMipiTxCsiParamConfig_t));
    DBG_ENTER(449, "channel id %d \n", u32ChannelId);
    if (pstMipiTxChAttr == NULL)
    {
        DBG_ERR(451, "NULL pointer!!!\n");
        return MI_ERR_MIPITX_NULL_PTR;
    }
    if (u32ChannelId < MIPITX_MAX_CHN_NUM && gstMipiTxDevRes.stChnRes[u32ChannelId].bCreated == TRUE)
    {
        pstMipiTxChnRes = &gstMipiTxDevRes.stChnRes[u32ChannelId];
    }
    else
    {
        DBG_WRN(455, "channel %d invalid, or channel not create \n", u32ChannelId);
        return MI_ERR_MIPITX_CHNID_INVALID;
    }

    CamOsTsemDown(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);
    if (MhalMipiTxCsiGetParamConfig(pstMipiTxChnRes->pMipiTxCtx, &stMipiTxParam) != TRUE)
    {
        DBG_ERR(465, "MhalMipiTxCsiGetParamConfig Fail \n");
        CamOsTsemUp(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);
        return MI_ERR_MIPITX_RUNFAIL;
    }
    pstMipiTxChAttr->u32Width = stMipiTxParam.u32Width;
    pstMipiTxChAttr->u32Height = stMipiTxParam.u32Height;
    pstMipiTxChAttr->eLaneNum = (MI_MipiTx_LaneNum_e)stMipiTxParam.enLaneNum;
    pstMipiTxChAttr->u32Dclk = stMipiTxParam.u32Dclk;
    pstMipiTxChAttr->u8DCLKDelay = stMipiTxParam.u8DCLKDelay;
    mi_MipiTx_TransMhalPixelToMI(stMipiTxParam.enOutDataType, &pstMipiTxChAttr->ePixFormat);
    if (pstMipiTxChAttr->peChSwapType != NULL)
    {
        peChnSwap[0] = (MI_MipiTx_ChannelSwapType_e)stMipiTxParam.eCh0;
        peChnSwap[1] = (MI_MipiTx_ChannelSwapType_e)stMipiTxParam.eCh1;
        peChnSwap[2] = (MI_MipiTx_ChannelSwapType_e)stMipiTxParam.eCh2;
        peChnSwap[3] = (MI_MipiTx_ChannelSwapType_e)stMipiTxParam.eCh3;
        peChnSwap[4] = (MI_MipiTx_ChannelSwapType_e)stMipiTxParam.eCh4;
        if (CamOsCopyToUpperLayer(pstMipiTxChAttr->peChSwapType, peChnSwap, sizeof(peChnSwap)))
            s32Ret = MI_ERR_MIPITX_ILLEGAL_PARAM;
    }
    CamOsTsemUp(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);

    return s32Ret;
}

MI_S32 MI_MipiTx_IMPL_StartChannel(MI_U32 u32ChannelId)
{
    MI_MipiTx_ChnRes_t *pstMipiTxChnRes = NULL;
    MI_MipiTx_DevRes_t *pstMipiTxDevRes = &gstMipiTxDevRes;

    if (u32ChannelId < MIPITX_MAX_CHN_NUM && pstMipiTxDevRes->stChnRes[u32ChannelId].bCreated == TRUE)
    {
        pstMipiTxChnRes = &pstMipiTxDevRes->stChnRes[u32ChannelId];
    }
    else
    {
        DBG_WRN(499, "channel %d invalid, or channel not create \n", u32ChannelId);
        return MI_ERR_MIPITX_CHNID_INVALID;
    }
    if (pstMipiTxChnRes->eChnStatus == E_MI_MIPITX_CHANNEL_STATUS_START)
    {
        DBG_WRN(507, "channel %d have start \n", u32ChannelId);
        return MI_ERR_MIPITX_ILLEGAL_PARAM;
    }

    CamOsTsemDown(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);
    MI_SYS_BUG_ON(513, MI_SUCCESS != mi_sys_EnableInputPort(pstMipiTxDevRes->hMiDev, u32ChannelId, -1, 0));
    MI_SYS_BUG_ON(514, MI_SUCCESS != mi_sys_EnableChannel(pstMipiTxDevRes->hMiDev, u32ChannelId));
    pstMipiTxChnRes->eChnStatus = E_MI_MIPITX_CHANNEL_STATUS_START;
    CamOsTsemUp(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);

    return MI_SUCCESS;
}

MI_S32 MI_MipiTx_IMPL_StopChannel(MI_U32 u32ChannelId)
{
    MI_MipiTx_ChnRes_t *pstMipiTxChnRes = NULL;
    MI_MipiTx_DevRes_t *pstMipiTxDevRes = &gstMipiTxDevRes;

    if (u32ChannelId < MIPITX_MAX_CHN_NUM && pstMipiTxDevRes->stChnRes[u32ChannelId].bCreated == TRUE)
    {
        pstMipiTxChnRes = &pstMipiTxDevRes->stChnRes[u32ChannelId];
    }
    else
    {
        DBG_WRN(530, "channel %d invalid, or channel not create \n", u32ChannelId);
        return MI_ERR_MIPITX_CHNID_INVALID;
    }
    if (pstMipiTxChnRes->eChnStatus != E_MI_MIPITX_CHANNEL_STATUS_START)
    {
        DBG_WRN(538, "channel %d status %d err not start \n", u32ChannelId, pstMipiTxChnRes->eChnStatus);
        return MI_ERR_MIPITX_ILLEGAL_PARAM;
    }

    CamOsTsemDown(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);
    MI_SYS_BUG_ON(544, MI_SUCCESS != mi_sys_DisableInputPort(pstMipiTxDevRes->hMiDev, u32ChannelId, -1, 0));
    MI_SYS_BUG_ON(545, MI_SUCCESS != mi_sys_DisableChannel(pstMipiTxDevRes->hMiDev, u32ChannelId));
    pstMipiTxChnRes->eChnStatus = E_MI_MIPITX_CHANNEL_STATUS_STOP;
    CamOsTsemUp(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);

    return MI_SUCCESS;
}

MI_S32 MI_MipiTx_IMPL_SetTimingConfig(MI_U32 u32ChannelId, MI_MipiTx_TimingConfig_t *pMipiTimingCfg)
{
    MI_MipiTx_ChnRes_t *pstMipiTxChnRes = NULL;
    MhalMipiTxCsiMipiTimingConfig_t stMipiTxTimingCfg;

    memset(&stMipiTxTimingCfg, 0, sizeof(MhalMipiTxCsiMipiTimingConfig_t));
    if (pMipiTimingCfg == NULL)
    {
        DBG_ERR(561, "NULL pointer!!!\n");
        return MI_ERR_MIPITX_NULL_PTR;
    }
    DBG_ENTER(563, "ClkHsPost %d, ClkHsPre %d,ClkHsPrPr %d, ClkTrail %d, ClkZero %d, HsPrpr %d, HsTrail %d, HsZero %d, Lpx %d \n",
              pMipiTimingCfg->u8ClkHsPost, pMipiTimingCfg->u8ClkHsPre, pMipiTimingCfg->u8ClkHsPrpr, pMipiTimingCfg->u8ClkTrail,
              pMipiTimingCfg->u8ClkZero, pMipiTimingCfg->u8HsPrpr, pMipiTimingCfg->u8HsTrail, pMipiTimingCfg->u8HsZero,
              pMipiTimingCfg->u8Lpx);

    if (u32ChannelId < MIPITX_MAX_CHN_NUM && gstMipiTxDevRes.stChnRes[u32ChannelId].bCreated == TRUE)
    {
        pstMipiTxChnRes = &gstMipiTxDevRes.stChnRes[u32ChannelId];
    }
    else
    {
        DBG_WRN(569, "channel %d invalid, or channel not create \n", u32ChannelId);
        return MI_ERR_MIPITX_CHNID_INVALID;
    }

    CamOsTsemDown(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);
    stMipiTxTimingCfg.u8ClkHsPost = pMipiTimingCfg->u8ClkHsPost;
    stMipiTxTimingCfg.u8ClkHsPre = pMipiTimingCfg->u8ClkHsPre;
    stMipiTxTimingCfg.u8ClkHsPrpr = pMipiTimingCfg->u8ClkHsPrpr;
    stMipiTxTimingCfg.u8ClkTrail = pMipiTimingCfg->u8ClkTrail;
    stMipiTxTimingCfg.u8ClkZero = pMipiTimingCfg->u8ClkZero;
    stMipiTxTimingCfg.u8HsPrpr = pMipiTimingCfg->u8HsPrpr;
    stMipiTxTimingCfg.u8HsTrail = pMipiTimingCfg->u8HsTrail;
    stMipiTxTimingCfg.u8HsZero = pMipiTimingCfg->u8HsZero;
    stMipiTxTimingCfg.u8Lpx = pMipiTimingCfg->u8Lpx;
    if (MhalMipiTxCsiSetMipiTimingConfig(pstMipiTxChnRes->pMipiTxCtx, &stMipiTxTimingCfg) != TRUE)
    {
        DBG_ERR(588, "MhalMipiTxCsiGetParamConfig Fail \n");
        CamOsTsemUp(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);
        return MI_ERR_MIPITX_RUNFAIL;
    }
    CamOsTsemUp(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);

    return MI_SUCCESS;
}

MI_S32 MI_MipiTx_IMPL_GetTimingConfig(MI_U32 u32ChannelId, MI_MipiTx_TimingConfig_t *pMipiTimingCfg)
{
    MI_MipiTx_ChnRes_t *pstMipiTxChnRes = NULL;
    MhalMipiTxCsiMipiTimingConfig_t stMipiTxTimingCfg;

    memset(&stMipiTxTimingCfg, 0, sizeof(MhalMipiTxCsiMipiTimingConfig_t));
    if (pMipiTimingCfg == NULL)
    {
        DBG_ERR(604, "NULL pointer!!!\n");
        return MI_ERR_MIPITX_NULL_PTR;
    }
    if (u32ChannelId < MIPITX_MAX_CHN_NUM && gstMipiTxDevRes.stChnRes[u32ChannelId].bCreated == TRUE)
    {
        pstMipiTxChnRes = &gstMipiTxDevRes.stChnRes[u32ChannelId];
    }
    else
    {
        DBG_WRN(608, "channel %d invalid, or channel not create \n", u32ChannelId);
        return MI_ERR_MIPITX_CHNID_INVALID;
    }

    CamOsTsemDown(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);
    pMipiTimingCfg->u8ClkHsPost = stMipiTxTimingCfg.u8ClkHsPost;
    pMipiTimingCfg->u8ClkHsPre = stMipiTxTimingCfg.u8ClkHsPre;
    pMipiTimingCfg->u8ClkHsPrpr = stMipiTxTimingCfg.u8ClkHsPrpr;
    pMipiTimingCfg->u8ClkTrail = stMipiTxTimingCfg.u8ClkTrail;
    pMipiTimingCfg->u8ClkZero = stMipiTxTimingCfg.u8ClkZero;
    pMipiTimingCfg->u8HsPrpr = stMipiTxTimingCfg.u8HsPrpr;
    pMipiTimingCfg->u8HsTrail = stMipiTxTimingCfg.u8HsTrail;
    pMipiTimingCfg->u8HsZero = stMipiTxTimingCfg.u8HsZero;
    pMipiTimingCfg->u8Lpx = stMipiTxTimingCfg.u8Lpx;
    if (MhalMipiTxCsiSetMipiTimingConfig(pstMipiTxChnRes->pMipiTxCtx, &stMipiTxTimingCfg) != TRUE)
    {
        DBG_ERR(627, "MhalMipiTxCsiGetParamConfig Fail \n");
        CamOsTsemUp(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);
        return MI_ERR_MIPITX_RUNFAIL;
    }
    CamOsTsemUp(&stChnnMutex[pstMipiTxChnRes->u32ChnId]);

    return MI_SUCCESS;
}

void _MI_MipiTx_Isr(MI_U32 irq, void *data)
{
    MI_MipiTx_DevRes_t *pstDevRes = (MI_MipiTx_DevRes_t *)data;
    MHalMipiTxCsiIrqStatus_e eIrqStatus = MHalMipiTxCsiCheckIrq();
    MI_U64 u64CurrentTime = 0;

    if (eIrqStatus & E_MHAL_MIPITX_CSI_IRQ_FRAMEDONE)
    {
        CamOsTimespec_t stTime1;

        pstDevRes->u32IsrCnt++;
        CamOsGetMonotonicTime(&stTime1);
        u64CurrentTime = (MI_U64)stTime1.nSec * 1000000ULL + stTime1.nNanoSec / 1000;
        if (pstDevRes->u64LastIsrDoneTime)
            pstDevRes->u64IsrIntervalTime = u64CurrentTime - pstDevRes->u64LastIsrDoneTime;
        pstDevRes->u64LastIsrDoneTime = u64CurrentTime;
        pstDevRes->u64ProToIsrTime = u64CurrentTime - pstDevRes->u64ProcessTime;
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
    }
}

MI_S32 _MI_MipiTx_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_MipiTx_DevRes_t *pstDev = &gstMipiTxDevRes;

    MI_SYS_BUG_ON(662, handle.OnPrintOut == NULL);
    if (u32DevId >= 1)
        return MI_ERR_MIPITX_RUNFAIL;

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump MipiTx DEV info --------------------------------\n");
    handle.OnPrintOut(handle, "%8s%8s%10s%10s\n", "IsrCnt", "IsrInv", "ProToIsr", "IsrToPro");
    handle.OnPrintOut(handle, "%8d", pstDev->u32IsrCnt);
    handle.OnPrintOut(handle, "%8llu", pstDev->u64IsrIntervalTime);
    handle.OnPrintOut(handle, "%10llu", pstDev->u64ProToIsrTime);
    handle.OnPrintOut(handle, "%10llu\n", pstDev->u64IsrToProTime);

    return MI_SUCCESS;
}

MI_S32 _MI_MipiTx_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_MipiTx_DevRes_t *pstDev = &gstMipiTxDevRes;
    MI_MipiTx_ChnRes_t *pstChnRes = NULL;
    MI_U8 i = 0;

    MI_SYS_BUG_ON(683, handle.OnPrintOut == NULL);
    if (u32DevId >= 1)
        return MI_ERR_MIPITX_RUNFAIL;

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump MipiTx Chn info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%8s%7s%8s%7s%9s%10s%8s%6s%12s%14s%11s\n", "ChnId", "Status", "Width", "Height", "Pixel", "LaneNum", "Dclk",
                      "DclkDl", "atom", "SendBufCnt", "FinishBufCnt", "RewindCnt");
    for (i = 0; i < MIPITX_MAX_CHN_NUM; i++)
    {
        pstChnRes = &pstDev->stChnRes[i];
        if (pstChnRes->bCreated == TRUE)
        {
            handle.OnPrintOut(handle, "%7d", pstChnRes->u32ChnId);
            handle.OnPrintOut(handle, "%8d", pstChnRes->eChnStatus);
            handle.OnPrintOut(handle, "%7d", pstChnRes->stChnParamCfg.u32Width);
            handle.OnPrintOut(handle, "%8d", pstChnRes->stChnParamCfg.u32Height);
            handle.OnPrintOut(handle, "%7d", pstChnRes->stChnParamCfg.enOutDataType);
            handle.OnPrintOut(handle, "%9d", pstChnRes->stChnParamCfg.enLaneNum);
            handle.OnPrintOut(handle, "%10d", pstChnRes->stChnParamCfg.u32Dclk);
            handle.OnPrintOut(handle, "%8d", pstChnRes->stChnParamCfg.u8DCLKDelay);
            handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstDev->stAtomTask));
            handle.OnPrintOut(handle, "%12d", pstDev->u32SendBufCnt);
            handle.OnPrintOut(handle, "%14llu", pstDev->u64FinishCnt);
            handle.OnPrintOut(handle, "%11d\n", pstDev->u32RewindCnt);
        }
    }

    return MI_SUCCESS;
}

MI_S32 _MI_MipiTx_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_MipiTx_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_MipiTx_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_MipiTx_DebugClearBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 MipiTxCh = 0;
    MI_MipiTx_ChnRes_t *pstChnRes = NULL;

    if (argc >= 3)
    {
        pstChnRes = &gstMipiTxDevRes.stChnRes[MipiTxCh];
        if (pstChnRes->bCreated == TRUE)
        {
            MipiTxCh = CamOsStrtoul(argv[1], NULL, 10);
            pstChnRes->bClearBuf = CamOsStrtoul(argv[2], NULL, 10);
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", MipiTxCh);
            return MI_ERR_MIPITX_ILLEGAL_PARAM;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_MIPITX_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_S32 MI_MipiTx_IMPL_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 i = 0;
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;
    MI_MipiTx_DevRes_t *pstDevInfo = &gstMipiTxDevRes;

    DBG_ENTER(773, "");
    if (pstDevInfo->u8InitCnt++)
    {
        DBG_WRN(777, "already inited.\n");
        return MI_SUCCESS;
    }

    pstDevInfo->hMiDev = NULL;
    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId = E_MI_MODULE_ID_MIPITX;
    stModInfo.u32DevId = 0;
    stModInfo.u32DevInputPortNum = 1;
    stModInfo.u32DevOutputPortNum = 1;
    stModInfo.u32DevChnNum = MIPITX_MAX_CHN_NUM;
    stModInfo.u32DevPassNum = 1;
    stModInfo.u32ThreadPriority = thread_priority;
    stModInfo.astDevPassOps[0].OnPreProcessInputTask = _MI_MipiTx_OnPreProcessInputTask;
    stModInfo.astDevPassOps[0].EnqueueInputTask = _MI_MipiTx_EnqueueInputTask;
    stModInfo.astDevPassOps[0].BarrierInputTask = _MI_MipiTx_BarrierInputTask;
    stModInfo.astDevPassOps[0].CheckInputTaskStatus = _MI_MipiTx_CheckInputTaskStatus;
    stModInfo.astDevPassOps[0].DequeueInputTask = _MI_MipiTx_DequeueInputTask;
    stModInfo.astDevPassOps[0].CheckOutputTaskStatus = _MI_MipiTx_CheckOutputTaskStatus;
    stModInfo.astDevPassOps[0].DequeueOutputTask = _MI_MipiTx_DequeueOutputTask;
    stModInfo.astDevPassOps[0].OnBindInputPort = _MI_MipiTx_OnBindInputPort;
    stModInfo.astDevPassOps[0].OnBindOutputPort = _MI_MipiTx_OnBindOutputPort;
    stModInfo.astDevPassOps[0].OnUnBindInputPort = _MI_MipiTx_OnUnBindInputPort;
    stModInfo.astDevPassOps[0].OnUnBindOutputPort = _MI_MipiTx_OnUnBindOutputPort;
    stModInfo.astDevPassOps[0].OnGetInputPortBindCapability = _MI_MipiTx_OnGetInputPortBindCapability;
    stModInfo.astDevPassOps[0].OnGetOutputPortBindCapability = _MI_MipiTx_OnGetOutputPortBindCapability;
    stModInfo.astDevPassOps[0].reject_cmdq = TRUE;
    pstModuleProcfsOps.OnDumpDevAttr = _MI_MipiTx_OnDumpDevAttr;
    pstModuleProcfsOps.OnDumpChannelAttr = _MI_MipiTx_OnDumpChannelAttr;
    pstModuleProcfsOps.OnDumpInputPortAttr = _MI_MipiTx_OnDumpInputPortAttr;
    pstModuleProcfsOps.OnDumpOutPortAttr = _MI_MipiTx_OnDumpOutPortAttr;
    pstModuleProcfsOps.OnHelp = _MI_MipiTx_OnHelp;
    pstDevInfo->hMiDev = mi_sys_RegisterDev(&stModInfo, pstDevInfo, &pstModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (pstDevInfo->hMiDev == NULL)
    {
        DBG_ERR(835, "Fail to register dev.\n");
        mi_sys_UnRegisterDev(pstDevInfo->hMiDev);
        pstDevInfo->hMiDev = NULL;
        return -1;
    }
    mi_sys_RegistCommand("clearbuf", 0, _MI_MipiTx_DebugClearBuf, pstDevInfo->hMiDev);

    for (i = 0; i < MIPITX_MAX_CHN_NUM; i++)
        CamOsTsemInit(&stChnnMutex[i], 1);

    MHalMipiTxCsiGetIrqNum(&pstDevInfo->u32IrqNum);
    DBG_KMSG(849, "irq num %d \n", pstDevInfo->u32IrqNum);
    s32Ret = CamOsIrqRequest(pstDevInfo->u32IrqNum, (void *)_MI_MipiTx_Isr, "MI_MipiTx-IRQ", pstDevInfo);
    if (s32Ret < 0)
        DBG_ERR(853, "irqnum %d, request irq fail \n", pstDevInfo->u32IrqNum);

    return MI_SUCCESS;
}

MI_S32 MI_MipiTx_IMPL_DeInit(void)
{
    MI_U8 u8chnId = 0;
    MI_MipiTx_DevRes_t *pstDevInfo = &gstMipiTxDevRes;

    if (pstDevInfo->u8InitCnt == 0)
    {
        DBG_ERR(876, "-------------------MI_MipiTx already DeInit, return ok !-----------------------\n");
        return MI_SUCCESS;
    }
    if (--pstDevInfo->u8InitCnt)
    {
        DBG_WRN(880, "have another bin connect MI_LDC not Deinit\n");
        return MI_SUCCESS;
    }

    for (u8chnId = 0; pstDevInfo->u16CreatedChnNum && u8chnId < MIPITX_MAX_CHN_NUM; u8chnId++)
    {
        MI_MipiTx_ChnRes_t *pstChnnInfo = &pstDevInfo->stChnRes[u8chnId];

        if (pstChnnInfo->bCreated)
        {
            if (pstChnnInfo->eChnStatus == E_MI_MIPITX_CHANNEL_STATUS_START)
                MI_MipiTx_IMPL_StopChannel(u8chnId);
            MI_MipiTx_IMPL_DestroyChannel(u8chnId);
        }
    }
    for (u8chnId = 0; u8chnId < MIPITX_MAX_CHN_NUM; u8chnId++)
        CamOsTsemDeinit(&stChnnMutex[u8chnId]);
    mi_sys_UnRegisterDev(pstDevInfo->hMiDev);
    memset(pstDevInfo, 0, sizeof(MI_MipiTx_DevRes_t));

    return MI_SUCCESS;
}
