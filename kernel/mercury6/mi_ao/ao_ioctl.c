#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "ao_ioctl.h"
#include "mi_print.h"
#include "mi_ao_datatype_internal.h"
#include "mi_ao_impl.h"

#define AUTO_LOCK(env, mutex)                \
    do                                       \
    {                                        \
        MI_DEVICE_Context_t *_env = env;     \
        CamOsMutexLock(&mutex);              \
        _env->pstMutex = &mutex;             \
    } while (0)

static CamOsMutex_t mutex;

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
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_Disable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AUDIO_DEV AoDevId = *(MI_AUDIO_DEV *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_Disable(AoDevId);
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
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_PauseDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_PauseDev_t *pstPauseDev = (MI_AO_PauseDev_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstPauseDev->AoDevId;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_PauseDev(AoDevId);
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_ResumeDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_ResumeDev_t *pstResumeDev = (MI_AO_ResumeDev_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstResumeDev->AoDevId;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_ResumeDev(AoDevId);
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
    MI_AO_CHN AoChn = pstSetVolume->AoChn;
    MI_S32 s32VolumeDb = pstSetVolume->s32VolumeDb;
    MI_AO_GainFading_e eFading = pstSetVolume->eFading;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_SetVolume(AoDevId, AoChn, s32VolumeDb, eFading);
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_GetVolume(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_GetVolume_t *pstGetVolume = (MI_AO_GetVolume_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstGetVolume->AoDevId;
    MI_AO_CHN AoChn = pstGetVolume->AoChn;
    MI_S32 s32VolumeDb;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_GetVolume(AoDevId, AoChn, &s32VolumeDb);
    pstGetVolume->s32VolumeDb = s32VolumeDb;
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_SetLRVolume(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_SetLRVolume_t *pstSetVolume = (MI_AO_SetLRVolume_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstSetVolume->AoDevId;
    MI_AO_CHN AoChn = pstSetVolume->AoChn;
    MI_S32 s32LeftVolumeDb = pstSetVolume->s32LeftVolumeDb;
    MI_S32 s32RightVolumeDb = pstSetVolume->s32RightVolumeDb;
    MI_AO_GainFading_e eFading = pstSetVolume->eFading;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_SetLRVolume(AoDevId, AoChn, s32LeftVolumeDb, s32RightVolumeDb, eFading);
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_GetLRVolume(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_GetLRVolume_t *pstGetVolume = (MI_AO_GetLRVolume_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstGetVolume->AoDevId;
    MI_AO_CHN AoChn = pstGetVolume->AoChn;
    MI_S32 s32LeftVolumeDb;
    MI_S32 s32RightVolumeDb;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_GetLRVolume(AoDevId, AoChn, &s32LeftVolumeDb, &s32RightVolumeDb);
    pstGetVolume->s32LeftVolumeDb = s32LeftVolumeDb;
    pstGetVolume->s32RightVolumeDb = s32RightVolumeDb;
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_SetMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_SetMute_t *pstSetMute = (MI_AO_SetMute_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstSetMute->AoDevId;
    MI_AI_CHN AoChn = pstSetMute->AoChn;
    MI_BOOL bEnable = pstSetMute->bEnable;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_SetMute(AoDevId, AoChn, bEnable);
    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_GetMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_GetMute_t *pstGetMute = (MI_AO_GetMute_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstGetMute->AoDevId;
    MI_AO_CHN AoChn = pstGetMute->AoChn;
    MI_BOOL bEnable;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_GetMute(AoDevId, AoChn, &bEnable);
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

    memcpy(&stData, &pstAoSendFrame->stData, sizeof(MI_AUDIO_Frame_t));
    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_SendFrame(AoDevId, AoChn, &stData);
    return s32Ret;
}

MI_S32 MI_AO_IOCTL_DeInit(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mutex);
    return _MI_AO_DeInit();
}

MI_S32 MI_AO_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mutex);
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

static MI_S32 MI_AO_IOCLT_SetDevMmaBufAddr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AO_SetDevMmaBuf_t *pstSetDevMmaBufAddr = (MI_AO_SetDevMmaBuf_t *)ptr;
    MI_AUDIO_DEV AoDevId = pstSetDevMmaBufAddr->AoDevId;
    MI_BOOL bIsDualOs = pstSetDevMmaBufAddr->bIsDualOs;
    MI_U64 u64DevMmaBufAddr = pstSetDevMmaBufAddr->u64AoDevMmaBufAddr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AO_IMPL_SetDevMmaBufAddr(AoDevId, bIsDualOs, u64DevMmaBufAddr);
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
    MI_AO_IOCTL_PauseDev,
    MI_AO_IOCTL_ResumeDev,
    MI_AO_IOCTL_ClearChnBuf,
    MI_AO_IOCTL_QueryChnStat,
    MI_AO_IOCTL_SetVolume,
    MI_AO_IOCTL_GetVolume,
    MI_AO_IOCTL_SetLRVolume,
    MI_AO_IOCTL_GetLRVolume,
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
    MI_AO_IOCLT_SetDevMmaBufAddr,
};

#define MI_AO_IOCTL_NUM (sizeof(ioctl_table) / sizeof(ioctl_table[0]))
#define MI_AO_LR_VOLUME_CMD_NUM (2)

static const unsigned int ioctl_cmd[MI_AO_IOCTL_NUM] = {
    [E_MI_AO_CMD_SET_PUB_ATTR] = MI_AO_SET_PUB_ATTR,
    [E_MI_AO_CMD_GET_PUB_ATTR] = MI_AO_GET_PUB_ATTR,
    [E_MI_AO_CMD_ENABLE] = MI_AO_ENABLE,
    [E_MI_AO_CMD_DISABLE] = MI_AO_DISABLE,
    [E_MI_AO_CMD_ENABLE_CHN] = MI_AO_ENABLE_CHN,
    [E_MI_AO_CMD_DISABLE_CHN] = MI_AO_DISABLE_CHN,
    [E_MI_AO_CMD_SEND_FRAME] = MI_AO_SEND_FRAME,
    [E_MI_AO_CMD_PAUSE_DEV] = MI_AO_PAUSE_DEV,
    [E_MI_AO_CMD_RESUME_DEV] = MI_AO_RESUME_DEV,
    [E_MI_AO_CMD_CLEAR_CHN_BUF] = MI_AO_CLEAR_CHN_BUF,
    [E_MI_AO_CMD_QUERY_CHN_STAT] = MI_AO_QUERY_CHN_STAT,
    [E_MI_AO_CMD_SET_VOLUME] = MI_AO_SET_VOLUME,
    [E_MI_AO_CMD_GET_VOLUME] = MI_AO_GET_VOLUME,
    [E_MI_AO_CMD_SET_LR_VOLUME] = MI_AO_SET_LR_VOLUME,
    [E_MI_AO_CMD_GET_LR_VOLUME] = MI_AO_GET_LR_VOLUME,
    [E_MI_AO_CMD_SET_MUTE] = MI_AO_SET_MUTE,
    [E_MI_AO_CMD_GET_MUTE] = MI_AO_GET_MUTE,
    [E_MI_AO_CMD_CLR_PUB_ATTR] = MI_AO_CLR_PUB_ATTR,
    [E_MI_AO_CMD_UPDATE_QUEUE_STATUS] = MI_AO_UPDATE_QUEUE_STATUS,
    [E_MI_AO_CMD_GET_AO_START_PTS] = MI_AO_GET_AO_START_PTS,
    [E_MI_AO_CMD_READ_AO_DATA] = MI_AO_READ_AO_DATA,
    [E_MI_AO_CMD_LSEEK_AO_DATA] = MI_AO_LSEEK_AO_DATA,
    [E_MI_AO_CMD_INIT] = MI_AO_INIT,
    [E_MI_AO_CMD_DEINIT] = MI_AO_DEINIT,
    [E_MI_AO_CMD_SET_CHN_PARAM] = MI_AO_SET_CHN_PARAM,
    [E_MI_AO_CMD_GET_CHN_PARAM] = MI_AO_GET_CHN_PARAM,
    [E_MI_AO_CMD_SET_SRC_GAIN] = MI_AO_SET_SRC_GAIN,
    [E_MI_AO_CMD_GET_CHIP_DEV_NUM] = MI_AO_GET_CHIP_DEV_NUM,
    [E_MI_AO_CMD_SET_DEV_MMA_BUF_ADDR] = MI_AO_SET_DEV_MMA_BUF_ADDR,
};

static MI_S32 MI_AO_IOCTL_Dispatch(MI_DEVICE_Context_t *env, void *ptr)
{
    unsigned int nr = _IOC_NR(env->u32Cmd);

    if ((env->u32Cmd != ioctl_cmd[nr]) && (nr + MI_AO_LR_VOLUME_CMD_NUM < MI_AO_IOCTL_NUM)
        && (env->u32Cmd + MI_AO_LR_VOLUME_CMD_NUM == ioctl_cmd[nr + MI_AO_LR_VOLUME_CMD_NUM]))
        nr += MI_AO_LR_VOLUME_CMD_NUM;

    return ioctl_table[nr](env, ptr);
}

static MI_DEVICE_WrapperFunction_t dispatch_table[] = {
    [0 ... MI_AO_IOCTL_NUM - 1] = MI_AO_IOCTL_Dispatch,
};

static inline void mi_ao_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

static void mi_ao_process_init(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    _MI_AO_Init();
}

static void mi_ao_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    _MI_AO_DeInit();
}

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Sigmastar");

static MI_DEVICE_Object_t EXTRA_MODULE_NAME__midevice = {
    .name = "ao",
    .minor = 0,
    .ioctl_table = dispatch_table,
    .table_size = MI_AO_IOCTL_NUM,
    .connected = mi_ao_process_init,
    .disconnected = mi_ao_process_exit,
};

static MI_DBG_LEVEL_e debug_level = MI_DBG_WRN;
static char debug_file[256];
static char debug_func[256];
module_param(debug_level, uint, 0644);
module_param_string(debug_file, debug_file, sizeof(debug_file), 0644);
module_param_string(debug_func, debug_func, sizeof(debug_func), 0644);

static struct proc_dir_entry *debug_level_file;
static struct proc_dir_entry *debug_file_file;
static struct proc_dir_entry *debug_func_file;
static struct proc_dir_entry *module_version_file;

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd)
{
    int nr = _IOC_NR(cmd);

    if (nr < MI_AO_IOCTL_NUM)
        return ioctl_table[nr];
    return NULL;
}

MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void)
{
    return debug_level;
}

MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *str)
{
    const char *p;

    if (!debug_file[0])
        return FALSE;
    p = strrchr(str, '/');
    if (p)
        str = p + 1;
    return strstr(debug_file, str) ? TRUE : FALSE;
}

MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *str)
{
    if (!debug_func[0])
        return FALSE;
    return strstr(debug_func, str) ? TRUE : FALSE;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance(void)
{
    return &EXTRA_MODULE_NAME__midevice;
}

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
{
    return EXTRA_MODULE_NAME__midevice.dir;
}

static int __init EXTRA_MODULE_NAME__module_init(void)
{
    INIT_LIST_HEAD(&EXTRA_MODULE_NAME__midevice.list);
    CamOsMutexInit(&mutex);
    EXTRA_MODULE_NAME__midevice.dir = proc_mkdir("mi_ao", MI_DEVICE_GetProcModuleDir());
    debug_level_file = proc_create_data("debug_level", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_number_ops, &debug_level);
    debug_file_file = proc_create_data("debug_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_file_ops, debug_file);
    debug_func_file = proc_create_data("debug_func", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_func_ops, debug_func);
    module_version_file = proc_create_data("module_version_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_version_ops,
                                           "Sigmastar Module mi_ao version: project_commit.bfeeaaa sdk_commit.460fb72 build_time.20220422200344");
    _MI_AO_IMPL_InitGlobalData();
    mi_ao_insmod("ao");
    return MI_DEVICE_Register(&EXTRA_MODULE_NAME__midevice);
}

static void __exit EXTRA_MODULE_NAME__module_exit(void)
{
    proc_remove(debug_level_file);
    proc_remove(debug_file_file);
    proc_remove(debug_func_file);
    proc_remove(module_version_file);
    proc_remove(EXTRA_MODULE_NAME__midevice.dir);
    CamOsMutexDestroy(&mutex);
    MI_DEVICE_Unregister(&EXTRA_MODULE_NAME__midevice);
}

module_init(EXTRA_MODULE_NAME__module_init);
module_exit(EXTRA_MODULE_NAME__module_exit);
