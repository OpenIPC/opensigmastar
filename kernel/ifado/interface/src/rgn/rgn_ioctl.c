#include "rgn_ioctl.h"
#include "../../../impl/rgn/mi_rgn_impl.h"
#include "../../include/common/mi_common_process.h"
#include "../../include/internal/kernel/mi_common_internal.h"
#include "../../include/internal/kernel/mi_device.h"
#include "../../include/internal/kernel/mi_module_ioctl.h"
#include "../../include/internal/kernel/mi_print.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"
#include "mi_sys_datatype.h"

#define MI_PRINT_MATCH IS_PRINT_MATCH_rgn

#define MI_RGN_RES_KEY_INIT   0
#define MI_RGN_RES_KEY_HANDLE 4
#define MI_RGN_RES_KEY_ATTACH 8

#define MI_RGN_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))
#define MI_RGN_RES_KEY_FUNC(key)  ((MI_U32)(key))
#define MI_RGN_RES_KEY_VAL(key)   ((MI_U32)((key) >> 32))

#define MI_RGN_SET_RES_INFO(pstResInfo, level, key, data, size, env) \
    do                                                               \
    {                                                                \
        (pstResInfo)->eModuleId     = E_MI_MODULE_ID_RGN;            \
        (pstResInfo)->eProcessLevel = level;                         \
        (pstResInfo)->s32Pid        = (env)->pstClient->pid;         \
        (pstResInfo)->u64Key        = key;                           \
        (pstResInfo)->pPrivateData  = data;                          \
        (pstResInfo)->u32DataSize   = size;                          \
    } while (0)

struct MI_RGN_AttachResInfo_s
{
    MI_RGN_HANDLE hHandle;
    MI_RGN_ChnPort_t stChnPort;
};

typedef struct MI_RGN_AttachResInfo_s MI_RGN_AttachResInfo_t;

MI_BOOL IS_PRINT_MATCH_rgn(int level, const char *file, const char *func);
void DRV_RGN_MoudleDeviceInit(void);
void DRV_RGN_ModuleDeviceDeinit(void);

static CamOsRwsem_t mi_rgnApiCallRwsem;

