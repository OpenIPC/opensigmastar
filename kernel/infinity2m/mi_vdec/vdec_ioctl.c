#include <linux/kernel.h>
#include <linux/delay.h>
#include <linux/mutex.h>
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_vdec_datatype.h"
#include "vdec_ioctl.h"
#include "mi_module.h"
#include "mi_print.h"
#include "mi_vdec_impl.h"

static DEFINE_MUTEX(mutex);

/* a channel call needs the device; the caller's return gives the mutex back */
#define AUTO_LOCK_INITED(env, mutex)     \
    do                                   \
    {                                    \
        AUTO_LOCK(env, mutex);           \
        if (!MI_VDEC_IMPL_IsInited())    \
            return MI_ERR_VDEC_NOT_INIT; \
    } while (0)

/* the error policy behind the channel's attributes, NULL when the caller's structure ends before it */
static MI_VDEC_ErrHandlePolicy_t *_MI_VDEC_IOCTL_ErrHandlePolicy(MI_DEVICE_Context_t *env, MI_U32 u32Cmd, void *ptr)
{
    if (env->eFrom != E_MI_COMMON_CALL_FROM_IOCTL || env->u32Cmd != u32Cmd)
        return NULL;

    return &((MI_VDEC_CreateChnEx_t *)ptr)->stErrHandlePolicy;
}

