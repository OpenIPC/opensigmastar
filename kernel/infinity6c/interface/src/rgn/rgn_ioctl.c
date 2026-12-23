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
#include "mi_rgn_datatype.h"
#include "rgn_ioctl.h"
#include "../../../impl/rgn/mi_rgn_impl.h"

#define MI_RGN_CMD_MAX 13

#define MI_RGN_RES_KEY_INIT   0
#define MI_RGN_RES_KEY_HANDLE 4
#define MI_RGN_RES_KEY_ATTACH 8

#define MI_RGN_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

#define AUTO_LOCK(env, rwsem)            \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        CamOsRwsemDownWrite(&rwsem);     \
        _env->pstRwsem = &rwsem;         \
        _env->bRwsem   = TRUE;           \
    } while (0)

struct MI_RGN_AttachResInfo_s
{
    MI_RGN_HANDLE    hHandle;
    MI_RGN_ChnPort_t stChnPort;
};

typedef struct MI_RGN_AttachResInfo_s MI_RGN_AttachResInfo_t;

void DrvRgnModuleInition(void);
void DrvRgnModuleDeInition(void);

CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void);
void number_write(char *pBuf, int nLen, void *pData);
void number_show(CamProcSeqFile_t *m, void *pData);
void debug_write(char *pBuf, int nLen, void *pData);
void debug_show(CamProcSeqFile_t *m, void *pData);
void version_show(CamProcSeqFile_t *m, void *pData);

static CamOsRwsem_t mi_rgnApiCallRwsem;

static inline int mhal_rgn_insmod(void)
{
    CamOsPrintf("mhal module [%s] init\n", "rgn");
    DrvRgnModuleInition();
    return 0;
}

