#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sensor_internal.h"
#include "drv_csi.h"
#include "mi_sensor_impl.h"
#include "mi_sensor_datatype.h"
#include "sensor_ioctl.h"
#include "sensor_macros.h"

int  MI_SENSOR_IOCTL_DrvCsiModuleInit(void);
void MI_SENSOR_IOCTL_DrvCsiModuleExit(void);
int  MI_SENSOR_IOCTL_SgsSensorIfInitDriver(void);
void MI_SENSOR_IOCTL_SgsSensorIfExitDriver(void);

int  MI_SENSOR_IOCTL_DrvSensorInsmod(void);
void MI_SENSOR_IOCTL_DrvSensorRmmod(void);

static CamOsRwsem_t mi_sensorApiCallRwsem;

int MI_SENSOR_IOCTL_DrvSensorInsmod(void)
{
    MI_SENSOR_IMPL_Insmod();
    MI_SENSOR_IOCTL_DrvCsiModuleInit();
    MI_SENSOR_IOCTL_SgsSensorIfInitDriver();

    return 0;
}

void MI_SENSOR_IOCTL_DrvSensorRmmod(void)
{
    MI_SENSOR_IOCTL_SgsSensorIfExitDriver();
    MI_SENSOR_IOCTL_DrvCsiModuleExit();
    MI_SENSOR_IMPL_Rmmod();
}

MI_S32 MI_SENSOR_IOCTL_Enable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_Enable_t *enable = (MI_SENSOR_Enable_t *)ptr;
    MI_SNR_PADID        eSnrPadId = enable->eSnrPadId;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_Enable(eSnrPadId, env->pstClient);
}

MI_S32 MI_SENSOR_IOCTL_Disable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_Disable_t *disable = (MI_SENSOR_Disable_t *)ptr;
    MI_SNR_PADID         eSnrPadId  = disable->eSnrPadId;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_Disable(eSnrPadId, env->pstClient);
}

MI_S32 MI_SENSOR_IOCTL_GetPadInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_GetPadInfo_t *pstGetPadInfo = (MI_SENSOR_GetPadInfo_t *)ptr;
    MI_SNR_PADID            ePadId        = pstGetPadInfo->eSnrPadId;
    MI_SNR_PADInfo_t *      pstPadInfo    = &pstGetPadInfo->stPadInfo;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_GetPadInfo(ePadId, pstPadInfo);
}

MI_S32 MI_SENSOR_IOCTL_GetPlaneInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_GetPlaneInfo_t *pstGetPlaneInfo = (MI_SENSOR_GetPlaneInfo_t *)ptr;
    MI_SNR_PADID              ePadId          = pstGetPlaneInfo->eSnrPadId;
    MI_U32                    u32PlaneId      = pstGetPlaneInfo->u32PlaneId;
    MI_SNR_PlaneInfo_t *      pstPlaneInfo    = &pstGetPlaneInfo->stPlaneInfo;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_GetPlaneInfo(ePadId, u32PlaneId, pstPlaneInfo);
}

MI_S32 MI_SENSOR_IOCTL_GetFps(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_GetFps_t *pstGetFps = (MI_SENSOR_GetFps_t *)ptr;
    MI_SNR_PADID        ePadId    = pstGetFps->eSnrPadId;
    MI_U32 *            pu32fps   = &pstGetFps->u32Fps;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_GetFps(ePadId, pu32fps);
}

MI_S32 MI_SENSOR_IOCTL_SetFps(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_SetFps_t *pstSetFps = (MI_SENSOR_SetFps_t *)ptr;
    MI_SNR_PADID        ePadId    = pstSetFps->eSnrPadId;
    MI_U32              u32Fps    = pstSetFps->u32Fps;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_SetFps(ePadId, u32Fps);
}

MI_S32 MI_SENSOR_IOCTL_GetAnadecSrcAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_AnadecSrcAttr_t *pstSrcAttr = (MI_SENSOR_AnadecSrcAttr_t *)ptr;
    MI_SNR_PADID               ePadId     = pstSrcAttr->eSnrPadId;
    MI_U32                     u32PlaneId = pstSrcAttr->u32PlaneId;
    MI_SNR_Anadec_SrcAttr_t *  pstSrcType = &pstSrcAttr->stSrcType;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_GetAnadecSrcType(ePadId, u32PlaneId, pstSrcType);
}

