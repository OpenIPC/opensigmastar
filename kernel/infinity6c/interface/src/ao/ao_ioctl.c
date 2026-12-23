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
#include "mi_ao_datatype.h"
#include "ao_ioctl.h"
#include "../../../impl/ao/mi_ao_impl.h"

#define MI_AO_CMD_MAX (sizeof(g_ioctlTable) / sizeof(g_ioctlTable[0]))

#define MI_AO_RES_KEY_INIT 0
#define MI_AO_RES_KEY_DEV  1
#define MI_AO_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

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
MI_BOOL IS_PRINT_MATCH_ao(int level, const char *file, const char *func);

static CamOsRwsem_t mi_aoApiCallRwsem;

static MI_S32 MI_AO_IOCTL_GetChipDevNum(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U8 *pu8ChipDevNum = (MI_U8 *)ptr;

    AUTO_LOCK(env, mi_aoApiCallRwsem);
    s32Ret = MI_AO_IMPL_GetChipDevNum(pu8ChipDevNum);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_GetDevAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32            s32Ret;
    MI_AO_OpenAttr_t *pstGetDevAttr = (MI_AO_OpenAttr_t *)ptr;
    MI_U16            u16DevId      = pstGetDevAttr->u16DevId;
    MI_AO_Attr_t      stAttr;

    memset(&stAttr, 0, sizeof(MI_AO_Attr_t));
    s32Ret = MI_AO_IMPL_GetDevAttr(u16DevId, &stAttr);
    if (s32Ret == MI_SUCCESS)
    {
        pstGetDevAttr->stAttr = stAttr;
    }

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_Open(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret;
    MI_AO_OpenAttr_t        *pstOpenAttr = (MI_AO_OpenAttr_t *)ptr;
    MI_U16                   u16DevId    = pstOpenAttr->u16DevId;
    MI_AO_Attr_t             stAttr      = pstOpenAttr->stAttr;
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    s32Ret = MI_AO_IMPL_Open(u16DevId, &stAttr);
    if (s32Ret == MI_SUCCESS)
    {
        stResInfo.eModuleId     = E_MI_MODULE_ID_AO;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_AO_RES_KEY(MI_AO_RES_KEY_DEV, u16DevId);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_Close(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret;
    MI_U16                   u16DevId = *(MI_U16 *)ptr;
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    stResInfo.eModuleId     = E_MI_MODULE_ID_AO;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_AO_RES_KEY(MI_AO_RES_KEY_DEV, u16DevId);
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_AO_IMPL_Close(u16DevId);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_AttachIf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                s32Ret;
    MI_AO_AttachIfAttr_t *pstAttachIfAttr = (MI_AO_AttachIfAttr_t *)ptr;
    MI_U16                u16DevId        = pstAttachIfAttr->u16DevId;
    MI_AO_If_e            enAoIfs         = pstAttachIfAttr->enAoIfs;
    MI_U32                u32AudioDelay   = pstAttachIfAttr->u32AudioDelay;

    s32Ret = MI_AO_IMPL_AttachIf(u16DevId, enAoIfs, u32AudioDelay);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_DetachIf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                s32Ret;
    MI_AO_DetachIfAttr_t *pstDetachIfAttr = (MI_AO_DetachIfAttr_t *)ptr;
    MI_U16                u16DevId        = pstDetachIfAttr->u16DevId;
    MI_AO_If_e            enAoIfs         = pstDetachIfAttr->enAoIfs;

    s32Ret = MI_AO_IMPL_DetachIf(u16DevId, enAoIfs);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_SetChannelMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                     s32Ret;
    MI_AO_SetChannelModeAttr_t *pstSetChannelModeAttr = (MI_AO_SetChannelModeAttr_t *)ptr;
    MI_U16                     u16DevId              = pstSetChannelModeAttr->u16DevId;
    MI_AO_ChannelMode_e        enChannelMode         = pstSetChannelModeAttr->enChannelMode;

    s32Ret = MI_AO_IMPL_SetChannelMode(u16DevId, enChannelMode);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_QueryDmaBufferStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret;
    MI_AO_DmaBufferStatus_t *pstQueryDmaBufferStatus = (MI_AO_DmaBufferStatus_t *)ptr;
    MI_U16                  u16DevId                = pstQueryDmaBufferStatus->u16DevId;
    MI_U32                  u32DmaBufferSize;
    MI_U32                  u32CurrentLen;

    s32Ret = MI_AO_IMPL_QueryDmaBufferStatus(u16DevId, &u32DmaBufferSize, &u32CurrentLen);
    if (s32Ret == MI_SUCCESS)
    {
        pstQueryDmaBufferStatus->u32DmaBufferSize = u32DmaBufferSize;
        pstQueryDmaBufferStatus->u32CurrentLen    = u32CurrentLen;
    }

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_GetDevBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32          s32Ret;
    MI_AO_DevBuf_t *pstDevBuf = (MI_AO_DevBuf_t *)ptr;
    MI_U16          u16DevId  = pstDevBuf->u16DevId;
    MI_PHY          u64DevBufPhyAddr;
    MI_U32          u32BufferSize;

    s32Ret = MI_AO_IMPL_GetDevBuf(u16DevId, &u64DevBufPhyAddr, &u32BufferSize);
    if (s32Ret == MI_SUCCESS)
    {
        pstDevBuf->u64DevBufPhyAddr = u64DevBufPhyAddr;
        pstDevBuf->u32BufferSize    = u32BufferSize;
    }

    return s32Ret;
}

MI_S32 MI_AO_IOCTL_Write(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32         s32Ret;
    MI_AO_Write_t *pstWrite = (MI_AO_Write_t *)ptr;
    MI_U16         u16DevId = pstWrite->u16DevId;
    MI_U32         u32Size  = pstWrite->u32Bytes;

    s32Ret = MI_AO_IMPL_Write(u16DevId, u32Size);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_Start(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U16 u16DevId = *(MI_U16 *)ptr;

    s32Ret = MI_AO_IMPL_Start(u16DevId);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_Stop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U16 u16DevId = *(MI_U16 *)ptr;

    s32Ret = MI_AO_IMPL_Stop(u16DevId);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_Pause(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U16 u16DevId = *(MI_U16 *)ptr;

    s32Ret = MI_AO_IMPL_Pause(u16DevId);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_Resume(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U16 u16DevId = *(MI_U16 *)ptr;

    s32Ret = MI_AO_IMPL_Resume(u16DevId);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_SetVolume(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32             s32Ret;
    MI_AO_Volume_t    *pstSetVolume = (MI_AO_Volume_t *)ptr;
    MI_U16             u16DevId    = pstSetVolume->u16DevId;
    MI_S8             s8LeftVolume  = pstSetVolume->s8LeftVolume;
    MI_S8             s8RightVolume = pstSetVolume->s8RightVolume;
    MI_AO_GainFading_e enFading    = pstSetVolume->enFading;

    s32Ret = MI_AO_IMPL_SetVolume(u16DevId, s8LeftVolume, s8RightVolume, enFading);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_GetVolume(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32             s32Ret;
    MI_AO_Volume_t    *pstGetVolume = (MI_AO_Volume_t *)ptr;
    MI_U16             u16DevId    = pstGetVolume->u16DevId;
    MI_S8             s8LeftVolume;
    MI_S8             s8RightVolume;
    MI_AO_GainFading_e enFading;

    s32Ret = MI_AO_IMPL_GetVolume(u16DevId, &s8LeftVolume, &s8RightVolume, &enFading);
    if (s32Ret == MI_SUCCESS)
    {
        pstGetVolume->s8LeftVolume  = s8LeftVolume;
        pstGetVolume->s8RightVolume = s8RightVolume;
        pstGetVolume->enFading    = enFading;
    }

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_SetMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32             s32Ret;
    MI_AO_Mute_t    *pstSetMute = (MI_AO_Mute_t *)ptr;
    MI_U16             u16DevId    = pstSetMute->u16DevId;
    MI_BOOL            bLeftMute  = pstSetMute->bLeftMute;
    MI_BOOL            bRightMute = pstSetMute->bRightMute;
    MI_AO_GainFading_e enFading    = pstSetMute->enFading;

    s32Ret = MI_AO_IMPL_SetMute(u16DevId, bLeftMute, bRightMute, enFading);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_GetMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32             s32Ret;
    MI_AO_Mute_t    *pstGetMute = (MI_AO_Mute_t *)ptr;
    MI_U16             u16DevId    = pstGetMute->u16DevId;
    MI_BOOL            bLeftMute;
    MI_BOOL            bRightMute;
    MI_AO_GainFading_e enFading;

    s32Ret = MI_AO_IMPL_GetMute(u16DevId, &bLeftMute, &bRightMute, &enFading);
    if (s32Ret == MI_SUCCESS)
    {
        pstGetMute->bLeftMute  = bLeftMute;
        pstGetMute->bRightMute = bRightMute;
        pstGetMute->enFading    = enFading;
    }

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_SetIfMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32          s32Ret;
    MI_AO_IfMute_t *pstSetIfMute = (MI_AO_IfMute_t *)ptr;
    MI_AO_If_e      enAoIfs      = pstSetIfMute->enAoIf;
    MI_BOOL         bLeftMute    = pstSetIfMute->bLeftMute;
    MI_BOOL         bRightMute   = pstSetIfMute->bRightMute;

    AUTO_LOCK(env, mi_aoApiCallRwsem);
    s32Ret = MI_AO_IMPL_SetIfMute(enAoIfs, bLeftMute, bRightMute);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_GetIfMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32          s32Ret;
    MI_AO_IfMute_t *pstGetIfMute = (MI_AO_IfMute_t *)ptr;
    MI_AO_If_e      enAoIfs      = pstGetIfMute->enAoIf;
    MI_BOOL         bLeftMute;
    MI_BOOL         bRightMute;

    AUTO_LOCK(env, mi_aoApiCallRwsem);
    s32Ret = MI_AO_IMPL_GetIfMute(enAoIfs, &bLeftMute, &bRightMute);
    if (s32Ret == MI_SUCCESS)
    {
        pstGetIfMute->bLeftMute  = bLeftMute;
        pstGetIfMute->bRightMute = bRightMute;
    }

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_SetI2sConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32               s32Ret;
    MI_AO_I2sConfig_t   *pstSetI2sConfig = (MI_AO_I2sConfig_t *)ptr;
    MI_AO_If_e           enIf            = pstSetI2sConfig->enAoI2SIf;
    MI_AUDIO_I2sConfig_t stConfig;

    stConfig = pstSetI2sConfig->stConfig;
    AUTO_LOCK(env, mi_aoApiCallRwsem);
    s32Ret = MI_AO_IMPL_SetI2sConfig(enIf, &stConfig);

    return s32Ret;
}

static MI_S32 MI_AO_IOCTL_GetI2sConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32               s32Ret;
    MI_AO_I2sConfig_t   *pstGetI2sConfig = (MI_AO_I2sConfig_t *)ptr;
    MI_AO_If_e           enIf            = pstGetI2sConfig->enAoI2SIf;
    MI_AUDIO_I2sConfig_t stConfig;

    AUTO_LOCK(env, mi_aoApiCallRwsem);
    s32Ret = MI_AO_IMPL_GetI2sConfig(enIf, &stConfig);
    if (s32Ret == MI_SUCCESS)
    {
        pstGetI2sConfig->stConfig = stConfig;
    }

    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[] = {
    MI_AO_IOCTL_GetChipDevNum,
    MI_AO_IOCTL_GetDevAttr,
    MI_AO_IOCTL_Open,
    MI_AO_IOCTL_Close,
    MI_AO_IOCTL_AttachIf,
    MI_AO_IOCTL_DetachIf,
    MI_AO_IOCTL_SetChannelMode,
    MI_AO_IOCTL_QueryDmaBufferStatus,
    MI_AO_IOCTL_GetDevBuf,
    MI_AO_IOCTL_Write,
    MI_AO_IOCTL_Start,
    MI_AO_IOCTL_Stop,
    MI_AO_IOCTL_Pause,
    MI_AO_IOCTL_Resume,
    MI_AO_IOCTL_SetVolume,
    MI_AO_IOCTL_GetVolume,
    MI_AO_IOCTL_SetMute,
    MI_AO_IOCTL_GetMute,
    MI_AO_IOCTL_SetIfMute,
    MI_AO_IOCTL_GetIfMute,
    MI_AO_IOCTL_SetI2sConfig,
    MI_AO_IOCTL_GetI2sConfig,
};

static void MI_AO_IOCTL_Insmod(const char *name)
{
    MI_AO_IMPL_InitGlobalData();
    CamOsPrintf("module [%s] init\n", name);
}

static void MI_AO_IOCTL_Rmmod(const char *name)
{
    MI_AO_IMPL_DeInitGlobalData();
    CamOsPrintf("module [%s] deinit\n", name);
}

static MI_S32 MI_AO_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    MI_U16 u16DevId;

    if (pstResInfo->eModuleId != E_MI_MODULE_ID_AO)
    {
        return -1;
    }

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_AO_RES_KEY_INIT)
        {
            MI_AO_IMPL_DeInit();
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_AO_RES_KEY_DEV)
        {
            u16DevId = pstResInfo->u64Key >> 32;
            MI_AO_IMPL_Close(u16DevId);
        }
    }
    MI_COMMON_DelResource(pstResInfo);

    return MI_SUCCESS;
}

static void MI_AO_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_S32                   s32Ret;
    MI_COMMON_ResourceInfo_t stResInfo;

    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    s32Ret = MI_AO_IMPL_Init();
    if (s32Ret == MI_SUCCESS)
    {
        memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_AO;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
        stResInfo.s32Pid        = client->pid;
        stResInfo.u64Key        = MI_AO_RES_KEY(MI_AO_RES_KEY_INIT, 0);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
}

static void MI_AO_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_AO, client->pid, MI_AO_IOCTL_FreeResource);
}


static MI_DEVICE_Object_t ao__midevice = {
    .name         = "ao",
    .module_id    = E_MI_MODULE_ID_AO,
    .minor        = 0,
    .ioctl_table  = g_ioctlTable,
    .table_size   = MI_AO_CMD_MAX,
    .connected    = MI_AO_IOCTL_ProcessInit,
    .disconnected = MI_AO_IOCTL_ProcessExit,
    .pstRwsem     = &mi_aoApiCallRwsem,
};

static MI_DBG_LEVEL_e ao_debug_level = MI_DBG_WRN;
static char          ao_debug_file[256];
static char          ao_debug_func[256];
module_param(ao_debug_level, uint, 0644);
module_param_string(ao_debug_file, ao_debug_file, sizeof(ao_debug_file), 0644);
module_param_string(ao_debug_func, ao_debug_func, sizeof(ao_debug_func), 0644);

static CamProcEntry_t *debug_level_file;
static CamProcEntry_t *debug_file_file;
static CamProcEntry_t *debug_func_file;
static CamProcEntry_t *module_version_file;

MI_MODULE_Insmod ao__Insmod __initdata = MI_AO_IOCTL_Insmod;
MI_MODULE_Rmmod ao__Rmmod   __exitdata = MI_AO_IOCTL_Rmmod;

int __init ao__module_init(void)
{
    INIT_LIST_HEAD(&ao__midevice.list);
    CamOsRwsemInit(&mi_aoApiCallRwsem);
    ao__midevice.dir    = CamProcMkdir("mi_ao", MI_DEVICE_GetProcModuleDir());
    debug_level_file    = CamProcCreate("debug_level", ao__midevice.dir, number_show, number_write, &ao_debug_level);
    debug_file_file     = CamProcCreate("debug_file", ao__midevice.dir, debug_show, debug_write, ao_debug_file);
    debug_func_file     = CamProcCreate("debug_func", ao__midevice.dir, debug_show, debug_write, ao_debug_func);
    module_version_file = CamProcCreate("module_version_file", ao__midevice.dir, version_show, NULL,
                                        "Sigmastar Module version: project_commit.699b9f2 sdk_commit.7d2dfd4 "
                                        "mhal_commit.f76c372 build_time.20240618152505");
    if (ao__Insmod)
    {
        ao__Insmod(ao__midevice.name);
    }

    return MI_DEVICE_Register(&ao__midevice);
}

void __exit ao__module_exit(void)
{
    MI_DEVICE_Unregister(&ao__midevice);
    if (ao__Rmmod)
    {
        ao__Rmmod(ao__midevice.name);
    }
    CamProcRemoveEntry("debug_level", ao__midevice.dir);
    CamProcRemoveEntry("debug_file", ao__midevice.dir);
    CamProcRemoveEntry("debug_func", ao__midevice.dir);
    CamProcRemoveEntry("module_version_file", ao__midevice.dir);
    CamProcRemoveEntry("mi_ao", MI_DEVICE_GetProcModuleDir());
    CamOsRwsemDeinit(&mi_aoApiCallRwsem);
}

CamProcEntry_t *MI_DEVICE_GetSelfDir_ao(void)
{
    return ao__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance_ao(void)
{
    return &ao__midevice;
}

MI_BOOL IS_PRINT_MATCH_ao(int level, const char *file, const char *func)
{
    const char *p = NULL;

    if (level <= ao_debug_level)
    {
        return TRUE;
    }

    if (ao_debug_file[0])
    {
        p = strrchr(file, '/');
        if (p)
        {
            file = p + 1;
        }
        if (strstr(ao_debug_file, file))
        {
            return TRUE;
        }
    }

    if (ao_debug_func[0] && strstr(ao_debug_func, func))
    {
        return TRUE;
    }

    return FALSE;
}

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_ao(int cmd)
{
    if (_IOC_NR(cmd) < MI_AO_CMD_MAX)
    {
        return g_ioctlTable[_IOC_NR(cmd)];
    }

    return NULL;
}
