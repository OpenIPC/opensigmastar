#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/ioctl.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_venc_datatype.h"
#include "venc_ioctl.h"
#include "mi_print.h"
#include "mi_venc_impl.h"

#define AUTO_LOCK(env, mutex)            \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        CamOsAtomicIncReturn(&waiters);  \
        CamOsMutexLock(&mutex);          \
        CamOsAtomicDecReturn(&waiters);  \
        _env->pstMutex = &mutex;         \
    } while (0)

static MI_S32 MI_VENC_IOCTL_SetModParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetModParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_CreateChn(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_DestroyChn(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_ResetChn(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_StartRecvPic(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_StartRecvPicEx(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_StopRecvPic(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_Query(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetChnAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetChnAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetStream(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_ReleaseStream(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_InsertUserData(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetMaxStreamCnt(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetMaxStreamCnt(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_RequestIdr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_EnableIdr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetH264IdrPicId(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetH264IdrPicId(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetRoiCfg(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetRoiCfg(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetRoiBgFrameRate(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetRoiBgFrameRate(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetH264SliceSplit(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetH264SliceSplit(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetH264InterPred(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetH264InterPred(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetH264IntraPred(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetH264IntraPred(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetH264Trans(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetH264Trans(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetH264Entropy(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetH264Entropy(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetH264Dblk(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetH264Dblk(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetH264Vui(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetH264Vui(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetH265SliceSplit(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetH265SliceSplit(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetH265InterPred(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetH265InterPred(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetH265IntraPred(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetH265IntraPred(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetH265Trans(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetH265Trans(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetH265Dblk(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetH265Dblk(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetH265Vui(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetH265Vui(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetJpegParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetJpegParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetRcParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetRcParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetRefParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetRefParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetCrop(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetCrop(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetFrameLostStrategy(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetFrameLostStrategy(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetSuperFrameCfg(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetSuperFrameCfg(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetRcPriority(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetRcPriority(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetChnDevid(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetRingPoolHandle(MI_DEVICE_Context_t *env, void *ptr);
static inline MI_S32 MI_VENC_IOCTL_RingPool_GetFreeSpace(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_RingPool_GetRingPoolInfo(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_RingPool_GetHeadRecord(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_RingPool_AppendTailRecord(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_RingPool_UnFinishTailRecord(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_RingPool_ReleaseHeadRecord(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetPollData(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_PutPollData(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetInputSourceConfig(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_AllocCustomMaps(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetAsyncCustomMap(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_ApplyCustomMap(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetLastHistoStaticInfo(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetAdvCustRcAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_FreeCustMap(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetSmartDetInfo(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_SetIntraRefresh(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_GetIntraRefresh(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_InitDev(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_DeInitDev(MI_DEVICE_Context_t *env, void *ptr);
static inline void mi_venc_insmod(const char *name);
static void mi_venc_process_init(MI_COMMON_Client_t *client);
static void mi_venc_process_exit(MI_COMMON_Client_t *client);
MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void);
struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
MI_DEVICE_Object_t *MI_DEVICE_Instance(void);
MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *str);
MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *str);
MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd);

static CamOsMutex_t mutex;
static CamOsAtomic_t waiters;
static MI_PHY phyAsyncCustomMap;

static MI_VENC_DEV MI_VENC_IOCTL_TakeDev(MI_DEVICE_Context_t *env, void **ptr, MI_U32 u32Size)
{
    MI_VENC_DEV VeDev = MI_VENC_DEV_ANY;

    if (_IOC_SIZE(env->u32Cmd) == u32Size + sizeof(MI_VENC_DEV))
    {
        VeDev = *(MI_VENC_DEV *)*ptr;
        *ptr = (MI_VENC_DEV *)*ptr + 1;
    }

    return VeDev;
}

static MI_S32 MI_VENC_IOCTL_SetModParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_ModParam_t *pstModParam = (MI_VENC_ModParam_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetModParam(pstModParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetModParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_ModParam_t *pstModParam = (MI_VENC_ModParam_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetModParam(pstModParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_CreateChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_CreateChn_t));
    MI_VENC_CreateChn_t *pstCreateChn = (MI_VENC_CreateChn_t *)ptr;
    MI_VENC_CHN VeChn = pstCreateChn->VeChn;
    MI_VENC_ChnAttr_t *pstAttr = &pstCreateChn->stAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_CreateChn(VeDev, VeChn, pstAttr);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_DestroyChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_CHN));
    MI_VENC_CHN VeChn = *(MI_VENC_CHN *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_DestroyChn(VeDev, VeChn);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_ResetChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_CHN));
    MI_VENC_CHN VeChn = *(MI_VENC_CHN *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_ResetChn(VeDev, VeChn);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_StartRecvPic(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_CHN));
    MI_VENC_CHN VeChn = *(MI_VENC_CHN *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_StartRecvPic(VeDev, VeChn);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_StartRecvPicEx(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_StartRecvPicEx_t));
    MI_VENC_StartRecvPicEx_t *pstStartRecvPicEx = (MI_VENC_StartRecvPicEx_t *)ptr;
    MI_VENC_CHN VeChn = pstStartRecvPicEx->VeChn;
    MI_VENC_RecvPicParam_t *pstRecvParam = &pstStartRecvPicEx->stRecvParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_StartRecvPicEx(VeDev, VeChn, pstRecvParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_StopRecvPic(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_CHN));
    MI_VENC_CHN VeChn = *(MI_VENC_CHN *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_StopRecvPic(VeDev, VeChn);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_Query(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_Query_t));
    MI_VENC_Query_t *pstQuery = (MI_VENC_Query_t *)ptr;
    MI_VENC_CHN VeChn = pstQuery->VeChn;
    MI_VENC_ChnStat_t *pstStat = &pstQuery->stStat;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_Query(VeDev, VeChn, pstStat);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetChnAttr_t));
    MI_VENC_SetChnAttr_t *pstSetChnAttr = (MI_VENC_SetChnAttr_t *)ptr;
    MI_VENC_CHN VeChn = pstSetChnAttr->VeChn;
    MI_VENC_ChnAttr_t *pstAttr = &pstSetChnAttr->stAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetChnAttr(VeDev, VeChn, pstAttr);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetChnAttr_t));
    MI_VENC_GetChnAttr_t *pstGetChnAttr = (MI_VENC_GetChnAttr_t *)ptr;
    MI_VENC_CHN VeChn = pstGetChnAttr->VeChn;
    MI_VENC_ChnAttr_t *pstAttr = &pstGetChnAttr->stAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetChnAttr(VeDev, VeChn, pstAttr);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetStream(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetStream_t));
    MI_VENC_GetStream_t *pstGetStream = (MI_VENC_GetStream_t *)ptr;
    MI_VENC_CHN VeChn = pstGetStream->VeChn;
    MI_VENC_Stream_t *pstStream = &pstGetStream->stStream;
    MI_S32 s32MilliSec = pstGetStream->s32MilliSec;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetStream(VeDev, VeChn, pstStream, s32MilliSec);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_ReleaseStream(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_ReleaseStream_t));
    MI_VENC_ReleaseStream_t *pstReleaseStream = (MI_VENC_ReleaseStream_t *)ptr;
    MI_VENC_CHN VeChn = pstReleaseStream->VeChn;
    MI_VENC_Stream_t *pstStream = &pstReleaseStream->stStream;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_ReleaseStream(VeDev, VeChn, pstStream);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_InsertUserData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_InsertUserData_t));
    MI_VENC_InsertUserData_t *pstInsertUserData = (MI_VENC_InsertUserData_t *)ptr;
    MI_VENC_CHN VeChn = pstInsertUserData->VeChn;
    MI_U8 *pu8Data = pstInsertUserData->u8Data;
    MI_U32 u32Len = pstInsertUserData->u32Len;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_InsertUserData(VeDev, VeChn, pu8Data, u32Len);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetMaxStreamCnt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetMaxStreamCnt_t));
    MI_VENC_SetMaxStreamCnt_t *pstSetMaxStreamCnt = (MI_VENC_SetMaxStreamCnt_t *)ptr;
    MI_VENC_CHN VeChn = pstSetMaxStreamCnt->VeChn;
    MI_U32 u32MaxStrmCnt = pstSetMaxStreamCnt->u32MaxStrmCnt;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetMaxStreamCnt(VeDev, VeChn, u32MaxStrmCnt);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetMaxStreamCnt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetMaxStreamCnt_t));
    MI_VENC_GetMaxStreamCnt_t *pstGetMaxStreamCnt = (MI_VENC_GetMaxStreamCnt_t *)ptr;
    MI_VENC_CHN VeChn = pstGetMaxStreamCnt->VeChn;
    MI_U32 *pu32MaxStrmCnt = &pstGetMaxStreamCnt->u32MaxStrmCnt;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetMaxStreamCnt(VeDev, VeChn, pu32MaxStrmCnt);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_RequestIdr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_RequestIdr_t));
    MI_VENC_RequestIdr_t *pstRequestIdr = (MI_VENC_RequestIdr_t *)ptr;
    MI_VENC_CHN VeChn = pstRequestIdr->VeChn;
    MI_BOOL bInstant = pstRequestIdr->bInstant;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_RequestIdr(VeDev, VeChn, bInstant);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_EnableIdr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_EnableIdr_t));
    MI_VENC_EnableIdr_t *pstEnableIdr = (MI_VENC_EnableIdr_t *)ptr;
    MI_VENC_CHN VeChn = pstEnableIdr->VeChn;
    MI_BOOL bEnableIdr = pstEnableIdr->bEnableIdr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_EnableIdr(VeDev, VeChn, bEnableIdr);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264IdrPicId(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetH264IdrPicId_t));
    MI_VENC_SetH264IdrPicId_t *pstSetH264IdrPicId = (MI_VENC_SetH264IdrPicId_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264IdrPicId->VeChn;
    MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg = &pstSetH264IdrPicId->stH264eIdrPicIdCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetH264IdrPicId(VeDev, VeChn, pstH264eIdrPicIdCfg);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264IdrPicId(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetH264IdrPicId_t));
    MI_VENC_GetH264IdrPicId_t *pstGetH264IdrPicId = (MI_VENC_GetH264IdrPicId_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264IdrPicId->VeChn;
    MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg = &pstGetH264IdrPicId->stH264eIdrPicIdCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetH264IdrPicId(VeDev, VeChn, pstH264eIdrPicIdCfg);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetRoiCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetRoiCfg_t));
    MI_VENC_SetRoiCfg_t *pstSetRoiCfg = (MI_VENC_SetRoiCfg_t *)ptr;
    MI_VENC_CHN VeChn = pstSetRoiCfg->VeChn;
    MI_VENC_RoiCfg_t *pstVencRoiCfg = &pstSetRoiCfg->stVencRoiCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetRoiCfg(VeDev, VeChn, pstVencRoiCfg);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetRoiCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetRoiCfg_t));
    MI_VENC_GetRoiCfg_t *pstGetRoiCfg = (MI_VENC_GetRoiCfg_t *)ptr;
    MI_VENC_CHN VeChn = pstGetRoiCfg->VeChn;
    MI_U32 u32Index = pstGetRoiCfg->u32Index;
    MI_VENC_RoiCfg_t *pstVencRoiCfg = &pstGetRoiCfg->stVencRoiCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetRoiCfg(VeDev, VeChn, u32Index, pstVencRoiCfg);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetRoiBgFrameRate(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetRoiBgFrameRate_t));
    MI_VENC_SetRoiBgFrameRate_t *pstSetRoiBgFrameRate = (MI_VENC_SetRoiBgFrameRate_t *)ptr;
    MI_VENC_CHN VeChn = pstSetRoiBgFrameRate->VeChn;
    MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate = &pstSetRoiBgFrameRate->pstRoiBgFrmRate;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetRoiBgFrameRate(VeDev, VeChn, pstRoiBgFrmRate);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetRoiBgFrameRate(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetRoiBgFrameRate_t));
    MI_VENC_GetRoiBgFrameRate_t *pstGetRoiBgFrameRate = (MI_VENC_GetRoiBgFrameRate_t *)ptr;
    MI_VENC_CHN VeChn = pstGetRoiBgFrameRate->VeChn;
    MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate = &pstGetRoiBgFrameRate->stRoiBgFrmRate;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetRoiBgFrameRate(VeDev, VeChn, pstRoiBgFrmRate);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetH264SliceSplit_t));
    MI_VENC_SetH264SliceSplit_t *pstSetH264SliceSplit = (MI_VENC_SetH264SliceSplit_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264SliceSplit->VeChn;
    MI_VENC_ParamH264SliceSplit_t *pstSliceSplit = &pstSetH264SliceSplit->stSliceSplit;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetH264SliceSplit(VeDev, VeChn, pstSliceSplit);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetH264SliceSplit_t));
    MI_VENC_GetH264SliceSplit_t *pstGetH264SliceSplit = (MI_VENC_GetH264SliceSplit_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264SliceSplit->VeChn;
    MI_VENC_ParamH264SliceSplit_t *pstSliceSplit = &pstGetH264SliceSplit->stSliceSplit;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetH264SliceSplit(VeDev, VeChn, pstSliceSplit);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264InterPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetH264InterPred_t));
    MI_VENC_SetH264InterPred_t *pstSetH264InterPred = (MI_VENC_SetH264InterPred_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264InterPred->VeChn;
    MI_VENC_ParamH264InterPred_t *pstH264InterPred = &pstSetH264InterPred->stH264InterPred;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetH264InterPred(VeDev, VeChn, pstH264InterPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264InterPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetH264InterPred_t));
    MI_VENC_GetH264InterPred_t *pstGetH264InterPred = (MI_VENC_GetH264InterPred_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264InterPred->VeChn;
    MI_VENC_ParamH264InterPred_t *pstH264InterPred = &pstGetH264InterPred->stH264InterPred;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetH264InterPred(VeDev, VeChn, pstH264InterPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264IntraPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetH264IntraPred_t));
    MI_VENC_SetH264IntraPred_t *pstSetH264IntraPred = (MI_VENC_SetH264IntraPred_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264IntraPred->VeChn;
    MI_VENC_ParamH264IntraPred_t *pstH264IntraPred = &pstSetH264IntraPred->stH264IntraPred;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetH264IntraPred(VeDev, VeChn, pstH264IntraPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264IntraPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetH264IntraPred_t));
    MI_VENC_GetH264IntraPred_t *pstGetH264IntraPred = (MI_VENC_GetH264IntraPred_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264IntraPred->VeChn;
    MI_VENC_ParamH264IntraPred_t *pstH264IntraPred = &pstGetH264IntraPred->stH264IntraPred;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetH264IntraPred(VeDev, VeChn, pstH264IntraPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetH264Trans_t));
    MI_VENC_SetH264Trans_t *pstSetH264Trans = (MI_VENC_SetH264Trans_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264Trans->VeChn;
    MI_VENC_ParamH264Trans_t *pstH264Trans = &pstSetH264Trans->stH264Trans;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetH264Trans(VeDev, VeChn, pstH264Trans);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetH264Trans_t));
    MI_VENC_GetH264Trans_t *pstGetH264Trans = (MI_VENC_GetH264Trans_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264Trans->VeChn;
    MI_VENC_ParamH264Trans_t *pstH264Trans = &pstGetH264Trans->stH264Trans;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetH264Trans(VeDev, VeChn, pstH264Trans);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264Entropy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetH264Entropy_t));
    MI_VENC_SetH264Entropy_t *pstSetH264Entropy = (MI_VENC_SetH264Entropy_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264Entropy->VeChn;
    MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc = &pstSetH264Entropy->stH264EntropyEnc;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetH264Entropy(VeDev, VeChn, pstH264EntropyEnc);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264Entropy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetH264Entropy_t));
    MI_VENC_GetH264Entropy_t *pstGetH264Entropy = (MI_VENC_GetH264Entropy_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264Entropy->VeChn;
    MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc = &pstGetH264Entropy->stH264EntropyEnc;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetH264Entropy(VeDev, VeChn, pstH264EntropyEnc);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetH264Dblk_t));
    MI_VENC_SetH264Dblk_t *pstSetH264Dblk = (MI_VENC_SetH264Dblk_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264Dblk->VeChn;
    MI_VENC_ParamH264Dblk_t *pstH264Dblk = &pstSetH264Dblk->stH264Dblk;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetH264Dblk(VeDev, VeChn, pstH264Dblk);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetH264Dblk_t));
    MI_VENC_GetH264Dblk_t *pstGetH264Dblk = (MI_VENC_GetH264Dblk_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264Dblk->VeChn;
    MI_VENC_ParamH264Dblk_t *pstH264Dblk = &pstGetH264Dblk->stH264Dblk;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetH264Dblk(VeDev, VeChn, pstH264Dblk);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetH264Vui_t));
    MI_VENC_SetH264Vui_t *pstSetH264Vui = (MI_VENC_SetH264Vui_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264Vui->VeChn;
    MI_VENC_ParamH264Vui_t *pstH264Vui = &pstSetH264Vui->stH264Vui;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetH264Vui(VeDev, VeChn, pstH264Vui);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetH264Vui_t));
    MI_VENC_GetH264Vui_t *pstGetH264Vui = (MI_VENC_GetH264Vui_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264Vui->VeChn;
    MI_VENC_ParamH264Vui_t *pstH264Vui = &pstGetH264Vui->stH264Vui;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetH264Vui(VeDev, VeChn, pstH264Vui);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH265SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetH265SliceSplit_t));
    MI_VENC_SetH265SliceSplit_t *pstSetH265SliceSplit = (MI_VENC_SetH265SliceSplit_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH265SliceSplit->VeChn;
    MI_VENC_ParamH265SliceSplit_t *pstSliceSplit = &pstSetH265SliceSplit->stSliceSplit;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetH265SliceSplit(VeDev, VeChn, pstSliceSplit);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH265SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetH265SliceSplit_t));
    MI_VENC_GetH265SliceSplit_t *pstGetH265SliceSplit = (MI_VENC_GetH265SliceSplit_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH265SliceSplit->VeChn;
    MI_VENC_ParamH265SliceSplit_t *pstSliceSplit = &pstGetH265SliceSplit->stSliceSplit;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetH265SliceSplit(VeDev, VeChn, pstSliceSplit);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH265InterPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetH265InterPred_t));
    MI_VENC_SetH265InterPred_t *pstSetH265InterPred = (MI_VENC_SetH265InterPred_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH265InterPred->VeChn;
    MI_VENC_ParamH265InterPred_t *pstH265InterPred = &pstSetH265InterPred->stH265InterPred;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetH265InterPred(VeDev, VeChn, pstH265InterPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH265InterPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetH265InterPred_t));
    MI_VENC_GetH265InterPred_t *pstGetH265InterPred = (MI_VENC_GetH265InterPred_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH265InterPred->VeChn;
    MI_VENC_ParamH265InterPred_t *pstH265InterPred = &pstGetH265InterPred->stH265InterPred;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetH265InterPred(VeDev, VeChn, pstH265InterPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH265IntraPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetH265IntraPred_t));
    MI_VENC_SetH265IntraPred_t *pstSetH265IntraPred = (MI_VENC_SetH265IntraPred_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH265IntraPred->VeChn;
    MI_VENC_ParamH265IntraPred_t *pstH265IntraPred = &pstSetH265IntraPred->stH265IntraPred;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetH265IntraPred(VeDev, VeChn, pstH265IntraPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH265IntraPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetH265IntraPred_t));
    MI_VENC_GetH265IntraPred_t *pstGetH265IntraPred = (MI_VENC_GetH265IntraPred_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH265IntraPred->VeChn;
    MI_VENC_ParamH265IntraPred_t *pstH265IntraPred = &pstGetH265IntraPred->stH265IntraPred;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetH265IntraPred(VeDev, VeChn, pstH265IntraPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH265Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetH265Trans_t));
    MI_VENC_SetH265Trans_t *pstSetH265Trans = (MI_VENC_SetH265Trans_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH265Trans->VeChn;
    MI_VENC_ParamH265Trans_t *pstH265Trans = &pstSetH265Trans->stH265Trans;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetH265Trans(VeDev, VeChn, pstH265Trans);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH265Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetH265Trans_t));
    MI_VENC_GetH265Trans_t *pstGetH265Trans = (MI_VENC_GetH265Trans_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH265Trans->VeChn;
    MI_VENC_ParamH265Trans_t *pstH265Trans = &pstGetH265Trans->stH265Trans;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetH265Trans(VeDev, VeChn, pstH265Trans);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH265Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetH265Dblk_t));
    MI_VENC_SetH265Dblk_t *pstSetH265Dblk = (MI_VENC_SetH265Dblk_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH265Dblk->VeChn;
    MI_VENC_ParamH265Dblk_t *pstH265Dblk = &pstSetH265Dblk->stH265Dblk;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetH265Dblk(VeDev, VeChn, pstH265Dblk);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH265Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetH265Dblk_t));
    MI_VENC_GetH265Dblk_t *pstGetH265Dblk = (MI_VENC_GetH265Dblk_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH265Dblk->VeChn;
    MI_VENC_ParamH265Dblk_t *pstH265Dblk = &pstGetH265Dblk->stH265Dblk;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetH265Dblk(VeDev, VeChn, pstH265Dblk);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH265Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetH265Vui_t));
    MI_VENC_SetH265Vui_t *pstSetH265Vui = (MI_VENC_SetH265Vui_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH265Vui->VeChn;
    MI_VENC_ParamH265Vui_t *pstH265Vui = &pstSetH265Vui->stH265Vui;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetH265Vui(VeDev, VeChn, pstH265Vui);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH265Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetH265Vui_t));
    MI_VENC_GetH265Vui_t *pstGetH265Vui = (MI_VENC_GetH265Vui_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH265Vui->VeChn;
    MI_VENC_ParamH265Vui_t *pstH265Vui = &pstGetH265Vui->stH265Vui;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetH265Vui(VeDev, VeChn, pstH265Vui);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetJpegParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetJpegParam_t));
    MI_VENC_SetJpegParam_t *pstSetJpegParam = (MI_VENC_SetJpegParam_t *)ptr;
    MI_VENC_CHN VeChn = pstSetJpegParam->VeChn;
    MI_VENC_ParamJpeg_t *pstJpegParam = &pstSetJpegParam->stParamJpeg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetJpegParam(VeDev, VeChn, pstJpegParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetJpegParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetJpegParam_t));
    MI_VENC_GetJpegParam_t *pstGetJpegParam = (MI_VENC_GetJpegParam_t *)ptr;
    MI_VENC_CHN VeChn = pstGetJpegParam->VeChn;
    MI_VENC_ParamJpeg_t *pstJpegParam = &pstGetJpegParam->stParamJpeg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetJpegParam(VeDev, VeChn, pstJpegParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetRcParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetRcParam_t));
    MI_VENC_SetRcParam_t *pstSetRcParam = (MI_VENC_SetRcParam_t *)ptr;
    MI_VENC_CHN VeChn = pstSetRcParam->VeChn;
    MI_VENC_RcParam_t *pstRcParam = &pstSetRcParam->stRcParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetRcParam(VeDev, VeChn, pstRcParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetRcParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetRcParam_t));
    MI_VENC_GetRcParam_t *pstGetRcParam = (MI_VENC_GetRcParam_t *)ptr;
    MI_VENC_CHN VeChn = pstGetRcParam->VeChn;
    MI_VENC_RcParam_t *pstRcParam = &pstGetRcParam->stRcParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetRcParam(VeDev, VeChn, pstRcParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetRefParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetRefParam_t));
    MI_VENC_SetRefParam_t *pstSetRefParam = (MI_VENC_SetRefParam_t *)ptr;
    MI_VENC_CHN VeChn = pstSetRefParam->VeChn;
    MI_VENC_ParamRef_t *pstRefParam = &pstSetRefParam->stRefParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetRefParam(VeDev, VeChn, pstRefParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetRefParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetRefParam_t));
    MI_VENC_GetRefParam_t *pstGetRefParam = (MI_VENC_GetRefParam_t *)ptr;
    MI_VENC_CHN VeChn = pstGetRefParam->VeChn;
    MI_VENC_ParamRef_t *pstRefParam = &pstGetRefParam->stRefParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetRefParam(VeDev, VeChn, pstRefParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetCrop_t));
    MI_VENC_SetCrop_t *pstSetCrop = (MI_VENC_SetCrop_t *)ptr;
    MI_VENC_CHN VeChn = pstSetCrop->VeChn;
    MI_VENC_CropCfg_t *pstCropCfg = &pstSetCrop->stCropCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetCrop(VeDev, VeChn, pstCropCfg);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetCrop_t));
    MI_VENC_GetCrop_t *pstGetCrop = (MI_VENC_GetCrop_t *)ptr;
    MI_VENC_CHN VeChn = pstGetCrop->VeChn;
    MI_VENC_CropCfg_t *pstCropCfg = &pstGetCrop->stCropCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetCrop(VeDev, VeChn, pstCropCfg);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetFrameLostStrategy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetFrameLostStrategy_t));
    MI_VENC_SetFrameLostStrategy_t *pstSetFrameLostStrategy = (MI_VENC_SetFrameLostStrategy_t *)ptr;
    MI_VENC_CHN VeChn = pstSetFrameLostStrategy->VeChn;
    MI_VENC_ParamFrameLost_t *pstFrmLostParam = &pstSetFrameLostStrategy->stFrmLostParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetFrameLostStrategy(VeDev, VeChn, pstFrmLostParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetFrameLostStrategy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetFrameLostStrategy_t));
    MI_VENC_GetFrameLostStrategy_t *pstGetFrameLostStrategy = (MI_VENC_GetFrameLostStrategy_t *)ptr;
    MI_VENC_CHN VeChn = pstGetFrameLostStrategy->VeChn;
    MI_VENC_ParamFrameLost_t *pstFrmLostParam = &pstGetFrameLostStrategy->stFrmLostParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetFrameLostStrategy(VeDev, VeChn, pstFrmLostParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetSuperFrameCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetSuperFrameCfg_t));
    MI_VENC_SetSuperFrameCfg_t *pstSetSuperFrameCfg = (MI_VENC_SetSuperFrameCfg_t *)ptr;
    MI_VENC_CHN VeChn = pstSetSuperFrameCfg->VeChn;
    MI_VENC_SuperFrameCfg_t *pstSuperFrmParam = &pstSetSuperFrameCfg->stSuperFrmParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetSuperFrameCfg(VeDev, VeChn, pstSuperFrmParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetSuperFrameCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetSuperFrameCfg_t));
    MI_VENC_GetSuperFrameCfg_t *pstGetSuperFrameCfg = (MI_VENC_GetSuperFrameCfg_t *)ptr;
    MI_VENC_CHN VeChn = pstGetSuperFrameCfg->VeChn;
    MI_VENC_SuperFrameCfg_t *pstSuperFrmParam = &pstGetSuperFrameCfg->stSuperFrmParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetSuperFrameCfg(VeDev, VeChn, pstSuperFrmParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetRcPriority(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetRcPriority_t));
    MI_VENC_SetRcPriority_t *pstSetRcPriority = (MI_VENC_SetRcPriority_t *)ptr;
    MI_VENC_CHN VeChn = pstSetRcPriority->VeChn;
    MI_VENC_RcPriority_e *peRcPriority = &pstSetRcPriority->eRcPriority;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetRcPriority(VeDev, VeChn, peRcPriority);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetRcPriority(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetRcPriority_t));
    MI_VENC_GetRcPriority_t *pstGetRcPriority = (MI_VENC_GetRcPriority_t *)ptr;
    MI_VENC_CHN VeChn = pstGetRcPriority->VeChn;
    MI_VENC_RcPriority_e *peRcPriority = &pstGetRcPriority->eRcPriority;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetRcPriority(VeDev, VeChn, peRcPriority);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetChnDevid(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetChnDevid_t));
    MI_VENC_GetChnDevid_t *pstGetChnDevid = (MI_VENC_GetChnDevid_t *)ptr;
    MI_VENC_CHN VeChn = pstGetChnDevid->VeChn;
    MI_U32 *pu32Devid = &pstGetChnDevid->u32DevId;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetChnDevid(VeDev, VeChn, pu32Devid);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetRingPoolHandle(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_RingPoolGetHandle_t));
    MI_VENC_RingPoolGetHandle_t *pstGetRingPoolHandle = (MI_VENC_RingPoolGetHandle_t *)ptr;
    MI_VENC_CHN VeChn = pstGetRingPoolHandle->u32ChnId;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetRingPoolHandle(VeDev, VeChn, &pstGetRingPoolHandle->hHandle);
    return s32Ret;
}

static inline MI_S32 MI_VENC_IOCTL_RingPool_GetFreeSpace(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_RingPool_GetRingPoolInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_RingPool_Record_t stRingPoolRecord;
    MI_VENC_RingPoolGetInfo_t *pstGetRingPoolInfo = (MI_VENC_RingPoolGetInfo_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_CheckRingPoolHandle(pstGetRingPoolInfo->hHandle);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;
    s32Ret = mi_sys_RingPool_GetRingPoolTotalSpace((MI_SYS_RINGPOOL_HANDLE)pstGetRingPoolInfo->hHandle, &stRingPoolRecord);
    if (s32Ret == MI_SUCCESS)
    {
        pstGetRingPoolInfo->PA = stRingPoolRecord.PA;
        pstGetRingPoolInfo->u32Length = stRingPoolRecord.u32Length;
    }
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_RingPool_GetHeadRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_RingPoolGetHeadRecord_t *pRingPoolGetHeadRecord = (MI_VENC_RingPoolGetHeadRecord_t *)ptr;
    MI_SYS_RingPool_Record_t stRingPoolRecord;

    if (CamOsAtomicRead(&waiters))
        CamOsUsSleep(1000);
    CamOsMutexLock(&mutex);
    env->pstMutex = &mutex;
    s32Ret = MI_VENC_IMPL_CheckRingPoolHandle(pRingPoolGetHeadRecord->hHandle);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;
    memset(&stRingPoolRecord, 0, sizeof(stRingPoolRecord));
    s32Ret = mi_sys_RingPool_GetHeadRecordTimeout((MI_SYS_RINGPOOL_HANDLE)pRingPoolGetHeadRecord->hHandle,
                                                  pRingPoolGetHeadRecord->s32ChnId, &stRingPoolRecord, TRUE,
                                                  pRingPoolGetHeadRecord->u32MaxMsToWait);
    pRingPoolGetHeadRecord->bEndOfStream = stRingPoolRecord.bEndOfStream;
    pRingPoolGetHeadRecord->PA = stRingPoolRecord.PA;
    pRingPoolGetHeadRecord->u32Length = stRingPoolRecord.u32Length;
    pRingPoolGetHeadRecord->u64ExtFlags = stRingPoolRecord.u64ExtFlags;
    pRingPoolGetHeadRecord->u64Pts = stRingPoolRecord.u64Pts;
    pRingPoolGetHeadRecord->u64SeqNum = stRingPoolRecord.u64SeqNum;
    pRingPoolGetHeadRecord->u8PicQP = stRingPoolRecord.u8PicQP;
    pRingPoolGetHeadRecord->s32PocNum = stRingPoolRecord.s32PocNum;
    pRingPoolGetHeadRecord->u32Gradient = stRingPoolRecord.u32Gradient;
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_RingPool_GetHeadRecordDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_RingPoolGetHeadRecordDev_t *pstArg = (MI_VENC_RingPoolGetHeadRecordDev_t *)ptr;
    MI_VENC_RingPoolGetHeadRecord_t stRecord;

    memset(&stRecord, 0, sizeof(stRecord));
    stRecord.hHandle = pstArg->hHandle;
    stRecord.u32MaxMsToWait = pstArg->u32MaxMsToWait;
    stRecord.s32ChnId = pstArg->s32ChnId;
    s32Ret = MI_VENC_IOCTL_RingPool_GetHeadRecord(env, &stRecord);
    pstArg->u64ExtFlags = stRecord.u64ExtFlags;
    pstArg->u64Pts = stRecord.u64Pts;
    pstArg->u64SeqNum = stRecord.u64SeqNum;
    pstArg->bEndOfStream = stRecord.bEndOfStream;
    pstArg->PA = stRecord.PA;
    pstArg->u32Length = stRecord.u32Length;
    pstArg->u8PicQP = stRecord.u8PicQP;
    pstArg->s32PocNum = stRecord.s32PocNum;
    pstArg->u32Gradient = stRecord.u32Gradient;
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_RingPool_AppendTailRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_RingPool_UnFinishTailRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_RingPool_ReleaseHeadRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_RingPoolReleaseHeadRecord_t *pstRingPoolReleaseHeadRecord = (MI_VENC_RingPoolReleaseHeadRecord_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_CheckRingPoolHandle(pstRingPoolReleaseHeadRecord->hHandle);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;
    s32Ret = mi_sys_RingPool_ReleaseHeadRecord((MI_SYS_RINGPOOL_HANDLE)pstRingPoolReleaseHeadRecord->hHandle,
                                               pstRingPoolReleaseHeadRecord->s32ChnId, FALSE);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_RingPool_ReleaseHeadRecordDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_RingPoolReleaseHeadRecordDev_t *pstArg = (MI_VENC_RingPoolReleaseHeadRecordDev_t *)ptr;
    MI_VENC_RingPoolReleaseHeadRecord_t stRecord;

    stRecord.hHandle = pstArg->hHandle;
    stRecord.s32ChnId = pstArg->s32ChnId;
    return MI_VENC_IOCTL_RingPool_ReleaseHeadRecord(env, &stRecord);
}

static MI_S32 MI_VENC_IOCTL_GetPollData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetPollData_t));
    MI_VENC_GetPollData_t *arg = (MI_VENC_GetPollData_t *)ptr;
    MI_VENC_CHN VeChn = arg->VeChn;
    void *pPrivateData;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetPollData(VeDev, VeChn, &pPrivateData);
    arg->pPrivateData = pPrivateData;
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_PutPollData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_CHN));
    MI_VENC_CHN VeChn = *(MI_VENC_CHN *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_PutPollData(VeDev, VeChn);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetInputSourceConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetInputSourceConfig_t));
    MI_VENC_SetInputSourceConfig_t *pstSetInputSourceConfig = (MI_VENC_SetInputSourceConfig_t *)ptr;
    MI_VENC_CHN VeChn = pstSetInputSourceConfig->VeChn;
    MI_VENC_InputSourceConfig_t *pstInputSourceConfig = &pstSetInputSourceConfig->stInputSourceConfig;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetInputSourceConfig(VeDev, VeChn, pstInputSourceConfig);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_AllocCustomMaps(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_CustomMaps_t));
    MI_VENC_CustomMaps_t *pstCustomMaps = (MI_VENC_CustomMaps_t *)ptr;
    MI_VENC_CHN VeChn = pstCustomMaps->VeChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_AllocCustomMaps(VeDev, VeChn, pstCustomMaps->phyAddr, &pstCustomMaps->u32MaxSize);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetAsyncCustomMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_CustomMap_t));
    MI_VENC_CustomMap_t *pstCustomMap = (MI_VENC_CustomMap_t *)ptr;
    MI_VENC_CHN VeChn = pstCustomMap->VeChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetAvailableCustomMap(VeDev, VeChn, &pstCustomMap->phyAddr);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_ApplyCustomMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_CustomMap_t));
    MI_VENC_CustomMap_t *pstCustomMap = (MI_VENC_CustomMap_t *)ptr;
    MI_VENC_CHN VeChn = pstCustomMap->VeChn;
    MI_PHY phyAddr = pstCustomMap->phyAddr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_ApplyCustomMap(VeDev, VeChn, phyAddr);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetLastHistoStaticInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetLastHistoStaticInfo_t));
    MI_VENC_GetLastHistoStaticInfo_t *pstGetLastHistoStaticInfo = (MI_VENC_GetLastHistoStaticInfo_t *)ptr;
    MI_VENC_CHN VeChn = pstGetLastHistoStaticInfo->VeChn;
    MI_VENC_FrameHistoStaticInfo_t *pstFrameHistoStaticInfo = &pstGetLastHistoStaticInfo->stFrameHistoStaticInfo;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetLastHistoStaticInfo(VeDev, VeChn, pstFrameHistoStaticInfo);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetAdvCustRcAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetAdvCustRcAttr_t));
    MI_VENC_SetAdvCustRcAttr_t *pstSetAdvCustRcAttr = (MI_VENC_SetAdvCustRcAttr_t *)ptr;
    MI_VENC_CHN VeChn = pstSetAdvCustRcAttr->VeChn;
    MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr = &pstSetAdvCustRcAttr->stAdvCustRcAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetAdvCustRcAttr(VeDev, VeChn, pstAdvCustRcAttr);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_FreeCustMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_CHN));
    MI_VENC_CHN VeChn = *(MI_VENC_CHN *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_FreeCustMap(VeDev, VeChn);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetSmartDetInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetSmartDetInfo_t));
    MI_VENC_SetSmartDetInfo_t *pstSetSmartDetInfo = (MI_VENC_SetSmartDetInfo_t *)ptr;
    MI_VENC_CHN VeChn = pstSetSmartDetInfo->VeChn;
    MI_VENC_SmartDetInfo_t *pstSmartDetInfo = &pstSetSmartDetInfo->stSmartDetInfo;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetSmartDetInfo(VeDev, VeChn, pstSmartDetInfo);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetIntraRefresh(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_SetIntraRefresh_t));
    MI_VENC_SetIntraRefresh_t *pstSetIntraRefresh = (MI_VENC_SetIntraRefresh_t *)ptr;
    MI_VENC_CHN VeChn = pstSetIntraRefresh->VeChn;
    MI_VENC_IntraRefresh_t *pstIntraRefresh = &pstSetIntraRefresh->stIntraRefresh;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_SetIntraRefresh(VeDev, VeChn, pstIntraRefresh);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetIntraRefresh(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_GetIntraRefresh_t));
    MI_VENC_GetIntraRefresh_t *pstGetIntraRefresh = (MI_VENC_GetIntraRefresh_t *)ptr;
    MI_VENC_CHN VeChn = pstGetIntraRefresh->VeChn;
    MI_VENC_IntraRefresh_t *pstIntraRefresh = &pstGetIntraRefresh->stIntraRefresh;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetIntraRefresh(VeDev, VeChn, pstIntraRefresh);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_InitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_DEV VeDev = MI_VENC_IOCTL_TakeDev(env, &ptr, sizeof(MI_VENC_InitParam_t));
    MI_VENC_InitParam_t *pstInitParam = (MI_VENC_InitParam_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_InitDev(VeDev, pstInitParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_DeInitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_DeInitDev(ptr ? *(MI_VENC_DEV *)ptr : MI_VENC_DEV_ANY);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_AllocCustomMapsDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_CustomMapsDev_t *pstCustomMaps = (MI_VENC_CustomMapsDev_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_AllocCustomMaps(pstCustomMaps->VeDev, pstCustomMaps->VeChn, pstCustomMaps->phyAddr,
                                          &pstCustomMaps->u32MaxSize);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetAsyncCustomMapDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_CustomMapDev_t *pstCustomMap = (MI_VENC_CustomMapDev_t *)ptr;

    AUTO_LOCK(env, mutex);
    phyAsyncCustomMap = pstCustomMap->phyAddr;
    s32Ret = MI_VENC_IMPL_GetAvailableCustomMap(pstCustomMap->VeDev, pstCustomMap->VeChn, &pstCustomMap->phyAddr);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_ApplyCustomMapDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_CustomMapDev_t *pstCustomMap = (MI_VENC_CustomMapDev_t *)ptr;

    AUTO_LOCK(env, mutex);
    phyAsyncCustomMap = 0;
    s32Ret = MI_VENC_IMPL_ApplyCustomMap(pstCustomMap->VeDev, pstCustomMap->VeChn, pstCustomMap->phyAddr);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_CustomMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_PHY phyAddr = ((MI_VENC_CustomMapDev_t *)ptr)->phyAddr;

    if (phyAddr && phyAddr == phyAsyncCustomMap)
        return MI_VENC_IOCTL_ApplyCustomMapDev(env, ptr);
    return MI_VENC_IOCTL_GetAsyncCustomMap(env, ptr);
}

#define MI_VENC_IOCTL_SELECT(nr, size, func_dev, func)                         \
    static MI_S32 MI_VENC_IOCTL_Nr##nr(MI_DEVICE_Context_t *env, void *ptr)    \
    {                                                                          \
        if (_IOC_SIZE(env->u32Cmd) == (size))                                  \
            return MI_VENC_IOCTL_##func_dev(env, ptr);                         \
        return MI_VENC_IOCTL_##func(env, ptr);                                 \
    }

MI_VENC_IOCTL_SELECT(66, sizeof(MI_VENC_RingPoolGetHandle_t) + 4, GetRingPoolHandle, GetChnDevid)
MI_VENC_IOCTL_SELECT(67, sizeof(MI_VENC_RingPoolGetInfo_t), RingPool_GetRingPoolInfo, GetRingPoolHandle)
MI_VENC_IOCTL_SELECT(69, sizeof(MI_VENC_RingPoolGetHeadRecordDev_t), RingPool_GetHeadRecordDev, RingPool_GetFreeSpace)
MI_VENC_IOCTL_SELECT(72, sizeof(MI_VENC_RingPoolReleaseHeadRecordDev_t), RingPool_ReleaseHeadRecordDev,
                     RingPool_UnFinishTailRecord)
MI_VENC_IOCTL_SELECT(73, sizeof(MI_VENC_SetInputSourceConfig_t) + 4, SetInputSourceConfig, RingPool_ReleaseHeadRecord)
MI_VENC_IOCTL_SELECT(74, sizeof(MI_VENC_CustomMapsDev_t), AllocCustomMapsDev, SetInputSourceConfig)
MI_VENC_IOCTL_SELECT(75, sizeof(MI_VENC_CustomMapDev_t), GetAsyncCustomMapDev, AllocCustomMaps)
MI_VENC_IOCTL_SELECT(77, sizeof(MI_VENC_SetAdvCustRcAttr_t) + 4, SetAdvCustRcAttr, ApplyCustomMap)
MI_VENC_IOCTL_SELECT(78, sizeof(MI_VENC_GetLastHistoStaticInfo_t) + 4, GetLastHistoStaticInfo, SetAdvCustRcAttr)
MI_VENC_IOCTL_SELECT(79, sizeof(MI_VENC_CHN) + 4, FreeCustMap, GetLastHistoStaticInfo)
MI_VENC_IOCTL_SELECT(80, sizeof(MI_VENC_SetSmartDetInfo_t) + 4, SetSmartDetInfo, FreeCustMap)
MI_VENC_IOCTL_SELECT(81, sizeof(MI_VENC_SetIntraRefresh_t) + 4, SetIntraRefresh, SetSmartDetInfo)
MI_VENC_IOCTL_SELECT(82, sizeof(MI_VENC_GetIntraRefresh_t) + 4, GetIntraRefresh, SetIntraRefresh)
MI_VENC_IOCTL_SELECT(83, sizeof(MI_VENC_InitParam_t) + 4, InitDev, GetIntraRefresh)
MI_VENC_IOCTL_SELECT(84, sizeof(MI_VENC_DEV), DeInitDev, InitDev)

static MI_DEVICE_WrapperFunction_t ioctl_table[86] = {
    MI_VENC_IOCTL_SetModParam,
    MI_VENC_IOCTL_GetModParam,
    MI_VENC_IOCTL_CreateChn,
    MI_VENC_IOCTL_DestroyChn,
    MI_VENC_IOCTL_ResetChn,
    MI_VENC_IOCTL_StartRecvPic,
    MI_VENC_IOCTL_StartRecvPicEx,
    MI_VENC_IOCTL_StopRecvPic,
    MI_VENC_IOCTL_Query,
    MI_VENC_IOCTL_SetChnAttr,
    MI_VENC_IOCTL_GetChnAttr,
    MI_VENC_IOCTL_GetStream,
    MI_VENC_IOCTL_ReleaseStream,
    MI_VENC_IOCTL_InsertUserData,
    MI_VENC_IOCTL_SetMaxStreamCnt,
    MI_VENC_IOCTL_GetMaxStreamCnt,
    MI_VENC_IOCTL_RequestIdr,
    MI_VENC_IOCTL_EnableIdr,
    MI_VENC_IOCTL_SetH264IdrPicId,
    MI_VENC_IOCTL_GetH264IdrPicId,
    MI_VENC_IOCTL_GetPollData,
    MI_VENC_IOCTL_PutPollData,
    MI_VENC_IOCTL_SetRoiCfg,
    MI_VENC_IOCTL_GetRoiCfg,
    MI_VENC_IOCTL_SetRoiBgFrameRate,
    MI_VENC_IOCTL_GetRoiBgFrameRate,
    MI_VENC_IOCTL_SetH264SliceSplit,
    MI_VENC_IOCTL_GetH264SliceSplit,
    MI_VENC_IOCTL_SetH264InterPred,
    MI_VENC_IOCTL_GetH264InterPred,
    MI_VENC_IOCTL_SetH264IntraPred,
    MI_VENC_IOCTL_GetH264IntraPred,
    MI_VENC_IOCTL_SetH264Trans,
    MI_VENC_IOCTL_GetH264Trans,
    MI_VENC_IOCTL_SetH264Entropy,
    MI_VENC_IOCTL_GetH264Entropy,
    MI_VENC_IOCTL_SetH264Dblk,
    MI_VENC_IOCTL_GetH264Dblk,
    MI_VENC_IOCTL_SetH264Vui,
    MI_VENC_IOCTL_GetH264Vui,
    MI_VENC_IOCTL_SetH265SliceSplit,
    MI_VENC_IOCTL_GetH265SliceSplit,
    MI_VENC_IOCTL_SetH265InterPred,
    MI_VENC_IOCTL_GetH265InterPred,
    MI_VENC_IOCTL_SetH265IntraPred,
    MI_VENC_IOCTL_GetH265IntraPred,
    MI_VENC_IOCTL_SetH265Trans,
    MI_VENC_IOCTL_GetH265Trans,
    MI_VENC_IOCTL_SetH265Dblk,
    MI_VENC_IOCTL_GetH265Dblk,
    MI_VENC_IOCTL_SetH265Vui,
    MI_VENC_IOCTL_GetH265Vui,
    MI_VENC_IOCTL_SetJpegParam,
    MI_VENC_IOCTL_GetJpegParam,
    MI_VENC_IOCTL_SetRcParam,
    MI_VENC_IOCTL_GetRcParam,
    MI_VENC_IOCTL_SetRefParam,
    MI_VENC_IOCTL_GetRefParam,
    MI_VENC_IOCTL_GetCrop,
    MI_VENC_IOCTL_SetCrop,
    MI_VENC_IOCTL_SetFrameLostStrategy,
    MI_VENC_IOCTL_GetFrameLostStrategy,
    MI_VENC_IOCTL_SetSuperFrameCfg,
    MI_VENC_IOCTL_GetSuperFrameCfg,
    MI_VENC_IOCTL_SetRcPriority,
    MI_VENC_IOCTL_GetRcPriority,
    MI_VENC_IOCTL_Nr66,
    MI_VENC_IOCTL_Nr67,
    MI_VENC_IOCTL_RingPool_GetRingPoolInfo,
    MI_VENC_IOCTL_Nr69,
    MI_VENC_IOCTL_RingPool_GetHeadRecord,
    MI_VENC_IOCTL_RingPool_AppendTailRecord,
    MI_VENC_IOCTL_Nr72,
    MI_VENC_IOCTL_Nr73,
    MI_VENC_IOCTL_Nr74,
    MI_VENC_IOCTL_Nr75,
    MI_VENC_IOCTL_CustomMap,
    MI_VENC_IOCTL_Nr77,
    MI_VENC_IOCTL_Nr78,
    MI_VENC_IOCTL_Nr79,
    MI_VENC_IOCTL_Nr80,
    MI_VENC_IOCTL_Nr81,
    MI_VENC_IOCTL_Nr82,
    MI_VENC_IOCTL_Nr83,
    MI_VENC_IOCTL_Nr84,
    MI_VENC_IOCTL_DeInitDev,
};

static inline void mi_venc_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init Nov 16 2021 18:15:43\n", name);
    MI_VENC_IMPL_Insmod();
}

static void mi_venc_process_init(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    CamOsMutexLock(&mutex);
    MI_VENC_IMPL_Init();
    CamOsMutexUnlock(&mutex);
}

static void mi_venc_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    CamOsMutexLock(&mutex);
    MI_VENC_IMPL_DeInit();
    CamOsMutexUnlock(&mutex);
}

