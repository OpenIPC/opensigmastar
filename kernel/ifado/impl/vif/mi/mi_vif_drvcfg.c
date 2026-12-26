#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_sensor_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "../../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../../interface/include/internal/kernel/mi_print.h"
#include "../../../interface/include/sensor/mi_sensor_internal.h"
#include "../../../interface/include/sys/mi_sys_internal.h"
#include "../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../drv/pub/drv_vif_api.h"
#include "../drv/pub/drv_vif_datatype.h"
#include "mi_vif_impl.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_local.h"

#define MI_VIF_STREAM_POLL_US    100
#define MI_VIF_STREAM_TIMEOUT_US 500000
#define MI_VIF_QUEUE_RETRY       100
#define MI_VIF_QUEUE_RETRY_US    200
#define MI_VIF_DEFAULT_FPS       30

#define MI_VIF_GROUP_OF(dev) ((dev) / MI_VIF_DEV_NUM_PER_GROUP)
#define MI_VIF_DEV_OF(dev)   ((dev) % MI_VIF_DEV_NUM_PER_GROUP)

static MI_S32 _MI_VIF_DRVCFG_CheckDevGroupStatus(MI_VIF_GROUP GroupId)
{
    MI_BOOL bEnable = FALSE;
    MI_U8 i;

    for (i = 0; i < MI_VIF_DEV_NUM_PER_GROUP; i++)
    {
        if (gp_stVifModRes->stGroupRes[GroupId].stDevRes[i].bEnable && !gp_stVifModRes->stGroupRes[GroupId].stDevRes[i].bAovLastFrame)
        {
            bEnable = TRUE;
            break;
        }
    }
    DBG_KMSG(45, "VIF Group %d Dev %d %s\n", GroupId, i, bEnable ? "is normal" : "is all disable");

    return bEnable;
}

static MI_S32 _MI_VIF_DRVCFG_SensorSTR(MI_SNR_PMStatus_e eType, MI_VIF_GROUP groupId, MI_VIF_DEV devId)
{
    MI_VIF_IMPL_ModRes_t *pstModRes = gp_stVifModRes;
    MI_U32 u32Status = 0;
    MI_U8 u8SnrPadId = 0;
    MI_U8 u8PlaneId = 0;

    g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(groupId, devId, &u8SnrPadId, &u8PlaneId);
    g_mi_sensor_internal_apis.mi_sensor_GetSnrPmStatus(u8SnrPadId, &u32Status);
    if (eType == E_MI_SNR_PM_RESUME)
    {
        if (u32Status == E_MI_SNR_PM_SUSPEND)
        {
            MI_VIF_IMPL_StreamOnOff(pstModRes->stGroupRes[MI_VIF_GROUP_OF(devId)].stDevRes[MI_VIF_DEV_OF(devId)].u8DevId, TRUE);
            if (g_mi_sensor_internal_apis.mi_sensor_ExitPreSuspend(u8SnrPadId, FALSE))
            {
                DBG_WRN(74, "group %d dev %d sensor %d exit presuspend fail\n", groupId, devId, u8SnrPadId);
                return E_MI_ERR_FAILED;
            }
        }
    }
    else if (u32Status == E_MI_SNR_PM_RESUME)
    {
        if (g_mi_sensor_internal_apis.mi_sensor_PreSuspend(u8SnrPadId))
        {
            DBG_WRN(82, "group %d dev %d sensor %d presuspend fail\n", groupId, devId, u8SnrPadId);
            return E_MI_ERR_FAILED;
        }
    }

    return MI_SUCCESS;
}

void MI_VIF_DRVCFG_GetSensorStatus(MI_VIF_DEV devId, MI_U32 *status)
{
    MI_U8 u8SnrPadId = 0;
    MI_U8 u8PlaneId = 0;

    g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(MI_VIF_GROUP_OF(devId), devId, &u8SnrPadId, &u8PlaneId);
    g_mi_sensor_internal_apis.mi_sensor_GetSnrPmStatus(u8SnrPadId, status);
}

MI_S32 MI_VIF_DRVCFG_Init(void)
{
    return DRV_VIF_Init();
}