MI_S32 MI_SENSOR_IOCTL_SetAnadecSrcAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_AnadecSrcAttr_t *pstSrcAttr = (MI_SENSOR_AnadecSrcAttr_t *)ptr;
    MI_SNR_PADID               ePadId     = pstSrcAttr->eSnrPadId;
    MI_U32                     u32PlaneId = pstSrcAttr->u32PlaneId;
    MI_SNR_Anadec_SrcAttr_t *  pstSrcType = &pstSrcAttr->stSrcType;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_SetAnadecSrcType(ePadId, u32PlaneId, pstSrcType);
}

MI_S32 MI_SENSOR_IOCTL_QueryResCount(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_QueryResCount_t *pstQueryRes  = (MI_SENSOR_QueryResCount_t *)ptr;
    MI_SNR_PADID               ePadId       = pstQueryRes->eSnrPadId;
    MI_U32 *                   pu32ResCount = &pstQueryRes->u32ResCount;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_QueryResCount(ePadId, pu32ResCount);
}

MI_S32 MI_SENSOR_IOCTL_GetRes(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_GetRes_t *pstGetRes  = (MI_SENSOR_GetRes_t *)ptr;
    MI_SNR_PADID        ePadId     = pstGetRes->eSnrPadId;
    MI_U8               u8ResIndex = pstGetRes->u8ResIndex;
    MI_SNR_Res_t *      pstRes     = &pstGetRes->stSnrRes;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_GetRes(ePadId, u8ResIndex, pstRes);
}

MI_S32 MI_SENSOR_IOCTL_GetCurRes(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_GetCurRes_t *pstGetCurRes   = (MI_SENSOR_GetCurRes_t *)ptr;
    MI_SNR_PADID           ePadId         = pstGetCurRes->eSnrPadId;
    MI_U8 *                pu8CurResIndex = &pstGetCurRes->u8ResIndex;
    MI_SNR_Res_t *         pstCurRes      = &pstGetCurRes->stSnrRes;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_GetCurRes(ePadId, pu8CurResIndex, pstCurRes);
}

MI_S32 MI_SENSOR_IOCTL_SetRes(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_SetRes_t *pstSetRes     = (MI_SENSOR_SetRes_t *)ptr;
    MI_SNR_PADID        ePadId        = pstSetRes->eSnrPadId;
    MI_U8               u8SetResIndex = pstSetRes->u8ResIndex;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_SetRes(ePadId, u8SetResIndex);
}

MI_S32 MI_SENSOR_IOCTL_SetOrien(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_SetOrien_t *pstSetOrien = (MI_SENSOR_SetOrien_t *)ptr;
    MI_SNR_PADID          ePadId      = pstSetOrien->eSnrPadId;
    MI_BOOL               bMirror     = pstSetOrien->bMirror;
    MI_BOOL               bFlip       = pstSetOrien->bFlip;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_SetOrien(ePadId, bMirror, bFlip);
}

MI_S32 MI_SENSOR_IOCTL_GetOrien(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_GetOrien_t *pstGetOrien = (MI_SENSOR_GetOrien_t *)ptr;
    MI_SNR_PADID          ePadId      = pstGetOrien->eSnrPadId;
    MI_BOOL *             pbMirror    = &pstGetOrien->bMirror;
    MI_BOOL *             pbFlip      = &pstGetOrien->bFlip;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_GetOrien(ePadId, pbMirror, pbFlip);
}

MI_S32 MI_SENSOR_IOCTL_SetPlaneMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_SetPlaneMode_t *pstPlaneMode = (MI_SENSOR_SetPlaneMode_t *)ptr;
    MI_SNR_PADID              ePadId       = pstPlaneMode->eSnrPadId;
    MI_BOOL                   bEnable      = pstPlaneMode->bEnable;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_SetPlaneMode(ePadId, bEnable);
}

MI_S32 MI_SENSOR_IOCTL_GetPlaneMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_GetPlaneMode_t *pstPlaneMode = (MI_SENSOR_GetPlaneMode_t *)ptr;
    MI_SNR_PADID              ePadId       = pstPlaneMode->eSnrPadId;
    MI_BOOL *                 pbmode       = &pstPlaneMode->bEnable;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_GetPlaneMode(ePadId, pbmode);
}

MI_S32 MI_SENSOR_IOCTL_CustFunction(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_CustFunc_t *pstCustFunc = (MI_SENSOR_CustFunc_t *)ptr;
    MI_SNR_PADID          ePadId      = pstCustFunc->eSnrPadId;
    MI_U32                u32CmdId    = pstCustFunc->u32CmdId;
    MI_U32                u32DataSize = pstCustFunc->u32DataSize;
    void *                pCustData   = pstCustFunc->pCustData;
    MI_SNR_CUST_DIR_e     eDir        = pstCustFunc->eDir;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_CustFunction(ePadId, u32CmdId, u32DataSize, pCustData, eDir);
}

