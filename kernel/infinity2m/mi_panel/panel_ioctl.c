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
    MI_PANEL_LinkType_e eLinkType = *(MI_PANEL_LinkType_e *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_Init(eLinkType);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_DeInit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_DeInit();
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetIndex(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_INDEX_e eIndex = *(MI_PANEL_INDEX_e *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetIndex(eIndex);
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
    MI_PANEL_PowerConfig_t *pstPowerCfg = &arg->stPowerCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetPowerOn(pstPowerCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_GetPowerOn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_GetPowerOn_t *arg = ptr;
    MI_PANEL_PowerConfig_t *pstPowerCfg = &arg->stPowerCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_GetPowerOn(pstPowerCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetBackLight(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetBackLight_t *arg = ptr;
    MI_PANEL_BackLightConfig_t *pstBackLightCfg = &arg->stBackLightCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetBackLight(pstBackLightCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_GetBackLight(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_GetBackLight_t *arg = ptr;
    MI_PANEL_BackLightConfig_t *pstBackLightCfg = &arg->stBackLightCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_GetBackLight(pstBackLightCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetBackLightLevel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetBackLightLevel_t *arg = ptr;
    MI_PANEL_BackLightConfig_t *pstBackLightCfg = &arg->stBackLightCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetBackLightLevel(pstBackLightCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_GetBackLightLevel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_GetBackLightLevel_t *arg = ptr;
    MI_PANEL_BackLightConfig_t *pstBackLightCfg = &arg->stBackLightCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_GetBackLightLevel(pstBackLightCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetSscConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetSscConfig_t *arg = ptr;
    MI_PANEL_SscConfig_t *pstSscCfg = &arg->stSscCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetSscConfig(pstSscCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetMipiDsiConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetMipiDsiConfig_t *arg = ptr;
    MI_PANEL_MipiDsiConfig_t *pstMipiDsiCfg = &arg->stMipiDsiCfg;

    /* The libraries of 2022 end before the polarity. */
    if (env->eFrom == E_MI_COMMON_CALL_FROM_IOCTL && env->u32Cmd == MI_PANEL_SET_MIPI_DSI_CONFIG_SHORT)
    {
        pstMipiDsiCfg->u8PolCh0 = 0;
        pstMipiDsiCfg->u8PolCh1 = 0;
        pstMipiDsiCfg->u8PolCh2 = 0;
        pstMipiDsiCfg->u8PolCh3 = 0;
        pstMipiDsiCfg->u8PolCh4 = 0;
        pstMipiDsiCfg->ePacketType = E_MI_PNL_MIPI_DSI_PACKET_TYPE_DCS;
    }
    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetMipiDsiConfig(pstMipiDsiCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetTimingConifg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetTimingConfig_t *arg = ptr;
    MI_PANEL_TimingConfig_t *pstTimingCfg = &arg->stTimingCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetTimingConfig(pstTimingCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetDrvCurrentConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetDrvCurrentConfig_t *arg = ptr;
    MI_PANEL_DrvCurrentConfig_t *pstDrvCurrentCfg = &arg->stDrvCurrentCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetDrvCurrentConfig(pstDrvCurrentCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetOutputPattern(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetOutputPattern_t *arg = ptr;
    MI_PANEL_TestPatternConfig_t *pstTestPatternCfg = &arg->stTestPatternCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetOutputPattern(pstTestPatternCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetParamConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetParamConfig_t *arg = ptr;
    MI_PANEL_ParamConfig_t *pstParamCfg = &arg->stParamCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetPanelParam(pstParamCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetGpioConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetGpioConfig_t *arg = ptr;
    MI_PANEL_GpioConfig_t *pstGpioCfg = &arg->stGpioCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_GPIO_Init(pstGpioCfg);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetGpioStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetGpioStatus_t *arg = ptr;
    MI_U16 u16GpioNum = arg->u16GpioNum;
    MI_BOOL bValue = arg->bValue;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetGpioStatus(u16GpioNum, bValue);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_SetCmd(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_SetCmd_t *arg = ptr;
    MI_U32 u32Value = arg->u32Value;
    MI_U8 u8Bits = arg->u8Bits;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_SetCmd(u32Value, u8Bits);
    return s32Ret;
}

static MI_S32 MI_PANEL_IOCTL_PwmInit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_PANEL_PwmConfig_t *arg = ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_PANEL_IMPL_PwmInit(arg->u16PwmPinIndex, arg->u16PwmMode);
    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    MI_PANEL_IOCTL_Init,
    MI_PANEL_IOCTL_DeInit,
    MI_PANEL_IOCTL_SetIndex,
    MI_PANEL_IOCTL_GetTotalNum,
    MI_PANEL_IOCTL_SetPowerOn,
    MI_PANEL_IOCTL_GetPowerOn,
    MI_PANEL_IOCTL_SetBackLight,
    MI_PANEL_IOCTL_GetBackLight,
    MI_PANEL_IOCTL_SetBackLightLevel,
    MI_PANEL_IOCTL_GetBackLightLevel,
    MI_PANEL_IOCTL_SetSscConfig,
    MI_PANEL_IOCTL_SetMipiDsiConfig,
    MI_PANEL_IOCTL_SetTimingConifg,
    MI_PANEL_IOCTL_SetDrvCurrentConfig,
    MI_PANEL_IOCTL_SetOutputPattern,
    MI_PANEL_IOCTL_SetParamConfig,
    MI_PANEL_IOCTL_SetGpioConfig,
    MI_PANEL_IOCTL_SetGpioStatus,
    MI_PANEL_IOCTL_SetCmd,
    MI_PANEL_IOCTL_PwmInit,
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
    mutex_lock(&mutex);
    MI_PANEL_IMPL_UsersGone();
    mutex_unlock(&mutex);
}

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Sigmastar");

MI_MODULE_DECLARE(panel, "20200312152017", ioctl_table, ARRAY_SIZE(ioctl_table), mi_panel_insmod, mi_panel_process_init, mi_panel_process_exit);
