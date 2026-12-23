#include <linux/init.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/string.h>


#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "../../include/common/mi_common_process.h"
#include "../../include/internal/kernel/mi_common_internal.h"
#include "../../include/internal/kernel/mi_device.h"
#include "mi_sys_datatype.h"
#include "../../include/sys/mi_sys_internal.h"
#include "mi_venc_datatype.h"
#include "../../../impl/venc/mi_venc_impl.h"
#include "venc_ioctl.h"

#define MI_VENC_CMD_MAX 87

#define MI_VENC_RES_KEY_INIT 0
#define MI_VENC_RES_KEY_DEV  1
#define MI_VENC_RES_KEY_CHN  2

#define MI_VENC_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

#define AUTO_LOCK(env, rwsem)            \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        CamOsRwsemDownWrite(&rwsem);     \
        _env->pstRwsem = &rwsem;         \
        _env->bRwsem   = TRUE;           \
    } while (0)

CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void);
void number_write(char *pBuf, int nLen, void *pData);
void number_show(CamProcSeqFile_t *m, void *pData);
void debug_write(char *pBuf, int nLen, void *pData);
void debug_show(CamProcSeqFile_t *m, void *pData);
void version_show(CamProcSeqFile_t *m, void *pData);

static CamOsRwsem_t mi_vencApiCallRwsem;

static MI_S32 MI_VENC_IOCTL_SetModParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_ModParam_t *pstModParam = (MI_VENC_ModParam_t *)ptr;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetModParam(pstModParam);
}

static MI_S32 MI_VENC_IOCTL_GetModParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_ModParam_t *pstModParam = (MI_VENC_ModParam_t *)ptr;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetModParam(pstModParam);
}

static MI_S32 MI_VENC_IOCTL_CreateChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32               s32Ret       = MI_SUCCESS;
    MI_VENC_CreateChn_t *pstCreateChn = (MI_VENC_CreateChn_t *)ptr;
    MI_VENC_DEV          veDev        = pstCreateChn->VeDev;
    MI_VENC_CHN          veChn        = pstCreateChn->VeChn;
    MI_VENC_ChnAttr_t *  pstAttr      = &pstCreateChn->stAttr;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    s32Ret = MI_VENC_IMPL_CreateChn(veDev, veChn, pstAttr);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;

        memset(&stResInfo, 0, sizeof(stResInfo));
        stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_VENC_RES_KEY(MI_VENC_RES_KEY_CHN, (veDev << 8) | veChn);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_DestroyChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret        = MI_SUCCESS;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_VENC_DestoryChn_t *   pstDestroyChn = (MI_VENC_DestoryChn_t *)ptr;
    MI_VENC_DEV              veDev         = pstDestroyChn->VeDev;
    MI_VENC_CHN              veChn         = pstDestroyChn->VeChn;

    memset(&stResInfo, 0, sizeof(stResInfo));
    AUTO_LOCK(env, mi_vencApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_VENC_RES_KEY(MI_VENC_RES_KEY_CHN, (veDev << 8) | veChn);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_VENC_IMPL_DestroyChn(veDev, veChn, FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_ResetChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_ResetChn_t *pstResetChn = (MI_VENC_ResetChn_t *)ptr;
    MI_VENC_DEV         veDev       = pstResetChn->VeDev;
    MI_VENC_CHN         veChn       = pstResetChn->VeChn;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_ResetChn(veDev, veChn);
}

static MI_S32 MI_VENC_IOCTL_StartRecvPic(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_StartRecvPic_t *pstStartRecvPic = (MI_VENC_StartRecvPic_t *)ptr;
    MI_VENC_DEV             veDev           = pstStartRecvPic->VeDev;
    MI_VENC_CHN             veChn           = pstStartRecvPic->VeChn;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_StartRecvPic(veDev, veChn);
}

static MI_S32 MI_VENC_IOCTL_StartRecvPicEx(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_StartRecvPicEx_t *pstStartRecvPicEx = (MI_VENC_StartRecvPicEx_t *)ptr;
    MI_VENC_DEV               veDev             = pstStartRecvPicEx->VeDev;
    MI_VENC_CHN               veChn             = pstStartRecvPicEx->VeChn;
    MI_VENC_RecvPicParam_t *  pstRecvParam      = &pstStartRecvPicEx->stRecvParam;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_StartRecvPicEx(veDev, veChn, pstRecvParam);
}

static MI_S32 MI_VENC_IOCTL_StopRecvPic(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_StopRecvPic_t *pstStopRecvPic = (MI_VENC_StopRecvPic_t *)ptr;
    MI_VENC_DEV            veDev          = pstStopRecvPic->VeDev;
    MI_VENC_CHN            veChn          = pstStopRecvPic->VeChn;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_StopRecvPic(veDev, veChn, FALSE);
}

static MI_S32 MI_VENC_IOCTL_Query(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_Query_t *  pstQuery = (MI_VENC_Query_t *)ptr;
    MI_VENC_DEV        veDev    = pstQuery->VeDev;
    MI_VENC_CHN        veChn    = pstQuery->VeChn;
    MI_VENC_ChnStat_t *pstStat  = &pstQuery->stStat;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_Query(veDev, veChn, pstStat);
}

static MI_S32 MI_VENC_IOCTL_SetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetChnAttr_t *pstSetChnAttr = (MI_VENC_SetChnAttr_t *)ptr;
    MI_VENC_DEV           veDev         = pstSetChnAttr->VeDev;
    MI_VENC_CHN           veChn         = pstSetChnAttr->VeChn;
    MI_VENC_ChnAttr_t *   pstAttr       = &pstSetChnAttr->stAttr;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetChnAttr(veDev, veChn, pstAttr);
}

static MI_S32 MI_VENC_IOCTL_GetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetChnAttr_t *pstGetChnAttr = (MI_VENC_GetChnAttr_t *)ptr;
    MI_VENC_DEV           veDev         = pstGetChnAttr->VeDev;
    MI_VENC_CHN           veChn         = pstGetChnAttr->VeChn;
    MI_VENC_ChnAttr_t *   pstAttr       = &pstGetChnAttr->stAttr;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetChnAttr(veDev, veChn, pstAttr);
}

static MI_S32 MI_VENC_IOCTL_GetStream(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetStream_t *pstGetStream = (MI_VENC_GetStream_t *)ptr;
    MI_VENC_DEV          veDev        = pstGetStream->VeDev;
    MI_VENC_CHN          veChn        = pstGetStream->VeChn;
    MI_VENC_Stream_t *   pstStream    = &pstGetStream->stStream;
    MI_S32               s32MilliSec  = pstGetStream->s32MilliSec;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetStream(veDev, veChn, pstStream, s32MilliSec);
}

static MI_S32 MI_VENC_IOCTL_ReleaseStream(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_ReleaseStream_t *pstReleaseStream = (MI_VENC_ReleaseStream_t *)ptr;
    MI_VENC_DEV              veDev            = pstReleaseStream->VeDev;
    MI_VENC_CHN              veChn            = pstReleaseStream->VeChn;
    MI_VENC_Stream_t *       pstStream        = &pstReleaseStream->stStream;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_ReleaseStream(veDev, veChn, pstStream);
}