static MI_S32 MI_RGN_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_RGN_PaletteTable_t *pstPaletteTable = ptr;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_S32 s32Ret;

    AUTO_LOCK(env, mi_rgnApiCallRwsem);
    s32Ret = MI_RGN_IMPL_Init(pstPaletteTable);
    if (s32Ret == MI_SUCCESS)
    {
        MI_RGN_SET_RES_INFO(&stResInfo, E_MI_COMMON_RESOURCE_LEVEL_0, MI_RGN_RES_KEY(MI_RGN_RES_KEY_INIT, 0), NULL, 0, env);
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_DeInit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_S32 s32Ret;

    AUTO_LOCK(env, mi_rgnApiCallRwsem);
    MI_RGN_SET_RES_INFO(&stResInfo, E_MI_COMMON_RESOURCE_LEVEL_0, MI_RGN_RES_KEY(MI_RGN_RES_KEY_INIT, 0), NULL, 0, env);
    s32Ret = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_RGN_IMPL_DeInit();
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_Create(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_RGN_CreatePara_t *pstPara = ptr;
    MI_RGN_HANDLE hHandle = pstPara->hHandle;
    MI_RGN_Attr_t *pstRegion = &pstPara->stRegion;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_IMPL_Create(hHandle, pstRegion);
    if (s32Ret == MI_SUCCESS)
    {
        MI_RGN_SET_RES_INFO(&stResInfo, E_MI_COMMON_RESOURCE_LEVEL_1, MI_RGN_RES_KEY(MI_RGN_RES_KEY_HANDLE, hHandle), NULL, 0, env);
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_Destroy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_RGN_HANDLE hHandle = *(MI_RGN_HANDLE *)ptr;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_S32 s32Ret;

    MI_RGN_SET_RES_INFO(&stResInfo, E_MI_COMMON_RESOURCE_LEVEL_1, MI_RGN_RES_KEY(MI_RGN_RES_KEY_HANDLE, hHandle), NULL, 0, env);
    s32Ret = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_RGN_IMPL_Destroy(hHandle);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_GetAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_RGN_CreatePara_t *pstPara = ptr;

    return MI_RGN_IMPL_GetAttr(pstPara->hHandle, &pstPara->stRegion);
}

static MI_S32 MI_RGN_IOCTL_SetBitMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_RGN_SetBitMapPara_t *pstPara = ptr;

    return MI_RGN_IMPL_SetBitMap(pstPara->hHandle, &pstPara->stBitmap);
}

static MI_S32 MI_RGN_IOCTL_AttachToChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_RGN_AttachToChnPara_t *pstPara = ptr;
    MI_RGN_HANDLE hHandle = pstPara->hHandle;
    MI_RGN_ChnPort_t *pstChnPort = &pstPara->stChnPort;
    MI_RGN_ChnPortParam_t *pstChnAttr = &pstPara->stChnAttr;
    MI_RGN_AttachResInfo_t stAttachResInfo;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_U8 au8Key[32];
    MI_S32 s32Ret;

    s32Ret = MI_RGN_IMPL_AttachToChn(hHandle, pstChnPort, pstChnAttr);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsSnprintf((char *)au8Key, sizeof(au8Key), "%x%x%x%x%x", hHandle, pstChnPort->eModId, pstChnPort->s32DevId, pstChnPort->s32ChnId, pstChnPort->s32PortId);
        stAttachResInfo.hHandle   = hHandle;
        stAttachResInfo.stChnPort = *pstChnPort;
        MI_RGN_SET_RES_INFO(&stResInfo, E_MI_COMMON_RESOURCE_LEVEL_2, MI_RGN_RES_KEY(MI_RGN_RES_KEY_ATTACH, MI_COMMON_GetResKeyVal(au8Key)), &stAttachResInfo, sizeof(stAttachResInfo), env);
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_DetachFromChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_RGN_DetachFromChnPara_t *pstPara = ptr;
    MI_RGN_HANDLE hHandle = pstPara->hHandle;
    MI_RGN_ChnPort_t *pstChnPort = &pstPara->stChnPort;
    MI_RGN_AttachResInfo_t stAttachResInfo;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_U8 au8Key[32];
    MI_S32 s32Ret;

    CamOsSnprintf((char *)au8Key, sizeof(au8Key), "%x%x%x%x%x", hHandle, pstChnPort->eModId, pstChnPort->s32DevId, pstChnPort->s32ChnId, pstChnPort->s32PortId);
    MI_RGN_SET_RES_INFO(&stResInfo, E_MI_COMMON_RESOURCE_LEVEL_2, MI_RGN_RES_KEY(MI_RGN_RES_KEY_ATTACH, MI_COMMON_GetResKeyVal(au8Key)), NULL, 0, env);
    s32Ret = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_RGN_IMPL_DetachFromChn(hHandle, pstChnPort);
        if (s32Ret != MI_SUCCESS)
        {
            stAttachResInfo.hHandle   = hHandle;
            stAttachResInfo.stChnPort = *pstChnPort;
            stResInfo.pPrivateData    = &stAttachResInfo;
            stResInfo.u32DataSize     = sizeof(stAttachResInfo);
            CamOsMemcpy(&stAttachResInfo, pstChnPort, sizeof(MI_RGN_ChnPort_t));
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_SetDisplayAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_RGN_AttachToChnPara_t *pstPara = ptr;

    return MI_RGN_IMPL_SetDisplayAttr(pstPara->hHandle, &pstPara->stChnPort, &pstPara->stChnAttr);
}

static MI_S32 MI_RGN_IOCTL_GetDisplayAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_RGN_AttachToChnPara_t *pstPara = ptr;

    return MI_RGN_IMPL_GetDisplayAttr(pstPara->hHandle, &pstPara->stChnPort, &pstPara->stChnAttr);
}

static MI_S32 MI_RGN_IOCTL_GetCanvasInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_RGN_GetCanvasInfoPara_t *pstPara = ptr;

    return MI_RGN_IMPL_GetCanvasInfo(pstPara->hHandle, &pstPara->stCanvasInfo);
}

static MI_S32 MI_RGN_IOCTL_GetCanvasVirtAddr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_RGN_GetCanvasVirtAddrPara_t *pstPara = ptr;

    return MI_RGN_IMPL_GetCanvasVirtAddr(pstPara->hHandle, &pstPara->virtAddr, &pstPara->u32Length);
}

static MI_S32 MI_RGN_IOCTL_UpdateCanvas(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_RGN_IMPL_UpdateCanvas(*(MI_RGN_HANDLE *)ptr);
}

static MI_S32 MI_RGN_IOCTL_GetLumaVirtAddr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_RGN_GetLumaVirtAddrPara_t *pstPara = ptr;

    return MI_RGN_IMPL_GetLumaVirtAddr(&pstPara->stChnPort, &pstPara->virtAddr, &pstPara->u32Length);
}

static MI_S32 MI_RGN_IOCTL_SetColorInvertAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_RGN_SetColorInvertAttrPara_t *pstPara = ptr;

    return MI_RGN_IMPL_SetColorInvertAttr(&pstPara->stChnPort, &pstPara->stColorInvertAttr);
}

static MI_S32 MI_RGN_IOCTL_GetColorInvertAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_RGN_SetColorInvertAttrPara_t *pstPara = ptr;

    return MI_RGN_IMPL_GetColorInvertAttr(&pstPara->stChnPort, &pstPara->stColorInvertAttr);
}

static MI_S32 MI_RGN_IOCTL_GetLuma(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_RGN_GetLumaPara_t *pstPara = ptr;

    return MI_RGN_IMPL_GetLuma(&pstPara->stChnPort, &pstPara->stLuma);
}

