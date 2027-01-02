#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_device.h"
#include "internal/kernel/mi_print.h"
#include "common/mi_common_process.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"
#include "ai_ioctl.h"
#include "mi_ai_impl.h"
#include "internal/kernel/mi_module_ioctl.h"

#define MI_PRINT_MATCH IS_PRINT_MATCH_ai

MI_BOOL IS_PRINT_MATCH_ai(int level, const char *file, const char *func);


#define MI_AI_RES_KEY_DEV    1
#define MI_AI_RES_KEY_CHNGRP 2
#define MI_AI_MAX_GAIN_NUM   16

#define MI_AI_CHNGRP_KEY(dev, grp) (((MI_U32)(dev) << 16) | (grp))

#define MI_AI_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

static CamOsRwsem_t g_ModLock;
static CamOsRwsem_t mi_aiApiCallRwsem;

static MI_S32 MI_AI_IOCTL_Open(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_OpenAttr_t *       pstArg   = (MI_AI_OpenAttr_t *)ptr;
    MI_U16                   u16DevId = pstArg->u16DevId;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_S32                   s32Ret;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    AUTO_LOCK(env, mi_aiApiCallRwsem);
    CamOsRwsemDownWrite(&g_ModLock);

    s32Ret = MI_COMMON_CheckResourceExist(E_MI_MODULE_ID_AI, MI_AI_RES_KEY(MI_AI_RES_KEY_DEV, u16DevId), env->pstClient->pid);
    if (s32Ret == E_MI_ERR_UNEXIST)
    {
        MI_AI_IMPL_Init();
        s32Ret = MI_AI_IMPL_Open(u16DevId, &pstArg->stAttr);
        if (s32Ret == MI_SUCCESS)
        {
            stResInfo.eModuleId     = E_MI_MODULE_ID_AI;
            stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
            stResInfo.s32Pid        = env->pstClient->pid;
            stResInfo.u64Key        = MI_AI_RES_KEY(MI_AI_RES_KEY_DEV, u16DevId);
            stResInfo.pPrivateData  = NULL;
            stResInfo.u32DataSize   = 0;
            MI_COMMON_AddResource(&stResInfo);
        }
        else
        {
            MI_AI_IMPL_DeInit();
        }
    }
    else
    {
        DBG_ERR(106, "MI AI device %d has been initialized.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
    }

    CamOsRwsemUpWrite(&g_ModLock);
    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_AttachIf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_AttachAttr_t *pstArg = (MI_AI_AttachAttr_t *)ptr;
    MI_AI_If_e aenAiIfs[8];
    MI_U16     u16DevId   = pstArg->u16DevId;
    MI_U8      u8AiIfSize = pstArg->u8AiIfSize;

    if (u8AiIfSize > sizeof(aenAiIfs) / sizeof(aenAiIfs[0]))
    {
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    CamOsMemset(aenAiIfs, 0, sizeof(aenAiIfs));
    CamOsMemcpy(aenAiIfs, pstArg->aenAiIfs, u8AiIfSize * sizeof(MI_AI_If_e));

    return MI_AI_IMPL_AttachIf(u16DevId, aenAiIfs, u8AiIfSize);
}

static MI_S32 MI_AI_IOCTL_Close(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U16                   u16DevId = *(MI_U16 *)ptr;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_S32                   s32Ret;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    AUTO_LOCK(env, mi_aiApiCallRwsem);
    CamOsRwsemDownWrite(&g_ModLock);

    s32Ret = MI_COMMON_CheckResourceExist(E_MI_MODULE_ID_AI, MI_AI_RES_KEY(MI_AI_RES_KEY_DEV, u16DevId), env->pstClient->pid);
    if (s32Ret == MI_SUCCESS)
    {
        stResInfo.eModuleId     = E_MI_MODULE_ID_AI;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_AI_RES_KEY(MI_AI_RES_KEY_DEV, u16DevId);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        s32Ret = MI_COMMON_DelResource(&stResInfo);
        if (s32Ret == MI_SUCCESS)
        {
            s32Ret = MI_AI_IMPL_Close(u16DevId);
            if (s32Ret == MI_SUCCESS)
            {
                MI_AI_IMPL_DeInit();
            }
            else
            {
                MI_COMMON_AddResource(&stResInfo);
            }
        }
    }

    CamOsRwsemUpWrite(&g_ModLock);
    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetChipDevNum(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U8  u8ChipDevNum;
    MI_S32 s32Ret;

    AUTO_LOCK(env, mi_aiApiCallRwsem);
    s32Ret = MI_AI_IMPL_GetChipDevNum(&u8ChipDevNum);
    if (s32Ret == MI_SUCCESS)
    {
        *(MI_U8 *)ptr = u8ChipDevNum;
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetChnNumOfDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_GetChnNumOfDev_t *pstArg = (MI_AI_GetChnNumOfDev_t *)ptr;
    MI_U8  u8ChnNumOfDev;
    MI_S32 s32Ret;

    s32Ret = MI_AI_IMPL_GetChnNumOfDev(pstArg->u16DevId, &u8ChnNumOfDev);
    if (s32Ret == MI_SUCCESS)
    {
        pstArg->u8ChnNumOfDev = u8ChnNumOfDev;
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetDevAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_OpenAttr_t *pstArg = (MI_AI_OpenAttr_t *)ptr;
    MI_AI_Attr_t stAttr;
    MI_S32       s32Ret;

    s32Ret = MI_AI_IMPL_GetDevAttr(pstArg->u16DevId, &stAttr);
    if (s32Ret == MI_SUCCESS)
    {
        pstArg->stAttr = stAttr;
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_EnableChnGrp(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_EnableChnGrp_t *pstArg = (MI_AI_EnableChnGrp_t *)ptr;
    MI_U16                   u16DevId   = pstArg->u16DevId;
    MI_U8                    u8ChnGrpId = pstArg->u8ChnGrpId;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_S32                   s32Ret;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    AUTO_LOCK(env, mi_aiApiCallRwsem);

    s32Ret = MI_COMMON_CheckResourceExist(E_MI_MODULE_ID_AI, MI_AI_RES_KEY(MI_AI_RES_KEY_CHNGRP, MI_AI_CHNGRP_KEY(u16DevId, u8ChnGrpId)),
                                          env->pstClient->pid);
    if (s32Ret == E_MI_ERR_UNEXIST)
    {
        s32Ret = MI_AI_IMPL_EnableChnGrp(u16DevId, u8ChnGrpId);
        if (s32Ret == MI_SUCCESS)
        {
            stResInfo.eModuleId     = E_MI_MODULE_ID_AI;
            stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
            stResInfo.s32Pid        = env->pstClient->pid;
            stResInfo.u64Key        = MI_AI_RES_KEY(MI_AI_RES_KEY_CHNGRP, MI_AI_CHNGRP_KEY(u16DevId, u8ChnGrpId));
            stResInfo.pPrivateData  = NULL;
            stResInfo.u32DataSize   = 0;
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    else
    {
        DBG_ERR(240, "MI AI device %d chngrp %d has been enabled by this user process.\n", u16DevId, u8ChnGrpId);
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_DisableChnGrp(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_DisableChnGrp_t *pstArg = (MI_AI_DisableChnGrp_t *)ptr;
    MI_U16                   u16DevId   = pstArg->u16DevId;
    MI_U8                    u8ChnGrpId = pstArg->u8ChnGrpId;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_S32                   s32Ret;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    AUTO_LOCK(env, mi_aiApiCallRwsem);

    s32Ret = MI_COMMON_CheckResourceExist(E_MI_MODULE_ID_AI, MI_AI_RES_KEY(MI_AI_RES_KEY_CHNGRP, MI_AI_CHNGRP_KEY(u16DevId, u8ChnGrpId)), env->pstClient->pid);
    if (s32Ret == MI_SUCCESS)
    {
        stResInfo.eModuleId     = E_MI_MODULE_ID_AI;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_AI_RES_KEY(MI_AI_RES_KEY_CHNGRP, MI_AI_CHNGRP_KEY(u16DevId, u8ChnGrpId));
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        s32Ret = MI_COMMON_DelResource(&stResInfo);
        if (s32Ret == MI_SUCCESS)
        {
            s32Ret = MI_AI_IMPL_DisableChnGrp(u16DevId, u8ChnGrpId);
            if (s32Ret != MI_SUCCESS)
            {
                MI_COMMON_AddResource(&stResInfo);
            }
        }
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_ChnGrpMuteStatus_t *pstArg = (MI_AI_ChnGrpMuteStatus_t *)ptr;
    MI_U16 u16DevId   = pstArg->u16DevId;
    MI_U8  u8ChnGrpId = pstArg->u8ChnGrpId;
    MI_U8  u8Size     = pstArg->u8MuteSize < MI_AI_MAX_GAIN_NUM ? pstArg->u8MuteSize : MI_AI_MAX_GAIN_NUM;
    MI_BOOL aVal[MI_AI_MAX_GAIN_NUM];

    CamOsMemset(aVal, 0, sizeof(aVal));
    CamOsMemcpy(aVal, pstArg->abMutes, u8Size * sizeof(MI_BOOL));

    return MI_AI_IMPL_SetMute(u16DevId, u8ChnGrpId, aVal, u8Size);
}

static MI_S32 MI_AI_IOCTL_GetMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_ChnGrpMuteStatus_t *pstArg = (MI_AI_ChnGrpMuteStatus_t *)ptr;
    MI_U16 u16DevId   = pstArg->u16DevId;
    MI_U8  u8ChnGrpId = pstArg->u8ChnGrpId;
    MI_U8  u8Size;
    MI_BOOL aVal[MI_AI_MAX_GAIN_NUM];
    MI_S32 s32Ret;

    CamOsMemset(aVal, 0, sizeof(aVal));
    s32Ret = MI_AI_IMPL_GetMute(u16DevId, u8ChnGrpId, aVal, &u8Size);
    if (s32Ret == MI_SUCCESS)
    {
        pstArg->u8MuteSize = u8Size;
        CamOsMemcpy(pstArg->abMutes, aVal, u8Size * sizeof(MI_BOOL));
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetDpgaGain(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_ChnGrpDpgaGain_t *pstArg = (MI_AI_ChnGrpDpgaGain_t *)ptr;
    MI_U16 u16DevId   = pstArg->u16DevId;
    MI_U8  u8ChnGrpId = pstArg->u8ChnGrpId;
    MI_U8  u8Size     = pstArg->u8GainSize < MI_AI_MAX_GAIN_NUM ? pstArg->u8GainSize : MI_AI_MAX_GAIN_NUM;
    MI_S16 aVal[MI_AI_MAX_GAIN_NUM];

    CamOsMemset(aVal, 0, sizeof(aVal));
    CamOsMemcpy(aVal, pstArg->as16DpgaGains, u8Size * sizeof(MI_S16));

    return MI_AI_IMPL_SetDpgaGain(u16DevId, u8ChnGrpId, aVal, u8Size);
}

static MI_S32 MI_AI_IOCTL_GetDpgaGain(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_ChnGrpDpgaGain_t *pstArg = (MI_AI_ChnGrpDpgaGain_t *)ptr;
    MI_U16 u16DevId   = pstArg->u16DevId;
    MI_U8  u8ChnGrpId = pstArg->u8ChnGrpId;
    MI_U8  u8Size;
    MI_S16 aVal[MI_AI_MAX_GAIN_NUM];
    MI_S32 s32Ret;

    CamOsMemset(aVal, 0, sizeof(aVal));
    s32Ret = MI_AI_IMPL_GetDpgaGain(u16DevId, u8ChnGrpId, aVal, &u8Size);
    if (s32Ret == MI_SUCCESS)
    {
        pstArg->u8GainSize = u8Size;
        CamOsMemcpy(pstArg->as16DpgaGains, aVal, u8Size * sizeof(MI_S16));
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetIfGain(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_IfGain_t *pstArg = (MI_AI_IfGain_t *)ptr;
    MI_AI_If_e enAiIf = pstArg->enAiIf;
    MI_S16 left    = pstArg->s16LeftGain;
    MI_S16 right   = pstArg->s16RightGain;

    AUTO_LOCK(env, mi_aiApiCallRwsem);

    return MI_AI_IMPL_SetIfGain(enAiIf, left, right);
}

static MI_S32 MI_AI_IOCTL_GetIfGain(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_IfGain_t *pstArg = (MI_AI_IfGain_t *)ptr;
    MI_AI_If_e enAiIf = pstArg->enAiIf;
    MI_S16 left;
    MI_S16 right;
    MI_S32 s32Ret;

    AUTO_LOCK(env, mi_aiApiCallRwsem);
    s32Ret = MI_AI_IMPL_GetIfGain(enAiIf, &left, &right);
    if (s32Ret == MI_SUCCESS)
    {
        pstArg->s16LeftGain = left;
        pstArg->s16RightGain = right;
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetI2sConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_I2sConfig_t *pstArg = (MI_AI_I2sConfig_t *)ptr;
    MI_AI_If_e          enIf     = pstArg->enAiI2SIf;
    MI_AUDIO_I2sConfig_t stConfig = pstArg->stConfig;

    AUTO_LOCK(env, mi_aiApiCallRwsem);

    return MI_AI_IMPL_SetI2sConfig(enIf, &stConfig);
}

static MI_S32 MI_AI_IOCTL_GetI2sConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_I2sConfig_t *pstArg = (MI_AI_I2sConfig_t *)ptr;
    MI_AI_If_e          enIf = pstArg->enAiI2SIf;
    MI_AUDIO_I2sConfig_t stConfig;
    MI_S32               s32Ret;

    AUTO_LOCK(env, mi_aiApiCallRwsem);
    s32Ret = MI_AI_IMPL_GetI2sConfig(enIf, &stConfig);
    if (s32Ret == MI_SUCCESS)
    {
        pstArg->stConfig = stConfig;
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetChnGrpBufInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_ChnGrpBufInfo_t *pstArg = (MI_AI_ChnGrpBufInfo_t *)ptr;
    MI_BOOL           bInterleaved;
    MI_AUDIO_Format_e enFormat;
    MI_U8             u8TotalChnCntOfBuf;
    MI_U8             u8IfChnCntOfBuf;
    MI_U8             u8EchoChnCntOfBuf;
    MI_S32            s32Ret;

    s32Ret = MI_AI_IMPL_GetChnGrpBufInfo(pstArg->u16DevId, &bInterleaved, &enFormat, &u8TotalChnCntOfBuf, &u8IfChnCntOfBuf, &u8EchoChnCntOfBuf);
    if (s32Ret == MI_SUCCESS)
    {
        pstArg->bInterleaved       = bInterleaved;
        pstArg->enFormat           = enFormat;
        pstArg->u8TotalChnCntOfBuf = u8TotalChnCntOfBuf;
        pstArg->u8IfChnCntOfBuf    = u8IfChnCntOfBuf;
        pstArg->u8EchoChnCntOfBuf  = u8EchoChnCntOfBuf;
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetChnGrpEnableStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_ChnGrpEnableStatus_t *pstArg = (MI_AI_ChnGrpEnableStatus_t *)ptr;
    MI_BOOL bChnGrpEnable;
    MI_S32  s32Ret;

    s32Ret = MI_AI_IMPL_GetChnGrpEnableStatus(pstArg->u16DevId, pstArg->u8ChnGrpId, &bChnGrpEnable);
    if (s32Ret == MI_SUCCESS)
    {
        pstArg->bChnGrpEnable = bChnGrpEnable;
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetIfMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_IfMute_t *pstArg = (MI_AI_IfMute_t *)ptr;
    MI_AI_If_e enAiIf = pstArg->enAiIf;
    MI_BOOL left    = pstArg->bLeftMute;
    MI_BOOL right   = pstArg->bRightMute;

    AUTO_LOCK(env, mi_aiApiCallRwsem);

    return MI_AI_IMPL_SetIfMute(enAiIf, left, right);
}

static MI_S32 MI_AI_IOCTL_GetIfMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_IfMute_t *pstArg = (MI_AI_IfMute_t *)ptr;
    MI_AI_If_e enAiIf = pstArg->enAiIf;
    MI_BOOL left;
    MI_BOOL right;
    MI_S32 s32Ret;

    AUTO_LOCK(env, mi_aiApiCallRwsem);
    s32Ret = MI_AI_IMPL_GetIfMute(enAiIf, &left, &right);
    if (s32Ret == MI_SUCCESS)
    {
        pstArg->bLeftMute = left;
        pstArg->bRightMute = right;
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_OpenWithCfgFile(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AI_DevConfigFilePath_t *pstArg = (MI_AI_DevConfigFilePath_t *)ptr;
    MI_U16                   u16DevId = pstArg->u16DevId;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_S32                   s32Ret;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    AUTO_LOCK(env, mi_aiApiCallRwsem);
    CamOsRwsemDownWrite(&g_ModLock);

    s32Ret = MI_COMMON_CheckResourceExist(E_MI_MODULE_ID_AI, MI_AI_RES_KEY(MI_AI_RES_KEY_DEV, u16DevId), env->pstClient->pid);
    if (s32Ret == E_MI_ERR_UNEXIST)
    {
        pstArg->u8ConfigFilePath[sizeof(pstArg->u8ConfigFilePath) - 1] = 0;
        MI_AI_IMPL_Init();
        s32Ret = MI_AI_IMPL_OpenWithCfgFile(u16DevId, pstArg->u8ConfigFilePath);
        if (s32Ret == MI_SUCCESS)
        {
            stResInfo.eModuleId     = E_MI_MODULE_ID_AI;
            stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
            stResInfo.s32Pid        = env->pstClient->pid;
            stResInfo.u64Key        = MI_AI_RES_KEY(MI_AI_RES_KEY_DEV, u16DevId);
            stResInfo.pPrivateData  = NULL;
            stResInfo.u32DataSize   = 0;
            MI_COMMON_AddResource(&stResInfo);
        }
        else
        {
            MI_AI_IMPL_DeInit();
        }
    }
    else
    {
        DBG_ERR(541, "MI AI device %d has been initialized.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
    }

    CamOsRwsemUpWrite(&g_ModLock);
    return s32Ret;
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {
    {MI_AI_IOCTL_Open, sizeof(MI_AI_OpenAttr_t)},
    {MI_AI_IOCTL_Close, sizeof(MI_U16)},
    {MI_AI_IOCTL_AttachIf, sizeof(MI_AI_AttachAttr_t)},
    {MI_AI_IOCTL_GetChipDevNum, sizeof(MI_U8)},
    {MI_AI_IOCTL_GetChnNumOfDev, sizeof(MI_AI_GetChnNumOfDev_t)},
    {MI_AI_IOCTL_GetDevAttr, sizeof(MI_AI_OpenAttr_t)},
    {MI_AI_IOCTL_EnableChnGrp, sizeof(MI_AI_EnableChnGrp_t)},
    {MI_AI_IOCTL_DisableChnGrp, sizeof(MI_AI_DisableChnGrp_t)},
    {MI_AI_IOCTL_SetDpgaGain, sizeof(MI_AI_ChnGrpDpgaGain_t)},
    {MI_AI_IOCTL_GetDpgaGain, sizeof(MI_AI_ChnGrpDpgaGain_t)},
    {MI_AI_IOCTL_SetMute, sizeof(MI_AI_ChnGrpMuteStatus_t)},
    {MI_AI_IOCTL_GetMute, sizeof(MI_AI_ChnGrpMuteStatus_t)},
    {MI_AI_IOCTL_SetIfGain, sizeof(MI_AI_IfGain_t)},
    {MI_AI_IOCTL_GetIfGain, sizeof(MI_AI_IfGain_t)},
    {MI_AI_IOCTL_SetI2sConfig, sizeof(MI_AI_I2sConfig_t)},
    {MI_AI_IOCTL_GetI2sConfig, sizeof(MI_AI_I2sConfig_t)},
    {MI_AI_IOCTL_GetChnGrpBufInfo, sizeof(MI_AI_ChnGrpBufInfo_t)},
    {MI_AI_IOCTL_GetChnGrpEnableStatus, sizeof(MI_AI_ChnGrpEnableStatus_t)},
    {MI_AI_IOCTL_SetIfMute, sizeof(MI_AI_IfMute_t)},
    {MI_AI_IOCTL_GetIfMute, sizeof(MI_AI_IfMute_t)},
    {MI_AI_IOCTL_OpenWithCfgFile, sizeof(MI_AI_DevConfigFilePath_t)},
};

static void MI_AI_IOCTL_Insmod(const char *name)
{
    CamOsRwsemInit(&g_ModLock);
    MI_AI_IMPL_InitGlobalData();
    CamOsPrintf("module [%s] init\n", name);
}

static void MI_AI_IOCTL_Rmmod(const char *name)
{
    CamOsRwsemDeinit(&g_ModLock);
    MI_AI_IMPL_DeInitGlobalData();
    CamOsPrintf("module [%s] deinit\n", name);
}

static MI_S32 MI_AI_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    MI_U32 u32Val;

    if (pstResInfo->eModuleId != E_MI_MODULE_ID_AI)
    {
        return -1;
    }

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        u32Val = (MI_U32)(pstResInfo->u64Key >> 32);
        if ((MI_U32)pstResInfo->u64Key == MI_AI_RES_KEY_DEV)
        {
            CamOsRwsemDownWrite(&g_ModLock);
            MI_AI_IMPL_Close((MI_U16)u32Val);
            MI_AI_IMPL_DeInit();
            CamOsRwsemUpWrite(&g_ModLock);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        u32Val = (MI_U32)(pstResInfo->u64Key >> 32);
        if ((MI_U32)pstResInfo->u64Key == MI_AI_RES_KEY_CHNGRP)
        {
            MI_AI_IMPL_DisableChnGrp((MI_U16)(u32Val >> 16), (MI_U8)u32Val);
        }
    }

    DBG_INFO(621, "[MI_AI] Free Resource Process %d, %llx\n", pstResInfo->eProcessLevel, pstResInfo->u64Key);
    MI_COMMON_DelResource(pstResInfo);

    return MI_SUCCESS;
}

static void MI_AI_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_AI_IMPL_CheckAndPrintModulePara();
}

static void MI_AI_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_AI, client->pid, MI_AI_IOCTL_FreeResource);
}

MI_MODULE_IOCTL_DEFINE(ai, E_MI_MODULE_ID_AI, mi_aiApiCallRwsem, g_ioctlTable, MI_AI_IOCTL_ProcessInit, MI_AI_IOCTL_ProcessExit,
                       MI_AI_IOCTL_Insmod, MI_AI_IOCTL_Rmmod, NULL, NULL, NULL, NULL);
