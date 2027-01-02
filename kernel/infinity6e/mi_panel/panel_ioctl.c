#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_module.h"
#include "mi_panel_datatype.h"
#include "panel_ioctl.h"
#include "mi_print.h"
#include "mi_panel_impl.h"

static DEFINE_MUTEX(mutex);

static MI_S32 MI_PANEL_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_IntfType_e eIntfType = *(MI_PANEL_IntfType_e *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_Init(eIntfType);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_DeInit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_DeInit();
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_GetTotalNum(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_GetTotalNum_t *arg = ptr;
    MI_U32 *pu32TotalNum = &arg->u32TotalNum;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_GetTotalNum(pu32TotalNum);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetPowerOn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetPowerOn_t *arg = ptr;
    MI_PANEL_IntfType_e eIntfType = arg->eIntfType;
    MI_PANEL_PowerConfig_t *pstPowerCfg = &arg->stPowerCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetPowerOn(eIntfType, pstPowerCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_GetPowerOn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_GetPowerOn_t *arg = ptr;
    MI_PANEL_IntfType_e eIntfType = arg->eIntfType;
    MI_PANEL_PowerConfig_t *pstPowerCfg = &arg->stPowerCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_GetPowerOn(eIntfType, pstPowerCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetBackLight(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetBackLight_t *arg = ptr;
    MI_PANEL_IntfType_e eIntfType = arg->eIntfType;
    MI_PANEL_BackLightConfig_t *pstBackLightCfg = &arg->stBackLightCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetBackLight(eIntfType, pstBackLightCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_GetBackLight(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_GetBackLight_t *arg = ptr;
    MI_PANEL_IntfType_e eIntfType = arg->eIntfType;
    MI_PANEL_BackLightConfig_t *pstBackLightCfg = &arg->stBackLightCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_GetBackLight(eIntfType, pstBackLightCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetBackLightLevel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetBackLightLevel_t *arg = ptr;
    MI_PANEL_IntfType_e eIntfType = arg->eIntfType;
    MI_PANEL_BackLightConfig_t *pstBackLightCfg = &arg->stBackLightCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetBackLightLevel(eIntfType, pstBackLightCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_GetBackLightLevel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_GetBackLightLevel_t *arg = ptr;
    MI_PANEL_IntfType_e eIntfType = arg->eIntfType;
    MI_PANEL_BackLightConfig_t *pstBackLightCfg = &arg->stBackLightCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_GetBackLightLevel(eIntfType, pstBackLightCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetSscConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetSscConfig_t *arg = ptr;
    MI_PANEL_IntfType_e eIntfType = arg->eIntfType;
    MI_PANEL_SscConfig_t *pstSscCfg = &arg->stSscCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetSscConfig(eIntfType, pstSscCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetMipiDsiConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetMipiDsiConfig_t *arg = ptr;
    MI_PANEL_IntfType_e eIntfType = arg->eIntfType;
    MI_PANEL_MipiDsiConfig_t *pstMipiDsiCfg = &arg->stMipiDsiCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetMipiDsiConfig(eIntfType, pstMipiDsiCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetTimingConifg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetTimingConfig_t *arg = ptr;
    MI_PANEL_IntfType_e eIntfType = arg->eIntfType;
    MI_PANEL_TimingConfig_t *pstTimingCfg = &arg->stTimingCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetTimingConfig(eIntfType, pstTimingCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetDrvCurrentConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetDrvCurrentConfig_t *arg = ptr;
    MI_PANEL_IntfType_e eIntfType = arg->eIntfType;
    MI_PANEL_DrvCurrentConfig_t *pstDrvCurrentCfg = &arg->stDrvCurrentCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetDrvCurrentConfig(eIntfType, pstDrvCurrentCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetOutputPattern(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetOutputPattern_t *arg = ptr;
    MI_PANEL_IntfType_e eIntfType = arg->eIntfType;
    MI_PANEL_TestPatternConfig_t *pstTestPatternCfg = &arg->stTestPatternCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetOutputPattern(eIntfType, pstTestPatternCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetParamConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetParamConfig_t *arg = ptr;
    MI_PANEL_IntfType_e eIntfType = arg->eIntfType;
    MI_PANEL_ParamConfig_t *pstParamCfg = &arg->stParamCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetPanelParam(eIntfType, pstParamCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_GetPanelParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_GetPanelParam_t *arg = ptr;
    MI_PANEL_IntfType_e eIntfType = arg->eIntfType;
    MI_PANEL_ParamConfig_t *pstParamCfg = &arg->stParamCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_GetPanelParam(eIntfType, pstParamCfg);
    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    [0] = MI_PANEL_IOCTL_Init,
    [1] = MI_PANEL_IOCTL_DeInit,
    [2] = MI_PANEL_IOCTL_GetTotalNum,
    [3] = MI_PANEL_IOCTL_SetPowerOn,
    [4] = MI_PANEL_IOCTL_GetPowerOn,
    [5] = MI_PANEL_IOCTL_SetBackLight,
    [6] = MI_PANEL_IOCTL_GetBackLight,
    [7] = MI_PANEL_IOCTL_SetBackLightLevel,
    [8] = MI_PANEL_IOCTL_GetBackLightLevel,
    [9] = MI_PANEL_IOCTL_SetSscConfig,
    [10] = MI_PANEL_IOCTL_SetMipiDsiConfig,
    [11] = MI_PANEL_IOCTL_SetTimingConifg,
    [12] = MI_PANEL_IOCTL_SetDrvCurrentConfig,
    [13] = MI_PANEL_IOCTL_SetOutputPattern,
    [14] = MI_PANEL_IOCTL_SetParamConfig,
    [18] = MI_PANEL_IOCTL_GetPanelParam,
};

static void mi_panel_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

static void mi_panel_process_init(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void mi_panel_process_exit(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
}

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Sigmastar");

MI_MODULE_DECLARE(panel, "20210913182328", ioctl_table, ARRAY_SIZE(ioctl_table), mi_panel_insmod, mi_panel_process_init, mi_panel_process_exit, NULL, NULL);
