#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "common/mi_common_modparam.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_sensor_datatype.h"
#include "sensor/mi_sensor_internal.h"
#include "../../drv/inc/csi/drv_csi.h"
#include "../../drv/inc/sensorif/drv_sensor_if.h"
#include "../inc/mi_sensor_cjsonparser.h"
#include "../inc/mi_sensor_debug.h"
#include "../inc/mi_sensor_impl.h"
#include "../inc/mi_sensor_impl_datatype.h"

#define MI_PRINT_MATCH IS_PRINT_MATCH_sensor

#define MI_SENSOR_PAD_MAX   3
#define MI_SENSOR_PLANE_MAX 4

#define MI_SENSOR_MODPARAM_NAME "E_MI_MODULE_ID_SNR"

#define ExecFunc(line, _func_, _ret_)                                                           \
    do                                                                                          \
    {                                                                                           \
        s32Ret = _func_;                                                                        \
        if (s32Ret != (_ret_))                                                                  \
        {                                                                                       \
            DBG_ERR(line, "[%s %d]exec function failed, ret:%d\n", __FUNCTION__, line, s32Ret); \
            goto EXIT;                                                                          \
        }                                                                                       \
        else                                                                                    \
        {                                                                                       \
            DBG_INFO(line, "(%s %d)exec function pass\n", __FUNCTION__, line);                  \
        }                                                                                       \
    } while (0)

#define CHECK_PADID(line, id)                                                        \
    do                                                                               \
    {                                                                                \
        if ((id) >= MI_SENSOR_PAD_MAX)                                               \
        {                                                                            \
            DBG_ERR(line, "PadId invaild, range 0~%d !!!\n", MI_SENSOR_PAD_MAX);     \
            return MI_ERR_SNR_INVALID_PARA;                                          \
        }                                                                            \
    } while (0)

#define CHECK_PLANEID(line, id)                                                      \
    do                                                                               \
    {                                                                                \
        if ((id) >= MI_SENSOR_PLANE_MAX)                                             \
        {                                                                            \
            DBG_ERR(line, "PlaneID invaild, range 0~%d !!!\n", MI_SENSOR_PLANE_MAX); \
            return MI_ERR_SNR_INVALID_PARA;                                          \
        }                                                                            \
    } while (0)

#define CHECK_NULL(line, ptr)                   \
    do                                          \
    {                                           \
        if ((ptr) == NULL)                      \
        {                                       \
            DBG_ERR(line, "NULL pointer!!!\n"); \
            return MI_ERR_SNR_INVALID_NULL_PTR; \
        }                                       \
    } while (0)

MI_BOOL         IS_PRINT_MATCH_sensor(int level, const char *file, const char *func);
CamProcEntry_t *MI_DEVICE_GetSelfDir_sensor(void);

void MI_SENSOR_IMPL_PMVoteOn(void);
void MI_SENSOR_IMPL_PMVoteOff(void);
MI_S32 MI_SENSOR_IMPL_ModParamPrint(void);
MI_S32 MI_SENSOR_IMPL_ModParamInit(void);
MI_S32 MI_SENSOR_IMPL_GetSnrPmStatus(MI_SNR_PADID ePADId, MI_U32 *pValue);
MI_S32 MI_SENSOR_IMPL_PreSuspend(MI_SNR_PADID ePADId);
MI_S32 MI_SENSOR_IMPL_ExitPreSuspend(MI_SNR_PADID ePADId, MI_BOOL bReopen);
MI_S32 _MI_SENSOR_IMPL_ModDbgParams_Init(void);

static char *gp_sntExternalConfig = "/config/sensor_v3.json";

MI_SENSOR_IMPL_ModDbgParams_t *gp_stSensorModDbgParam;

MI_SENSOR_IMPL_ModuleCtlAttr_t g_stModuleCtlAttr;

MI_SENSOR_IMPL_PMBackupParam_t g_atSnrBackupParam[MI_SENSOR_PAD_MAX];

static MI_SENSOR_IMPL_PadInfo_t g_stSnrPadInfo[MI_SENSOR_PAD_MAX];

static MI_U8 g_u8SnrInitCnt;

static MI_SYS_DRV_HANDLE gp_ghSnrSYShandle;