static MI_S32 MI_VDEC_IOCTL_InitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDEC_InitDev_t *arg = ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VDEC_IMPL_InitDev(&arg->stInitParam);

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_DeInitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VDEC_IMPL_DeInitDev();

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_CreateChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDEC_CreateChn_t *arg = ptr;
    MI_U32 VdecChn = arg->VdecChn;
    MI_VDEC_ChnAttr_t *pstChnAttr = &arg->stChnAttr;

    AUTO_LOCK_INITED(env, mutex);
    DBG_INFO(0x5b, "<%s> eFrom:%d, VdecChn:%d, eCodecType:%d\n", __FUNCTION__, env->eFrom, arg->VdecChn, arg->stChnAttr.eCodecType);
    s32Ret = MI_VDEC_IMPL_CreateChn(VdecChn, pstChnAttr,
                                    _MI_VDEC_IOCTL_ErrHandlePolicy(env, _IOW('i', 2, MI_VDEC_CreateChnEx_t), ptr));

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_DestroyChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U32 VdecChn = *(MI_U32 *)ptr;

    AUTO_LOCK_INITED(env, mutex);
    s32Ret = MI_VDEC_IMPL_DestroyChn(VdecChn);

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_GetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDEC_CreateChn_t *arg = ptr;
    MI_U32 VdecChn = arg->VdecChn;
    MI_VDEC_ChnAttr_t *pstChnAttr = &arg->stChnAttr;

    AUTO_LOCK_INITED(env, mutex);
    s32Ret = MI_VDEC_IMPL_GetChnAttr(VdecChn, pstChnAttr,
                                     _MI_VDEC_IOCTL_ErrHandlePolicy(env, _IOWR('i', 4, MI_VDEC_CreateChnEx_t), ptr));

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_StartChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U32 VdecChn = *(MI_U32 *)ptr;

    AUTO_LOCK_INITED(env, mutex);
    s32Ret = MI_VDEC_IMPL_StartChn(VdecChn);

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_StopChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U32 VdecChn = *(MI_U32 *)ptr;

    AUTO_LOCK_INITED(env, mutex);
    s32Ret = MI_VDEC_IMPL_StopChn(VdecChn);

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_GetChnStat(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDEC_GetChnStat_t *arg = ptr;
    MI_U32 VdecChn = arg->VdecChn;
    MI_VDEC_ChnStat_t *pstChnStat = &arg->stChnStat;

    AUTO_LOCK_INITED(env, mutex);
    s32Ret = MI_VDEC_IMPL_GetChnStat(VdecChn, pstChnStat);

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_FlushChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U32 VdecChn = *(MI_U32 *)ptr;

    AUTO_LOCK_INITED(env, mutex);
    s32Ret = MI_VDEC_IMPL_FlushChn(VdecChn);

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_ResetChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U32 VdecChn = *(MI_U32 *)ptr;

    AUTO_LOCK_INITED(env, mutex);
    s32Ret = MI_VDEC_IMPL_ResetChn(VdecChn);

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_SetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDEC_GetChnParam_t *arg = ptr;
    MI_U32 VdecChn = arg->VdecChn;
    MI_VDEC_ChnParam_t *pstChnParam = &arg->stChnParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VDEC_IMPL_SetChnParam(VdecChn, pstChnParam);

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_GetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDEC_GetChnParam_t *arg = ptr;
    MI_U32 VdecChn = arg->VdecChn;
    MI_VDEC_ChnParam_t *pstChnParam = &arg->stChnParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VDEC_IMPL_GetChnParam(VdecChn, pstChnParam);

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_GetUserData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDEC_GetUserData_t *arg = ptr;
    MI_U32 VdecChn = arg->VdecChn;
    MI_VDEC_UserData_t stUserData;

    stUserData.u32Len = arg->u16DataLen;
    stUserData.pu8Addr = arg->au8UserData;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VDEC_IMPL_GetUserData(VdecChn, &stUserData, arg->s32MilliSec);
    arg->bValid = stUserData.bValid;
    arg->u16DataLen = stUserData.u32Len;

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_SetDisplayMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDEC_GetDisplayMode_t *arg = ptr;
    MI_U32 VdecChn = arg->VdecChn;
    MI_VDEC_DisplayMode_e eDisplayMode = arg->eDisplayMode;

    AUTO_LOCK_INITED(env, mutex);
    s32Ret = MI_VDEC_IMPL_SetDisplayMode(VdecChn, eDisplayMode);

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_GetDisplayMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDEC_GetDisplayMode_t *arg = ptr;
    MI_U32 VdecChn = arg->VdecChn;
    MI_VDEC_DisplayMode_e eDisplayMode = E_MI_VDEC_DISPLAY_MODE_PREVIEW;

    AUTO_LOCK_INITED(env, mutex);
    s32Ret = MI_VDEC_IMPL_GetDisplayMode(VdecChn, &eDisplayMode);
    arg->eDisplayMode = eDisplayMode;

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_SetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDEC_GetOutputPortAttr_t *arg = ptr;
    MI_U32 VdecChn = arg->VdecChn;
    MI_VDEC_OutputPortAttr_t *pstOutputPortAttr = &arg->stOutputPortAttr;

    AUTO_LOCK_INITED(env, mutex);
    s32Ret = MI_VDEC_IMPL_SetOutputPortAttr(VdecChn, pstOutputPortAttr);

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_GetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDEC_GetOutputPortAttr_t *arg = ptr;
    MI_U32 VdecChn = arg->VdecChn;
    MI_VDEC_OutputPortAttr_t *pstOutputPortAttr = &arg->stOutputPortAttr;

    AUTO_LOCK_INITED(env, mutex);
    s32Ret = MI_VDEC_IMPL_GetOutputPortAttr(VdecChn, pstOutputPortAttr);

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_CopyEsbufferFromUser(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDEC_ChnEsBuf_t *arg = ptr;
    MI_U32 VdecChn = arg->VdecChn;
    MI_VDEC_BufConf_t *pstBufConf = &arg->stBufConf;
    MI_VDEC_BufInfo_t stBufInfo;

    AUTO_LOCK_INITED(env, mutex);
    s32Ret = MI_VDEC_IMPL_CopyEsbufferFromUser(VdecChn, pstBufConf, &stBufInfo);
    memcpy(&arg->stBufInfo, &stBufInfo, sizeof(MI_VDEC_BufInfo_t));

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_SetOutputPortLayoutMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDEC_GetOutbufLayoutMode_t *arg = ptr;
    MI_VDEC_OutbufLayoutMode_e eBufTileMode = arg->eBufTileMode;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VDEC_IMPL_SetOutputPortLayoutMode(eBufTileMode);

    return s32Ret;
}

static MI_S32 MI_VDEC_IOCTL_GetOutputPortLayoutMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDEC_GetOutbufLayoutMode_t *arg = ptr;
    MI_VDEC_OutbufLayoutMode_e eBufTileMode = E_MI_VDEC_OUTBUF_LAYOUT_AUTO;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VDEC_IMPL_GetOutputPortLayoutMode(&eBufTileMode);
    arg->eBufTileMode = eBufTileMode;

    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] =
{
    MI_VDEC_IOCTL_InitDev,
    MI_VDEC_IOCTL_DeInitDev,
    MI_VDEC_IOCTL_CreateChn,
    MI_VDEC_IOCTL_DestroyChn,
    MI_VDEC_IOCTL_GetChnAttr,
    MI_VDEC_IOCTL_StartChn,
    MI_VDEC_IOCTL_StopChn,
    MI_VDEC_IOCTL_GetChnStat,
    MI_VDEC_IOCTL_FlushChn,
    MI_VDEC_IOCTL_ResetChn,
    MI_VDEC_IOCTL_SetChnParam,
    MI_VDEC_IOCTL_GetChnParam,
    MI_VDEC_IOCTL_GetUserData,
    MI_VDEC_IOCTL_SetDisplayMode,
    MI_VDEC_IOCTL_GetDisplayMode,
    MI_VDEC_IOCTL_SetOutputPortAttr,
    MI_VDEC_IOCTL_GetOutputPortAttr,
    MI_VDEC_IOCTL_CopyEsbufferFromUser,
    MI_VDEC_IOCTL_SetOutputPortLayoutMode,
    MI_VDEC_IOCTL_GetOutputPortLayoutMode,
};

static void mi_vdec_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
    MI_VDEC_IMPL_Insmod();
}

static void mi_vdec_process_init(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_VDEC_IMPL_Init();
}

static void mi_vdec_process_exit(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_VDEC_IMPL_DeInit();
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("SigmaStar");

MI_MODULE_DECLARE(vdec, ioctl_table, ARRAY_SIZE(ioctl_table), mi_vdec_insmod, mi_vdec_process_init, mi_vdec_process_exit);
