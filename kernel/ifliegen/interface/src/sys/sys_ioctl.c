#include <linux/string.h>
#include <linux/uaccess.h>
#include "cam_os_wrapper.h"
#include "ms_platform.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_print.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "mi_sys_impl.h"
#include "mi_sys_proc.h"
#include "mi_sys_common_param.h"
#include "sys_ioctl.h"
#include "mi_common_process.h"
#include "mi_sys_mma.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_dma.h"
#include "mi_sys_vma.h"
#include "mi_sys_pm.h"
#include "mi_sys_local.h"
#include "sys_macros.h"

#define MI_SYS_USER_CALLER 0x4d495f53

#define MI_SYS_RES_KEY_INIT         0
#define MI_SYS_RES_KEY_BIND         10
#define MI_SYS_RES_KEY_INPUT_BUF    11
#define MI_SYS_RES_KEY_USER_PICTURE 12
#define MI_SYS_RES_KEY_OUTPUT_BUF   13
#define MI_SYS_RES_KEY_MMA          14
#define MI_SYS_RES_KEY_PRIVATE_POOL 15
#define MI_SYS_RES_KEY_DEV_CHN_HEAP 16

#define MI_COMMON_RES_KEY_DEV 1
#define MI_COMMON_RES_KEY_CHN 2

#define MI_SYS_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

#define AUTO_READ_LOCK(env, rwsem)       \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        CamOsRwsemDownRead(&rwsem);      \
        _env->pstRwsem = &rwsem;         \
        _env->bRwsem   = FALSE;          \
    } while (0)

int MI_SYS_POLL_CreatePollDev(void);
void MI_SYS_POLL_DestoryPollDev(void);

CamOsRwsem_t mi_sysApiCallRwsem;