static void _MI_SENSOR_IMPL_SetBackupParam(MI_U32 nSNRPadID, MI_SNR_PMBackupType_e eBackupType, MI_U32 param)
{
    DBG_ENTER(51, "PadId %d type %d value:%d\n", nSNRPadID, eBackupType, param);

    if (nSNRPadID >= MI_SENSOR_PAD_MAX)
    {
        DBG_EXIT_ERR(54, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return;
    }

    switch (eBackupType)
    {
        case E_MI_SNR_PM_BACKUP_RES_ID:
            g_atSnrBackupParam[nSNRPadID].u32ResIdx = param;
            break;
        case E_MI_SNR_PM_BACKUP_STR:
            g_atSnrBackupParam[nSNRPadID].u32PMStatus = param;
            break;
        case E_MI_SNR_PM_BACKUP_FPS:
            g_atSnrBackupParam[nSNRPadID].u32Fps = param;
            break;
        case E_MI_SNR_PM_BACKUP_PLANEMODE:
        default:
            g_atSnrBackupParam[nSNRPadID].u32Planemode = param;
            break;
    }

    DBG_EXIT_OK(80, "");
}

static MI_S32 _MI_SENSOR_IMPL_GetBackupParam(MI_U32 nSNRPadID, MI_SNR_PMBackupType_e eBackupType, MI_U32 *param)
{
    DBG_ENTER(85, "");

    if (nSNRPadID >= MI_SENSOR_PAD_MAX)
    {
        DBG_EXIT_ERR(88, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    switch (eBackupType)
    {
        case E_MI_SNR_PM_BACKUP_RES_ID:
            *param = g_atSnrBackupParam[nSNRPadID].u32ResIdx;
            break;
        case E_MI_SNR_PM_BACKUP_STR:
            *param = g_atSnrBackupParam[nSNRPadID].u32PMStatus;
            break;
        case E_MI_SNR_PM_BACKUP_FPS:
            *param = g_atSnrBackupParam[nSNRPadID].u32Fps;
            break;
        case E_MI_SNR_PM_BACKUP_PLANEMODE:
        default:
            *param = g_atSnrBackupParam[nSNRPadID].u32Planemode;
            break;
    }

    DBG_EXIT_OK(114, "PadId %d type %d value %d\n", nSNRPadID, eBackupType, *param);

    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_IMPL_StoreBackupParam(MI_U32 ePADId)
{
    MI_U32 u32Fps = 0;

    DBG_ENTER(123, "PadId %d\n", ePADId);
    CHECK_PADID(124, ePADId);

    if (DRV_SENSOR_IF_GetFPS(ePADId, &u32Fps) != 0)
    {
        DBG_EXIT_ERR(129, "SNR pad %d GetFps fail\n", ePADId);
        return MI_ERR_SNR_FAIL;
    }

    _MI_SENSOR_IMPL_SetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_FPS, u32Fps);
    DBG_EXIT_OK(134, "Pad %d, fps %d\n", ePADId, u32Fps);

    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_IMPL_ApplyBackupParam(MI_U32 ePADId)
{
    MI_U32 u32Planemode = 0, u32ResIdx = 0, u32Fps = 0;
    MI_U32 u32Restore = 1;

    DBG_ENTER(160, "PadId %d\n", ePADId);
    CHECK_PADID(161, ePADId);

    _MI_SENSOR_IMPL_GetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_PLANEMODE, &u32Planemode);
    _MI_SENSOR_IMPL_GetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_RES_ID, &u32ResIdx);
    _MI_SENSOR_IMPL_GetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_FPS, &u32Fps);

    if (DRV_SENSOR_IF_SetPlaneMode(ePADId, u32Planemode) != 0)
    {
        DBG_EXIT_ERR(172, "SNR pad %d benable %d, setplanemode faile\n", ePADId, u32Planemode);
        return MI_ERR_SNR_FAIL;
    }

    if (DRV_SENSOR_IF_SetRes(ePADId, u32ResIdx) != 0)
    {
        DBG_EXIT_ERR(178, "SNR pad %d index %d setRes fail\n", ePADId, u32ResIdx);
        return MI_ERR_SNR_FAIL;
    }

    if (DRV_SENSOR_IF_SetFPS(ePADId, u32Fps) != 0)
    {
        DBG_EXIT_ERR(184, "SNR pad %d index %d setFps fail\n", ePADId, u32Fps);
        return MI_ERR_SNR_FAIL;
    }

    DBG_EXIT_OK(188, "Pad %d, planemode %d, res %d, fps %d, restore %d\n", ePADId, u32Planemode, u32ResIdx, u32Fps, u32Restore);

    return MI_SUCCESS;
}

void MI_SENSOR_IMPL_PMVoteOn(void)
{
    g_mi_sys_internal_apis.mi_sys_PmTryWake(gp_ghSnrSYShandle, 0);
}

void MI_SENSOR_IMPL_PMVoteOff(void)
{
    g_mi_sys_internal_apis.mi_sys_PmTrySleep(gp_ghSnrSYShandle, 0);
}

MI_S32 MI_SENSOR_IMPL_Enable(MI_SNR_PADID ePADId)
{
    MI_U32                          u32SnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *      pstSnrPadInfo    = NULL;
    MI_SENSOR_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = &g_stModuleCtlAttr;

    DBG_ENTER(289, "PadId %d\n", ePADId);
    CHECK_PADID(290, ePADId);

    u32SnrPadId   = ePADId;
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(295, "MI_SENSOR_IMPL_Enable");

    if (pstSnrPadInfo->bEnable == TRUE)
    {
        DBG_ERR(298, "Padid %d, have init\n", u32SnrPadId);
        return MI_SUCCESS;
    }

    MI_SENSOR_IMPL_PMVoteOn();

    if (DRV_CSI_GetClkPreRate(u32SnrPadId) == 0 && pstModuleCtlAttr->u32CsiClk[u32SnrPadId] != 0)
    {
        DRV_CSI_SetClkPreRate(u32SnrPadId, pstModuleCtlAttr->u32CsiClk[u32SnrPadId]);
        DRV_CSI_ClkSetRate(u32SnrPadId, pstModuleCtlAttr->u32CsiClk[u32SnrPadId]);
    }

    if (DRV_SENSOR_IF_Init(u32SnrPadId) != 0)
    {
        DBG_EXIT_ERR(312, "SENSOR pad %d enable fail\n", ePADId);
        return MI_ERR_SNR_FAIL;
    }

    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(316, "MI_SENSOR_IMPL_Enable end");
    pstSnrPadInfo->bEnable = TRUE;
    DBG_EXIT_OK(318, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_Disable(MI_SNR_PADID ePADId)
{
    MI_U32                    u32SnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(326, "PadId %d\n", ePADId);
    CHECK_PADID(327, ePADId);

    u32SnrPadId   = ePADId;
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (pstSnrPadInfo->bEnable == TRUE)
    {
        if (DRV_SENSOR_IF_DeInit(u32SnrPadId) != 0)
        {
            DBG_EXIT_ERR(335, "SENSOR pad %d disable fail\n", ePADId);
            return MI_ERR_SNR_FAIL;
        }
        MI_SENSOR_IMPL_PMVoteOff();
        pstSnrPadInfo->bEnable = FALSE;
    }
    else
    {
        DBG_EXIT_ERR(343, "PadId %d, not enable\n", u32SnrPadId);
    }

    DBG_EXIT_OK(346, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetPadInfo(MI_SNR_PADID ePADId, MI_SNR_PADInfo_t *pstPadInfo)
{
    MI_U32 u32SnrPadId;

    DBG_ENTER(355, "PadId %d\n", ePADId);
    CHECK_PADID(356, ePADId);
    CHECK_NULL(357, pstPadInfo);

    u32SnrPadId = ePADId;

    if (DRV_SENSOR_IF_GetInfo(u32SnrPadId, pstPadInfo) != 0)
    {
        DBG_EXIT_ERR(363, "SENSOR pad %d GetPadInfo fail\n", u32SnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    DBG_EXIT_OK(367, "pad %d, hdrmode %d, intfmode %d, planecount %d, bEarlyInit %d\n", u32SnrPadId, pstPadInfo->eHDRMode,
                pstPadInfo->eIntfMode, pstPadInfo->u32PlaneCount, pstPadInfo->bEarlyInit);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetPlaneInfo(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_PlaneInfo_t *pstPlaneInfo)
{
    MI_U32 u32SnrPadId;

    DBG_ENTER(377, "PadId %d, planeid %d \n", ePADId, u32PlaneID);
    CHECK_PADID(378, ePADId);
    CHECK_PLANEID(379, u32PlaneID);
    CHECK_NULL(380, pstPlaneInfo);

    u32SnrPadId = ePADId;

    if (DRV_SENSOR_IF_GetPlaneInfo(u32SnrPadId, u32PlaneID, pstPlaneInfo) != 0)
    {
        DBG_EXIT_ERR(386, "SNR pad %d planeid %d GetPlaneInfo fail\n", u32SnrPadId, u32PlaneID);
        return MI_ERR_SNR_FAIL;
    }

    DBG_EXIT_OK(390,
                "pad %d, plane %d, bayerid %d, pixprec %d, sensorname %s, planeid %d,HDRsrc %d, caprect(%d,%d,%d,%d), shutter %d, "
                "Gain %d, CompGain %d\n",
                u32SnrPadId, u32PlaneID, pstPlaneInfo->eBayerId, pstPlaneInfo->ePixPrecision, pstPlaneInfo->s8SensorName,
                pstPlaneInfo->u32PlaneID, pstPlaneInfo->eHdrSrc, pstPlaneInfo->stCapRect.u16X, pstPlaneInfo->stCapRect.u16Y,
                pstPlaneInfo->stCapRect.u16Width, pstPlaneInfo->stCapRect.u16Height, pstPlaneInfo->u32ShutterUs,
                pstPlaneInfo->u32SensorGainX1024, pstPlaneInfo->u32CompGain);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetFps(MI_SNR_PADID ePADId, MI_U32 *pFps)
{
    MI_U32                    u32SnrPadId;
    MI_U32                    u32Fps        = 0;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(406, "PadId %d\n", ePADId);
    CHECK_PADID(407, ePADId);
    CHECK_NULL(408, pFps);

    u32SnrPadId   = ePADId;
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_GetFPS(ePADId, &u32Fps) != 0)
    {
        DBG_EXIT_ERR(414, "SNR pad %d GetFps fail\n", u32SnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pFps                 = u32Fps;
    pstSnrPadInfo->u32Fps = u32Fps;
    DBG_EXIT_OK(421, "Pad %d, getfps %d\n", ePADId, u32Fps);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetFps(MI_SNR_PADID ePADId, MI_U32 u32Fps)
{
    MI_U32                    u32SnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(429, "PadId %d, fps %d\n", ePADId, u32Fps);
    CHECK_PADID(430, ePADId);

    u32SnrPadId   = ePADId;
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_SetFPS(ePADId, u32Fps) != 0)
    {
        DBG_EXIT_ERR(437, "SNR pad %d SetFps fail\n", u32SnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    pstSnrPadInfo->u32Fps = u32Fps;
    DBG_EXIT_OK(442, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetAnadecSrcType(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcAttr_t *pstSrcAttr)
{
    MI_U32 u32SnrPadId = ePADId;

    DBG_ENTER(451, "PadId %d,PlaneId %d\n", ePADId, u32PlaneID);
    CHECK_NULL(453, pstSrcAttr);

    if (u32PlaneID >= MI_SENSOR_PLANE_MAX || u32SnrPadId >= MI_SENSOR_PAD_MAX)
    {
        DBG_ERR(457, "Parameters of the cross,Planeid:PlaneidMax (%d:%d),PadId:PadIdMax(%d:%d)\n", u32PlaneID, MI_SENSOR_PLANE_MAX,
                u32SnrPadId, MI_SENSOR_PAD_MAX);
        return MI_ERR_SNR_FAIL;
    }

    if (DRV_SENSOR_IF_GetAnadecSrcAttr(u32SnrPadId, u32PlaneID, pstSrcAttr) != 0)
    {
        DBG_EXIT_ERR(466, "SNR pad %d plane %d GetBt656SrcType fail\n", u32SnrPadId, u32PlaneID);
        return MI_ERR_SNR_FAIL;
    }

    CamOsMemcpy(&g_stSnrPadInfo[u32SnrPadId].stPlane[u32PlaneID].stBT656SrcAttr, pstSrcAttr, sizeof(MI_SNR_Anadec_SrcAttr_t));
    DBG_EXIT_OK(472, "Pad %d, Plane %d, status %d Transformat %d, format %d, res(%dx%d), fps %d %d\n", ePADId, u32PlaneID,
                pstSrcAttr->eStatus, pstSrcAttr->eTransferMode, pstSrcAttr->eFormat, pstSrcAttr->stRes.u16Width,
                pstSrcAttr->stRes.u16Height, pstSrcAttr->u32Fps);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetAnadecSrcType(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcAttr_t *pstSrcAttr)
{
    MI_U32 u32SnrPadId = ePADId;

    CHECK_NULL(484, pstSrcAttr);
    DBG_ENTER(486, "Pad %d, Plane %d, status %d Transformat %d, format %d, res(%dx%d), fps %d\n", ePADId, u32PlaneID,
              pstSrcAttr->eStatus, pstSrcAttr->eTransferMode, pstSrcAttr->eFormat, pstSrcAttr->stRes.u16Width,
              pstSrcAttr->stRes.u16Height, pstSrcAttr->u32Fps);

    if (u32PlaneID >= MI_SENSOR_PLANE_MAX || u32SnrPadId >= MI_SENSOR_PAD_MAX)
    {
        DBG_ERR(492, "Parameters of the cross,Planeid:PlaneidMax (%d:%d),PadId:PadIdMax(%d:%d)\n", u32PlaneID, MI_SENSOR_PLANE_MAX,
                u32SnrPadId, MI_SENSOR_PAD_MAX);
        return MI_ERR_SNR_FAIL;
    }

    if (DRV_SENSOR_IF_SetAnadecSrcAttr(u32SnrPadId, u32PlaneID, pstSrcAttr) != 0)
    {
        DBG_EXIT_ERR(514, "SNR pad %d plane %d GetBt656SrcType fail\n", u32SnrPadId, u32PlaneID);
        return MI_ERR_SNR_FAIL;
    }

    CamOsMemcpy(&g_stSnrPadInfo[u32SnrPadId].stPlane[u32PlaneID].stBT656SrcAttr, pstSrcAttr, sizeof(MI_SNR_Anadec_SrcAttr_t));

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_QueryResCount(MI_SNR_PADID ePADId, MI_U32 *pResCount)
{
    MI_U32                    u32SnrPadId;
    MI_U32                    u32ResCount   = 0;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(528, "PadId %d\n", ePADId);
    CHECK_PADID(529, ePADId);
    CHECK_NULL(530, pResCount);

    u32SnrPadId   = ePADId;
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_QueryResCount(u32SnrPadId, &u32ResCount) != 0)
    {
        DBG_EXIT_ERR(536, "SNR pad %d query res count fail\n", u32SnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pResCount                 = u32ResCount;
    pstSnrPadInfo->u32ResCount = u32ResCount;
    DBG_EXIT_OK(543, "Pad %d, ResCount %d\n", ePADId, u32ResCount);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetRes(MI_SNR_PADID ePADId, MI_U8 u8ResIdx, MI_SNR_Res_t *pstRes)
{
    MI_U32 u32SnrPadId;

    DBG_ENTER(554, "PadId %d, ResIndex %d\n", ePADId, u8ResIdx);
    CHECK_PADID(555, ePADId);
    CHECK_NULL(556, pstRes);

    u32SnrPadId = ePADId;

    if (DRV_SENSOR_IF_GetRes(u32SnrPadId, u8ResIdx, pstRes) != 0)
    {
        DBG_EXIT_ERR(560, "SNR pad %d residx %d, getRes fail\n", u32SnrPadId, u8ResIdx);
        return MI_ERR_SNR_FAIL;
    }

    DBG_EXIT_OK(564, "Pad %d, ResIndex %d, ResCrop(%d,%d,%d,%d), ResOutputsize(%d,%d), maxfps %d, minfps %d, ResDec %s\n", ePADId,
                u8ResIdx, pstRes->stCropRect.u16X, pstRes->stCropRect.u16Y, pstRes->stCropRect.u16Width, pstRes->stCropRect.u16Height,
                pstRes->stOutputSize.u16Width, pstRes->stOutputSize.u16Height, pstRes->u32MaxFps, pstRes->u32MinFps, pstRes->strResDesc);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetCurRes(MI_SNR_PADID ePADId, MI_U8 *pu8CurResIdx, MI_SNR_Res_t *pstCurRes)
{
    MI_U32                    u32SnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;
    MI_U8                     u8CurResIndx  = 0;

    DBG_ENTER(579, "PadId %d\n", ePADId);
    CHECK_PADID(580, ePADId);
    CHECK_NULL(581, pstCurRes);

    u32SnrPadId   = ePADId;
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_GetCurRes(u32SnrPadId, &u8CurResIndx, pstCurRes) != 0)
    {
        DBG_EXIT_ERR(587, "SNR pad %d GetCurRes fail\n", u32SnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pu8CurResIdx                = u8CurResIndx;
    pstSnrPadInfo->u8CurResIndex = u8CurResIndx;
    DBG_EXIT_OK(593,
                "Pad %d, CurResIndex %d, CurResCrop(%d,%d,%d,%d), CurResOutputsize(%d,%d), maxfps %d, minfps %d, ResDec %s\n",
                ePADId, u8CurResIndx, pstCurRes->stCropRect.u16X, pstCurRes->stCropRect.u16Y, pstCurRes->stCropRect.u16Width,
                pstCurRes->stCropRect.u16Height, pstCurRes->stOutputSize.u16Width, pstCurRes->stOutputSize.u16Height,
                pstCurRes->u32MaxFps, pstCurRes->u32MinFps, pstCurRes->strResDesc);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetRes(MI_SNR_PADID ePADId, MI_U8 u8ResIdx)
{
    MI_U32                    u32SnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(606, "PadId %d, ResIndex %d\n", ePADId, u8ResIdx);
    CHECK_PADID(607, ePADId);

    u32SnrPadId   = ePADId;
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_SetRes(u32SnrPadId, u8ResIdx) != 0)
    {
        DBG_EXIT_ERR(613, "SNR pad %d index %d setRes fail\n", u32SnrPadId, u8ResIdx);
        return MI_ERR_SNR_FAIL;
    }

    _MI_SENSOR_IMPL_SetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_RES_ID, u8ResIdx);
    pstSnrPadInfo->u8SetResIndex = u8ResIdx;
    DBG_EXIT_OK(619, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetOrien(MI_SNR_PADID ePADId, MI_BOOL bMirror, MI_BOOL bFlip)
{
    MI_U32                    u32SnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(627, "PadId %d, bMirror %d, bFlip %d\n", ePADId, bMirror, bFlip);
    CHECK_PADID(628, ePADId);

    u32SnrPadId   = ePADId;
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_SetOrien(u32SnrPadId, bMirror, bFlip) != 0)
    {
        DBG_EXIT_ERR(634, "SNR pad %d mirror %d, flip %d, setorien fail\n", u32SnrPadId, bMirror, bFlip);
        return MI_ERR_SNR_FAIL;
    }

    pstSnrPadInfo->bMirror = bMirror;
    pstSnrPadInfo->bFlip   = bFlip;
    DBG_EXIT_OK(641, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetOrien(MI_SNR_PADID ePADId, MI_BOOL *pbMirror, MI_BOOL *pbFlip)
{
    MI_U32                    u32SnrPadId;
    MI_BOOL                   bMirror       = FALSE;
    MI_BOOL                   bFlip         = FALSE;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(652, "PadId %d\n", ePADId);
    CHECK_PADID(653, ePADId);
    CHECK_NULL(654, pbMirror);
    CHECK_NULL(655, pbFlip);

    u32SnrPadId   = ePADId;
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_GetOrien(u32SnrPadId, &bMirror, &bFlip) != 0)
    {
        DBG_EXIT_ERR(661, "SNR pad %d getorien fail\n", u32SnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pbMirror              = bMirror;
    *pbFlip                = bFlip;
    pstSnrPadInfo->bMirror = bMirror;
    pstSnrPadInfo->bFlip   = bFlip;
    DBG_EXIT_OK(670, "pad %d, bmirror %d, bFlip %d\n", u32SnrPadId, bMirror, bFlip);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetPlaneMode(MI_SNR_PADID ePADId, MI_BOOL bEnable)
{
    MI_U32                    u32SnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(679, "PadId %d, enable %d\n", ePADId, bEnable);
    CHECK_PADID(680, ePADId);

    u32SnrPadId   = ePADId;
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_SetPlaneMode(u32SnrPadId, bEnable) != 0)
    {
        DBG_EXIT_ERR(686, "SNR pad %d benable %d, setplanemode faile\n", u32SnrPadId, bEnable);
        return MI_ERR_SNR_FAIL;
    }

    _MI_SENSOR_IMPL_SetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_PLANEMODE, bEnable);
    pstSnrPadInfo->bPlaneMode = bEnable;
    DBG_EXIT_OK(692, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetPlaneMode(MI_SNR_PADID ePADId, MI_BOOL *pbEnable)
{
    MI_U32                    u32SnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(701, "PadId %d\n", ePADId);
    CHECK_PADID(702, ePADId);
    CHECK_NULL(703, pbEnable);

    u32SnrPadId   = ePADId;
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];
    *pbEnable     = pstSnrPadInfo->bPlaneMode;
    DBG_EXIT_OK(708, "padid %d, get planemode %d\n", ePADId, *pbEnable);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_CustFunction(MI_SNR_PADID ePADId, MI_U32 u32CmdId, MI_U32 u32DataSize, void *pCustData, MI_SNR_CUST_DIR_e eDir)
{
    MI_U32 u32SnrPadId;
    void * pDriverData = NULL;
    MI_S32 s32Ret      = MI_SUCCESS;

    DBG_ENTER(721, "Padid %d, cmdid %d, paramsize %d, dir %d \n", ePADId, u32CmdId, u32DataSize, eDir);
    CHECK_PADID(722, ePADId);
    CHECK_NULL(723, pCustData);

    if (eDir > E_MI_SNR_CUSTDATA_MAX)
    {
        DBG_ERR(728, "edir %d, parame err > max %d \n", eDir, E_MI_SNR_CUSTDATA_MAX);
    }

    u32SnrPadId = ePADId;

    pDriverData = CamOsMemAlloc(u32DataSize);
    MI_BUG_ON(733, !pDriverData);
    CamOsMemset(pDriverData, 0, u32DataSize);

    ExecFunc(735, CamOsCopyFromUpperLayer(pDriverData, pCustData, u32DataSize), MI_SUCCESS);
    ExecFunc(737, DRV_SENSOR_IF_CustFunction(u32SnrPadId, u32CmdId, pDriverData), MI_SUCCESS);

    if (eDir == E_MI_SNR_CUSTDATA_TO_USER)
        ExecFunc(741, CamOsCopyToUpperLayer(pCustData, pDriverData, u32DataSize), MI_SUCCESS);

EXIT:
    CamOsMemRelease(pDriverData);
    DBG_EXIT_OK(753, "PadId %d ret %d\n", ePADId, s32Ret);

    return s32Ret;
}

MI_S32 MI_SENSOR_IMPL_ModParamPrint(void)
{
    MI_SENSOR_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = &g_stModuleCtlAttr;
    MI_SNR_PADID                    eSnrPadId;
    MI_U32                          u32Id;

    DBG_KMSG(765, "\n\r--------------------- start dump sensor Module Control Attr -----------------------\n");
    DBG_KMSG(767, "\n\r%9s%11s\n", "SnrPadId", "bEnMonitor");
    for (eSnrPadId = 0; eSnrPadId < MI_SENSOR_PAD_MAX; eSnrPadId++)
    {
        DBG_KMSG(771, "\n\r%9d%11d\n", eSnrPadId, pstModuleCtlAttr->bEnMonitor[eSnrPadId]);
    }

    for (u32Id = 0; u32Id < MI_SENSOR_PAD_MAX; u32Id++)
    {
        DBG_KMSG(776, "\n\r%9d%11d\n", u32Id, pstModuleCtlAttr->u32CsiClk[u32Id]);
    }

    DBG_KMSG(779, "\n\r--------------------- End dump sensor Module Control Attr -----------------------\n");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_ModParamInit(void)
{
    MI_U32                          u32ParamNum                   = MI_SENSOR_PAD_MAX;
    MI_U32                          u32CsiClkNum                  = MI_SENSOR_PAD_MAX;
    MI_SENSOR_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr              = &g_stModuleCtlAttr;
    MI_SNR_PADID                    eSnrPadId;
    MI_BOOL                         bEnMonitor[MI_SENSOR_PAD_MAX] = {FALSE};
    MI_U32                          u32CsiClk[MI_SENSOR_PAD_MAX]  = {0};
    MI_U32                          u32Id;

    MI_COMMON_MODPARAM_GETARRAY(MI_SENSOR_MODPARAM_NAME, "bEnMonitor", E_MI_MODPARAMTYPE_MI_BOOL, MI_SENSOR_PAD_MAX, bEnMonitor,
                                &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY(MI_SENSOR_MODPARAM_NAME, "csi_clk", E_MI_MODPARAMTYPE_MI_U32, MI_SENSOR_PAD_MAX, u32CsiClk, &u32CsiClkNum);

    for (eSnrPadId = 0; eSnrPadId < MI_SENSOR_PAD_MAX; eSnrPadId++)
        pstModuleCtlAttr->bEnMonitor[eSnrPadId] = bEnMonitor[eSnrPadId];

    for (u32Id = 0; u32Id < MI_SENSOR_PAD_MAX; u32Id++)
        pstModuleCtlAttr->u32CsiClk[u32Id] = u32CsiClk[u32Id];

    MI_SENSOR_IMPL_ModParamPrint();

    return MI_SUCCESS;
}

MI_S32 _MI_SENSOR_IMPL_ModDbgParams_Init(void)
{
    if (gp_stSensorModDbgParam)
    {
        DBG_WRN(907, "MI_SENSOR ModDbgParam already Inited, return ok !\n");
        return MI_SUCCESS;
    }

    gp_stSensorModDbgParam = CamOsMemAlloc(sizeof(MI_SENSOR_IMPL_ModDbgParams_t));
    if (!gp_stSensorModDbgParam)
    {
        DBG_ERR(914, "alloc fail \n");
        return MI_ERR_SNR_NOT_SUPPORT;
    }
    CamOsMemset(gp_stSensorModDbgParam, 0, sizeof(MI_SENSOR_IMPL_ModDbgParams_t));

    gp_stSensorModDbgParam->pstSensorPadInfo       = &g_stSnrPadInfo;
    gp_stSensorModDbgParam->pstSensorModuleCtlAttr = &g_stModuleCtlAttr;
    gp_stSensorModDbgParam->pstSensorProcfsOps     = CamOsMemAlloc(sizeof(MI_SENSOR_IMPL_ProcfsOps_t));
    MI_BUG_ON(924, !gp_stSensorModDbgParam->pstSensorProcfsOps);
    CamOsMemset(gp_stSensorModDbgParam->pstSensorProcfsOps, 0, sizeof(MI_SENSOR_IMPL_ProcfsOps_t));

    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_IMPL_GetRes               = MI_SENSOR_IMPL_GetRes;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_IMPL_GetOrien             = MI_SENSOR_IMPL_GetOrien;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_IMPL_GetPadInfo           = MI_SENSOR_IMPL_GetPadInfo;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_IMPL_QueryResCount        = MI_SENSOR_IMPL_QueryResCount;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_IMPL_SetFps               = MI_SENSOR_IMPL_SetFps;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_IMPL_SetOrien             = MI_SENSOR_IMPL_SetOrien;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_IMPL_GetCurRes            = MI_SENSOR_IMPL_GetCurRes;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_IMPL_GetFps               = MI_SENSOR_IMPL_GetFps;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_IMPL_GetPlaneInfo         = MI_SENSOR_IMPL_GetPlaneInfo;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnMHal_SNR_CustFunction            = DRV_SENSOR_IF_CustFunction;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnMHal_SNR_SensorMonitor           = NULL;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiClk           = MI_SENSOR_DEBUG_GetCsiClk;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiClk           = MI_SENSOR_DEBUG_SetCsiClk;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiClkRateByIdx  = MI_SENSOR_DEBUG_GetCsiClkRateByIdx;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiClkDfs        = MI_SENSOR_DEBUG_GetCsiClkDfs;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiDbgMask       = MI_SENSOR_DEBUG_SetCsiDbgMask;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiDbgMask       = MI_SENSOR_DEBUG_GetCsiDbgMask;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiRptMask       = MI_SENSOR_DEBUG_SetCsiRptMask;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiRptMask       = MI_SENSOR_DEBUG_GetCsiRptMask;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiInts          = MI_SENSOR_DEBUG_SetCsiInts;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiInts          = MI_SENSOR_DEBUG_GetCsiInts;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiInfo          = MI_SENSOR_DEBUG_GetCsiInfo;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiInfo          = MI_SENSOR_DEBUG_SetCsiInfo;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_DEBUG_GetSensorInfo       = MI_SENSOR_DEBUG_GetSensorInfo;
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnSENSOR_DEBUG_IrControl           = MI_SENSOR_DEBUG_IrControl;

    g_mi_sys_internal_apis.mi_sys_Debug_InitMod(E_MI_MODULE_ID_SNR, gp_stSensorModDbgParam);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_LoadExternalConfig(void)
{
    MI_SENSOR_CJSONPARSER_LoadExtrnalConfig(gp_sntExternalConfig);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetSnrPmStatus(MI_SNR_PADID ePADId, MI_U32 *pValue)
{
    CHECK_PADID(821, ePADId);

    if (_MI_SENSOR_IMPL_GetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_STR, pValue) != 0)
    {
        DBG_EXIT_ERR(825, "SNR pad %d GetBackupParam for STR fail\n", ePADId);
        return MI_ERR_SNR_FAIL;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_PreSuspend(MI_SNR_PADID ePADId)
{
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;
    MI_U32                    u32Status     = 0;

    DBG_ENTER(837, "PadId %d\n", ePADId);
    CHECK_PADID(838, ePADId);

    pstSnrPadInfo = &g_stSnrPadInfo[ePADId];
    _MI_SENSOR_IMPL_GetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_STR, &u32Status);

    if (pstSnrPadInfo->bEnable == TRUE && u32Status == 0)
    {
        _MI_SENSOR_IMPL_StoreBackupParam(ePADId);
        _MI_SENSOR_IMPL_SetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_STR, 1);
        if (DRV_SENSOR_IF_Suspend(ePADId) != 0)
        {
            DBG_EXIT_ERR(850, "SENSOR pad %d suspend fail\n", ePADId);
            return MI_ERR_SNR_FAIL;
        }
        MI_SENSOR_IMPL_PMVoteOff();
    }
    else
    {
        DBG_EXIT_ERR(857, "PadId %d, not enable\n", ePADId);
    }

    DBG_EXIT_OK(859, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_ExitPreSuspend(MI_SNR_PADID ePADId, MI_BOOL bReopen)
{
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;
    MI_U32                    u32Status     = 0;

    DBG_ENTER(868, "PadId %d\n", ePADId);
    CHECK_PADID(869, ePADId);

    pstSnrPadInfo = &g_stSnrPadInfo[ePADId];
    _MI_SENSOR_IMPL_GetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_STR, &u32Status);

    if (pstSnrPadInfo->bEnable != TRUE || u32Status == 0)
    {
        DBG_EXIT_ERR(876, "SENSOR pad %d does not need to be resumed\n", ePADId);
        return MI_ERR_SNR_FAIL;
    }

    _MI_SENSOR_IMPL_SetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_STR, 0);
    MI_SENSOR_IMPL_PMVoteOn();
    _MI_SENSOR_IMPL_ApplyBackupParam(ePADId);

    if (DRV_SENSOR_IF_Resume(ePADId, bReopen) != 0)
    {
        DBG_EXIT_ERR(887, "SENSOR pad %d enable fail\n", ePADId);
        return MI_ERR_SNR_FAIL;
    }

    DBG_EXIT_OK(899, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_Insmod(void)
{
    _MI_SENSOR_IMPL_ModDbgParams_Init();

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_Init(void)
{
    MI_S32                  s32Ret     = MI_SUCCESS;
    mi_sys_ModuleDevInfo_t *pstModInfo = NULL;

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstModInfo)
    {
        DBG_ERR(975, "alloc sys moduleinfo fail \n");
        return MI_ERR_SNR_NOMEM;
    }
    CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));

    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(981, "MI_SENSOR_IMPL_Init");

    if (g_u8SnrInitCnt++)
    {
        DBG_WRN(984, "SNR have init \n");
        goto EXIT;
    }

    pstModInfo->eModuleId          = E_MI_MODULE_ID_SNR;
    pstModInfo->u8DevId            = 0;
    pstModInfo->u8DevInputPortNum  = 0;
    pstModInfo->u8DevOutputPortNum = 1;
    pstModInfo->u16DevChnNum       = 1;
    pstModInfo->u8DevPassNum       = 1;

    if (_MI_SENSOR_IMPL_ModDbgParams_Init() != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SNR_NOT_SUPPORT;
        goto EXIT;
    }

    gp_ghSnrSYShandle =
        g_mi_sys_internal_apis.mi_sys_RegisterDev(pstModInfo, NULL, gp_stSensorModDbgParam, MI_DEVICE_GetSelfDir_sensor());

    s32Ret = MI_SENSOR_IMPL_ModParamInit();
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1046, "SENSOR Module Control Attr init fail \n");
        s32Ret = MI_SUCCESS;
    }

EXIT:
    CamOsMemRelease(pstModInfo);

    return s32Ret;
}

MI_S32 MI_SENSOR_IMPL_DeInit(void)
{
    MI_SNR_PADID eSnrPadId;

    if (g_u8SnrInitCnt == 0)
    {
        DBG_ERR(1064, "-------------------MI_SENSOR already DeInit, return ok !-----------------------\n");
        return MI_SUCCESS;
    }

    if (--g_u8SnrInitCnt)
    {
        DBG_WRN(1070, "have another bin connect MI_SENSOR not Deinit\n");
        return MI_SUCCESS;
    }

    for (eSnrPadId = 0; eSnrPadId < MI_SENSOR_PAD_MAX; eSnrPadId++)
    {
        MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = &g_stSnrPadInfo[eSnrPadId];

        if (pstSnrPadInfo->bEnable == TRUE)
        {
            DBG_WRN(1079, "snr padid %d, force disable\n", eSnrPadId);
            MI_SENSOR_IMPL_Disable(eSnrPadId);
            pstSnrPadInfo->bEnable = FALSE;
        }
    }

    g_mi_sys_internal_apis.mi_sys_UnRegisterDev(gp_ghSnrSYShandle);
    gp_ghSnrSYShandle = NULL;

    CamOsMemRelease(gp_stSensorModDbgParam->pstSensorProcfsOps);
    CamOsMemRelease(gp_stSensorModDbgParam);
    gp_stSensorModDbgParam = NULL;

    CamOsMemset(g_stSnrPadInfo, 0, sizeof(g_stSnrPadInfo));

    return MI_SUCCESS;
}