static MI_S32 MI_VENC_IOCTL_InsertUserData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_InsertUserData_t *pstInsertUserData = (MI_VENC_InsertUserData_t *)ptr;
    MI_VENC_DEV               veDev             = pstInsertUserData->VeDev;
    MI_VENC_CHN               veChn             = pstInsertUserData->VeChn;
    MI_U8 *                   pu8Data           = pstInsertUserData->u8Data;
    MI_U32                    u32Len            = pstInsertUserData->u32Len;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_InsertUserData(veDev, veChn, pu8Data, u32Len);
}

static MI_S32 MI_VENC_IOCTL_SetMaxStreamCnt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetMaxStreamCnt_t *pstSetMaxStreamCnt = (MI_VENC_SetMaxStreamCnt_t *)ptr;
    MI_VENC_DEV                veDev              = pstSetMaxStreamCnt->VeDev;
    MI_VENC_CHN                veChn              = pstSetMaxStreamCnt->VeChn;
    MI_U32                     u32MaxStrmCnt      = pstSetMaxStreamCnt->u32MaxStrmCnt;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetMaxStreamCnt(veDev, veChn, u32MaxStrmCnt);
}

static MI_S32 MI_VENC_IOCTL_GetMaxStreamCnt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetMaxStreamCnt_t *pstGetMaxStreamCnt = (MI_VENC_GetMaxStreamCnt_t *)ptr;
    MI_VENC_DEV                veDev              = pstGetMaxStreamCnt->VeDev;
    MI_VENC_CHN                veChn              = pstGetMaxStreamCnt->VeChn;
    MI_U32 *                   pu32MaxStrmCnt     = &pstGetMaxStreamCnt->u32MaxStrmCnt;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetMaxStreamCnt(veDev, veChn, pu32MaxStrmCnt);
}

static MI_S32 MI_VENC_IOCTL_RequestIdr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_RequestIdr_t *pstRequestIdr = (MI_VENC_RequestIdr_t *)ptr;
    MI_VENC_DEV           veDev         = pstRequestIdr->VeDev;
    MI_VENC_CHN           veChn         = pstRequestIdr->VeChn;
    MI_BOOL               bInstant      = pstRequestIdr->bInstant;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_RequestIdr(veDev, veChn, bInstant);
}

static MI_S32 MI_VENC_IOCTL_EnableIdr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_EnableIdr_t *pstEnableIdr = (MI_VENC_EnableIdr_t *)ptr;
    MI_VENC_DEV          veDev        = pstEnableIdr->VeDev;
    MI_VENC_CHN          veChn        = pstEnableIdr->VeChn;
    MI_BOOL              bEnableIdr   = pstEnableIdr->bEnableIdr;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_EnableIdr(veDev, veChn, bEnableIdr);
}

static inline MI_S32 MI_VENC_IOCTL_SetH264IdrPicId(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

static MI_S32 MI_VENC_IOCTL_GetH264IdrPicId(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

static MI_S32 MI_VENC_IOCTL_SetRoiCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetRoiCfg_t *pstSetRoiCfg  = (MI_VENC_SetRoiCfg_t *)ptr;
    MI_VENC_DEV          veDev         = pstSetRoiCfg->VeDev;
    MI_VENC_CHN          veChn         = pstSetRoiCfg->VeChn;
    MI_VENC_RoiCfg_t *   pstVencRoiCfg = &pstSetRoiCfg->stVencRoiCfg;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetRoiCfg(veDev, veChn, pstVencRoiCfg);
}

static MI_S32 MI_VENC_IOCTL_GetRoiCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetRoiCfg_t *pstGetRoiCfg  = (MI_VENC_GetRoiCfg_t *)ptr;
    MI_VENC_DEV          veDev         = pstGetRoiCfg->VeDev;
    MI_VENC_CHN          veChn         = pstGetRoiCfg->VeChn;
    MI_U32               u32Index      = pstGetRoiCfg->u32Index;
    MI_VENC_RoiCfg_t *   pstVencRoiCfg = &pstGetRoiCfg->stVencRoiCfg;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetRoiCfg(veDev, veChn, u32Index, pstVencRoiCfg);
}

static MI_S32 MI_VENC_IOCTL_SetSmartVideoCoding(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetSmartVideoCoding_t *pstSetSmartVideoCoding = (MI_VENC_SetSmartVideoCoding_t *)ptr;
    MI_VENC_DEV                    veDev                  = pstSetSmartVideoCoding->VeDev;
    MI_VENC_CHN                    veChn                  = pstSetSmartVideoCoding->VeChn;
    MI_VENC_SmartVideoCoding_t *   pstSmartVideoCoding    = &pstSetSmartVideoCoding->stVencSvc;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetSmartVideoCoding(veDev, veChn, pstSmartVideoCoding);
}

static MI_S32 MI_VENC_IOCTL_GetSmartVideoCoding(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetSmartVideoCoding_t *pstGetSmartVideoCoding = (MI_VENC_GetSmartVideoCoding_t *)ptr;
    MI_VENC_DEV                    veDev                  = pstGetSmartVideoCoding->VeDev;
    MI_VENC_CHN                    veChn                  = pstGetSmartVideoCoding->VeChn;
    MI_VENC_SmartVideoCoding_t *   pstSmartVideoCoding    = &pstGetSmartVideoCoding->stVencSvc;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetSmartVideoCoding(veDev, veChn, pstSmartVideoCoding);
}

static MI_S32 MI_VENC_IOCTL_SetRoiBgFrameRate(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetRoiBgFrameRate_t *pstSetRoiBgFrameRate = (MI_VENC_SetRoiBgFrameRate_t *)ptr;
    MI_VENC_DEV                  veDev                = pstSetRoiBgFrameRate->VeDev;
    MI_VENC_CHN                  veChn                = pstSetRoiBgFrameRate->VeChn;
    MI_VENC_RoiBgFrameRate_t *   pstRoiBgFrmRate      = &pstSetRoiBgFrameRate->pstRoiBgFrmRate;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetRoiBgFrameRate(veDev, veChn, pstRoiBgFrmRate);
}

static MI_S32 MI_VENC_IOCTL_GetRoiBgFrameRate(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetRoiBgFrameRate_t *pstGetRoiBgFrameRate = (MI_VENC_GetRoiBgFrameRate_t *)ptr;
    MI_VENC_DEV                  veDev                = pstGetRoiBgFrameRate->VeDev;
    MI_VENC_CHN                  veChn                = pstGetRoiBgFrameRate->VeChn;
    MI_VENC_RoiBgFrameRate_t *   pstRoiBgFrmRate      = &pstGetRoiBgFrameRate->stRoiBgFrmRate;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetRoiBgFrameRate(veDev, veChn, pstRoiBgFrmRate);
}

static MI_S32 MI_VENC_IOCTL_SetH264SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH264SliceSplit_t *  pstSetH264SliceSplit = (MI_VENC_SetH264SliceSplit_t *)ptr;
    MI_VENC_DEV                    veDev                = pstSetH264SliceSplit->VeDev;
    MI_VENC_CHN                    veChn                = pstSetH264SliceSplit->VeChn;
    MI_VENC_ParamH264SliceSplit_t *pstSliceSplit        = &pstSetH264SliceSplit->stSliceSplit;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetH264SliceSplit(veDev, veChn, pstSliceSplit);
}

