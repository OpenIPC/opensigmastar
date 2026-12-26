#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_sys_internal.h"
#include "mi_sensor_internal.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_impl.h"
#include "mi_vif_drvcfg.h"
#include "mi_vif_debug.h"
#include "mi_vif_check.h"
#include "mi_vif_trans.h"
#include "drv_vif_api.h"
#include "drv_vif_virt.h"
#include "drv_vif_debug.h"
#include "drv_vif_event.h"
#include "drv_vif_utils.h"
#include "vif_macros.h"

#define MI_VIF_STREAM_POLL_US    100
#define MI_VIF_STREAM_TIMEOUT_US 500000
#define MI_VIF_QUEUE_RETRY       100
#define MI_VIF_QUEUE_RETRY_US    200
#define MI_VIF_QUEUE_PIPE_NUM    4
#define MI_VIF_DEFAULT_FPS       30
#define MI_VIF_VALID_FRAME_MAX   8
#define MI_VIF_META_AE           2
#define MI_VIF_META_AF           4
#define MI_VIF_DUAL_MASTER_DEV   0
#define MI_VIF_DUAL_SLAVE_DEV    4
#define MI_VIF_DUAL_BIND_CNT     2

extern MI_VIF_IMPL_ModRes_t *gp_stVifModRes;

static MI_S32 _MI_VIF_DRVCFG_CheckDevGroupStatus(MI_VIF_GROUP groupId)
{
    MI_S32                  s32Status   = FALSE;
    MI_U8                   u8Dev       = 0;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];

    for (u8Dev = 0; u8Dev < MI_VIF_DEV_NUM_PER_GROUP; u8Dev++)
    {
        MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[u8Dev];

        if (pstDevRes->bEnable && !pstDevRes->bStrSuspend)
        {
            s32Status = TRUE;
            break;
        }
    }
    DBG_KMSG(47, "VIF Group %d Dev %d %s\n", groupId, u8Dev, s32Status ? "is normal" : "is all disable");
    return s32Status;
}

void MI_VIF_DRVCFG_DualSensorSTR(MI_SNR_PMStatus_e eType, MI_VIF_DEV devId)
{
    MI_U8                 u8SnrPad         = 0;
    MI_U8                 u8MasterPad      = 0;
    MI_U8                 u8SlavePad       = 0;
    MI_U8                 u8Plane          = 0;
    MI_VIF_IMPL_ModRes_t *pstModRes        = gp_stVifModRes;
    MI_VIF_IMPL_DevRes_t *pstDevResMaster  = &pstModRes->stGroupRes[0].stDevRes[0];
    MI_VIF_IMPL_DevRes_t *pstDevResSlave   = &pstModRes->stGroupRes[1].stDevRes[0];

    g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(MI_VIF_GROUP_OF(devId), devId, &u8SnrPad, &u8Plane);
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(MI_VIF_GROUP_OF(MI_VIF_DUAL_MASTER_DEV), MI_VIF_DUAL_MASTER_DEV, &u8MasterPad, &u8Plane);
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(MI_VIF_GROUP_OF(MI_VIF_DUAL_SLAVE_DEV), MI_VIF_DUAL_SLAVE_DEV, &u8SlavePad, &u8Plane);

    CamOsMutexLock(&pstModRes->stMutex);
    if (devId == MI_VIF_DUAL_MASTER_DEV)
    {
        pstDevResMaster->u32DualSnrStatus = eType;
    }
    else if (devId == MI_VIF_DUAL_SLAVE_DEV)
    {
        pstDevResSlave->u32DualSnrStatus = eType;
    }
    CamOsPrintf("[%s] pad:%d eType:%d M:%d S:%d\n", __FUNCTION__, u8SnrPad, eType, pstDevResMaster->u32DualSnrStatus,
                pstDevResSlave->u32DualSnrStatus);
    if (pstDevResMaster->u32DualSnrStatus == eType && pstDevResSlave->u32DualSnrStatus == eType)
    {
        if (eType == E_MI_SNR_PM_RESUME)
        {
            if (g_mi_sensor_internal_apis.mi_sensor_ExitPreSuspend(u8SlavePad))
            {
                DBG_WRN(85, "dev %d sensor %d exit presuspend fail", devId, u8SlavePad);
            }
            if (g_mi_sensor_internal_apis.mi_sensor_ExitPreSuspend(u8MasterPad))
            {
                DBG_WRN(89, "dev %d sensor %d exit presuspend fail", devId, u8MasterPad);
            }
        }
        else
        {
            if (g_mi_sensor_internal_apis.mi_sensor_PreSuspend(u8SlavePad))
            {
                DBG_WRN(96, "dev %d sensor %d exit presuspend fail", devId, u8SlavePad);
            }
            if (g_mi_sensor_internal_apis.mi_sensor_PreSuspend(u8MasterPad))
            {
                DBG_WRN(100, "dev %d sensor %d exit presuspend fail", devId, u8MasterPad);
            }
        }
    }
    CamOsMutexUnlock(&pstModRes->stMutex);
}

MI_S32 MI_VIF_DRVCFG_SensorSTR(MI_SNR_PMStatus_e eType, MI_VIF_GROUP groupId, MI_VIF_DEV devId)
{
    MI_U8                 u8SnrPad = 0, u8Plane = 0;
    MI_U32                u32Status = 0;
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_ModRes_t *pstModRes = gp_stVifModRes;

    g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(groupId, devId, &u8SnrPad, &u8Plane);
    g_mi_sensor_internal_apis.mi_sensor_GetSnrPmStatus(u8SnrPad, &u32Status);
    DBG_KMSG(117, "eType:%d, snrPmSts:%d, snrPad:%d, snrPlane:%d\n", eType, u32Status, u8SnrPad, u8Plane);

    if (eType == E_MI_SNR_PM_RESUME && u32Status == E_MI_SNR_PM_SUSPEND)
    {
        if (CamOsAtomicRead(&pstModRes->u32RealtimeBindCnt) == MI_VIF_DUAL_BIND_CNT)
        {
            MI_VIF_DRVCFG_DualSensorSTR(eType, devId);
        }
        else
        {
            if (g_mi_sensor_internal_apis.mi_sensor_ExitPreSuspend(u8SnrPad))
            {
                DBG_WRN(129, "group %d dev %d sensor %d exit presuspend fail", groupId, devId, u8SnrPad);
                return E_MI_ERR_FAILED;
            }
        }
    }
    else if (eType == E_MI_SNR_PM_SUSPEND && u32Status == E_MI_SNR_PM_RESUME)
    {
        if (CamOsAtomicRead(&pstModRes->u32RealtimeBindCnt) == MI_VIF_DUAL_BIND_CNT)
        {
            MI_VIF_DRVCFG_DualSensorSTR(eType, devId);
        }
        else
        {
            if (g_mi_sensor_internal_apis.mi_sensor_PreSuspend(u8SnrPad))
            {
                DBG_WRN(144, "group %d dev %d sensor %d presuspend fail", groupId, devId, u8SnrPad);
                return E_MI_ERR_FAILED;
            }
        }
        if (g_miVifInternalApis.mi_vif_FrameEndNotify)
        {
            pstDevRes->stFrameEndInfo.vifDevId = devId;
            pstDevRes->stFrameEndInfo.u32FrameCnt++;
            pstDevRes->stFrameEndInfo.bDoneFlag = TRUE;
            g_miVifInternalApis.mi_vif_FrameEndNotify(&pstDevRes->stFrameEndInfo);
        }
    }
    return MI_SUCCESS;
}

