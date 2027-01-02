#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "mi_vif_impl.h"
#include "vif_ioctl.h"
#include "mi_module.h"
#include "mi_print.h"

static DEFINE_MUTEX(mutex);

static MI_S32 MI_VIF_IOCTL_SetDevAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_SetDevAttr_t *pstSetDevAttr = (MI_VIF_SetDevAttr_t *)ptr;
    MI_VIF_DEV u32VifDev = pstSetDevAttr->u32VifDev;
    MI_VIF_DevAttr_t *pstDevAttr = &pstSetDevAttr->stDevAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_SetDevAttr(u32VifDev, pstDevAttr);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_GetDevAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_GetDevAttr_t *pstGetDevAttr = (MI_VIF_GetDevAttr_t *)ptr;
    MI_VIF_DEV u32VifDev = pstGetDevAttr->u32VifDev;
    MI_VIF_DevAttr_t *pstDevAttr = &pstGetDevAttr->stDevAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_GetDevAttr(u32VifDev, pstDevAttr);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_SetDevMclk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_DevMclk_t *pstSetDevMclk = (MI_VIF_DevMclk_t *)ptr;
    MI_VIF_DEV u32VifDev = pstSetDevMclk->u32VifDev;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_SetDevMclk(u32VifDev, pstSetDevMclk->eMclk);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_GetDevMclk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_DevMclk_t *pstSetDevMclk = (MI_VIF_DevMclk_t *)ptr;
    MI_VIF_DEV u32VifDev = pstSetDevMclk->u32VifDev;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_GetDevMclk(u32VifDev, &pstSetDevMclk->eMclk);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_EnableDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_EnableDev_t *pstEnableDev = (MI_VIF_EnableDev_t *)ptr;
    MI_VIF_DEV u32VifDev = pstEnableDev->u32VifDev;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_EnableDev(u32VifDev);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_DisableDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_DisableDev_t *pstDIsableDev = (MI_VIF_DisableDev_t *)ptr;
    MI_VIF_DEV u32VifDev = pstDIsableDev->u32VifDev;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_DisableDev(u32VifDev);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_SetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_ChnCfgAttr_t *pstChnAttr = (MI_VIF_ChnCfgAttr_t *)ptr;
    MI_VIF_DEV u32VifDev = pstChnAttr->u32VifDev;
    MI_VIF_CHN u32VifChn = pstChnAttr->u32VifChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_SetChnAttr(u32VifDev, u32VifChn, &pstChnAttr->stAttr);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_GetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_ChnCfgAttr_t *pstChnAttr = (MI_VIF_ChnCfgAttr_t *)ptr;
    MI_VIF_DEV u32VifDev = pstChnAttr->u32VifDev;
    MI_VIF_CHN u32VifChn = pstChnAttr->u32VifChn;
    MI_VIF_ChnAttr_t *pstAttr = &pstChnAttr->stAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_GetChnAttr(u32VifDev, u32VifChn, pstAttr);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_SetChnPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_SetChnPortAttr_t *pstSetChnPortAttr = (MI_VIF_SetChnPortAttr_t *)ptr;
    MI_VIF_CHN u32VifChn = pstSetChnPortAttr->u32VifChn;
    MI_VIF_PORT u32ChnPort = pstSetChnPortAttr->u32ChnPort;
    MI_VIF_ChnPortAttr_t *pstAttr = &pstSetChnPortAttr->stAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_SetChnPortAttr(u32VifChn, u32ChnPort, pstAttr);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_GetChnPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_GetChnPortAttr_t *pstGetChnPortAttr = (MI_VIF_GetChnPortAttr_t *)ptr;
    MI_VIF_CHN u32VifChn = pstGetChnPortAttr->u32VifChn;
    MI_VIF_PORT u32ChnPort = pstGetChnPortAttr->u32ChnPort;
    MI_VIF_ChnPortAttr_t *pstAttr = &pstGetChnPortAttr->stAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_GetChnPortAttr(u32VifChn, u32ChnPort, pstAttr);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_EnableChnPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_EnableChnPort_t *pstEnableChnPort = (MI_VIF_EnableChnPort_t *)ptr;
    MI_VIF_CHN u32VifChn = pstEnableChnPort->u32VifChn;
    MI_VIF_PORT u32ChnPort = pstEnableChnPort->u32ChnPort;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_EnableChnPort(u32VifChn, u32ChnPort);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_DisableChnPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_DisableChnPort_t *pstDisableChnPort = (MI_VIF_DisableChnPort_t *)ptr;
    MI_VIF_CHN u32VifChn = pstDisableChnPort->u32VifChn;
    MI_VIF_PORT u32ChnPort = pstDisableChnPort->u32ChnPort;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_DisableChnPort(u32VifChn, u32ChnPort);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_Query(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_Query_t *pstQuery = (MI_VIF_Query_t *)ptr;
    MI_VIF_CHN u32VifChn = pstQuery->u32VifChn;
    MI_VIF_PORT u32ChnPort = pstQuery->u32ChnPort;
    MI_VIF_ChnPortStat_t *pstStat = &pstQuery->stStat;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_Query(u32VifChn, u32ChnPort, pstStat);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_SetDev2SnrPadMux(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_Dev2SnrPadMux_t *pstDev2SnrPadMux = (MI_VIF_Dev2SnrPadMux_t *)ptr;
    MI_VIF_Dev2SnrPadMuxCfg_t *pstVifDevMap = pstDev2SnrPadMux->pstVifDevMap;
    MI_U8 u8Length = pstDev2SnrPadMux->u8Length;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_SetDev2SnrPadMux(pstVifDevMap, u8Length);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_GetDevStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_GetDevStatus_t *pstDev2SnrPadMux = (MI_VIF_GetDevStatus_t *)ptr;
    MI_VIF_DevStatus_t *pstVifDevStatus = &pstDev2SnrPadMux->pstVifDevStatus;
    MI_U32 u32Vifdev = pstDev2SnrPadMux->u32Vifdev;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_GetDevStatus(u32Vifdev, pstVifDevStatus);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_CallBackTask_Register(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_InternalCallBackParamCfg_t *pstInternalCBParamcfg = (MI_VIF_InternalCallBackParamCfg_t *)ptr;
    MI_VIF_CHN u32VifChn = pstInternalCBParamcfg->u32VifChn;
    MI_VIF_InternalCallBackParam_t pstInternalCBParam;

    memset(&pstInternalCBParam, 0, sizeof(MI_VIF_InternalCallBackParam_t));
    /* a function of the kernel, not for programs */
    if (env && env->eFrom == E_MI_COMMON_CALL_FROM_IOCTL)
        return MI_ERR_VIF_NOT_SUPPORT;
    AUTO_LOCK(env, mutex);
    CamOsPrintf("MI_VIF_IOCTL_CallBackTask_Register u32VifChn=%d\n", u32VifChn);
    memcpy(&pstInternalCBParam.stCallBackParam, pstInternalCBParamcfg->stCallBackParam, sizeof(MI_VIF_CallBackParam_t));
    s32Ret = MI_VIF_IMPL_CallBackTask_Register(u32VifChn, &pstInternalCBParam);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_CallBackTask_UnRegister(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_InternalCallBackParamCfg_t *pstInternalCBParamcfg = (MI_VIF_InternalCallBackParamCfg_t *)ptr;
    MI_VIF_CHN u32VifChn = pstInternalCBParamcfg->u32VifChn;
    MI_VIF_InternalCallBackParam_t pstInternalCBParam;

    memset(&pstInternalCBParam, 0, sizeof(MI_VIF_InternalCallBackParam_t));
    /* a function of the kernel, not for programs */
    if (env && env->eFrom == E_MI_COMMON_CALL_FROM_IOCTL)
        return MI_ERR_VIF_NOT_SUPPORT;
    AUTO_LOCK(env, mutex);
    memcpy(&pstInternalCBParam.stCallBackParam, pstInternalCBParamcfg->stCallBackParam, sizeof(MI_VIF_CallBackParam_t));
    s32Ret = MI_VIF_IMPL_CallBackTask_UnRegister(u32VifChn, &pstInternalCBParam);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_SetChnPortCusInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_ChnCustInfocfg_t *pstSetChnPortCusInfo = (MI_VIF_ChnCustInfocfg_t *)ptr;
    MI_VIF_CHN u32VifChn = pstSetChnPortCusInfo->u32VifChn;
    MI_VIF_PORT u32ChnPort = pstSetChnPortCusInfo->u32ChnPort;
    MI_VIF_ChnCustInfo_t *pstCusInfo = &pstSetChnPortCusInfo->pstCustInfo;

    s32Ret = MI_VIF_IMPL_SetChnPortCustInfo(u32VifChn, u32ChnPort, pstCusInfo);

    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    MI_VIF_IOCTL_SetDevAttr,
    MI_VIF_IOCTL_GetDevAttr,
    MI_VIF_IOCTL_EnableDev,
    MI_VIF_IOCTL_DisableDev,
    MI_VIF_IOCTL_SetChnPortAttr,
    MI_VIF_IOCTL_GetChnPortAttr,
    MI_VIF_IOCTL_EnableChnPort,
    MI_VIF_IOCTL_DisableChnPort,
    MI_VIF_IOCTL_Query,
    MI_VIF_IOCTL_SetDev2SnrPadMux,
    MI_VIF_IOCTL_GetDevStatus,
    MI_VIF_IOCTL_SetDevMclk,
    MI_VIF_IOCTL_GetDevMclk,
    MI_VIF_IOCTL_SetChnAttr,
    MI_VIF_IOCTL_GetChnAttr,
    MI_VIF_IOCTL_CallBackTask_Register,
    MI_VIF_IOCTL_CallBackTask_UnRegister,
    MI_VIF_IOCTL_SetChnPortCusInfo,
};

#define MI_VIF_IOCTL_NUM (sizeof(ioctl_table) / sizeof(ioctl_table[0]))

static void mi_vif_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

static void mi_vif_process_init(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_VIF_IMPL_Init();
}

static void mi_vif_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_VIF_IMPL_DeInit();
}

MI_MODULE_DECLARE(vif, "20220607095135", ioctl_table, MI_VIF_IOCTL_NUM, mi_vif_insmod, mi_vif_process_init, mi_vif_process_exit, NULL, NULL);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");