static MI_S32 MI_VENC_IOCTL_GetH264SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH264SliceSplit_t *  pstGetH264SliceSplit = (MI_VENC_GetH264SliceSplit_t *)ptr;
    MI_VENC_DEV                    veDev                = pstGetH264SliceSplit->VeDev;
    MI_VENC_CHN                    veChn                = pstGetH264SliceSplit->VeChn;
    MI_VENC_ParamH264SliceSplit_t *pstSliceSplit        = &pstGetH264SliceSplit->stSliceSplit;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetH264SliceSplit(veDev, veChn, pstSliceSplit);
}

static MI_S32 MI_VENC_IOCTL_SetH264InterPred(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

static MI_S32 MI_VENC_IOCTL_GetH264InterPred(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

static MI_S32 MI_VENC_IOCTL_SetH264IntraPred(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

static MI_S32 MI_VENC_IOCTL_GetH264IntraPred(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

static MI_S32 MI_VENC_IOCTL_SetH264Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH264Trans_t *  pstSetH264Trans = (MI_VENC_SetH264Trans_t *)ptr;
    MI_VENC_DEV               veDev           = pstSetH264Trans->VeDev;
    MI_VENC_CHN               veChn           = pstSetH264Trans->VeChn;
    MI_VENC_ParamH264Trans_t *pstH264Trans    = &pstSetH264Trans->stH264Trans;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetH264Trans(veDev, veChn, pstH264Trans);
}

static MI_S32 MI_VENC_IOCTL_GetH264Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH264Trans_t *  pstGetH264Trans = (MI_VENC_GetH264Trans_t *)ptr;
    MI_VENC_DEV               veDev           = pstGetH264Trans->VeDev;
    MI_VENC_CHN               veChn           = pstGetH264Trans->VeChn;
    MI_VENC_ParamH264Trans_t *pstH264Trans    = &pstGetH264Trans->stH264Trans;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetH264Trans(veDev, veChn, pstH264Trans);
}

static MI_S32 MI_VENC_IOCTL_SetH264Entropy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH264Entropy_t *  pstSetH264Entropy = (MI_VENC_SetH264Entropy_t *)ptr;
    MI_VENC_DEV                 veDev             = pstSetH264Entropy->VeDev;
    MI_VENC_CHN                 veChn             = pstSetH264Entropy->VeChn;
    MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc = &pstSetH264Entropy->stH264EntropyEnc;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetH264Entropy(veDev, veChn, pstH264EntropyEnc);
}

static MI_S32 MI_VENC_IOCTL_GetH264Entropy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH264Entropy_t *  pstGetH264Entropy = (MI_VENC_GetH264Entropy_t *)ptr;
    MI_VENC_DEV                 veDev             = pstGetH264Entropy->VeDev;
    MI_VENC_CHN                 veChn             = pstGetH264Entropy->VeChn;
    MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc = &pstGetH264Entropy->stH264EntropyEnc;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetH264Entropy(veDev, veChn, pstH264EntropyEnc);
}

static MI_S32 MI_VENC_IOCTL_SetH264Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH264Dblk_t *  pstSetH264Dblk = (MI_VENC_SetH264Dblk_t *)ptr;
    MI_VENC_DEV              veDev          = pstSetH264Dblk->VeDev;
    MI_VENC_CHN              veChn          = pstSetH264Dblk->VeChn;
    MI_VENC_ParamH264Dblk_t *pstH264Dblk    = &pstSetH264Dblk->stH264Dblk;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetH264Dblk(veDev, veChn, pstH264Dblk);
}

static MI_S32 MI_VENC_IOCTL_GetH264Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH264Dblk_t *  pstGetH264Dblk = (MI_VENC_GetH264Dblk_t *)ptr;
    MI_VENC_DEV              veDev          = pstGetH264Dblk->VeDev;
    MI_VENC_CHN              veChn          = pstGetH264Dblk->VeChn;
    MI_VENC_ParamH264Dblk_t *pstH264Dblk    = &pstGetH264Dblk->stH264Dblk;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetH264Dblk(veDev, veChn, pstH264Dblk);
}

static MI_S32 MI_VENC_IOCTL_SetH264Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH264Vui_t *  pstSetH264Vui = (MI_VENC_SetH264Vui_t *)ptr;
    MI_VENC_DEV             veDev         = pstSetH264Vui->VeDev;
    MI_VENC_CHN             veChn         = pstSetH264Vui->VeChn;
    MI_VENC_ParamH264Vui_t *pstH264Vui    = &pstSetH264Vui->stH264Vui;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetH264Vui(veDev, veChn, pstH264Vui);
}

static MI_S32 MI_VENC_IOCTL_GetH264Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH264Vui_t *  pstGetH264Vui = (MI_VENC_GetH264Vui_t *)ptr;
    MI_VENC_DEV             veDev         = pstGetH264Vui->VeDev;
    MI_VENC_CHN             veChn         = pstGetH264Vui->VeChn;
    MI_VENC_ParamH264Vui_t *pstH264Vui    = &pstGetH264Vui->stH264Vui;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetH264Vui(veDev, veChn, pstH264Vui);
}

static MI_S32 MI_VENC_IOCTL_SetH265SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH265SliceSplit_t *  pstSetH265SliceSplit = (MI_VENC_SetH265SliceSplit_t *)ptr;
    MI_VENC_DEV                    veDev                = pstSetH265SliceSplit->VeDev;
    MI_VENC_CHN                    veChn                = pstSetH265SliceSplit->VeChn;
    MI_VENC_ParamH265SliceSplit_t *pstSliceSplit        = &pstSetH265SliceSplit->stSliceSplit;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetH265SliceSplit(veDev, veChn, pstSliceSplit);
}

static MI_S32 MI_VENC_IOCTL_GetH265SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH265SliceSplit_t *  pstGetH265SliceSplit = (MI_VENC_GetH265SliceSplit_t *)ptr;
    MI_VENC_DEV                    veDev                = pstGetH265SliceSplit->VeDev;
    MI_VENC_CHN                    veChn                = pstGetH265SliceSplit->VeChn;
    MI_VENC_ParamH265SliceSplit_t *pstSliceSplit        = &pstGetH265SliceSplit->stSliceSplit;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetH265SliceSplit(veDev, veChn, pstSliceSplit);
}