void MI_VIF_DRVCFG_GetSensorStatus(MI_VIF_DEV devId, MI_U32 *status)
{
    MI_U8        u8SnrPad = 0, u8Plane = 0;
    MI_VIF_GROUP groupId = MI_VIF_GROUP_OF(devId);

    g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(groupId, devId, &u8SnrPad, &u8Plane);
    g_mi_sensor_internal_apis.mi_sensor_GetSnrPmStatus(u8SnrPad, status);
}

MI_S32 MI_VIF_DRVCFG_Init(VifPMStatus_e ePmStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = DRV_VIF_Init(ePmStatus);
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_Deinit(VifPMStatus_e ePmStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DRV_VIF_Deinit(ePmStatus);
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_StreamOnOff(MI_VIF_DEV devId, MI_BOOL bOnOff, MI_BOOL bCheckStatus)
{
    MI_S32                 s32Ret        = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t  *pstDevRes     = MI_VIF_DEV_RES(devId);
    MI_U32                 u32ChnId      = 0;
    MI_U32                 u32CheckCnt   = 0;
    MI_VIF_IMPL_ChnNode_t *stChnNode     = NULL;
    MI_BOOL                bStreamStatus = FALSE;
    MI_U8                  u8SnrPad      = 0;
    MI_U8                  u8Plane       = 0;
    MI_VIF_GROUP           groupId       = MI_VIF_GROUP_OF(devId);

    CAM_OS_LIST_FOR_EACH_ENTRY_REVERSE(stChnNode, &pstDevRes->stDrvChnListHead, stChnListNode)
    {
        if (stChnNode == CAM_OS_LIST_POISON2 || stChnNode == CAM_OS_LIST_POISON1 || stChnNode == NULL)
        {
            DBG_WRN(201, "DRV_VIF_StreamOnOff: fail for vif has been destroyed(%px)\n", stChnNode);
            return MI_VIF_FAIL;
        }
        u32ChnId = stChnNode->stDrvChnRes->u32ChnId;
        if (bOnOff && stChnNode->stDrvChnRes->stDrvChnCfg.mask_sel != u32ChnId)
        {
            continue;
        }

        DBG_KMSG(212, "DRV_VIF_StreamOnOff: vif dev%d chn%d stream %s \n", devId, u32ChnId, bOnOff ? "on" : "off");
        if (DRV_VIF_VirtStreamOnOff(u32ChnId, bOnOff, TRUE))
        {
            DBG_WRN(215, "DRV_VIF_StreamOnOff, vif dev%d chn%d stream %s fail\n", devId, u32ChnId, bOnOff ? "on" : "off");
            return MI_VIF_FAIL;
        }
        if (!bCheckStatus)
        {
            continue;
        }

        u32CheckCnt = 0;
        do
        {
            if (g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetUserDefInfo)
            {
                CUS_UserDefSnrInfo_t stUserDefInfo;

                CamOsMemset(&stUserDefInfo, 0, sizeof(stUserDefInfo));
                g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(groupId, devId, &u8SnrPad, &u8Plane);
                if (u8SnrPad > 2)
                {
                    DBG_ERR(239, "[%s](%d)u8SnrPad=%d is Lager than the VIF_MAX_GROUP_NUM=%d\n", __func__, 239, u8SnrPad, 2);
                    return MI_VIF_FAIL;
                }
                g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetUserDefInfo(u8SnrPad, &stUserDefInfo);
                if (stUserDefInfo.bSnrSleep == TRUE)
                {
                    break;
                }
            }
            DRV_VIF_VirtGetStreamStatus(u32ChnId, &bStreamStatus);
            if (bStreamStatus == bOnOff)
            {
                DBG_KMSG(254, "vif Chn %d stream %s success!\n", u32ChnId, bOnOff ? "on" : "off");
                break;
            }
            if (pstDevRes->bDrvException)
            {
                DBG_WRN(261, "vif dev%d drv error, force stop!\n", pstDevRes->u8DevId);
                pstDevRes->bDrvException = FALSE;
                return -1;
            }
            u32CheckCnt++;
            CamOsUsSleep(MI_VIF_STREAM_POLL_US);
        } while (u32CheckCnt * MI_VIF_STREAM_POLL_US < MI_VIF_STREAM_TIMEOUT_US);

        if (u32CheckCnt * MI_VIF_STREAM_POLL_US >= MI_VIF_STREAM_TIMEOUT_US)
        {
            DBG_KMSG(273, "vif chn %d stream %s time out!\n", u32ChnId, bOnOff ? "on" : "off");
            return MI_VIF_FAIL;
        }
    }
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_GetStreamStatus(MI_VIF_DEV DevId, MI_BOOL *bStreamStatus)
{
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t  *pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_U32                 u32ChnId  = 0;
    MI_VIF_IMPL_ChnNode_t *stChnNode = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY_REVERSE(stChnNode, &pstDevRes->stDrvChnListHead, stChnListNode)
    {
        u32ChnId = stChnNode->stDrvChnRes->u32ChnId;
        DRV_VIF_VirtGetStreamStatus(u32ChnId, bStreamStatus);
    }
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_PortEnable(MI_VIF_DEV devId, MI_VIF_PORT portld)
{
    MI_S32                    s32Ret        = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t     *pstDevRes     = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_PortRes_t    *pstPortRes    = &pstDevRes->stPortRes[portld];
    MI_VIF_IMPL_OutputNode_t *pstOutputNode = NULL;

    if (pstPortRes->u8RefCnt == 0)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstOutputNode, &pstPortRes->stDrvOutputListHead, stOutputListNode)
        {
            MI_VIF_IMPL_DrvOutputRes_t *pstDrvOutputRes = pstOutputNode->stDrvOutputRes;

            DBG_KMSG(314, "DRV_VIF_EnableOutput:Dev %u Port %u Output %u \n", devId, portld, pstDrvOutputRes->u32OutputId);
            if (DRV_VIF_VirtEnableOutput(pstDrvOutputRes->u32OutputId))
            {
                DBG_ERR(317, "DRV_VIF_EnableOutput:Dev %u Port %u Output %u fail!!\n", devId, portld, pstDrvOutputRes->u32OutputId);
                return MI_VIF_FAIL;
            }
            pstDrvOutputRes->eStatus   = E_VIF_OUTPUT_STATUS_WORKING;
            pstDrvOutputRes->bOutputEn = TRUE;
        }
        DBG_KMSG(326, "MI_VIF_DRVCFG_PortEnable Chn%d bNeedVifUnmask 1!\n", pstDevRes->u32MainChnId);
        pstDevRes->bNeedVifUnmask = TRUE;
        pstPortRes->u8RefCnt++;
        if (gp_stVifModRes->pstModuleCtlAttr->bSensorMonitor == TRUE)
        {
            MI_VIF_IMPL_MonitorSensor(devId, TRUE);
        }
    }
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_PortDisable(MI_VIF_DEV devId, MI_VIF_PORT portld)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_VIF_IMPL_PortRes_t       *pstPortRes       = &MI_VIF_DEV_RES(devId)->stPortRes[portld];
    MI_VIF_IMPL_OutputNode_t    *pstOutputNode    = NULL;
    MI_U32                       u32Status        = 0;
    MI_U32                       groupId          = MI_VIF_GROUP_OF(devId);
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;
    MI_VIF_IMPL_GroupRes_t      *pstGroupRes      = &gp_stVifModRes->stGroupRes[groupId];
    VifInputCfg_t                intputCfg        = {0};
    MI_BOOL                      bChangeClk       = FALSE;

    if (pstPortRes->u8RefCnt == 0)
    {
        DBG_WRN(347, "[%s]:Dev %u Port %u call disable before enable!!!\n", __FUNCTION__, devId, portld);
        return s32Ret;
    }

    MI_VIF_DRVCFG_GetSensorStatus(devId, &u32Status);
    if (u32Status == E_MI_SNR_PM_SUSPEND)
    {
        intputCfg.intf_mode = E_DRV_VIF_MODE_PATGEN;
        DRV_VIF_VirtInputCfg(groupId, intputCfg);
        MI_VIF_DRVCFG_StreamOnOff(devId, FALSE, FALSE);
        bChangeClk = TRUE;
    }
    else
    {
        MI_VIF_DRVCFG_StreamOnOff(devId, FALSE, TRUE);
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstOutputNode, &pstPortRes->stDrvOutputListHead, stOutputListNode)
    {
        MI_VIF_IMPL_DrvOutputRes_t *pstDrvOutputRes = pstOutputNode->stDrvOutputRes;

        if (pstModuleCtlAttr->bSensorMonitor == TRUE)
        {
            MI_VIF_IMPL_MonitorSensor(devId, FALSE);
        }
        if (DRV_VIF_VirtDisableOutput(pstDrvOutputRes->u32OutputId))
        {
            DBG_ERR(379, "DRV_VIF_DisableOutput:Dev %u Port %u Output %u fail!!\n", devId, portld, pstDrvOutputRes->u32OutputId);
            s32Ret = MI_VIF_FAIL;
            goto exit;
        }
        DBG_KMSG(384, "DRV_VIF_DisableOutput:Dev %u Port %u Output %u \n", devId, portld, pstDrvOutputRes->u32OutputId);
        pstDrvOutputRes->eStatus   = E_VIF_OUTPUT_STATUS_READY;
        pstDrvOutputRes->bOutputEn = FALSE;
    }
    pstPortRes->u8RefCnt--;

exit:
    if (bChangeClk)
    {
        intputCfg.intf_mode = (VifIntfMode_e)pstGroupRes->stGroupAttr.eIntfMode;
        DRV_VIF_VirtInputCfg(groupId, intputCfg);
        DBG_INFO(399, "group:%d, dev:%d change back souce:%d\n", groupId, devId, intputCfg.intf_mode);
    }
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_PortCfg(MI_VIF_DEV devId, MI_VIF_PORT portld)
{
    MI_S32                    s32Ret        = MI_SUCCESS;
    MI_VIF_IMPL_GroupRes_t   *pstGroupRes   = &gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(devId)];
    MI_VIF_IMPL_DevRes_t     *pstDevRes     = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(devId)];
    MI_VIF_IMPL_PortRes_t    *pstPortRes    = &pstDevRes->stPortRes[portld];
    MI_VIF_IMPL_OutputNode_t *pstOutputNode = NULL;
    MI_SYS_DataPrecision_e    eMIDataPrec   = E_MI_SYS_DATA_PRECISION_MAX;
    MI_SYS_BayerId_e          eMIBayerId    = E_MI_SYS_PIXEL_BAYERID_MAX;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstOutputNode, &pstPortRes->stDrvOutputListHead, stOutputListNode)
    {
        VifOutputCfg_t              stDrvOutputCfg;
        MI_VIF_IMPL_DrvOutputRes_t *pstDrvOutputRes = pstOutputNode->stDrvOutputRes;
        MI_U32                      chnId           = pstDrvOutputRes->u32BindChnId;

        if (pstDrvOutputRes->bOutputEn)
        {
            continue;
        }

        CamOsMemset(&stDrvOutputCfg, 0, sizeof(stDrvOutputCfg));
        stDrvOutputCfg.data_type          = E_VIF_OUTPUT_DATA_TYPE_PIXEL;
        stDrvOutputCfg.compress_mode      = pstPortRes->stOutputPortAttr.eCompressMode;
        stDrvOutputCfg.win.out_rect       = pstPortRes->stOutputPortAttr.stCapRect;
        stDrvOutputCfg.win.out_pix_format = pstPortRes->stOutputPortAttr.ePixFormat;
        stDrvOutputCfg.win.pixel_width    = pstDevRes->stDevAttr.eDataPrecision;
        if (MI_VIF_TRANS_PixelFormatToDataPrec(pstDevRes->stDevAttr.eInputPixel, &eMIBayerId, &eMIDataPrec))
        {
            DBG_ERR(436, "pixel %d convert to mhal pixel failed!! not support\n", pstDevRes->stDevAttr.eInputPixel);
            return MI_ERR_VIF_INVALID_PARA;
        }
        stDrvOutputCfg.cfa_src_format = eMIBayerId;
        stDrvOutputCfg.cfa_trans_en   = TRUE;
        stDrvOutputCfg.crop_en        = TRUE;
        if (MI_VIF_CHECK_PortNeedCfa(pstDevRes, pstPortRes))
        {
            stDrvOutputCfg.cfa_trans_en   = TRUE;
            stDrvOutputCfg.cfa_dst_format = (pstDevRes->eIspExpectFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX;
        }
        else
        {
            stDrvOutputCfg.cfa_trans_en = FALSE;
        }
        if (pstDevRes->stDevAttr.eField == E_MI_SYS_FIELDTYPE_BOTH)
        {
            stDrvOutputCfg.win.out_rect.u16Height = pstPortRes->stOutputPortAttr.stCapRect.u16Height / 2;
            stDrvOutputCfg.field_en               = TRUE;
        }
        stDrvOutputCfg.pPrivateData         = pstDevRes;
        stDrvOutputCfg.OnEventCallBack      = MI_VIF_IMPL_OutputEventCallback;
        stDrvOutputCfg.sta_attr.dev_id      = devId;
        stDrvOutputCfg.sta_attr.hdr_mode    = pstGroupRes->stGroupAttr.eHDRType;
        stDrvOutputCfg.sta_attr.bind_type   = pstPortRes->stBindSetting.u16BindMode;
        stDrvOutputCfg.sta_attr.ai_bnr_type = pstGroupRes->stGroupAttr.stAiIspAttr.stVifAiBnrAttr.eAiSourceType;
        stDrvOutputCfg.sta_attr.ai_hdr_type = pstGroupRes->stGroupAttr.stAiIspAttr.stVifAiHdrAttr.bAiHdrEn;
        stDrvOutputCfg.sta_attr.meta_mask   = pstGroupRes->stGroupAttr.stMetaDataAttr.u32MetaDataTypeMask;
        CamOsMemcpy(&stDrvOutputCfg.stPipeMsg, &pstDrvOutputRes->stPipeMsg, sizeof(DRV_VIF_AiPipeMsg_t));

        DBG_KMSG(472, "Dev%d, port %d, output %d,  DRV_VIF_OutputCfg crop(%d,%d,%d,%d), out(%dx%d), pixel%d compressmode %d, datatype%d, FieldCombine %d crop %d cfa_trans %d\n",
                 devId, portld, pstDrvOutputRes->u32OutputId, pstPortRes->stOutputPortAttr.stCapRect.u16X, pstPortRes->stOutputPortAttr.stCapRect.u16Y,
                 pstPortRes->stOutputPortAttr.stCapRect.u16Width, pstPortRes->stOutputPortAttr.stCapRect.u16Height,
                 stDrvOutputCfg.win.out_rect.u16Width, stDrvOutputCfg.win.out_rect.u16Height, stDrvOutputCfg.win.out_pix_format,
                 stDrvOutputCfg.compress_mode, stDrvOutputCfg.data_type, stDrvOutputCfg.field_en, stDrvOutputCfg.crop_en,
                 stDrvOutputCfg.cfa_trans_en);
        s32Ret = DRV_VIF_VirtOutputCfg(pstDrvOutputRes->u32OutputId, chnId, &stDrvOutputCfg);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(485, "u32DevId %d, port %d, output %d DRV_VIF_OutputCfg ret %d, fail \n", devId, portld, pstDrvOutputRes->u32OutputId, s32Ret);
            return MI_VIF_FAIL;
        }
        CamOsMemcpy(&pstDrvOutputRes->stOuputCfg, &stDrvOutputCfg, sizeof(VifOutputCfg_t));
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_DRVCFG_CheckQueueRoom(MI_VIF_IMPL_PortRes_t *pstDevPortRes)
{
    MI_VIF_IMPL_OutputNode_t *pstOutputNode = NULL;
    MI_S32                    s32Ret        = MI_SUCCESS;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstOutputNode, &pstDevPortRes->stDrvOutputListHead, stOutputListNode)
    {
        s32Ret = DRV_VIF_CheckQueueRoom(pstOutputNode->stDrvOutputRes->u32OutputId);
        if (s32Ret)
        {
            break;
        }
    }
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_QueueFrameBuffer(MI_VIF_DEV devId, MI_VIF_PORT portld, MI_VIF_IMPL_BuffInfo_t *ptFbInfo)
{
    MI_S32                    s32Ret                = MI_SUCCESS;
    MI_VIF_IMPL_PortRes_t    *pstDevPortRes         = &MI_VIF_DEV_RES(devId)->stPortRes[portld];
    MI_U8                     u8RetryQueueBufferCnt = MI_VIF_QUEUE_RETRY;
    MI_VIF_IMPL_OutputNode_t *pstOutputNode         = NULL;
    VifBufConf_t              stDrvBufConf;
    MI_VIF_IMPL_GroupRes_t   *pstGroupRes           = &gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(devId)];
    MI_U32                    u32ChnPerInput        = pstGroupRes->stGroupAttr.eHDRFusionTpye + 1;
    MI_U32                    u32Output             = 0;
    MI_U32                    u32Queued             = 0;

    CamOsMemset(&stDrvBufConf, 0, sizeof(stDrvBufConf));
    stDrvBufConf.eCrcMode    = ptFbInfo->eCrcMode;
    stDrvBufConf.eFieldType  = ptFbInfo->eFieldType;
    stDrvBufConf.u8SkipFrame = ptFbInfo->u8SkipFrame;

    do
    {
        u32Output = 0;
        CamOsSpinLockIrqSave(&pstDevPortRes->stBufferSpinlock);
        s32Ret = MI_SUCCESS;
        if (!u32Queued && pstGroupRes->u32GroupMapCnt > 1)
        {
            s32Ret = _MI_VIF_DRVCFG_CheckQueueRoom(pstDevPortRes);
        }
        CAM_OS_LIST_FOR_EACH_ENTRY(pstOutputNode, &pstDevPortRes->stDrvOutputListHead, stOutputListNode)
        {
            if (s32Ret)
            {
                break;
            }
            if (u32Output++ < u32Queued)
            {
                continue;
            }
            if (stDrvBufConf.MultiPushSel.PipeNum >= MI_VIF_QUEUE_PIPE_NUM)
            {
                DBG_ERR(527, "MI_VIF_DRVCFG_QueueFrameBuffer fail! buf num:%d per task >= %d\n", stDrvBufConf.MultiPushSel.PipeNum,
                        MI_VIF_QUEUE_PIPE_NUM);
                CamOsSpinUnlockIrqRestore(&pstDevPortRes->stBufferSpinlock);
                return MI_ERR_VIF_INVALID_PARA;
            }
            stDrvBufConf.PhyAddr[stDrvBufConf.MultiPushSel.PipeNum]   = pstOutputNode->stDrvOutputRes->stOutputBufferInfo.phyAddr[0];
            stDrvBufConf.Stride[stDrvBufConf.MultiPushSel.PipeNum]    = ptFbInfo->u32Stride[0];
            stDrvBufConf.PipeIdTab[stDrvBufConf.MultiPushSel.PipeNum] = pstOutputNode->stDrvOutputRes->u32OutputId;
            stDrvBufConf.CusFrameId                                   = pstOutputNode->stDrvOutputRes->stOutputBufferInfo.u32TaskId;
            if (pstOutputNode->stDrvOutputRes->stOutputBufferInfo.u32MetaDataTypeMask)
            {
                if (pstOutputNode->stDrvOutputRes->stOutputBufferInfo.PhyMetaDataAddr[MI_VIF_META_AE]
                    && pstOutputNode->stDrvOutputRes->stOutputBufferInfo.PhyMetaDataAddr[MI_VIF_META_AE] != stDrvBufConf.PhyAddrAe)
                {
                    stDrvBufConf.PhyAddrAe = pstOutputNode->stDrvOutputRes->stOutputBufferInfo.PhyMetaDataAddr[MI_VIF_META_AE];
                    stDrvBufConf.StrideAe  = pstOutputNode->stDrvOutputRes->stOutputBufferInfo.u32MetaDataSize[MI_VIF_META_AE];
                    stDrvBufConf.PhyAddrAf = pstOutputNode->stDrvOutputRes->stOutputBufferInfo.PhyMetaDataAddr[MI_VIF_META_AF];
                    stDrvBufConf.StrideAf  = pstOutputNode->stDrvOutputRes->stOutputBufferInfo.u32MetaDataSize[MI_VIF_META_AF];
                }
            }
            MI_VIF_DEV_DBG(devId, MI_VIF_DBG_BUFFER, 553, "QBuff output %u PhyAddr 0x%llx stride %u H %u Id %d(%#x) metamask:%u\n",
                           pstOutputNode->stDrvOutputRes->u32OutputId, stDrvBufConf.PhyAddr[stDrvBufConf.MultiPushSel.PipeNum],
                           stDrvBufConf.Stride[stDrvBufConf.MultiPushSel.PipeNum], ptFbInfo->nCropH,
                           pstOutputNode->stDrvOutputRes->stOutputBufferInfo.u32TaskId, stDrvBufConf.CusFrameId,
                           pstGroupRes->stGroupAttr.stMetaDataAttr.u32MetaDataTypeMask);
            stDrvBufConf.MultiPushSel.PipeNum++;
            if (stDrvBufConf.MultiPushSel.PipeNum < u32ChnPerInput)
            {
                continue;
            }
            if (pstGroupRes->stGroupAttr.stMetaDataAttr.u32MetaDataTypeMask)
            {
                stDrvBufConf.MultiPushSel.MultiPushAct = TRUE;
            }
            s32Ret                            = DRV_VIF_QueueBuff(stDrvBufConf.PipeIdTab[0], &stDrvBufConf);
            stDrvBufConf.MultiPushSel.PipeNum = 0;
            if (s32Ret)
            {
                break;
            }
            u32Queued = u32Output;
        }
        CamOsSpinUnlockIrqRestore(&pstDevPortRes->stBufferSpinlock);
        if (stDrvBufConf.MultiPushSel.PipeNum)
        {
            DBG_ERR(540, "Dev %d port %d has %d outputs, %d per input\n", devId, portld, u32Output, u32ChnPerInput);
            return MI_ERR_VIF_INVALID_PARA;
        }
        if (s32Ret == -3 || s32Ret == -4 || s32Ret == -1)
        {
            pstDevPortRes->stPortDbgInfo.u32EnqFailCount++;
            CamOsUsSleep(MI_VIF_QUEUE_RETRY_US);
            u8RetryQueueBufferCnt--;
        }
        else
        {
            break;
        }
    } while (u8RetryQueueBufferCnt);

    if (s32Ret != MI_SUCCESS)
    {
        DBG_WRN(592, "Dev %d port %d, DRV_VIF_QueueBuff failed, s32Ret %d, retrycnt:%d\n", devId, portld, s32Ret,
                MI_VIF_QUEUE_RETRY - u8RetryQueueBufferCnt);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_QueryFrameInfo(MI_VIF_DEV DevId, MI_U32 u32OutputId, DRV_VIF_FrameInfo_t *pstDrvFrameInfo)
{
    MI_S32                      s32Ret    = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t       *pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_DrvOutputRes_t *outputRes = &gp_stVifModRes->stDrvRes.stDrvOutputRes[u32OutputId];

    s32Ret = DRV_VIF_VirtQueryBuffInfo(u32OutputId, pstDrvFrameInfo);
    if (pstDevRes->stDevAttr.eField == E_MI_SYS_FIELDTYPE_BOTH)
    {
        pstDrvFrameInfo->u64DoneBase -= outputRes->stOutputBufferInfo.u16BuffStride[0];
    }
    if (s32Ret != MI_SUCCESS || pstDrvFrameInfo->u8ValidCnt > MI_VIF_VALID_FRAME_MAX)
    {
        DBG_WRN(615, "Output%d, queryframeinfo error, validcnt:%u, ret:%d\n", u32OutputId, pstDrvFrameInfo->u8ValidCnt, s32Ret);
    }
    MI_VIF_DEV_DBG(DevId, MI_VIF_DBG_ISR, 619,
                   "DevId%d, OutputId%u, donebase:0x%llx currentW:0x%llx dvAdd:%u fifodepths:%u wdmaInactive:%u\n", DevId, u32OutputId,
                   pstDrvFrameInfo->u64DoneBase, pstDrvFrameInfo->u64CurrentWrite, pstDrvFrameInfo->u64DVAddr, pstDrvFrameInfo->u8ValidCnt,
                   pstDrvFrameInfo->u8WdmaInactive);
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_PortStatQuery(MI_U32 u32OutputId, MI_VIF_PORT u32PortId, VifOutputStat_t *pstStat)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VIF_CHECK_POINTER(632, pstStat);
    s32Ret = DRV_VIF_VirtQueryOutputInfo(u32OutputId, E_VIF_OUTPUT_INFO_OUTPUT_STATUS, pstStat);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(638, "DRV_VIF_PortStatQuery fail  portld %d output %d ret %d\n", u32PortId, u32OutputId, s32Ret);
        return -1;
    }
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_GroupSetConfig(MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GROUP groupId)
{
    MI_S32                   s32Ret      = MI_SUCCESS;
    MI_VIF_IMPL_GroupRes_t  *pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];
    MI_VIF_IMPL_InputNode_t *pos         = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstGroupRes->stDrvInputListHead, stInputListNode)
    {
        VifInputCfg_t              stDrvInputCfg;
        DRV_VIF_SensorCfg_t        stDrvSensorAttr;
        MI_VIF_IMPL_DrvInputRes_t *pstDrvInputRes = pos->stDrvInputRes;
        MI_U32                     inputId        = pstDrvInputRes->u32InputId;

        CamOsMemset(&stDrvInputCfg, 0, sizeof(stDrvInputCfg));
        stDrvInputCfg.intf_mode = (VifIntfMode_e)pstGroupAttr->eIntfMode;
        CamOsMemset(&stDrvSensorAttr, 0, sizeof(stDrvSensorAttr));
        stDrvSensorAttr.eScanMode = pstGroupAttr->eScanMode;
        DBG_KMSG(666, "groupId%d Input%d, DRV_VIF_InputCfg clkedge%d, hdrmode %d, intfmode %d, eMultiplexMode %d, scanmaode %d \n", groupId, inputId,
                 pstGroupAttr->eClkEdge, pstGroupAttr->eHDRType, pstGroupAttr->eIntfMode, pstGroupAttr->eWorkMode, pstGroupAttr->eScanMode);
        if (DRV_VIF_SensorCfg(inputId, stDrvSensorAttr))
        {
            DBG_ERR(675, "SensorId%u DRV_VIF_SensorCfg failed!\n", inputId);
            return E_MI_ERR_FAILED;
        }
        if (DRV_VIF_VirtInputCfg(inputId, stDrvInputCfg))
        {
            DBG_ERR(682, "inputId%u DRV_VIF_InputCfg failed!\n", inputId);
            return E_MI_ERR_FAILED;
        }
        CamOsMemcpy(&pstDrvInputRes->stDrvInputCfg, &stDrvInputCfg, sizeof(VifInputCfg_t));
    }
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_GroupEnable(MI_VIF_GROUP groupId)
{
    MI_S32                   s32Ret      = MI_SUCCESS;
    MI_VIF_IMPL_GroupRes_t  *pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];
    MI_VIF_IMPL_InputNode_t *pos         = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstGroupRes->stDrvInputListHead, stInputListNode)
    {
        MI_VIF_IMPL_DrvInputRes_t *pstDrvInputRes = pos->stDrvInputRes;
        MI_U32                     inputId        = pstDrvInputRes->u32InputId;

        if (DRV_VIF_VirtEnableInput(inputId))
        {
            DBG_ERR(706, "inputId%u DRV_VIF_EnableInput failed!\n", inputId);
            return E_MI_ERR_FAILED;
        }
        pstDrvInputRes->eStatus = E_VIF_INPUT_STATUS_WORKING;
        DBG_KMSG(711, "groupId%u inputId%u, DRV_VIF_EnableInput Success\n", groupId, inputId);
    }
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_GroupDisable(MI_VIF_GROUP groupId)
{
    MI_S32                   s32Ret      = MI_SUCCESS;
    MI_VIF_IMPL_GroupRes_t  *pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];
    MI_VIF_IMPL_InputNode_t *pos         = NULL;

    if (pstGroupRes->bEnable == TRUE)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstGroupRes->stDrvInputListHead, stInputListNode)
        {
            MI_VIF_IMPL_DrvInputRes_t *pstDrvInputRes = pos->stDrvInputRes;
            MI_U32                     inputId        = pstDrvInputRes->u32InputId;

            DBG_KMSG(730, "groupId%d inputId%d, DRV_VIF_DisableInput \n", groupId, inputId);
            if (DRV_VIF_VirtDisableInput(inputId))
            {
                DBG_ERR(733, "inputId%u DRV_VIF_DisableInput failed!\n", inputId);
                return E_MI_ERR_FAILED;
            }
            pstDrvInputRes->eStatus = E_VIF_INPUT_STATUS_READY;
        }
    }
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_DevSetConfig(MI_VIF_DEV devId, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_S32                  s32Ret      = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t   *pstDevRes   = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(devId)];
    MI_SYS_DataPrecision_e  eMIDataPrec = E_MI_SYS_DATA_PRECISION_MAX;
    MI_SYS_BayerId_e        eMIBayerId  = E_MI_SYS_PIXEL_BAYERID_MAX;
    MI_VIF_IMPL_ChnNode_t  *stChnNode   = NULL;

    if (MI_VIF_TRANS_PixelFormatToDataPrec(pstDevAttr->eInputPixel, &eMIBayerId, &eMIDataPrec))
    {
        DBG_ERR(755, "pixel %d convert to mhal pixel failed!! not support\n", pstDevAttr->eInputPixel);
        return MI_ERR_VIF_INVALID_PARA;
    }
    pstDevAttr->eDataPrecision = eMIDataPrec;
    if (CAM_OS_LIST_EMPTY(&pstDevRes->stDrvChnListHead))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(stChnNode, &pstDevRes->stDrvChnListHead, stChnListNode)
    {
        VifChnCfg_t              stDrvChnCfg;
        MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes = stChnNode->stDrvChnRes;
        MI_U32                   chnId        = pstDrvChnRes->u32ChnId;
        MI_U32                   u32Status    = 0;
        MI_BOOL                  bChangeClk   = FALSE;
        MI_U32                   groupId      = MI_VIF_GROUP_OF(chnId);
        VifInputCfg_t            intputCfg    = {0};

        CamOsMemset(&stDrvChnCfg, 0, sizeof(stDrvChnCfg));
        stDrvChnCfg.win_info.in_pix_format      = pstDevAttr->eInputPixel;
        stDrvChnCfg.win_info.out_pix_format     = pstDevAttr->eInputPixel;
        stDrvChnCfg.fps                         = MI_VIF_DEFAULT_FPS;
        stDrvChnCfg.win_info.pixel_width        = pstDevAttr->eDataPrecision;
        stDrvChnCfg.win_info.out_rect.u16X      = pstDevAttr->stInputRect.u16X;
        stDrvChnCfg.win_info.out_rect.u16Y      = pstDevAttr->stInputRect.u16Y;
        stDrvChnCfg.win_info.out_rect.u16Width  = pstDevAttr->stInputRect.u16Width;
        stDrvChnCfg.win_info.out_rect.u16Height = pstDevAttr->eField == E_MI_SYS_FIELDTYPE_BOTH ? pstDevAttr->stInputRect.u16Height / 2
                                                                                                : pstDevAttr->stInputRect.u16Height;
        if (pstDevAttr->eField == E_MI_SYS_FIELDTYPE_TOP || pstDevAttr->eField == E_MI_SYS_FIELDTYPE_BOTTOM)
        {
            stDrvChnCfg.frame_rate = E_DRV_VIF_FRAMERATE_HALF;
        }
        else
        {
            stDrvChnCfg.frame_rate = E_DRV_VIF_FRAMERATE_FULL;
        }
        MI_SYS_PROC_Print(1, 0, "\001" "7", "\x1b[0;37m",
                          "DRV_VIF_ChnCfg Dev%u, Chn%u cap(%d,%d,%d,%d), Pixel %d, dataprec %d,framerate %d fps%d\n", IS_PRINT_MATCH_vif, "", "", "",
                          devId, chnId, stDrvChnCfg.win_info.out_rect.u16X, stDrvChnCfg.win_info.out_rect.u16Y, stDrvChnCfg.win_info.out_rect.u16Width,
                          stDrvChnCfg.win_info.out_rect.u16Height, stDrvChnCfg.win_info.in_pix_format, stDrvChnCfg.win_info.pixel_width,
                          stDrvChnCfg.frame_rate, stDrvChnCfg.fps);
        stDrvChnCfg.pPrivateData = pstDevRes;
        stDrvChnCfg.OnChnEvent   = MI_VIF_IMPL_ChnEventCallback;
        if (pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_VC || pstGroupRes->stGroupAttr.eHDRType == 0x10)
        {
            if (chnId % MI_VIF_DEV_NUM_PER_GROUP == 0)
            {
                stDrvChnCfg.mask_sel = chnId;
            }
            else
            {
                stDrvChnCfg.mask_sel = pstDevRes->u32MainChnId;
            }
        }
        else
        {
            stDrvChnCfg.mask_sel = chnId;
        }
        if (pstGroupRes->stGroupAttr.stMetaDataAttr.u32MetaDataTypeMask)
        {
            stDrvChnCfg.sta_set_flag = TRUE;
        }
        else
        {
            stDrvChnCfg.sta_set_flag = FALSE;
        }

        MI_VIF_DRVCFG_GetSensorStatus(chnId, &u32Status);
        if (u32Status == E_MI_SNR_PM_SUSPEND)
        {
            intputCfg.intf_mode = E_DRV_VIF_MODE_PATGEN;
            DRV_VIF_VirtInputCfg(groupId, intputCfg);
            bChangeClk = TRUE;
        }
        s32Ret = DRV_VIF_VirtChnCfg(chnId, stDrvChnCfg);
        if (bChangeClk)
        {
            intputCfg.intf_mode = (VifIntfMode_e)pstGroupRes->stGroupAttr.eIntfMode;
            DRV_VIF_VirtInputCfg(groupId, intputCfg);
            DBG_INFO(859, "group:%d, dev:%d change back souce:%d\n", groupId, chnId, intputCfg.intf_mode);
        }
        if (s32Ret)
        {
            DBG_ERR(847, "chnId%u DRV_VIF_ChnCfg failed!\n", chnId);
            return MI_ERR_VIF_NOT_SUPPORT;
        }
        CamOsMemcpy(&pstDrvChnRes->stDrvChnCfg, &stDrvChnCfg, sizeof(VifChnCfg_t));
    }
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_DevEnable(MI_VIF_DEV devId)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t        *pstDevRes        = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_ChnNode_t       *pos              = NULL;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;

    if (!pstDevRes->bEnable || pstDevRes->bStrSuspend == TRUE)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstDevRes->stDrvChnListHead, stChnListNode)
        {
            MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes = pos->stDrvChnRes;
            MI_U32                   chnId        = pstDrvChnRes->u32ChnId;

            DBG_KMSG(882, "DRV_VIF_EnableChn Dev%d Chn%d\n", devId, chnId);
            if (DRV_VIF_VirtEnableChn(chnId))
            {
                DBG_ERR(886, "devId%u DRV_VIF_EnableChn dev%d chn%d failed!\n", devId, chnId);
                return E_MI_ERR_FAILED;
            }
        }
    }
    if (pstModuleCtlAttr->bSensorMonitor == TRUE)
    {
        MI_VIF_IMPL_MonitorSensor(devId, TRUE);
    }
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_DevDisable(MI_VIF_DEV devId)
{
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t  *pstDevRes = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_ChnNode_t *pos       = NULL;

    if (gp_stVifModRes->pstModuleCtlAttr->bSensorMonitor == TRUE)
    {
        MI_VIF_IMPL_MonitorSensor(devId, FALSE);
    }

    if (pstDevRes->bEnable == TRUE)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstDevRes->stDrvChnListHead, stChnListNode)
        {
            MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes = pos->stDrvChnRes;
            MI_U32                   chnId        = pstDrvChnRes->u32ChnId;

            DBG_KMSG(914, "DrvVifDisableChn:dev%d chn%d\n", devId, chnId);
            if (DRV_VIF_VirtDisableChn(chnId))
            {
                DBG_ERR(918, "DRV_VIF_DisableChn dev%d chn%d failed!\n", devId, chnId);
                return E_MI_ERR_FAILED;
            }
        }
    }
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_PatGen(MI_U32 u32Group)
{
    MI_S32                      s32Ret             = MI_SUCCESS;
    MI_VIF_IMPL_GroupCtlAttr_t *pstVifGroupCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32Group];

    CamOsPrintf("u32GrouptId %d, pattern wxh(%u %u) fps:%u, fmt:%u, chn:%hhu, fieldmode:%u, hdrmode:%u, F2ColorIndex:%u, bEn %d\n", u32Group,
                pstVifGroupCtlAttr->stVifPatGen.nWidth, pstVifGroupCtlAttr->stVifPatGen.nHeight, pstVifGroupCtlAttr->stVifPatGen.nFps,
                pstVifGroupCtlAttr->stVifPatGen.eInputFmt, pstVifGroupCtlAttr->stVifPatGen.nChn, pstVifGroupCtlAttr->stVifPatGen.nFieldModeEnable,
                pstVifGroupCtlAttr->stVifPatGen.nHdrMode, pstVifGroupCtlAttr->stVifPatGen.nF2ColorIndex, pstVifGroupCtlAttr->stVifPatGen.nEnable);
    s32Ret = DRV_VIF_PatGenConfig(u32Group, &pstVifGroupCtlAttr->stVifPatGen);
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_DataGen(MI_U32 u32InputId, MI_BOOL bEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = DRV_VIF_DataGenEnable(u32InputId, bEnable);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(952, "u32InputId %d, bEn %d fail \n", u32InputId, bEnable);
        return E_MI_ERR_FAILED;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_PreSuspend(MI_VIF_DEV devId)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(devId);

    DBG_KMSG(963, "dev %d, enable %d, suspend: %d\n", devId, pstDevRes->bEnable, pstDevRes->bStrSuspend);
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_ExitPreSuspend(MI_VIF_DEV devId)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_VIF_GROUP          groupId   = MI_VIF_GROUP_OF(devId);
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(devId);

    if (pstDevRes->bEnable)
    {
        DBG_KMSG(984, "dev %d, enable %d, suspend: %d\n", devId, pstDevRes->bEnable, pstDevRes->bStrSuspend);
        s32Ret = MI_VIF_DRVCFG_SensorSTR(E_MI_SNR_PM_RESUME, groupId, devId);
        if (s32Ret != MI_SUCCESS)
        {
            return E_MI_ERR_FAILED;
        }
        pstDevRes->bNeedVifUnmask = TRUE;
        pstDevRes->bStrSuspend    = FALSE;
    }
    return s32Ret;
}

