#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_divp_datatype.h"
#include "mi_divp_impl.h"
#include "divp_ioctl.h"
#include "mi_module.h"
#include "mi_print.h"
#include "mi_sys_debug.h"

static DEFINE_MUTEX(mutex);

static MI_S32 MI_DIVP_IOCTL_CreateChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DIVP_ChnAttrParams_t *arg = (MI_DIVP_ChnAttrParams_t *)ptr;
    MI_DIVP_CHN DivpChn = arg->DivpChn;
    MI_DIVP_ChnAttr_t *pstAttr = &arg->stChnAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(70, "module name:%s, eFrom:%d\n", env->strModuleName, env->eFrom);
    s32Ret = MI_IMPL_DIVP_CreateChn(DivpChn, pstAttr);

    return s32Ret;
}

static MI_S32 MI_DIVP_IOCTL_DestroyChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DIVP_CHN DivpChn = *(MI_DIVP_CHN *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_IMPL_DIVP_DestroyChn(DivpChn);

    return s32Ret;
}

static MI_S32 MI_DIVP_IOCTL_SetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DIVP_ChnAttrParams_t *arg = (MI_DIVP_ChnAttrParams_t *)ptr;
    MI_DIVP_CHN DivpChn = arg->DivpChn;
    MI_DIVP_ChnAttr_t stAttr;

    memset(&stAttr, 0, sizeof(stAttr));
    memcpy(&stAttr, &arg->stChnAttr, sizeof(stAttr));

    AUTO_LOCK(env, mutex);
    s32Ret = MI_IMPL_DIVP_SetChnAttr(DivpChn, &stAttr);

    return s32Ret;
}

static MI_S32 MI_DIVP_IOCTL_GetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DIVP_ChnAttrParams_t *arg = (MI_DIVP_ChnAttrParams_t *)ptr;
    MI_DIVP_CHN DivpChn = arg->DivpChn;
    MI_DIVP_ChnAttr_t stAttr;

    memset(&stAttr, 0, sizeof(stAttr));

    AUTO_LOCK(env, mutex);
    s32Ret = MI_IMPL_DIVP_GetChnAttr(DivpChn, &stAttr);
    memcpy(&arg->stChnAttr, &stAttr, sizeof(stAttr));

    return s32Ret;
}

static MI_S32 MI_DIVP_IOCTL_StartChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DIVP_CHN DivpChn = *(MI_DIVP_CHN *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_IMPL_DIVP_StartChn(DivpChn);

    return s32Ret;
}

static MI_S32 MI_DIVP_IOCTL_StopChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DIVP_CHN DivpChn = *(MI_DIVP_CHN *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_IMPL_DIVP_StopChn(DivpChn);

    return s32Ret;
}

static MI_S32 MI_DIVP_IOCTL_SetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DIVP_OutputPortAttrParams_t *arg = (MI_DIVP_OutputPortAttrParams_t *)ptr;
    MI_DIVP_CHN DivpChn = arg->DivpChn;
    MI_DIVP_OutputPortAttr_t *pstOutputPortAttr = &arg->stOutputPortAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_IMPL_DIVP_SetOutputPortAttr(DivpChn, pstOutputPortAttr);

    return s32Ret;
}

static MI_S32 MI_DIVP_IOCTL_GetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DIVP_OutputPortAttrParams_t *arg = (MI_DIVP_OutputPortAttrParams_t *)ptr;
    MI_DIVP_CHN DivpChn = arg->DivpChn;
    MI_DIVP_OutputPortAttr_t stOutputPortAttr;

    memset(&stOutputPortAttr, 0, sizeof(stOutputPortAttr));

    AUTO_LOCK(env, mutex);
    s32Ret = MI_IMPL_DIVP_GetOutputPortAttr(DivpChn, &stOutputPortAttr);
    memcpy(&arg->stOutputPortAttr, &stOutputPortAttr, sizeof(stOutputPortAttr));

    return s32Ret;
}

static MI_S32 MI_DIVP_IOCTL_RefreshChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DIVP_CHN DivpChn = *(MI_DIVP_CHN *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_IMPL_DIVP_RefreshChn(DivpChn);

    return s32Ret;
}

static MI_S32 MI_DIVP_IOCTL_StretchBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DIVP_DirectBufParams_t *arg = (MI_DIVP_DirectBufParams_t *)ptr;
    MI_DIVP_DirectBuf_t stSrcBuf;
    MI_DIVP_DirectBuf_t stDstBuf;
    MI_SYS_WindowRect_t stSrcCrop;

    memset(&stSrcBuf, 0, sizeof(stSrcBuf));
    memset(&stDstBuf, 0, sizeof(stDstBuf));
    memset(&stSrcCrop, 0, sizeof(stSrcCrop));
    memcpy(&stSrcBuf, &arg->stSrcBuf, sizeof(stSrcBuf));
    memcpy(&stDstBuf, &arg->stDstBuf, sizeof(stDstBuf));
    memcpy(&stSrcCrop, &arg->stSrcCrop, sizeof(stSrcCrop));

    AUTO_LOCK(env, mutex);
    s32Ret = MI_IMPL_DIVP_StretchBuf(&stSrcBuf, &stSrcCrop, &stDstBuf);

    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    MI_DIVP_IOCTL_CreateChn,
    MI_DIVP_IOCTL_DestroyChn,
    MI_DIVP_IOCTL_SetChnAttr,
    MI_DIVP_IOCTL_GetChnAttr,
    MI_DIVP_IOCTL_StartChn,
    MI_DIVP_IOCTL_StopChn,
    MI_DIVP_IOCTL_SetOutputPortAttr,
    MI_DIVP_IOCTL_GetOutputPortAttr,
    MI_DIVP_IOCTL_RefreshChn,
    MI_DIVP_IOCTL_StretchBuf,
};

#define MI_DIVP_IOCTL_NUM (sizeof(ioctl_table) / sizeof(ioctl_table[0]))

static CamOsTsem_t mi_divp_process_connect;

static void mi_divp_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
    CamOsTsemInit(&mi_divp_process_connect, 1);
}

static void mi_divp_process_init(MI_COMMON_Client_t *client)
{
    CamOsTsemDown(&mi_divp_process_connect);
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    mi_divp_Init();
    CamOsTsemUp(&mi_divp_process_connect);
}

static void mi_divp_process_exit(MI_COMMON_Client_t *client)
{
    CamOsTsemDown(&mi_divp_process_connect);
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    mi_divp_DeInit();
    CamOsTsemUp(&mi_divp_process_connect);
}

MI_MODULE_DECLARE(divp, "20220607095139", ioctl_table, MI_DIVP_IOCTL_NUM, mi_divp_insmod, mi_divp_process_init, mi_divp_process_exit, NULL, NULL);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("colin.hu <colin.hu@sigmastar.com.cn>");
