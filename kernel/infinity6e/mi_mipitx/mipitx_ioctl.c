#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_module.h"
#include "mi_sys_datatype.h"
#include "mi_mipitx_datatype.h"
#include "mipitx_ioctl.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "mi_mipitx_impl.h"

static DEFINE_MUTEX(mutex);

MI_S32 MI_MipiTx_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_Mipitx_ChannelAttr_t *pstChnAttr = (MI_Mipitx_ChannelAttr_t *)ptr;
    MI_U32 u32Chnid = pstChnAttr->u32Chnid;
    MI_MipiTx_ChannelAttr_t *pstMipitxChnAttr = &pstChnAttr->stChnAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(36, "<%s> Ch: %d.\n", __func__, u32Chnid);
    s32Ret = MI_MipiTx_IMPL_CreateChannel(u32Chnid, pstMipitxChnAttr);
    return s32Ret;
}

MI_S32 MI_MipiTx_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Chnid = *(MI_U32 *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(47, "<%s> Ch: %d.\n", __func__, u32Chnid);
    s32Ret = MI_MipiTx_IMPL_DestroyChannel(u32Chnid);
    return s32Ret;
}

MI_S32 MI_MipiTx_IOCTL_GetChannelAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_Mipitx_ChannelAttr_t *pstChnAttr = (MI_Mipitx_ChannelAttr_t *)ptr;
    MI_U32 u32Chnid = pstChnAttr->u32Chnid;
    MI_MipiTx_ChannelAttr_t *pstMipitxChnAttr = &pstChnAttr->stChnAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(60, "<%s> Ch: %d.\n", __func__, u32Chnid);
    s32Ret = MI_MipiTx_IMPL_GetChannelAttr(u32Chnid, pstMipitxChnAttr);
    return s32Ret;
}

MI_S32 MI_MipiTx_IOCTL_StartChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Chnid = *(MI_U32 *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(72, "<%s> Ch: %d.\n", __func__, u32Chnid);
    s32Ret = MI_MipiTx_IMPL_StartChannel(u32Chnid);
    return s32Ret;
}

MI_S32 MI_MipiTx_IOCTL_StopChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Chnid = *(MI_U32 *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(84, "<%s> Ch: %d.\n", __func__, u32Chnid);
    s32Ret = MI_MipiTx_IMPL_StopChannel(u32Chnid);
    return s32Ret;
}

MI_S32 MI_MipiTx_IOCTL_SetTimingConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_Mipitx_TimingConfig_t *pstTiming = (MI_Mipitx_TimingConfig_t *)ptr;
    MI_U32 u32Chnid = pstTiming->u32Chnid;
    MI_MipiTx_TimingConfig_t *pstMipitxTiming = &pstTiming->stMipitxTiming;

    AUTO_LOCK(env, mutex);
    DBG_INFO(97, "<%s> Ch: %d.\n", __func__, u32Chnid);
    s32Ret = MI_MipiTx_IMPL_SetTimingConfig(u32Chnid, pstMipitxTiming);
    return s32Ret;
}

MI_S32 MI_MipiTx_IOCTL_GetTimingConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_Mipitx_TimingConfig_t *pstTiming = (MI_Mipitx_TimingConfig_t *)ptr;
    MI_U32 u32Chnid = pstTiming->u32Chnid;
    MI_MipiTx_TimingConfig_t *pstMipitxTiming = &pstTiming->stMipitxTiming;

    AUTO_LOCK(env, mutex);
    DBG_INFO(111, "<%s> Ch: %d.\n", __func__, u32Chnid);
    s32Ret = MI_MipiTx_IMPL_GetTimingConfig(u32Chnid, pstMipitxTiming);
    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    MI_MipiTx_IOCTL_CreateChannel,
    MI_MipiTx_IOCTL_DestroyChannel,
    MI_MipiTx_IOCTL_GetChannelAttr,
    MI_MipiTx_IOCTL_StartChannel,
    MI_MipiTx_IOCTL_StopChannel,
    MI_MipiTx_IOCTL_SetTimingConfig,
    MI_MipiTx_IOCTL_GetTimingConfig,
};

static void mi_MipiTx_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

static void mi_MipiTx_process_init(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_MipiTx_IMPL_Init();
}

static void mi_MipiTx_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_MipiTx_IMPL_DeInit();
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");

MI_MODULE_DECLARE(mipitx, "20220607095135", ioctl_table, ARRAY_SIZE(ioctl_table), mi_MipiTx_insmod, mi_MipiTx_process_init, mi_MipiTx_process_exit, NULL, NULL);
