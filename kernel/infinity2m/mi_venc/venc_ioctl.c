#include <linux/delay.h>
#include <linux/jiffies.h>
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
#include "mi_module.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_venc_datatype.h"
#include "venc_ioctl.h"
#include "mi_print.h"
#include "mi_venc_impl.h"

static inline MI_S32 MI_VENC_IOCTL_RingPool_GetFreeSpace(MI_DEVICE_Context_t *env, void *ptr);

static DEFINE_MUTEX(mutex);
static MI_U32 u32OpenCnt;
static MI_COMMON_Client_t *apstChnOwner[VENC_MAX_CHN_NUM];
static MI_COMMON_Client_t stGone;  /* owner of the channels whose program is gone */
static MI_COMMON_Client_t *pstInitClient;

/* With the mutex held; it is released while the encoder finishes its pictures.
   Returns TRUE when a channel could not be destroyed. */
static MI_BOOL mi_venc_destroy_abandoned(void)
{
    unsigned long end = jiffies + HZ;
    MI_BOOL bForce, bLeft;
    MI_VENC_CHN VeChn;

    while (1)
    {
        bForce = time_after(jiffies, end);
        bLeft = FALSE;
        for (VeChn = 0; VeChn < VENC_MAX_CHN_NUM; VeChn++)
        {
            if (apstChnOwner[VeChn] != &stGone)
            {
                continue;
            }
            if (MI_VENC_IMPL_DestroyAbandonedChn(VeChn, bForce) == MI_SUCCESS)
            {
                apstChnOwner[VeChn] = NULL;
            }
            else
            {
                bLeft = TRUE;
            }
        }
        if (!bLeft || bForce)
        {
            return bLeft;
        }
        mutex_unlock(&mutex);
        msleep(10);
        mutex_lock(&mutex);
    }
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
    MI_VENC_CreateChn_t *pstCreateChn = (MI_VENC_CreateChn_t *)ptr;
    MI_VENC_CHN VeChn = pstCreateChn->VeChn;
    MI_VENC_ChnAttr_t *pstAttr = &pstCreateChn->stAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(102, "Ch %d.\n", VeChn);
    if (VeChn >= 0 && VeChn < VENC_MAX_CHN_NUM && apstChnOwner[VeChn] == &stGone)
    {
        mi_venc_destroy_abandoned();
        if (apstChnOwner[VeChn] == &stGone)
        {
            return MI_ERR_VENC_BUSY;
        }
    }
    s32Ret = MI_VENC_IMPL_CreateChn(VeChn, pstAttr);
    if (s32Ret == MI_SUCCESS && !apstChnOwner[VeChn])
    {
        apstChnOwner[VeChn] = env->pstClient;
    }
    if (s32Ret == MI_SUCCESS && !pstInitClient)
    {
        pstInitClient = env->pstClient;
    }
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_DestroyChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_CHN VeChn = *(MI_VENC_CHN *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(116, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_DestroyChn(VeChn);
    if (s32Ret == MI_SUCCESS)
    {
        apstChnOwner[VeChn] = NULL;
    }
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_ResetChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_CHN VeChn = *(MI_VENC_CHN *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(128, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_ResetChn(VeChn);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_StartRecvPic(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_CHN VeChn = *(MI_VENC_CHN *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(140, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_StartRecvPic(VeChn);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_StartRecvPicEx(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_StartRecvPicEx_t *pstStartRecvPicEx = (MI_VENC_StartRecvPicEx_t *)ptr;
    MI_VENC_CHN VeChn = pstStartRecvPicEx->VeChn;
    MI_VENC_RecvPicParam_t *pstRecvParam = &pstStartRecvPicEx->stRecvParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(154, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_StartRecvPicEx(VeChn, pstRecvParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_StopRecvPic(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_CHN VeChn = *(MI_VENC_CHN *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(166, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_StopRecvPic(VeChn);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_Query(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_Query_t *pstQuery = (MI_VENC_Query_t *)ptr;
    MI_VENC_CHN VeChn = pstQuery->VeChn;
    MI_VENC_ChnStat_t *pstStat = &pstQuery->stStat;

    AUTO_LOCK(env, mutex);
    DBG_INFO(180, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_Query(VeChn, pstStat);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetChnAttr_t *pstSetChnAttr = (MI_VENC_SetChnAttr_t *)ptr;
    MI_VENC_CHN VeChn = pstSetChnAttr->VeChn;
    MI_VENC_ChnAttr_t *pstAttr = &pstSetChnAttr->stAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(194, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetChnAttr(VeChn, pstAttr);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetChnAttr_t *pstGetChnAttr = (MI_VENC_GetChnAttr_t *)ptr;
    MI_VENC_CHN VeChn = pstGetChnAttr->VeChn;
    MI_VENC_ChnAttr_t *pstAttr = &pstGetChnAttr->stAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(208, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetChnAttr(VeChn, pstAttr);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetStream(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetStream_t *pstGetStream = (MI_VENC_GetStream_t *)ptr;
    MI_VENC_CHN VeChn = pstGetStream->VeChn;
    MI_VENC_Stream_t *pstStream = &pstGetStream->stStream;
    MI_S32 s32MilliSec = pstGetStream->s32MilliSec;

    AUTO_LOCK(env, mutex);
    DBG_INFO(223, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetStream(VeChn, pstStream, s32MilliSec);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_ReleaseStream(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_ReleaseStream_t *pstReleaseStream = (MI_VENC_ReleaseStream_t *)ptr;
    MI_VENC_CHN VeChn = pstReleaseStream->VeChn;
    MI_VENC_Stream_t *pstStream = &pstReleaseStream->stStream;

    AUTO_LOCK(env, mutex);
    DBG_INFO(237, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_ReleaseStream(VeChn, pstStream);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_InsertUserData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_InsertUserData_t *pstInsertUserData = (MI_VENC_InsertUserData_t *)ptr;
    MI_VENC_CHN VeChn = pstInsertUserData->VeChn;
    MI_U8 *pu8Data = pstInsertUserData->u8Data;
    MI_U32 u32Len = pstInsertUserData->u32Len;

    AUTO_LOCK(env, mutex);
    DBG_INFO(252, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_InsertUserData(VeChn, pu8Data, u32Len);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetMaxStreamCnt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetMaxStreamCnt_t *pstSetMaxStreamCnt = (MI_VENC_SetMaxStreamCnt_t *)ptr;
    MI_VENC_CHN VeChn = pstSetMaxStreamCnt->VeChn;
    MI_U32 u32MaxStrmCnt = pstSetMaxStreamCnt->u32MaxStrmCnt;

    AUTO_LOCK(env, mutex);
    DBG_INFO(266, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetMaxStreamCnt(VeChn, u32MaxStrmCnt);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetMaxStreamCnt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetMaxStreamCnt_t *pstGetMaxStreamCnt = (MI_VENC_GetMaxStreamCnt_t *)ptr;
    MI_VENC_CHN VeChn = pstGetMaxStreamCnt->VeChn;
    MI_U32 *pu32MaxStrmCnt = &pstGetMaxStreamCnt->u32MaxStrmCnt;

    AUTO_LOCK(env, mutex);
    DBG_INFO(280, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetMaxStreamCnt(VeChn, pu32MaxStrmCnt);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_RequestIdr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_RequestIdr_t *pstRequestIdr = (MI_VENC_RequestIdr_t *)ptr;
    MI_VENC_CHN VeChn = pstRequestIdr->VeChn;
    MI_BOOL bInstant = pstRequestIdr->bInstant;

    AUTO_LOCK(env, mutex);
    DBG_INFO(294, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_RequestIdr(VeChn, bInstant);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_EnableIdr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_EnableIdr_t *pstEnableIdr = (MI_VENC_EnableIdr_t *)ptr;
    MI_VENC_CHN VeChn = pstEnableIdr->VeChn;
    MI_BOOL bEnableIdr = pstEnableIdr->bEnableIdr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(308, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_EnableIdr(VeChn, bEnableIdr);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264IdrPicId(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetH264IdrPicId_t *pstSetH264IdrPicId = (MI_VENC_SetH264IdrPicId_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264IdrPicId->VeChn;
    MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg = &pstSetH264IdrPicId->stH264eIdrPicIdCfg;

    AUTO_LOCK(env, mutex);
    DBG_INFO(322, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetH264IdrPicId(VeChn, pstH264eIdrPicIdCfg);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264IdrPicId(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetH264IdrPicId_t *pstGetH264IdrPicId = (MI_VENC_GetH264IdrPicId_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264IdrPicId->VeChn;
    MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg = &pstGetH264IdrPicId->stH264eIdrPicIdCfg;

    AUTO_LOCK(env, mutex);
    DBG_INFO(336, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetH264IdrPicId(VeChn, pstH264eIdrPicIdCfg);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetRoiCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetRoiCfg_t *pstSetRoiCfg = (MI_VENC_SetRoiCfg_t *)ptr;
    MI_VENC_CHN VeChn = pstSetRoiCfg->VeChn;
    MI_VENC_RoiCfg_t *pstVencRoiCfg = &pstSetRoiCfg->stVencRoiCfg;

    AUTO_LOCK(env, mutex);
    DBG_INFO(350, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetRoiCfg(VeChn, pstVencRoiCfg);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetRoiCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetRoiCfg_t *pstGetRoiCfg = (MI_VENC_GetRoiCfg_t *)ptr;
    MI_VENC_CHN VeChn = pstGetRoiCfg->VeChn;
    MI_U32 u32Index = pstGetRoiCfg->u32Index;
    MI_VENC_RoiCfg_t *pstVencRoiCfg = &pstGetRoiCfg->stVencRoiCfg;

    AUTO_LOCK(env, mutex);
    DBG_INFO(365, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetRoiCfg(VeChn, u32Index, pstVencRoiCfg);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetRoiBgFrameRate(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetRoiBgFrameRate_t *pstSetRoiBgFrameRate = (MI_VENC_SetRoiBgFrameRate_t *)ptr;
    MI_VENC_CHN VeChn = pstSetRoiBgFrameRate->VeChn;
    MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate = &pstSetRoiBgFrameRate->pstRoiBgFrmRate;

    AUTO_LOCK(env, mutex);
    DBG_INFO(379, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetRoiBgFrameRate(VeChn, pstRoiBgFrmRate);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetRoiBgFrameRate(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetRoiBgFrameRate_t *pstGetRoiBgFrameRate = (MI_VENC_GetRoiBgFrameRate_t *)ptr;
    MI_VENC_CHN VeChn = pstGetRoiBgFrameRate->VeChn;
    MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate = &pstGetRoiBgFrameRate->stRoiBgFrmRate;

    AUTO_LOCK(env, mutex);
    DBG_INFO(393, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetRoiBgFrameRate(VeChn, pstRoiBgFrmRate);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetH264SliceSplit_t *pstSetH264SliceSplit = (MI_VENC_SetH264SliceSplit_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264SliceSplit->VeChn;
    MI_VENC_ParamH264SliceSplit_t *pstSliceSplit = &pstSetH264SliceSplit->stSliceSplit;

    AUTO_LOCK(env, mutex);
    DBG_INFO(407, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetH264SliceSplit(VeChn, pstSliceSplit);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetH264SliceSplit_t *pstGetH264SliceSplit = (MI_VENC_GetH264SliceSplit_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264SliceSplit->VeChn;
    MI_VENC_ParamH264SliceSplit_t *pstSliceSplit = &pstGetH264SliceSplit->stSliceSplit;

    AUTO_LOCK(env, mutex);
    DBG_INFO(421, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetH264SliceSplit(VeChn, pstSliceSplit);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264InterPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetH264InterPred_t *pstSetH264InterPred = (MI_VENC_SetH264InterPred_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264InterPred->VeChn;
    MI_VENC_ParamH264InterPred_t *pstH264InterPred = &pstSetH264InterPred->stH264InterPred;

    AUTO_LOCK(env, mutex);
    DBG_INFO(435, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetH264InterPred(VeChn, pstH264InterPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264InterPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetH264InterPred_t *pstGetH264InterPred = (MI_VENC_GetH264InterPred_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264InterPred->VeChn;
    MI_VENC_ParamH264InterPred_t *pstH264InterPred = &pstGetH264InterPred->stH264InterPred;

    AUTO_LOCK(env, mutex);
    DBG_INFO(449, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetH264InterPred(VeChn, pstH264InterPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264IntraPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetH264IntraPred_t *pstSetH264IntraPred = (MI_VENC_SetH264IntraPred_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264IntraPred->VeChn;
    MI_VENC_ParamH264IntraPred_t *pstH264IntraPred = &pstSetH264IntraPred->stH264IntraPred;

    AUTO_LOCK(env, mutex);
    DBG_INFO(463, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetH264IntraPred(VeChn, pstH264IntraPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264IntraPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetH264IntraPred_t *pstGetH264IntraPred = (MI_VENC_GetH264IntraPred_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264IntraPred->VeChn;
    MI_VENC_ParamH264IntraPred_t *pstH264IntraPred = &pstGetH264IntraPred->stH264IntraPred;

    AUTO_LOCK(env, mutex);
    DBG_INFO(477, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetH264IntraPred(VeChn, pstH264IntraPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetH264Trans_t *pstSetH264Trans = (MI_VENC_SetH264Trans_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264Trans->VeChn;
    MI_VENC_ParamH264Trans_t *pstH264Trans = &pstSetH264Trans->stH264Trans;

    AUTO_LOCK(env, mutex);
    DBG_INFO(491, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetH264Trans(VeChn, pstH264Trans);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetH264Trans_t *pstGetH264Trans = (MI_VENC_GetH264Trans_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264Trans->VeChn;
    MI_VENC_ParamH264Trans_t *pstH264Trans = &pstGetH264Trans->stH264Trans;

    AUTO_LOCK(env, mutex);
    DBG_INFO(505, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetH264Trans(VeChn, pstH264Trans);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264Entropy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetH264Entropy_t *pstSetH264Entropy = (MI_VENC_SetH264Entropy_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264Entropy->VeChn;
    MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc = &pstSetH264Entropy->stH264EntropyEnc;

    AUTO_LOCK(env, mutex);
    DBG_INFO(519, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetH264Entropy(VeChn, pstH264EntropyEnc);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264Entropy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetH264Entropy_t *pstGetH264Entropy = (MI_VENC_GetH264Entropy_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264Entropy->VeChn;
    MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc = &pstGetH264Entropy->stH264EntropyEnc;

    AUTO_LOCK(env, mutex);
    DBG_INFO(533, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetH264Entropy(VeChn, pstH264EntropyEnc);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetH264Dblk_t *pstSetH264Dblk = (MI_VENC_SetH264Dblk_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264Dblk->VeChn;
    MI_VENC_ParamH264Dblk_t *pstH264Dblk = &pstSetH264Dblk->stH264Dblk;

    AUTO_LOCK(env, mutex);
    DBG_INFO(547, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetH264Dblk(VeChn, pstH264Dblk);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetH264Dblk_t *pstGetH264Dblk = (MI_VENC_GetH264Dblk_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264Dblk->VeChn;
    MI_VENC_ParamH264Dblk_t *pstH264Dblk = &pstGetH264Dblk->stH264Dblk;

    AUTO_LOCK(env, mutex);
    DBG_INFO(561, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetH264Dblk(VeChn, pstH264Dblk);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH264Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetH264Vui_t *pstSetH264Vui = (MI_VENC_SetH264Vui_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH264Vui->VeChn;
    MI_VENC_ParamH264Vui_t *pstH264Vui = &pstSetH264Vui->stH264Vui;

    AUTO_LOCK(env, mutex);
    DBG_INFO(575, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetH264Vui(VeChn, pstH264Vui);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH264Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetH264Vui_t *pstGetH264Vui = (MI_VENC_GetH264Vui_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH264Vui->VeChn;
    MI_VENC_ParamH264Vui_t *pstH264Vui = &pstGetH264Vui->stH264Vui;

    AUTO_LOCK(env, mutex);
    DBG_INFO(589, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetH264Vui(VeChn, pstH264Vui);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH265SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetH265SliceSplit_t *pstSetH265SliceSplit = (MI_VENC_SetH265SliceSplit_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH265SliceSplit->VeChn;
    MI_VENC_ParamH265SliceSplit_t *pstSliceSplit = &pstSetH265SliceSplit->stSliceSplit;

    AUTO_LOCK(env, mutex);
    DBG_INFO(602, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetH265SliceSplit(VeChn, pstSliceSplit);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH265SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetH265SliceSplit_t *pstGetH265SliceSplit = (MI_VENC_GetH265SliceSplit_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH265SliceSplit->VeChn;
    MI_VENC_ParamH265SliceSplit_t *pstSliceSplit = &pstGetH265SliceSplit->stSliceSplit;

    AUTO_LOCK(env, mutex);
    DBG_INFO(616, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetH265SliceSplit(VeChn, pstSliceSplit);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH265InterPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetH265InterPred_t *pstSetH265InterPred = (MI_VENC_SetH265InterPred_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH265InterPred->VeChn;
    MI_VENC_ParamH265InterPred_t *pstH265InterPred = &pstSetH265InterPred->stH265InterPred;

    AUTO_LOCK(env, mutex);
    DBG_INFO(630, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetH265InterPred(VeChn, pstH265InterPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH265InterPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetH265InterPred_t *pstGetH265InterPred = (MI_VENC_GetH265InterPred_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH265InterPred->VeChn;
    MI_VENC_ParamH265InterPred_t *pstH265InterPred = &pstGetH265InterPred->stH265InterPred;

    AUTO_LOCK(env, mutex);
    DBG_INFO(644, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetH265InterPred(VeChn, pstH265InterPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH265IntraPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetH265IntraPred_t *pstSetH265IntraPred = (MI_VENC_SetH265IntraPred_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH265IntraPred->VeChn;
    MI_VENC_ParamH265IntraPred_t *pstH265IntraPred = &pstSetH265IntraPred->stH265IntraPred;

    AUTO_LOCK(env, mutex);
    DBG_INFO(658, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetH265IntraPred(VeChn, pstH265IntraPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH265IntraPred(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetH265IntraPred_t *pstGetH265IntraPred = (MI_VENC_GetH265IntraPred_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH265IntraPred->VeChn;
    MI_VENC_ParamH265IntraPred_t *pstH265IntraPred = &pstGetH265IntraPred->stH265IntraPred;

    AUTO_LOCK(env, mutex);
    DBG_INFO(672, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetH265IntraPred(VeChn, pstH265IntraPred);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH265Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetH265Trans_t *pstSetH265Trans = (MI_VENC_SetH265Trans_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH265Trans->VeChn;
    MI_VENC_ParamH265Trans_t *pstH265Trans = &pstSetH265Trans->stH265Trans;

    AUTO_LOCK(env, mutex);
    DBG_INFO(686, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetH265Trans(VeChn, pstH265Trans);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH265Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetH265Trans_t *pstGetH265Trans = (MI_VENC_GetH265Trans_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH265Trans->VeChn;
    MI_VENC_ParamH265Trans_t *pstH265Trans = &pstGetH265Trans->stH265Trans;

    AUTO_LOCK(env, mutex);
    DBG_INFO(700, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetH265Trans(VeChn, pstH265Trans);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH265Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetH265Dblk_t *pstSetH265Dblk = (MI_VENC_SetH265Dblk_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH265Dblk->VeChn;
    MI_VENC_ParamH265Dblk_t *pstH265Dblk = &pstSetH265Dblk->stH265Dblk;

    AUTO_LOCK(env, mutex);
    DBG_INFO(714, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetH265Dblk(VeChn, pstH265Dblk);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH265Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetH265Dblk_t *pstGetH265Dblk = (MI_VENC_GetH265Dblk_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH265Dblk->VeChn;
    MI_VENC_ParamH265Dblk_t *pstH265Dblk = &pstGetH265Dblk->stH265Dblk;

    AUTO_LOCK(env, mutex);
    DBG_INFO(728, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetH265Dblk(VeChn, pstH265Dblk);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetH265Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetH265Vui_t *pstSetH265Vui = (MI_VENC_SetH265Vui_t *)ptr;
    MI_VENC_CHN VeChn = pstSetH265Vui->VeChn;
    MI_VENC_ParamH265Vui_t *pstH265Vui = &pstSetH265Vui->stH265Vui;

    AUTO_LOCK(env, mutex);
    DBG_INFO(742, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetH265Vui(VeChn, pstH265Vui);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetH265Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetH265Vui_t *pstGetH265Vui = (MI_VENC_GetH265Vui_t *)ptr;
    MI_VENC_CHN VeChn = pstGetH265Vui->VeChn;
    MI_VENC_ParamH265Vui_t *pstH265Vui = &pstGetH265Vui->stH265Vui;

    AUTO_LOCK(env, mutex);
    DBG_INFO(756, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetH265Vui(VeChn, pstH265Vui);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetJpegParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetJpegParam_t *pstSetJpegParam = (MI_VENC_SetJpegParam_t *)ptr;
    MI_VENC_CHN VeChn = pstSetJpegParam->VeChn;
    MI_VENC_ParamJpeg_t *pstJpegParam = &pstSetJpegParam->stParamJpeg;

    AUTO_LOCK(env, mutex);
    DBG_INFO(769, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetJpegParam(VeChn, pstJpegParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetJpegParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetJpegParam_t *pstGetJpegParam = (MI_VENC_GetJpegParam_t *)ptr;
    MI_VENC_CHN VeChn = pstGetJpegParam->VeChn;
    MI_VENC_ParamJpeg_t *pstJpegParam = &pstGetJpegParam->stParamJpeg;

    AUTO_LOCK(env, mutex);
    DBG_INFO(783, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetJpegParam(VeChn, pstJpegParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetRcParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetRcParam_t *pstSetRcParam = (MI_VENC_SetRcParam_t *)ptr;
    MI_VENC_CHN VeChn = pstSetRcParam->VeChn;
    MI_VENC_RcParam_t *pstRcParam = &pstSetRcParam->stRcParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(797, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetRcParam(VeChn, pstRcParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetRcParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetRcParam_t *pstGetRcParam = (MI_VENC_GetRcParam_t *)ptr;
    MI_VENC_CHN VeChn = pstGetRcParam->VeChn;
    MI_VENC_RcParam_t *pstRcParam = &pstGetRcParam->stRcParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(811, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetRcParam(VeChn, pstRcParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetRefParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetRefParam_t *pstSetRefParam = (MI_VENC_SetRefParam_t *)ptr;
    MI_VENC_CHN VeChn = pstSetRefParam->VeChn;
    MI_VENC_ParamRef_t *pstRefParam = &pstSetRefParam->stRefParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(825, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetRefParam(VeChn, pstRefParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetRefParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetRefParam_t *pstGetRefParam = (MI_VENC_GetRefParam_t *)ptr;
    MI_VENC_CHN VeChn = pstGetRefParam->VeChn;
    MI_VENC_ParamRef_t *pstRefParam = &pstGetRefParam->stRefParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(839, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetRefParam(VeChn, pstRefParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetCrop_t *pstSetCrop = (MI_VENC_SetCrop_t *)ptr;
    MI_VENC_CHN VeChn = pstSetCrop->VeChn;
    MI_VENC_CropCfg_t *pstCropCfg = &pstSetCrop->stCropCfg;

    AUTO_LOCK(env, mutex);
    DBG_INFO(853, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetCrop(VeChn, pstCropCfg);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetCrop_t *pstGetCrop = (MI_VENC_GetCrop_t *)ptr;
    MI_VENC_CHN VeChn = pstGetCrop->VeChn;
    MI_VENC_CropCfg_t *pstCropCfg = &pstGetCrop->stCropCfg;

    AUTO_LOCK(env, mutex);
    DBG_INFO(867, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetCrop(VeChn, pstCropCfg);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetFrameLostStrategy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetFrameLostStrategy_t *pstSetFrameLostStrategy = (MI_VENC_SetFrameLostStrategy_t *)ptr;
    MI_VENC_CHN VeChn = pstSetFrameLostStrategy->VeChn;
    MI_VENC_ParamFrameLost_t *pstFrmLostParam = &pstSetFrameLostStrategy->stFrmLostParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(881, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetFrameLostStrategy(VeChn, pstFrmLostParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetFrameLostStrategy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetFrameLostStrategy_t *pstGetFrameLostStrategy = (MI_VENC_GetFrameLostStrategy_t *)ptr;
    MI_VENC_CHN VeChn = pstGetFrameLostStrategy->VeChn;
    MI_VENC_ParamFrameLost_t *pstFrmLostParam = &pstGetFrameLostStrategy->stFrmLostParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(895, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetFrameLostStrategy(VeChn, pstFrmLostParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetSuperFrameCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetSuperFrameCfg_t *pstSetSuperFrameCfg = (MI_VENC_SetSuperFrameCfg_t *)ptr;
    MI_VENC_CHN VeChn = pstSetSuperFrameCfg->VeChn;
    MI_VENC_SuperFrameCfg_t *pstSuperFrmParam = &pstSetSuperFrameCfg->stSuperFrmParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(909, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetSuperFrameCfg(VeChn, pstSuperFrmParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetSuperFrameCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetSuperFrameCfg_t *pstGetSuperFrameCfg = (MI_VENC_GetSuperFrameCfg_t *)ptr;
    MI_VENC_CHN VeChn = pstGetSuperFrameCfg->VeChn;
    MI_VENC_SuperFrameCfg_t *pstSuperFrmParam = &pstGetSuperFrameCfg->stSuperFrmParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(923, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetSuperFrameCfg(VeChn, pstSuperFrmParam);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetRcPriority(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetRcPriority_t *pstSetRcPriority = (MI_VENC_SetRcPriority_t *)ptr;
    MI_VENC_CHN VeChn = pstSetRcPriority->VeChn;
    MI_VENC_RcPriority_e *peRcPriority = &pstSetRcPriority->eRcPriority;

    AUTO_LOCK(env, mutex);
    DBG_INFO(937, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetRcPriority(VeChn, peRcPriority);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetRcPriority(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetRcPriority_t *pstGetRcPriority = (MI_VENC_GetRcPriority_t *)ptr;
    MI_VENC_CHN VeChn = pstGetRcPriority->VeChn;
    MI_VENC_RcPriority_e *peRcPriority = &pstGetRcPriority->eRcPriority;

    AUTO_LOCK(env, mutex);
    DBG_INFO(951, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetRcPriority(VeChn, peRcPriority);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetChnDevid(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetChnDevid_t *pstGetChnDevid = (MI_VENC_GetChnDevid_t *)ptr;
    MI_VENC_CHN VeChn = pstGetChnDevid->VeChn;
    MI_U32 *pu32Devid = &pstGetChnDevid->u32DevId;

    AUTO_LOCK(env, mutex);
    DBG_INFO(965, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetChnDevid(VeChn, pu32Devid);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetRingPoolHandle(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_RingPoolGetHandle_t *pstGetRingPoolHandle = (MI_VENC_RingPoolGetHandle_t *)ptr;
    MI_VENC_CHN VeChn = pstGetRingPoolHandle->u32ChnId;

    AUTO_LOCK(env, mutex);
    DBG_INFO(978, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetRingPoolHandle(VeChn, &pstGetRingPoolHandle->hHandle);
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
    if (!MI_VENC_IMPL_IsRingPoolHandle(pstGetRingPoolInfo->hHandle))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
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

    AUTO_LOCK(env, mutex);
    if (!MI_VENC_IMPL_IsRingPoolHandle(pRingPoolGetHeadRecord->hHandle))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    memset(&stRingPoolRecord, 0, sizeof(stRingPoolRecord));
    s32Ret = mi_sys_RingPool_GetHeadRecordTimeout((MI_SYS_RINGPOOL_HANDLE)pRingPoolGetHeadRecord->hHandle, &stRingPoolRecord, TRUE,
                                                  pRingPoolGetHeadRecord->u32MaxMsToWait);
    pRingPoolGetHeadRecord->bEndOfStream = stRingPoolRecord.bEndOfStream;
    pRingPoolGetHeadRecord->PA = stRingPoolRecord.PA;
    pRingPoolGetHeadRecord->u32Length = stRingPoolRecord.u32Length;
    pRingPoolGetHeadRecord->u64ExtFlags = stRingPoolRecord.u64ExtFlags;
    pRingPoolGetHeadRecord->u64Pts = stRingPoolRecord.u64Pts;
    pRingPoolGetHeadRecord->u64SeqNum = stRingPoolRecord.u64SeqNum;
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
    MI_HANDLE *phHandle = (MI_HANDLE *)ptr;

    AUTO_LOCK(env, mutex);
    if (!MI_VENC_IMPL_IsRingPoolHandle(*phHandle))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    s32Ret = mi_sys_RingPool_ReleaseHeadRecord((MI_SYS_RINGPOOL_HANDLE)*phHandle, FALSE);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetPollData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetPollData_t *arg = (MI_VENC_GetPollData_t *)ptr;
    MI_VENC_CHN VeChn = arg->VeChn;
    void *pPrivateData = NULL;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_GetPollData(VeChn, &pPrivateData);
    arg->pPrivateData = pPrivateData;
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_PutPollData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_S32 *s32Fd = (MI_S32 *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VENC_IMPL_PutPollData(*s32Fd);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetInputSourceConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetInputSourceConfig_t *pstSetInputSourceConfig = (MI_VENC_SetInputSourceConfig_t *)ptr;
    MI_VENC_CHN VeChn = pstSetInputSourceConfig->VeChn;
    MI_VENC_InputSourceConfig_t *pstInputSourceConfig = &pstSetInputSourceConfig->stInputSourceConfig;

    AUTO_LOCK(env, mutex);
    DBG_INFO(1082, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetInputSourceConfig(VeChn, pstInputSourceConfig);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetRuntimeRes(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetRuntimeRes_t *pstGetRuntimeRes = (MI_VENC_GetRuntimeRes_t *)ptr;
    MI_VENC_CHN VeChn = pstGetRuntimeRes->VeChn;
    MI_VENC_RuntimeRes_t *pstRuntimeRes = &pstGetRuntimeRes->stRuntimeRes;

    AUTO_LOCK(env, mutex);
    DBG_INFO(1095, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetRuntimeRes(VeChn, pstRuntimeRes);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_ApplyCustomMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_ApplyCustomMap_t *pstApplyCustomMap = (MI_VENC_ApplyCustomMap_t *)ptr;
    MI_VENC_CHN VeChn = pstApplyCustomMap->VeChn;
    MI_VENC_ApplyMap_t *stApplyMap = &pstApplyCustomMap->stApplyMap;

    AUTO_LOCK(env, mutex);
    DBG_INFO(1108, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_ApplyCustomMap(VeChn, stApplyMap);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_GetLastHistoStaticInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetLastHistoStaticInfo_t *pstGetLastHistoStaticInfo = (MI_VENC_GetLastHistoStaticInfo_t *)ptr;
    MI_VENC_CHN VeChn = pstGetLastHistoStaticInfo->VeChn;
    MI_VENC_FrameHistoStaticInfo_t *pstFrameHistoStaticInfo = &pstGetLastHistoStaticInfo->stFrameHistoStaticInfo;

    AUTO_LOCK(env, mutex);
    DBG_INFO(1121, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_GetLastHistoStaticInfo(VeChn, pstFrameHistoStaticInfo);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetAdvCustRcAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetAdvCustRcAttr_t *pstSetAdvCustRcAttr = (MI_VENC_SetAdvCustRcAttr_t *)ptr;
    MI_VENC_CHN VeChn = pstSetAdvCustRcAttr->VeChn;
    MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr = &pstSetAdvCustRcAttr->stAdvCustRcAttr;
    MI_VENC_CustMapInfo_t *pstCustMapInfo = &pstSetAdvCustRcAttr->stCustMapInfo;

    AUTO_LOCK(env, mutex);
    DBG_INFO(1135, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetAdvCustRcAttr(VeChn, pstAdvCustRcAttr, pstCustMapInfo);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_FreeCustMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_CHN VeChn = *(MI_VENC_CHN *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(1146, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_FreeCustMap(VeChn);
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_SetSmartDetInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_SetSmartDetInfo_t *pstSetSmartDetInfo = (MI_VENC_SetSmartDetInfo_t *)ptr;
    MI_VENC_CHN VeChn = pstSetSmartDetInfo->VeChn;
    MI_VENC_SmartDetInfo_t *pstSmartDetInfo = &pstSetSmartDetInfo->stSmartDetInfo;

    AUTO_LOCK(env, mutex);
    DBG_INFO(1159, "Ch %d.\n", VeChn);
    s32Ret = MI_VENC_IMPL_SetSmartDetInfo(VeChn, pstSmartDetInfo);
    return s32Ret;
}

/* The device is there since the first open. The largest picture is for H.264 and H.265 only. */
static MI_S32 MI_VENC_IOCTL_InitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mutex);
    if (pstInitClient)
    {
        DBG_WRN(9618, "Dev has already init\n");
        return MI_ERR_VENC_NOT_PERM;
    }
    pstInitClient = env->pstClient;
    return MI_SUCCESS;
}

static MI_BOOL mi_venc_same_program(const MI_COMMON_Client_t *pstA, const MI_COMMON_Client_t *pstB)
{
    return pstA == pstB || pstA->pid == pstB->pid;
}

static MI_S32 MI_VENC_IOCTL_DeInitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_BOOL bOwner = FALSE;
    MI_VENC_CHN VeChn;

    AUTO_LOCK(env, mutex);
    if (pstInitClient)
    {
        if (!mi_venc_same_program(pstInitClient, env->pstClient))
        {
            return MI_ERR_VENC_NOT_PERM;
        }
        bOwner = TRUE;
    }
    for (VeChn = 0; VeChn < VENC_MAX_CHN_NUM; VeChn++)
    {
        if (!apstChnOwner[VeChn] || apstChnOwner[VeChn] == &stGone)
        {
            continue;
        }
        if (!mi_venc_same_program(apstChnOwner[VeChn], env->pstClient))
        {
            return MI_ERR_VENC_NOT_PERM;
        }
        bOwner = TRUE;
    }
    /* the program that called InitDev may be gone, then a channel of one's own is enough */
    if (!bOwner)
    {
        return MI_ERR_VENC_NOT_PERM;
    }

    pstInitClient = env->pstClient;
    for (VeChn = 0; VeChn < VENC_MAX_CHN_NUM; VeChn++)
    {
        if (apstChnOwner[VeChn] && apstChnOwner[VeChn] != &stGone)
        {
            MI_VENC_IMPL_AbandonChn(VeChn);
            apstChnOwner[VeChn] = &stGone;
        }
    }
    if (mi_venc_destroy_abandoned())
    {
        return MI_ERR_VENC_BUSY;
    }
    /* the mutex was released meanwhile */
    if (pstInitClient == env->pstClient)
    {
        pstInitClient = NULL;
    }
    return MI_SUCCESS;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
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
    MI_VENC_IOCTL_GetChnDevid,
    MI_VENC_IOCTL_GetRingPoolHandle,
    MI_VENC_IOCTL_RingPool_GetRingPoolInfo,
    MI_VENC_IOCTL_RingPool_GetFreeSpace,
    MI_VENC_IOCTL_RingPool_GetHeadRecord,
    MI_VENC_IOCTL_RingPool_AppendTailRecord,
    MI_VENC_IOCTL_RingPool_UnFinishTailRecord,
    MI_VENC_IOCTL_RingPool_ReleaseHeadRecord,
    MI_VENC_IOCTL_SetInputSourceConfig,
    MI_VENC_IOCTL_GetRuntimeRes,
    MI_VENC_IOCTL_ApplyCustomMap,
    MI_VENC_IOCTL_SetAdvCustRcAttr,
    MI_VENC_IOCTL_GetLastHistoStaticInfo,
    MI_VENC_IOCTL_FreeCustMap,
    MI_VENC_IOCTL_SetSmartDetInfo,
    [83] = MI_VENC_IOCTL_InitDev,
    [84] = MI_VENC_IOCTL_DeInitDev,
};

static inline void mi_venc_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init Mar 12 2020 15:20:10\n", name);
}

static void mi_venc_process_init(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    mutex_lock(&mutex);
    u32OpenCnt++;
    MI_VENC_IMPL_Init();
    mutex_unlock(&mutex);
}

static void mi_venc_process_exit(MI_COMMON_Client_t *client)
{
    static MI_BOOL bHeld;
    MI_VENC_CHN VeChn;
    MI_BOOL bLeft;

    MI_COMMON_Print("client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    mutex_lock(&mutex);
    for (VeChn = 0; VeChn < VENC_MAX_CHN_NUM; VeChn++)
    {
        if (apstChnOwner[VeChn] == client)
        {
            MI_VENC_IMPL_AbandonChn(VeChn);
            apstChnOwner[VeChn] = &stGone;
        }
    }
    if (pstInitClient == client)
    {
        pstInitClient = NULL;
    }
    bLeft = mi_venc_destroy_abandoned();
    /* the encoder still writes to such a channel: keep it and the module, a later close tries again */
    if (bLeft && !bHeld)
    {
        __module_get(THIS_MODULE);
    }
    if (!bLeft && bHeld)
    {
        module_put(THIS_MODULE);
    }
    bHeld = bLeft;
    u32OpenCnt--;
    if (!u32OpenCnt && !bLeft)
    {
        MI_VENC_IMPL_DeInit();
    }
    mutex_unlock(&mutex);
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");

MI_MODULE_DECLARE(venc, "20200312152010", ioctl_table, ARRAY_SIZE(ioctl_table), mi_venc_insmod, mi_venc_process_init, mi_venc_process_exit);