static MI_S32 _MI_VIF_DRVCFG_StopPort(MI_VIF_DEV DevId)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_VIF_GROUP          groupId   = MI_VIF_GROUP_OF(DevId);
    MI_VIF_PORT           portId    = 0;
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(DevId);

    for (portId = 0; portId < MI_VIF_PORT_NUM_MAX; portId++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[portId];

        if (pstPortRes->bEnable)
        {
            s32Ret = MI_VIF_DRVCFG_PortDisable(DevId, portId);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1023, "DevId %d, PortId%u %s failed!\n", DevId, portId, __FUNCTION__);
                return s32Ret;
            }
        }
    }
    s32Ret = MI_VIF_DRVCFG_SensorSTR(E_MI_SNR_PM_SUSPEND, groupId, DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1033, "MI_VIF_DRVCFG_SensorSTR group %d dev %d failed\n", groupId, DevId);
        return s32Ret;
    }
    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_Suspend(MI_VIF_DEV DevId)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_VIF_GROUP          groupId   = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(DevId);

    DBG_KMSG(1048, "dev %d, enable %d, suspend: %d\n", DevId, pstDevRes->bEnable, pstDevRes->bStrSuspend);
    if (pstDevRes->bEnable)
    {
        s32Ret = _MI_VIF_DRVCFG_StopPort(DevId);
        if (s32Ret != MI_SUCCESS)
        {
            return MI_ERR_VIF_BUSY;
        }
        pstDevRes->bSensorSuspend = TRUE;
        s32Ret                    = MI_VIF_DRVCFG_DevDisable(DevId);
        if (s32Ret != MI_SUCCESS)
        {
            return MI_ERR_VIF_BUSY;
        }
        pstDevRes->bStrSuspend = TRUE;
        if (!_MI_VIF_DRVCFG_CheckDevGroupStatus(groupId))
        {
            s32Ret = MI_VIF_DRVCFG_GroupDisable(groupId);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1078, "MI_VIF_DRVCFG_GroupDisable group %d failed\n", groupId);
                return MI_ERR_VIF_BUSY;
            }
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_Resume(MI_VIF_DEV devId)
{
    MI_S32                      s32Ret          = MI_SUCCESS;
    MI_U32                      u32PortIndex    = 0;
    MI_VIF_GROUP                groupId         = MI_VIF_GROUP_OF(devId);
    MI_VIF_IMPL_GroupRes_t     *pstGroupRes     = &gp_stVifModRes->stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t       *pstDevRes       = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_GroupCtlAttr_t *pstGroupCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[groupId];

    if (!pstDevRes->bEnable || !pstDevRes->bStrSuspend)
    {
        return MI_SUCCESS;
    }

    DBG_KMSG(1101, "dev %d\n", devId);
    if (!_MI_VIF_DRVCFG_CheckDevGroupStatus(groupId))
    {
        s32Ret = MI_VIF_DRVCFG_GroupSetConfig(&pstGroupRes->stGroupAttr, groupId);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1107, "devid %d groupid %d setGroupCfg failed!\n", devId, groupId);
            return E_MI_ERR_FAILED;
        }
        s32Ret = MI_VIF_DRVCFG_GroupEnable(groupId);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1114, "devid %d groupid %d enable failed!\n", devId, groupId);
            return E_MI_ERR_FAILED;
        }
    }
    s32Ret = MI_VIF_DRVCFG_DevSetConfig(devId, &pstDevRes->stDevAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1122, "devid %d Resume failed!\n", devId);
        return E_MI_ERR_FAILED;
    }
    s32Ret = MI_VIF_DRVCFG_DevEnable(devId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1129, "devid %d Resume failed!\n", devId);
        return E_MI_ERR_FAILED;
    }
    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        if (!pstDevRes->stPortRes[u32PortIndex].bEnable)
        {
            continue;
        }
        s32Ret = MI_VIF_IMPL_PortCfg(devId, u32PortIndex);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1139, "Dev %d port %d resume config failed!\n", devId, u32PortIndex);
            return E_MI_ERR_FAILED;
        }
        s32Ret = MI_VIF_DRVCFG_PortEnable(devId, u32PortIndex);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1145, "Dev %d port %d resume enable failed!\n", devId, u32PortIndex);
            return E_MI_ERR_FAILED;
        }
    }
    if (pstGroupCtlAttr->stVifPatGen.nEnable == TRUE)
    {
        s32Ret = MI_VIF_DRVCFG_PatGen(groupId);
        if (s32Ret != MI_SUCCESS)
        {
            return E_MI_ERR_FAILED;
        }
    }
    return MI_SUCCESS;
}