static MI_S32 MI_VENC_IOCTL_SetH265InterPred(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

static MI_S32 MI_VENC_IOCTL_GetH265InterPred(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

static MI_S32 MI_VENC_IOCTL_SetH265IntraPred(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

static MI_S32 MI_VENC_IOCTL_GetH265IntraPred(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

static MI_S32 MI_VENC_IOCTL_SetH265Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH265Trans_t *  pstSetH265Trans = (MI_VENC_SetH265Trans_t *)ptr;
    MI_VENC_DEV               veDev           = pstSetH265Trans->VeDev;
    MI_VENC_CHN               veChn           = pstSetH265Trans->VeChn;
    MI_VENC_ParamH265Trans_t *pstH265Trans    = &pstSetH265Trans->stH265Trans;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetH265Trans(veDev, veChn, pstH265Trans);
}

static MI_S32 MI_VENC_IOCTL_GetH265Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH265Trans_t *  pstGetH265Trans = (MI_VENC_GetH265Trans_t *)ptr;
    MI_VENC_DEV               veDev           = pstGetH265Trans->VeDev;
    MI_VENC_CHN               veChn           = pstGetH265Trans->VeChn;
    MI_VENC_ParamH265Trans_t *pstH265Trans    = &pstGetH265Trans->stH265Trans;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetH265Trans(veDev, veChn, pstH265Trans);
}

static MI_S32 MI_VENC_IOCTL_SetH265Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH265Dblk_t *  pstSetH265Dblk = (MI_VENC_SetH265Dblk_t *)ptr;
    MI_VENC_DEV              veDev          = pstSetH265Dblk->VeDev;
    MI_VENC_CHN              veChn          = pstSetH265Dblk->VeChn;
    MI_VENC_ParamH265Dblk_t *pstH265Dblk    = &pstSetH265Dblk->stH265Dblk;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetH265Dblk(veDev, veChn, pstH265Dblk);
}

static MI_S32 MI_VENC_IOCTL_GetH265Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH265Dblk_t *  pstGetH265Dblk = (MI_VENC_GetH265Dblk_t *)ptr;
    MI_VENC_DEV              veDev          = pstGetH265Dblk->VeDev;
    MI_VENC_CHN              veChn          = pstGetH265Dblk->VeChn;
    MI_VENC_ParamH265Dblk_t *pstH265Dblk    = &pstGetH265Dblk->stH265Dblk;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetH265Dblk(veDev, veChn, pstH265Dblk);
}

static MI_S32 MI_VENC_IOCTL_SetH265Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH265Vui_t *  pstSetH265Vui = (MI_VENC_SetH265Vui_t *)ptr;
    MI_VENC_DEV             veDev         = pstSetH265Vui->VeDev;
    MI_VENC_CHN             veChn         = pstSetH265Vui->VeChn;
    MI_VENC_ParamH265Vui_t *pstH265Vui    = &pstSetH265Vui->stH265Vui;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetH265Vui(veDev, veChn, pstH265Vui);
}

static MI_S32 MI_VENC_IOCTL_GetH265Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH265Vui_t *  pstGetH265Vui = (MI_VENC_GetH265Vui_t *)ptr;
    MI_VENC_DEV             veDev         = pstGetH265Vui->VeDev;
    MI_VENC_CHN             veChn         = pstGetH265Vui->VeChn;
    MI_VENC_ParamH265Vui_t *pstH265Vui    = &pstGetH265Vui->stH265Vui;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetH265Vui(veDev, veChn, pstH265Vui);
}

static MI_S32 MI_VENC_IOCTL_SetJpegParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetJpegParam_t *pstSetJpegParam = (MI_VENC_SetJpegParam_t *)ptr;
    MI_VENC_DEV             veDev           = pstSetJpegParam->VeDev;
    MI_VENC_CHN             veChn           = pstSetJpegParam->VeChn;
    MI_VENC_ParamJpeg_t *   pstJpegParam    = &pstSetJpegParam->stParamJpeg;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetJpegParam(veDev, veChn, pstJpegParam);
}

static MI_S32 MI_VENC_IOCTL_GetJpegParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetJpegParam_t *pstGetJpegParam = (MI_VENC_GetJpegParam_t *)ptr;
    MI_VENC_DEV             veDev           = pstGetJpegParam->VeDev;
    MI_VENC_CHN             veChn           = pstGetJpegParam->VeChn;
    MI_VENC_ParamJpeg_t *   pstJpegParam    = &pstGetJpegParam->stParamJpeg;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetJpegParam(veDev, veChn, pstJpegParam);
}

static MI_S32 MI_VENC_IOCTL_SetRcParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetRcParam_t *pstSetRcParam = (MI_VENC_SetRcParam_t *)ptr;
    MI_VENC_DEV           veDev         = pstSetRcParam->VeDev;
    MI_VENC_CHN           veChn         = pstSetRcParam->VeChn;
    MI_VENC_RcParam_t *   pstRcParam    = &pstSetRcParam->stRcParam;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetRcParam(veDev, veChn, pstRcParam);
}

static MI_S32 MI_VENC_IOCTL_GetRcParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetRcParam_t *pstGetRcParam = (MI_VENC_GetRcParam_t *)ptr;
    MI_VENC_DEV           veDev         = pstGetRcParam->VeDev;
    MI_VENC_CHN           veChn         = pstGetRcParam->VeChn;
    MI_VENC_RcParam_t *   pstRcParam    = &pstGetRcParam->stRcParam;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetRcParam(veDev, veChn, pstRcParam);
}

static MI_S32 MI_VENC_IOCTL_SetRefParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetRefParam_t *pstSetRefParam = (MI_VENC_SetRefParam_t *)ptr;
    MI_VENC_DEV            veDev          = pstSetRefParam->VeDev;
    MI_VENC_CHN            veChn          = pstSetRefParam->VeChn;
    MI_VENC_ParamRef_t *   pstRefParam    = &pstSetRefParam->stRefParam;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetRefParam(veDev, veChn, pstRefParam);
}

static MI_S32 MI_VENC_IOCTL_GetRefParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetRefParam_t *pstGetRefParam = (MI_VENC_GetRefParam_t *)ptr;
    MI_VENC_DEV            veDev          = pstGetRefParam->VeDev;
    MI_VENC_CHN            veChn          = pstGetRefParam->VeChn;
    MI_VENC_ParamRef_t *   pstRefParam    = &pstGetRefParam->stRefParam;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetRefParam(veDev, veChn, pstRefParam);
}

static MI_S32 MI_VENC_IOCTL_SetCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetCrop_t *pstSetCrop = (MI_VENC_SetCrop_t *)ptr;
    MI_VENC_DEV        veDev      = pstSetCrop->VeDev;
    MI_VENC_CHN        veChn      = pstSetCrop->VeChn;
    MI_VENC_CropCfg_t *pstCropCfg = &pstSetCrop->stCropCfg;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetCrop(veDev, veChn, pstCropCfg);
}

static MI_S32 MI_VENC_IOCTL_GetCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetCrop_t *pstGetCrop = (MI_VENC_GetCrop_t *)ptr;
    MI_VENC_DEV        veDev      = pstGetCrop->VeDev;
    MI_VENC_CHN        veChn      = pstGetCrop->VeChn;
    MI_VENC_CropCfg_t *pstCropCfg = &pstGetCrop->stCropCfg;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetCrop(veDev, veChn, pstCropCfg);
}

static MI_S32 MI_VENC_IOCTL_SetFrameLostStrategy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetFrameLostStrategy_t *pstSetFrameLostStrategy = (MI_VENC_SetFrameLostStrategy_t *)ptr;
    MI_VENC_DEV                     veDev                   = pstSetFrameLostStrategy->VeDev;
    MI_VENC_CHN                     veChn                   = pstSetFrameLostStrategy->VeChn;
    MI_VENC_ParamFrameLost_t *      pstFrmLostParam         = &pstSetFrameLostStrategy->stFrmLostParam;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetFrameLostStrategy(veDev, veChn, pstFrmLostParam);
}

