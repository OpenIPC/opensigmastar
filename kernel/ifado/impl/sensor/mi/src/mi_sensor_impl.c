#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../../../interface/include/common/mi_common_modparam.h"
#include "../../../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../../../interface/include/sys/mi_sys_internal.h"
#include "mi_sensor_datatype.h"
#include "../../../../interface/include/sensor/mi_sensor_internal.h"
#include "../../drv/inc/csi/drv_csi.h"
#include "../../drv/inc/sensorif/drv_sensor_if.h"
#include "../../drv/inc/sensorif/drv_sensor_pwm.h"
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
void MI_SENSOR_IMPL_MulSnrRtParamInit(void);
void MI_SENSOR_IMPL_PwmParamInit(void);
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

static CAM_OS_LIST_HEAD(g_stSnrUserList);

static MI_SYS_DRV_HANDLE gp_ghSnrSYShandle;

static void _MI_SENSOR_IMPL_SetBackupParam(MI_U32 nSNRPadID, MI_SNR_PMBackupType_e eBackupType, MI_U32 param)
{
    DBG_ENTER(52, "PadId %d type %d value:%d\n", nSNRPadID, eBackupType, param);

    if (nSNRPadID >= MI_SENSOR_PAD_MAX)
    {
        DBG_EXIT_ERR(55, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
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

    DBG_EXIT_OK(81, "");
}

static MI_S32 _MI_SENSOR_IMPL_GetBackupParam(MI_U32 nSNRPadID, MI_SNR_PMBackupType_e eBackupType, MI_U32 *param)
{
    DBG_ENTER(86, "");

    if (nSNRPadID >= MI_SENSOR_PAD_MAX)
    {
        DBG_EXIT_ERR(89, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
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

    DBG_EXIT_OK(115, "PadId %d type %d value %d\n", nSNRPadID, eBackupType, *param);

    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_IMPL_StoreBackupParam(MI_U32 ePADId)
{
    MI_U32 u32Fps = 0;

    DBG_ENTER(124, "PadId %d\n", ePADId);
    CHECK_PADID(125, ePADId);

    if (DRV_SENSOR_IF_GetFPS(ePADId, &u32Fps) != 0)
    {
        DBG_EXIT_ERR(130, "SNR pad %d GetFps fail\n", ePADId);
        return MI_ERR_SNR_FAIL;
    }

    _MI_SENSOR_IMPL_SetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_FPS, u32Fps);
    DBG_EXIT_OK(135, "Pad %d, fps %d\n", ePADId, u32Fps);

    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_IMPL_ApplyBackupParam(MI_U32 ePADId)
{
    MI_U32 u32Planemode = 0, u32ResIdx = 0, u32Fps = 0;
    MI_U32 u32Restore = 1;

    DBG_ENTER(161, "PadId %d\n", ePADId);
    CHECK_PADID(162, ePADId);

    _MI_SENSOR_IMPL_GetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_PLANEMODE, &u32Planemode);
    _MI_SENSOR_IMPL_GetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_RES_ID, &u32ResIdx);
    _MI_SENSOR_IMPL_GetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_FPS, &u32Fps);

    if (DRV_SENSOR_IF_SetPlaneMode(ePADId, u32Planemode) != 0)
    {
        DBG_EXIT_ERR(173, "SNR pad %d benable %d, setplanemode faile\n", ePADId, u32Planemode);
        return MI_ERR_SNR_FAIL;
    }

    if (DRV_SENSOR_IF_SetRes(ePADId, u32ResIdx) != 0)
    {
        DBG_EXIT_ERR(179, "SNR pad %d index %d setRes fail\n", ePADId, u32ResIdx);
        return MI_ERR_SNR_FAIL;
    }

    if (DRV_SENSOR_IF_SetFPS(ePADId, u32Fps) != 0)
    {
        DBG_EXIT_ERR(185, "SNR pad %d index %d setFps fail\n", ePADId, u32Fps);
        return MI_ERR_SNR_FAIL;
    }

    DBG_EXIT_OK(189, "Pad %d, planemode %d, res %d, fps %d, restore %d\n", ePADId, u32Planemode, u32ResIdx, u32Fps, u32Restore);

    return MI_SUCCESS;
}

static MI_U32 _MI_SENSOR_IMPL_TransSnrPadId(MI_SNR_PADID eSnrPadId)
{
    if (eSnrPadId > 7)
    {
        DBG_ERR(252, "SNR padid %d >= %d, use default set\n", eSnrPadId, MI_SENSOR_PAD_MAX);
        return 0;
    }

    return eSnrPadId;
}

void MI_SENSOR_IMPL_PMVoteOn(void)
{
    g_mi_sys_internal_apis.mi_sys_PmTryWake(gp_ghSnrSYShandle, 0);
}

void MI_SENSOR_IMPL_PMVoteOff(void)
{
    g_mi_sys_internal_apis.mi_sys_PmTrySleep(gp_ghSnrSYShandle, 0);
}

static MI_SENSOR_IMPL_User_t *_MI_SENSOR_IMPL_FindUser(MI_U32 u32SnrPadId, MI_S32 s32Pid)
{
    MI_SENSOR_IMPL_User_t *pstUser;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstUser, &g_stSnrUserList, stList)
    {
        if (pstUser->u32SnrPadId == u32SnrPadId && (s32Pid < 0 || pstUser->pstClient->pid == s32Pid))
        {
            return pstUser;
        }
    }

    return NULL;
}

static MI_S32 _MI_SENSOR_IMPL_AddUser(MI_U32 u32SnrPadId, const MI_COMMON_Client_t *pstClient)
{
    MI_SENSOR_IMPL_User_t *pstUser;

    if (_MI_SENSOR_IMPL_FindUser(u32SnrPadId, pstClient->pid))
    {
        return MI_SUCCESS;
    }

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
    if (DRV_SENSOR_IF_Disable(u32SnrPadId) != 0)
    {
        DBG_EXIT_ERR(382, "SENSOR pad %d disable fail\n", u32SnrPadId);
        return MI_ERR_SNR_FAIL;
    }
    MI_SENSOR_IMPL_PMVoteOff();
    g_stSnrPadInfo[u32SnrPadId].bEnable = FALSE;

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_Enable(MI_SNR_PADID ePADId, const MI_COMMON_Client_t *pstClient)
{
    MI_S32                          s32Ret;
    MI_U32                          u32SnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *      pstSnrPadInfo    = NULL;
    MI_SENSOR_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = &g_stModuleCtlAttr;

    DBG_ENTER(333, "PadId %d\n", ePADId);
    CHECK_PADID(334, ePADId);

    u32SnrPadId   = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(340, "MI_SENSOR_IMPL_Enable");

    if (pstSnrPadInfo->bEnable == TRUE)
    {
        DBG_ERR(343, "Padid %d, have init\n", u32SnrPadId);
        return _MI_SENSOR_IMPL_AddUser(u32SnrPadId, pstClient);
    }

    s32Ret = _MI_SENSOR_IMPL_AddUser(u32SnrPadId, pstClient);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    MI_SENSOR_IMPL_PMVoteOn();

    if (DRV_CSI_GetClkPreRate(u32SnrPadId) == 0 && pstModuleCtlAttr->u32CsiClk[u32SnrPadId] != 0)
    {
        DRV_CSI_SetClkPreRate(u32SnrPadId, pstModuleCtlAttr->u32CsiClk[u32SnrPadId]);
        DRV_CSI_ClkSetRate(u32SnrPadId, pstModuleCtlAttr->u32CsiClk[u32SnrPadId]);
    }

    if (DRV_SENSOR_IF_Enable(u32SnrPadId) != 0)
    {
        DBG_EXIT_ERR(357, "SENSOR pad %d enable fail\n", ePADId);
        MI_SENSOR_IMPL_PMVoteOff();
        _MI_SENSOR_IMPL_DelUser(_MI_SENSOR_IMPL_FindUser(u32SnrPadId, pstClient->pid));
        return MI_ERR_SNR_FAIL;
    }

    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(361, "MI_SENSOR_IMPL_Enable end");
    pstSnrPadInfo->bEnable = TRUE;
    DBG_EXIT_OK(363, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_Disable(MI_SNR_PADID ePADId, const MI_COMMON_Client_t *pstClient)
{
    MI_S32                    s32Ret;
    MI_U32                    u32SnrPadId;
    MI_SENSOR_IMPL_User_t *   pstUser;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(372, "PadId %d\n", ePADId);
    CHECK_PADID(373, ePADId);

    u32SnrPadId   = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (pstSnrPadInfo->bEnable == TRUE)
    {
        pstUser = _MI_SENSOR_IMPL_FindUser(u32SnrPadId, pstClient->pid);
        if (pstUser)
        {
            _MI_SENSOR_IMPL_DelUser(pstUser);
        }

        pstUser = _MI_SENSOR_IMPL_FindUser(u32SnrPadId, -1);
        if (pstUser)
        {
            DBG_WRN(378, "PadId %d stays on, process %d uses it\n", u32SnrPadId, pstUser->pstClient->pid);
            return MI_SUCCESS;
        }

        s32Ret = _MI_SENSOR_IMPL_PowerOff(u32SnrPadId);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
    }
    else
    {
        DBG_EXIT_ERR(390, "PadId %d, not enable\n", u32SnrPadId);
    }

    DBG_EXIT_OK(393, "");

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
        {
            continue;
        }

        u32SnrPadId = pstUser->u32SnrPadId;
        _MI_SENSOR_IMPL_DelUser(pstUser);
        if (g_u8SnrInitCnt > 1 && g_stSnrPadInfo[u32SnrPadId].bEnable == TRUE && !_MI_SENSOR_IMPL_FindUser(u32SnrPadId, -1))
        {
            DBG_WRN(396, "snr padid %d, last user has gone, disable\n", u32SnrPadId);
            _MI_SENSOR_IMPL_PowerOff(u32SnrPadId);
        }
    }
}

MI_S32 MI_SENSOR_IMPL_GetPadInfo(MI_SNR_PADID ePADId, MI_SNR_PADInfo_t *pstPadInfo)
{
    MI_U32                    u32SnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(403, "PadId %d\n", ePADId);
    CHECK_PADID(404, ePADId);
    CHECK_NULL(405, pstPadInfo);

    u32SnrPadId   = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_GetInfo(u32SnrPadId, pstPadInfo) != 0)
    {
        DBG_EXIT_ERR(427, "SENSOR pad %d GetPadInfo fail\n", u32SnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    CamOsMemcpy(&pstSnrPadInfo->stPadInfo, pstPadInfo, sizeof(MI_SNR_PADInfo_t));
    DBG_EXIT_OK(431, "pad %d, hdrmode %d, intfmode %d, planecount %d, bEarlyInit %d\n", u32SnrPadId, pstPadInfo->eHDRMode,
                pstPadInfo->eIntfMode, pstPadInfo->u32PlaneCount, pstPadInfo->bEarlyInit);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetPlaneInfo(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_PlaneInfo_t *pstPlaneInfo)
{
    MI_U32 u32SnrPadId;

    DBG_ENTER(442, "PadId %d, planeid %d \n", ePADId, u32PlaneID);
    CHECK_PADID(443, ePADId);
    CHECK_PLANEID(444, u32PlaneID);
    CHECK_NULL(445, pstPlaneInfo);

    u32SnrPadId = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);

    if (DRV_SENSOR_IF_GetPlaneInfo(u32SnrPadId, u32PlaneID, pstPlaneInfo) != 0)
    {
        DBG_EXIT_ERR(473, "SNR pad %d planeid %d GetPlaneInfo fail\n", u32SnrPadId, u32PlaneID);
        return MI_ERR_SNR_FAIL;
    }

    DBG_EXIT_OK(477,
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

    DBG_ENTER(494, "PadId %d\n", ePADId);
    CHECK_PADID(495, ePADId);
    CHECK_NULL(496, pFps);

    u32SnrPadId   = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_GetFPS(ePADId, &u32Fps) != 0)
    {
        DBG_EXIT_ERR(510, "SNR pad %d GetFps fail\n", u32SnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pFps                 = u32Fps;
    pstSnrPadInfo->u32Fps = u32Fps;
    DBG_EXIT_OK(517, "Pad %d, getfps %d\n", ePADId, u32Fps);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetFps(MI_SNR_PADID ePADId, MI_U32 u32Fps)
{
    MI_U32                    u32SnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(526, "PadId %d, fps %d\n", ePADId, u32Fps);
    CHECK_PADID(527, ePADId);

    u32SnrPadId   = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_SetFPS(ePADId, u32Fps) != 0)
    {
        DBG_EXIT_ERR(541, "SNR pad %d SetFps fail\n", u32SnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    pstSnrPadInfo->u32Fps = u32Fps;
    DBG_EXIT_OK(546, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetAnadecSrcType(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcAttr_t *pstSrcAttr)
{
    MI_U32 u32SnrPadId = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);

    DBG_ENTER(556, "PadId %d,PlaneId %d\n", ePADId, u32PlaneID);
    CHECK_NULL(558, pstSrcAttr);

    if (u32PlaneID >= MI_SENSOR_PLANE_MAX || u32SnrPadId >= MI_SENSOR_PAD_MAX)
    {
        DBG_ERR(562, "Parameters of the cross,Planeid:PlaneidMax (%d:%d),PadId:PadIdMax(%d:%d)\n", u32PlaneID, MI_SENSOR_PLANE_MAX,
                u32SnrPadId, MI_SENSOR_PAD_MAX);
        return MI_ERR_SNR_FAIL;
    }

    if (DRV_SENSOR_IF_GetAnadecSrcAttr(u32SnrPadId, u32PlaneID, pstSrcAttr) != 0)
    {
        DBG_EXIT_ERR(586, "SNR pad %d plane %d GetBt656SrcType fail\n", u32SnrPadId, u32PlaneID);
        return MI_ERR_SNR_FAIL;
    }

    CamOsMemcpy(&g_stSnrPadInfo[u32SnrPadId].stPlane[u32PlaneID].stBT656SrcAttr, pstSrcAttr, sizeof(MI_SNR_Anadec_SrcAttr_t));
    DBG_EXIT_OK(592, "Pad %d, Plane %d, status %d Transformat %d, format %d, res(%dx%d), fps %d %d\n", ePADId, u32PlaneID,
                pstSrcAttr->eStatus, pstSrcAttr->eTransferMode, pstSrcAttr->eFormat, pstSrcAttr->stRes.u16Width,
                pstSrcAttr->stRes.u16Height, pstSrcAttr->u32Fps);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetAnadecSrcType(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcAttr_t *pstSrcAttr)
{
    MI_U32 u32SnrPadId = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);

    CHECK_NULL(605, pstSrcAttr);
    DBG_ENTER(607, "Pad %d, Plane %d, status %d Transformat %d, format %d, res(%dx%d), fps %d\n", ePADId, u32PlaneID,
              pstSrcAttr->eStatus, pstSrcAttr->eTransferMode, pstSrcAttr->eFormat, pstSrcAttr->stRes.u16Width,
              pstSrcAttr->stRes.u16Height, pstSrcAttr->u32Fps);

    if (u32PlaneID >= MI_SENSOR_PLANE_MAX || u32SnrPadId >= MI_SENSOR_PAD_MAX)
    {
        DBG_ERR(613, "Parameters of the cross,Planeid:PlaneidMax (%d:%d),PadId:PadIdMax(%d:%d)\n", u32PlaneID, MI_SENSOR_PLANE_MAX,
                u32SnrPadId, MI_SENSOR_PAD_MAX);
        return MI_ERR_SNR_FAIL;
    }

    if (DRV_SENSOR_IF_SetAnadecSrcAttr(u32SnrPadId, u32PlaneID, pstSrcAttr) != 0)
    {
        DBG_EXIT_ERR(635, "SNR pad %d plane %d GetBt656SrcType fail\n", u32SnrPadId, u32PlaneID);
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

    DBG_ENTER(650, "PadId %d\n", ePADId);
    CHECK_PADID(651, ePADId);
    CHECK_NULL(652, pResCount);

    u32SnrPadId   = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_QueryResCount(u32SnrPadId, &u32ResCount) != 0)
    {
        DBG_EXIT_ERR(666, "SNR pad %d query res count fail\n", u32SnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pResCount                 = u32ResCount;
    pstSnrPadInfo->u32ResCount = u32ResCount;
    DBG_EXIT_OK(673, "Pad %d, ResCount %d\n", ePADId, u32ResCount);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetRes(MI_SNR_PADID ePADId, MI_U8 u8ResIdx, MI_SNR_Res_t *pstRes)
{
    MI_U32 u32SnrPadId;

    DBG_ENTER(684, "PadId %d, ResIndex %d\n", ePADId, u8ResIdx);
    CHECK_PADID(685, ePADId);
    CHECK_NULL(686, pstRes);

    u32SnrPadId = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);

    if (DRV_SENSOR_IF_GetRes(u32SnrPadId, u8ResIdx, pstRes) != 0)
    {
        DBG_EXIT_ERR(708, "SNR pad %d residx %d, getRes fail\n", u32SnrPadId, u8ResIdx);
        return MI_ERR_SNR_FAIL;
    }

    DBG_EXIT_OK(712, "Pad %d, ResIndex %d, ResCrop(%d,%d,%d,%d), ResOutputsize(%d,%d), maxfps %d, minfps %d, ResDec %s\n", ePADId,
                u8ResIdx, pstRes->stCropRect.u16X, pstRes->stCropRect.u16Y, pstRes->stCropRect.u16Width, pstRes->stCropRect.u16Height,
                pstRes->stOutputSize.u16Width, pstRes->stOutputSize.u16Height, pstRes->u32MaxFps, pstRes->u32MinFps, pstRes->strResDesc);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetCurRes(MI_SNR_PADID ePADId, MI_U8 *pu8CurResIdx, MI_SNR_Res_t *pstCurRes)
{
    MI_U32                    u32SnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;
    MI_U8                     u8CurResIndx  = 0;

    DBG_ENTER(727, "PadId %d\n", ePADId);
    CHECK_PADID(728, ePADId);
    CHECK_NULL(729, pstCurRes);
    CHECK_NULL(729, pu8CurResIdx);

    u32SnrPadId   = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_GetCurRes(u32SnrPadId, &u8CurResIndx, pstCurRes) != 0)
    {
        DBG_EXIT_ERR(758, "SNR pad %d GetCurRes fail\n", u32SnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pu8CurResIdx                = u8CurResIndx;
    pstSnrPadInfo->u8CurResIndex = u8CurResIndx;
    DBG_EXIT_OK(764,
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

    DBG_ENTER(778, "PadId %d, ResIndex %d\n", ePADId, u8ResIdx);
    CHECK_PADID(779, ePADId);

    u32SnrPadId   = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_SetRes(u32SnrPadId, u8ResIdx) != 0)
    {
        DBG_EXIT_ERR(786, "SNR pad %d index %d setRes fail\n", u32SnrPadId, u8ResIdx);
        return MI_ERR_SNR_FAIL;
    }

    _MI_SENSOR_IMPL_SetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_RES_ID, u8ResIdx);
    pstSnrPadInfo->u8SetResIndex = u8ResIdx;
    DBG_EXIT_OK(792, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetOrien(MI_SNR_PADID ePADId, MI_BOOL bMirror, MI_BOOL bFlip)
{
    MI_U32                    u32SnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(801, "PadId %d, bMirror %d, bFlip %d\n", ePADId, bMirror, bFlip);
    CHECK_PADID(802, ePADId);

    u32SnrPadId   = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_SetOrien(u32SnrPadId, bMirror, bFlip) != 0)
    {
        DBG_EXIT_ERR(817, "SNR pad %d mirror %d, flip %d, setorien fail\n", u32SnrPadId, bMirror, bFlip);
        return MI_ERR_SNR_FAIL;
    }

    pstSnrPadInfo->bMirror = bMirror;
    pstSnrPadInfo->bFlip   = bFlip;
    DBG_EXIT_OK(824, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetOrien(MI_SNR_PADID ePADId, MI_BOOL *pbMirror, MI_BOOL *pbFlip)
{
    MI_U32                    u32SnrPadId;
    MI_BOOL                   bMirror       = FALSE;
    MI_BOOL                   bFlip         = FALSE;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(836, "PadId %d\n", ePADId);
    CHECK_PADID(837, ePADId);
    CHECK_NULL(838, pbMirror);
    CHECK_NULL(839, pbFlip);

    u32SnrPadId   = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_GetOrien(u32SnrPadId, &bMirror, &bFlip) != 0)
    {
        DBG_EXIT_ERR(854, "SNR pad %d getorien fail\n", u32SnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pbMirror              = bMirror;
    *pbFlip                = bFlip;
    pstSnrPadInfo->bMirror = bMirror;
    pstSnrPadInfo->bFlip   = bFlip;
    DBG_EXIT_OK(863, "pad %d, bmirror %d, bFlip %d\n", u32SnrPadId, bMirror, bFlip);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetPlaneMode(MI_SNR_PADID ePADId, MI_BOOL bEnable)
{
    MI_U32                    u32SnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(873, "PadId %d, enable %d\n", ePADId, bEnable);
    CHECK_PADID(874, ePADId);

    u32SnrPadId   = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];

    if (DRV_SENSOR_IF_SetPlaneMode(u32SnrPadId, bEnable) != 0)
    {
        DBG_EXIT_ERR(881, "SNR pad %d benable %d, setplanemode faile\n", u32SnrPadId, bEnable);
        return MI_ERR_SNR_FAIL;
    }

    _MI_SENSOR_IMPL_SetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_PLANEMODE, bEnable);
    pstSnrPadInfo->bPlaneMode = bEnable;
    DBG_EXIT_OK(888, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetPlaneMode(MI_SNR_PADID ePADId, MI_BOOL *pbEnable)
{
    MI_U32                    u32SnrPadId;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_ENTER(898, "PadId %d\n", ePADId);
    CHECK_PADID(899, ePADId);
    CHECK_NULL(900, pbEnable);

    u32SnrPadId   = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);
    pstSnrPadInfo = &g_stSnrPadInfo[u32SnrPadId];
    *pbEnable     = pstSnrPadInfo->bPlaneMode;
    DBG_EXIT_OK(906, "padid %d, get planemode %d\n", ePADId, *pbEnable);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_CustFunction(MI_SNR_PADID ePADId, MI_U32 u32CmdId, MI_U32 u32DataSize, void *pCustData, MI_SNR_CUST_DIR_e eDir)
{
    MI_U32 u32SnrPadId;
    void * pDriverData = NULL;
    MI_S32 s32Ret      = MI_SUCCESS;

    DBG_ENTER(920, "Padid %d, cmdid %d, paramsize %d, dir %d \n", ePADId, u32CmdId, u32DataSize, eDir);
    CHECK_PADID(921, ePADId);
    CHECK_NULL(922, pCustData);

    if (eDir > E_MI_SNR_CUSTDATA_MAX)
    {
        DBG_ERR(927, "edir %d, parame err > max %d \n", eDir, E_MI_SNR_CUSTDATA_MAX);
        return MI_ERR_SNR_INVALID_PARA;
    }

    u32SnrPadId = _MI_SENSOR_IMPL_TransSnrPadId(ePADId);

    pDriverData = CamOsMemAlloc(u32DataSize);
    if (!pDriverData)
    {
        DBG_ERR(955, "alloc %d bytes fail \n", u32DataSize);
        return MI_ERR_SNR_NOMEM;
    }
    CamOsMemset(pDriverData, 0, u32DataSize);

    ExecFunc(957, CamOsCopyFromUpperLayer(pDriverData, pCustData, u32DataSize), MI_SUCCESS);
    ExecFunc(959, DRV_SENSOR_IF_CustFunction(u32SnrPadId, u32CmdId, pDriverData), MI_SUCCESS);

    if (eDir == E_MI_SNR_CUSTDATA_TO_USER)
        ExecFunc(963, CamOsCopyToUpperLayer(pCustData, pDriverData, u32DataSize), MI_SUCCESS);

EXIT:
    CamOsMemRelease(pDriverData);
    DBG_EXIT_OK(975, "PadId %d ret %d\n", ePADId, s32Ret);

    return s32Ret;
}

MI_S32 MI_SENSOR_IMPL_ModParamPrint(void)
{
    MI_SENSOR_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = &g_stModuleCtlAttr;
    MI_SNR_PADID                    eSnrPadId;
    MI_U32                          u32Id;

    DBG_KMSG(987, "\n\r--------------------- start dump sensor Module Control Attr -----------------------\n");
    DBG_KMSG(989, "\n\r%9s%11s\n", "SnrPadId", "bEnMonitor");
    for (eSnrPadId = 0; eSnrPadId < MI_SENSOR_PAD_MAX; eSnrPadId++)
    {
        DBG_KMSG(993, "\n\r%9d%11d\n", eSnrPadId, pstModuleCtlAttr->bEnMonitor[eSnrPadId]);
    }

    for (u32Id = 0; u32Id < MI_SENSOR_PAD_MAX; u32Id++)
    {
        DBG_KMSG(998, "\n\r%9d%11d\n", u32Id, pstModuleCtlAttr->u32CsiClk[u32Id]);
    }

    DBG_KMSG(1001, "\n\r--------------------- End dump sensor Module Control Attr -----------------------\n");

    return MI_SUCCESS;
}

void MI_SENSOR_IMPL_MulSnrRtParamInit(void)
{
    MI_U8  u8PhyPadMap[MI_SENSOR_PAD_MAX]      = {0xff, 0xff, 0xff};
    MI_U8  u8VifGroupSnrId[MI_SENSOR_PAD_MAX]  = {0xff, 0xff, 0xff};
    MI_U32 u32PhyPadNum                        = 0;
    MI_U32 u32VifGroupNum                      = 0;
    MI_U32 u32SnrId;

    MI_COMMON_MODPARAM_GETARRAY(MI_SENSOR_MODPARAM_NAME, "u8MulSnrRtPhyPadMap", E_MI_MODPARAMTYPE_MI_U8, MI_SENSOR_PAD_MAX, u8PhyPadMap,
                                &u32PhyPadNum);
    MI_COMMON_MODPARAM_GETARRAY(MI_SENSOR_MODPARAM_NAME, "u8MulSnrRtVifGroupSnrID", E_MI_MODPARAMTYPE_MI_U8, MI_SENSOR_PAD_MAX,
                                u8VifGroupSnrId, &u32VifGroupNum);

    if (u32PhyPadNum && u32VifGroupNum)
    {
        for (u32SnrId = 0; u32SnrId < MI_SENSOR_PAD_MAX; u32SnrId++)
        {
            DBG_KMSG(1024, "MulSnrMap: snr %d to group %d", u32SnrId, u8VifGroupSnrId[u32SnrId]);
            if (u8VifGroupSnrId[u32SnrId] != 0xff)
                DRV_SENSOR_IF_SetGroupIdBySnrPadId(u32SnrId, u8VifGroupSnrId[u32SnrId]);
            if (u8PhyPadMap[u32SnrId] != 0xff)
                DRV_SENSOR_IF_SetPhyPadBySnrId(u32SnrId, u8PhyPadMap[u32SnrId]);
        }
    }
}

void MI_SENSOR_IMPL_PwmParamInit(void)
{
    MI_U8  u8PwmCnt                        = 0;
    MI_U32 u32DefFps                       = 10000;
    MI_U32 u32Num                          = MI_SENSOR_PAD_MAX;
    MI_U8  u8PwmId[MI_SENSOR_PAD_MAX]      = {0xff, 0xff, 0xff};
    MI_U8  u8PwmPol[MI_SENSOR_PAD_MAX]     = {0};
    MI_U32 u32SnrId;

    MI_COMMON_MODPARAM_GETVALUE(MI_SENSOR_MODPARAM_NAME, "u8MulSnrRtPwmCnt", E_MI_MODPARAMTYPE_MI_U8, &u8PwmCnt);
    MI_COMMON_MODPARAM_GETVALUE(MI_SENSOR_MODPARAM_NAME, "u32MulSnrRtPwmDefFps", E_MI_MODPARAMTYPE_MI_U32, &u32DefFps);
    MI_COMMON_MODPARAM_GETARRAY(MI_SENSOR_MODPARAM_NAME, "u8MulSnrRtPwmId", E_MI_MODPARAMTYPE_MI_U8, MI_SENSOR_PAD_MAX, u8PwmId, &u32Num);
    MI_COMMON_MODPARAM_GETARRAY(MI_SENSOR_MODPARAM_NAME, "u8MulSnrRtPwmActivePolarity", E_MI_MODPARAMTYPE_MI_U8, MI_SENSOR_PAD_MAX,
                                u8PwmPol, &u32Num);

    DRV_SNR_PWM_MulSnrRTSetPwmCount(u8PwmCnt);
    DBG_KMSG(1054, "sensor pwm cnt:%d", u8PwmCnt);

    if (u8PwmCnt > MI_SENSOR_PAD_MAX)
        u8PwmCnt = MI_SENSOR_PAD_MAX;

    for (u32SnrId = 0; u32SnrId < u8PwmCnt; u32SnrId++)
    {
        if (u8PwmId[u32SnrId] != 0xff)
        {
            DRV_SNR_PWM_MulSnrRTSetPwmPin(u32SnrId, u8PwmId[u32SnrId], u8PwmPol[u32SnrId]);
            DRV_SNR_PWM_MulSnrRTConfigPwm(u32SnrId, u32DefFps);
            DBG_KMSG(1064, "snrid:%d pwm:%u pol:%u fps:%u", u32SnrId, u8PwmId[u32SnrId], u8PwmPol[u32SnrId], u32DefFps);
        }
    }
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

    MI_SENSOR_IMPL_MulSnrRtParamInit();
    MI_SENSOR_IMPL_PwmParamInit();
    MI_SENSOR_IMPL_ModParamPrint();

    return MI_SUCCESS;
}

MI_S32 _MI_SENSOR_IMPL_ModDbgParams_Init(void)
{
    if (gp_stSensorModDbgParam)
    {
        return MI_SUCCESS;
    }

    gp_stSensorModDbgParam = CamOsMemAlloc(sizeof(MI_SENSOR_IMPL_ModDbgParams_t));
    if (!gp_stSensorModDbgParam)
    {
        DBG_ERR(1117, "alloc fail \n");
        return MI_ERR_SNR_NOT_SUPPORT;
    }
    CamOsMemset(gp_stSensorModDbgParam, 0, sizeof(MI_SENSOR_IMPL_ModDbgParams_t));

    gp_stSensorModDbgParam->pstSensorPadInfo       = &g_stSnrPadInfo;
    gp_stSensorModDbgParam->pstSensorModuleCtlAttr = &g_stModuleCtlAttr;
    gp_stSensorModDbgParam->pstSensorProcfsOps     = CamOsMemAlloc(sizeof(MI_SENSOR_IMPL_ProcfsOps_t));
    if (!gp_stSensorModDbgParam->pstSensorProcfsOps)
    {
        DBG_ERR(1127, "alloc fail \n");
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
    CHECK_PADID(1161, ePADId);

    if (_MI_SENSOR_IMPL_GetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_STR, pValue) != 0)
    {
        DBG_EXIT_ERR(1165, "SNR pad %d GetBackupParam for STR fail\n", ePADId);
        return MI_ERR_SNR_FAIL;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_PreSuspend(MI_SNR_PADID ePADId)
{
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;
    MI_U32                    u32Status     = 0;

    DBG_ENTER(1177, "PadId %d\n", ePADId);
    CHECK_PADID(1178, ePADId);

    pstSnrPadInfo = &g_stSnrPadInfo[ePADId];
    _MI_SENSOR_IMPL_GetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_STR, &u32Status);

    if (pstSnrPadInfo->bEnable == TRUE && u32Status == 0)
    {
        _MI_SENSOR_IMPL_StoreBackupParam(ePADId);
        _MI_SENSOR_IMPL_SetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_STR, 1);
        if (DRV_SENSOR_IF_Suspend(ePADId) != 0)
        {
            DBG_EXIT_ERR(1190, "SENSOR pad %d suspend fail\n", ePADId);
            return MI_ERR_SNR_FAIL;
        }
        MI_SENSOR_IMPL_PMVoteOff();
    }
    else
    {
        DBG_EXIT_ERR(1197, "PadId %d, not enable\n", ePADId);
    }

    DBG_EXIT_OK(1199, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_ExitPreSuspend(MI_SNR_PADID ePADId, MI_BOOL bReopen)
{
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;
    MI_U32                    u32Status     = 0;

    DBG_ENTER(1208, "PadId %d\n", ePADId);
    CHECK_PADID(1209, ePADId);

    pstSnrPadInfo = &g_stSnrPadInfo[ePADId];
    _MI_SENSOR_IMPL_GetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_STR, &u32Status);

    if (pstSnrPadInfo->bEnable != TRUE || u32Status == 0)
    {
        DBG_EXIT_ERR(1216, "SENSOR pad %d does not need to be resumed\n", ePADId);
        return MI_ERR_SNR_FAIL;
    }

    _MI_SENSOR_IMPL_SetBackupParam(ePADId, E_MI_SNR_PM_BACKUP_STR, 0);
    MI_SENSOR_IMPL_PMVoteOn();
    _MI_SENSOR_IMPL_ApplyBackupParam(ePADId);

    if (DRV_SENSOR_IF_Resume(ePADId, bReopen) != 0)
    {
        DBG_EXIT_ERR(1227, "SENSOR pad %d enable fail\n", ePADId);
        return MI_ERR_SNR_FAIL;
    }

    DBG_EXIT_OK(1239, "");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_Insmod(void)
{
    _MI_SENSOR_IMPL_ModDbgParams_Init();

    return MI_SUCCESS;
}

static void _MI_SENSOR_IMPL_ModDbgParams_DeInit(void)
{
    if (!gp_stSensorModDbgParam)
        return;

    CamOsMemRelease(gp_stSensorModDbgParam->pstSensorProcfsOps);
    CamOsMemRelease(gp_stSensorModDbgParam);
    gp_stSensorModDbgParam = NULL;
}

MI_S32 MI_SENSOR_IMPL_Rmmod(void)
{
    _MI_SENSOR_IMPL_ModDbgParams_DeInit();

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_Init(void)
{
    MI_S32                  s32Ret     = MI_SUCCESS;
    mi_sys_ModuleDevInfo_t *pstModInfo = NULL;

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstModInfo)
    {
        DBG_ERR(1261, "alloc sys moduleinfo fail \n");
        return MI_ERR_SNR_NOMEM;
    }
    CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));

    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(1267, "MI_SENSOR_IMPL_Init");

    if (g_u8SnrInitCnt++)
    {
        DBG_WRN(1270, "SNR have init \n");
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
        g_u8SnrInitCnt--;
        s32Ret = MI_ERR_SNR_NOT_SUPPORT;
        goto EXIT;
    }

    gp_ghSnrSYShandle =
        g_mi_sys_internal_apis.mi_sys_RegisterDev(pstModInfo, NULL, gp_stSensorModDbgParam, MI_DEVICE_GetSelfDir_sensor());
    if (!gp_ghSnrSYShandle)
    {
        DBG_ERR(1300, "register sensor device fail \n");
        g_u8SnrInitCnt--;
        s32Ret = MI_ERR_SNR_FAIL;
        goto EXIT;
    }

    DRV_SNR_PWM_MulSnrRTPwmInit();

    s32Ret = MI_SENSOR_IMPL_ModParamInit();
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1307, "SENSOR Module Control Attr init fail \n");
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
        DBG_ERR(1325, "-------------------MI_SENSOR already DeInit, return ok !-----------------------\n");
        return MI_SUCCESS;
    }

    if (--g_u8SnrInitCnt)
    {
        DBG_WRN(1331, "have another bin connect MI_SENSOR not Deinit\n");
        return MI_SUCCESS;
    }

    DRV_SNR_PWM_MulSnrRTPwmDeInit();

    for (eSnrPadId = 0; eSnrPadId < MI_SENSOR_PAD_MAX; eSnrPadId++)
    {
        MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = &g_stSnrPadInfo[eSnrPadId];

        if (pstSnrPadInfo->bEnable == TRUE)
        {
            DBG_WRN(1342, "snr padid %d, force disable\n", eSnrPadId);
            _MI_SENSOR_IMPL_PowerOff(eSnrPadId);
            pstSnrPadInfo->bEnable = FALSE;
        }
    }

    g_mi_sys_internal_apis.mi_sys_UnRegisterDev(gp_ghSnrSYShandle);
    gp_ghSnrSYShandle = NULL;

    CamOsMemset(g_stSnrPadInfo, 0, sizeof(g_stSnrPadInfo));

    return MI_SUCCESS;
}
