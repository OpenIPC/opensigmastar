#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_modparam.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sensor_datatype.h"
#include "mi_sensor_internal.h"
#include "drv_csi.h"
#include "drv_sensor_if.h"
#include "drv_sensor_pwm.h"
#include "mi_sensor_cjsonparser.h"
#include "mi_sensor_impl.h"
#include "mi_sensor_impl_datatype.h"
#include "mi_sensor_debug.h"
#include "mhal_common.h"
#include "drv_gpio.h"
#include "drv_gpio_io.h"
#include "drv_padmux.h"
#include "../padmux/hal/ifliegen/pub/drv_puse.h"
#include "sensor_macros.h"

#define MI_SENSOR_PAD_MAX   3
#define MI_SENSOR_PLANE_MAX 4

#define MI_SENSOR_BACKUP_MAX 4

#define MI_SENSOR_MODPARAM_NAME "E_MI_MODULE_ID_SNR"

#define ExecFunc(line, __func__, __ret)                                                           \
    do                                                                                          \
    {                                                                                           \
        s32Ret = __func__;                                                                        \
        if (s32Ret != (__ret))                                                                  \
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
            DBG_ERR(line, "PadId invaild, range 0~%d !!!\n", MI_SENSOR_PAD_MAX - 1); \
            return MI_ERR_SNR_INVALID_PARA;                                          \
        }                                                                            \
    } while (0)

#define CHECK_PLANEID(line, id)                                                      \
    do                                                                               \
    {                                                                                \
        if ((id) >= MI_SENSOR_PLANE_MAX)                                             \
        {                                                                            \
            DBG_ERR(line, "PlaneID invaild, range 0~%d !!!\n", MI_SENSOR_PLANE_MAX - 1); \
            return MI_ERR_SNR_INVALID_PARA;                                          \
        }                                                                            \
    } while (0)

#define CUST_DATA_MIN_SIZE 64

#define CHECK_NULL(line, ptr)                   \
    do                                          \
    {                                           \
        if ((ptr) == NULL)                      \
        {                                       \
            DBG_ERR(line, "NULL pointer!!!\n"); \
            return MI_ERR_SNR_INVALID_NULL_PTR; \
        }                                       \
    } while (0)

MI_SENSOR_IMPL_ModDbgParams_t *gp_stSensorModDbgParam;

MI_SENSOR_IMPL_ModuleCtlAttr_t g_stModuleCtlAttr;

MI_SENSOR_IMPL_PMBackupParam_t g_atSnrBackupParam[MI_SENSOR_BACKUP_MAX];

static MI_BOOL g_abHdrTypeSet[MI_SENSOR_BACKUP_MAX];

static MI_SENSOR_IMPL_PadInfo_t g_stSnrPadInfo[MI_SENSOR_PAD_MAX];

static MI_U8 g_u8SnrInitCnt;

typedef struct
{
    struct CamOsListHead_t    stList;
    MI_U32                    u32SnrPadId;
    const MI_COMMON_Client_t *pstClient;
} MI_SENSOR_IMPL_User_t;

static CAM_OS_LIST_HEAD(g_stSnrUserList);

static MI_SYS_DRV_HANDLE gp_ghSnrSYShandle;

static MHAL_COMMON_SnrPadId_e _MI_SENSOR_IMPL_TransSnrPadIdToMhal(MI_SNR_PADID eMiSnrPadId)
{
    MHAL_COMMON_SnrPadId_e eMhalSnrPadId = eMiSnrPadId;

    if (eMiSnrPadId >= E_MHAL_SNR_PAD_ID_MAX)
    {
        DBG_ERR(90, "SNR padid %d >= %d, use default set\n", eMiSnrPadId, MI_SENSOR_PAD_MAX);
        eMhalSnrPadId = E_MHAL_SNR_PAD_ID_0;
    }

    return eMhalSnrPadId;
}