static MI_S32 MI_VENC_IOCTL_GetFrameLostStrategy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetFrameLostStrategy_t *pstGetFrameLostStrategy = (MI_VENC_GetFrameLostStrategy_t *)ptr;
    MI_VENC_DEV                     veDev                   = pstGetFrameLostStrategy->VeDev;
    MI_VENC_CHN                     veChn                   = pstGetFrameLostStrategy->VeChn;
    MI_VENC_ParamFrameLost_t *      pstFrmLostParam         = &pstGetFrameLostStrategy->stFrmLostParam;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetFrameLostStrategy(veDev, veChn, pstFrmLostParam);
}

static MI_S32 MI_VENC_IOCTL_SetSuperFrameCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetSuperFrameCfg_t *pstSetSuperFrameCfg = (MI_VENC_SetSuperFrameCfg_t *)ptr;
    MI_VENC_DEV                 veDev               = pstSetSuperFrameCfg->VeDev;
    MI_VENC_CHN                 veChn               = pstSetSuperFrameCfg->VeChn;
    MI_VENC_SuperFrameCfg_t *   pstSuperFrmParam    = &pstSetSuperFrameCfg->stSuperFrmParam;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetSuperFrameCfg(veDev, veChn, pstSuperFrmParam);
}

static MI_S32 MI_VENC_IOCTL_GetSuperFrameCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetSuperFrameCfg_t *pstGetSuperFrameCfg = (MI_VENC_GetSuperFrameCfg_t *)ptr;
    MI_VENC_DEV                 veDev               = pstGetSuperFrameCfg->VeDev;
    MI_VENC_CHN                 veChn               = pstGetSuperFrameCfg->VeChn;
    MI_VENC_SuperFrameCfg_t *   pstSuperFrmParam    = &pstGetSuperFrameCfg->stSuperFrmParam;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetSuperFrameCfg(veDev, veChn, pstSuperFrmParam);
}

static MI_S32 MI_VENC_IOCTL_SetRcPriority(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetRcPriority_t *pstSetRcPriority = (MI_VENC_SetRcPriority_t *)ptr;
    MI_VENC_DEV              veDev            = pstSetRcPriority->VeDev;
    MI_VENC_CHN              veChn            = pstSetRcPriority->VeChn;
    MI_VENC_RcPriority_e *   peRcPriority     = &pstSetRcPriority->eRcPriority;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetRcPriority(veDev, veChn, peRcPriority);
}

static MI_S32 MI_VENC_IOCTL_GetRcPriority(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetRcPriority_t *pstGetRcPriority = (MI_VENC_GetRcPriority_t *)ptr;
    MI_VENC_DEV              veDev            = pstGetRcPriority->VeDev;
    MI_VENC_CHN              veChn            = pstGetRcPriority->VeChn;
    MI_VENC_RcPriority_e *   peRcPriority     = &pstGetRcPriority->eRcPriority;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetRcPriority(veDev, veChn, peRcPriority);
}

static MI_S32 MI_VENC_IOCTL_GetRingPoolHandle(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_RingPoolGetHandle_t *pstGetRingPoolHandle = (MI_VENC_RingPoolGetHandle_t *)ptr;
    MI_VENC_DEV                  veDev                = pstGetRingPoolHandle->VeDev;
    MI_VENC_CHN                  veChn                = pstGetRingPoolHandle->u32ChnId;
    MI_HANDLE *                  pHandle              = &pstGetRingPoolHandle->hHandle;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetRingPoolHandle(veDev, veChn, pHandle);
}

static inline MI_S32 MI_VENC_IOCTL_RingPoolGetFreeSpace(MI_DEVICE_Context_t *env, void *ptr)
{
    return E_MI_ERR_FAILED;
}

static MI_S32 MI_VENC_IOCTL_RingPoolGetRingPoolInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                     s32Ret             = MI_SUCCESS;
    MI_SYS_RingPool_Record_t   stRingPoolRecord;
    MI_VENC_RingPoolGetInfo_t *pstGetRingPoolInfo = (MI_VENC_RingPoolGetInfo_t *)ptr;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    if (!MI_VENC_IMPL_IsRingPoolHandle(pstGetRingPoolInfo->hHandle))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    s32Ret = mi_sys_RingPool_GetRingPoolTotalSpace((MI_SYS_RINGPOOL_HANDLE)pstGetRingPoolInfo->hHandle, &stRingPoolRecord);
    if (s32Ret == MI_SUCCESS)
    {
        pstGetRingPoolInfo->PA        = stRingPoolRecord.PA;
        pstGetRingPoolInfo->u32Length = stRingPoolRecord.u32Length;
    }
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_RingPoolGetHeadRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                           s32Ret                 = MI_SUCCESS;
    MI_VENC_RingPoolGetHeadRecord_t *pRingPoolGetHeadRecord = (MI_VENC_RingPoolGetHeadRecord_t *)ptr;
    MI_SYS_RingPool_Record_t         stRingPoolRecord;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    if (!MI_VENC_IMPL_IsRingPoolHandle(pRingPoolGetHeadRecord->hHandle))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    memset(&stRingPoolRecord, 0, sizeof(stRingPoolRecord));
    s32Ret = mi_sys_RingPool_GetHeadRecordTimeout((MI_SYS_RINGPOOL_HANDLE)pRingPoolGetHeadRecord->hHandle,
                                                  pRingPoolGetHeadRecord->s32ChnId, &stRingPoolRecord, TRUE,
                                                  pRingPoolGetHeadRecord->u32MaxMsToWait);
    pRingPoolGetHeadRecord->bEndOfStream = stRingPoolRecord.bEndOfStream;
    pRingPoolGetHeadRecord->PA           = stRingPoolRecord.PA;
    pRingPoolGetHeadRecord->u32Length    = stRingPoolRecord.u32Length;
    pRingPoolGetHeadRecord->u64ExtFlags  = stRingPoolRecord.u64ExtFlags;
    pRingPoolGetHeadRecord->u64Pts       = stRingPoolRecord.u64Pts;
    pRingPoolGetHeadRecord->u64SeqNum    = stRingPoolRecord.u64SeqNum;
    pRingPoolGetHeadRecord->u8PicQP      = stRingPoolRecord.u8PicQP;
    pRingPoolGetHeadRecord->s32PocNum    = stRingPoolRecord.s32PocNum;
    pRingPoolGetHeadRecord->u32Gradient  = stRingPoolRecord.u32Gradient;
    if (s32Ret == MI_SUCCESS)
    {
        MI_VENC_IMPL_UpdateStatTimeInfo(pRingPoolGetHeadRecord->VeDev, pRingPoolGetHeadRecord->s32ChnId,
                                        E_MI_VENC_CHNOPS_GET_STREAM, 0);
    }
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_RingPoolAppendTailRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    return E_MI_ERR_FAILED;
}

static MI_S32 MI_VENC_IOCTL_RingPoolUnFinishTailRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    return E_MI_ERR_FAILED;
}

