#include <linux/init.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "../../include/internal/kernel/mi_common_internal.h"
#include "../../include/internal/kernel/mi_device.h"
#include "../../include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_sensor_datatype.h"
#include "sensor_ioctl.h"
#include "../../../impl/sensor/mi_sensor_impl.h"

#define MI_SENSOR_CMD_MAX 17

#define AUTO_LOCK(env, rwsem)            \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        CamOsRwsemDownWrite(&rwsem);     \
        _env->pstRwsem = &rwsem;         \
        _env->bRwsem   = TRUE;           \
    } while (0)

int  SstarCsiInit(void);
void SstarCsiExit(void);
int  SstarSensorIfInitDriver(void);
void SstarSensorIfExitDriver(void);

CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void);
void number_write(char *pBuf, int nLen, void *pData);
void number_show(CamProcSeqFile_t *m, void *pData);
void debug_write(char *pBuf, int nLen, void *pData);
void debug_show(CamProcSeqFile_t *m, void *pData);
void version_show(CamProcSeqFile_t *m, void *pData);

static CamOsRwsem_t mi_sensorApiCallRwsem;

static inline int __init mhal_sensor_insmod(void)
{
    printk("mhal module [%s] init\n", "sensor");
    SstarCsiInit();
    SstarSensorIfInitDriver();
    return 0;
}

static void __exit mhal_sensor_rmmod(void)
{
    printk("mhal module [%s] deinit\n", "sensor");
    SstarSensorIfExitDriver();
    SstarCsiExit();
}