MI_S32 MI_VIF_DRVCFG_Deinit(void)
{
    DRV_VIF_Deinit();

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_StreamOnOff(MI_VIF_DEV DevId, MI_BOOL bOnOff, MI_BOOL bCheckStatus)
{
    MI_VIF_GROUP GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_DevRes_t *pstDevRes = &gp_stVifModRes->stGroupRes[GroupId].stDevRes[MI_VIF_DEV_OF(DevId)];
    char *pszState = bOnOff ? "on" : "off";
    CUS_UserDefSnrInfo_t stSnrInfo;
    struct CamOsListHead_t *pos;
    MI_VIF_IMPL_ChnNode_t *pstNode;
    MI_VIF_DrvChnRes_t *pstDrvChnRes;
    MI_BOOL bStreamStatus;
    MI_U8 u8SnrPadId = 0;
    MI_U8 u8PlaneId = 0;
    MI_U32 u32WaitCnt = 0;
    MI_U32 u32ChnId;

    CAM_OS_LIST_FOR_EACH_PREV(pos, &pstDevRes->stDrvChnListHead)
    {
        pstNode = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_ChnNode_t, stChnListNode);
        pstDrvChnRes = pstNode->stDrvChnRes;
        u32ChnId = pstDrvChnRes->u32ChnId;
        if (bOnOff && pstDrvChnRes->stDrvChnCfg.mask_sel && pstDrvChnRes->stDrvChnCfg.mask_chn != u32ChnId)
        {
            continue;
        }

        DBG_KMSG(131, "DRV_VIF_StreamOnOff: vif dev%d chn%d stream %s \n", DevId, u32ChnId, pszState);
        if (DRV_VIF_VirtStreamOnOff(u32ChnId, bOnOff, TRUE))
        {
            DBG_WRN(134, "DRV_VIF_StreamOnOff, vif dev%d chn%d stream %s fail\n", DevId, u32ChnId, pszState);
            return MI_VIF_FAIL;
        }
        if (!bCheckStatus)
        {
            continue;
        }

        do
        {
            if (g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetUserDefInfo)
            {
                CamOsMemset(&stSnrInfo, 0, sizeof(stSnrInfo));
                if (g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(GroupId, DevId, &u8SnrPadId, &u8PlaneId))
                {
                    return MI_VIF_FAIL;
                }
                g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetUserDefInfo(u8SnrPadId, &stSnrInfo);
                if (stSnrInfo.bSnrSleep == TRUE)
                {
                    break;
                }
            }
            DRV_VIF_VirtGetStreamStatus(u32ChnId, &bStreamStatus);
            if (bStreamStatus == bOnOff)
            {
                DBG_KMSG(171, "vif Chn %d stream %s success!\n", u32ChnId, pszState);
                break;
            }
            if (pstDevRes->bDrvException)
            {
                DBG_WRN(178, "vif dev%d drv error, force stop!\n", pstDevRes->u8DevId);
                pstDevRes->bDrvException = FALSE;
                return -1;
            }
            u32WaitCnt++;
            CamOsUsSleep(MI_VIF_STREAM_POLL_US);
        } while (u32WaitCnt * MI_VIF_STREAM_POLL_US < MI_VIF_STREAM_TIMEOUT_US);

        if (u32WaitCnt * MI_VIF_STREAM_POLL_US >= MI_VIF_STREAM_TIMEOUT_US)
        {
            DBG_KMSG(190, "vif chn %d stream %s time out!\n", u32ChnId, pszState);
            return MI_VIF_FAIL;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_GetStreamStatus(MI_VIF_DEV DevId, MI_BOOL *bStreamStatus)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = &gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(DevId)].stDevRes[MI_VIF_DEV_OF(DevId)];
    MI_VIF_IMPL_ChnNode_t *pstNode;
    struct CamOsListHead_t *pos;

    CAM_OS_LIST_FOR_EACH_PREV(pos, &pstDevRes->stDrvChnListHead)
    {
        pstNode = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_ChnNode_t, stChnListNode);
        DRV_VIF_VirtGetStreamStatus(pstNode->stDrvChnRes->u32ChnId, bStreamStatus);
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_PortEnable(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = &gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(DevId)].stDevRes[MI_VIF_DEV_OF(DevId)];
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_VIF_DrvOutputRes_t *pstDrvOutputRes;
    struct CamOsListHead_t *pos;

    if (!pstPortRes->u8RefCnt)
    {
        CAM_OS_LIST_FOR_EACH(pos, &pstPortRes->stDrvOutputListHead)
        {
            pstDrvOutputRes = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_OutputNode_t, stOutputListNode)->stDrvOutputRes;
            DBG_KMSG(229, "DRV_VIF_EnableOutput:Dev %u Port %u Output %u \n", DevId, PortId, pstDrvOutputRes->u32OutputId);
            if (DRV_VIF_VirtEnableOutput(pstDrvOutputRes->u32OutputId))
            {
                DBG_ERR(233, "DRV_VIF_EnableOutput:Dev %u Port %u Output %u fail!!\n", DevId, PortId, pstDrvOutputRes->u32OutputId);
                return MI_VIF_FAIL;
            }
            pstDrvOutputRes->eStatus = E_VIF_OUTPUT_STATUS_WORKING;
            pstDrvOutputRes->bOutputEn = TRUE;
        }
        DBG_KMSG(242, "MI_VIF_DRVCFG_PortEnable Chn%d bNeedVifUnmask 1!\n", pstDevRes->u32MainChnId);
        pstDevRes->bNeedVifUnmask = TRUE;
        pstPortRes->u8RefCnt++;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_PortDisable(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = &gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(DevId)].stDevRes[MI_VIF_DEV_OF(DevId)];
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_VIF_DrvOutputRes_t *pstDrvOutputRes;
    struct CamOsListHead_t *pos;
    MI_S32 s32Ret = MI_SUCCESS;

    if (CamOsAtomicRead(&gp_stVifModRes->u32RealtimeBindCnt) <= 1)
    {
        MI_VIF_DRVCFG_StreamOnOff(DevId, FALSE, TRUE);
    }
    CAM_OS_LIST_FOR_EACH(pos, &pstPortRes->stDrvOutputListHead)
    {
        pstDrvOutputRes = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_OutputNode_t, stOutputListNode)->stDrvOutputRes;
        if (DRV_VIF_VirtDisableOutput(pstDrvOutputRes->u32OutputId))
        {
            DBG_ERR(265, "DRV_VIF_DisableOutput:Dev %u Port %u Output %u fail!!\n", DevId, PortId, pstDrvOutputRes->u32OutputId);
            s32Ret = MI_VIF_FAIL;
        }
        DBG_KMSG(270, "DRV_VIF_DisableOutput:Dev %u Port %u Output %u \n", DevId, PortId, pstDrvOutputRes->u32OutputId);
        pstDrvOutputRes->eStatus = E_VIF_OUTPUT_STATUS_READY;
        pstDrvOutputRes->bOutputEn = FALSE;
    }
    if (pstPortRes->u8RefCnt)
    {
        pstPortRes->u8RefCnt--;
    }

    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_PortCfg(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = &gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(DevId)].stDevRes[MI_VIF_DEV_OF(DevId)];
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_VIF_DrvOutputRes_t *pstDrvOutputRes;
    DRV_VIF_OutputCfg_t stOutputCfg;
    struct CamOsListHead_t *pos;
    MI_U32 u32ChnId;
    MI_S32 s32Ret;

    CAM_OS_LIST_FOR_EACH(pos, &pstPortRes->stDrvOutputListHead)
    {
        pstDrvOutputRes = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_OutputNode_t, stOutputListNode)->stDrvOutputRes;
        if (pstDrvOutputRes->bOutputEn)
        {
            continue;
        }

        u32ChnId = pstDrvOutputRes->u32BindChnId;
        CamOsMemset(&stOutputCfg, 0, sizeof(stOutputCfg));
        stOutputCfg.data_type = E_VIF_OUTPUT_DATA_TYPE_PIXEL;
        stOutputCfg.compress_mode = pstPortRes->stOutputPortAttr.eCompressMode;
        stOutputCfg.win.out_rect = pstPortRes->stOutputPortAttr.stCapRect;
        stOutputCfg.win.out_pix_format = pstPortRes->stOutputPortAttr.ePixFormat;
        stOutputCfg.win.pixel_width = pstDevRes->stDevAttr.eDataPrecision;
        if (MI_VIF_CHECK_NeedCrop(&pstDevRes->stDevAttr.stInputRect, &pstPortRes->stOutputPortAttr.stDestSize))
        {
            stOutputCfg.crop_en = TRUE;
        }
        if (pstDevRes->stDevAttr.eField == E_MI_SYS_FIELDTYPE_BOTH)
        {
            stOutputCfg.win.out_rect.u16Height = pstPortRes->stOutputPortAttr.stCapRect.u16Height / 2;
            stOutputCfg.field_en = TRUE;
        }
        stOutputCfg.pPrivateData = pstDevRes;
        stOutputCfg.OnEventCallBack = _MI_VIF_IMPL_OutputEventCallback;
        DBG_KMSG(320, "Dev%d, port %d, output %d,  DRV_VIF_OutputCfg crop(%d,%d,%d,%d), out(%dx%d), pixel%d compressmode %d, datatype%d, FieldCombine %d ,crop %d\n",
                 DevId, PortId, pstDrvOutputRes->u32OutputId, pstPortRes->stOutputPortAttr.stCapRect.u16X, pstPortRes->stOutputPortAttr.stCapRect.u16Y,
                 pstPortRes->stOutputPortAttr.stCapRect.u16Width, pstPortRes->stOutputPortAttr.stCapRect.u16Height, stOutputCfg.win.out_rect.u16Width,
                 stOutputCfg.win.out_rect.u16Height, stOutputCfg.win.out_pix_format, stOutputCfg.compress_mode, stOutputCfg.data_type, stOutputCfg.field_en,
                 stOutputCfg.crop_en);
        s32Ret = DRV_VIF_VirtOutputCfg(pstDrvOutputRes->u32OutputId, u32ChnId, &stOutputCfg);
        if (s32Ret)
        {
            DBG_ERR(333, "u32DevId %d, port %d, output %d DRV_VIF_OutputCfg ret %d, fail \n", DevId, PortId, pstDrvOutputRes->u32OutputId, s32Ret);
            return MI_VIF_FAIL;
        }
        CamOsMemcpy(&pstDrvOutputRes->stOuputCfg, &stOutputCfg, sizeof(stOutputCfg));
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_QueueFrameBuffer(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_BuffInfo_t *ptFbInfo)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = &gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(DevId)].stDevRes[MI_VIF_DEV_OF(DevId)];
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_VIF_IMPL_OutputNode_t *pstNode;
    struct CamOsListHead_t *pos;
    DRV_VIF_BufConf_t stBufConf;
    MI_U8 u8Retry = MI_VIF_QUEUE_RETRY;
    MI_S32 s32Ret = MI_SUCCESS;

    stBufConf.eCrcMode = ptFbInfo->eCrcMode;
    stBufConf.eFieldType = ptFbInfo->eFieldType;
    stBufConf.Stride = ptFbInfo->u32Stride[0];
    stBufConf.u8SkipFrame = ptFbInfo->u8SkipFrame;

    do
    {
        CamOsSpinLockIrqSave(&pstPortRes->stBufferSpinlock);
        CAM_OS_LIST_FOR_EACH(pos, &pstPortRes->stDrvOutputListHead)
        {
            pstNode = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_OutputNode_t, stOutputListNode);
            stBufConf.PhyAddr = pstNode->stDrvOutputRes->stOutputBufferInfo.phyAddr[0];
            stBufConf.CusFrameId = pstNode->stDrvOutputRes->stOutputBufferInfo.u32TaskId;
            MI_VIF_DEV_DBG(DevId, MI_VIF_DBG_BUFFER, 375, "QBuff output %u PhyAddr 0x%llx stride %u H %u Id %d\n", pstNode->stDrvOutputRes->u32OutputId,
                           stBufConf.PhyAddr, stBufConf.Stride, ptFbInfo->nCropH, pstNode->stDrvOutputRes->stOutputBufferInfo.u32TaskId);
            s32Ret = DRV_VIF_QueueBuff(pstNode->stDrvOutputRes->u32OutputId, &stBufConf);
        }
        CamOsSpinUnlockIrqRestore(&pstPortRes->stBufferSpinlock);
        if (s32Ret != -3 && s32Ret != -4)
        {
            break;
        }
        pstPortRes->stPortDbgInfo.u32EnqFailCount++;
        CamOsUsSleep(MI_VIF_QUEUE_RETRY_US);
    } while (--u8Retry);

    if (s32Ret)
    {
        DBG_WRN(402, "Dev %d port %d, DRV_VIF_QueueBuff failed, s32Ret %d, retrycnt:%d\n", DevId, PortId, s32Ret, MI_VIF_QUEUE_RETRY - u8Retry);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_QueryFrameInfo(MI_VIF_DEV DevId, MI_U32 u32OutputId, DRV_VIF_FrameInfo_t *pstDrvFrameInfo)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_PortStatQuery(MI_U32 u32OutputId, MI_VIF_PORT u32PortId, DRV_VIF_OutputStat_t *pstStat)
{
    MI_S32 s32Ret;

    if (!pstStat)
    {
        DBG_ERR(444, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    s32Ret = DRV_VIF_VirtQueryOutputInfo(u32OutputId, E_VIF_OUTPUT_INFO_OUTPUT_STATUS, pstStat);
    if (s32Ret)
    {
        DBG_ERR(450, "DRV_VIF_PortStatQuery fail  PortId %d output %d ret %d\n", u32PortId, u32OutputId, s32Ret);
        s32Ret = -1;
    }

    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_GroupSetConfig(MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GROUP GroupId)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    MI_VIF_DrvInputRes_t *pstDrvInputRes;
    DRV_VIF_InputCfg_t stInputCfg;
    DRV_VIF_SensorCfg_t stSensorCfg;
    struct CamOsListHead_t *pos;
    MI_U32 u32InputId;

    CAM_OS_LIST_FOR_EACH(pos, &pstGroupRes->stDrvInputListHead)
    {
        pstDrvInputRes = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_InputNode_t, stInputListNode)->stDrvInputRes;
        u32InputId = pstDrvInputRes->u32InputId;
        CamOsMemset(&stInputCfg, 0, sizeof(stInputCfg));
        stInputCfg.intf_mode = (DRV_VIF_IntfMode_e)pstGroupAttr->eIntfMode;
        CamOsMemset(&stSensorCfg, 0, sizeof(stSensorCfg));
        stSensorCfg.eScanMode = pstGroupAttr->eScanMode;
        DBG_KMSG(478, "GroupId%d Input%d, DRV_VIF_InputCfg clkedge%d, hdrmode %d, intfmode %d, eMultiplexMode %d, scanmaode %d \n", GroupId, u32InputId,
                 pstGroupAttr->eClkEdge, pstGroupAttr->eHDRType, pstGroupAttr->eIntfMode, pstGroupAttr->eWorkMode, pstGroupAttr->eScanMode);
        if (DRV_VIF_SensorCfg(u32InputId, stSensorCfg))
        {
            DBG_ERR(487, "SensorId%u DRV_VIF_SensorCfg failed!\n", u32InputId);
            return E_MI_ERR_FAILED;
        }
        if (DRV_VIF_VirtInputCfg(u32InputId, stInputCfg))
        {
            DBG_ERR(494, "InputId%u DRV_VIF_InputCfg failed!\n", u32InputId);
            return E_MI_ERR_FAILED;
        }
        CamOsMemcpy(&pstDrvInputRes->stDrvInputCfg, &stInputCfg, sizeof(stInputCfg));
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_GroupEnable(MI_VIF_GROUP GroupId)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    MI_VIF_DrvInputRes_t *pstDrvInputRes;
    struct CamOsListHead_t *pos;
    MI_U32 u32InputId;

    CAM_OS_LIST_FOR_EACH(pos, &pstGroupRes->stDrvInputListHead)
    {
        pstDrvInputRes = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_InputNode_t, stInputListNode)->stDrvInputRes;
        u32InputId = pstDrvInputRes->u32InputId;
        if (DRV_VIF_VirtEnableInput(u32InputId))
        {
            DBG_ERR(518, "InputId%u DRV_VIF_EnableInput failed!\n", u32InputId);
            return E_MI_ERR_FAILED;
        }
        pstDrvInputRes->eStatus = E_VIF_INPUT_STATUS_WORKING;
        DBG_KMSG(523, "GroupId%u InputId%u, DRV_VIF_EnableInput Success\n", GroupId, u32InputId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_GroupDisable(MI_VIF_GROUP GroupId)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    MI_VIF_DrvInputRes_t *pstDrvInputRes;
    struct CamOsListHead_t *pos;
    MI_U32 u32InputId;

    if (pstGroupRes->bEnable == TRUE)
    {
        CAM_OS_LIST_FOR_EACH(pos, &pstGroupRes->stDrvInputListHead)
        {
            pstDrvInputRes = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_InputNode_t, stInputListNode)->stDrvInputRes;
            u32InputId = pstDrvInputRes->u32InputId;
            DBG_KMSG(542, "GroupId%d InputId%d, DRV_VIF_DisableInput \n", GroupId, u32InputId);
            if (DRV_VIF_VirtDisableInput(u32InputId))
            {
                DBG_ERR(545, "InputId%u DRV_VIF_DisableInput failed!\n", u32InputId);
                return E_MI_ERR_FAILED;
            }
            pstDrvInputRes->eStatus = E_VIF_INPUT_STATUS_READY;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_DevSetConfig(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(DevId)];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(DevId)];
    MI_SYS_DataPrecision_e ePrecision = E_MI_SYS_DATA_PRECISION_MAX;
    MI_VIF_DrvChnRes_t *pstDrvChnRes;
    DRV_VIF_ChnCfg_t stChnCfg;
    struct CamOsListHead_t *pos;
    MI_U32 u32ChnId;

    if (MI_VIF_TRANS_PixelFormatToDataPrec(pstDevAttr->eInputPixel, &ePrecision))
    {
        DBG_ERR(566, "pixel %d convert to mhal pixel failed!! not support\n", pstDevAttr->eInputPixel);
        return MI_ERR_VIF_INVALID_PARA;
    }
    pstDevAttr->eDataPrecision = ePrecision;
    if (CAM_OS_LIST_EMPTY(&pstDevRes->stDrvChnListHead))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }

    CAM_OS_LIST_FOR_EACH(pos, &pstDevRes->stDrvChnListHead)
    {
        pstDrvChnRes = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_ChnNode_t, stChnListNode)->stDrvChnRes;
        u32ChnId = pstDrvChnRes->u32ChnId;
        CamOsMemset(&stChnCfg, 0, sizeof(stChnCfg));
        stChnCfg.fps = MI_VIF_DEFAULT_FPS;
        stChnCfg.win_info.in_pix_format = pstDevAttr->eInputPixel;
        stChnCfg.win_info.out_pix_format = pstDevAttr->eInputPixel;
        stChnCfg.win_info.pixel_width = pstDevAttr->eDataPrecision;
        stChnCfg.win_info.out_rect.u16X = pstDevAttr->stInputRect.u16X;
        stChnCfg.win_info.out_rect.u16Y = pstDevAttr->stInputRect.u16Y;
        stChnCfg.win_info.out_rect.u16Width = pstDevAttr->stInputRect.u16Width;
        stChnCfg.win_info.out_rect.u16Height =
            pstDevAttr->eField == E_MI_SYS_FIELDTYPE_BOTH ? pstDevAttr->stInputRect.u16Height / 2 : pstDevAttr->stInputRect.u16Height;
        stChnCfg.frame_rate = (pstDevAttr->eField == E_MI_SYS_FIELDTYPE_TOP || pstDevAttr->eField == E_MI_SYS_FIELDTYPE_BOTTOM) ? E_DRV_VIF_FRAMERATE_HALF
                                                                                                                             : E_DRV_VIF_FRAMERATE_FULL;
        MI_SYS_Proc_Print(1, 0, "\001" "7", "\x1b[0;37m",
                          "DRV_VIF_ChnCfg Dev%u, Chn%u cap(%d,%d,%d,%d), Pixel %d, dataprec %d,framerate %d fps%d\n", IS_PRINT_MATCH_vif, "", "", "", DevId,
                          u32ChnId, stChnCfg.win_info.out_rect.u16X, stChnCfg.win_info.out_rect.u16Y, stChnCfg.win_info.out_rect.u16Width,
                          stChnCfg.win_info.out_rect.u16Height, stChnCfg.win_info.in_pix_format, stChnCfg.win_info.pixel_width, stChnCfg.frame_rate,
                          stChnCfg.fps);
        stChnCfg.pPrivateData = pstDevRes;
        stChnCfg.OnChnEvent = _MI_VIF_IMPL_ChnEventCallback;
        if (pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_VC || pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_DOL
            || pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_LI || pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_COMPVS)
        {
            stChnCfg.mask_sel = 1;
            stChnCfg.mask_chn = u32ChnId % MI_VIF_DEV_NUM_PER_GROUP ? pstDevRes->u32MainChnId : u32ChnId;
        }
        else
        {
            stChnCfg.mask_sel = 0;
            stChnCfg.mask_chn = u32ChnId;
        }
        if (DRV_VIF_VirtChnCfg(u32ChnId, stChnCfg))
        {
            DBG_ERR(629, "ChnId%u DRV_VIF_ChnCfg failed!\n", u32ChnId);
            return E_MI_ERR_FAILED;
        }
        CamOsMemcpy(&pstDrvChnRes->stDrvChnCfg, &stChnCfg, sizeof(stChnCfg));
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_DevEnable(MI_VIF_DEV DevId)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = &gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(DevId)].stDevRes[MI_VIF_DEV_OF(DevId)];
    struct CamOsListHead_t *pos;
    MI_U32 u32ChnId;

    if (!pstDevRes->bEnable || pstDevRes->bAovLastFrame == TRUE)
    {
        CAM_OS_LIST_FOR_EACH(pos, &pstDevRes->stDrvChnListHead)
        {
            u32ChnId = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_ChnNode_t, stChnListNode)->stDrvChnRes->u32ChnId;
            DBG_KMSG(653, "DRV_VIF_EnableChn Dev%d Chn%d\n", DevId, u32ChnId);
            if (DRV_VIF_VirtEnableChn(u32ChnId))
            {
                DBG_ERR(656, "DevId%u DRV_VIF_EnableChn dev%d chn%d failed!\n", DevId, u32ChnId);
                return E_MI_ERR_FAILED;
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_DevDisable(MI_VIF_DEV DevId)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = &gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(DevId)].stDevRes[MI_VIF_DEV_OF(DevId)];
    struct CamOsListHead_t *pos;
    MI_U32 u32ChnId;

    if (pstDevRes->bEnable == TRUE)
    {
        CAM_OS_LIST_FOR_EACH(pos, &pstDevRes->stDrvChnListHead)
        {
            u32ChnId = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_ChnNode_t, stChnListNode)->stDrvChnRes->u32ChnId;
            DBG_KMSG(679, "DrvVifDisableChn:dev%d chn%d\n", DevId, u32ChnId);
            if (DRV_VIF_VirtDisableChn(u32ChnId))
            {
                DBG_ERR(682, "DRV_VIF_DisableChn dev%d chn%d failed!\n", DevId, u32ChnId);
                return E_MI_ERR_FAILED;
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_PatGen(MI_U32 u32InputId)
{
    MI_VIF_IMPL_GroupCtlAttr_t *pstGroupCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32InputId];

    if (pstGroupCtlAttr->stVifPatGen.nWidth != pstGroupCtlAttr->stOrigVifPatGen.nWidth
        || pstGroupCtlAttr->stVifPatGen.nHeight != pstGroupCtlAttr->stOrigVifPatGen.nHeight
        || pstGroupCtlAttr->stVifPatGen.nFps != pstGroupCtlAttr->stOrigVifPatGen.nFps
        || pstGroupCtlAttr->stVifPatGen.nChn != pstGroupCtlAttr->stOrigVifPatGen.nChn
        || pstGroupCtlAttr->stVifPatGen.eInputFmt != pstGroupCtlAttr->stOrigVifPatGen.eInputFmt
        || pstGroupCtlAttr->stVifPatGen.nFieldModeEnable != pstGroupCtlAttr->stOrigVifPatGen.nFieldModeEnable
        || pstGroupCtlAttr->stVifPatGen.nEnable != pstGroupCtlAttr->stOrigVifPatGen.nEnable)
    {
        CamOsMemcpy(&pstGroupCtlAttr->stVifPatGen, &pstGroupCtlAttr->stOrigVifPatGen, sizeof(pstGroupCtlAttr->stVifPatGen));
        CamOsPrintf("u32InputId %d, pattern wxh(%u %u) fps:%u, fmt:%u, chn:%hhu, fieldmode:%u ben %d\n", u32InputId, pstGroupCtlAttr->stVifPatGen.nWidth,
                    pstGroupCtlAttr->stVifPatGen.nHeight, pstGroupCtlAttr->stVifPatGen.nFps, pstGroupCtlAttr->stVifPatGen.eInputFmt,
                    pstGroupCtlAttr->stVifPatGen.nChn, pstGroupCtlAttr->stVifPatGen.nFieldModeEnable, pstGroupCtlAttr->stVifPatGen.nEnable);
        return DRV_VIF_PatGenConfig(u32InputId, &pstGroupCtlAttr->stVifPatGen);
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_DataGen(MI_U32 u32InputId, MI_BOOL bEnable)
{
    if (DRV_VIF_DataGenEnable(u32InputId, bEnable))
    {
        DBG_ERR(728, "u32InputId %d, bEn %d fail \n", u32InputId, bEnable);
        return E_MI_ERR_FAILED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_PreSuspend(MI_VIF_DEV DevId)
{
    MI_VIF_GROUP GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_DevRes_t *pstDevRes = &gp_stVifModRes->stGroupRes[GroupId].stDevRes[MI_VIF_DEV_OF(DevId)];
    MI_VIF_PORT PortId = 0;
    MI_U32 u32Status = 0;
    MI_U8 u8SnrPadId = 0;
    MI_U8 u8PlaneId = 0;

    DBG_KMSG(745, "dev %d, enable %d, suspend: %d\n", DevId, pstDevRes->bEnable, pstDevRes->bAovLastFrame);
    if (pstDevRes->bEnable && pstDevRes->bAovLastFrame != TRUE)
    {
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(GroupId, DevId, &u8SnrPadId, &u8PlaneId);
        g_mi_sensor_internal_apis.mi_sensor_GetSnrPmStatus(u8SnrPadId, &u32Status);
        if (u32Status == E_MI_SNR_PM_RESUME && _MI_VIF_DRVCFG_SensorSTR(E_MI_SNR_PM_SUSPEND, GroupId, DevId))
        {
            DBG_ERR(755, "_MI_VIF_DRVCFG_SensorSTR group %d dev %d failed\n", GroupId, DevId);
            return E_MI_ERR_FAILED;
        }
        MI_VIF_DRVCFG_StreamOnOff(DevId, FALSE, FALSE);
        if (pstDevRes->stPortRes[PortId].bEnable && MI_VIF_DRVCFG_PortDisable(DevId, PortId))
        {
            DBG_ERR(771, "DevId %d, PortId%u %s failed!\n", DevId, PortId, __FUNCTION__);
            return E_MI_ERR_FAILED;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_ExitPreSuspend(MI_VIF_DEV DevId)
{
    MI_VIF_GROUP GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_DevRes_t *pstDevRes = &gp_stVifModRes->stGroupRes[GroupId].stDevRes[MI_VIF_DEV_OF(DevId)];

    if (pstDevRes->bEnable)
    {
        DBG_KMSG(791, "dev %d, enable %d, suspend: %d\n", DevId, pstDevRes->bEnable, pstDevRes->bAovLastFrame);
        if (_MI_VIF_DRVCFG_SensorSTR(E_MI_SNR_PM_RESUME, GroupId, DevId))
        {
            return E_MI_ERR_FAILED;
        }
        pstDevRes->bNeedVifUnmask = TRUE;
        pstDevRes->bAovLastFrame = FALSE;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_Suspend(MI_VIF_DEV DevId)
{
    MI_VIF_GROUP GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_DevRes_t *pstDevRes = &gp_stVifModRes->stGroupRes[GroupId].stDevRes[MI_VIF_DEV_OF(DevId)];

    DBG_KMSG(813, "dev %d, enable %d, suspend: %d\n", DevId, pstDevRes->bEnable, pstDevRes->bAovLastFrame);
    if (pstDevRes->bEnable)
    {
        if (MI_VIF_DRVCFG_DevDisable(DevId))
        {
            return MI_ERR_VIF_BUSY;
        }
        pstDevRes->bAovLastFrame = TRUE;
        if (!_MI_VIF_DRVCFG_CheckDevGroupStatus(GroupId) && MI_VIF_DRVCFG_GroupDisable(GroupId))
        {
            DBG_ERR(832, "MI_VIF_DRVCFG_GroupDisable group %d failed\n", GroupId);
            return MI_ERR_VIF_BUSY;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_Resume(MI_VIF_DEV DevId)
{
    MI_VIF_GROUP GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(DevId)];
    MI_VIF_IntfMode_e eIntfMode = E_MI_VIF_MODE_BT656;
    MI_U32 u32Status = 0;

    if (pstDevRes->bEnable && pstDevRes->bAovLastFrame)
    {
        DBG_KMSG(862, "dev %d\n", DevId);
        if (!_MI_VIF_DRVCFG_CheckDevGroupStatus(GroupId))
        {
            MI_VIF_DRVCFG_GetSensorStatus(DevId, &u32Status);
            if (u32Status == E_MI_SNR_PM_SUSPEND)
            {
                eIntfMode = pstGroupRes->stGroupAttr.eIntfMode;
                pstGroupRes->stGroupAttr.eIntfMode = E_MI_VIF_MODE_MAX;
            }
            if (MI_VIF_DRVCFG_GroupSetConfig(&pstGroupRes->stGroupAttr, GroupId))
            {
                DBG_ERR(881, "devid %d groupid %d setGroupCfg failed!\n", DevId, GroupId);
                return E_MI_ERR_FAILED;
            }
            if (MI_VIF_DRVCFG_GroupEnable(GroupId))
            {
                DBG_ERR(888, "devid %d groupid %d enable failed!\n", DevId, GroupId);
                return E_MI_ERR_FAILED;
            }
        }
        if (MI_VIF_DRVCFG_DevSetConfig(DevId, &pstDevRes->stDevAttr))
        {
            DBG_ERR(896, "devid %d Resume failed!\n", DevId);
            return E_MI_ERR_FAILED;
        }
        if (MI_VIF_DRVCFG_DevEnable(DevId))
        {
            DBG_ERR(903, "devid %d Resume failed!\n", DevId);
            return E_MI_ERR_FAILED;
        }
        if (u32Status == E_MI_SNR_PM_SUSPEND)
        {
            pstGroupRes->stGroupAttr.eIntfMode = eIntfMode;
            if (MI_VIF_DRVCFG_GroupSetConfig(&pstGroupRes->stGroupAttr, GroupId))
            {
                DBG_ERR(914, "devid %d groupid %d setGroupCfg failed!\n", DevId, GroupId);
                return E_MI_ERR_FAILED;
            }
        }
    }

    return MI_SUCCESS;
}