static MI_S32 MI_VENC_IOCTL_RingPoolReleaseHeadRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_RingPoolReleaseHeadRecord_t *pstRingPoolReleaseHeadRecord = (MI_VENC_RingPoolReleaseHeadRecord_t *)ptr;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    if (!MI_VENC_IMPL_IsRingPoolHandle(pstRingPoolReleaseHeadRecord->hHandle))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    return mi_sys_RingPool_ReleaseHeadRecord((MI_SYS_RINGPOOL_HANDLE)pstRingPoolReleaseHeadRecord->hHandle,
                                             pstRingPoolReleaseHeadRecord->s32ChnId, FALSE);
}

static MI_S32 MI_VENC_IOCTL_GetPollData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret         = MI_SUCCESS;
    MI_VENC_GetPollData_t *pstGetPollData = (MI_VENC_GetPollData_t *)ptr;
    MI_VENC_DEV            veDev          = pstGetPollData->VeDev;
    MI_VENC_CHN            veChn          = pstGetPollData->VeChn;
    void *                 pPrivate;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    s32Ret                       = MI_VENC_IMPL_GetPollData(veDev, veChn, &pPrivate);
    pstGetPollData->pPrivateData = pPrivate;
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_PutPollData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_PutPollData_t *pstPutPollData = (MI_VENC_PutPollData_t *)ptr;
    MI_VENC_DEV            veDev          = pstPutPollData->VeDev;
    MI_VENC_CHN            veChn          = pstPutPollData->VeChn;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_PutPollData(veDev, veChn);
}

static MI_S32 MI_VENC_IOCTL_SetInputSourceConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetInputSourceConfig_t *pstSetInputSourceConfig = (MI_VENC_SetInputSourceConfig_t *)ptr;
    MI_VENC_DEV                     veDev                   = pstSetInputSourceConfig->VeDev;
    MI_VENC_CHN                     veChn                   = pstSetInputSourceConfig->VeChn;
    MI_VENC_InputSourceConfig_t *   pstInputSourceConfig    = &pstSetInputSourceConfig->stInputSourceConfig;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetInputSourceConfig(veDev, veChn, pstInputSourceConfig);
}

static MI_S32 MI_VENC_IOCTL_AllocCustomMaps(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_CustomMaps_t *pstAllocCustomMaps = (MI_VENC_CustomMaps_t *)ptr;
    MI_VENC_DEV           veDev              = pstAllocCustomMaps->VeDev;
    MI_VENC_CHN           veChn              = pstAllocCustomMaps->VeChn;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_AllocCustomMaps(veDev, veChn, pstAllocCustomMaps->phyAddr, &pstAllocCustomMaps->u32MaxSize);
}

static MI_S32 MI_VENC_IOCTL_GetAsyncCustomMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_CustomMap_t *pstGetAsyncCustomMap = (MI_VENC_CustomMap_t *)ptr;
    MI_VENC_DEV          veDev                = pstGetAsyncCustomMap->VeDev;
    MI_VENC_CHN          veChn                = pstGetAsyncCustomMap->VeChn;
    MI_PHY *             pPhyAddr             = &pstGetAsyncCustomMap->phyAddr;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetAvailableCustomMap(veDev, veChn, pPhyAddr);
}

static MI_S32 MI_VENC_IOCTL_ApplyCustomMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_CustomMap_t *pstApplyCustomMap = (MI_VENC_CustomMap_t *)ptr;
    MI_VENC_DEV          veDev             = pstApplyCustomMap->VeDev;
    MI_VENC_CHN          veChn             = pstApplyCustomMap->VeChn;
    MI_PHY               phyAddr           = pstApplyCustomMap->phyAddr;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_ApplyCustomMap(veDev, veChn, phyAddr);
}

static MI_S32 MI_VENC_IOCTL_GetLastHistoStaticInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetLastHistoStaticInfo_t *pstGetLastHistoStaticInfo = (MI_VENC_GetLastHistoStaticInfo_t *)ptr;
    MI_VENC_DEV                       veDev                     = pstGetLastHistoStaticInfo->VeDev;
    MI_VENC_CHN                       veChn                     = pstGetLastHistoStaticInfo->VeChn;
    MI_VENC_FrameHistoStaticInfo_t *  pFrameHistoStaticInfo     = &pstGetLastHistoStaticInfo->stFrameHistoStaticInfo;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetLastHistoStaticInfo(veDev, veChn, pFrameHistoStaticInfo);
}

static MI_S32 MI_VENC_IOCTL_SetAdvCustRcAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetAdvCustRcAttr_t *pstSetAdvCustRcAttr = (MI_VENC_SetAdvCustRcAttr_t *)ptr;
    MI_VENC_DEV                 veDev               = pstSetAdvCustRcAttr->VeDev;
    MI_VENC_CHN                 veChn               = pstSetAdvCustRcAttr->VeChn;
    MI_VENC_AdvCustRcAttr_t *   pstAdvCustRcAttr    = &pstSetAdvCustRcAttr->stAdvCustRcAttr;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetAdvCustRcAttr(veDev, veChn, pstAdvCustRcAttr);
}

static MI_S32 MI_VENC_IOCTL_FreeCustMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_FreeCustomMap_t *pstFreeCustMap = (MI_VENC_FreeCustomMap_t *)ptr;
    MI_VENC_DEV              veDev          = pstFreeCustMap->VeDev;
    MI_VENC_CHN              veChn          = pstFreeCustMap->VeChn;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_FreeCustMap(veDev, veChn);
}

static MI_S32 MI_VENC_IOCTL_SetSmartDetInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetSmartDetInfo_t *pstSetSmartDetInfo = (MI_VENC_SetSmartDetInfo_t *)ptr;
    MI_VENC_DEV                veDev              = pstSetSmartDetInfo->VeDev;
    MI_VENC_CHN                veChn              = pstSetSmartDetInfo->VeChn;
    MI_VENC_SmartDetInfo_t *   pstSmartDetInfo    = &pstSetSmartDetInfo->stSmartDetInfo;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetSmartDetInfo(veDev, veChn, pstSmartDetInfo);
}

static MI_S32 MI_VENC_IOCTL_SetIntraRefresh(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetIntraRefresh_t *pstSetIntraRefresh = (MI_VENC_SetIntraRefresh_t *)ptr;
    MI_VENC_DEV                veDev              = pstSetIntraRefresh->VeDev;
    MI_VENC_CHN                veChn              = pstSetIntraRefresh->VeChn;
    MI_VENC_IntraRefresh_t *   pstIntraRefresh    = &pstSetIntraRefresh->stIntraRefresh;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetIntraRefresh(veDev, veChn, pstIntraRefresh);
}

static MI_S32 MI_VENC_IOCTL_GetIntraRefresh(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetIntraRefresh_t *pstGetIntraRefresh = (MI_VENC_GetIntraRefresh_t *)ptr;
    MI_VENC_DEV                veDev              = pstGetIntraRefresh->VeDev;
    MI_VENC_CHN                veChn              = pstGetIntraRefresh->VeChn;
    MI_VENC_IntraRefresh_t *   pstIntraRefresh    = &pstGetIntraRefresh->stIntraRefresh;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetIntraRefresh(veDev, veChn, pstIntraRefresh);
}