static MI_S32 _MI_SYS_IOCTL_GetRunEnvOnce(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 *ps32RunEnv = ptr;

    if (env->eFrom == E_MI_COMMON_CALL_FROM_IOCTL)
    {
        *ps32RunEnv = 2;
    }
    else if (env->eFrom == E_MI_COMMON_CALL_FROM_API)
    {
        *ps32RunEnv = 3;
    }
    else
    {
        *ps32RunEnv = 4;
        s32Ret = MI_ERR_SYS_ILLEGAL_PARAM;
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    AUTO_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_Init();
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {
            .eModuleId = E_MI_MODULE_ID_SYS,
            .eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0,
            .u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_INIT, 0),
            .s32Pid = env->pstClient->pid,
        };

        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_Exit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(stResInfo));
    AUTO_LOCK(env, mi_sysApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_SYS;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid = env->pstClient->pid;
    stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_INIT, 0);
    stResInfo.pPrivateData = NULL;
    stResInfo.u32DataSize = 0;
    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_SYS_IMPL_Exit();
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_BindChnPort2(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_ChnPortArg_t *arg = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *pSrcChn = &arg->stSrcChnPort;
    MI_SYS_ChnPort_t *pDstChn = &arg->stDstChnPort;
    MI_SYS_ChnPortFrcAttr_t *pstFrcAttr = &arg->stFrcAttr;
    MI_SYS_BindType_e eBindType = arg->stBindAttr.eBindType;
    MI_U32 u32BindParam = arg->u32BindParam;
    MI_SYS_ChnPortFrcAttr_t stFrcAttr;

    memset(&stFrcAttr, 0, sizeof(stFrcAttr));
    AUTO_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_GetInputPortFrc(pDstChn, &stFrcAttr);
    if (pDstChn && stFrcAttr.eStrategy == E_MI_SYS_FRC_STRATEGY_BY_RATIO)
    {
        CamOsPrintf("\0015mod:%d dev:%d chn:%d port:%d has set eStrategy, but it will be covered                 by E_MI_SYS_FRC_STRATEGY_BY_PERIOD\n",
                 pDstChn->eModId, pDstChn->u32DevId, pDstChn->u32ChnId, pDstChn->u32PortId);
    }
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    stFrcAttr.eType = pstFrcAttr->eType;
    stFrcAttr.u32SrcFrameRate = pstFrcAttr->u32SrcFrameRate;
    stFrcAttr.u32DstFrameRate = pstFrcAttr->u32DstFrameRate;
    stFrcAttr.eStrategy = pstFrcAttr->eStrategy;
    s32Ret = MI_SYS_IMPL_SetInputPortFrc(pDstChn, &stFrcAttr);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    s32Ret = MI_SYS_IMPL_BindChnPort(pSrcChn, pDstChn, eBindType, u32BindParam);
    if (s32Ret == MI_SUCCESS)
    {
        MI_U8 u8BindStr[32] = {0};
        MI_U32 u32BindKey = 0;
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {
            .eModuleId = E_MI_MODULE_ID_SYS,
            .eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1,
            .s32Pid = env->pstClient->pid,
        };

        CamOsSnprintf((char *)u8BindStr, sizeof(u8BindStr), "%x%x%x%x%x%x%x%x", pSrcChn->eModId, pSrcChn->u32DevId,
                      pSrcChn->u32ChnId, pSrcChn->u32PortId, pDstChn->eModId, pDstChn->u32DevId, pDstChn->u32ChnId,
                      pDstChn->u32PortId);
        u32BindKey = MI_COMMON_PROCESS_GetResKeyVal(u8BindStr);
        stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_BIND, u32BindKey);
        stResInfo.pPrivateData = arg;
        stResInfo.u32DataSize = sizeof(MI_SYS_ChnPortArg_t);
        if (MI_COMMON_PROCESS_CheckResourceExist(E_MI_MODULE_ID_SYS, stResInfo.u64Key, stResInfo.s32Pid) == E_MI_ERR_UNEXIST)
        {
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_ReadUuid(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U64 *u64Uuid = (MI_U64 *)ptr;

    return MI_SYS_IMPL_ReadUuid(u64Uuid);
}

static MI_S32 _MI_SYS_IOCTL_UnBindChnPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;
    MI_U8 u8BindStr[32] = {0};
    MI_U32 u32BindKey = 0;
    MI_SYS_ChnPortArg_t *arg = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *pSrcChn = &arg->stSrcChnPort;
    MI_SYS_ChnPort_t *pDstChn = &arg->stDstChnPort;

    memset(&stResInfo, 0, sizeof(stResInfo));
    AUTO_LOCK(env, mi_sysApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_SYS;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid = env->pstClient->pid;
    CamOsSnprintf((char *)u8BindStr, sizeof(u8BindStr), "%x%x%x%x%x%x%x%x", pSrcChn->eModId, pSrcChn->u32DevId,
                  pSrcChn->u32ChnId, pSrcChn->u32PortId, pDstChn->eModId, pDstChn->u32DevId, pDstChn->u32ChnId,
                  pDstChn->u32PortId);
    u32BindKey = MI_COMMON_PROCESS_GetResKeyVal(u8BindStr);
    stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_BIND, u32BindKey);
    stResInfo.pPrivateData = NULL;
    stResInfo.u32DataSize = 0;
    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_SYS_IMPL_UnBindChnPort(pSrcChn, pDstChn);
        if (s32Ret != MI_SUCCESS)
        {
            stResInfo.pPrivateData = arg;
            stResInfo.u32DataSize = sizeof(MI_SYS_ChnPortArg_t);
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_GetBindbyDest(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_ChnPortArg_t *arg = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *pSrcChn = &arg->stSrcChnPort;
    MI_SYS_ChnPort_t *pDstChn = &arg->stDstChnPort;
    MI_SYS_BindType_e *peBindType = &arg->stBindAttr.eBindType;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_GetBindbyDest(pDstChn, pSrcChn, peBindType);
}

static MI_S32 _MI_SYS_IOCTL_GetVersion(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_Version_t *arg = (MI_SYS_Version_t *)ptr;

    return MI_SYS_IMPL_GetVersion(arg);
}

static MI_S32 _MI_SYS_IOCTL_GetCurPts(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U64 *arg = (MI_U64 *)ptr;
    MI_U64 u64Pts = 0;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_GetCurPts(&u64Pts);
    *arg = u64Pts;
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_InitPtsBase(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U64 *arg = (MI_U64 *)ptr;

    AUTO_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_InitPtsBase(*arg);
}

static MI_S32 _MI_SYS_IOCTL_SyncPts(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U64 *arg = (MI_U64 *)ptr;

    AUTO_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_SyncPts(*arg);
}

static MI_S32 _MI_SYS_IOCTL_Mmap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_Mmap_t *arg = (MI_SYS_Mmap_t *)ptr;
    MI_PHY phyAddr = arg->phyAddr;
    MI_U32 u32Size = arg->u32Size;
    MI_BOOL bCache = arg->bCache;
    void *pVirtualAddress = NULL;

    if (env->eFrom == E_MI_COMMON_CALL_FROM_API)
    {
        pVirtualAddress = g_miSysInternalApis.mi_sys_Vmap(phyAddr, u32Size, bCache);
        s32Ret = pVirtualAddress ? MI_SUCCESS : MI_ERR_SYS_FAILED;
    }
    else
    {
        s32Ret = MI_SYS_VMA_Mmap(phyAddr, u32Size, &pVirtualAddress, bCache);
    }
    arg->p64VirtualAddress = (MI_PTR64)(MI_VIRT)pVirtualAddress;
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_Munmap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_Munmap_t *arg = (MI_SYS_Munmap_t *)ptr;
    void *pVirtualAddress = (void *)(MI_VIRT)arg->p64VirtualAddress;
    MI_U32 u32Size = arg->u32Size;

    if (env->eFrom == E_MI_COMMON_CALL_FROM_API)
    {
        g_miSysInternalApis.mi_sys_UnVmap(pVirtualAddress);
        return MI_SUCCESS;
    }
    return MI_SYS_VMA_Munmap(pVirtualAddress, u32Size);
}

static MI_S32 _MI_SYS_IOCTL_Va2Pa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_VA2PA_t *arg = (MI_SYS_VA2PA_t *)ptr;
    void *pVirtualAddress = (void *)(MI_VIRT)arg->p64VirtualAddress;
    MI_PHY phyAddr = 0;

    s32Ret = MI_SYS_IMPL_Va2Pa(pVirtualAddress, &phyAddr);
    arg->phyAddr = phyAddr;
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_SetReg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_SetReg_t *arg = (MI_SYS_SetReg_t *)ptr;
    MI_U32 u32RegAddr = arg->u32RegAddr;
    MI_U16 u16Value = arg->u16Value;
    MI_U16 u16Mask = arg->u16Mask;

    return MI_SYS_IMPL_SetReg(u32RegAddr, u16Value, u16Mask);
}

static MI_S32 _MI_SYS_IOCTL_GetReg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_GetReg_t *arg = (MI_SYS_GetReg_t *)ptr;
    MI_U32 u32RegAddr = arg->u32RegAddr;
    MI_U16 u16Value = 0;

    s32Ret = MI_SYS_IMPL_GetReg(u32RegAddr, &u16Value);
    arg->u16Value = u16Value;
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_SetChnMMAConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_SetChnPortMMAConf_t *arg = (MI_SYS_SetChnPortMMAConf_t *)ptr;

    arg->u8MMAHeapName[sizeof(arg->u8MMAHeapName) - 1] = '\0';
    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_SetChnMMAConf(arg->eModId, arg->u8DevId, arg->u16ChnId, arg->u8MMAHeapName);
}

static MI_S32 _MI_SYS_IOCTL_GetChnMMAConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_GetChnPortMMAConf_t *arg = (MI_SYS_GetChnPortMMAConf_t *)ptr;
    MI_U32 u32Length = arg->u32Length;
    MI_U8 u8Data[64] = {0};

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    u32Length = u32Length > sizeof(u8Data) ? sizeof(u8Data) : u32Length;
    s32Ret = MI_SYS_IMPL_GetChnMMAConf(arg->eModId, arg->u8DevId, arg->u16ChnId, u8Data, u32Length);
    CamOsMemcpy(arg->u8Data, u8Data, u32Length);
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_ChnInputPortGetBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_ChnInputPortGetBuf_t *arg = (MI_SYS_ChnInputPortGetBuf_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stChnPort;
    MI_SYS_BufConf_t *pstBufConf = &arg->stBufConf;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE bufHandle;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    if (pstBufConf->eBufType == E_MI_SYS_BUFDATA_META)
    {
        DBG_ERR(416, "User not allowed to alloc meta bufdata!\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    s32Ret = MI_SYS_IMPL_ChnInputPortGetBuf(pstChnPort, pstBufConf, &stBufInfo, &bufHandle, arg->s32TimeOutMs,
                                            arg->u8ExtraFlags);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {
            .eModuleId = E_MI_MODULE_ID_SYS,
            .eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1,
            .s32Pid = env->pstClient->pid,
        };

        stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_INPUT_BUF, bufHandle);
        MI_COMMON_PROCESS_AddResource(&stResInfo);
        CamOsMemcpy(&arg->stBufInfo, &stBufInfo, sizeof(MI_SYS_BufInfo_t));
        arg->bufHandle = bufHandle;
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_ChnInputPortPutBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_ChnInputPortPutBuf_t *arg = (MI_SYS_ChnInputPortPutBuf_t *)ptr;
    MI_SYS_BUF_HANDLE bufHandle = arg->bufHandle;
    MI_SYS_BufInfo_t *pstBufInfo = &arg->stBufInfo;
    MI_BOOL bDropBuf = arg->bDropBuf;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;
    MI_SYS_IMPL_IdrBufType_e bufType;

    memset(&stResInfo, 0, sizeof(stResInfo));
    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_SYS;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid = env->pstClient->pid;
    stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_INPUT_BUF, bufHandle);
    stResInfo.pPrivateData = NULL;
    stResInfo.u32DataSize = 0;
    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        bufType = E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT;
        s32Ret = MI_SYS_IMPL_ChnGetBufHandleType(bufHandle, stResInfo.s32Pid, &bufType);
        if (s32Ret == MI_SUCCESS && bufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
        {
            s32Ret = MI_SYS_IMPL_ChnInputPortPutBuf(bufHandle, pstBufInfo, bDropBuf);
            if (s32Ret != MI_SUCCESS)
            {
                MI_COMMON_PROCESS_AddResource(&stResInfo);
            }
        }
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_ChnOutputPortGetBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_ChnOutputPortGetBuf_t *arg = (MI_SYS_ChnOutputPortGetBuf_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stChnPort;
    MI_SYS_BufInfo_t stBufInfo = arg->stBufInfo;
    MI_SYS_BUF_HANDLE bufHandle;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_ChnOutputPortGetBuf(pstChnPort, &stBufInfo, &bufHandle, arg->u8ExtraFlags);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {
            .eModuleId = E_MI_MODULE_ID_SYS,
            .eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1,
            .s32Pid = env->pstClient->pid,
        };

        stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_OUTPUT_BUF, bufHandle);
        MI_COMMON_PROCESS_AddResource(&stResInfo);
        CamOsMemcpy(&arg->stBufInfo, &stBufInfo, sizeof(MI_SYS_BufInfo_t));
        arg->bufHandle = bufHandle;
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_ChnOutputPortPutBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_BUF_HANDLE *arg = (MI_SYS_BUF_HANDLE *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;
    MI_SYS_IMPL_IdrBufType_e bufType;

    memset(&stResInfo, 0, sizeof(stResInfo));
    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_SYS;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid = env->pstClient->pid;
    stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_OUTPUT_BUF, *arg);
    stResInfo.pPrivateData = NULL;
    stResInfo.u32DataSize = 0;
    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        bufType = E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT;
        s32Ret = MI_SYS_IMPL_ChnGetBufHandleType(*arg, stResInfo.s32Pid, &bufType);
        if (s32Ret == MI_SUCCESS && bufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
        {
            s32Ret = MI_SYS_IMPL_ChnOutputPortPutBuf(*arg);
            if (s32Ret != MI_SUCCESS)
            {
                MI_COMMON_PROCESS_AddResource(&stResInfo);
            }
        }
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_SetChnOutputPortDepth(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_SetChnOutputPortDepth_t *arg = (MI_SYS_SetChnOutputPortDepth_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stChnPort;
    MI_U32 u32UserFrameDepth = arg->u32UserFrameDepth;
    MI_U32 u32BufQueueDepth = arg->u32BufQueueDepth;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_SetChnOutputPortDepth(pstChnPort, u32UserFrameDepth, u32BufQueueDepth);
}

static MI_S32 _MI_SYS_IOCTL_GetChnOutputPortDepth(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_GetChnOutputPortDepth_t *arg = (MI_SYS_GetChnOutputPortDepth_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stChnPort;
    MI_U8 u8UserFrameDepth = 0;
    MI_U8 u8BufQueueDepth = 0;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_GetChnOutputPortDepth(pstChnPort, &u8UserFrameDepth, &u8BufQueueDepth);
    arg->u32UserFrameDepth = u8UserFrameDepth;
    arg->u32BufQueueDepth = u8BufQueueDepth;
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_ChnPortInjectBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_ChnPortInjectBuf_t *arg = (MI_SYS_ChnPortInjectBuf_t *)ptr;
    MI_SYS_BUF_HANDLE hBufHandle = arg->bufHandle;
    MI_SYS_IMPL_IdrBufType_e bufType = E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_ChnGetBufHandleType(hBufHandle, env->pstClient->pid, &bufType);
    if (s32Ret == MI_SUCCESS && (bufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT || bufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT))
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {
            .eModuleId = E_MI_MODULE_ID_SYS,
            .eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1,
            .s32Pid = env->pstClient->pid,
        };

        stResInfo.u64Key = bufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT ? MI_SYS_RES_KEY(MI_SYS_RES_KEY_INPUT_BUF, hBufHandle)
                                                                       : MI_SYS_RES_KEY(MI_SYS_RES_KEY_OUTPUT_BUF, hBufHandle);
        s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
        if (s32Ret == MI_SUCCESS)
        {
            s32Ret = MI_SYS_IMPL_InjectBuf(hBufHandle, &arg->stChnPort);
            if (s32Ret != MI_SUCCESS && MI_SYS_IMPL_ChnGetBufHandleType(hBufHandle, env->pstClient->pid, &bufType) == MI_SUCCESS)
            {
                MI_COMMON_PROCESS_AddResource(&stResInfo);
            }
        }
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_MmaAlloc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_MmaAlloc_t *pstMmaAlloc = (MI_SYS_MmaAlloc_t *)ptr;

    pstMmaAlloc->szMMAHeapName[sizeof(pstMmaAlloc->szMMAHeapName) - 1] = '\0';
    s32Ret = MI_SYS_MMA_AllocByChn((MI_U8 *)pstMmaAlloc->szMMAHeapName, (MI_U8 *)"app-mmaAlloc",
                                   pstMmaAlloc->blkSize, &pstMmaAlloc->phyAddr, NULL, MI_SYS_USER_CALLER);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {
            .eModuleId = E_MI_MODULE_ID_SYS,
            .eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1,
            .s32Pid = env->pstClient->pid,
        };
        MI_SYS_MmaFree_t stMmaBuf;
        MI_U8 u8BufStr[32] = {0};
        MI_U32 u32BufKey = 0;

        CamOsSnprintf((char *)u8BufStr, sizeof(u8BufStr), "%llx", pstMmaAlloc->phyAddr);
        u32BufKey = CamOsStrtoul((char *)u8BufStr, NULL, 16);
        stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_MMA, u32BufKey);
        stMmaBuf.phyAddr = pstMmaAlloc->phyAddr;
        stResInfo.pPrivateData = &stMmaBuf;
        stResInfo.u32DataSize = sizeof(MI_SYS_MmaFree_t);
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_MmaFree(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;
    MI_U8 u8BufStr[32] = {0};
    MI_U32 u32BufKey = 0;
    MI_SYS_MmaFree_t *pstMmaFree = (MI_SYS_MmaFree_t *)ptr;

    memset(&stResInfo, 0, sizeof(stResInfo));
    stResInfo.eModuleId = E_MI_MODULE_ID_SYS;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid = env->pstClient->pid;
    CamOsSnprintf((char *)u8BufStr, sizeof(u8BufStr), "%llx", pstMmaFree->phyAddr);
    u32BufKey = CamOsStrtoul((char *)u8BufStr, NULL, 16);
    stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_MMA, u32BufKey);
    stResInfo.pPrivateData = NULL;
    stResInfo.u32DataSize = 0;
    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_SYS_Mma_Free(pstMmaFree->phyAddr);
        if (s32Ret != MI_SUCCESS)
        {
            stResInfo.pPrivateData = pstMmaFree;
            stResInfo.u32DataSize = sizeof(MI_SYS_MmaFree_t);
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_FlushInvCache(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_FlushInvCache_t *pstFlushInvCache = (MI_SYS_FlushInvCache_t *)ptr;

    return MI_SYS_VMA_FlushInvCache((void *)(MI_VIRT)pstFlushInvCache->p64VirtualAddress, pstFlushInvCache->length);
}

static MI_S32 _MI_SYS_IOCTL_GetPollPrivatePoll(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_GetPollData_t *arg = (MI_SYS_GetPollData_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stChnPort;
    void *pPrivateData = NULL;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_GetPollData(pstChnPort, &pPrivateData, arg->s32Fd);
    arg->pPrivateData = pPrivateData;
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_ConfigPrivateMMAHeap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_GlobalPrivPoolConfig_t stGlobalPrivPoolConfig;
    MI_SYS_ConfigPrivateHeap_t *pstGlobalPrivPoolConf = (MI_SYS_ConfigPrivateHeap_t *)ptr;

    pstGlobalPrivPoolConf->u8MMAHeapName[sizeof(pstGlobalPrivPoolConf->u8MMAHeapName) - 1] = '\0';
    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    CamOsMemset(&stGlobalPrivPoolConfig, 0, sizeof(stGlobalPrivPoolConfig));
    stGlobalPrivPoolConfig.bCreate = pstGlobalPrivPoolConf->bCreate;
    stGlobalPrivPoolConfig.eConfigType = pstGlobalPrivPoolConf->eInsidePrivatePoolType;
    if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_VPE_TO_VENC_PRIVATE_RING_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stPreVpe2VencRingPrivPoolConfig.u32VencInputRingPoolStaticSize = pstGlobalPrivPoolConf->u32PrivateHeapSize;
        CamOsSnprintf((char *)stGlobalPrivPoolConfig.uConfig.stPreVpe2VencRingPrivPoolConfig.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%s",
                      pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    else if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_PER_CHN_PRIVATE_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.eModule = pstGlobalPrivPoolConf->eModule;
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u32Devid = pstGlobalPrivPoolConf->u8DevId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u32Channel = pstGlobalPrivPoolConf->u16ChnId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize = pstGlobalPrivPoolConf->u32PrivateHeapSize;
        CamOsSnprintf((char *)stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%s",
                      pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    else if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_PER_DEV_PRIVATE_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.eModule = pstGlobalPrivPoolConf->eModule;
        stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.u32Devid = pstGlobalPrivPoolConf->u8DevId;
        stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize = pstGlobalPrivPoolConf->u32PrivateHeapSize;
        CamOsSnprintf((char *)stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%s",
                      pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    else if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.eModule = pstGlobalPrivPoolConf->eModule;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32Devid = pstGlobalPrivPoolConf->u8DevId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32Channel = pstGlobalPrivPoolConf->u16ChnId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32Port = pstGlobalPrivPoolConf->u8Port;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32PrivateHeapSize = pstGlobalPrivPoolConf->u32PrivateHeapSize;
        CamOsSnprintf((char *)stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%s",
                      pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    else if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_PER_DEV_PRIVATE_RING_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stpreDevPrivRingPoolConfig.eModule = pstGlobalPrivPoolConf->eModule;
        stGlobalPrivPoolConfig.uConfig.stpreDevPrivRingPoolConfig.u32Devid = pstGlobalPrivPoolConf->u8DevId;
        stGlobalPrivPoolConfig.uConfig.stpreDevPrivRingPoolConfig.u16MaxWidth = pstGlobalPrivPoolConf->u16MaxWidth;
        stGlobalPrivPoolConfig.uConfig.stpreDevPrivRingPoolConfig.u16MaxHeight = pstGlobalPrivPoolConf->u16MaxHeight;
        stGlobalPrivPoolConfig.uConfig.stpreDevPrivRingPoolConfig.u16RingLine = pstGlobalPrivPoolConf->u16RingLine;
        CamOsSnprintf((char *)stGlobalPrivPoolConfig.uConfig.stpreDevPrivRingPoolConfig.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%s",
                      pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    s32Ret = MI_SYS_MMA_ConfigPrivatePool(&stGlobalPrivPoolConfig, MI_SYS_USER_CALLER);
    if (stGlobalPrivPoolConfig.bCreate == TRUE)
    {
        if (s32Ret == MI_SUCCESS)
        {
            MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {
                .eModuleId = E_MI_MODULE_ID_SYS,
                .eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1,
                .s32Pid = env->pstClient->pid,
            };
            MI_U8 u8BufStr[32] = {0};
            MI_U32 u32BufKey = 0;

            CamOsSnprintf((char *)u8BufStr, sizeof(u8BufStr), "%x%x%x%x%x%x", pstGlobalPrivPoolConf->eInsidePrivatePoolType,
                          pstGlobalPrivPoolConf->eModule, pstGlobalPrivPoolConf->u8DevId, pstGlobalPrivPoolConf->u16ChnId,
                          pstGlobalPrivPoolConf->u8Port, pstGlobalPrivPoolConf->u32PrivateHeapSize);
            u32BufKey = MI_COMMON_PROCESS_GetResKeyVal(u8BufStr);
            stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_PRIVATE_POOL, u32BufKey);
            stResInfo.pPrivateData = &stGlobalPrivPoolConfig;
            stResInfo.u32DataSize = sizeof(MI_SYS_GlobalPrivPoolConfig_t);
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    else if (stGlobalPrivPoolConfig.bCreate == FALSE)
    {
        if (s32Ret == MI_SUCCESS)
        {
            MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {
                .eModuleId = E_MI_MODULE_ID_SYS,
                .eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1,
                .s32Pid = env->pstClient->pid,
            };
            MI_U8 u8BufStr[32] = {0};
            MI_U32 u32BufKey = 0;

            CamOsSnprintf((char *)u8BufStr, sizeof(u8BufStr), "%x%x%x%x%x%x", pstGlobalPrivPoolConf->eInsidePrivatePoolType,
                          pstGlobalPrivPoolConf->eModule, pstGlobalPrivPoolConf->u8DevId, pstGlobalPrivPoolConf->u16ChnId,
                          pstGlobalPrivPoolConf->u8Port, pstGlobalPrivPoolConf->u32PrivateHeapSize);
            u32BufKey = MI_COMMON_PROCESS_GetResKeyVal(u8BufStr);
            stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_PRIVATE_POOL, u32BufKey);
            stResInfo.pPrivateData = NULL;
            stResInfo.u32DataSize = 0;
            MI_COMMON_PROCESS_DelResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_MemsetPa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_MemsetPaPara_t *pstPara = (MI_SYS_MemsetPaPara_t *)ptr;

    return MI_SYS_DMA_MemsetPa(pstPara->phyPa, pstPara->u32Val, pstPara->u32Lenth);
}

static MI_S32 _MI_SYS_IOCTL_MemcpyPa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_MemcpyPaPara_t *pstPara = (MI_SYS_MemcpyPaPara_t *)ptr;

    return MI_SYS_DMA_MemcpyPa(pstPara->phyDst, pstPara->phySrc, pstPara->u32Lenth);
}

static MI_S32 _MI_SYS_IOCTL_MemcpyPaEx(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_MemcpyPaPara_t *pstPara = (MI_SYS_MemcpyPaPara_t *)ptr;

    return MI_SYS_DMA_MemcpyPaEx(pstPara->phyDst, pstPara->phySrc, pstPara->u32Lenth, pstPara->eDirect);
}

static MI_S32 _MI_SYS_IOCTL_BufFillPa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_BufFillPaPara_t *pstPara = (MI_SYS_BufFillPaPara_t *)ptr;

    return MI_SYS_DMA_BufFillPa(&pstPara->stBuf, pstPara->u32Val, &pstPara->stRect);
}

static MI_S32 _MI_SYS_IOCTL_BufBlitPa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_BufBlitPaPara_t *pstPara = (MI_SYS_BufBlitPaPara_t *)ptr;

    return MI_SYS_DMA_BufBlitPa(&pstPara->stDstBuf, &pstPara->stDstRect, &pstPara->stSrcBuf, &pstPara->stSrcRect);
}

static MI_S32 _MI_SYS_IOCTL_PrivateDevChnHeapAlloc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_PrivateDevChnHeapAlloc_t *pstPrivHeapAlloc = (MI_SYS_PrivateDevChnHeapAlloc_t *)ptr;
    char *strtoken = NULL;
    MI_U8 *pu8MmaName = (MI_U8 *)(MI_VIRT)pstPrivHeapAlloc->szMmaName;
    MI_U8 u8MmaName[MI_MAX_MMA_HEAP_LENGTH];
    mi_sys_AllocInfo_t stAllocInfo;

    if (env->eFrom == E_MI_COMMON_CALL_FROM_IOCTL && pu8MmaName)
    {
        if (strncpy_from_user((char *)u8MmaName, (const char __user *)pu8MmaName, sizeof(u8MmaName)) < 0)
            return MI_ERR_SYS_ILLEGAL_PARAM;
        u8MmaName[sizeof(u8MmaName) - 1] = '\0';
        pu8MmaName = u8MmaName;
    }
    pstPrivHeapAlloc->pu8BufName[sizeof(pstPrivHeapAlloc->pu8BufName) - 1] = '\0';
    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    strtoken = CamOsStrstr((char *)pstPrivHeapAlloc->pu8BufName, "#");
    if (strtoken && strtoken != (char *)pstPrivHeapAlloc->pu8BufName + sizeof(pstPrivHeapAlloc->pu8BufName))
    {
        pu8MmaName = (MI_U8 *)strtoken + 1;
        *strtoken = '\0';
    }
    stAllocInfo.bTail = pstPrivHeapAlloc->bTailAlloc;
    stAllocInfo.u32Align = 64;
    s32Ret = MI_SYS_MMA_PrivateDevChnHeapAlloc2(pstPrivHeapAlloc->eModule, pstPrivHeapAlloc->u8DevId, pstPrivHeapAlloc->s16ChnId,
                                                pu8MmaName, pstPrivHeapAlloc->pu8BufName,
                                                pstPrivHeapAlloc->u32BlkSize, &pstPrivHeapAlloc->phyAddr, &stAllocInfo);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {
            .eModuleId = E_MI_MODULE_ID_SYS,
            .eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2,
            .s32Pid = env->pstClient->pid,
        };
        MI_U8 u8BufStr[32] = {0};
        MI_U32 u32BufKey = 0;
        MI_SYS_PrivateDevChnHeapFree_t stPrivBuf;

        CamOsSnprintf((char *)u8BufStr, sizeof(u8BufStr), "%x%x%x%llx", pstPrivHeapAlloc->eModule, pstPrivHeapAlloc->u8DevId,
                      pstPrivHeapAlloc->s16ChnId, pstPrivHeapAlloc->phyAddr);
        u32BufKey = MI_COMMON_PROCESS_GetResKeyVal(u8BufStr);
        stPrivBuf.eModule = pstPrivHeapAlloc->eModule;
        stPrivBuf.u8DevId = pstPrivHeapAlloc->u8DevId;
        stPrivBuf.s16ChnId = pstPrivHeapAlloc->s16ChnId;
        stPrivBuf.phyAddr = pstPrivHeapAlloc->phyAddr;
        stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_DEV_CHN_HEAP, u32BufKey);
        stResInfo.pPrivateData = &stPrivBuf;
        stResInfo.u32DataSize = sizeof(MI_SYS_PrivateDevChnHeapFree_t);
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_PrivateDevChnHeapFree(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_PrivateDevChnHeapFree_t *pstPrivHeapFree = (MI_SYS_PrivateDevChnHeapFree_t *)ptr;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_MMA_PrivateDevChnHeapFree2(pstPrivHeapFree->eModule, pstPrivHeapFree->u8DevId, pstPrivHeapFree->s16ChnId,
                                               pstPrivHeapFree->phyAddr);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {
            .eModuleId = E_MI_MODULE_ID_SYS,
            .eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2,
            .s32Pid = env->pstClient->pid,
        };
        MI_U8 u8BufStr[32] = {0};
        MI_U32 u32BufKey = 0;

        CamOsSnprintf((char *)u8BufStr, sizeof(u8BufStr), "%x%x%x%llx", pstPrivHeapFree->eModule, pstPrivHeapFree->u8DevId,
                      pstPrivHeapFree->s16ChnId, pstPrivHeapFree->phyAddr);
        u32BufKey = MI_COMMON_PROCESS_GetResKeyVal(u8BufStr);
        stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_DEV_CHN_HEAP, u32BufKey);
        stResInfo.pPrivateData = NULL;
        stResInfo.u32DataSize = 0;
        MI_COMMON_PROCESS_DelResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_EnableChnOuputPortLowLatency(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_ChnOutputPortLowLatency_t *arg = (MI_SYS_ChnOutputPortLowLatency_t *)ptr;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_EnableChnOutputPortLowLatency(&arg->stChnPort, arg->bEnable, arg->u32Param);
}

static MI_S32 _MI_SYS_IOCTL_ChnDupBufHandle(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_ChnDupBufHandle_t *arg = (MI_SYS_ChnDupBufHandle_t *)ptr;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_ChnDupBufHandle(arg->srcBufHandle, &arg->dupTargetBufHandle);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {
            .eModuleId = E_MI_MODULE_ID_SYS,
            .eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1,
            .s32Pid = env->pstClient->pid,
        };
        MI_SYS_IMPL_IdrBufType_e eBufType = E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT;

        MI_SYS_IMPL_ChnGetBufHandleType(arg->dupTargetBufHandle, stResInfo.s32Pid, &eBufType);
        if (eBufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
        {
            stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_INPUT_BUF, arg->dupTargetBufHandle);
        }
        else if (eBufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
        {
            stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_OUTPUT_BUF, arg->dupTargetBufHandle);
        }
        else if (eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_MMA_ALLOC)
        {
            stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_MMA, arg->dupTargetBufHandle);
        }
        else if (eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC)
        {
            stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_DEV_CHN_HEAP, arg->dupTargetBufHandle);
        }
        else
        {
            return s32Ret;
        }
        stResInfo.pPrivateData = NULL;
        stResInfo.u32DataSize = 0;
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_ChnInputPortSetUserPicture(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_ChnInputPortUserPicture_t *arg = (MI_SYS_ChnInputPortUserPicture_t *)ptr;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_ChnInputPortSetUserPicture(arg->bufHandle, &arg->stBufInfo, &arg->stUserPictureInfo);
}

static MI_S32 _MI_SYS_IOCTL_ChnInputPortEnableUserPicture(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_BUF_HANDLE *arg = (MI_SYS_BUF_HANDLE *)ptr;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_EnableUserPicture(*arg);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {
            .eModuleId = E_MI_MODULE_ID_SYS,
            .eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1,
            .s32Pid = env->pstClient->pid,
        };

        stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_USER_PICTURE, *arg);
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_ChnInputPortDisableUserPicture(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_BUF_HANDLE *arg = (MI_SYS_BUF_HANDLE *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(stResInfo));
    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_SYS;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid = env->pstClient->pid;
    stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_USER_PICTURE, *arg);
    stResInfo.pPrivateData = NULL;
    stResInfo.u32DataSize = 0;
    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_SYS_IMPL_DisableUserPicture(*arg);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_SetChnOutputPortUserFrc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_ChnPortArg_t *arg = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stDstChnPort;
    MI_SYS_ChnPortFrcAttr_t *pstFrcAttr = &arg->stFrcAttr;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_SetChnOutputPortUserFrc(pstChnPort, pstFrcAttr);
}

static MI_S32 _MI_SYS_IOCTL_SetOutputPortBufExtConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_SetOutputPortBufExtConf_t *arg = (MI_SYS_SetOutputPortBufExtConf_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stDstChnPort;
    MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf = &arg->pstBufExtraConf;

    AUTO_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_UserSetChnOutPortBufExtConf(pstChnPort, pstBufExtraConf);
}

static MI_S32 _MI_SYS_IOCTL_SetInputPortFrc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_ChnPortArg_t *arg = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stDstChnPort;
    MI_SYS_ChnPortFrcAttr_t *pstFrcAttr = &arg->stFrcAttr;

    AUTO_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_SetInputPortFrc(pstChnPort, pstFrcAttr);
}

static MI_S32 _MI_SYS_IOCTL_QueryDevChnPortState(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_QueryDevChnPortState_t *arg = (MI_SYS_QueryDevChnPortState_t *)ptr;

    AUTO_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_QueryDevChnPortState(&arg->stChnPort, arg->bIsInputPort, &arg->stChnPortState);
    if (s32Ret == MI_SUCCESS || s32Ret == MI_ERR_SYS_CHN_NOT_STARTED)
    {
        MI_U64 u64Key;

        if (arg->stChnPort.u32ChnId == (MI_U32)-1)
        {
            u64Key = MI_SYS_RES_KEY(MI_COMMON_RES_KEY_DEV, arg->stChnPort.u32DevId);
        }
        else
        {
            u64Key = MI_SYS_RES_KEY(MI_COMMON_RES_KEY_CHN, arg->stChnPort.u32DevId << 8 | arg->stChnPort.u32ChnId);
        }
        arg->stChnPortState.s32OwnerPid = MI_COMMON_PROCESS_FindResourcePidByKey(arg->stChnPort.eModId, u64Key);
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IOCTL_GetSidebandData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_GetSidebandData_t *pstGetSidebandData = (MI_SYS_GetSidebandData_t *)ptr;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_GetSidebandData(pstGetSidebandData->bufHandle, pstGetSidebandData->u32DataType, &pstGetSidebandData->stSidebandData);
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {
    [0] = {_MI_SYS_IOCTL_Init, 4},
    [1] = {_MI_SYS_IOCTL_Exit, 4},
    [3] = {_MI_SYS_IOCTL_BindChnPort2, sizeof(MI_SYS_ChnPortArg_t)},
    [4] = {_MI_SYS_IOCTL_UnBindChnPort, sizeof(MI_SYS_ChnPortArg_t)},
    [5] = {_MI_SYS_IOCTL_GetBindbyDest, sizeof(MI_SYS_ChnPortArg_t)},
    [6] = {_MI_SYS_IOCTL_GetVersion, sizeof(MI_SYS_Version_t)},
    [7] = {_MI_SYS_IOCTL_GetCurPts, sizeof(MI_U64)},
    [8] = {_MI_SYS_IOCTL_InitPtsBase, sizeof(MI_U64)},
    [9] = {_MI_SYS_IOCTL_SyncPts, sizeof(MI_U64)},
    [10] = {_MI_SYS_IOCTL_Mmap, sizeof(MI_SYS_Mmap_t)},
    [11] = {_MI_SYS_IOCTL_Munmap, sizeof(MI_SYS_Munmap_t)},
    [12] = {_MI_SYS_IOCTL_Va2Pa, sizeof(MI_SYS_VA2PA_t)},
    [13] = {_MI_SYS_IOCTL_SetReg, sizeof(MI_SYS_SetReg_t)},
    [14] = {_MI_SYS_IOCTL_GetReg, sizeof(MI_SYS_GetReg_t)},
    [15] = {_MI_SYS_IOCTL_SetChnMMAConf, sizeof(MI_SYS_SetChnPortMMAConf_t)},
    [16] = {_MI_SYS_IOCTL_GetChnMMAConf, sizeof(MI_SYS_GetChnPortMMAConf_t)},
    [17] = {_MI_SYS_IOCTL_ChnInputPortGetBuf, sizeof(MI_SYS_ChnInputPortGetBuf_t)},
    [18] = {_MI_SYS_IOCTL_ChnInputPortPutBuf, sizeof(MI_SYS_ChnInputPortPutBuf_t)},
    [19] = {_MI_SYS_IOCTL_ChnOutputPortGetBuf, sizeof(MI_SYS_ChnOutputPortGetBuf_t)},
    [20] = {_MI_SYS_IOCTL_ChnOutputPortPutBuf, sizeof(MI_SYS_BUF_HANDLE)},
    [21] = {_MI_SYS_IOCTL_SetChnOutputPortDepth, sizeof(MI_SYS_SetChnOutputPortDepth_t)},
    [22] = {_MI_SYS_IOCTL_GetChnOutputPortDepth, sizeof(MI_SYS_GetChnOutputPortDepth_t)},
    [23] = {_MI_SYS_IOCTL_GetPollPrivatePoll, sizeof(MI_SYS_GetPollData_t)},
    [24] = {_MI_SYS_IOCTL_ChnPortInjectBuf, sizeof(MI_SYS_ChnPortInjectBuf_t)},
    [25] = {_MI_SYS_IOCTL_MmaAlloc, sizeof(MI_SYS_MmaAlloc_t)},
    [26] = {_MI_SYS_IOCTL_MmaFree, sizeof(MI_SYS_MmaFree_t)},
    [27] = {_MI_SYS_IOCTL_FlushInvCache, sizeof(MI_SYS_FlushInvCache_t)},
    [28] = {_MI_SYS_IOCTL_ReadUuid, sizeof(MI_U64)},
    [29] = {_MI_SYS_IOCTL_ConfigPrivateMMAHeap, sizeof(MI_SYS_ConfigPrivateHeap_t)},
    [30] = {_MI_SYS_IOCTL_MemsetPa, sizeof(MI_SYS_MemsetPaPara_t)},
    [31] = {_MI_SYS_IOCTL_MemcpyPa, sizeof(MI_SYS_MemcpyPaPara_t)},
    [32] = {_MI_SYS_IOCTL_MemcpyPaEx, sizeof(MI_SYS_MemcpyPaPara_t)},
    [33] = {_MI_SYS_IOCTL_BufFillPa, sizeof(MI_SYS_BufFillPaPara_t)},
    [34] = {_MI_SYS_IOCTL_BufBlitPa, sizeof(MI_SYS_BufBlitPaPara_t)},
    [35] = {_MI_SYS_IOCTL_PrivateDevChnHeapAlloc, sizeof(MI_SYS_PrivateDevChnHeapAlloc_t)},
    [36] = {_MI_SYS_IOCTL_PrivateDevChnHeapFree, sizeof(MI_SYS_PrivateDevChnHeapFree_t)},
    [37] = {_MI_SYS_IOCTL_EnableChnOuputPortLowLatency, sizeof(MI_SYS_ChnOutputPortLowLatency_t)},
    [38] = {_MI_SYS_IOCTL_ChnDupBufHandle, sizeof(MI_SYS_ChnDupBufHandle_t)},
    [39] = {_MI_SYS_IOCTL_ChnInputPortSetUserPicture, sizeof(MI_SYS_ChnInputPortUserPicture_t)},
    [40] = {_MI_SYS_IOCTL_ChnInputPortEnableUserPicture, sizeof(MI_SYS_BUF_HANDLE)},
    [41] = {_MI_SYS_IOCTL_ChnInputPortDisableUserPicture, sizeof(MI_SYS_BUF_HANDLE)},
    [42] = {_MI_SYS_IOCTL_SetChnOutputPortUserFrc, sizeof(MI_SYS_ChnPortArg_t)},
    [43] = {_MI_SYS_IOCTL_SetOutputPortBufExtConf, sizeof(MI_SYS_SetOutputPortBufExtConf_t)},
    [44] = {_MI_SYS_IOCTL_SetInputPortFrc, sizeof(MI_SYS_ChnPortArg_t)},
    [45] = {_MI_SYS_IOCTL_QueryDevChnPortState, sizeof(MI_SYS_QueryDevChnPortState_t)},
    [46] = {_MI_SYS_IOCTL_GetRunEnvOnce, sizeof(MI_S32)},
    [47] = {_MI_SYS_IOCTL_GetSidebandData, sizeof(MI_SYS_GetSidebandData_t)},
};

static CamOsTsem_t gp_miSysProcessConnect;

static int _MI_SYS_IOCTL_Resume(void)
{
    CamOsPrintf("_MI_SYS_IOCTL_Resume\n");
    if (MI_SYS_PM_StrResume() != MI_SUCCESS)
    {
        return -1;
    }
    return 0;
}

static int _MI_SYS_IOCTL_ResumeEarly(void)
{
    CamOsPrintf("_MI_SYS_IOCTL_ResumeEarly\n");
    if (MI_SYS_PM_StrResumeEarly() != MI_SUCCESS)
    {
        return -1;
    }
    return 0;
}

static int _MI_SYS_IOCTL_Suspend(void)
{
    CamOsPrintf("_MI_SYS_IOCTL_Suspend\n");
    if (MI_SYS_PM_StrSuspend() != MI_SUCCESS)
    {
        return -1;
    }
    return 0;
}

static int _MI_SYS_IOCTL_SuspendLate(void)
{
    CamOsPrintf("_MI_SYS_IOCTL_SuspendLate\n");
    if (MI_SYS_PM_StrSuspendLate() != MI_SUCCESS)
    {
        return -1;
    }
    return 0;
}

static void _MI_SYS_IOCTL_Insmod(const char *name)
{
    CamOsPrintf("module [%s] init %s\n", name, MI_MODULE_VERSION_STRING);
    CamOsTsemInit(&gp_miSysProcessConnect, 1);
    MI_SYS_PROC_DrvInit();
    MI_SYS_POLL_CreatePollDev();
    MI_SYS_IMPL_Init();
    g_stMiSysModRefDbgParam.pstSysDevProc = MI_DEVICE_GetSelfDir_sys();
}

static void _MI_SYS_IOCTL_Rmmod(const char *name)
{
    MI_SYS_IMPL_Exit();
    MI_SYS_POLL_DestoryPollDev();
    MI_SYS_PROC_DrvExit();
    CamOsTsemDeinit(&gp_miSysProcessConnect);
}

static MI_S32 _MI_SYS_IOCTL_FreeResource(MI_COMMON_PROCESS_ResourceInfo_t *pstResInfo)
{
    MI_U32 u32Func;
    MI_U32 u32Val;

    if (pstResInfo->eModuleId != E_MI_MODULE_ID_SYS)
    {
        return -1;
    }
    u32Func = (MI_U32)pstResInfo->u64Key;
    u32Val = (MI_U32)(pstResInfo->u64Key >> 32);
    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_2)
    {
        if (u32Func == MI_SYS_RES_KEY_DEV_CHN_HEAP)
        {
            MI_SYS_PrivateDevChnHeapFree_t *stPrivBuf = pstResInfo->pPrivateData;

            if (stPrivBuf && MI_SYS_IMPL_GetModDevInfoById(stPrivBuf->eModule, stPrivBuf->u8DevId) && stPrivBuf->s16ChnId != -1)
            {
                MI_SYS_MMA_PrivateDevChnHeapFree2(stPrivBuf->eModule, stPrivBuf->u8DevId, stPrivBuf->s16ChnId, stPrivBuf->phyAddr);
            }
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        if (u32Func == MI_SYS_RES_KEY_BIND)
        {
            MI_SYS_ChnPortArg_t *bind = pstResInfo->pPrivateData;

            if (bind)
            {
                MI_SYS_IMPL_ModDev_t *pstSrcModDev = MI_SYS_IMPL_GetModDevInfoById(bind->stSrcChnPort.eModId, bind->stSrcChnPort.u32DevId);
                MI_SYS_IMPL_ModDev_t *pstDstModDev = MI_SYS_IMPL_GetModDevInfoById(bind->stDstChnPort.eModId, bind->stDstChnPort.u32DevId);

                if (pstSrcModDev && pstDstModDev)
                {
                    MI_SYS_IMPL_UnBindChnPort(&bind->stSrcChnPort, &bind->stDstChnPort);
                }
            }
        }
        else if (u32Func == MI_SYS_RES_KEY_INPUT_BUF)
        {
            MI_SYS_IMPL_IdrBufType_e bufType = E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT;

            if (MI_SYS_IMPL_ChnGetBufHandleType(u32Val, pstResInfo->s32Pid, &bufType) == MI_SUCCESS
                && bufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
            {
                MI_SYS_IMPL_ChnInputPortPutBuf(u32Val, NULL, TRUE);
            }
        }
        else if (u32Func == MI_SYS_RES_KEY_USER_PICTURE)
        {
            MI_SYS_IMPL_DisableUserPicture(u32Val);
        }
        else if (u32Func == MI_SYS_RES_KEY_OUTPUT_BUF)
        {
            MI_SYS_IMPL_IdrBufType_e bufType = E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT;

            if (MI_SYS_IMPL_ChnGetBufHandleType(u32Val, pstResInfo->s32Pid, &bufType) == MI_SUCCESS
                && bufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
            {
                MI_SYS_IMPL_ChnOutputPortPutBuf(u32Val);
            }
        }
        else if (u32Func == MI_SYS_RES_KEY_MMA)
        {
            MI_SYS_MmaFree_t *stMmaBuf = pstResInfo->pPrivateData;

            if (stMmaBuf && MI_SYS_MMA_FindAllocationByPa(stMmaBuf->phyAddr))
            {
                MI_SYS_Mma_Free(stMmaBuf->phyAddr);
            }
        }
        else if (u32Func == MI_SYS_RES_KEY_PRIVATE_POOL)
        {
            MI_SYS_GlobalPrivPoolConfig_t *pstPoolConfig = pstResInfo->pPrivateData;

            if (pstPoolConfig)
            {
                pstPoolConfig->bCreate = FALSE;
                MI_SYS_MMA_ConfigPrivatePool(pstPoolConfig, MI_SYS_USER_CALLER);
            }
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        if (u32Func == MI_SYS_RES_KEY_INIT)
        {
            MI_SYS_IMPL_Exit();
        }
    }
    CamOsPrintf("\0015[MI_SYS]Free Resource Process %d, %llx\n", pstResInfo->eProcessLevel, pstResInfo->u64Key);
    MI_COMMON_PROCESS_DelResource(pstResInfo);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IOCTL_FreeResourceEarly(MI_ModuleId_e eModId, MI_COMMON_ProcessKeyType_e eKeyType, void *pPrivData)
{
    MI_SYS_ChnPortArg_t *bind = pPrivData;
    MI_SYS_IMPL_ModDev_t *pstSrcModDev;
    MI_SYS_IMPL_ModDev_t *pstDstModDev;

    if (eKeyType == E_MI_COMMON_RESOURCE_KEY_BIND && bind)
    {
        pstSrcModDev = MI_SYS_IMPL_GetModDevInfoById(bind->stSrcChnPort.eModId, bind->stSrcChnPort.u32DevId);
        pstDstModDev = MI_SYS_IMPL_GetModDevInfoById(bind->stDstChnPort.eModId, bind->stDstChnPort.u32DevId);
        if (pstSrcModDev && pstDstModDev && (bind->stSrcChnPort.eModId == eModId || bind->stDstChnPort.eModId == eModId))
        {
            CamOsPrintf("\0015[MI_SYS]Early Free Resource unbind src(%d-%d-%d-%d) dst(%d-%d-%d-%d)\n", bind->stSrcChnPort.eModId,
                        bind->stSrcChnPort.u32DevId, bind->stSrcChnPort.u32ChnId, bind->stSrcChnPort.u32PortId,
                        bind->stDstChnPort.eModId, bind->stDstChnPort.u32DevId, bind->stDstChnPort.u32ChnId,
                        bind->stDstChnPort.u32PortId);
            return g_miSysInternalApis.mi_sys_UnBindChnPort(&bind->stSrcChnPort, &bind->stDstChnPort);
        }
    }
    return MI_ERR_SYS_FAILED;
}

static void mi_sys_process_init(MI_COMMON_Client_t *client)
{
    CamOsTsemDown(&gp_miSysProcessConnect);
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_PROCESS_RegisterEarlyFreeCb(_MI_SYS_IOCTL_FreeResourceEarly);
    if (MI_SYS_IMPL_Init() == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {
            .eModuleId = E_MI_MODULE_ID_SYS,
            .eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0,
            .u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_INIT, 0),
            .s32Pid = client->pid,
        };

        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    CamOsTsemUp(&gp_miSysProcessConnect);
}

static void mi_sys_process_exit(MI_COMMON_Client_t *client)
{
    CamOsTsemDown(&gp_miSysProcessConnect);
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    Chip_Flush_CacheAllOnAllCPUS();
    MI_COMMON_PROCESS_Exit(E_MI_MODULE_ID_SYS, client->pid, _MI_SYS_IOCTL_FreeResource);
    CamOsTsemUp(&gp_miSysProcessConnect);
    MI_DEVICE_NotifyMiSysExit();
}

MI_MODULE_IOCTL_DEFINE(sys, E_MI_MODULE_ID_SYS, mi_sysApiCallRwsem, g_ioctlTable, mi_sys_process_init, mi_sys_process_exit,
                       _MI_SYS_IOCTL_Insmod, _MI_SYS_IOCTL_Rmmod, _MI_SYS_IOCTL_Resume, _MI_SYS_IOCTL_Suspend,
                       _MI_SYS_IOCTL_ResumeEarly, _MI_SYS_IOCTL_SuspendLate);
