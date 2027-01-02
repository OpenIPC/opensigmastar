#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "common/mi_common_process.h"
#include "mi_fb_datatype.h"
#include "fb_ioctl.h"
#include "mi_fb_impl.h"
#include "internal/kernel/mi_module_ioctl.h"

static MI_S32 MI_FB_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_DeInit(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_Open(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_Close(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_Mmap(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_PanDisplay(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_WaitForVsync(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_GetVarScreenInfo(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_SetVarScreenInfo(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_GetFixScreenInfo(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_Munmap(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_GetScreenLocation(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_SetScreenLocation(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_GetDisplayLayerAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_SetDisplayLayerAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_GetCursorAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_SetCursorAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_GetAlpha(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_SetAlpha(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_GetColorKey(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_SetColoeKey(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_SetCmap(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_GetCmap(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_SetShow(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_GetShow(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_SetCompressionInfo(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_FB_IOCTL_GetCompressionInfo(MI_DEVICE_Context_t *env, void *ptr);




static CamOsRwsem_t mi_fbApiCallRwsem;


static MI_DEVICE_IoctlWrapper_t g_stIoctlTable[27] = {
    {.ioctl_func = MI_FB_IOCTL_Init, .u32IoctlSize = 4},
    {.ioctl_func = MI_FB_IOCTL_DeInit, .u32IoctlSize = 4},
    {.ioctl_func = MI_FB_IOCTL_Open, .u32IoctlSize = 1},
    {.ioctl_func = MI_FB_IOCTL_Close, .u32IoctlSize = 1},
    {.ioctl_func = MI_FB_IOCTL_Mmap, .u32IoctlSize = 12},
    {.ioctl_func = MI_FB_IOCTL_PanDisplay, .u32IoctlSize = 112},
    {.ioctl_func = MI_FB_IOCTL_WaitForVsync, .u32IoctlSize = 1},
    {.ioctl_func = MI_FB_IOCTL_GetVarScreenInfo, .u32IoctlSize = 112},
    {.ioctl_func = MI_FB_IOCTL_SetVarScreenInfo, .u32IoctlSize = 112},
    {.ioctl_func = MI_FB_IOCTL_GetFixScreenInfo, .u32IoctlSize = 88},
    {.ioctl_func = MI_FB_IOCTL_Munmap, .u32IoctlSize = 12},
    {.ioctl_func = MI_FB_IOCTL_GetScreenLocation, .u32IoctlSize = 10},
    {.ioctl_func = MI_FB_IOCTL_SetScreenLocation, .u32IoctlSize = 10},
    {.ioctl_func = MI_FB_IOCTL_GetDisplayLayerAttr, .u32IoctlSize = 56},
    {.ioctl_func = MI_FB_IOCTL_SetDisplayLayerAttr, .u32IoctlSize = 56},
    {.ioctl_func = MI_FB_IOCTL_GetCursorAttr, .u32IoctlSize = 72},
    {.ioctl_func = MI_FB_IOCTL_SetCursorAttr, .u32IoctlSize = 72},
    {.ioctl_func = MI_FB_IOCTL_GetAlpha, .u32IoctlSize = 10},
    {.ioctl_func = MI_FB_IOCTL_SetAlpha, .u32IoctlSize = 10},
    {.ioctl_func = MI_FB_IOCTL_GetColorKey, .u32IoctlSize = 5},
    {.ioctl_func = MI_FB_IOCTL_SetColoeKey, .u32IoctlSize = 5},
    {.ioctl_func = MI_FB_IOCTL_SetCmap, .u32IoctlSize = 48},
    {.ioctl_func = MI_FB_IOCTL_GetCmap, .u32IoctlSize = 48},
    {.ioctl_func = MI_FB_IOCTL_GetShow, .u32IoctlSize = 2},
    {.ioctl_func = MI_FB_IOCTL_SetShow, .u32IoctlSize = 2},
    {.ioctl_func = MI_FB_IOCTL_SetCompressionInfo, .u32IoctlSize = 16},
    {.ioctl_func = MI_FB_IOCTL_GetCompressionInfo, .u32IoctlSize = 16},
};

static MI_S32 MI_FB_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_Init();
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_DeInit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_DeInit();
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_Open(MI_DEVICE_Context_t *env, void *ptr)
{
    u8 u8FbId;
    MI_COMMON_ProcessLevel_e MVar1;
    MI_COMMON_ResourceInfo_t stResInfo;

    u8FbId = *(u8 *)ptr;
    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_Open(u8FbId);
    if (MVar1 == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        stResInfo.eModuleId = E_MI_MODULE_ID_FB;
        *(u32 *)&stResInfo.u64Key = 1;
        stResInfo.eProcessLevel = MVar1;
        *(u32 *)((char *)&stResInfo.u64Key + 4) = (u32)u8FbId;
        if (env->pstClient == NULL)
        {
            stResInfo.s32Pid = CamOsThreadGetPID();
        }
        else
            stResInfo.s32Pid = env->pstClient->pid;
        stResInfo.pPrivateData = NULL;
        stResInfo.u32DataSize = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_Close(MI_DEVICE_Context_t *env, void *ptr)
{
    u8 u8FbId;
    int iVar1;
    MI_COMMON_ResourceInfo_t stResInfo;

    u8FbId = *(u8 *)ptr;
    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->bRwsem = 1;
    *(u32 *)&stResInfo.u64Key = 1;
    env->pstRwsem = &mi_fbApiCallRwsem;
    stResInfo.eModuleId = E_MI_MODULE_ID_FB;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    *(u32 *)((char *)&stResInfo.u64Key + 4) = (u32)u8FbId;
    if (env->pstClient == NULL)
    {
        stResInfo.s32Pid = CamOsThreadGetPID();
    }
    else
        stResInfo.s32Pid = env->pstClient->pid;
    stResInfo.pPrivateData = NULL;
    stResInfo.u32DataSize = 0;
    iVar1 = MI_COMMON_DelResource(&stResInfo);
    if ((iVar1 == 0) && (iVar1 = MI_FB_IMPL_Close(u8FbId), iVar1 != 0))
        MI_COMMON_AddResource(&stResInfo);
    return iVar1;
}

static MI_S32 MI_FB_IOCTL_Mmap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_Mmap(*(MI_U8 *)ptr,*(MI_U32 *)((int)ptr + 4),(void **)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_PanDisplay(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_PanDisplay(*(MI_U8 *)ptr,(MI_FB_VarScreenInfo_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_WaitForVsync(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U8 u8FbId;
    MI_S32 MVar1;

    u8FbId = *(MI_U8 *)ptr;
    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_WaitForVsync(u8FbId);
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_GetVarScreenInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_GetVarScreenInfo(*(MI_U8 *)ptr,(MI_FB_VarScreenInfo_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_SetVarScreenInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_SetVarScreenInfo(*(MI_U8 *)ptr,(MI_FB_VarScreenInfo_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_GetFixScreenInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_GetFixScreenInfo(*(MI_U8 *)ptr,(MI_FB_FixScreenInfo_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_Munmap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_Munmap(*(MI_U8 *)ptr,*(void **)((int)ptr + 8),*(MI_U32 *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_GetScreenLocation(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_GetScreenLocation(*(MI_U8 *)ptr,(MI_FB_Rectangle_t *)((int)ptr + 2));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_SetScreenLocation(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_SetScreenLocation(*(MI_U8 *)ptr,(MI_FB_Rectangle_t *)((int)ptr + 2));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_GetDisplayLayerAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_GetDisplayLayerAttr(*(MI_U8 *)ptr,(MI_FB_DisplayLayerAttr_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_SetDisplayLayerAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_SetDisplayLayerAttr(*(MI_U8 *)ptr,(MI_FB_DisplayLayerAttr_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_GetCursorAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_GetCursorAttr(*(MI_U8 *)ptr,(MI_FB_CursorAttr_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_SetCursorAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_SetCursorAttr(*(MI_U8 *)ptr,(MI_FB_CursorAttr_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_GetAlpha(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_GetAlpha(*(MI_U8 *)ptr,(MI_FB_GlobalAlpha_t *)((int)ptr + 2));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_SetAlpha(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_SetAlpha(*(MI_U8 *)ptr,(MI_FB_GlobalAlpha_t *)((int)ptr + 2));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_GetColorKey(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_GetColorKey(*(MI_U8 *)ptr,(MI_FB_ColorKey_t *)((int)ptr + 1));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_SetColoeKey(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_SetColorKey(*(MI_U8 *)ptr,(MI_FB_ColorKey_t *)((int)ptr + 1));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_SetCmap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_SetCmap(*(MI_U8 *)ptr,(MI_FB_Cmap_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_GetCmap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_GetCmap(*(MI_U8 *)ptr,(MI_FB_Cmap_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_SetShow(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_SetShow(*(MI_U8 *)ptr,*(MI_BOOL *)((int)ptr + 1));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_GetShow(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_GetShow(*(MI_U8 *)ptr,(MI_BOOL *)((int)ptr + 1));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_SetCompressionInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_SetCompressionInfo(*(MI_U8 *)ptr,(MI_FB_Compression_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_GetCompressionInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_fbApiCallRwsem);
    env->pstRwsem = &mi_fbApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_FB_IMPL_GetCompressionInfo(*(MI_U8 *)ptr,(MI_FB_Compression_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_FB_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    MI_S32 MVar1;

    if (pstResInfo->eModuleId == E_MI_MODULE_ID_FB)
    {
        if ((pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0) && ((int)pstResInfo->u64Key == 1))
            MI_FB_IMPL_Close((MI_U8)*(u32 *)((int)&pstResInfo->u64Key + 4));
        MI_COMMON_DelResource(pstResInfo);
        CamOsPrintf("\0015[MI_FB]  Free Resource Process %d, %llx\n",pstResInfo->eProcessLevel, pstResInfo->u64Key);
        MVar1 = 0;
    }
    else
        MVar1 = 8;
    return MVar1;
}

static void MI_FB_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] connected, module:%s\n",client->pid,client->pstDevice->name);
    MI_FB_IMPL_Init();
}

static void MI_FB_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n",client->pid,client->pstDevice->name);
    MI_COMMON_ProcessExit(10,client->pid,MI_FB_IOCTL_FreeResource);
    MI_FB_IMPL_DeInit();
}

MI_MODULE_IOCTL_DEFINE(fb, E_MI_MODULE_ID_FB, mi_fbApiCallRwsem, g_stIoctlTable, MI_FB_IOCTL_ProcessInit, MI_FB_IOCTL_ProcessExit,
                       NULL, NULL, NULL, NULL, NULL, NULL);