static MI_S32 MI_VENC_IOCTL_InitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32               s32Ret       = MI_SUCCESS;
    MI_VENC_CreateDev_t *pstCreateDev = (MI_VENC_CreateDev_t *)ptr;
    MI_VENC_DEV          veDev        = pstCreateDev->VeDev;
    MI_VENC_InitParam_t *pstInitParam = &pstCreateDev->stInitParam;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    s32Ret = MI_VENC_IMPL_InitDev(veDev, pstInitParam);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;

        memset(&stResInfo, 0, sizeof(stResInfo));
        stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_VENC_RES_KEY(MI_VENC_RES_KEY_DEV, veDev);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_DeInitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret        = MI_SUCCESS;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_VENC_DestroyDev_t *   pstDestroyDev = (MI_VENC_DestroyDev_t *)ptr;
    MI_VENC_DEV              veDev         = pstDestroyDev->VeDev;

    memset(&stResInfo, 0, sizeof(stResInfo));
    AUTO_LOCK(env, mi_vencApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_VENC_RES_KEY(MI_VENC_RES_KEY_DEV, veDev);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_VENC_IMPL_DeInitDev(veDev, FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[MI_VENC_CMD_MAX] = {
    [0]  = MI_VENC_IOCTL_SetModParam,
    [1]  = MI_VENC_IOCTL_GetModParam,
    [2]  = MI_VENC_IOCTL_CreateChn,
    [3]  = MI_VENC_IOCTL_DestroyChn,
    [4]  = MI_VENC_IOCTL_ResetChn,
    [5]  = MI_VENC_IOCTL_StartRecvPic,
    [6]  = MI_VENC_IOCTL_StartRecvPicEx,
    [7]  = MI_VENC_IOCTL_StopRecvPic,
    [8]  = MI_VENC_IOCTL_Query,
    [9]  = MI_VENC_IOCTL_SetChnAttr,
    [10] = MI_VENC_IOCTL_GetChnAttr,
    [11] = MI_VENC_IOCTL_GetStream,
    [12] = MI_VENC_IOCTL_ReleaseStream,
    [13] = MI_VENC_IOCTL_InsertUserData,
    [14] = MI_VENC_IOCTL_SetMaxStreamCnt,
    [15] = MI_VENC_IOCTL_GetMaxStreamCnt,
    [16] = MI_VENC_IOCTL_RequestIdr,
    [17] = MI_VENC_IOCTL_EnableIdr,
    [18] = MI_VENC_IOCTL_SetH264IdrPicId,
    [19] = MI_VENC_IOCTL_GetH264IdrPicId,
    [20] = MI_VENC_IOCTL_GetPollData,
    [21] = MI_VENC_IOCTL_PutPollData,
    [22] = MI_VENC_IOCTL_SetRoiCfg,
    [23] = MI_VENC_IOCTL_GetRoiCfg,
    [24] = MI_VENC_IOCTL_SetRoiBgFrameRate,
    [25] = MI_VENC_IOCTL_GetRoiBgFrameRate,
    [26] = MI_VENC_IOCTL_SetH264SliceSplit,
    [27] = MI_VENC_IOCTL_GetH264SliceSplit,
    [28] = MI_VENC_IOCTL_SetH264InterPred,
    [29] = MI_VENC_IOCTL_GetH264InterPred,
    [30] = MI_VENC_IOCTL_SetH264IntraPred,
    [31] = MI_VENC_IOCTL_GetH264IntraPred,
    [32] = MI_VENC_IOCTL_SetH264Trans,
    [33] = MI_VENC_IOCTL_GetH264Trans,
    [34] = MI_VENC_IOCTL_SetH264Entropy,
    [35] = MI_VENC_IOCTL_GetH264Entropy,
    [36] = MI_VENC_IOCTL_SetH264Dblk,
    [37] = MI_VENC_IOCTL_GetH264Dblk,
    [38] = MI_VENC_IOCTL_SetH264Vui,
    [39] = MI_VENC_IOCTL_GetH264Vui,
    [40] = MI_VENC_IOCTL_SetH265SliceSplit,
    [41] = MI_VENC_IOCTL_GetH265SliceSplit,
    [42] = MI_VENC_IOCTL_SetH265InterPred,
    [43] = MI_VENC_IOCTL_GetH265InterPred,
    [44] = MI_VENC_IOCTL_SetH265IntraPred,
    [45] = MI_VENC_IOCTL_GetH265IntraPred,
    [46] = MI_VENC_IOCTL_SetH265Trans,
    [47] = MI_VENC_IOCTL_GetH265Trans,
    [48] = MI_VENC_IOCTL_SetH265Dblk,
    [49] = MI_VENC_IOCTL_GetH265Dblk,
    [50] = MI_VENC_IOCTL_SetH265Vui,
    [51] = MI_VENC_IOCTL_GetH265Vui,
    [52] = MI_VENC_IOCTL_SetJpegParam,
    [53] = MI_VENC_IOCTL_GetJpegParam,
    [54] = MI_VENC_IOCTL_SetRcParam,
    [55] = MI_VENC_IOCTL_GetRcParam,
    [56] = MI_VENC_IOCTL_SetRefParam,
    [57] = MI_VENC_IOCTL_GetRefParam,
    [58] = MI_VENC_IOCTL_GetCrop,
    [59] = MI_VENC_IOCTL_SetCrop,
    [60] = MI_VENC_IOCTL_SetFrameLostStrategy,
    [61] = MI_VENC_IOCTL_GetFrameLostStrategy,
    [62] = MI_VENC_IOCTL_SetSuperFrameCfg,
    [63] = MI_VENC_IOCTL_GetSuperFrameCfg,
    [64] = MI_VENC_IOCTL_SetRcPriority,
    [65] = MI_VENC_IOCTL_GetRcPriority,
    [66] = MI_VENC_IOCTL_GetRingPoolHandle,
    [67] = MI_VENC_IOCTL_RingPoolGetRingPoolInfo,
    [68] = MI_VENC_IOCTL_RingPoolGetFreeSpace,
    [69] = MI_VENC_IOCTL_RingPoolGetHeadRecord,
    [70] = MI_VENC_IOCTL_RingPoolAppendTailRecord,
    [71] = MI_VENC_IOCTL_RingPoolUnFinishTailRecord,
    [72] = MI_VENC_IOCTL_RingPoolReleaseHeadRecord,
    [73] = MI_VENC_IOCTL_SetInputSourceConfig,
    [74] = MI_VENC_IOCTL_AllocCustomMaps,
    [75] = MI_VENC_IOCTL_GetAsyncCustomMap,
    [76] = MI_VENC_IOCTL_ApplyCustomMap,
    [77] = MI_VENC_IOCTL_SetAdvCustRcAttr,
    [78] = MI_VENC_IOCTL_GetLastHistoStaticInfo,
    [79] = MI_VENC_IOCTL_FreeCustMap,
    [80] = MI_VENC_IOCTL_SetSmartDetInfo,
    [81] = MI_VENC_IOCTL_SetIntraRefresh,
    [82] = MI_VENC_IOCTL_GetIntraRefresh,
    [83] = MI_VENC_IOCTL_InitDev,
    [84] = MI_VENC_IOCTL_DeInitDev,
    [85] = MI_VENC_IOCTL_SetSmartVideoCoding,
    [86] = MI_VENC_IOCTL_GetSmartVideoCoding,
};

static inline MI_S32 MI_VENC_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    if (pstResInfo->eModuleId != E_MI_MODULE_ID_VENC)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_2)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_VENC_RES_KEY_CHN)
        {
            MI_VENC_DEV      veDev = ((MI_U32)(pstResInfo->u64Key >> 32) >> 8) & 0xFF;
            MI_VENC_CHN      veChn = (MI_U32)(pstResInfo->u64Key >> 32) & 0xFF;
            MI_SYS_ChnPort_t stDstChnPort;

            stDstChnPort.eModId    = E_MI_MODULE_ID_VENC;
            stDstChnPort.u32DevId  = veDev;
            stDstChnPort.u32ChnId  = veChn;
            stDstChnPort.u32PortId = 0;
            mi_sys_UnBindChnPort(NULL, &stDstChnPort);
            if (MI_VENC_IMPL_StopRecvPic(veDev, veChn, TRUE) != MI_SUCCESS)
            {
                printk(KERN_NOTICE "[MI_VENC] dev%u chn%u MI_VENC_IMPL_StopRecvPic fail\n", veDev, veChn);
            }
            if (MI_VENC_IMPL_DestroyChn(veDev, veChn, TRUE) != MI_SUCCESS)
            {
                printk(KERN_NOTICE "[MI_VENC] dev%u chn%u MI_VENC_IMPL_DestroyChn fail\n", veDev, veChn);
            }
            printk(KERN_NOTICE "[MI_VENC] DestroyChn: %d, %d\n", veDev, veChn);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_VENC_RES_KEY_DEV)
        {
            MI_U32 u32DevId = (MI_U32)(pstResInfo->u64Key >> 32);

            if (MI_VENC_IMPL_DeInitDev(u32DevId, TRUE) != MI_SUCCESS)
            {
                printk(KERN_NOTICE "[MI_VENC] dev%u MI_VENC_IMPL_DeInitDev fail\n", u32DevId);
            }
            printk(KERN_NOTICE "[MI_VENC] DestroyDevice: %d\n", u32DevId);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_VENC_RES_KEY_INIT)
        {
            MI_VENC_IMPL_DeInit();
        }
        printk(KERN_NOTICE "[MI_VENC] DeInit\n");
    }

    MI_COMMON_DelResource(pstResInfo);
    printk(KERN_NOTICE "[MI_VENC] Free Resource Process\n");
    return MI_SUCCESS;
}

