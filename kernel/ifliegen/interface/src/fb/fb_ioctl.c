#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_common.h"
#include "mi_device.h"
#include "mi_print.h"
#include "mi_common_process.h"
#include "mi_sys_datatype.h"
#include "mi_fb_datatype.h"
#include "mi_fb_impl.h"
#include "fb_ioctl.h"
#include "mi_module_define.h"

#define MI_FB_RES_KEY_DEV 1

#define MI_FB_RES_KEY(type, val)  (((MI_U64)(val) << 32) | (type))
#define MI_FB_RES_KEY_TYPE(key)   ((MI_U32)(key))
#define MI_FB_RES_KEY_VAL(key)    ((MI_U32)((key) >> 32))

void MI_FB_IOCTL_Insmod(const char *name);
void MI_FB_IOCTL_Rmmod(const char *name);

CamOsRwsem_t mi_fbApiCallRwsem;

static MI_S32 _MI_FB_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_Init();
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_DeInit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_DeInit();
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_Open(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret      = MI_SUCCESS;
    MI_FB_IoctlOpenInfo_t *pstOpenInfo = (MI_FB_IoctlOpenInfo_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_Open(pstOpenInfo->u8FbId, pstOpenInfo->bKernelMode);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

        stResInfo.eModuleId     = E_MI_MODULE_ID_FB;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
        stResInfo.u64Key        = MI_FB_RES_KEY(MI_FB_RES_KEY_DEV, pstOpenInfo->u8FbId);
        stResInfo.s32Pid        = env->eFrom == E_MI_COMMON_CALL_FROM_API ? 0 : env->pstClient->pid;
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_Close(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                           s32Ret = MI_SUCCESS;
    MI_U8                            u8FbId = *(MI_U8 *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_FB;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.u64Key        = MI_FB_RES_KEY(MI_FB_RES_KEY_DEV, u8FbId);
    stResInfo.s32Pid        = env->eFrom == E_MI_COMMON_CALL_FROM_API ? 0 : env->pstClient->pid;
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_FB_IMPL_Close(u8FbId);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_Mmap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32             s32Ret       = MI_SUCCESS;
    MI_FB_IoctlMmap_t *pstIoctlMmap = (MI_FB_IoctlMmap_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_Mmap(pstIoctlMmap->u8FbId, pstIoctlMmap->u32Size, &pstIoctlMmap->pVirAddr);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_PanDisplay(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret             = MI_SUCCESS;
    MI_FB_IoctlPanDisplay_t *pstIoctlPanDisplay = (MI_FB_IoctlPanDisplay_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_PanDisplay(pstIoctlPanDisplay->u8FbId, &pstIoctlPanDisplay->stVarScreenInfo);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_WaitForVsync(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8  u8FbId = *(MI_U8 *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_WaitForVsync(u8FbId);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_GetVarScreenInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                      s32Ret                = MI_SUCCESS;
    MI_FB_IoctlVarScreenInfo_t *pstIoctlVarScreenInfo = (MI_FB_IoctlVarScreenInfo_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_GetVarScreenInfo(pstIoctlVarScreenInfo->u8FbId, &pstIoctlVarScreenInfo->stVarScreenInfo);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_SetVarScreenInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                      s32Ret                = MI_SUCCESS;
    MI_FB_IoctlVarScreenInfo_t *pstIoctlVarScreenInfo = (MI_FB_IoctlVarScreenInfo_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_SetVarScreenInfo(pstIoctlVarScreenInfo->u8FbId, &pstIoctlVarScreenInfo->stVarScreenInfo);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_GetFixScreenInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                      s32Ret                = MI_SUCCESS;
    MI_FB_IoctlFixScreenInfo_t *pstIoctlFixScreenInfo = (MI_FB_IoctlFixScreenInfo_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_GetFixScreenInfo(pstIoctlFixScreenInfo->u8FbId, &pstIoctlFixScreenInfo->stFixScreenInfo);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_Munmap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32               s32Ret         = MI_SUCCESS;
    MI_FB_IoctlMunmap_t *pstIoctlMunmap = (MI_FB_IoctlMunmap_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_Munmap(pstIoctlMunmap->u8FbId, pstIoctlMunmap->pVirAddr, pstIoctlMunmap->u32Size);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_GetScreenLocation(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                s32Ret          = MI_SUCCESS;
    MI_FB_IoctlWinRect_t *pstIoctlWinRect = (MI_FB_IoctlWinRect_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_GetScreenLocation(pstIoctlWinRect->u8FbId, &pstIoctlWinRect->stWinRect);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_SetScreenLocation(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                s32Ret          = MI_SUCCESS;
    MI_FB_IoctlWinRect_t *pstIoctlWinRect = (MI_FB_IoctlWinRect_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_SetScreenLocation(pstIoctlWinRect->u8FbId, &pstIoctlWinRect->stWinRect);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_GetDisplayLayerAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                         s32Ret                   = MI_SUCCESS;
    MI_FB_IoctlDisplayLayerAttr_t *pstIoctlDisplayLayerAttr = (MI_FB_IoctlDisplayLayerAttr_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_GetDisplayLayerAttr(pstIoctlDisplayLayerAttr->u8FbId, &pstIoctlDisplayLayerAttr->stDisplayLayerAttr);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_SetDisplayLayerAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                         s32Ret                   = MI_SUCCESS;
    MI_FB_IoctlDisplayLayerAttr_t *pstIoctlDisplayLayerAttr = (MI_FB_IoctlDisplayLayerAttr_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_SetDisplayLayerAttr(pstIoctlDisplayLayerAttr->u8FbId, &pstIoctlDisplayLayerAttr->stDisplayLayerAttr);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_GetCursorAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret             = MI_SUCCESS;
    MI_FB_IoctlCursorAttr_t *pstIoctlCursorAttr = (MI_FB_IoctlCursorAttr_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_GetCursorAttr(pstIoctlCursorAttr->u8FbId, &pstIoctlCursorAttr->stCursorAttr);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_GetCursorImageInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                        s32Ret                  = MI_SUCCESS;
    MI_FB_IoctlCursorImageInfo_t *pstIoctlCursorImageInfo = (MI_FB_IoctlCursorImageInfo_t *)ptr;
    void **                       pVirAddr                = (void **)&pstIoctlCursorImageInfo->data;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_GetCursorImageInfo(pstIoctlCursorImageInfo->u8FbId, &pstIoctlCursorImageInfo->stCursorImage, pVirAddr);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_SetCursorAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret             = MI_SUCCESS;
    MI_FB_IoctlCursorAttr_t *pstIoctlCursorAttr = (MI_FB_IoctlCursorAttr_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_SetCursorAttr(pstIoctlCursorAttr->u8FbId, &pstIoctlCursorAttr->stCursorAttr);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_GetAlpha(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32              s32Ret        = MI_SUCCESS;
    MI_FB_IoctlAlpha_t *pstIoctlAlpha = (MI_FB_IoctlAlpha_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_GetAlpha(pstIoctlAlpha->u8FbId, &pstIoctlAlpha->stAlpha);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_SetAlpha(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32              s32Ret        = MI_SUCCESS;
    MI_FB_IoctlAlpha_t *pstIoctlAlpha = (MI_FB_IoctlAlpha_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_SetAlpha(pstIoctlAlpha->u8FbId, &pstIoctlAlpha->stAlpha);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_GetColorKey(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32               s32Ret         = MI_SUCCESS;
    MI_FB_IoctlClrKey_t *pstIoctlClrKey = (MI_FB_IoctlClrKey_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_GetColorKey(pstIoctlClrKey->u8FbId, &pstIoctlClrKey->stClrKey);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_SetColoeKey(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32               s32Ret         = MI_SUCCESS;
    MI_FB_IoctlClrKey_t *pstIoctlClrKey = (MI_FB_IoctlClrKey_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_SetColorKey(pstIoctlClrKey->u8FbId, &pstIoctlClrKey->stClrKey);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_SetCmap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32             s32Ret       = MI_SUCCESS;
    MI_FB_IoctlCmap_t *pstIoctlCmap = (MI_FB_IoctlCmap_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_SetCmap(pstIoctlCmap->u8FbId, &pstIoctlCmap->stCmap);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_GetCmap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32             s32Ret       = MI_SUCCESS;
    MI_FB_IoctlCmap_t *pstIoctlCmap = (MI_FB_IoctlCmap_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_GetCmap(pstIoctlCmap->u8FbId, &pstIoctlCmap->stCmap);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_SetShow(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32             s32Ret       = MI_SUCCESS;
    MI_FB_IoctlShow_t *pstIoctlShow = (MI_FB_IoctlShow_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_SetShow(pstIoctlShow->u8FbId, pstIoctlShow->bShown);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_GetShow(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32             s32Ret       = MI_SUCCESS;
    MI_FB_IoctlShow_t *pstIoctlShow = (MI_FB_IoctlShow_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_GetShow(pstIoctlShow->u8FbId, &pstIoctlShow->bShown);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_SetCompressionInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                    s32Ret              = MI_SUCCESS;
    MI_FB_IoctlCompression_t *pstIoctlCompression = (MI_FB_IoctlCompression_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_SetCompressionInfo(pstIoctlCompression->u8FbId, &pstIoctlCompression->stCompression);
    return s32Ret;
}

static MI_S32 _MI_FB_IOCTL_GetCompressionInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                    s32Ret              = MI_SUCCESS;
    MI_FB_IoctlCompression_t *pstIoctlCompression = (MI_FB_IoctlCompression_t *)ptr;

    AUTO_LOCK(env, mi_fbApiCallRwsem);
    s32Ret = MI_FB_IMPL_GetCompressionInfo(pstIoctlCompression->u8FbId, &pstIoctlCompression->stCompression);
    return s32Ret;
}

static MI_DEVICE_IoctlWrapper_t g_stIoctlTable[] = {
    {_MI_FB_IOCTL_Init, sizeof(MI_U32)},
    {_MI_FB_IOCTL_DeInit, sizeof(MI_U32)},
    {_MI_FB_IOCTL_Open, sizeof(MI_FB_IoctlOpenInfo_t)},
    {_MI_FB_IOCTL_Close, sizeof(MI_U8)},
    {_MI_FB_IOCTL_Mmap, sizeof(MI_FB_IoctlMmap_t)},
    {_MI_FB_IOCTL_PanDisplay, sizeof(MI_FB_IoctlPanDisplay_t)},
    {_MI_FB_IOCTL_WaitForVsync, sizeof(MI_U8)},
    {_MI_FB_IOCTL_GetVarScreenInfo, sizeof(MI_FB_IoctlVarScreenInfo_t)},
    {_MI_FB_IOCTL_SetVarScreenInfo, sizeof(MI_FB_IoctlVarScreenInfo_t)},
    {_MI_FB_IOCTL_GetFixScreenInfo, sizeof(MI_FB_IoctlFixScreenInfo_t)},
    {_MI_FB_IOCTL_Munmap, sizeof(MI_FB_IoctlMunmap_t)},
    {_MI_FB_IOCTL_GetScreenLocation, sizeof(MI_FB_IoctlWinRect_t)},
    {_MI_FB_IOCTL_SetScreenLocation, sizeof(MI_FB_IoctlWinRect_t)},
    {_MI_FB_IOCTL_GetDisplayLayerAttr, sizeof(MI_FB_IoctlDisplayLayerAttr_t)},
    {_MI_FB_IOCTL_SetDisplayLayerAttr, sizeof(MI_FB_IoctlDisplayLayerAttr_t)},
    {_MI_FB_IOCTL_GetCursorAttr, sizeof(MI_FB_IoctlCursorAttr_t)},
    {_MI_FB_IOCTL_SetCursorAttr, sizeof(MI_FB_IoctlCursorAttr_t)},
    {_MI_FB_IOCTL_GetAlpha, sizeof(MI_FB_IoctlAlpha_t)},
    {_MI_FB_IOCTL_SetAlpha, sizeof(MI_FB_IoctlAlpha_t)},
    {_MI_FB_IOCTL_GetColorKey, sizeof(MI_FB_IoctlClrKey_t)},
    {_MI_FB_IOCTL_SetColoeKey, sizeof(MI_FB_IoctlClrKey_t)},
    {_MI_FB_IOCTL_SetCmap, sizeof(MI_FB_IoctlCmap_t)},
    {_MI_FB_IOCTL_GetCmap, sizeof(MI_FB_IoctlCmap_t)},
    {_MI_FB_IOCTL_GetShow, sizeof(MI_FB_IoctlShow_t)},
    {_MI_FB_IOCTL_SetShow, sizeof(MI_FB_IoctlShow_t)},
    {_MI_FB_IOCTL_SetCompressionInfo, sizeof(MI_FB_IoctlCompression_t)},
    {_MI_FB_IOCTL_GetCompressionInfo, sizeof(MI_FB_IoctlCompression_t)},
    {_MI_FB_IOCTL_GetCursorImageInfo, sizeof(MI_FB_IoctlCursorImageInfo_t)},
};

static MI_S32 _MI_FB_IOCTL_FreeResource(MI_COMMON_PROCESS_ResourceInfo_t *pstResInfo)
{
    if (pstResInfo->eModuleId != E_MI_MODULE_ID_FB)
    {
        return E_MI_ERR_NOT_SUPPORT;
    }
    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        MI_U32 u32KeyType = MI_FB_RES_KEY_TYPE(pstResInfo->u64Key);

        switch (u32KeyType)
        {
            case MI_FB_RES_KEY_DEV:
                MI_FB_IMPL_Close(MI_FB_RES_KEY_VAL(pstResInfo->u64Key));
                break;
            default:
                break;
        }
    }
    CamOsPrintf("\0015[MI_FB]  Free Resource Process %d, %llx\n", pstResInfo->eProcessLevel, pstResInfo->u64Key);
    MI_COMMON_PROCESS_DelResource(pstResInfo);
    return MI_SUCCESS;
}

static void _MI_FB_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_FB_IMPL_Init();
}

static void _MI_FB_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_PROCESS_Exit(E_MI_MODULE_ID_FB, client->pid, _MI_FB_IOCTL_FreeResource);
    MI_FB_IMPL_DeInit();
}

MI_MODULE_IOCTL_DEFINE(fb, E_MI_MODULE_ID_FB, mi_fbApiCallRwsem, g_stIoctlTable, _MI_FB_IOCTL_ProcessInit,
                       _MI_FB_IOCTL_ProcessExit, MI_FB_IOCTL_Insmod, MI_FB_IOCTL_Rmmod, NULL, NULL, NULL, NULL);