MI_S32 MI_SENSOR_IOCTL_GetHdrCap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_GetHdrCap_t *pstHdrCap  = (MI_SENSOR_GetHdrCap_t *)ptr;
    MI_SNR_PADID           ePadId     = pstHdrCap->eSnrPadId;
    MI_U32 *               pu32HdrCap = &pstHdrCap->u32HdrCap;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_GetHdrCap(ePadId, pu32HdrCap);
}

MI_S32 MI_SENSOR_IOCTL_SetHdrType(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SENSOR_SetHdrType_t *pstHdrMode = (MI_SENSOR_SetHdrType_t *)ptr;
    MI_SNR_PADID            ePadId     = pstHdrMode->eSnrPadId;
    MI_U32                  u32HdrMode = pstHdrMode->eHdrType;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);

    return MI_SENSOR_IMPL_SetHdrType(ePadId, u32HdrMode);
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {
    {MI_SENSOR_IOCTL_Enable, sizeof(MI_SENSOR_Enable_t)},
    {MI_SENSOR_IOCTL_Disable, sizeof(MI_SENSOR_Disable_t)},
    {MI_SENSOR_IOCTL_GetPadInfo, sizeof(MI_SENSOR_GetPadInfo_t)},
    {MI_SENSOR_IOCTL_GetPlaneInfo, sizeof(MI_SENSOR_GetPlaneInfo_t)},
    {MI_SENSOR_IOCTL_GetFps, sizeof(MI_SENSOR_GetFps_t)},
    {MI_SENSOR_IOCTL_SetFps, sizeof(MI_SENSOR_SetFps_t)},
    {MI_SENSOR_IOCTL_GetAnadecSrcAttr, sizeof(MI_SENSOR_AnadecSrcAttr_t)},
    {MI_SENSOR_IOCTL_SetAnadecSrcAttr, sizeof(MI_SENSOR_AnadecSrcAttr_t)},
    {MI_SENSOR_IOCTL_QueryResCount, sizeof(MI_SENSOR_QueryResCount_t)},
    {MI_SENSOR_IOCTL_GetRes, sizeof(MI_SENSOR_GetRes_t)},
    {MI_SENSOR_IOCTL_GetCurRes, sizeof(MI_SENSOR_GetCurRes_t)},
    {MI_SENSOR_IOCTL_SetRes, sizeof(MI_SENSOR_SetRes_t)},
    {MI_SENSOR_IOCTL_SetOrien, sizeof(MI_SENSOR_SetOrien_t)},
    {MI_SENSOR_IOCTL_GetOrien, sizeof(MI_SENSOR_GetOrien_t)},
    {MI_SENSOR_IOCTL_SetPlaneMode, sizeof(MI_SENSOR_SetPlaneMode_t)},
    {MI_SENSOR_IOCTL_GetPlaneMode, sizeof(MI_SENSOR_GetPlaneMode_t)},
    {MI_SENSOR_IOCTL_CustFunction, sizeof(MI_SENSOR_CustFunc_t)},
    {MI_SENSOR_IOCTL_GetHdrCap, sizeof(MI_SENSOR_GetHdrCap_t)},
    {MI_SENSOR_IOCTL_SetHdrType, sizeof(MI_SENSOR_SetHdrType_t)},
};

static void _MI_SENSOR_IOCTL_Insmod(const char *name)
{
    MI_SENSOR_IOCTL_DrvSensorInsmod();
    CamOsPrintf("module [%s] init\n", name);
    MI_SENSOR_IMPL_LoadExternalConfig();
}

static void _MI_SENSOR_IOCTL_Rmmod(const char *name)
{
    MI_SENSOR_IOCTL_DrvSensorRmmod();
    CamOsPrintf("module [%s] exit\n", name);
}

static void _MI_SENSOR_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_SENSOR_IMPL_Init();
}

static void _MI_SENSOR_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_SENSOR_IMPL_ClientExit(client);
    MI_SENSOR_IMPL_DeInit();
}

MI_MODULE_IOCTL_DEFINE(sensor, E_MI_MODULE_ID_SNR, mi_sensorApiCallRwsem, g_ioctlTable, _MI_SENSOR_IOCTL_ProcessInit,
                       _MI_SENSOR_IOCTL_ProcessExit, _MI_SENSOR_IOCTL_Insmod, _MI_SENSOR_IOCTL_Rmmod, NULL, NULL, NULL, NULL);