MODULE_LICENSE("Proprietary");
MODULE_AUTHOR("Sigmastar");

static MI_DEVICE_Object_t EXTRA_MODULE_NAME__midevice = {
    .name = "venc",
    .minor = 0,
    .ioctl_table = ioctl_table,
    .table_size = 86,
    .connected = mi_venc_process_init,
    .disconnected = mi_venc_process_exit,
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

MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void)
{
    return debug_level;
}

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
{
    return EXTRA_MODULE_NAME__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance(void)
{
    return &EXTRA_MODULE_NAME__midevice;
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

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd)
{
    int nr = _IOC_NR(cmd);

    if (nr < 86)
        return ioctl_table[nr];
    return NULL;
}

static int __init mi_venc_module_init(void)
{
    INIT_LIST_HEAD(&EXTRA_MODULE_NAME__midevice.list);
    CamOsMutexInit(&mutex);
    EXTRA_MODULE_NAME__midevice.dir = proc_mkdir("mi_venc", MI_DEVICE_GetProcModuleDir());
    debug_level_file = proc_create_data("debug_level", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_number_ops, &debug_level);
    debug_file_file = proc_create_data("debug_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_file_ops, debug_file);
    debug_func_file = proc_create_data("debug_func", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_func_ops, debug_func);
    module_version_file = proc_create_data("module_version_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_version_ops,
                                           "Sigmastar Module mi_venc version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181542");
    mi_venc_insmod(EXTRA_MODULE_NAME__midevice.name);
    return MI_DEVICE_Register(&EXTRA_MODULE_NAME__midevice);
}

static void __exit mi_venc_module_exit(void)
{
    proc_remove(debug_level_file);
    proc_remove(debug_file_file);
    proc_remove(debug_func_file);
    proc_remove(module_version_file);
    proc_remove(EXTRA_MODULE_NAME__midevice.dir);
    CamOsMutexDestroy(&mutex);
    MI_DEVICE_Unregister(&EXTRA_MODULE_NAME__midevice);
}

module_init(mi_venc_module_init);
module_exit(mi_venc_module_exit);
