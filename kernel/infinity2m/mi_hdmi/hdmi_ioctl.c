#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_module.h"
#include "mi_hdmi_datatype.h"
#include "hdmi_ioctl.h"
#include "mi_print.h"
#include "mi_hdmi_impl.h"

static DEFINE_MUTEX(mutex);

MI_BOOL MI_HDMI_TryLock(void)
{
    return mutex_trylock(&mutex);
}

void MI_HDMI_Unlock(void)
{
    mutex_unlock(&mutex);
}

static MI_S32 MI_HDMI_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mutex);
    return MI_HDMI_IMPL_Init();
}

static MI_S32 MI_HDMI_IOCTL_DeInit(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mutex);
    return MI_HDMI_IMPL_DeInit();
}

static MI_S32 MI_HDMI_IOCTL_Open(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_HDMI_DeviceId_e eHdmi = *(MI_HDMI_DeviceId_e *)ptr;

    AUTO_LOCK(env, mutex);
    return MI_HDMI_IMPL_Open(eHdmi);
}

static MI_S32 MI_HDMI_IOCTL_Close(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_HDMI_DeviceId_e eHdmi = *(MI_HDMI_DeviceId_e *)ptr;

    AUTO_LOCK(env, mutex);
    return MI_HDMI_IMPL_Close(eHdmi);
}

static MI_S32 MI_HDMI_IOCTL_SetAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_HDMI_SetAttr_t *arg = ptr;
    MI_HDMI_DeviceId_e eHdmi = arg->eHdmi;

    AUTO_LOCK(env, mutex);
    return MI_HDMI_IMPL_SetAttr(eHdmi, &arg->stAttr);
}

static MI_S32 MI_HDMI_IOCTL_GetAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_HDMI_GetAttr_t *arg = ptr;
    MI_HDMI_DeviceId_e eHdmi = arg->eHdmi;
    MI_HDMI_Attr_t stAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_HDMI_IMPL_GetAttr(eHdmi, &stAttr);
    if (s32Ret == MI_SUCCESS)
        arg->stAttr = stAttr;
    return s32Ret;
}

static MI_S32 MI_HDMI_IOCTL_Start(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_HDMI_DeviceId_e eHdmi = *(MI_HDMI_DeviceId_e *)ptr;

    AUTO_LOCK(env, mutex);
    return MI_HDMI_IMPL_Start(eHdmi);
}

static MI_S32 MI_HDMI_IOCTL_Stop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_HDMI_DeviceId_e eHdmi = *(MI_HDMI_DeviceId_e *)ptr;

    AUTO_LOCK(env, mutex);
    return MI_HDMI_IMPL_Stop(eHdmi);
}

static MI_S32 MI_HDMI_IOCTL_SetAvMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_HDMI_SetAvMute_t *arg = ptr;
    MI_HDMI_DeviceId_e eHdmi = arg->eHdmi;
    MI_BOOL bAvMute = arg->bAvMute;

    AUTO_LOCK(env, mutex);
    return MI_HDMI_IMPL_SetAvMute(eHdmi, bAvMute);
}

static MI_S32 MI_HDMI_IOCTL_ForceGetEdid(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_HDMI_ForceGetEdid_t *arg = ptr;
    MI_HDMI_Edid_t stEdidData;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_HDMI_IMPL_ForceGetEdid(arg->eHdmi, &stEdidData);
    if (s32Ret == MI_SUCCESS)
        memcpy(&arg->stEdidData, &stEdidData, sizeof(MI_HDMI_Edid_t));
    return s32Ret;
}

static MI_S32 MI_HDMI_IOCTL_SetInfoFrame(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_HDMI_SetInfoFrame_t *arg = ptr;
    MI_HDMI_DeviceId_e eHdmi = arg->eHdmi;
    MI_HDMI_InfoFrame_t stInfoFrame = arg->stInfoFrame;

    AUTO_LOCK(env, mutex);
    return MI_HDMI_IMPL_SetInfoFrame(eHdmi, &stInfoFrame);
}

static MI_S32 MI_HDMI_IOCTL_GetInfoFrame(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_HDMI_GetInfoFrame_t *arg = ptr;
    MI_HDMI_DeviceId_e eHdmi = arg->eHdmi;
    MI_HDMI_InfoFrameType_e eInfoFrameType = arg->eInfoFrameType;
    MI_HDMI_InfoFrame_t stInfoFrame;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_HDMI_IMPL_GetInfoFrame(eHdmi, eInfoFrameType, &stInfoFrame);
    if (s32Ret == MI_SUCCESS)
        arg->stInfoFrame = stInfoFrame;
    return s32Ret;
}

static MI_S32 MI_HDMI_IOCTL_SetAnaLogDrvCur(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_HDMI_SetAnalogDrvCurrent_t *arg = ptr;
    MI_HDMI_DeviceId_e eHdmi = arg->eHdmi;
    MI_HDMI_AnalogDrvCurrentPd_t stAnalogDrvCurrent = arg->stAnalogDrvCurrent;

    AUTO_LOCK(env, mutex);
    return MI_HDMI_IMPL_SetAnalogDrvCurrent(eHdmi, &stAnalogDrvCurrent);
}

static MI_S32 MI_HDMI_IOCTL_SupportTimimg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_HDMI_IsSupportTiming_t *arg = ptr;
    MI_HDMI_TimingType_e eTiming = arg->eTiming;

    AUTO_LOCK(env, mutex);
    arg->bSupport = MI_HDMI_SupportTimimg(eTiming);
    return MI_SUCCESS;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    MI_HDMI_IOCTL_Init,
    MI_HDMI_IOCTL_DeInit,
    MI_HDMI_IOCTL_Open,
    MI_HDMI_IOCTL_Close,
    MI_HDMI_IOCTL_SetAttr,
    MI_HDMI_IOCTL_GetAttr,
    MI_HDMI_IOCTL_Start,
    MI_HDMI_IOCTL_Stop,
    MI_HDMI_IOCTL_SetAvMute,
    MI_HDMI_IOCTL_ForceGetEdid,
    MI_HDMI_IOCTL_SetInfoFrame,
    MI_HDMI_IOCTL_GetInfoFrame,
    MI_HDMI_IOCTL_SetAnaLogDrvCur,
    MI_HDMI_IOCTL_SupportTimimg,
};

static void mi_hdmi_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

static void mi_hdmi_process_init(MI_COMMON_Client_t *client)
{
    mutex_lock(&mutex);
    MI_HDMI_IMPL_Init();
    mutex_unlock(&mutex);
    MI_COMMON_Print("client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void mi_hdmi_process_exit(MI_COMMON_Client_t *client)
{
    mutex_lock(&mutex);
    MI_HDMI_IMPL_DeInit();
    mutex_unlock(&mutex);
    MI_COMMON_Print("client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
}

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Sigmastar");

MI_MODULE_DECLARE(hdmi, "20220616105508", ioctl_table, ARRAY_SIZE(ioctl_table), mi_hdmi_insmod, mi_hdmi_process_init, mi_hdmi_process_exit);