static void MI_VENC_IOCTL_Insmod(const char *name)
{
    CamOsPrintf("module [%s] init Jun 18 2024 15:25:30\n", name);
    MI_VENC_IMPL_Insmod();
}

static void MI_VENC_IOCTL_Rmmod(const char *name)
{
    CamOsPrintf("module [%s] deinit Jun 18 2024 15:25:30\n", name);
    MI_VENC_IMPL_Rmmod();
}

static void MI_VENC_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(stResInfo));
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_VENC_IMPL_Init();
    stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = MI_VENC_RES_KEY(MI_VENC_RES_KEY_INIT, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    MI_COMMON_AddResource(&stResInfo);
}

static void MI_VENC_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_VENC, client->pid, MI_VENC_IOCTL_FreeResource);
}


static MI_DEVICE_Object_t venc__midevice = {
    .name         = "venc",
    .module_id    = E_MI_MODULE_ID_VENC,
    .minor        = 0,
    .ioctl_table  = g_ioctlTable,
    .table_size   = MI_VENC_CMD_MAX,
    .connected    = MI_VENC_IOCTL_ProcessInit,
    .disconnected = MI_VENC_IOCTL_ProcessExit,
    .pstRwsem     = &mi_vencApiCallRwsem,
};

static MI_DBG_LEVEL_e venc_debug_level = MI_DBG_WRN;
static char           venc_debug_file[256];
static char           venc_debug_func[256];
module_param(venc_debug_level, uint, 0644);
module_param_string(venc_debug_file, venc_debug_file, sizeof(venc_debug_file), 0644);
module_param_string(venc_debug_func, venc_debug_func, sizeof(venc_debug_func), 0644);

static CamProcEntry_t *debug_level_file;
static CamProcEntry_t *debug_file_file;
static CamProcEntry_t *debug_func_file;
static CamProcEntry_t *module_version_file;

MI_MODULE_Insmod venc__Insmod __initdata = MI_VENC_IOCTL_Insmod;
MI_MODULE_Rmmod venc__Rmmod   __exitdata = MI_VENC_IOCTL_Rmmod;

int __init venc__module_init(void)
{
    INIT_LIST_HEAD(&venc__midevice.list);
    CamOsRwsemInit(&mi_vencApiCallRwsem);
    venc__midevice.dir   = CamProcMkdir("mi_venc", MI_DEVICE_GetProcModuleDir());
    debug_level_file    = CamProcCreate("debug_level", venc__midevice.dir, number_show, number_write, &venc_debug_level);
    debug_file_file     = CamProcCreate("debug_file", venc__midevice.dir, debug_show, debug_write, venc_debug_file);
    debug_func_file     = CamProcCreate("debug_func", venc__midevice.dir, debug_show, debug_write, venc_debug_func);
    module_version_file = CamProcCreate("module_version_file", venc__midevice.dir, version_show, NULL,
                                        "Sigmastar Module version: project_commit.699b9f2 sdk_commit.7d2dfd4 "
                                        "mhal_commit.f76c372 build_time.20240618152523");
    if (venc__Insmod)
    {
        venc__Insmod(venc__midevice.name);
    }

    return MI_DEVICE_Register(&venc__midevice);
}

void __exit venc__module_exit(void)
{
    MI_DEVICE_Unregister(&venc__midevice);
    if (venc__Rmmod)
    {
        venc__Rmmod(venc__midevice.name);
    }
    CamProcRemoveEntry("debug_level", venc__midevice.dir);
    CamProcRemoveEntry("debug_file", venc__midevice.dir);
    CamProcRemoveEntry("debug_func", venc__midevice.dir);
    CamProcRemoveEntry("module_version_file", venc__midevice.dir);
    CamProcRemoveEntry("mi_venc", MI_DEVICE_GetProcModuleDir());
    CamOsRwsemDeinit(&mi_vencApiCallRwsem);
}

CamProcEntry_t *MI_DEVICE_GetSelfDir_venc(void)
{
    return venc__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance_venc(void)
{
    return &venc__midevice;
}

MI_BOOL IS_PRINT_MATCH_venc(int level, const char *file, const char *func)
{
    const char *p = NULL;

    if (level <= venc_debug_level)
    {
        return TRUE;
    }

    if (venc_debug_file[0])
    {
        p = strrchr(file, '/');
        if (p)
        {
            file = p + 1;
        }
        if (strstr(venc_debug_file, file))
        {
            return TRUE;
        }
    }

    if (venc_debug_func[0] && strstr(venc_debug_func, func))
    {
        return TRUE;
    }

    return FALSE;
}

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_venc(int cmd)
{
    if (_IOC_NR(cmd) < MI_VENC_CMD_MAX)
    {
        return g_ioctlTable[_IOC_NR(cmd)];
    }

    return NULL;
}