static MI_S32 MI_SENSOR_IOCTL_Enable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_Enable_t *pstSnrPadId = (MI_SENSOR_Enable_t *)ptr;
    MI_SNR_PADID ePadId = pstSnrPadId->eSnrPadId;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_Enable(ePadId);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_Disable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_Disable_t *pstSnrPadId = (MI_SENSOR_Disable_t *)ptr;
    MI_SNR_PADID ePadId = pstSnrPadId->eSnrPadId;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_Disable(ePadId);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetPadInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetPadInfo_t *pstSnrGetPadInfo = (MI_SENSOR_GetPadInfo_t *)ptr;
    MI_SNR_PADID ePadId = pstSnrGetPadInfo->eSnrPadId;
    MI_SNR_PADInfo_t *pstPadInfo = &pstSnrGetPadInfo->stPadInfo;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_GetPadInfo(ePadId, pstPadInfo);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetPlaneInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetPlaneInfo_t *pstSnrGetPlaneInfo = (MI_SENSOR_GetPlaneInfo_t *)ptr;
    MI_SNR_PADID ePadId = pstSnrGetPlaneInfo->eSnrPadId;
    MI_U32 u32PlaneId = pstSnrGetPlaneInfo->u32PlaneId;
    MI_SNR_PlaneInfo_t *pstPlaneInfo = &pstSnrGetPlaneInfo->stPlaneInfo;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_GetPlaneInfo(ePadId, u32PlaneId, pstPlaneInfo);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetFps(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetFps_t *pstSnrGetfps = (MI_SENSOR_GetFps_t *)ptr;
    MI_SNR_PADID ePadId = pstSnrGetfps->eSnrPadId;
    MI_U32 *pu32fps = &pstSnrGetfps->u32Fps;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_GetFps(ePadId, pu32fps);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_SetFps(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_SetFps_t *pstSnrSetfps = (MI_SENSOR_SetFps_t *)ptr;
    MI_SNR_PADID ePadId = pstSnrSetfps->eSnrPadId;
    MI_U32 u32fps = pstSnrSetfps->u32Fps;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_SetFps(ePadId, u32fps);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetAnadecSrcAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_AnadecSrcAttr_t *pstGetBT656SrcType = (MI_SENSOR_AnadecSrcAttr_t *)ptr;
    MI_SNR_PADID ePadId = pstGetBT656SrcType->eSnrPadId;
    MI_U32 u32PlaneId = pstGetBT656SrcType->u32PlaneId;
    MI_SNR_Anadec_SrcAttr_t *pstSrcType = &pstGetBT656SrcType->stSrcType;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_GetAnadecSrcType(ePadId, u32PlaneId, pstSrcType);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_SetAnadecSrcAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_AnadecSrcAttr_t *pstSetBT656SrcType = (MI_SENSOR_AnadecSrcAttr_t *)ptr;
    MI_SNR_PADID ePadId = pstSetBT656SrcType->eSnrPadId;
    MI_U32 u32PlaneId = pstSetBT656SrcType->u32PlaneId;
    MI_SNR_Anadec_SrcAttr_t *pstSrcType = &pstSetBT656SrcType->stSrcType;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_SetAnadecSrcType(ePadId, u32PlaneId, pstSrcType);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_QueryResCount(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_QueryResCount_t *pstQueryResCount = (MI_SENSOR_QueryResCount_t *)ptr;
    MI_SNR_PADID ePadId = pstQueryResCount->eSnrPadId;
    MI_U32 *pu32ResCount = &pstQueryResCount->u32ResCount;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_QueryResCount(ePadId, pu32ResCount);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetRes(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetRes_t *pstGetRes = (MI_SENSOR_GetRes_t *)ptr;
    MI_SNR_PADID ePadId = pstGetRes->eSnrPadId;
    MI_U8 u8ResIndex = pstGetRes->u8ResIndex;
    MI_SNR_Res_t *pstRes = &pstGetRes->stSnrRes;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_GetRes(ePadId, u8ResIndex, pstRes);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetCurRes(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetCurRes_t *pstGetCurRes = (MI_SENSOR_GetCurRes_t *)ptr;
    MI_SNR_PADID ePadId = pstGetCurRes->eSnrPadId;
    MI_U8 *pu8CurResIndex = &pstGetCurRes->u8ResIndex;
    MI_SNR_Res_t *pstCurRes = &pstGetCurRes->stSnrRes;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_GetCurRes(ePadId, pu8CurResIndex, pstCurRes);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_SetRes(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_SetRes_t *pstSetRes = (MI_SENSOR_SetRes_t *)ptr;
    MI_SNR_PADID ePadId = pstSetRes->eSnrPadId;
    MI_U8 u8SetResIndex = pstSetRes->u8ResIndex;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_SetRes(ePadId, u8SetResIndex);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_SetOrien(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_SetOrien_t *pstSetOrien = (MI_SENSOR_SetOrien_t *)ptr;
    MI_SNR_PADID ePadId = pstSetOrien->eSnrPadId;
    MI_BOOL bMirror = pstSetOrien->bMirror;
    MI_BOOL bFlip = pstSetOrien->bFlip;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_SetOrien(ePadId, bMirror, bFlip);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetOrien(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetOrien_t *pstSetOrien = (MI_SENSOR_GetOrien_t *)ptr;
    MI_SNR_PADID ePadId = pstSetOrien->eSnrPadId;
    MI_BOOL *pbMirror = &pstSetOrien->bMirror;
    MI_BOOL *pbFlip = &pstSetOrien->bFlip;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_GetOrien(ePadId, pbMirror, pbFlip);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_SetPlaneMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_SetPlaneMode_t *pstPlaneMode = (MI_SENSOR_SetPlaneMode_t *)ptr;
    MI_SNR_PADID ePadId = pstPlaneMode->eSnrPadId;
    MI_BOOL bEnable = pstPlaneMode->bEnable;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_SetPlaneMode(ePadId, bEnable);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetPlaneMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetPlaneMode_t *pstPlaneMode = (MI_SENSOR_GetPlaneMode_t *)ptr;
    MI_SNR_PADID ePadId = pstPlaneMode->eSnrPadId;
    MI_BOOL *pbmode = &pstPlaneMode->bEnable;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_GetPlaneMode(ePadId, pbmode);

    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_CustFunction(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_CustFunc_t *pstCustFunc = (MI_SENSOR_CustFunc_t *)ptr;
    MI_SNR_PADID ePadId = pstCustFunc->eSnrPadId;
    MI_U32 u32CmdId = pstCustFunc->u32CmdId;
    MI_U32 u32DataSize = pstCustFunc->u32DataSize;
    void *pCustData = pstCustFunc->pCustData;
    MI_SNR_CUST_DIR_e eDir = pstCustFunc->eDir;

    AUTO_LOCK(env, mi_sensorApiCallRwsem);
    s32Ret = MI_SENSOR_IMPL_CustFunction(ePadId, u32CmdId, u32DataSize, pCustData, eDir);

    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[MI_SENSOR_CMD_MAX] = {
    MI_SENSOR_IOCTL_Enable,
    MI_SENSOR_IOCTL_Disable,
    MI_SENSOR_IOCTL_GetPadInfo,
    MI_SENSOR_IOCTL_GetPlaneInfo,
    MI_SENSOR_IOCTL_GetFps,
    MI_SENSOR_IOCTL_SetFps,
    MI_SENSOR_IOCTL_GetAnadecSrcAttr,
    MI_SENSOR_IOCTL_SetAnadecSrcAttr,
    MI_SENSOR_IOCTL_QueryResCount,
    MI_SENSOR_IOCTL_GetRes,
    MI_SENSOR_IOCTL_GetCurRes,
    MI_SENSOR_IOCTL_SetRes,
    MI_SENSOR_IOCTL_SetOrien,
    MI_SENSOR_IOCTL_GetOrien,
    MI_SENSOR_IOCTL_SetPlaneMode,
    MI_SENSOR_IOCTL_GetPlaneMode,
    MI_SENSOR_IOCTL_CustFunction,
};

static void __init MI_SENSOR_IOCTL_Insmod(const char *name)
{
    mhal_sensor_insmod();
    CamOsPrintf("module [%s] init\n", name);
    MI_SENSOR_IMPL_LoadExternalConfig();
}

static void __exit MI_SENSOR_IOCTL_Rmmod(const char *name)
{
    mhal_sensor_rmmod();
    CamOsPrintf("module [%s] exit\n", name);
}

static void MI_SENSOR_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_SENSOR_IMPL_Init();
}

static void MI_SENSOR_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_SENSOR_IMPL_DeInit();
}


static MI_DEVICE_Object_t sensor__midevice = {
    .name         = "sensor",
    .module_id    = E_MI_MODULE_ID_SNR,
    .minor        = 0,
    .ioctl_table  = g_ioctlTable,
    .table_size   = MI_SENSOR_CMD_MAX,
    .connected    = MI_SENSOR_IOCTL_ProcessInit,
    .disconnected = MI_SENSOR_IOCTL_ProcessExit,
    .pstRwsem     = &mi_sensorApiCallRwsem,
};

static MI_DBG_LEVEL_e sensor_debug_level = MI_DBG_WRN;
static char           sensor_debug_file[256];
static char           sensor_debug_func[256];
module_param(sensor_debug_level, uint, 0644);
module_param_string(sensor_debug_file, sensor_debug_file, sizeof(sensor_debug_file), 0644);
module_param_string(sensor_debug_func, sensor_debug_func, sizeof(sensor_debug_func), 0644);

static CamProcEntry_t *debug_level_file;
static CamProcEntry_t *debug_file_file;
static CamProcEntry_t *debug_func_file;
static CamProcEntry_t *module_version_file;

MI_MODULE_Insmod sensor__Insmod __initdata = MI_SENSOR_IOCTL_Insmod;
MI_MODULE_Rmmod sensor__Rmmod   __exitdata = MI_SENSOR_IOCTL_Rmmod;

int __init sensor__module_init(void)
{
    INIT_LIST_HEAD(&sensor__midevice.list);
    CamOsRwsemInit(&mi_sensorApiCallRwsem);
    sensor__midevice.dir   = CamProcMkdir("mi_sensor", MI_DEVICE_GetProcModuleDir());
    debug_level_file    = CamProcCreate("debug_level", sensor__midevice.dir, number_show, number_write, &sensor_debug_level);
    debug_file_file     = CamProcCreate("debug_file", sensor__midevice.dir, debug_show, debug_write, sensor_debug_file);
    debug_func_file     = CamProcCreate("debug_func", sensor__midevice.dir, debug_show, debug_write, sensor_debug_func);
    module_version_file = CamProcCreate("module_version_file", sensor__midevice.dir, version_show, NULL,
                                        "Sigmastar Module version: project_commit.699b9f2 sdk_commit.7d2dfd4 "
                                        "mhal_commit.f76c372 build_time.20240618152505");
    if (sensor__Insmod)
    {
        sensor__Insmod(sensor__midevice.name);
    }

    return MI_DEVICE_Register(&sensor__midevice);
}

void __exit sensor__module_exit(void)
{
    MI_DEVICE_Unregister(&sensor__midevice);
    if (sensor__Rmmod)
    {
        sensor__Rmmod(sensor__midevice.name);
    }
    CamProcRemoveEntry("debug_level", sensor__midevice.dir);
    CamProcRemoveEntry("debug_file", sensor__midevice.dir);
    CamProcRemoveEntry("debug_func", sensor__midevice.dir);
    CamProcRemoveEntry("module_version_file", sensor__midevice.dir);
    CamProcRemoveEntry("mi_sensor", MI_DEVICE_GetProcModuleDir());
    CamOsRwsemDeinit(&mi_sensorApiCallRwsem);
}

CamProcEntry_t *MI_DEVICE_GetSelfDir_sensor(void)
{
    return sensor__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance_sensor(void)
{
    return &sensor__midevice;
}

MI_BOOL IS_PRINT_MATCH_sensor(int level, const char *file, const char *func)
{
    const char *p = NULL;

    if (level <= sensor_debug_level)
    {
        return TRUE;
    }

    if (sensor_debug_file[0])
    {
        p = strrchr(file, '/');
        if (p)
        {
            file = p + 1;
        }
        if (strstr(sensor_debug_file, file))
        {
            return TRUE;
        }
    }

    if (sensor_debug_func[0] && strstr(sensor_debug_func, func))
    {
        return TRUE;
    }

    return FALSE;
}

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_sensor(int cmd)
{
    if (_IOC_NR(cmd) < MI_SENSOR_CMD_MAX)
    {
        return g_ioctlTable[_IOC_NR(cmd)];
    }

    return NULL;
}