static void _MI_SENSOR_IMPL_SetBackupParam(MI_U32 nSNRPadID, MI_SNR_PMBackupType_e eBackupType, MI_U32 param)
{
    DBG_ENTER(101, "PadId %d type %d value:%d\n", nSNRPadID, eBackupType, param);

    if (nSNRPadID >= MI_SENSOR_BACKUP_MAX)
    {
        DBG_EXIT_ERR(104, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return;
    }

    switch (eBackupType)
    {
        case E_MI_SNR_PM_BACKUP_PLANEMODE:
        default:
            g_atSnrBackupParam[nSNRPadID].u32Planemode = param;
            break;
        case E_MI_SNR_PM_BACKUP_RES_ID:
            g_atSnrBackupParam[nSNRPadID].u32ResIdx = param;
            break;
        case E_MI_SNR_PM_BACKUP_STR:
            g_atSnrBackupParam[nSNRPadID].u32PMStatus = param;
            break;
        case E_MI_SNR_PM_BACKUP_FPS:
            g_atSnrBackupParam[nSNRPadID].u32Fps = param;
            break;
        case E_MI_SNR_PM_BACKUP_HDRMODE:
            g_atSnrBackupParam[nSNRPadID].u32HdrMode = param;
            g_abHdrTypeSet[nSNRPadID]                = TRUE;
            break;
    }

    DBG_EXIT_OK(133, "");
}

static MI_S32 _MI_SENSOR_IMPL_GetBackupParam(MI_U32 nSNRPadID, MI_SNR_PMBackupType_e eBackupType, MI_U32 *param)
{
    DBG_ENTER(138, "");

    if (nSNRPadID >= MI_SENSOR_BACKUP_MAX)
    {
        DBG_EXIT_ERR(141, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    switch (eBackupType)
    {
        case E_MI_SNR_PM_BACKUP_PLANEMODE:
        default:
            *param = g_atSnrBackupParam[nSNRPadID].u32Planemode;
            break;
        case E_MI_SNR_PM_BACKUP_RES_ID:
            *param = g_atSnrBackupParam[nSNRPadID].u32ResIdx;
            break;
        case E_MI_SNR_PM_BACKUP_STR:
            *param = g_atSnrBackupParam[nSNRPadID].u32PMStatus;
            break;
        case E_MI_SNR_PM_BACKUP_FPS:
            *param = g_atSnrBackupParam[nSNRPadID].u32Fps;
            break;
        case E_MI_SNR_PM_BACKUP_HDRMODE:
            *param = g_atSnrBackupParam[nSNRPadID].u32HdrMode;
            break;
    }

    DBG_EXIT_OK(167, "PadId %d type %d value %d\n", nSNRPadID, eBackupType, *param);

    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_IMPL_StoreBackupParam(MI_U32 ePADId)
{
    MHAL_COMMON_SnrPadId_e eMhalSnrPadId;
    MI_U32                 u32Fps = 0;

    DBG_ENTER(177, "PadId %d\n", ePADId);
    CHECK_PADID(125, ePADId);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);

    if (DRV_SENSOR_IfGetFPS(ePADId, &u32Fps) != 0)
    {
        DBG_EXIT_ERR(184, "SNR pad %d GetFps fail\n", eMhalSnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    _MI_SENSOR_IMPL_SetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_FPS, u32Fps);
    DBG_EXIT_OK(189, "Pad %d, fps %d\n", ePADId, u32Fps);

    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_IMPL_RestoreHdrType(MI_U32 nSNRPadID)
{
    MI_U32 u32HdrType = 0;

    if (!g_abHdrTypeSet[nSNRPadID])
    {
        return MI_SUCCESS;
    }

    _MI_SENSOR_IMPL_GetBackupParam(nSNRPadID, E_MI_SNR_PM_BACKUP_HDRMODE, &u32HdrType);
    if (DRV_SENSOR_IfSetHdrType(nSNRPadID, u32HdrType) != 0)
    {
        DBG_ERR(228, "SNR pad %d set HDR mode %d failed\n", nSNRPadID, u32HdrType);
        return MI_ERR_SNR_FAIL;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_IMPL_ApplyBackupParam(MI_U32 ePADId)
{
    MHAL_COMMON_SnrPadId_e eMhalSnrPadId;
    MI_U32                 u32Planemode = 0, u32ResIdx = 0, u32Fps = 0;
    MI_U32                 u32Restore = 1;

    DBG_ENTER(216, "PadId %d\n", ePADId);
    CHECK_PADID(162, ePADId);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    _MI_SENSOR_IMPL_GetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_PLANEMODE, &u32Planemode);
    _MI_SENSOR_IMPL_GetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_RES_ID, &u32ResIdx);
    _MI_SENSOR_IMPL_GetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_FPS, &u32Fps);

    if (_MI_SENSOR_IMPL_RestoreHdrType(eMhalSnrPadId) != MI_SUCCESS)
    {
        return MI_ERR_SNR_FAIL;
    }

    if (DRV_SENSOR_IfSetPlaneMode(eMhalSnrPadId, u32Planemode) != 0)
    {
        DBG_EXIT_ERR(229, "SNR pad %d benable %d, setplanemode faile\n", eMhalSnrPadId, u32Planemode);
        return MI_ERR_SNR_FAIL;
    }

    if (DRV_SENSOR_IfSetRes(eMhalSnrPadId, u32ResIdx) != 0)
    {
        DBG_EXIT_ERR(235, "SNR pad %d index %d setRes fail\n", eMhalSnrPadId, u32ResIdx);
        return MI_ERR_SNR_FAIL;
    }

    if (DRV_SENSOR_IfSetFPS(eMhalSnrPadId, u32Fps) != 0)
    {
        DBG_EXIT_ERR(241, "SNR pad %d fps %d setFps fail\n", eMhalSnrPadId, u32Fps);
        return MI_ERR_SNR_FAIL;
    }

    DBG_EXIT_OK(245, "Pad %d, planemode %d, res %d, fps %d, restore %d\n", ePADId, u32Planemode, u32ResIdx, u32Fps, u32Restore);

    return MI_SUCCESS;
}

void MI_SENSOR_IMPL_PMVoteOn(void)
{
    g_miSysInternalApis.mi_sys_PmTryWake(gp_ghSnrSYShandle, 0);
}

void MI_SENSOR_IMPL_PMVoteOff(void)
{
    g_miSysInternalApis.mi_sys_PmTrySleep(gp_ghSnrSYShandle, 0);
}

static MI_SENSOR_IMPL_User_t *_MI_SENSOR_IMPL_FindUser(MI_U32 u32SnrPadId, MI_S32 s32Pid)
{
    MI_SENSOR_IMPL_User_t *pstUser;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstUser, &g_stSnrUserList, stList)
    {
        if (pstUser->u32SnrPadId == u32SnrPadId && (s32Pid < 0 || pstUser->pstClient->pid == s32Pid))
            return pstUser;
    }

    return NULL;
}

static MI_S32 _MI_SENSOR_IMPL_AddUser(MI_U32 u32SnrPadId, const MI_COMMON_Client_t *pstClient)
{
    MI_SENSOR_IMPL_User_t *pstUser;

    if (_MI_SENSOR_IMPL_FindUser(u32SnrPadId, pstClient->pid))
        return MI_SUCCESS;

    pstUser = CamOsMemAlloc(sizeof(*pstUser));
    if (!pstUser)
    {
        DBG_ERR(333, "alloc sensor user fail \n");
        return MI_ERR_SNR_NOMEM;
    }
    pstUser->u32SnrPadId = u32SnrPadId;
    pstUser->pstClient   = pstClient;
    CAM_OS_LIST_ADD_TAIL(&pstUser->stList, &g_stSnrUserList);

    return MI_SUCCESS;
}

static void _MI_SENSOR_IMPL_DelUser(MI_SENSOR_IMPL_User_t *pstUser)
{
    CAM_OS_LIST_DEL(&pstUser->stList);
    CamOsMemRelease(pstUser);
}

static MI_S32 _MI_SENSOR_IMPL_PowerOff(MI_U32 u32SnrPadId)
{
    if (DRV_SENSOR_IfDeInit(u32SnrPadId) != 0)
    {
        DBG_EXIT_ERR(396, "SENSOR pad %d disable fail\n", u32SnrPadId);
        return MI_ERR_SNR_FAIL;
    }
    MI_SENSOR_IMPL_PMVoteOff();
    g_stSnrPadInfo[u32SnrPadId].bEnable = FALSE;

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_Enable(MI_SNR_PADID ePADId, const MI_COMMON_Client_t *pstClient)
{
    MI_S32                          s32Ret;
    MHAL_COMMON_SnrPadId_e          eMhalSnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *      pstSnrPadInfo    = NULL;
    MI_SENSOR_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = &g_stModuleCtlAttr;

    DBG_ENTER(347, "PadId %d\n", ePADId);
    CHECK_PADID(348, ePADId);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    g_miSysInternalApis.mi_sys_RecodeTimeStamp(354, "MI_SENSOR_IMPL_Enable");

    if (pstSnrPadInfo->bEnable == TRUE)
    {
        DBG_ERR(357, "Padid %d, have init\n", eMhalSnrPadId);
        return _MI_SENSOR_IMPL_AddUser(eMhalSnrPadId, pstClient);
    }

    s32Ret = _MI_SENSOR_IMPL_AddUser(eMhalSnrPadId, pstClient);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    MI_SENSOR_IMPL_PMVoteOn();

    if (DRV_CSI_GetClkPreRate(eMhalSnrPadId) == 0 && pstModuleCtlAttr->u32CsiClk[eMhalSnrPadId] != 0)
    {
        DRV_CSI_SetClkPreRate(eMhalSnrPadId, pstModuleCtlAttr->u32CsiClk[eMhalSnrPadId]);
        DRV_CSI_ClkSetRate(eMhalSnrPadId, pstModuleCtlAttr->u32CsiClk[eMhalSnrPadId]);
    }

    if (DRV_SENSOR_IfInit(eMhalSnrPadId) != 0)
    {
        DBG_EXIT_ERR(371, "SENSOR pad %d enable fail\n", ePADId);
        MI_SENSOR_IMPL_PMVoteOff();
        _MI_SENSOR_IMPL_DelUser(_MI_SENSOR_IMPL_FindUser(eMhalSnrPadId, pstClient->pid));
        return MI_ERR_SNR_FAIL;
    }

    _MI_SENSOR_IMPL_SetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_STR, 0);
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(375, "MI_SENSOR_IMPL_Enable end");
    pstSnrPadInfo->bEnable = TRUE;
    DBG_EXIT_OK(377, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_Disable(MI_SNR_PADID ePADId, const MI_COMMON_Client_t *pstClient)
{
    MI_S32                    s32Ret;
    MHAL_COMMON_SnrPadId_e    eMhalSnrPadId;
    MI_SENSOR_IMPL_User_t *   pstUser;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(386, "PadId %d\n", ePADId);
    CHECK_PADID(387, ePADId);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    if (pstSnrPadInfo->bEnable == TRUE)
    {
        pstUser = _MI_SENSOR_IMPL_FindUser(eMhalSnrPadId, pstClient->pid);
        if (pstUser)
            _MI_SENSOR_IMPL_DelUser(pstUser);

        pstUser = _MI_SENSOR_IMPL_FindUser(eMhalSnrPadId, -1);
        if (pstUser)
        {
            DBG_WRN(392, "PadId %d stays on, process %d uses it\n", eMhalSnrPadId, pstUser->pstClient->pid);
            return MI_SUCCESS;
        }

        s32Ret = _MI_SENSOR_IMPL_PowerOff(eMhalSnrPadId);
        if (s32Ret != MI_SUCCESS)
            return s32Ret;
    }
    else
    {
        DBG_EXIT_ERR(404, "PadId %d, not enable\n", eMhalSnrPadId);
    }

    _MI_SENSOR_IMPL_SetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_STR, 1);
    DBG_EXIT_OK(407, "");

    return MI_SUCCESS;
}

void MI_SENSOR_IMPL_ClientExit(const MI_COMMON_Client_t *pstClient)
{
    MI_U32                 u32SnrPadId;
    MI_SENSOR_IMPL_User_t *pstUser;
    MI_SENSOR_IMPL_User_t *pstNext;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstUser, pstNext, &g_stSnrUserList, stList)
    {
        if (pstUser->pstClient != pstClient)
            continue;

        u32SnrPadId = pstUser->u32SnrPadId;
        _MI_SENSOR_IMPL_DelUser(pstUser);
        if (g_u8SnrInitCnt > 1 && g_stSnrPadInfo[u32SnrPadId].bEnable == TRUE && !_MI_SENSOR_IMPL_FindUser(u32SnrPadId, -1))
        {
            DBG_WRN(410, "snr padid %d, last user has gone, disable\n", u32SnrPadId);
            _MI_SENSOR_IMPL_PowerOff(u32SnrPadId);
        }
    }
}

MI_S32 MI_SENSOR_IMPL_GetPadInfo(MI_SNR_PADID ePADId, MI_SNR_PADInfo_t *pstPadInfo)
{
    MHAL_COMMON_SnrPadId_e    eMhalSnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(417, "PadId %d\n", ePADId);
    CHECK_PADID(418, ePADId);
    CHECK_NULL(419, pstPadInfo);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    if (DRV_SENSOR_IfGetInfo(eMhalSnrPadId, pstPadInfo) != 0)
    {
        DBG_EXIT_ERR(441, "SENSOR pad %d GetPadInfo fail\n", eMhalSnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    CamOsMemcpy(&pstSnrPadInfo->stPadInfo, pstPadInfo, sizeof(MI_SNR_PADInfo_t));
    DBG_EXIT_OK(445, "pad %d, hdrmode %d, intfmode %d, planecount %d, bEarlyInit %d\n", eMhalSnrPadId, pstPadInfo->eHDRMode,
                pstPadInfo->eIntfMode, pstPadInfo->u32PlaneCount, pstPadInfo->bEarlyInit);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetPlaneInfo(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_PlaneInfo_t *pstPlaneInfo)
{
    MHAL_COMMON_SnrPadId_e eMhalSnrPadId;

    DBG_ENTER(456, "PadId %d, planeid %d \n", ePADId, u32PlaneID);
    CHECK_PADID(457, ePADId);
    CHECK_PLANEID(458, u32PlaneID);
    CHECK_NULL(459, pstPlaneInfo);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);

    if (DRV_SENSOR_IfGetPlaneInfo(eMhalSnrPadId, u32PlaneID, pstPlaneInfo) != 0)
    {
        DBG_EXIT_ERR(487, "SNR pad %d planeid %d GetPlaneInfo fail\n", eMhalSnrPadId, u32PlaneID);
        return MI_ERR_SNR_FAIL;
    }

    DBG_EXIT_OK(491,
                "pad %d, plane %d, bayerid %d, pixprec %d, sensorname %s, planeid %d,HDRsrc %d, caprect(%d,%d,%d,%d), shutter %d, "
                "Gain %d, CompGain %d\n",
                eMhalSnrPadId, u32PlaneID, pstPlaneInfo->eBayerId, pstPlaneInfo->ePixPrecision, pstPlaneInfo->s8SensorName,
                pstPlaneInfo->u32PlaneID, pstPlaneInfo->eHdrSrc, pstPlaneInfo->stCapRect.u16X, pstPlaneInfo->stCapRect.u16Y,
                pstPlaneInfo->stCapRect.u16Width, pstPlaneInfo->stCapRect.u16Height, pstPlaneInfo->u32ShutterUs,
                pstPlaneInfo->u32SensorGainX1024, pstPlaneInfo->u32CompGain);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetFps(MI_SNR_PADID ePADId, MI_U32 *pFps)
{
    MHAL_COMMON_SnrPadId_e    eMhalSnrPadId;
    MI_U32                    u32Fps        = 0;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(508, "PadId %d\n", ePADId);
    CHECK_PADID(509, ePADId);
    CHECK_NULL(510, pFps);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    if (DRV_SENSOR_IfGetFPS(ePADId, &u32Fps) != 0)
    {
        DBG_EXIT_ERR(524, "SNR pad %d GetFps fail\n", eMhalSnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pFps                 = u32Fps;
    pstSnrPadInfo->u32Fps = u32Fps;
    DBG_EXIT_OK(531, "Pad %d, getfps %d\n", ePADId, u32Fps);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetFps(MI_SNR_PADID ePADId, MI_U32 u32Fps)
{
    MHAL_COMMON_SnrPadId_e          eMhalSnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *      pstSnrPadInfo    = NULL;
    MI_SENSOR_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = &g_stModuleCtlAttr;

    DBG_ENTER(542, "PadId %d, fps %d\n", ePADId, u32Fps);
    CHECK_PADID(543, ePADId);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    if (DRV_SENSOR_IfUpdateAiBnrLimitFPS(ePADId, pstModuleCtlAttr->u32AiFpsLimit[ePADId]) != 0)
    {
        DBG_EXIT_ERR(557, "SNR pad %d UpdateAiBnrLimitFPS fail\n", eMhalSnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    if (DRV_SENSOR_IfSetFPS(ePADId, u32Fps) != 0)
    {
        DBG_EXIT_ERR(563, "SNR pad %d SetFps fail\n", eMhalSnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    pstSnrPadInfo->u32Fps = u32Fps;
    DBG_EXIT_OK(568, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetAnadecSrcType(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcAttr_t *pstSrcAttr)
{
    MHAL_COMMON_SnrPadId_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);

    DBG_ENTER(578, "PadId %d,PlaneId %d\n", ePADId, u32PlaneID);
    CHECK_NULL(580, pstSrcAttr);

    if (u32PlaneID >= MI_SENSOR_PLANE_MAX || ePADId >= MI_SENSOR_PAD_MAX)
    {
        DBG_ERR(584, "Parameters of the cross,Planeid:PlaneidMax (%d:%d),PadId:PadIdMax(%d:%d)\n", u32PlaneID, MI_SENSOR_PLANE_MAX,
                ePADId, MI_SENSOR_PAD_MAX);
        return MI_ERR_SNR_FAIL;
    }

    if (DRV_SENSOR_IfGetAnadecSrcAttr(eMhalSnrPadId, u32PlaneID, pstSrcAttr) != 0)
    {
        DBG_EXIT_ERR(608, "SNR pad %d plane %d GetBt656SrcType fail\n", eMhalSnrPadId, u32PlaneID);
        return MI_ERR_SNR_FAIL;
    }

    CamOsMemcpy(&g_stSnrPadInfo[eMhalSnrPadId].stPlane[u32PlaneID].stBT656SrcAttr, pstSrcAttr, sizeof(MI_SNR_Anadec_SrcAttr_t));
    DBG_EXIT_OK(614, "Pad %d, Plane %d, status %d Transformat %d, format %d, res(%dx%d), fps %d\n", ePADId, u32PlaneID,
                pstSrcAttr->eStatus, pstSrcAttr->eTransferMode, pstSrcAttr->eFormat, pstSrcAttr->stRes.u16Width,
                pstSrcAttr->stRes.u16Height, pstSrcAttr->u32Fps);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetAnadecSrcType(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcAttr_t *pstSrcAttr)
{
    MHAL_COMMON_SnrPadId_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);

    CHECK_NULL(627, pstSrcAttr);
    DBG_ENTER(629, "Pad %d, Plane %d, status %d Transformat %d, format %d, res(%dx%d), fps %d\n", ePADId, u32PlaneID,
              pstSrcAttr->eStatus, pstSrcAttr->eTransferMode, pstSrcAttr->eFormat, pstSrcAttr->stRes.u16Width,
              pstSrcAttr->stRes.u16Height, pstSrcAttr->u32Fps);

    if (u32PlaneID >= MI_SENSOR_PLANE_MAX || ePADId >= MI_SENSOR_PAD_MAX)
    {
        DBG_ERR(635, "Parameters of the cross,Planeid:PlaneidMax (%d:%d),PadId:PadIdMax(%d:%d)\n", u32PlaneID, MI_SENSOR_PLANE_MAX,
                ePADId, MI_SENSOR_PAD_MAX);
        return MI_ERR_SNR_FAIL;
    }

    if (DRV_SENSOR_IfSetAnadecSrcAttr(eMhalSnrPadId, u32PlaneID, pstSrcAttr) != 0)
    {
        DBG_EXIT_ERR(657, "SNR pad %d plane %d GetBt656SrcType fail\n", eMhalSnrPadId, u32PlaneID);
        return MI_ERR_SNR_FAIL;
    }

    CamOsMemcpy(&g_stSnrPadInfo[eMhalSnrPadId].stPlane[u32PlaneID].stBT656SrcAttr, pstSrcAttr, sizeof(MI_SNR_Anadec_SrcAttr_t));

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_QueryResCount(MI_SNR_PADID ePADId, MI_U32 *pResCount)
{
    MHAL_COMMON_SnrPadId_e    eMhalSnrPadId;
    MI_U32                    u32ResCount   = 0;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(672, "PadId %d\n", ePADId);
    CHECK_PADID(673, ePADId);
    CHECK_NULL(674, pResCount);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    if (DRV_SENSOR_IfQueryResCount(eMhalSnrPadId, &u32ResCount) != 0)
    {
        DBG_EXIT_ERR(688, "SNR pad %d query res count fail\n", eMhalSnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pResCount                 = u32ResCount;
    pstSnrPadInfo->u32ResCount = u32ResCount;
    DBG_EXIT_OK(695, "Pad %d, ResCount %d\n", ePADId, u32ResCount);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetRes(MI_SNR_PADID ePADId, MI_U8 u8ResIdx, MI_SNR_Res_t *pstRes)
{
    MHAL_COMMON_SnrPadId_e eMhalSnrPadId;

    DBG_ENTER(706, "PadId %d, ResIndex %d\n", ePADId, u8ResIdx);
    CHECK_PADID(707, ePADId);
    CHECK_NULL(708, pstRes);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);

    if (DRV_SENSOR_IfGetRes(eMhalSnrPadId, u8ResIdx, pstRes) != 0)
    {
        DBG_EXIT_ERR(730, "SNR pad %d residx %d, getRes fail\n", eMhalSnrPadId, u8ResIdx);
        return MI_ERR_SNR_FAIL;
    }

    DBG_EXIT_OK(734, "Pad %d, ResIndex %d, ResCrop(%d,%d,%d,%d), ResOutputsize(%d,%d), maxfps %d, minfps %d, ResDec %s\n", ePADId,
                u8ResIdx, pstRes->stCropRect.u16X, pstRes->stCropRect.u16Y, pstRes->stCropRect.u16Width, pstRes->stCropRect.u16Height,
                pstRes->stOutputSize.u16Width, pstRes->stOutputSize.u16Height, pstRes->u32MaxFps, pstRes->u32MinFps, pstRes->strResDesc);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetCurRes(MI_SNR_PADID ePADId, MI_U8 *pu8CurResIdx, MI_SNR_Res_t *pstCurRes)
{
    MHAL_COMMON_SnrPadId_e    eMhalSnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;
    MI_U8                     u8CurResIndx  = 0;

    DBG_ENTER(749, "PadId %d\n", ePADId);
    CHECK_PADID(750, ePADId);
    CHECK_NULL(751, pstCurRes);
    CHECK_NULL(752, pu8CurResIdx);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    if (DRV_SENSOR_IfGetCurRes(eMhalSnrPadId, &u8CurResIndx, pstCurRes) != 0)
    {
        DBG_EXIT_ERR(780, "SNR pad %d GetCurRes fail\n", eMhalSnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pu8CurResIdx                = u8CurResIndx;
    pstSnrPadInfo->u8CurResIndex = u8CurResIndx;
    DBG_EXIT_OK(786,
                "Pad %d, CurResIndex %d, CurResCrop(%d,%d,%d,%d), CurResOutputsize(%d,%d), maxfps %d, minfps %d, ResDec %s\n",
                ePADId, u8CurResIndx, pstCurRes->stCropRect.u16X, pstCurRes->stCropRect.u16Y, pstCurRes->stCropRect.u16Width,
                pstCurRes->stCropRect.u16Height, pstCurRes->stOutputSize.u16Width, pstCurRes->stOutputSize.u16Height,
                pstCurRes->u32MaxFps, pstCurRes->u32MinFps, pstCurRes->strResDesc);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetRes(MI_SNR_PADID ePADId, MI_U8 u8ResIdx)
{
    MHAL_COMMON_SnrPadId_e    eMhalSnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(800, "PadId %d, ResIndex %d\n", ePADId, u8ResIdx);
    CHECK_PADID(801, ePADId);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    if (DRV_SENSOR_IfSetRes(eMhalSnrPadId, u8ResIdx) != 0)
    {
        DBG_EXIT_ERR(808, "SNR pad %d index %d setRes fail\n", eMhalSnrPadId, u8ResIdx);
        return MI_ERR_SNR_FAIL;
    }

    _MI_SENSOR_IMPL_SetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_RES_ID, u8ResIdx);
    pstSnrPadInfo->u8SetResIndex = u8ResIdx;
    DBG_EXIT_OK(814, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetOrien(MI_SNR_PADID ePADId, MI_BOOL bMirror, MI_BOOL bFlip)
{
    MHAL_COMMON_SnrPadId_e    eMhalSnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(823, "PadId %d, bMirror %d, bFlip %d\n", ePADId, bMirror, bFlip);
    CHECK_PADID(824, ePADId);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    if (DRV_SENSOR_IfSetOrien(eMhalSnrPadId, bMirror, bFlip) != 0)
    {
        DBG_EXIT_ERR(839, "SNR pad %d mirror %d, flip %d, setorien fail\n", eMhalSnrPadId, bMirror, bFlip);
        return MI_ERR_SNR_FAIL;
    }

    pstSnrPadInfo->bMirror = bMirror;
    pstSnrPadInfo->bFlip   = bFlip;
    DBG_EXIT_OK(846, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetOrien(MI_SNR_PADID ePADId, MI_BOOL *pbMirror, MI_BOOL *pbFlip)
{
    MHAL_COMMON_SnrPadId_e    eMhalSnrPadId;
    MI_BOOL                   bMirror       = FALSE;
    MI_BOOL                   bFlip         = FALSE;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(858, "PadId %d\n", ePADId);
    CHECK_PADID(859, ePADId);
    CHECK_NULL(860, pbMirror);
    CHECK_NULL(861, pbFlip);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    if (DRV_SENSOR_IfGetOrien(eMhalSnrPadId, &bMirror, &bFlip) != 0)
    {
        DBG_EXIT_ERR(876, "SNR pad %d getorien fail\n", eMhalSnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pbMirror              = bMirror;
    *pbFlip                = bFlip;
    pstSnrPadInfo->bMirror = bMirror;
    pstSnrPadInfo->bFlip   = bFlip;
    DBG_EXIT_OK(885, "pad %d, bmirror %d, bFlip %d\n", eMhalSnrPadId, bMirror, bFlip);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetPlaneMode(MI_SNR_PADID ePADId, MI_BOOL bEnable)
{
    MHAL_COMMON_SnrPadId_e    eMhalSnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(895, "PadId %d, enable %d\n", ePADId, bEnable);
    CHECK_PADID(896, ePADId);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    if (DRV_SENSOR_IfSetPlaneMode(eMhalSnrPadId, bEnable) != 0)
    {
        DBG_EXIT_ERR(903, "SNR pad %d benable %d, setplanemode faile\n", eMhalSnrPadId, bEnable);
        return MI_ERR_SNR_FAIL;
    }

    _MI_SENSOR_IMPL_SetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_PLANEMODE, bEnable);
    pstSnrPadInfo->bPlaneMode = bEnable;
    DBG_EXIT_OK(909, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetPlaneMode(MI_SNR_PADID ePADId, MI_BOOL *pbEnable)
{
    MHAL_COMMON_SnrPadId_e    eMhalSnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(919, "PadId %d\n", ePADId);
    CHECK_PADID(920, ePADId);
    CHECK_NULL(921, pbEnable);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];
    *pbEnable     = pstSnrPadInfo->bPlaneMode;
    DBG_EXIT_OK(927, "padid %d, get planemode %d\n", ePADId, *pbEnable);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetHdrCap(MI_SNR_PADID ePADId, MI_U32 *pu32HdrCap)
{
    MHAL_COMMON_SnrPadId_e eMhalSnrPadId;

    CHECK_PADID(936, ePADId);
    CHECK_NULL(937, pu32HdrCap);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);

    if (DRV_SENSOR_IfGetHdrCap(eMhalSnrPadId, pu32HdrCap) != 0)
    {
        DBG_EXIT_ERR(941, "SNR pad %d get hdr cap fail\n", ePADId);
        return MI_ERR_SNR_FAIL;
    }

    DBG_EXIT_OK(942, "padid %d, get hdr cap 0x%X\n", ePADId, *pu32HdrCap);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetHdrType(MI_SNR_PADID ePADId, MI_SNR_HDRType_e eHdrType)
{
    MHAL_COMMON_SnrPadId_e eMhalSnrPadId;

    DBG_ENTER(952, "PadId %d, HDR mode 0x%X\n", ePADId, eHdrType);
    CHECK_PADID(953, ePADId);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);

    if (DRV_SENSOR_IfSetHdrType(eMhalSnrPadId, eHdrType) != 0)
    {
        DBG_EXIT_ERR(959, "SNR pad %d set HDR mode %d failed\n", eMhalSnrPadId, eHdrType);
        return MI_ERR_SNR_FAIL;
    }

    _MI_SENSOR_IMPL_SetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_HDRMODE, eHdrType);
    DBG_EXIT_OK(964, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_CustFunction(MI_SNR_PADID ePADId, MI_U32 u32CmdId, MI_U32 u32DataSize, void *pCustData, MI_SNR_CUST_DIR_e eDir)
{
    MHAL_COMMON_SnrPadId_e eMhalSnrPadId;
    void * pDriverData = NULL;
    MI_S32 s32Ret      = MI_SUCCESS;

    DBG_ENTER(978, "Padid %d, cmdid %d, paramsize %d, dir %d \n", ePADId, u32CmdId, u32DataSize, eDir);
    CHECK_PADID(979, ePADId);
    CHECK_NULL(980, pCustData);

    if (eDir > E_MI_SNR_CUSTDATA_MAX)
    {
        DBG_ERR(985, "edir %d, parame err > max %d \n", eDir, E_MI_SNR_CUSTDATA_MAX);
        return MI_ERR_SNR_INVALID_PARA;
    }

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);

    pDriverData = CamOsMemAlloc(CAM_OS_MAX(u32DataSize, CUST_DATA_MIN_SIZE));
    if (!pDriverData)
    {
        DBG_ERR(1013, "alloc %d bytes fail \n", u32DataSize);
        return MI_ERR_SNR_NOMEM;
    }
    CamOsMemset(pDriverData, 0, CAM_OS_MAX(u32DataSize, CUST_DATA_MIN_SIZE));

    ExecFunc(1015, CamOsCopyFromUpperLayer(pDriverData, pCustData, u32DataSize), MI_SUCCESS);
    ExecFunc(1017, DRV_SENSOR_IfCustFunction(eMhalSnrPadId, u32CmdId, pDriverData), MI_SUCCESS);

    if (eDir == E_MI_SNR_CUSTDATA_MAX)
        ExecFunc(1021, CamOsCopyToUpperLayer(pCustData, pDriverData, u32DataSize), MI_SUCCESS);

EXIT:
    CamOsMemRelease(pDriverData);
    DBG_EXIT_OK(1033, "PadId %d ret %d\n", ePADId, s32Ret);

    return s32Ret;
}

MI_S32 MI_SENSOR_IMPL_ModParamPrint(void)
{
    MI_SENSOR_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = &g_stModuleCtlAttr;
    MI_SNR_PADID                    eSnrPadId;
    MI_U32                          u32Id;

    DBG_KMSG(1061, "\n\r--------------------- start dump sensor Module Control Attr -----------------------\n");
    DBG_KMSG(1063, "\n\r%9s%11s\n", "SnrPadId", "bEnMonitor");
    for (eSnrPadId = 0; eSnrPadId < MI_SENSOR_PAD_MAX; eSnrPadId++)
    {
        DBG_KMSG(1067, "\n\r%9d%11d\n", eSnrPadId, pstModuleCtlAttr->bEnMonitor[eSnrPadId]);
    }

    DBG_KMSG(1070, "\n\r%9s%11s\n", "SnrPadId", "csi_clk");
    for (u32Id = 0; u32Id < MI_SENSOR_PAD_MAX; u32Id++)
    {
        DBG_KMSG(1074, "\n\r%9d%11d\n", u32Id, pstModuleCtlAttr->u32CsiClk[u32Id]);
    }

    DBG_KMSG(1077, "\n\r%9s%11s\n", "SnrPadId", "u8SnrAiBnrFpsLimit");
    for (u32Id = 0; u32Id < MI_SENSOR_PAD_MAX; u32Id++)
    {
        DBG_KMSG(1081, "\n\r%9d%11d\n", u32Id, pstModuleCtlAttr->u32AiFpsLimit[u32Id]);
    }

    DBG_KMSG(1084, "\n\r--------------------- End dump sensor Module Control Attr -----------------------\n");

    return MI_SUCCESS;
}

void MI_SENSOR_IMPL_MulSnrRtParamInit(void)
{
    MI_U8  u8MulSnrRtPhyPadMap[MI_SENSOR_PAD_MAX]     = {0xff, 0xff, 0xff};
    MI_U8  u8MulSnrRtVifGroupSnrID[MI_SENSOR_PAD_MAX] = {0xff, 0xff, 0xff};
    MI_U32 u32PhyPadMapParamNum                       = 0;
    MI_U32 u32VifGroupSnrIDParamNum                   = 0;
    MI_U32 u32Id;

    MI_COMMON_MODPARAM_GETARRAY(MI_SENSOR_MODPARAM_NAME, "u8MulSnrRtPhyPadMap", E_MI_MODPARAMTYPE_MI_U8, MI_SENSOR_PAD_MAX,
                                u8MulSnrRtPhyPadMap, &u32PhyPadMapParamNum);
    MI_COMMON_MODPARAM_GETARRAY(MI_SENSOR_MODPARAM_NAME, "u8MulSnrRtVifGroupSnrID", E_MI_MODPARAMTYPE_MI_U8, MI_SENSOR_PAD_MAX,
                                u8MulSnrRtVifGroupSnrID, &u32VifGroupSnrIDParamNum);

    if (u32PhyPadMapParamNum && u32VifGroupSnrIDParamNum)
    {
        for (u32Id = 0; u32Id < MI_SENSOR_PAD_MAX; u32Id++)
        {
            DBG_KMSG(1106, "MulSnrMap: snr %d to group %d", u32Id, u8MulSnrRtVifGroupSnrID[u32Id]);
            if (u8MulSnrRtVifGroupSnrID[u32Id] != 0xff)
                DRV_SENSOR_IfSetGroupIdBySnrPadId(u32Id, u8MulSnrRtVifGroupSnrID[u32Id]);
            if (u8MulSnrRtPhyPadMap[u32Id] != 0xff)
                DRV_SENSOR_IfSetPhyPadBySnrId(u32Id, u8MulSnrRtPhyPadMap[u32Id]);
        }
    }
}

static const u64 g_pwmPuseTable[] = {
    MDRV_PUSE_PWM0, MDRV_PUSE_PWM1, MDRV_PUSE_PWM2, MDRV_PUSE_PWM3, MDRV_PUSE_PWM4, MDRV_PUSE_PWM5,
};

typedef void (*SensorPwmFrameStart)(MI_U32 u32SnrPadId, void *data);

static SensorPwmFrameStart gp_pwmisrfp;
static void *              gp_pwmisrData;

MI_S32 MI_SENSOR_IMPL_RegisterSensorFSCb(void *pfPwmFS, void *data)
{
    gp_pwmisrfp   = pfPwmFS;
    gp_pwmisrData = data;

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_UnRegisterSensorFSCb(void)
{
    gp_pwmisrfp   = NULL;
    gp_pwmisrData = NULL;

    return MI_SUCCESS;
}

int MI_SENSOR_IMPL_PwmIsr(int irq, void *priv)
{
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = priv;

    if (pstSnrPadInfo->bEnable)
    {
        if (gp_pwmisrfp)
            gp_pwmisrfp(pstSnrPadInfo->stPwmInfo.u32PadId, gp_pwmisrData);
    }

    return 1;
}

void MI_SENSOR_IMPL_PwmParamInit(void)
{
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo;
    MI_U8                     u8MulSnrRtPwmCnt                              = 0;
    MI_U32                    u32MulSnrRtPwmDefFps                          = 10000;
    MI_U8                     u8MulSnrRtPwmId[MI_SENSOR_PAD_MAX]            = {0xff, 0xff, 0xff};
    MI_U8                     u8MulSnrRtPwmActivePolarity[MI_SENSOR_PAD_MAX] = {0};
    MI_U32                    u32ParamNum                                   = MI_SENSOR_PAD_MAX;
    MI_U32                    uId;

    MI_COMMON_MODPARAM_GETVALUE(MI_SENSOR_MODPARAM_NAME, "u8MulSnrRtPwmCnt", E_MI_MODPARAMTYPE_MI_U8, &u8MulSnrRtPwmCnt);
    MI_COMMON_MODPARAM_GETVALUE(MI_SENSOR_MODPARAM_NAME, "u32MulSnrRtPwmDefFps", E_MI_MODPARAMTYPE_MI_U32, &u32MulSnrRtPwmDefFps);
    MI_COMMON_MODPARAM_GETARRAY(MI_SENSOR_MODPARAM_NAME, "u8MulSnrRtPwmId", E_MI_MODPARAMTYPE_MI_U8, MI_SENSOR_PAD_MAX, u8MulSnrRtPwmId,
                                &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY(MI_SENSOR_MODPARAM_NAME, "u8MulSnrRtPwmActivePolarity", E_MI_MODPARAMTYPE_MI_U8, MI_SENSOR_PAD_MAX,
                                u8MulSnrRtPwmActivePolarity, &u32ParamNum);

    DRV_SENSOR_MulSnrRTSetPwmCount(u8MulSnrRtPwmCnt);
    DBG_KMSG(1177, "sensor pwm cnt:%d", u8MulSnrRtPwmCnt);

    u8MulSnrRtPwmCnt = u8MulSnrRtPwmCnt > MI_SENSOR_PAD_MAX ? MI_SENSOR_PAD_MAX : u8MulSnrRtPwmCnt;

    for (uId = 0; uId < u8MulSnrRtPwmCnt; uId++)
    {
        if (u8MulSnrRtPwmId[uId] != 0xff)
        {
            if ((u8MulSnrRtPwmCnt == MI_SENSOR_PAD_MAX
                 && u8MulSnrRtPwmId[uId] >= sizeof(g_pwmPuseTable) / sizeof(g_pwmPuseTable[0]))
                || DRV_SENSOR_MulSnrRTSetPwmPin(uId, u8MulSnrRtPwmId[uId], u8MulSnrRtPwmActivePolarity[uId]))
            {
                DBG_ERR(1184, "snrid:%d can not use pwm:%u\n", uId, u8MulSnrRtPwmId[uId]);
                continue;
            }
            DRV_SENSOR_MulSnrRTConfigPwm(uId, u32MulSnrRtPwmDefFps);
            DBG_INFO(1187, "snrid:%d pwm:%u pol:%u fps:%u", uId, u8MulSnrRtPwmId[uId], u8MulSnrRtPwmActivePolarity[uId],
                     u32MulSnrRtPwmDefFps);

            if (u8MulSnrRtPwmCnt == MI_SENSOR_PAD_MAX)
            {
                MI_U32 pwmPadmode;

                pstSnrPadInfo                       = &g_stSnrPadInfo[uId];
                pstSnrPadInfo->stPwmInfo.u32PadId   = uId;
                pstSnrPadInfo->stPwmInfo.s32PwmGpio = drv_padmux_getpad(g_pwmPuseTable[u8MulSnrRtPwmId[uId]]);

                drv_gpio_pad_val_get(pstSnrPadInfo->stPwmInfo.s32PwmGpio, &pwmPadmode);
                if (camdriver_gpio_request(NULL, pstSnrPadInfo->stPwmInfo.s32PwmGpio))
                {
                    DBG_ERR(1202, "camdriver_gpio_request %u error!", pstSnrPadInfo->stPwmInfo.s32PwmGpio);
                    continue;
                }

                if (camdriver_gpio_direction_input(NULL, pstSnrPadInfo->stPwmInfo.s32PwmGpio))
                {
                    DBG_ERR(1208, "camdriver_gpio_direction_input %u error!", pstSnrPadInfo->stPwmInfo.s32PwmGpio);
                    camdriver_gpio_free(NULL, pstSnrPadInfo->stPwmInfo.s32PwmGpio);
                    continue;
                }

                pstSnrPadInfo->stPwmInfo.s32GpioIrqNum  = drv_gpio_to_irq(pstSnrPadInfo->stPwmInfo.s32PwmGpio);
                pstSnrPadInfo->stPwmInfo.s32IsrTrigType = 1;
                DBG_INFO(1216, "pwm_gpio:%d pwm_padmode:%u gpio_irq_num:%d", pstSnrPadInfo->stPwmInfo.s32PwmGpio, pwmPadmode,
                         pstSnrPadInfo->stPwmInfo.s32GpioIrqNum);

                if (DRV_SENSOR_SensorifRequestIrq(pstSnrPadInfo->stPwmInfo.s32GpioIrqNum, MI_SENSOR_IMPL_PwmIsr,
                                                  pstSnrPadInfo->stPwmInfo.s32IsrTrigType, "SensorPwmISR", pstSnrPadInfo))
                {
                    DBG_ERR(1223, "sensorif_request_irq %u error!", pstSnrPadInfo->stPwmInfo.s32GpioIrqNum);
                    camdriver_gpio_free(NULL, pstSnrPadInfo->stPwmInfo.s32PwmGpio);
                    continue;
                }

                drv_gpio_pad_val_set(pstSnrPadInfo->stPwmInfo.s32PwmGpio, pwmPadmode);
                pstSnrPadInfo->stPwmInfo.bUsed = TRUE;
            }
        }
    }
}

MI_S32 MI_SENSOR_IMPL_ModParamInit(void)
{
    MI_U32                          u32ParamNum                      = MI_SENSOR_PAD_MAX;
    MI_U32                          u32CsiClkNum                     = MI_SENSOR_PAD_MAX;
    MI_U32                          u32AiFpsLimitNum                 = MI_SENSOR_PAD_MAX;
    MI_SENSOR_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr                 = &g_stModuleCtlAttr;
    MI_SNR_PADID                    eSnrPadId;
    MI_BOOL                         bEnMonitor[MI_SENSOR_PAD_MAX]    = {FALSE};
    MI_U32                          u32CsiClk[MI_SENSOR_PAD_MAX]     = {0};
    MI_U32                          u32AiFpsLimit[MI_SENSOR_PAD_MAX] = {0};
    MI_U32                          u32Id;

    MI_COMMON_MODPARAM_GETARRAY(MI_SENSOR_MODPARAM_NAME, "bEnMonitor", E_MI_MODPARAMTYPE_MI_BOOL, MI_SENSOR_PAD_MAX, bEnMonitor,
                                &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY(MI_SENSOR_MODPARAM_NAME, "csi_clk", E_MI_MODPARAMTYPE_MI_U32, MI_SENSOR_PAD_MAX, u32CsiClk, &u32CsiClkNum);
    MI_COMMON_MODPARAM_GETARRAY(MI_SENSOR_MODPARAM_NAME, "u32SnrAiBnrFpsLimit", E_MI_MODPARAMTYPE_MI_U32, MI_SENSOR_PAD_MAX,
                                u32AiFpsLimit, &u32AiFpsLimitNum);

    for (eSnrPadId = 0; eSnrPadId < MI_SENSOR_PAD_MAX; eSnrPadId++)
        pstModuleCtlAttr->bEnMonitor[eSnrPadId] = bEnMonitor[eSnrPadId];

    for (u32Id = 0; u32Id < MI_SENSOR_PAD_MAX; u32Id++)
        pstModuleCtlAttr->u32CsiClk[u32Id] = u32CsiClk[u32Id];

    for (u32Id = 0; u32Id < MI_SENSOR_PAD_MAX; u32Id++)
        pstModuleCtlAttr->u32AiFpsLimit[u32Id] = u32AiFpsLimit[u32Id];

    MI_SENSOR_IMPL_MulSnrRtParamInit();
    MI_SENSOR_IMPL_PwmParamInit();
    MI_SENSOR_IMPL_ModParamPrint();

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_LoadExternalConfig(void)
{
    char sntExternalConfig[128];

    CamOsSprintf(sntExternalConfig, "/config/sensor_v3.json");
    MI_COMMON_MODPARAM_GETSTRING(MI_SENSOR_MODPARAM_NAME, "SnrExternalConfig", sizeof(sntExternalConfig), sntExternalConfig);
    CamOsPrintf("gp_sntExternalConfig: %s \n", sntExternalConfig);
    MI_SENSOR_CJSONPARSER_LoadExtrnalConfig(sntExternalConfig);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetSnrPmStatus(MI_SNR_PADID ePADId, MI_U32 *pValue)
{
    MHAL_COMMON_SnrPadId_e    eMhalSnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    CHECK_PADID(1292, ePADId);

    pstSnrPadInfo = &g_stSnrPadInfo[ePADId];
    if (!pstSnrPadInfo->bEnable)
    {
        *pValue = 1;
        return MI_SUCCESS;
    }

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    if (_MI_SENSOR_IMPL_GetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_STR, pValue) != 0)
    {
        DBG_EXIT_ERR(1305, "SNR pad %d GetBackupParam for STR fail\n", eMhalSnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_InitSensor(MI_U32 nSNRPadID)
{
    CHECK_PADID(1310, nSNRPadID);

    _MI_SENSOR_IMPL_RestoreHdrType(nSNRPadID);

    return DRV_SENSOR_IfInit(nSNRPadID);
}

MI_S32 MI_SENSOR_IMPL_PreSuspend(MI_SNR_PADID ePADId)
{
    MHAL_COMMON_SnrPadId_e    eMhalSnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;
    MI_U32                    u32Status     = 0;

    DBG_ENTER(1318, "PadId %d\n", ePADId);
    CHECK_PADID(1319, ePADId);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];
    _MI_SENSOR_IMPL_GetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_STR, &u32Status);

    if (pstSnrPadInfo->bEnable == TRUE && u32Status == 0)
    {
        _MI_SENSOR_IMPL_StoreBackupParam(ePADId);
        _MI_SENSOR_IMPL_SetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_STR, 1);
        if (DRV_SENSOR_IfSuspend(eMhalSnrPadId) != 0)
        {
            DBG_EXIT_ERR(1332, "SENSOR pad %d suspend fail\n", ePADId);
            return MI_ERR_SNR_FAIL;
        }
        MI_SENSOR_IMPL_PMVoteOff();
    }
    else
    {
        DBG_WRN(1339, "PadId %d, not enable\n", eMhalSnrPadId);
    }

    DBG_EXIT_OK(1341, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_ExitPreSuspend(MI_SNR_PADID ePADId)
{
    MHAL_COMMON_SnrPadId_e    eMhalSnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;
    MI_U32                    u32Status     = 0;
    MI_U32                    u32Dev;

    DBG_ENTER(1351, "PadId %d\n", ePADId);
    CHECK_PADID(1352, ePADId);

    eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];
    u32Dev        = DRV_SENSOR_IfGetDevIdBySnrPadId(eMhalSnrPadId);
    _MI_SENSOR_IMPL_GetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_STR, &u32Status);

    if (pstSnrPadInfo->bEnable != TRUE || u32Status == 0)
    {
        DBG_WRN(1361, "SENSOR pad %d does not need to be resumed\n", ePADId);
        return MI_SUCCESS;
    }

    _MI_SENSOR_IMPL_SetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_STR, 0);
    MI_SENSOR_IMPL_PMVoteOn();
    _MI_SENSOR_IMPL_ApplyBackupParam(ePADId);

    if (DRV_SENSOR_IfResume(eMhalSnrPadId) != 0)
    {
        DBG_EXIT_ERR(1373, "SENSOR pad %d enable fail\n", ePADId);
        return MI_ERR_SNR_FAIL;
    }

    DRV_SENSOR_IfAeNotify(u32Dev, E_SENSOR_FRAME_ACTIVE);
    DBG_EXIT_OK(1379, "");

    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_IMPL_ModDbgParamsInit(void)
{
    if (gp_stSensorModDbgParam)
    {
        DBG_WRN(1387, "MI_SENSOR ModDbgParam already Inited, return ok !\n");
        return MI_SUCCESS;
    }

    gp_stSensorModDbgParam = CamOsMemAlloc(sizeof(MI_SENSOR_IMPL_ModDbgParams_t));
    if (!gp_stSensorModDbgParam)
    {
        DBG_ERR(1394, "alloc fail \n");
        return MI_ERR_SNR_NOT_SUPPORT;
    }
    CamOsMemset(gp_stSensorModDbgParam, 0, sizeof(MI_SENSOR_IMPL_ModDbgParams_t));

    gp_stSensorModDbgParam->pstSensorPadInfo       = &g_stSnrPadInfo;
    gp_stSensorModDbgParam->pstSensorModuleCtlAttr = &g_stModuleCtlAttr;
    gp_stSensorModDbgParam->pstSensorProcfsOps     = CamOsMemAlloc(sizeof(MI_SENSOR_IMPL_ProcfsOps_t));
    if (!gp_stSensorModDbgParam->pstSensorProcfsOps)
    {
        DBG_ERR(1404, "alloc fail \n");
        CamOsMemRelease(gp_stSensorModDbgParam);
        gp_stSensorModDbgParam = NULL;
        return MI_ERR_SNR_NOMEM;
    }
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
    gp_stSensorModDbgParam->pstSensorProcfsOps->OnMHal_SNR_CustFunction            = DRV_SENSOR_IfCustFunction;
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

    g_miSysInternalApis.mi_sys_DebugInitMod(E_MI_MODULE_ID_SNR, gp_stSensorModDbgParam);

    return MI_SUCCESS;
}

void MI_SENSOR_IMPL_InitBackupParam(void)
{
    MHAL_COMMON_SnrPadId_e eMhalSnrPadId;

    for (eMhalSnrPadId = 0; eMhalSnrPadId < MI_SENSOR_BACKUP_MAX; eMhalSnrPadId++)
        _MI_SENSOR_IMPL_SetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_STR, 2);
}

MI_S32 MI_SENSOR_IMPL_Insmod(void)
{
    _MI_SENSOR_IMPL_ModDbgParamsInit();
    MI_SENSOR_IMPL_InitBackupParam();

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_Rmmod(void)
{
    if (gp_stSensorModDbgParam)
    {
        CamOsMemRelease(gp_stSensorModDbgParam->pstSensorProcfsOps);
        gp_stSensorModDbgParam->pstSensorProcfsOps = NULL;
        CamOsMemRelease(gp_stSensorModDbgParam);
        gp_stSensorModDbgParam = NULL;
    }
    CamOsMemset(g_stSnrPadInfo, 0, sizeof(g_stSnrPadInfo));

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_Init(void)
{
    MI_S32                  s32Ret     = MI_SUCCESS;
    mi_sys_ModuleDevInfo_t *pstModInfo = NULL;

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstModInfo)
    {
        DBG_ERR(1475, "alloc sys moduleinfo fail \n");
        return MI_ERR_SNR_NOMEM;
    }
    CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));

    g_miSysInternalApis.mi_sys_RecodeTimeStamp(1481, "MI_SENSOR_IMPL_Init");

    if (g_u8SnrInitCnt++)
    {
        DBG_WRN(1484, "SNR have init \n");
        goto EXIT;
    }

    pstModInfo->eModuleId          = E_MI_MODULE_ID_SNR;
    pstModInfo->u8DevId            = 0;
    pstModInfo->u16DevChnNum       = 1;
    pstModInfo->u8DevInputPortNum  = 0;
    pstModInfo->u8DevOutputPortNum = 1;
    pstModInfo->u8DevPassNum       = 1;

    if (_MI_SENSOR_IMPL_ModDbgParamsInit() != MI_SUCCESS)
    {
        g_u8SnrInitCnt--;
        s32Ret = MI_ERR_SNR_NOT_SUPPORT;
        goto EXIT;
    }

    gp_ghSnrSYShandle =
        g_miSysInternalApis.mi_sys_RegisterDev(pstModInfo, NULL, gp_stSensorModDbgParam, MI_DEVICE_GetSelfDir_sensor());
    if (!gp_ghSnrSYShandle)
    {
        DBG_ERR(1541, "register sensor device fail \n");
        g_u8SnrInitCnt--;
        s32Ret = MI_ERR_SNR_FAIL;
        goto EXIT;
    }

    DRV_SENSOR_MulSnrRTPwmInit();

    if (MI_SENSOR_IMPL_ModParamInit() != MI_SUCCESS)
        DBG_ERR(1548, "SENSOR Module Control Attr init fail \n");

    {
        MI_S32 eMhalSnrPadId;

        for (eMhalSnrPadId = 0; eMhalSnrPadId < MI_SENSOR_BACKUP_MAX; eMhalSnrPadId++)
            _MI_SENSOR_IMPL_SetBackupParam(eMhalSnrPadId, E_MI_SNR_PM_BACKUP_STR, 0);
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
        DBG_ERR(1575, "-------------------MI_SENSOR already DeInit, return ok !-----------------------\n");
        return MI_SUCCESS;
    }

    if (--g_u8SnrInitCnt)
    {
        DBG_WRN(1581, "have another bin connect MI_SENSOR not Deinit\n");
        return MI_SUCCESS;
    }

    for (eSnrPadId = 0; eSnrPadId < MI_SENSOR_PAD_MAX; eSnrPadId++)
    {
        MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = &g_stSnrPadInfo[eSnrPadId];

        if (pstSnrPadInfo->bEnable == TRUE)
        {
            DBG_WRN(1590, "snr padid %d, force disable\n", eSnrPadId);
            _MI_SENSOR_IMPL_PowerOff(eSnrPadId);
            pstSnrPadInfo->bEnable = FALSE;
        }

        if (pstSnrPadInfo->stPwmInfo.bUsed)
        {
            DRV_SENSOR_SensorifFreeIrq(pstSnrPadInfo->stPwmInfo.s32GpioIrqNum, pstSnrPadInfo);
            camdriver_gpio_free(NULL, pstSnrPadInfo->stPwmInfo.s32PwmGpio);
            pstSnrPadInfo->stPwmInfo.bUsed = FALSE;
        }
    }

    DRV_SENSOR_MulSnrRTPwmDeInit();

    g_miSysInternalApis.mi_sys_UnRegisterDev(gp_ghSnrSYShandle);
    gp_ghSnrSYShandle = NULL;

    return MI_SUCCESS;
}
