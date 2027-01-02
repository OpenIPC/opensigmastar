#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"
#include "mi_ai_datatype_internal.h"
#include "mi_ai_impl.h"
#include "ai_ioctl.h"
#include "mi_module.h"
#include "mi_print.h"

static DEFINE_MUTEX(mutex);

static MI_S32 MI_AI_IOCTL_SetPubAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetPubAttr_t *pstSetPubAttr = (MI_AI_SetPubAttr_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstSetPubAttr->AiDevId;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetPubAttr(AiDevId, &pstSetPubAttr->stAttr);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetPubAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_GetPubAttr_t *pstGetPubAttr = (MI_AI_GetPubAttr_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstGetPubAttr->AiDevId;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_GetPubAttr(AiDevId, &pstGetPubAttr->stAttr);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_Enable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AUDIO_DEV *pAiDevId = (MI_AUDIO_DEV *)ptr;
    MI_AUDIO_DEV AiDevId   = *pAiDevId;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_Enable(AiDevId);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_Disable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AUDIO_DEV *pAiDevId = (MI_AUDIO_DEV *)ptr;
    MI_AUDIO_DEV AiDevId   = *pAiDevId;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_Disable(AiDevId);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_EnableChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_EnableChn_t *pstEnableChn = (MI_AI_EnableChn_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstEnableChn->AiDevId;
    MI_AI_CHN AiChn = pstEnableChn->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_EnableChn(AiDevId, AiChn);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_DisableChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_DisableChn_t *pstDisableChn = (MI_AI_DisableChn_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstDisableChn->AiDevId;
    MI_AI_CHN AiChn = pstDisableChn->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_DisableChn(AiDevId, AiChn);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetChnParam_t *pstSetChnParam = (MI_AI_SetChnParam_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstSetChnParam->AiDevId;
    MI_AI_CHN AiChn = pstSetChnParam->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetChnParam(AiDevId, AiChn, &pstSetChnParam->stChnParam);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_GetChnParam_t *pstGetChnParam = (MI_AI_GetChnParam_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstGetChnParam->AiDevId;
    MI_AI_CHN AiChn = pstGetChnParam->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_GetChnParam(AiDevId, AiChn, &pstGetChnParam->stChnParam);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_ClrPubAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AUDIO_DEV *pAiDevId = (MI_AUDIO_DEV *)ptr;
    MI_AUDIO_DEV AiDevId   = *pAiDevId;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_ClrPubAttr(AiDevId);

    return s32Ret;
}

static MI_S32 MI_AI_IOCLT_SetVqeVolume(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetVqeVolume_t *pstSetVqeVolume = (MI_AI_SetVqeVolume_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstSetVqeVolume->AiDevId;
    MI_AI_CHN AiChn = pstSetVqeVolume->AiChn;
    MI_S32 s32VolumeDb = pstSetVqeVolume->s32VolumeDb;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetVqeVolume(AiDevId, AiChn, s32VolumeDb);

    return s32Ret;
}

/* The open files: the first sets the module up, the last takes it down. Everything here is under the mutex. */
static int s_clients;
static MI_BOOL s_bInited;

static MI_S32 mi_ai_setup(void)
{
    MI_S32 s32Ret;

    if (s_bInited)
        return MI_SUCCESS;
    s32Ret = _MI_AI_Init();
    /* after a failure the next call tries again */
    s_bInited = s32Ret == MI_SUCCESS;
    return s32Ret;
}

static MI_S32 mi_ai_takedown(void)
{
    if (!s_bInited)
        return MI_SUCCESS;
    s_bInited = FALSE;
    return _MI_AI_DeInit();
}

static MI_S32 MI_AI_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mutex);
    return mi_ai_setup();
}

static MI_S32 MI_AI_IOCTL_DeInit(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mutex);
    /* not while another program uses it */
    return s_clients > 1 ? MI_SUCCESS : mi_ai_takedown();
}

static MI_S32 MI_AI_IOCLT_SetExtAecChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetExtAecChn_t *pstSetExtAecChn = (MI_AI_SetExtAecChn_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstSetExtAecChn->AiDevId;
    MI_AI_CHN AiChn = pstSetExtAecChn->AiChn;
    MI_AI_CHN AiAECSndChn = pstSetExtAecChn->AiAECSndChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetExtAecChn(AiDevId, AiChn, AiAECSndChn);

    return s32Ret;
}

static MI_S32 MI_AI_IOCLT_GetChipDevNum(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_GetChipDevNum_t *pstGetChipDevNum = (MI_AI_GetChipDevNum_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_GetChipDevNum(&pstGetChipDevNum->u8ChipDevNum);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_MuteChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_MuteChn_t *pstMuteChn = (MI_AI_MuteChn_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstMuteChn->AiDevId;
    MI_AI_CHN AiChn = pstMuteChn->AiChn;
    MI_BOOL bMute = pstMuteChn->bMute;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_MuteChn(AiDevId, AiChn, bMute);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_EnableReSmp(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_EnableReSmp_t *pstEnableReSmp = (MI_AI_EnableReSmp_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstEnableReSmp->AiDevId;
    MI_AI_CHN AiChn = pstEnableReSmp->AiChn;
    MI_AUDIO_SampleRate_e eOutSampleRate = pstEnableReSmp->eOutSampleRate;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_EnableReSmp(AiDevId, AiChn, eOutSampleRate);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_DisableReSmp(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_DisableReSmp_t *pstDisableReSmp = (MI_AI_DisableReSmp_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstDisableReSmp->AiDevId;
    MI_AI_CHN AiChn = pstDisableReSmp->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_DisableReSmp(AiDevId, AiChn);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetVqeAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetVqeAttr_t *pstSetVqeAttr = (MI_AI_SetVqeAttr_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstSetVqeAttr->AiDevId;
    MI_AI_CHN AiChn = pstSetVqeAttr->AiChn;
    MI_AUDIO_DEV AoDevId = pstSetVqeAttr->AoDevId;
    MI_AO_CHN AoChn = pstSetVqeAttr->AoChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetVqeAttr(AiDevId, AiChn, AoDevId, AoChn, &pstSetVqeAttr->stVqeConfig);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_EnableVqe(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_EnableVqe_t *pstEnableVqe = (MI_AI_EnableVqe_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstEnableVqe->AiDevId;
    MI_AI_CHN AiChn = pstEnableVqe->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_EnableVqe(AiDevId, AiChn);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_DisableVqe(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_DisableVqe_t *pstDisableVqe = (MI_AI_DisableVqe_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstDisableVqe->AiDevId;
    MI_AI_CHN AiChn = pstDisableVqe->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_DisableVqe(AiDevId, AiChn);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetAencAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetAencAttr_t *pstSetAencAttr = (MI_AI_SetAencAttr_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstSetAencAttr->AiDevId;
    MI_AI_CHN AiChn = pstSetAencAttr->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetAencAttr(AiDevId, AiChn, &pstSetAencAttr->stAencConfig);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_EnableAenc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_EnableAenc_t *pstEnableAenc = (MI_AI_EnableAenc_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstEnableAenc->AiDevId;
    MI_AI_CHN AiChn = pstEnableAenc->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_EnableAenc(AiDevId, AiChn);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_DisableAenc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_DisableAenc_t *pstDisableAenc = (MI_AI_DisableAenc_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstDisableAenc->AiDevId;
    MI_AI_CHN AiChn = pstDisableAenc->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_DisableAenc(AiDevId, AiChn);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetAedAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetAedAttr_t *pstSetAedAttr = (MI_AI_SetAedAttr_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstSetAedAttr->AiDevId;
    MI_AI_CHN AiChn = pstSetAedAttr->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetAedAttr(AiDevId, AiChn, &pstSetAedAttr->stAedConfig);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_EnableAed(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_EnableAed_t *pstEnableAed = (MI_AI_EnableAed_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstEnableAed->AiDevId;
    MI_AI_CHN AiChn = pstEnableAed->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_EnableAed(AiDevId, AiChn);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_DisableAed(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_DisableAed_t *pstDisableAed = (MI_AI_DisableAed_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstDisableAed->AiDevId;
    MI_AI_CHN AiChn = pstDisableAed->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_DisableAed(AiDevId, AiChn);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetSslInitAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetSslInitAttr_t *pstSetSslInitAttr = (MI_AI_SetSslInitAttr_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstSetSslInitAttr->AiDevId;
    MI_AI_CHN AiChn = pstSetSslInitAttr->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetSslInitAttr(AiDevId, AiChn, &pstSetSslInitAttr->stSslInitAttr);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetSslConfigAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetSslConfigAttr_t *pstSetSslConfigAttr = (MI_AI_SetSslConfigAttr_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstSetSslConfigAttr->AiDevId;
    MI_AI_CHN AiChn = pstSetSslConfigAttr->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetSslConfigAttr(AiDevId, AiChn, &pstSetSslConfigAttr->stSslConfigAttr);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_EnableSsl(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_EnableSsl_t *pstEnableSsl = (MI_AI_EnableSsl_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstEnableSsl->AiDevId;
    MI_AI_CHN AiChn = pstEnableSsl->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_EnableSsl(AiDevId, AiChn);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_DisableSsl(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_DisableSsl_t *pstDisableSsl = (MI_AI_DisableSsl_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstDisableSsl->AiDevId;
    MI_AI_CHN AiChn = pstDisableSsl->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_DisableSsl(AiDevId, AiChn);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetBfInitAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetBfInitAttr_t *pstSetBfInitAttr = (MI_AI_SetBfInitAttr_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstSetBfInitAttr->AiDevId;
    MI_AI_CHN AiChn = pstSetBfInitAttr->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetBfInitAttr(AiDevId, AiChn, &pstSetBfInitAttr->stBfInitAttr);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetBfConfigAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetBfConfigAttr_t *pstSetBfConfigAttr = (MI_AI_SetBfConfigAttr_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstSetBfConfigAttr->AiDevId;
    MI_AI_CHN AiChn = pstSetBfConfigAttr->AiChn;
    MI_U8 u8Den = pstSetBfConfigAttr->u8Den;
    MI_U8 u8Num = pstSetBfConfigAttr->u8Num;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetBfConfigAttr(AiDevId, AiChn, &pstSetBfConfigAttr->stBfConfigAttr, u8Den, u8Num);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_EnableBf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_EnableBf_t *pstEnableBf = (MI_AI_EnableBf_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstEnableBf->AiDevId;
    MI_AI_CHN AiChn = pstEnableBf->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_EnableBf(AiDevId, AiChn);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_DisableBf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_DisableBf_t *pstDisableBf = (MI_AI_DisableBf_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstDisableBf->AiDevId;
    MI_AI_CHN AiChn = pstDisableBf->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_DisableBf(AiDevId, AiChn);

    return s32Ret;
}

static MI_S32 MI_AI_IOCLT_SetBfDoa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetBfDoa_t *pstSetBfDoa = (MI_AI_SetBfDoa_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstSetBfDoa->AiDevId;
    MI_AI_CHN AiChn = pstSetBfDoa->AiChn;
    MI_S32 s32BfDoa = pstSetBfDoa->s32BfDoa;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetBfDoa(AiDevId, AiChn, s32BfDoa);

    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    MI_AI_IOCTL_SetPubAttr,
    MI_AI_IOCTL_GetPubAttr,
    MI_AI_IOCTL_Enable,
    MI_AI_IOCTL_Disable,
    MI_AI_IOCTL_EnableChn,
    MI_AI_IOCTL_DisableChn,
    MI_AI_IOCTL_SetChnParam,
    MI_AI_IOCTL_GetChnParam,
    MI_AI_IOCTL_ClrPubAttr,
    MI_AI_IOCLT_SetVqeVolume,
    MI_AI_IOCTL_Init,
    MI_AI_IOCTL_DeInit,
    MI_AI_IOCLT_SetExtAecChn,
    MI_AI_IOCLT_GetChipDevNum,
    MI_AI_IOCTL_MuteChn,
    MI_AI_IOCTL_EnableReSmp,
    MI_AI_IOCTL_DisableReSmp,
    MI_AI_IOCTL_SetVqeAttr,
    MI_AI_IOCTL_EnableVqe,
    MI_AI_IOCTL_DisableVqe,
    MI_AI_IOCTL_SetAencAttr,
    MI_AI_IOCTL_EnableAenc,
    MI_AI_IOCTL_DisableAenc,
    MI_AI_IOCTL_SetAedAttr,
    MI_AI_IOCTL_EnableAed,
    MI_AI_IOCTL_DisableAed,
    MI_AI_IOCTL_SetSslInitAttr,
    MI_AI_IOCTL_SetSslConfigAttr,
    MI_AI_IOCTL_EnableSsl,
    MI_AI_IOCTL_DisableSsl,
    MI_AI_IOCTL_SetBfInitAttr,
    MI_AI_IOCTL_SetBfConfigAttr,
    MI_AI_IOCTL_EnableBf,
    MI_AI_IOCTL_DisableBf,
    MI_AI_IOCLT_SetBfDoa,
};

#define MI_AI_IOCTL_NUM (sizeof(ioctl_table) / sizeof(ioctl_table[0]))

static void mi_ai_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

static void mi_ai_process_init(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    s_clients++;
    mi_ai_setup();
}

static void mi_ai_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    if (!--s_clients)
        mi_ai_takedown();
}

MI_MODULE_DECLARE(ai, "20220607095135", ioctl_table, MI_AI_IOCTL_NUM, mi_ai_insmod, mi_ai_process_init, mi_ai_process_exit, NULL, NULL);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");
