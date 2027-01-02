#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "mi_ao_datatype_internal.h"
#include "mi_ao_impl.h"
#include "ao_ioctl.h"
#include "mi_module.h"
#include "mi_print.h"

static DEFINE_MUTEX(mutex);

#define MI_AO_DEV_NUM (4)
#define MI_AO_CHN_NUM (2)

/* Who opened the device and who switched what on; protected by mutex. */
static unsigned int users;
static void *dev_owner[MI_AO_DEV_NUM];
static void *chn_owner[MI_AO_DEV_NUM][MI_AO_CHN_NUM];
#define KERNEL_OWNER ((void *)&mutex)

static void set_owner(void **owner, MI_DEVICE_Context_t *env)
{
    if (!*owner)
    {
        *owner = env->pstClient ? (void *)env->pstClient : KERNEL_OWNER;
    }
}

static bool owned_by_kernel(void)
{
    int dev;

    for (dev = 0; dev < MI_AO_DEV_NUM; dev++)
    {
        if (dev_owner[dev] == KERNEL_OWNER)
        {
            return true;
        }
    }

    return false;
}

static MI_S32 release_all(void)
{
    memset(dev_owner, 0, sizeof(dev_owner));
    memset(chn_owner, 0, sizeof(chn_owner));
    return _MI_AO_DeInit();
}

/* Switches off what one owner has switched on; a device goes with all its channels. */
static MI_S32 release_owner(void *owner)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Err;
    int dev, chn;

    for (dev = 0; dev < MI_AO_DEV_NUM; dev++)
    {
        for (chn = 0; chn < MI_AO_CHN_NUM; chn++)
        {
            if (chn_owner[dev][chn] && (chn_owner[dev][chn] == owner || dev_owner[dev] == owner))
            {
                s32Err = MI_AO_IMPL_DisableChn(dev, chn);
                if (MI_SUCCESS != s32Err)
                {
                    s32Ret = s32Err;
                }
                chn_owner[dev][chn] = NULL;
            }
        }

        if (dev_owner[dev] == owner)
        {
            s32Err = MI_AO_IMPL_Disable(dev);
            if (MI_SUCCESS != s32Err)
            {
                s32Ret = s32Err;
            }
            dev_owner[dev] = NULL;
        }
    }

    return s32Ret;
}

static bool has_other_users(MI_DEVICE_Context_t *env)
{
    return users > (env->pstClient ? 1 : 0) || (env->pstClient && owned_by_kernel());
}