int MI_VIF_DRVCFG_GetAiPipeId(DRV_VIF_AiPipeParam_t stPipeParam, DRV_VIF_AiPipeMsg_t *pstPipeMsg)
{
    return DRV_VIF_GetAiPipeMsg(stPipeParam, pstPipeMsg);
}

MI_S32 MI_VIF_DRVCFG_GetMetaDataSize(MI_VIF_DEV u8DevId, MI_U32 *pu32MetaDataSize)
{
    return DRV_VIF_GetMetaDataSize(u8DevId, pu32MetaDataSize);
}

void MI_VIF_DRVCFG_FreePipe(MI_U8 outputId)
{
    DRV_VIF_FreePipe(outputId);
}

void MI_VIF_DRVCFG_BufferFmtCorrect(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_BOOL bWdmaDone)
{
    MI_U32                   u32PortId     = 0;
    MI_VIF_IMPL_PortRes_t   *pstDevPortRes = NULL;
    MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes  = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    MI_VIF_DEV               devId         = pstDevRes->u8DevId;
    MI_U32                   outputId      = pstDrvChnRes->u32OutputId;

    for (u32PortId = 0; u32PortId < MI_VIF_PORT_NUM_MAX; u32PortId++)
    {
        pstDevPortRes = &MI_VIF_DEV_RES(devId)->stPortRes[u32PortId];
        if (pstDevPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE && !bWdmaDone)
        {
            continue;
        }
        if (pstDevPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME && bWdmaDone)
        {
            continue;
        }

        if (pstDevRes->eIspExpectFormat >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE
            && pstDevRes->eIspExpectFormat < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM && pstDevRes->bIspExpectFormatDrity)
        {
            MI_U8 padId, plane;

            g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(MI_VIF_GROUP_OF(devId), devId, &padId, &plane);
            DRV_VIF_CfaTransSet(padId, pstDevPortRes->stOutputPortAttr.ePixFormat != pstDevRes->eIspExpectFormat,
                                (pstDevRes->eIspExpectFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX);
            DRV_VIF_CfaTransSetToReg(outputId);
            pstDevRes->bIspExpectFormatDrity = FALSE;
            DBG_KMSG(1215, "[DONE] %s %d Dev %u Pad %uBuffer bayer format correct success(%u -> %u) pipe:%u \n", __func__, 1215, pstDevRes->u8DevId,
                     padId, pstDevRes->stDevAttr.eInputPixel, pstDevRes->eIspExpectFormat, outputId);
        }
    }
}

MI_S32 MI_VIF_DRVCFG_GetFrameCnt(MI_U8 vifGroupId, MI_U64 *frameStartCnt)
{
    MI_U64 frameEndCnt = 0;

    return DRV_VIF_GetFrameCnt(vifGroupId, frameStartCnt, &frameEndCnt);
}
