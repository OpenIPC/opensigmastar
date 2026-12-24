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
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"
#include "ai_ioctl.h"
#include "../../../impl/ai/mi_ai_impl.h"

#define MI_AI_CMD_MAX (sizeof(g_ioctlTable) / sizeof(g_ioctlTable[0]))

#define MI_AI_RES_KEY_INIT   0
#define MI_AI_RES_KEY_DEV    1
#define MI_AI_RES_KEY_CHNGRP 2

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MI_AI_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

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
MI_BOOL IS_PRINT_MATCH_ai(int level, const char *file, const char *func);

static CamOsRwsem_t mi_aiApiCallRwsem;

static MI_S32 MI_AI_IOCTL_Open(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret;
    MI_AI_OpenAttr_t        *pstOpenAttr = (MI_AI_OpenAttr_t *)ptr;
    MI_U16                   u16DevId    = pstOpenAttr->u16DevId;
    MI_AI_Attr_t            *pstAttr     = &pstOpenAttr->stAttr;
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    s32Ret = MI_AI_IMPL_Open(u16DevId, pstAttr);
    if (s32Ret == MI_SUCCESS)
    {
        stResInfo.eModuleId     = E_MI_MODULE_ID_AI;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_AI_RES_KEY(MI_AI_RES_KEY_DEV, u16DevId);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_AttachIf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32              s32Ret;
    MI_AI_AttachAttr_t *pstAttachAttr = (MI_AI_AttachAttr_t *)ptr;
    MI_U16              u16DevId      = pstAttachAttr->u16DevId;
    MI_AI_If_e          aenAiIfs[4];
    MI_U8               u8AiIfSize = pstAttachAttr->u8AiIfSize;

    memset(aenAiIfs, 0, sizeof(aenAiIfs));
    memcpy(aenAiIfs, pstAttachAttr->aenAiIfs, min(sizeof(MI_AI_If_e) * u8AiIfSize, sizeof(aenAiIfs)));
    s32Ret = MI_AI_IMPL_AttachIf(u16DevId, aenAiIfs, u8AiIfSize);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_Close(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret;
    MI_U16                   u16DevId = *(MI_U16 *)ptr;
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    stResInfo.eModuleId     = E_MI_MODULE_ID_AI;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_AI_RES_KEY(MI_AI_RES_KEY_DEV, u16DevId);
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_AI_IMPL_Close(u16DevId);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetChipDevNum(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U8 *pu8ChipDevNum = (MI_U8 *)ptr;
    MI_U8  u8ChipDevNum;

    AUTO_LOCK(env, mi_aiApiCallRwsem);
    s32Ret = MI_AI_IMPL_GetChipDevNum(&u8ChipDevNum);
    if (s32Ret == MI_SUCCESS)
    {
        *pu8ChipDevNum = u8ChipDevNum;
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetChnNumOfDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret;
    MI_AI_GetChnNumOfDev_t *pstGetChnNumOfDev = (MI_AI_GetChnNumOfDev_t *)ptr;
    MI_U16                  u16DevId          = pstGetChnNumOfDev->u16DevId;
    MI_U8                   u8ChnNumOfDev;

    s32Ret = MI_AI_IMPL_GetChnNumOfDev(u16DevId, &u8ChnNumOfDev);
    if (s32Ret == MI_SUCCESS)
    {
        pstGetChnNumOfDev->u8ChnNumOfDev = u8ChnNumOfDev;
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetDevAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32            s32Ret;
    MI_AI_OpenAttr_t *pstGetDevAttr = (MI_AI_OpenAttr_t *)ptr;
    MI_U16            u16DevId      = pstGetDevAttr->u16DevId;
    MI_AI_Attr_t      stAttr;

    s32Ret = MI_AI_IMPL_GetDevAttr(u16DevId, &stAttr);
    if (s32Ret == MI_SUCCESS)
    {
        pstGetDevAttr->stAttr = stAttr;
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_EnableChnGrp(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret;
    MI_AI_EnableChnGrp_t    *pstEnableChnGrp = (MI_AI_EnableChnGrp_t *)ptr;
    MI_U16                   u16DevId        = pstEnableChnGrp->u16DevId;
    MI_U8                    u8ChnGrpId      = pstEnableChnGrp->u8ChnGrpId;
    MI_U32                   u32Key          = (u16DevId << 16) | u8ChnGrpId;
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    s32Ret = MI_AI_IMPL_EnableChnGrp(u16DevId, u8ChnGrpId);
    if (s32Ret == MI_SUCCESS)
    {
        stResInfo.eModuleId     = E_MI_MODULE_ID_AI;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_AI_RES_KEY(MI_AI_RES_KEY_CHNGRP, u32Key);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_DisableChnGrp(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret;
    MI_AI_DisableChnGrp_t   *pstDisableChnGrp = (MI_AI_DisableChnGrp_t *)ptr;
    MI_U16                   u16DevId         = pstDisableChnGrp->u16DevId;
    MI_U8                    u8ChnGrpId       = pstDisableChnGrp->u8ChnGrpId;
    MI_U32                   u32Key           = (u16DevId << 16) | u8ChnGrpId;
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    stResInfo.eModuleId     = E_MI_MODULE_ID_AI;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_AI_RES_KEY(MI_AI_RES_KEY_CHNGRP, u32Key);
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_AI_IMPL_DisableChnGrp(u16DevId, u8ChnGrpId);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_ChnGrpMuteStatus_t *pstSetChnGrpMuteStatus = (MI_AI_ChnGrpMuteStatus_t *)ptr;
    MI_U16 u16DevId   = pstSetChnGrpMuteStatus->u16DevId;
    MI_U8  u8ChnGrpId = pstSetChnGrpMuteStatus->u8ChnGrpId;
    MI_BOOL bMute[8] = {0};
    MI_U8  u8MuteSize = pstSetChnGrpMuteStatus->u8MuteSize;

    u8MuteSize = MIN(u8MuteSize, sizeof(bMute) / sizeof(bMute[0]));
    memcpy(bMute, pstSetChnGrpMuteStatus->abMutes, sizeof(MI_BOOL) * u8MuteSize);
    s32Ret = MI_AI_IMPL_SetMute(u16DevId, u8ChnGrpId, bMute, u8MuteSize);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_ChnGrpMuteStatus_t *pstGetChnGrpMuteStatus = (MI_AI_ChnGrpMuteStatus_t *)ptr;
    MI_U16 u16DevId   = pstGetChnGrpMuteStatus->u16DevId;
    MI_U8  u8ChnGrpId = pstGetChnGrpMuteStatus->u8ChnGrpId;
    MI_BOOL bMute[8] = {0};
    MI_U8  u8MuteSize;

    s32Ret = MI_AI_IMPL_GetMute(u16DevId, u8ChnGrpId, bMute, &u8MuteSize);
    if (s32Ret == MI_SUCCESS)
    {
        pstGetChnGrpMuteStatus->u8MuteSize = u8MuteSize;
        memcpy(pstGetChnGrpMuteStatus->abMutes, bMute, sizeof(MI_BOOL) * u8MuteSize);
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetDpgaGain(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_ChnGrpDpgaGain_t *pstSetChnGrpDpgaGain = (MI_AI_ChnGrpDpgaGain_t *)ptr;
    MI_U16 u16DevId   = pstSetChnGrpDpgaGain->u16DevId;
    MI_U8  u8ChnGrpId = pstSetChnGrpDpgaGain->u8ChnGrpId;
    MI_S8 as8DpgaGains[8] = {0};
    MI_U8  u8GainSize = pstSetChnGrpDpgaGain->u8GainSize;

    u8GainSize = MIN(u8GainSize, sizeof(as8DpgaGains) / sizeof(as8DpgaGains[0]));
    memcpy(as8DpgaGains, pstSetChnGrpDpgaGain->as8DpgaGains, sizeof(MI_S8) * u8GainSize);
    s32Ret = MI_AI_IMPL_SetDpgaGain(u16DevId, u8ChnGrpId, as8DpgaGains, u8GainSize);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetDpgaGain(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_ChnGrpDpgaGain_t *pstGetChnGrpDpgaGain = (MI_AI_ChnGrpDpgaGain_t *)ptr;
    MI_U16 u16DevId   = pstGetChnGrpDpgaGain->u16DevId;
    MI_U8  u8ChnGrpId = pstGetChnGrpDpgaGain->u8ChnGrpId;
    MI_S8 as8DpgaGains[8] = {0};
    MI_U8  u8GainSize;

    s32Ret = MI_AI_IMPL_GetDpgaGain(u16DevId, u8ChnGrpId, as8DpgaGains, &u8GainSize);
    if (s32Ret == MI_SUCCESS)
    {
        pstGetChnGrpDpgaGain->u8GainSize = u8GainSize;
        memcpy(pstGetChnGrpDpgaGain->as8DpgaGains, as8DpgaGains, sizeof(MI_S8) * u8GainSize);
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetIfGain(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32          s32Ret;
    MI_AI_IfGain_t *pstSetIfGain = (MI_AI_IfGain_t *)ptr;
    MI_AI_If_e      enIf         = pstSetIfGain->enAiIf;
    MI_S8           s8LeftGain   = pstSetIfGain->s8LeftGain;
    MI_S8           s8RightGain  = pstSetIfGain->s8RightGain;

    AUTO_LOCK(env, mi_aiApiCallRwsem);
    s32Ret = MI_AI_IMPL_SetIfGain(enIf, s8LeftGain, s8RightGain);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetIfGain(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32          s32Ret;
    MI_AI_IfGain_t *pstGetIfGain = (MI_AI_IfGain_t *)ptr;
    MI_AI_If_e      enIf         = pstGetIfGain->enAiIf;
    MI_S8           s8LeftIfGain;
    MI_S8           s8RightIfGain;

    AUTO_LOCK(env, mi_aiApiCallRwsem);
    s32Ret = MI_AI_IMPL_GetIfGain(enIf, &s8LeftIfGain, &s8RightIfGain);
    if (s32Ret == MI_SUCCESS)
    {
        pstGetIfGain->s8LeftGain  = s8LeftIfGain;
        pstGetIfGain->s8RightGain = s8RightIfGain;
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetI2sConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32               s32Ret;
    MI_AI_I2sConfig_t   *pstSetI2sConfig = (MI_AI_I2sConfig_t *)ptr;
    MI_AI_If_e           enIf            = pstSetI2sConfig->enAiI2SIf;
    MI_AUDIO_I2sConfig_t stConfig;

    stConfig = pstSetI2sConfig->stConfig;
    AUTO_LOCK(env, mi_aiApiCallRwsem);
    s32Ret = MI_AI_IMPL_SetI2sConfig(enIf, &stConfig);

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetI2sConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32               s32Ret;
    MI_AI_I2sConfig_t   *pstGetI2sConfig = (MI_AI_I2sConfig_t *)ptr;
    MI_AI_If_e           enIf            = pstGetI2sConfig->enAiI2SIf;
    MI_AUDIO_I2sConfig_t stConfig;

    AUTO_LOCK(env, mi_aiApiCallRwsem);
    s32Ret = MI_AI_IMPL_GetI2sConfig(enIf, &stConfig);
    if (s32Ret == MI_SUCCESS)
    {
        pstGetI2sConfig->stConfig = stConfig;
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetChnGrpBufInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                s32Ret;
    MI_AI_ChnGrpBufInfo_t *pstGetChnGrpBufInfo = (MI_AI_ChnGrpBufInfo_t *)ptr;
    MI_U16                u16DevId            = pstGetChnGrpBufInfo->u16DevId;
    MI_BOOL               bInterleaved;
    MI_AUDIO_Format_e     enFormat;
    MI_U8                 u8TotalChnCntOfBuf;
    MI_U8                 u8IfChnCntOfBuf;
    MI_U8                 u8EchoChnCntOfBuf;

    s32Ret = MI_AI_IMPL_GetChnGrpBufInfo(u16DevId, &bInterleaved, &enFormat, &u8TotalChnCntOfBuf, &u8IfChnCntOfBuf,
                                         &u8EchoChnCntOfBuf);
    if (s32Ret == MI_SUCCESS)
    {
        pstGetChnGrpBufInfo->bInterleaved       = bInterleaved;
        pstGetChnGrpBufInfo->enFormat           = enFormat;
        pstGetChnGrpBufInfo->u8TotalChnCntOfBuf = u8TotalChnCntOfBuf;
        pstGetChnGrpBufInfo->u8IfChnCntOfBuf    = u8IfChnCntOfBuf;
        pstGetChnGrpBufInfo->u8EchoChnCntOfBuf  = u8EchoChnCntOfBuf;
    }

    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetChnGrpEnableStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                      s32Ret;
    MI_AI_ChnGrpEnableStatus_t *pstEnableStatus = (MI_AI_ChnGrpEnableStatus_t *)ptr;
    MI_U16                      u16DevId        = pstEnableStatus->u16DevId;
    MI_U8                       u8ChnGrpId      = pstEnableStatus->u8ChnGrpId;
    MI_BOOL                     bChnGrpEnable;

    s32Ret = MI_AI_IMPL_GetChnGrpEnableStatus(u16DevId, u8ChnGrpId, &bChnGrpEnable);
    if (s32Ret == MI_SUCCESS)
    {
        pstEnableStatus->bChnGrpEnable = bChnGrpEnable;
    }

    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[] = {
    MI_AI_IOCTL_Open,
    MI_AI_IOCTL_Close,
    MI_AI_IOCTL_AttachIf,
    MI_AI_IOCTL_GetChipDevNum,
    MI_AI_IOCTL_GetChnNumOfDev,
    MI_AI_IOCTL_GetDevAttr,
    MI_AI_IOCTL_EnableChnGrp,
    MI_AI_IOCTL_DisableChnGrp,
    MI_AI_IOCTL_SetDpgaGain,
    MI_AI_IOCTL_GetDpgaGain,
    MI_AI_IOCTL_SetMute,
    MI_AI_IOCTL_GetMute,
    MI_AI_IOCTL_SetIfGain,
    MI_AI_IOCTL_GetIfGain,
    MI_AI_IOCTL_SetI2sConfig,
    MI_AI_IOCTL_GetI2sConfig,
    MI_AI_IOCTL_GetChnGrpBufInfo,
    MI_AI_IOCTL_GetChnGrpEnableStatus,
};

static void MI_AI_IOCTL_Insmod(const char *name)
{
    CamOsPrintf("module [%s] init\n", name);
    MI_AI_IMPL_InitGlobalData();
}

static void MI_AI_IOCTL_Rmmod(const char *name)
{
    CamOsPrintf("module [%s] deinit\n", name);
    MI_AI_IMPL_DeInitGlobalData();
}

static MI_S32 MI_AI_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    MI_U16 u16DevId;
    MI_U8  u8ChnGrpId;
    MI_U32 u32Key;

    if (pstResInfo->eModuleId != E_MI_MODULE_ID_AI)
    {
        return -1;
    }

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_AI_RES_KEY_INIT)
        {
            MI_AI_IMPL_DeInit();
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_AI_RES_KEY_DEV)
        {
            u16DevId = pstResInfo->u64Key >> 32;
            MI_AI_IMPL_Close(u16DevId);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_2)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_AI_RES_KEY_CHNGRP)
        {
            u32Key     = pstResInfo->u64Key >> 32;
            u16DevId   = u32Key >> 16;
            u8ChnGrpId = u32Key & 0xFF;
            MI_AI_IMPL_DisableChnGrp(u16DevId, u8ChnGrpId);
        }
    }
    MI_COMMON_DelResource(pstResInfo);

    return MI_SUCCESS;
}

static void MI_AI_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_AI_IMPL_Init();

    stResInfo.eModuleId     = E_MI_MODULE_ID_AI;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = MI_AI_RES_KEY(MI_AI_RES_KEY_INIT, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    MI_COMMON_AddResource(&stResInfo);
}

static void MI_AI_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_AI, client->pid, MI_AI_IOCTL_FreeResource);
}


static MI_DEVICE_Object_t ai__midevice = {
    .name         = "ai",
    .module_id    = E_MI_MODULE_ID_AI,
    .minor        = 0,
    .ioctl_table  = g_ioctlTable,
    .table_size   = MI_AI_CMD_MAX,
    .connected    = MI_AI_IOCTL_ProcessInit,
    .disconnected = MI_AI_IOCTL_ProcessExit,
    .pstRwsem     = &mi_aiApiCallRwsem,
};

static MI_DBG_LEVEL_e ai_debug_level = MI_DBG_WRN;
static char          ai_debug_file[256];
static char          ai_debug_func[256];
module_param(ai_debug_level, uint, 0644);
module_param_string(ai_debug_file, ai_debug_file, sizeof(ai_debug_file), 0644);
module_param_string(ai_debug_func, ai_debug_func, sizeof(ai_debug_func), 0644);

static CamProcEntry_t *debug_level_file;
static CamProcEntry_t *debug_file_file;
static CamProcEntry_t *debug_func_file;
static CamProcEntry_t *module_version_file;

MI_MODULE_Insmod ai__Insmod __initdata = MI_AI_IOCTL_Insmod;
MI_MODULE_Rmmod ai__Rmmod   __exitdata = MI_AI_IOCTL_Rmmod;

int __init ai__module_init(void)
{
    INIT_LIST_HEAD(&ai__midevice.list);
    CamOsRwsemInit(&mi_aiApiCallRwsem);
    ai__midevice.dir    = CamProcMkdir("mi_ai", MI_DEVICE_GetProcModuleDir());
    debug_level_file    = CamProcCreate("debug_level", ai__midevice.dir, number_show, number_write, &ai_debug_level);
    debug_file_file     = CamProcCreate("debug_file", ai__midevice.dir, debug_show, debug_write, ai_debug_file);
    debug_func_file     = CamProcCreate("debug_func", ai__midevice.dir, debug_show, debug_write, ai_debug_func);
    module_version_file = CamProcCreate("module_version_file", ai__midevice.dir, version_show, NULL,
                                        "Sigmastar Module version: project_commit.699b9f2 sdk_commit.7d2dfd4 "
                                        "mhal_commit.f76c372 build_time.20240618152514");
    if (ai__Insmod)
    {
        ai__Insmod(ai__midevice.name);
    }

    return MI_DEVICE_Register(&ai__midevice);
}

void __exit ai__module_exit(void)
{
    MI_DEVICE_Unregister(&ai__midevice);
    if (ai__Rmmod)
    {
        ai__Rmmod(ai__midevice.name);
    }
    CamProcRemoveEntry("debug_level", ai__midevice.dir);
    CamProcRemoveEntry("debug_file", ai__midevice.dir);
    CamProcRemoveEntry("debug_func", ai__midevice.dir);
    CamProcRemoveEntry("module_version_file", ai__midevice.dir);
    CamProcRemoveEntry("mi_ai", MI_DEVICE_GetProcModuleDir());
    CamOsRwsemDeinit(&mi_aiApiCallRwsem);
}

CamProcEntry_t *MI_DEVICE_GetSelfDir_ai(void)
{
    return ai__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance_ai(void)
{
    return &ai__midevice;
}

MI_BOOL IS_PRINT_MATCH_ai(int level, const char *file, const char *func)
{
    const char *p = NULL;

    if (level <= ai_debug_level)
    {
        return TRUE;
    }

    if (ai_debug_file[0])
    {
        p = strrchr(file, '/');
        if (p)
        {
            file = p + 1;
        }
        if (strstr(ai_debug_file, file))
        {
            return TRUE;
        }
    }

    if (ai_debug_func[0] && strstr(ai_debug_func, func))
    {
        return TRUE;
    }

    return FALSE;
}

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_ai(int cmd)
{
    if (_IOC_NR(cmd) < MI_AI_CMD_MAX)
    {
        return g_ioctlTable[_IOC_NR(cmd)];
    }

    return NULL;
}