static MI_S32 MI_RGN_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    MI_RGN_AttachResInfo_t *pstAttachResInfo;

    if (pstResInfo->eModuleId != E_MI_MODULE_ID_RGN)
    {
        return E_MI_ERR_NOT_SUPPORT;
    }
    switch (pstResInfo->eProcessLevel)
    {
        case E_MI_COMMON_RESOURCE_LEVEL_0:
            if (MI_RGN_RES_KEY_FUNC(pstResInfo->u64Key) == MI_RGN_RES_KEY_INIT)
            {
                MI_RGN_IMPL_DeInit();
            }
            break;
        case E_MI_COMMON_RESOURCE_LEVEL_1:
            if (MI_RGN_IMPL_GetInitState() && MI_RGN_RES_KEY_FUNC(pstResInfo->u64Key) == MI_RGN_RES_KEY_HANDLE)
            {
                MI_RGN_IMPL_Destroy(MI_RGN_RES_KEY_VAL(pstResInfo->u64Key));
            }
            break;
        case E_MI_COMMON_RESOURCE_LEVEL_2:
            if (MI_RGN_IMPL_GetInitState() && MI_RGN_RES_KEY_FUNC(pstResInfo->u64Key) == MI_RGN_RES_KEY_ATTACH)
            {
                pstAttachResInfo = pstResInfo->pPrivateData;
                MI_RGN_IMPL_DetachFromChn(pstAttachResInfo->hHandle, &pstAttachResInfo->stChnPort);
            }
            break;
        default:
            return E_MI_ERR_NOT_SUPPORT;
    }
    DBG_INFO(0x1e8, "[MI_RGN] Free Resource Process %d, %llx\n", pstResInfo->eProcessLevel, pstResInfo->u64Key);
    MI_COMMON_DelResource(pstResInfo);
    return MI_SUCCESS;
}

static void MI_RGN_IOCTL_Insmod(const char *name)
{
    CamOsPrintf("module [%s] init\n", name);
    DRV_RGN_MoudleDeviceInit();
    MI_RGN_IMPL_SetEnv();
}

static void MI_RGN_IOCTL_Rmmod(const char *name)
{
    CamOsPrintf("module [%s] deinit\n", name);
    DRV_RGN_ModuleDeviceDeinit();
    MI_RGN_IMPL_Rmmod();
}

static void MI_RGN_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void MI_RGN_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_RGN, client->pid, MI_RGN_IOCTL_FreeResource);
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {
    {MI_RGN_IOCTL_Init, sizeof(MI_RGN_PaletteTable_t)},
    {MI_RGN_IOCTL_DeInit, 0},
    {MI_RGN_IOCTL_Create, sizeof(MI_RGN_CreatePara_t)},
    {MI_RGN_IOCTL_Destroy, sizeof(MI_RGN_HANDLE)},
    {MI_RGN_IOCTL_GetAttr, sizeof(MI_RGN_CreatePara_t)},
    {MI_RGN_IOCTL_SetBitMap, sizeof(MI_RGN_SetBitMapPara_t)},
    {MI_RGN_IOCTL_AttachToChn, sizeof(MI_RGN_AttachToChnPara_t)},
    {MI_RGN_IOCTL_DetachFromChn, sizeof(MI_RGN_DetachFromChnPara_t)},
    {MI_RGN_IOCTL_SetDisplayAttr, sizeof(MI_RGN_AttachToChnPara_t)},
    {MI_RGN_IOCTL_GetDisplayAttr, sizeof(MI_RGN_AttachToChnPara_t)},
    {MI_RGN_IOCTL_GetCanvasInfo, sizeof(MI_RGN_GetCanvasInfoPara_t)},
    {MI_RGN_IOCTL_GetCanvasVirtAddr, sizeof(MI_RGN_GetCanvasVirtAddrPara_t)},
    {MI_RGN_IOCTL_UpdateCanvas, sizeof(MI_RGN_HANDLE)},
    {MI_RGN_IOCTL_SetColorInvertAttr, sizeof(MI_RGN_SetColorInvertAttrPara_t)},
    {MI_RGN_IOCTL_GetColorInvertAttr, sizeof(MI_RGN_SetColorInvertAttrPara_t)},
    {MI_RGN_IOCTL_GetLuma, sizeof(MI_RGN_GetLumaPara_t)},
    {MI_RGN_IOCTL_GetLumaVirtAddr, sizeof(MI_RGN_GetLumaVirtAddrPara_t)},
};

MI_MODULE_IOCTL_DEFINE(rgn, E_MI_MODULE_ID_RGN, mi_rgnApiCallRwsem, g_ioctlTable, MI_RGN_IOCTL_ProcessInit, MI_RGN_IOCTL_ProcessExit,
                       MI_RGN_IOCTL_Insmod, MI_RGN_IOCTL_Rmmod, NULL, NULL, NULL, NULL);