static inline MI_S32 MI_RGN_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret          = MI_SUCCESS;
    MI_RGN_PaletteTable_t *pstPaletteTable = (MI_RGN_PaletteTable_t *)ptr;

    AUTO_LOCK(env, mi_rgnApiCallRwsem);
    s32Ret = MI_RGN_IMPL_Init(pstPaletteTable);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;

        stResInfo.eModuleId     = E_MI_MODULE_ID_RGN;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_RGN_RES_KEY(MI_RGN_RES_KEY_INIT, 0);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_DeInit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_COMMON_ResourceInfo_t stResInfo;

    AUTO_LOCK(env, mi_rgnApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_RGN;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_RGN_RES_KEY(MI_RGN_RES_KEY_INIT, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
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
    MI_S32               s32Ret     = MI_SUCCESS;
    MI_RGN_CreatePara_t *pstCreate  = (MI_RGN_CreatePara_t *)ptr;
    MI_RGN_HANDLE        hHandle    = pstCreate->hHandle;
    MI_RGN_Attr_t *      pstRgnAttr = &pstCreate->stRegion;

    s32Ret = MI_RGN_IMPL_Create(hHandle, pstRgnAttr);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;

        stResInfo.eModuleId     = E_MI_MODULE_ID_RGN;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_RGN_RES_KEY(MI_RGN_RES_KEY_HANDLE, hHandle);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_Destroy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret  = MI_SUCCESS;
    MI_RGN_HANDLE            hHandle = *(MI_RGN_HANDLE *)ptr;
    MI_COMMON_ResourceInfo_t stResInfo;

    stResInfo.eModuleId     = E_MI_MODULE_ID_RGN;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_RGN_RES_KEY(MI_RGN_RES_KEY_HANDLE, hHandle);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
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
    MI_S32               s32Ret     = MI_SUCCESS;
    MI_RGN_CreatePara_t *pstGetAttr = (MI_RGN_CreatePara_t *)ptr;
    MI_RGN_HANDLE        hHandle    = pstGetAttr->hHandle;
    MI_RGN_Attr_t *      pstRegion  = &pstGetAttr->stRegion;

    s32Ret = MI_RGN_IMPL_GetAttr(hHandle, pstRegion);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_SetBitMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret       = MI_SUCCESS;
    MI_RGN_SetBitMapPara_t *pstSetBitMap = (MI_RGN_SetBitMapPara_t *)ptr;
    MI_RGN_HANDLE           hHandle      = pstSetBitMap->hHandle;
    MI_RGN_Bitmap_t *       pstBitMap    = &pstSetBitMap->stBitmap;

    s32Ret = MI_RGN_IMPL_SetBitMap(hHandle, pstBitMap);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_AttachToChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                    s32Ret         = MI_SUCCESS;
    MI_RGN_AttachToChnPara_t *pstAttachToChn = (MI_RGN_AttachToChnPara_t *)ptr;
    MI_RGN_HANDLE             hHandle        = pstAttachToChn->hHandle;
    MI_RGN_ChnPort_t *        pstChnPort     = &pstAttachToChn->stChnPort;
    MI_RGN_ChnPortParam_t *   pstChnAttr     = &pstAttachToChn->stChnAttr;

    s32Ret = MI_RGN_IMPL_AttachToChn(hHandle, pstChnPort, pstChnAttr);
    if (s32Ret == MI_SUCCESS)
    {
        MI_RGN_AttachResInfo_t   stAttachResInfo;
        MI_COMMON_ResourceInfo_t stResInfo;
        MI_U8                    u8KeyStr[32];

        CamOsSnprintf((char *)u8KeyStr, sizeof(u8KeyStr), "%x%x%x%x%x", hHandle, pstChnPort->eModId, pstChnPort->s32DevId,
                      pstChnPort->s32ChnId, pstChnPort->s32PortId);
        stAttachResInfo.hHandle   = hHandle;
        stAttachResInfo.stChnPort = *pstChnPort;
        stResInfo.eModuleId       = E_MI_MODULE_ID_RGN;
        stResInfo.eProcessLevel   = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid          = env->pstClient->pid;
        stResInfo.u64Key          = MI_RGN_RES_KEY(MI_RGN_RES_KEY_ATTACH, MI_COMMON_GetResKeyVal(u8KeyStr));
        stResInfo.pPrivateData    = &stAttachResInfo;
        stResInfo.u32DataSize     = sizeof(MI_RGN_AttachResInfo_t);
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_DetachFromChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                      s32Ret        = MI_SUCCESS;
    MI_RGN_DetachFromChnPara_t *pstDetechAttr = (MI_RGN_DetachFromChnPara_t *)ptr;
    MI_RGN_HANDLE               hHandle       = pstDetechAttr->hHandle;
    MI_RGN_ChnPort_t *          pstChnPort    = &pstDetechAttr->stChnPort;
    MI_COMMON_ResourceInfo_t    stResInfo;
    MI_U8                       u8KeyStr[32];

    CamOsSnprintf((char *)u8KeyStr, sizeof(u8KeyStr), "%x%x%x%x%x", hHandle, pstChnPort->eModId, pstChnPort->s32DevId,
                  pstChnPort->s32ChnId, pstChnPort->s32PortId);
    stResInfo.eModuleId     = E_MI_MODULE_ID_RGN;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_RGN_RES_KEY(MI_RGN_RES_KEY_ATTACH, MI_COMMON_GetResKeyVal(u8KeyStr));
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_RGN_IMPL_DetachFromChn(hHandle, pstChnPort);
        if (s32Ret != MI_SUCCESS)
        {
            MI_RGN_AttachResInfo_t stAttachResInfo;

            stAttachResInfo.hHandle   = hHandle;
            stAttachResInfo.stChnPort = *pstChnPort;
            stResInfo.pPrivateData    = &stAttachResInfo;
            stResInfo.u32DataSize     = sizeof(MI_RGN_AttachResInfo_t);
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_SetDisplayAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                    s32Ret         = MI_SUCCESS;
    MI_RGN_AttachToChnPara_t *pstSetDispAttr = (MI_RGN_AttachToChnPara_t *)ptr;
    MI_RGN_HANDLE             hHandle        = pstSetDispAttr->hHandle;
    MI_RGN_ChnPort_t *        pstChnPort     = &pstSetDispAttr->stChnPort;
    MI_RGN_ChnPortParam_t *   pstChnPortPara = &pstSetDispAttr->stChnAttr;

    s32Ret = MI_RGN_IMPL_SetDisplayAttr(hHandle, pstChnPort, pstChnPortPara);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_GetDisplayAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                    s32Ret         = MI_SUCCESS;
    MI_RGN_AttachToChnPara_t *pstGetDispAttr = (MI_RGN_AttachToChnPara_t *)ptr;
    MI_RGN_HANDLE             hHandle        = pstGetDispAttr->hHandle;
    MI_RGN_ChnPort_t *        pstChnPort     = &pstGetDispAttr->stChnPort;
    MI_RGN_ChnPortParam_t *   pstChnPortPara = &pstGetDispAttr->stChnAttr;

    s32Ret = MI_RGN_IMPL_GetDisplayAttr(hHandle, pstChnPort, pstChnPortPara);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_GetCanvasInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                      s32Ret           = MI_SUCCESS;
    MI_RGN_GetCanvasInfoPara_t *pstGetCanvasInfo = (MI_RGN_GetCanvasInfoPara_t *)ptr;
    MI_RGN_HANDLE               hHandle          = pstGetCanvasInfo->hHandle;
    MI_RGN_CanvasInfo_t *       pstCanvasInfo    = &pstGetCanvasInfo->stCanvasInfo;

    s32Ret = MI_RGN_IMPL_GetCanvasInfo(hHandle, pstCanvasInfo);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_UpdateCanvas(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32        s32Ret  = MI_SUCCESS;
    MI_RGN_HANDLE hHandle = *(MI_RGN_HANDLE *)ptr;

    s32Ret = MI_RGN_IMPL_UpdateCanvas(hHandle);
    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[MI_RGN_CMD_MAX] = {
    [0]  = MI_RGN_IOCTL_Init,
    [1]  = MI_RGN_IOCTL_DeInit,
    [2]  = MI_RGN_IOCTL_Create,
    [3]  = MI_RGN_IOCTL_Destroy,
    [4]  = MI_RGN_IOCTL_GetAttr,
    [5]  = MI_RGN_IOCTL_SetBitMap,
    [6]  = MI_RGN_IOCTL_AttachToChn,
    [7]  = MI_RGN_IOCTL_DetachFromChn,
    [8]  = MI_RGN_IOCTL_SetDisplayAttr,
    [9]  = MI_RGN_IOCTL_GetDisplayAttr,
    [10] = MI_RGN_IOCTL_GetCanvasInfo,
    [11] = MI_RGN_IOCTL_UpdateCanvas,
};

static inline MI_S32 MI_RGN_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    if (pstResInfo->eModuleId != E_MI_MODULE_ID_RGN)
    {
        return 8;
    }

    switch (pstResInfo->eProcessLevel)
    {
        case E_MI_COMMON_RESOURCE_LEVEL_0:
            if ((MI_U32)pstResInfo->u64Key == MI_RGN_RES_KEY_INIT)
            {
                MI_RGN_IMPL_DeInit();
            }
            break;
        case E_MI_COMMON_RESOURCE_LEVEL_1:
            if ((MI_U32)pstResInfo->u64Key == MI_RGN_RES_KEY_HANDLE)
            {
                MI_RGN_HANDLE hHandle = (MI_U32)(pstResInfo->u64Key >> 32);

                MI_RGN_IMPL_Destroy(hHandle);
            }
            break;
        case E_MI_COMMON_RESOURCE_LEVEL_2:
            if ((MI_U32)pstResInfo->u64Key == MI_RGN_RES_KEY_ATTACH)
            {
                MI_RGN_AttachResInfo_t *pstAttachResInfo = (MI_RGN_AttachResInfo_t *)pstResInfo->pPrivateData;

                MI_RGN_IMPL_DetachFromChn(pstAttachResInfo->hHandle, &pstAttachResInfo->stChnPort);
            }
            break;
        default:
            return 8;
    }

    MI_COMMON_DelResource(pstResInfo);
    return MI_SUCCESS;
}

static void __init MI_RGN_IOCTL_Insmod(const char *name)
{
    mhal_rgn_insmod();
    CamOsPrintf("module [%s] init\n", name);
    MI_RGN_IMPL_SetEnv();
}

static void MI_RGN_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void MI_RGN_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_RGN, client->pid, MI_RGN_IOCTL_FreeResource);
}

static MI_DEVICE_Object_t rgn__midevice = {
    .name         = "rgn",
    .module_id    = E_MI_MODULE_ID_RGN,
    .minor        = 0,
    .ioctl_table  = g_ioctlTable,
    .table_size   = MI_RGN_CMD_MAX,
    .connected    = MI_RGN_IOCTL_ProcessInit,
    .disconnected = MI_RGN_IOCTL_ProcessExit,
    .pstRwsem     = &mi_rgnApiCallRwsem,
};

static void __exit MI_RGN_IOCTL_Rmmod(const char *name)
{
    DrvRgnModuleDeInition();
}

static MI_DBG_LEVEL_e rgn_debug_level = MI_DBG_WRN;
static char           rgn_debug_file[256];
static char           rgn_debug_func[256];
module_param(rgn_debug_level, uint, 0644);
module_param_string(rgn_debug_file, rgn_debug_file, sizeof(rgn_debug_file), 0644);
module_param_string(rgn_debug_func, rgn_debug_func, sizeof(rgn_debug_func), 0644);

static CamProcEntry_t *debug_level_file;
static CamProcEntry_t *debug_file_file;
static CamProcEntry_t *debug_func_file;
static CamProcEntry_t *module_version_file;

MI_MODULE_Insmod rgn__Insmod __initdata = MI_RGN_IOCTL_Insmod;
MI_MODULE_Rmmod rgn__Rmmod   __exitdata = MI_RGN_IOCTL_Rmmod;

int __init rgn__module_init(void)
{
    INIT_LIST_HEAD(&rgn__midevice.list);
    CamOsRwsemInit(&mi_rgnApiCallRwsem);
    rgn__midevice.dir   = CamProcMkdir("mi_rgn", MI_DEVICE_GetProcModuleDir());
    debug_level_file    = CamProcCreate("debug_level", rgn__midevice.dir, number_show, number_write, &rgn_debug_level);
    debug_file_file     = CamProcCreate("debug_file", rgn__midevice.dir, debug_show, debug_write, rgn_debug_file);
    debug_func_file     = CamProcCreate("debug_func", rgn__midevice.dir, debug_show, debug_write, rgn_debug_func);
    module_version_file = CamProcCreate("module_version_file", rgn__midevice.dir, version_show, NULL,
                                        "Sigmastar Module version: project_commit.699b9f2 sdk_commit.7d2dfd4 "
                                        "mhal_commit.f76c372 build_time.20240618152521");
    if (rgn__Insmod)
    {
        rgn__Insmod(rgn__midevice.name);
    }

    return MI_DEVICE_Register(&rgn__midevice);
}

void __exit rgn__module_exit(void)
{
    MI_DEVICE_Unregister(&rgn__midevice);
    if (rgn__Rmmod)
    {
        rgn__Rmmod(rgn__midevice.name);
    }
    CamProcRemoveEntry("debug_level", rgn__midevice.dir);
    CamProcRemoveEntry("debug_file", rgn__midevice.dir);
    CamProcRemoveEntry("debug_func", rgn__midevice.dir);
    CamProcRemoveEntry("module_version_file", rgn__midevice.dir);
    CamProcRemoveEntry("mi_rgn", MI_DEVICE_GetProcModuleDir());
    CamOsRwsemDeinit(&mi_rgnApiCallRwsem);
}

CamProcEntry_t *MI_DEVICE_GetSelfDir_rgn(void)
{
    return rgn__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance_rgn(void)
{
    return &rgn__midevice;
}

MI_BOOL IS_PRINT_MATCH_rgn(int level, const char *file, const char *func)
{
    const char *p = NULL;

    if (level <= rgn_debug_level)
    {
        return TRUE;
    }

    if (rgn_debug_file[0])
    {
        p = strrchr(file, '/');
        if (p)
        {
            file = p + 1;
        }
        if (strstr(rgn_debug_file, file))
        {
            return TRUE;
        }
    }

    if (rgn_debug_func[0] && strstr(rgn_debug_func, func))
    {
        return TRUE;
    }

    return FALSE;
}

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_rgn(int cmd)
{
    if (_IOC_NR(cmd) < MI_RGN_CMD_MAX)
    {
        return g_ioctlTable[_IOC_NR(cmd)];
    }

    return NULL;
}