static MI_S32 MI_AO_IOCTL_SetPubAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_SetPubAttr_t *pstSetPubAttr = (MI_AO_SetPubAttr_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstSetPubAttr->AoDevId;
    MI_AUDIO_Attr_t *pstAttr = &pstSetPubAttr->stPubAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_SetPubAttr(AoDevId, pstAttr);
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_GetPubAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_GetPubAttr_t *pstGetPubattr = (MI_AO_GetPubAttr_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstGetPubattr->AoDevId;
    MI_AUDIO_Attr_t stAttr;

    memset(&stAttr, 0, sizeof(MI_AUDIO_Attr_t));
    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_GetPubAttr(AoDevId, &stAttr);
    memcpy(&pstGetPubattr->stPubAttr, &stAttr, sizeof(MI_AUDIO_Attr_t));
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_Enable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AUDIO_DEV AoDevId = *(MI_AUDIO_DEV *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_Enable(AoDevId);
    if (MI_SUCCESS == s32Ret)
    {
        set_owner(&dev_owner[AoDevId], env);
    }
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_Disable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AUDIO_DEV AoDevId = *(MI_AUDIO_DEV *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_Disable(AoDevId);
    if (MI_SUCCESS == s32Ret)
    {
        dev_owner[AoDevId] = NULL;
    }
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_EnableChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_EnableChn_t *pstEnableChn = (MI_AO_EnableChn_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstEnableChn->AoDevId;
    MI_AO_CHN AoChn = pstEnableChn->AoChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_EnableChn(AoDevId, AoChn);
    if (MI_SUCCESS == s32Ret)
    {
        set_owner(&chn_owner[AoDevId][AoChn], env);
    }
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_DisableChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_DisableChn_t *pstDisableChn = (MI_AO_DisableChn_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstDisableChn->AoDevId;
    MI_AO_CHN AoChn = pstDisableChn->AoChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_DisableChn(AoDevId, AoChn);
    if (MI_SUCCESS == s32Ret)
    {
        chn_owner[AoDevId][AoChn] = NULL;
    }
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_PauseChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_PauseChn_t *pstPauseChn = (MI_AO_PauseChn_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstPauseChn->AoDevId;
    MI_AO_CHN AoChn = pstPauseChn->AoChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_PauseChn(AoDevId, AoChn);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_ResumeChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_ResumeChn_t *pstResumeChn = (MI_AO_ResumeChn_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstResumeChn->AoDevId;
    MI_AO_CHN AoChn = pstResumeChn->AoChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_ResumeChn(AoDevId, AoChn);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_ClearChnBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_ClearChnBuf_t *pstClearChnBuf = (MI_AO_ClearChnBuf_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstClearChnBuf->AoDevId;
    MI_AO_CHN AoChn = pstClearChnBuf->AoChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_ClearChnBuf(AoDevId, AoChn);
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_QueryChnStat(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_QueryChnStat_t *pstQueryChnStat = (MI_AO_QueryChnStat_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstQueryChnStat->AoDevId;
    MI_AO_CHN AoChn = pstQueryChnStat->AoChn;
    MI_AO_ChnState_t stStatus;

    memset(&stStatus, 0, sizeof(MI_AO_ChnState_t));
    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_QueryChnStat(AoDevId, AoChn, &stStatus);
    memcpy(&pstQueryChnStat->stStatus, &stStatus, sizeof(MI_AO_ChnState_t));
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_SetVolume(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_SetVolume_t *pstSetVolume = (MI_AO_SetVolume_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstSetVolume->AoDevId;
    MI_S32 s32VolumeDb = pstSetVolume->s32VolumeDb;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_SetVolume(AoDevId, s32VolumeDb);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_GetVolume(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_GetVolume_t *pstGetVolume = (MI_AO_GetVolume_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstGetVolume->AoDevId;
    MI_S32 s32VolumeDb   = 0;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_GetVolume(AoDevId, &s32VolumeDb);
    pstGetVolume->s32VolumeDb = s32VolumeDb;
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_SetMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_SetMute_t *pstSetMute = (MI_AO_SetMute_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstSetMute->AoDevId;
    MI_BOOL bEnable = pstSetMute->bEnable;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_SetMute(AoDevId, bEnable);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_GetMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_GetMute_t *pstGetMute = (MI_AO_GetMute_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstGetMute->AoDevId;
    MI_BOOL bEnable      = FALSE;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_GetMute(AoDevId, &bEnable);
    pstGetMute->bEnable = bEnable;
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_ClrPubAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AUDIO_DEV AoDevId = *(MI_AUDIO_DEV *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_ClrPubAttr(AoDevId);
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_UpdateQueueStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_QueueStatus_t *pstQueueStatus = (MI_AO_QueueStatus_t *)ptr;
    _MI_AO_IMPL_QueueInfo_t stImplQueueStatus;
    MI_AUDIO_DEV AoDevId = pstQueueStatus->AoDevId;
    MI_AO_CHN AoChn = pstQueueStatus->AoChn;

    stImplQueueStatus.u64GetTotalSize = pstQueueStatus->u64GetTotalSize;
    stImplQueueStatus.s32Max = pstQueueStatus->s32Max;
    stImplQueueStatus.s32Size = pstQueueStatus->s32Size;
    stImplQueueStatus.u64RunTime = pstQueueStatus->u64RunTime;
    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_UpdateQueueStatus(AoDevId, AoChn, &stImplQueueStatus);
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_GetAoStartPts(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_AoStartPts_t *pstAoPts = (MI_AO_AoStartPts_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstAoPts->AoDevId;
    MI_U64 *pu64StartPts = pstAoPts->pu64StartPts;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_GetAoStartPts(AoDevId, pu64StartPts);
    return s32Ret;
}

MI_S32 MI_AO_IOCTL_ReadAoData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_AoData_t *pstAoData = (MI_AO_AoData_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstAoData->AoDevId;
    MI_U8 *pu8Buff = pstAoData->pu8Buff;
    MI_U32 u32Count = pstAoData->u32Count;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_ReadAoData(AoDevId, pu8Buff, u32Count);
    return s32Ret;
}

MI_S32 MI_AO_IOCTL_LseekAoData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_AoLseek_t *pstAoLseek = (MI_AO_AoLseek_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstAoLseek->AoDevId;
    MI_S64 s64Offset = pstAoLseek->s64Offset;
    MI_S32 s32Origin = pstAoLseek->s32Origin;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_LseekAoData(AoDevId, s64Offset, s32Origin);
    return s32Ret;
}

MI_S32 MI_AO_IOCTL_SendFrame(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_SendFrame_t *pstAoSendFrame = (MI_AO_SendFrame_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstAoSendFrame->AoDevId;
    MI_AI_CHN AoChn = pstAoSendFrame->AoChn;
    MI_AUDIO_Frame_t stData;

    memset(&stData, 0, sizeof(MI_AUDIO_Frame_t));
    memcpy(&stData, &pstAoSendFrame->stData, sizeof(MI_AUDIO_Frame_t));
    if (env->pstClient && (MI_U32)stData.apVirAddr[0] >= PAGE_OFFSET)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_SendFrame(AoDevId, AoChn, &stData);
    return s32Ret;
}

MI_S32 MI_AO_IOCTL_DeInit(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mutex);
    if (has_other_users(env))
    {
        return release_owner(env->pstClient ? (void *)env->pstClient : KERNEL_OWNER);
    }

    return release_all();
}

MI_S32 MI_AO_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mutex);
    if (has_other_users(env))
    {
        return MI_SUCCESS;
    }

    /* The setup clears the state, nothing may run then. */
    if (MI_SUCCESS != release_owner(env->pstClient ? (void *)env->pstClient : KERNEL_OWNER))
    {
        return MI_AO_ERR_BUSY;
    }

    return _MI_AO_Init();
}

static MI_S32 MI_AO_IOCTL_SetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_SetChnParam_t *pstSetChnParam = (MI_AO_SetChnParam_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstSetChnParam->AoDevId;
    MI_AO_CHN AoChn = pstSetChnParam->AoChn;
    MI_AO_ChnParam_t *pstChnParam = &pstSetChnParam->stChnParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_SetChnParam(AoDevId, AoChn, pstChnParam);
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_GetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_GetChnParam_t *pstGetChnParam = (MI_AO_GetChnParam_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstGetChnParam->AoDevId;
    MI_AO_CHN AoChn = pstGetChnParam->AoChn;
    MI_AO_ChnParam_t *pstChnParam = &pstGetChnParam->stChnParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_GetChnParam(AoDevId, AoChn, pstChnParam);
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_SetSrcGain(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_SetSrcGain_t *pstSetSrcGain = (MI_AO_SetSrcGain_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstSetSrcGain->AoDevId;
    MI_S32 s32VolumeDb = pstSetSrcGain->s32VolumeDb;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_SetSrcGain(AoDevId, s32VolumeDb);
    return s32Ret;
}

static MI_S32 MI_AO_IOCLT_GetChipDevNum(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_GetChipDevNum_t *pstGetChipDevNum = (MI_AO_GetChipDevNum_t *)ptr;
    MI_U8 *pu8ChipDevNum = &pstGetChipDevNum->u8ChipDevNum;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_GetChipDevNum(pu8ChipDevNum);
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_EnableReSmp(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_EnableReSmp_t *pstEnableReSmp = (MI_AO_EnableReSmp_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstEnableReSmp->AoDevId;
    MI_AO_CHN AoChn = pstEnableReSmp->AoChn;
    MI_AUDIO_SampleRate_e eInSampleRate = pstEnableReSmp->eInSampleRate;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_EnableReSmp(AoDevId, AoChn, eInSampleRate);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_DisableReSmp(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_DisableReSmp_t *pstDisableReSmp = (MI_AO_DisableReSmp_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstDisableReSmp->AoDevId;
    MI_AO_CHN AoChn = pstDisableReSmp->AoChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_DisableReSmp(AoDevId, AoChn);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_SetVqeAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_SetVqeAttr_t *pstSetVqeAttr = (MI_AO_SetVqeAttr_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstSetVqeAttr->AoDevId;
    MI_AO_CHN AoChn = pstSetVqeAttr->AoChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_SetVqeAttr(AoDevId, AoChn, &pstSetVqeAttr->stVqeConfig);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_EnableVqe(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_EnableVqe_t *pstEnableVqe = (MI_AO_EnableVqe_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstEnableVqe->AoDevId;
    MI_AO_CHN AoChn = pstEnableVqe->AoChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_EnableVqe(AoDevId, AoChn);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_DisableVqe(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_DisableVqe_t *pstDisableVqe = (MI_AO_DisableVqe_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstDisableVqe->AoDevId;
    MI_AO_CHN AoChn = pstDisableVqe->AoChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_DisableVqe(AoDevId, AoChn);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_SetAdecAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_SetAdecAttr_t *pstSetAdecAttr = (MI_AO_SetAdecAttr_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstSetAdecAttr->AoDevId;
    MI_AO_CHN AoChn = pstSetAdecAttr->AoChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_SetAdecAttr(AoDevId, AoChn, &pstSetAdecAttr->stAdecConfig);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_EnableAdec(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_EnableAdec_t *pstEnableAdec = (MI_AO_EnableAdec_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstEnableAdec->AoDevId;
    MI_AO_CHN AoChn = pstEnableAdec->AoChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_EnableAdec(AoDevId, AoChn);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_DisableAdec(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_DisableAdec_t *pstDisableAdec = (MI_AO_DisableAdec_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstDisableAdec->AoDevId;
    MI_AO_CHN AoChn = pstDisableAdec->AoChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_DisableAdec(AoDevId, AoChn);

    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    MI_AO_IOCTL_SetPubAttr,
    MI_AO_IOCTL_GetPubAttr,
    MI_AO_IOCTL_Enable,
    MI_AO_IOCTL_Disable,
    MI_AO_IOCTL_EnableChn,
    MI_AO_IOCTL_DisableChn,
    MI_AO_IOCTL_SendFrame,
    MI_AO_IOCTL_PauseChn,
    MI_AO_IOCTL_ResumeChn,
    MI_AO_IOCTL_ClearChnBuf,
    MI_AO_IOCTL_QueryChnStat,
    MI_AO_IOCTL_SetVolume,
    MI_AO_IOCTL_GetVolume,
    MI_AO_IOCTL_SetMute,
    MI_AO_IOCTL_GetMute,
    MI_AO_IOCTL_ClrPubAttr,
    MI_AO_IOCTL_UpdateQueueStatus,
    MI_AO_IOCTL_GetAoStartPts,
    MI_AO_IOCTL_ReadAoData,
    MI_AO_IOCTL_LseekAoData,
    MI_AO_IOCTL_Init,
    MI_AO_IOCTL_DeInit,
    MI_AO_IOCTL_SetChnParam,
    MI_AO_IOCTL_GetChnParam,
    MI_AO_IOCTL_SetSrcGain,
    MI_AO_IOCLT_GetChipDevNum,
    MI_AO_IOCTL_EnableReSmp,
    MI_AO_IOCTL_DisableReSmp,
    MI_AO_IOCTL_SetVqeAttr,
    MI_AO_IOCTL_EnableVqe,
    MI_AO_IOCTL_DisableVqe,
    MI_AO_IOCTL_SetAdecAttr,
    MI_AO_IOCTL_EnableAdec,
    MI_AO_IOCTL_DisableAdec,
};

#define MI_AO_IOCTL_NUM (sizeof(ioctl_table) / sizeof(ioctl_table[0]))

static void mi_ao_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
    _MI_AO_InitLock();
}

static void mi_ao_process_init(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);

    mutex_lock(&mutex);
    if (0 == users++ && !owned_by_kernel())
    {
        _MI_AO_Init();
    }
    mutex_unlock(&mutex);
}

static void mi_ao_process_exit(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);

    mutex_lock(&mutex);
    if (0 == --users && !owned_by_kernel())
    {
        release_all();
    }
    else
    {
        release_owner(client);
    }
    mutex_unlock(&mutex);
}

MI_MODULE_DECLARE(ao, "20200312151906", ioctl_table, MI_AO_IOCTL_NUM, mi_ao_insmod, mi_ao_process_init, mi_ao_process_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");
