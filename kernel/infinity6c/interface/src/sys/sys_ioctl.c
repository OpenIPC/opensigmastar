#include <linux/init.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "ms_platform.h"

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "../../include/common/mi_common_process.h"
#include "../../include/internal/kernel/mi_common_internal.h"
#include "../../include/internal/kernel/mi_device.h"
#include "mi_sys_datatype.h"
#include "../../../mhal/include/common/mhal_common.h"
#include "../../../mhal/include/common/mhal_cmdq.h"
#include "../../include/sys/mi_sys_internal_rel.h"
#include "../../include/sys/mi_sys_internal.h"
#include "../../../impl/sys/mi_sys_buf_mgr.h"
#include "../../include/sys/mi_sys_proc_fs_internal.h"
#include "../../../impl/sys/mi_sys_inferGraph.h"
#include "../../../impl/sys/mi_sys_modparam.h"
#include "../../../impl/sys/mi_sys_cmdq.h"
#include "../../../impl/sys/mi_sys_frc.h"
#include "../../include/sys/mi_sys_impl.h"
#include "sys_ioctl.h"
#include "../../../impl/sys/mi_sys_mma.h"
#include "../../../impl/sys/mi_sys_dma.h"
#include "../../../impl/sys/mi_sys_vma.h"
#include "../../../impl/sys/mi_sys_mma_heap.h"

#define MI_SYS_CMD_MAX 44

#define MI_SYS_USER_CALLER 0x4d495f53

#define MI_SYS_RES_KEY_INIT          0
#define MI_SYS_RES_KEY_BIND          10
#define MI_SYS_RES_KEY_INPUT_BUF     11
#define MI_SYS_RES_KEY_OUTPUT_BUF    12
#define MI_SYS_RES_KEY_MMA           13
#define MI_SYS_RES_KEY_PRIVATE_POOL  14
#define MI_SYS_RES_KEY_DEV_CHN_HEAP  15

#define MI_SYS_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

#define AUTO_LOCK(env, rwsem)            \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        CamOsRwsemDownWrite(&rwsem);     \
        _env->pstRwsem = &rwsem;         \
        _env->bRwsem   = TRUE;           \
    } while (0)

#define AUTO_READ_LOCK(env, rwsem)            \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        CamOsRwsemDownRead(&rwsem);      \
        _env->pstRwsem = &rwsem;         \
        _env->bRwsem   = FALSE;          \
    } while (0)

CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void);
void number_write(char *pBuf, int nLen, void *pData);
void number_show(CamProcSeqFile_t *m, void *pData);
void debug_write(char *pBuf, int nLen, void *pData);
void debug_show(CamProcSeqFile_t *m, void *pData);
void version_show(CamProcSeqFile_t *m, void *pData);

int             MI_SYS_Poll_CreatePollDev(void);
void            MI_SYS_Poll_DestoryPollDev(void);
void            _MI_SYS_IMPL_file_show(CamProcSeqFile_t *m, void *pData);
void            _MI_SYS_IMPL_FreeLxMem_write(char *pBuf, int nLen, void *pData);
CamProcEntry_t *MI_DEVICE_GetSelfDir_sys(void);

CamOsRwsem_t mi_sysApiCallRwsem;

static MI_S32 MI_SYS_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    AUTO_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_Init();
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;

        memset(&stResInfo, 0, sizeof(stResInfo));
        stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_INIT, 0);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_Exit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(stResInfo));
    AUTO_LOCK(env, mi_sysApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_INIT, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_SYS_IMPL_Exit();
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_BindChnPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SYS_ChnPortArg_t *arg     = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *   pSrcChn = &arg->stSrcChnPort;
    MI_SYS_ChnPort_t *   pDstChn = &arg->stDstChnPort;
    MI_SYS_BindType_e eBindType = arg->stBindAttr.eBindType;

    AUTO_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_BindChnPort(pSrcChn, pDstChn, eBindType, 0);
    if (s32Ret == MI_SUCCESS)
    {
        MI_U8                    u8BindStr[32] = {0};
        MI_U32                   u32BindKey    = 0;
        MI_COMMON_ResourceInfo_t stResInfo;

        memset(&stResInfo, 0, sizeof(stResInfo));
        stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        snprintf((char *)u8BindStr, sizeof(u8BindStr), "%x%x%x%x%x%x%x%x", pSrcChn->eModId, pSrcChn->u32DevId,
                 pSrcChn->u32ChnId, pSrcChn->u32PortId, pDstChn->eModId, pDstChn->u32DevId, pDstChn->u32ChnId,
                 pDstChn->u32PortId);
        u32BindKey              = MI_COMMON_GetResKeyVal(u8BindStr);
        stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_BIND, u32BindKey);
        stResInfo.pPrivateData  = arg;
        stResInfo.u32DataSize   = sizeof(MI_SYS_ChnPortArg_t);
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_BindChnPort2(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SYS_ChnPortArg_t *arg     = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *   pSrcChn = &arg->stSrcChnPort;
    MI_SYS_ChnPort_t *   pDstChn = &arg->stDstChnPort;
    MI_SYS_ChnPortFrcAttr_t *pstFrcAttr = &arg->stFrcAttr;
    MI_SYS_BindType_e        eBindType  = arg->stBindAttr.eBindType;
    MI_U32                   u32BindParam = arg->u32BindParam;
    MI_SYS_ChnPortFrcAttr_t  stFrcAttr;

    memset(&stFrcAttr, 0, sizeof(stFrcAttr));
    AUTO_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_GetInputPortFrc(pDstChn, &stFrcAttr);
    if (pDstChn && stFrcAttr.eStrategy == E_MI_SYS_FRC_STRATEGY_BY_RATIO)
    {
        printk(KERN_NOTICE
               "mod:%d dev:%d chn:%d port:%d has set eStrategy, but it will be covered                 "
               "by E_MI_SYS_FRC_STRATEGY_BY_PERIOD\n",
               pDstChn->eModId, pDstChn->u32DevId, pDstChn->u32ChnId, pDstChn->u32PortId);
    }
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    stFrcAttr.eType           = pstFrcAttr->eType;
    stFrcAttr.eStrategy       = pstFrcAttr->eStrategy;
    stFrcAttr.u32SrcFrameRate = pstFrcAttr->u32SrcFrameRate;
    stFrcAttr.u32DstFrameRate = pstFrcAttr->u32DstFrameRate;
    s32Ret                    = MI_SYS_IMPL_SetInputPortFrc(pDstChn, &stFrcAttr);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    s32Ret = MI_SYS_IMPL_BindChnPort(pSrcChn, pDstChn, eBindType, u32BindParam);
    if (s32Ret == MI_SUCCESS)
    {
        MI_U8                    u8BindStr[32] = {0};
        MI_U32                   u32BindKey    = 0;
        MI_COMMON_ResourceInfo_t stResInfo;

        memset(&stResInfo, 0, sizeof(stResInfo));
        stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        snprintf((char *)u8BindStr, sizeof(u8BindStr), "%x%x%x%x%x%x%x%x", pSrcChn->eModId, pSrcChn->u32DevId,
                 pSrcChn->u32ChnId, pSrcChn->u32PortId, pDstChn->eModId, pDstChn->u32DevId, pDstChn->u32ChnId,
                 pDstChn->u32PortId);
        u32BindKey              = MI_COMMON_GetResKeyVal(u8BindStr);
        stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_BIND, u32BindKey);
        stResInfo.pPrivateData  = arg;
        stResInfo.u32DataSize   = sizeof(MI_SYS_ChnPortArg_t);
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_ReadUuid(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U64 *u64Uuid = (MI_U64 *)ptr;

    return MI_SYS_IMPL_ReadUuid(u64Uuid);
}

static MI_S32 MI_SYS_IOCTL_UnBindChnPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_U8                    u8BindStr[32] = {0};
    MI_U32                   u32BindKey    = 0;
    MI_SYS_ChnPortArg_t *arg     = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *   pSrcChn = &arg->stSrcChnPort;
    MI_SYS_ChnPort_t *   pDstChn = &arg->stDstChnPort;

    memset(&stResInfo, 0, sizeof(stResInfo));
    AUTO_LOCK(env, mi_sysApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    snprintf((char *)u8BindStr, sizeof(u8BindStr), "%x%x%x%x%x%x%x%x", pSrcChn->eModId, pSrcChn->u32DevId,
             pSrcChn->u32ChnId, pSrcChn->u32PortId, pDstChn->eModId, pDstChn->u32DevId, pDstChn->u32ChnId,
             pDstChn->u32PortId);
    u32BindKey              = MI_COMMON_GetResKeyVal(u8BindStr);
    stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_BIND, u32BindKey);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_SYS_IMPL_UnBindChnPort(pSrcChn, pDstChn);
        if (s32Ret != MI_SUCCESS)
        {
            stResInfo.pPrivateData = arg;
            stResInfo.u32DataSize  = sizeof(MI_SYS_ChnPortArg_t);
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_GetBindbyDest(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_ChnPortArg_t *arg     = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *   pSrcChn = &arg->stSrcChnPort;
    MI_SYS_ChnPort_t *   pDstChn = &arg->stDstChnPort;
    MI_SYS_BindType_e *  peBindType = &arg->stBindAttr.eBindType;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_GetBindbyDest(pDstChn, pSrcChn, peBindType);
}

static MI_S32 MI_SYS_IOCTL_GetVersion(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_Version_t *arg = (MI_SYS_Version_t *)ptr;

    return MI_SYS_IMPL_GetVersion(arg);
}

static MI_S32 MI_SYS_IOCTL_GetCurPts(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32  s32Ret = MI_SUCCESS;
    MI_U64 *arg    = (MI_U64 *)ptr;
    MI_U64  u64Pts;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_GetCurPts(&u64Pts);
    *arg   = u64Pts;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_InitPtsBase(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U64 *arg = (MI_U64 *)ptr;

    AUTO_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_InitPtsBase(*arg);
}

static MI_S32 MI_SYS_IOCTL_SyncPts(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U64 *arg = (MI_U64 *)ptr;

    AUTO_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_SyncPts(*arg);
}

static MI_S32 MI_SYS_IOCTL_Mmap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32         s32Ret  = MI_SUCCESS;
    MI_SYS_Mmap_t *arg     = (MI_SYS_Mmap_t *)ptr;
    MI_PHY         phyAddr = arg->phyAddr;
    MI_U32         u32Size = arg->u32Size;
    MI_BOOL        bCache  = arg->bCache;
    void *         pVirtualAddress = NULL;

    if (env->eFrom == E_MI_COMMON_CALL_FROM_API)
    {
        pVirtualAddress = mi_sys_Vmap(phyAddr, u32Size, bCache);
        s32Ret          = pVirtualAddress ? MI_SUCCESS : MI_ERR_SYS_FAILED;
    }
    else
    {
        s32Ret = MI_SYS_Vma_Mmap(phyAddr, u32Size, &pVirtualAddress, bCache);
    }
    arg->pVirtualAddress = pVirtualAddress;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_Munmap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_Munmap_t *arg             = (MI_SYS_Munmap_t *)ptr;
    void *           pVirtualAddress = arg->pVirtualAddress;
    MI_U32           u32Size         = arg->u32Size;

    if (env->eFrom == E_MI_COMMON_CALL_FROM_API)
    {
        mi_sys_UnVmap(pVirtualAddress);
        return MI_SUCCESS;
    }
    return MI_SYS_Vma_Munmap(pVirtualAddress, u32Size);
}

static MI_S32 MI_SYS_IOCTL_Va2Pa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32          s32Ret          = MI_SUCCESS;
    MI_SYS_VA2PA_t *arg             = (MI_SYS_VA2PA_t *)ptr;
    void *          pVirtualAddress = arg->pVirtualAddress;
    MI_PHY          phyAddr;

    s32Ret       = MI_SYS_IMPL_Va2Pa(pVirtualAddress, &phyAddr);
    arg->phyAddr = phyAddr;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_SetReg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_SetReg_t *arg        = (MI_SYS_SetReg_t *)ptr;
    MI_U32           u32RegAddr = arg->u32RegAddr;
    MI_U16           u16Value   = arg->u16Value;
    MI_U16           u16Mask    = arg->u16Mask;

    return MI_SYS_IMPL_SetReg(u32RegAddr, u16Value, u16Mask);
}

static MI_S32 MI_SYS_IOCTL_GetReg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32           s32Ret     = MI_SUCCESS;
    MI_SYS_GetReg_t *arg        = (MI_SYS_GetReg_t *)ptr;
    MI_U32           u32RegAddr = arg->u32RegAddr;
    MI_U16           u16Value   = 0;

    s32Ret        = MI_SYS_IMPL_GetReg(u32RegAddr, &u16Value);
    arg->u16Value = u16Value;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_SetChnMMAConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_SetChnPortMMAConf_t *arg             = (MI_SYS_SetChnPortMMAConf_t *)ptr;
    MI_U8 *                     pu8MMAHeapName = arg->u8MMAHeapName;

    arg->u8MMAHeapName[sizeof(arg->u8MMAHeapName) - 1] = '\0';
    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_SetChnMMAConf(arg->eModId, arg->u32DevId, arg->u32ChnId, pu8MMAHeapName);
}

static MI_S32 MI_SYS_IOCTL_GetChnMMAConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                      s32Ret     = MI_SUCCESS;
    MI_SYS_GetChnPortMMAConf_t *arg        = (MI_SYS_GetChnPortMMAConf_t *)ptr;
    MI_U32                      u32Length  = arg->u32Length;
    MI_U8                       u8Data[64] = {0};

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    u32Length = min_t(MI_U32, u32Length, sizeof(u8Data));
    s32Ret    = MI_SYS_IMPL_GetChnMMAConf(arg->eModId, arg->u32DevId, arg->u32ChnId, u8Data, u32Length);
    memcpy(arg->u8Data, u8Data, u32Length);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_ChnInputPortGetBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                       s32Ret     = MI_SUCCESS;
    MI_SYS_ChnInputPortGetBuf_t *arg        = (MI_SYS_ChnInputPortGetBuf_t *)ptr;
    MI_SYS_ChnPort_t *           pstChnPort = &arg->stChnPort;
    MI_SYS_BufConf_t *           pstBufConf = &arg->stBufConf;
    MI_SYS_BufInfo_t             stBufInfo;
    MI_SYS_BUF_HANDLE            bufHandle = 0;

    memset(&stBufInfo, 0, sizeof(stBufInfo));
    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_ChnInputPortGetBuf(pstChnPort, pstBufConf, &stBufInfo, &bufHandle, arg->s32TimeOutMs,
                                            arg->u32ExtraFlags);
    memcpy(&arg->stBufInfo, &stBufInfo, sizeof(MI_SYS_BufInfo_t));
    arg->BufHandle = bufHandle;
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;

        memset(&stResInfo, 0, sizeof(stResInfo));
        stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_INPUT_BUF, bufHandle);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_ChnInputPortPutBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                       s32Ret     = MI_SUCCESS;
    MI_SYS_ChnInputPortPutBuf_t *arg        = (MI_SYS_ChnInputPortPutBuf_t *)ptr;
    MI_SYS_BUF_HANDLE            bufHandle  = arg->BufHandle;
    MI_SYS_BufInfo_t *           pstBufInfo = &arg->stBufInfo;
    MI_BOOL                      bDropBuf   = arg->bDropBuf;
    MI_COMMON_ResourceInfo_t     stResInfo;

    memset(&stResInfo, 0, sizeof(stResInfo));
    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_INPUT_BUF, bufHandle);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        MI_SYS_IDR_BUF_TYPE_e bufType = E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT;

        s32Ret = MI_SYS_IMPL_ChnGetBufHandleType(bufHandle, stResInfo.s32Pid, &bufType);
        if (s32Ret == MI_SUCCESS && bufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
        {
            s32Ret = MI_SYS_IMPL_ChnInputPortPutBuf(bufHandle, pstBufInfo, bDropBuf);
            if (s32Ret != MI_SUCCESS)
            {
                MI_COMMON_AddResource(&stResInfo);
            }
        }
    }
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_ChnOutputPortGetBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                        s32Ret     = MI_SUCCESS;
    MI_SYS_ChnOutputPortGetBuf_t *arg        = (MI_SYS_ChnOutputPortGetBuf_t *)ptr;
    MI_SYS_ChnPort_t *            pstChnPort = &arg->stChnPort;
    MI_SYS_BufInfo_t              stBufInfo;
    MI_SYS_BUF_HANDLE             bufHandle = 0;

    memcpy(&stBufInfo, &arg->stBufInfo, sizeof(MI_SYS_BufInfo_t));
    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_ChnOutputPortGetBuf(pstChnPort, &stBufInfo, &bufHandle, arg->u32ExtraFlags);
    memcpy(&arg->stBufInfo, &stBufInfo, sizeof(MI_SYS_BufInfo_t));
    arg->BufHandle = bufHandle;
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;

        memset(&stResInfo, 0, sizeof(stResInfo));
        stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_OUTPUT_BUF, bufHandle);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_ChnOutputPortPutBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_SYS_BUF_HANDLE *      arg    = (MI_SYS_BUF_HANDLE *)ptr;
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(stResInfo));
    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_OUTPUT_BUF, *arg);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        MI_SYS_IDR_BUF_TYPE_e bufType = E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT;

        s32Ret = MI_SYS_IMPL_ChnGetBufHandleType(*arg, stResInfo.s32Pid, &bufType);
        if (s32Ret == MI_SUCCESS && bufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
        {
            s32Ret = MI_SYS_IMPL_ChnOutputPortPutBuf(*arg);
            if (s32Ret != MI_SUCCESS)
            {
                MI_COMMON_AddResource(&stResInfo);
            }
        }
    }
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_SetChnOutputPortDepth(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_SetChnOutputPortDepth_t *arg               = (MI_SYS_SetChnOutputPortDepth_t *)ptr;
    MI_SYS_ChnPort_t *              pstChnPort        = &arg->stChnPort;
    MI_U32                          u32UserFrameDepth = arg->u32UserFrameDepth;
    MI_U32                          u32BufQueueDepth  = arg->u32BufQueueDepth;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_SetChnOutputPortDepth(pstChnPort, u32UserFrameDepth, u32BufQueueDepth);
}

static MI_S32 MI_SYS_IOCTL_GetChnOutputPortDepth(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                          s32Ret            = MI_SUCCESS;
    MI_SYS_GetChnOutputPortDepth_t *arg               = (MI_SYS_GetChnOutputPortDepth_t *)ptr;
    MI_SYS_ChnPort_t *              pstChnPort        = &arg->stChnPort;
    MI_U32                          u32UserFrameDepth = 0;
    MI_U32                          u32BufQueueDepth  = 0;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret                 = MI_SYS_IMPL_GetChnOutputPortDepth(pstChnPort, &u32UserFrameDepth, &u32BufQueueDepth);
    arg->u32UserFrameDepth = u32UserFrameDepth;
    arg->u32BufQueueDepth  = u32BufQueueDepth;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_ChnPortInjectBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_ChnPortInjectBuf_t *arg        = (MI_SYS_ChnPortInjectBuf_t *)ptr;
    MI_SYS_ChnPort_t *         pstChnPort = &arg->stChnPort;
    MI_SYS_BUF_HANDLE          hBufHandle = arg->BufHandle;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_InjectBuf(hBufHandle, pstChnPort);
}

static MI_S32 MI_SYS_IOCTL_MmaAlloc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32              s32Ret      = MI_SUCCESS;
    MI_SYS_Mma_Alloc_t *pstMmaAlloc = (MI_SYS_Mma_Alloc_t *)ptr;

    pstMmaAlloc->szMMAHeapName[sizeof(pstMmaAlloc->szMMAHeapName) - 1] = '\0';
    pstMmaAlloc->szBufName = "app-mmaAlloc";
    s32Ret = MI_SYS_Mma_AllocByChn((MI_U8 *)pstMmaAlloc->szMMAHeapName, (MI_U8 *)pstMmaAlloc->szBufName, pstMmaAlloc->blkSize,
                                   &pstMmaAlloc->pu64PhyAddr, NULL, MI_SYS_USER_CALLER);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;
        MI_SYS_Mma_Free_t        stMmaBuf;
        MI_U8                    u8BufStr[32] = {0};
        MI_U32                   u32BufKey    = 0;

        memset(&stResInfo, 0, sizeof(stResInfo));
        stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        snprintf((char *)u8BufStr, sizeof(u8BufStr), "%llx", pstMmaAlloc->pu64PhyAddr);
        u32BufKey               = CamOsStrtoul((char *)u8BufStr, NULL, 16);
        stMmaBuf.phyAddr        = pstMmaAlloc->pu64PhyAddr;
        stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_MMA, u32BufKey);
        stResInfo.pPrivateData  = &stMmaBuf;
        stResInfo.u32DataSize   = sizeof(MI_SYS_Mma_Free_t);
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_MmaFree(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_U8                    u8BufStr[32] = {0};
    MI_U32                   u32BufKey    = 0;
    MI_SYS_Mma_Free_t *      pstMmaFree   = (MI_SYS_Mma_Free_t *)ptr;

    memset(&stResInfo, 0, sizeof(stResInfo));
    stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    snprintf((char *)u8BufStr, sizeof(u8BufStr), "%llx", pstMmaFree->phyAddr);
    u32BufKey               = CamOsStrtoul((char *)u8BufStr, NULL, 16);
    stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_MMA, u32BufKey);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_SYS_Mma_Free(pstMmaFree->phyAddr);
        if (s32Ret != MI_SUCCESS)
        {
            stResInfo.pPrivateData = pstMmaFree;
            stResInfo.u32DataSize  = sizeof(MI_SYS_Mma_Free_t);
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_FlushInvCache(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_FlushInvCache_t *pstFlushInvCache = (MI_SYS_FlushInvCache_t *)ptr;

    return MI_SYS_Vma_FlushInvCache(pstFlushInvCache->pVirtualAddress, pstFlushInvCache->length);
}

static MI_S32 MI_SYS_IOCTL_GetPollPrivatePoll(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                s32Ret     = MI_SUCCESS;
    MI_SYS_GetPollData_t *arg        = (MI_SYS_GetPollData_t *)ptr;
    MI_SYS_ChnPort_t *    pstChnPort = &arg->stChnPort;
    void *                pPrivateData = NULL;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret            = MI_SYS_IMPL_GetPollData(pstChnPort, &pPrivateData);
    arg->pPrivateData = pPrivateData;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_PutPollPrivatePoll(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 *s32Fd = (MI_S32 *)ptr;

    AUTO_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_PutPollData(*s32Fd);
}

static MI_S32 MI_SYS_IOCTL_GetFdFromChnPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32              s32Ret     = MI_SUCCESS;
    MI_SYS_ChnPortFd_t *arg        = (MI_SYS_ChnPortFd_t *)ptr;
    MI_SYS_ChnPort_t *  pstChnPort = &arg->stChnPort;
    MI_S32              s32Fd = -1;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret     = MI_SYS_IMPL_GetFdFromChnPort(pstChnPort, &s32Fd);
    arg->s32Fd = s32Fd;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_SetFdToChnPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_ChnPortFd_t *arg        = (MI_SYS_ChnPortFd_t *)ptr;
    MI_SYS_ChnPort_t *  pstChnPort = &arg->stChnPort;
    MI_S32              s32Fd      = arg->s32Fd;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_SetFdToChnPort(pstChnPort, s32Fd);
}

static MI_S32 MI_SYS_IOCTL_ConfigPrivateMMAHeap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                        s32Ret = MI_SUCCESS;
    MI_SYS_GlobalPrivPoolConfig_t stGlobalPrivPoolConfig;
    MI_SYS_ConfigPrivateHeap_t *  pstGlobalPrivPoolConf = (MI_SYS_ConfigPrivateHeap_t *)ptr;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    pstGlobalPrivPoolConf->u8MMAHeapName[sizeof(pstGlobalPrivPoolConf->u8MMAHeapName) - 1] = '\0';
    memset(&stGlobalPrivPoolConfig, 0, sizeof(stGlobalPrivPoolConfig));
    stGlobalPrivPoolConfig.bCreate     = pstGlobalPrivPoolConf->bCreate;
    stGlobalPrivPoolConfig.eConfigType = pstGlobalPrivPoolConf->eInsidePrivatePoolType;
    if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_VPE_TO_VENC_PRIVATE_RING_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stPreVpe2VencRingPrivPoolConfig.u32VencInputRingPoolStaticSize = pstGlobalPrivPoolConf->u32PrivateHeapSize;
        snprintf((char *)stGlobalPrivPoolConfig.uConfig.stPreVpe2VencRingPrivPoolConfig.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%s",
                 pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    else if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_PER_CHN_PRIVATE_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.eModule = pstGlobalPrivPoolConf->eModule;
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u32Devid = pstGlobalPrivPoolConf->u32DevId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u32Channel = pstGlobalPrivPoolConf->u32ChnId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize = pstGlobalPrivPoolConf->u32PrivateHeapSize;
        snprintf((char *)stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%s",
                 pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    else if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_PER_DEV_PRIVATE_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.eModule = pstGlobalPrivPoolConf->eModule;
        stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.u32Devid = pstGlobalPrivPoolConf->u32DevId;
        stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize = pstGlobalPrivPoolConf->u32PrivateHeapSize;
        snprintf((char *)stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%s",
                 pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    else if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.eModule = pstGlobalPrivPoolConf->eModule;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32Devid = pstGlobalPrivPoolConf->u32DevId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32Channel = pstGlobalPrivPoolConf->u32ChnId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32Port = pstGlobalPrivPoolConf->u32Port;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32PrivateHeapSize = pstGlobalPrivPoolConf->u32PrivateHeapSize;
        snprintf((char *)stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%s",
                 pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    else if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_PER_DEV_PRIVATE_RING_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stpreDevPrivRingPoolConfig.eModule = pstGlobalPrivPoolConf->eModule;
        stGlobalPrivPoolConfig.uConfig.stpreDevPrivRingPoolConfig.u32Devid = pstGlobalPrivPoolConf->u32DevId;
        stGlobalPrivPoolConfig.uConfig.stpreDevPrivRingPoolConfig.u16MaxWidth = pstGlobalPrivPoolConf->u16MaxWidth;
        stGlobalPrivPoolConfig.uConfig.stpreDevPrivRingPoolConfig.u16MaxHeight = pstGlobalPrivPoolConf->u16MaxHeight;
        stGlobalPrivPoolConfig.uConfig.stpreDevPrivRingPoolConfig.u16RingLine = pstGlobalPrivPoolConf->u16RingLine;
        snprintf((char *)stGlobalPrivPoolConfig.uConfig.stpreDevPrivRingPoolConfig.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%s",
                 pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    s32Ret = MI_SYS_Mma_ConfigPrivatePool(&stGlobalPrivPoolConfig, MI_SYS_USER_CALLER);
    if (stGlobalPrivPoolConfig.bCreate == TRUE)
    {
        if (s32Ret == MI_SUCCESS)
        {
            MI_COMMON_ResourceInfo_t stResInfo;
            MI_U8                    u8BufStr[32] = {0};
            MI_U32                   u32BufKey    = 0;

            memset(&stResInfo, 0, sizeof(stResInfo));
            stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
            stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
            stResInfo.s32Pid        = env->pstClient->pid;
            snprintf((char *)u8BufStr, sizeof(u8BufStr), "%x%x%x%x%x%x", pstGlobalPrivPoolConf->eInsidePrivatePoolType,
                     pstGlobalPrivPoolConf->eModule, pstGlobalPrivPoolConf->u32DevId, pstGlobalPrivPoolConf->u32ChnId,
                     pstGlobalPrivPoolConf->u32Port, pstGlobalPrivPoolConf->u32PrivateHeapSize);
            u32BufKey               = MI_COMMON_GetResKeyVal(u8BufStr);
            stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_PRIVATE_POOL, u32BufKey);
            stResInfo.pPrivateData  = &stGlobalPrivPoolConfig;
            stResInfo.u32DataSize   = sizeof(MI_SYS_GlobalPrivPoolConfig_t);
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    else if (stGlobalPrivPoolConfig.bCreate == FALSE)
    {
        if (s32Ret == MI_SUCCESS)
        {
            MI_COMMON_ResourceInfo_t stResInfo;
            MI_U8                    u8BufStr[32] = {0};
            MI_U32                   u32BufKey    = 0;

            memset(&stResInfo, 0, sizeof(stResInfo));
            stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
            stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
            stResInfo.s32Pid        = env->pstClient->pid;
            snprintf((char *)u8BufStr, sizeof(u8BufStr), "%x%x%x%x%x%x", pstGlobalPrivPoolConf->eInsidePrivatePoolType,
                     pstGlobalPrivPoolConf->eModule, pstGlobalPrivPoolConf->u32DevId, pstGlobalPrivPoolConf->u32ChnId,
                     pstGlobalPrivPoolConf->u32Port, pstGlobalPrivPoolConf->u32PrivateHeapSize);
            u32BufKey               = MI_COMMON_GetResKeyVal(u8BufStr);
            stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_PRIVATE_POOL, u32BufKey);
            stResInfo.pPrivateData  = NULL;
            stResInfo.u32DataSize   = 0;
            MI_COMMON_DelResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_MemsetPa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_MemsetPaPara_t *pstMemsetPaPara = (MI_SYS_MemsetPaPara_t *)ptr;
    MI_PHY                 phyPa           = pstMemsetPaPara->phyPa;
    MI_U32                 u32Val          = pstMemsetPaPara->u32Val;
    MI_U32                 u32Lenth        = pstMemsetPaPara->u32Lenth;

    return MI_SYS_Dma_MemsetPa(phyPa, u32Val, u32Lenth);
}

static MI_S32 MI_SYS_IOCTL_MemcpyPa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_MemcpyPaPara_t *pstMemcpyPaPara = (MI_SYS_MemcpyPaPara_t *)ptr;
    MI_PHY                 phyDst          = pstMemcpyPaPara->phyDst;
    MI_PHY                 phySrc          = pstMemcpyPaPara->phySrc;
    MI_U32                 u32Lenth        = pstMemcpyPaPara->u32Lenth;

    return MI_SYS_Dma_MemcpyPa(phyDst, phySrc, u32Lenth);
}

static MI_S32 MI_SYS_IOCTL_BufFillPa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_BufFillPaPara_t *pstBufFillPaPara = (MI_SYS_BufFillPaPara_t *)ptr;
    MI_SYS_FrameData_t *    pstBuf           = &pstBufFillPaPara->stBuf;
    MI_U32                  u32Val           = pstBufFillPaPara->u32Val;
    MI_SYS_WindowRect_t *   pstRect          = &pstBufFillPaPara->stRect;

    return MI_SYS_Dma_BufFillPa(pstBuf, u32Val, pstRect);
}

static MI_S32 MI_SYS_IOCTL_BufBlitPa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_BufBlitPaPara_t *pstBufBlitPaPara = (MI_SYS_BufBlitPaPara_t *)ptr;
    MI_SYS_FrameData_t *    pstDstBuf        = &pstBufBlitPaPara->stDstBuf;
    MI_SYS_WindowRect_t *   pstDstRect       = &pstBufBlitPaPara->stDstRect;
    MI_SYS_FrameData_t *    pstSrcBuf        = &pstBufBlitPaPara->stSrcBuf;
    MI_SYS_WindowRect_t *   pstSrcRect       = &pstBufBlitPaPara->stSrcRect;

    return MI_SYS_Dma_BufBlitPa(pstDstBuf, pstDstRect, pstSrcBuf, pstSrcRect);
}

static MI_S32 MI_SYS_IOCTL_PrivateDevChnHeapAlloc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                           s32Ret           = MI_SUCCESS;
    MI_SYS_PrivateDevChnHeapAlloc_t *pstPrivHeapAlloc = (MI_SYS_PrivateDevChnHeapAlloc_t *)ptr;
    char *                           strtoken         = NULL;
    MI_U8 *                          pu8MmaName       = NULL;
    MI_U8                            u8MmaName[32];
    MI_SYS_AllocInfo_t               stAllocInfo;

    if (pstPrivHeapAlloc->pu8MmaName)
    {
        if (strncpy_from_user((char *)u8MmaName, (const char __user *)pstPrivHeapAlloc->pu8MmaName, sizeof(u8MmaName)) < 0)
        {
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        u8MmaName[sizeof(u8MmaName) - 1] = '\0';
        pu8MmaName                       = u8MmaName;
    }
    pstPrivHeapAlloc->pu8BufName[sizeof(pstPrivHeapAlloc->pu8BufName) - 1] = '\0';
    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    strtoken = strchr((char *)pstPrivHeapAlloc->pu8BufName, '#');
    if (strtoken && strtoken != (char *)&pstPrivHeapAlloc->pu8BufName[sizeof(pstPrivHeapAlloc->pu8BufName)])
    {
        pu8MmaName = (MI_U8 *)strtoken + 1;
        *strtoken  = '\0';
    }
    stAllocInfo.bTail    = pstPrivHeapAlloc->bTailAlloc;
    stAllocInfo.u32Align = 64;
    s32Ret = MI_SYS_Mma_PrivateDevChnHeapAlloc2(pstPrivHeapAlloc->eModule, pstPrivHeapAlloc->u32DevId,
                                                pstPrivHeapAlloc->s32ChnId, pu8MmaName,
                                                pstPrivHeapAlloc->pu8BufName, pstPrivHeapAlloc->u32BlkSize,
                                                &pstPrivHeapAlloc->phyAddr, &stAllocInfo);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t       stResInfo;
        MI_U8                          u8BufStr[32] = {0};
        MI_U32                         u32BufKey    = 0;
        MI_SYS_PrivateDevChnHeapFree_t stPrivBuf;

        memset(&stResInfo, 0, sizeof(stResInfo));
        stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid        = env->pstClient->pid;
        snprintf((char *)u8BufStr, sizeof(u8BufStr), "%x%x%x%llx", pstPrivHeapAlloc->eModule, pstPrivHeapAlloc->u32DevId,
                 pstPrivHeapAlloc->s32ChnId, pstPrivHeapAlloc->phyAddr);
        u32BufKey               = MI_COMMON_GetResKeyVal(u8BufStr);
        stPrivBuf.eModule       = pstPrivHeapAlloc->eModule;
        stPrivBuf.u32DevId      = pstPrivHeapAlloc->u32DevId;
        stPrivBuf.s32ChnId      = pstPrivHeapAlloc->s32ChnId;
        stPrivBuf.phyAddr       = pstPrivHeapAlloc->phyAddr;
        stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_DEV_CHN_HEAP, u32BufKey);
        stResInfo.pPrivateData  = &stPrivBuf;
        stResInfo.u32DataSize   = sizeof(MI_SYS_PrivateDevChnHeapFree_t);
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_PrivateDevChnHeapFree(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                          s32Ret          = MI_SUCCESS;
    MI_SYS_PrivateDevChnHeapFree_t *pstPrivHeapFree = (MI_SYS_PrivateDevChnHeapFree_t *)ptr;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_Mma_PrivateDevChnHeapFree2(pstPrivHeapFree->eModule, pstPrivHeapFree->u32DevId,
                                               pstPrivHeapFree->s32ChnId, pstPrivHeapFree->phyAddr);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;
        MI_U8                    u8BufStr[32] = {0};
        MI_U32                   u32BufKey    = 0;

        memset(&stResInfo, 0, sizeof(stResInfo));
        stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid        = env->pstClient->pid;
        snprintf((char *)u8BufStr, sizeof(u8BufStr), "%x%x%x%llx", pstPrivHeapFree->eModule, pstPrivHeapFree->u32DevId,
                 pstPrivHeapFree->s32ChnId, pstPrivHeapFree->phyAddr);
        u32BufKey               = MI_COMMON_GetResKeyVal(u8BufStr);
        stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_DEV_CHN_HEAP, u32BufKey);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_DelResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_EnableChnOuputPortLowLatency(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_ChnOutputPortLowLatency_t *pstChnOutputPortLowLatency = (MI_SYS_ChnOutputPortLowLatency_t *)ptr;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_EnableChnOutputPortLowLatency(&pstChnOutputPortLowLatency->stChnPort, pstChnOutputPortLowLatency->bEnable,
                                                     pstChnOutputPortLowLatency->u32Param);
}

static MI_S32 MI_SYS_IOCTL_ChnDupBufHandle(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                    s32Ret             = MI_SUCCESS;
    MI_SYS_ChnDupBufHandle_t *pstChnDupBufHandle = (MI_SYS_ChnDupBufHandle_t *)ptr;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_ChnDupBufHandle(pstChnDupBufHandle->srcBufHandle, &pstChnDupBufHandle->dupTargetBufHandle);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;
        MI_SYS_IDR_BUF_TYPE_e    eBufType = E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT;

        memset(&stResInfo, 0, sizeof(stResInfo));
        stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        MI_SYS_IMPL_ChnGetBufHandleType(pstChnDupBufHandle->srcBufHandle, stResInfo.s32Pid, &eBufType);
        switch (eBufType)
        {
            case E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT:
                stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_INPUT_BUF, pstChnDupBufHandle->dupTargetBufHandle);
                break;
            case E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT:
                stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_OUTPUT_BUF, pstChnDupBufHandle->dupTargetBufHandle);
                break;
            case E_MI_SYS_IDR_BUF_TYPE_USER_MMA_ALLOC:
                stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_MMA, pstChnDupBufHandle->dupTargetBufHandle);
                break;
            case E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC:
                stResInfo.u64Key = MI_SYS_RES_KEY(MI_SYS_RES_KEY_DEV_CHN_HEAP, pstChnDupBufHandle->dupTargetBufHandle);
                break;
            default:
                return s32Ret;
        }
        stResInfo.pPrivateData = NULL;
        stResInfo.u32DataSize  = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_SetChnOutputPortUserFrc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_ChnPortArg_t *    arg        = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *       pstChnPort = &arg->stDstChnPort;
    MI_SYS_ChnPortFrcAttr_t *pstFrcAttr = &arg->stFrcAttr;

    AUTO_READ_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_SetChnOutputPortUserFrc(pstChnPort, pstFrcAttr);
}

static MI_S32 MI_SYS_IOCTL_SetOutputPortBufExtConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_SetOutputPortBufExtConf_t *arg             = (MI_SYS_SetOutputPortBufExtConf_t *)ptr;
    MI_SYS_ChnPort_t *                pstChnPort      = &arg->stDstChnPort;
    MI_SYS_FrameBufExtraConfig_t *    pstBufExtraConf = &arg->pstBufExtraConf;

    AUTO_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_UserSetChnOutPortBufExtConf(pstChnPort, pstBufExtraConf);
}

static MI_S32 MI_SYS_IOCTL_SetInputPortFrc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_ChnPortArg_t *    arg        = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *       pstChnPort = &arg->stDstChnPort;
    MI_SYS_ChnPortFrcAttr_t *pstFrcAttr = &arg->stFrcAttr;

    AUTO_LOCK(env, mi_sysApiCallRwsem);
    return MI_SYS_IMPL_SetInputPortFrc(pstChnPort, pstFrcAttr);
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[MI_SYS_CMD_MAX] = {
    [0]  = MI_SYS_IOCTL_Init,
    [1]  = MI_SYS_IOCTL_Exit,
    [2]  = MI_SYS_IOCTL_BindChnPort,
    [3]  = MI_SYS_IOCTL_BindChnPort2,
    [4]  = MI_SYS_IOCTL_UnBindChnPort,
    [5]  = MI_SYS_IOCTL_GetBindbyDest,
    [6]  = MI_SYS_IOCTL_GetVersion,
    [7]  = MI_SYS_IOCTL_GetCurPts,
    [8]  = MI_SYS_IOCTL_InitPtsBase,
    [9]  = MI_SYS_IOCTL_SyncPts,
    [10] = MI_SYS_IOCTL_Mmap,
    [11] = MI_SYS_IOCTL_Munmap,
    [12] = MI_SYS_IOCTL_Va2Pa,
    [13] = MI_SYS_IOCTL_SetReg,
    [14] = MI_SYS_IOCTL_GetReg,
    [15] = MI_SYS_IOCTL_SetChnMMAConf,
    [16] = MI_SYS_IOCTL_GetChnMMAConf,
    [17] = MI_SYS_IOCTL_ChnInputPortGetBuf,
    [18] = MI_SYS_IOCTL_ChnInputPortPutBuf,
    [19] = MI_SYS_IOCTL_ChnOutputPortGetBuf,
    [20] = MI_SYS_IOCTL_ChnOutputPortPutBuf,
    [21] = MI_SYS_IOCTL_SetChnOutputPortDepth,
    [22] = MI_SYS_IOCTL_GetChnOutputPortDepth,
    [23] = MI_SYS_IOCTL_GetPollPrivatePoll,
    [24] = MI_SYS_IOCTL_PutPollPrivatePoll,
    [25] = MI_SYS_IOCTL_GetFdFromChnPort,
    [26] = MI_SYS_IOCTL_SetFdToChnPort,
    [27] = MI_SYS_IOCTL_ChnPortInjectBuf,
    [28] = MI_SYS_IOCTL_MmaAlloc,
    [29] = MI_SYS_IOCTL_MmaFree,
    [30] = MI_SYS_IOCTL_FlushInvCache,
    [31] = MI_SYS_IOCTL_ReadUuid,
    [32] = MI_SYS_IOCTL_ConfigPrivateMMAHeap,
    [33] = MI_SYS_IOCTL_MemsetPa,
    [34] = MI_SYS_IOCTL_MemcpyPa,
    [35] = MI_SYS_IOCTL_BufFillPa,
    [36] = MI_SYS_IOCTL_BufBlitPa,
    [37] = MI_SYS_IOCTL_PrivateDevChnHeapAlloc,
    [38] = MI_SYS_IOCTL_PrivateDevChnHeapFree,
    [39] = MI_SYS_IOCTL_EnableChnOuputPortLowLatency,
    [40] = MI_SYS_IOCTL_ChnDupBufHandle,
    [41] = MI_SYS_IOCTL_SetChnOutputPortUserFrc,
    [42] = MI_SYS_IOCTL_SetOutputPortBufExtConf,
    [43] = MI_SYS_IOCTL_SetInputPortFrc,
};

static CamProcEntry_t *gp_mmaHeapCtrlFile;
static char            g_mmaHeapFile[256];
static CamOsTsem_t     g_miSysProcessConnect;

static int mi_sys_resume(void)
{
    CamOsPrintf("mi_sys_resume\n");
    MI_SYS_IMPL_Resume();
    return 0;
}

static int mi_sys_suspend(void)
{
    MI_SYS_IMPL_Suspend();
    return 0;
}

static void mi_sys_insmod(const char *name)
{
    CamOsPrintf("module [%s] init Jun 18 2024 15:25:30\n", name);
    CamOsTsemInit(&g_miSysProcessConnect, 1);
    MI_SYS_Poll_CreatePollDev();
    MI_SYS_IMPL_Init();
    gp_mmaHeapCtrlFile = CamProcCreate("reserve_2_free", MI_DEVICE_GetSelfDir_sys(), _MI_SYS_IMPL_file_show,
                                       _MI_SYS_IMPL_FreeLxMem_write, g_mmaHeapFile);
}

static void mi_sys_rmmod(const char *name)
{
    CamProcRemoveEntry("reserve_2_free", MI_DEVICE_GetSelfDir_sys());
    MI_SYS_IMPL_Exit();
    MI_SYS_Poll_DestoryPollDev();
    CamOsTsemDeinit(&g_miSysProcessConnect);
}

static inline MI_S32 mi_sys_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    if (pstResInfo->eModuleId != E_MI_MODULE_ID_SYS)
    {
        return -1;
    }

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_2)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_SYS_RES_KEY_DEV_CHN_HEAP && pstResInfo->pPrivateData)
        {
            MI_SYS_PrivateDevChnHeapFree_t *pstPrivHeapFree = (MI_SYS_PrivateDevChnHeapFree_t *)pstResInfo->pPrivateData;
            MI_SYS_ModDev_t *               pstModDev       = NULL;

            pstModDev = _MI_SYS_IMPL_GetModDevInfoById(pstPrivHeapFree->eModule, pstPrivHeapFree->u32DevId);
            if (pstModDev && pstPrivHeapFree->s32ChnId != -1)
            {
                MI_SYS_Mma_PrivateDevChnHeapFree2(pstPrivHeapFree->eModule, pstPrivHeapFree->u32DevId,
                                                  pstPrivHeapFree->s32ChnId, pstPrivHeapFree->phyAddr);
            }
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_SYS_RES_KEY_BIND)
        {
            if (pstResInfo->pPrivateData)
            {
                MI_SYS_ChnPortArg_t *arg          = (MI_SYS_ChnPortArg_t *)pstResInfo->pPrivateData;
                MI_SYS_ChnPort_t *   pSrcChn      = &arg->stSrcChnPort;
                MI_SYS_ChnPort_t *   pDstChn      = &arg->stDstChnPort;
                MI_SYS_ModDev_t *    pstSrcModDev = _MI_SYS_IMPL_GetModDevInfoById(pSrcChn->eModId, pSrcChn->u32DevId);
                MI_SYS_ModDev_t *    pstDstModDev = _MI_SYS_IMPL_GetModDevInfoById(pDstChn->eModId, pDstChn->u32DevId);

                if (pstSrcModDev && pstDstModDev)
                {
                    MI_SYS_IMPL_UnBindChnPort(pSrcChn, pDstChn);
                }
            }
        }
        else if ((MI_U32)pstResInfo->u64Key == MI_SYS_RES_KEY_INPUT_BUF)
        {
            MI_S32                s32Ret    = MI_SUCCESS;
            MI_SYS_BUF_HANDLE     bufHandle = (MI_SYS_BUF_HANDLE)(pstResInfo->u64Key >> 32);
            MI_SYS_IDR_BUF_TYPE_e bufType   = E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT;

            s32Ret = MI_SYS_IMPL_ChnGetBufHandleType(bufHandle, pstResInfo->s32Pid, &bufType);
            if (s32Ret == MI_SUCCESS && bufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
            {
                MI_SYS_IMPL_ChnInputPortPutBuf(bufHandle, NULL, TRUE);
            }
        }
        else if ((MI_U32)pstResInfo->u64Key == MI_SYS_RES_KEY_OUTPUT_BUF)
        {
            MI_S32                s32Ret    = MI_SUCCESS;
            MI_SYS_BUF_HANDLE     bufHandle = (MI_SYS_BUF_HANDLE)(pstResInfo->u64Key >> 32);
            MI_SYS_IDR_BUF_TYPE_e bufType   = E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT;

            s32Ret = MI_SYS_IMPL_ChnGetBufHandleType(bufHandle, pstResInfo->s32Pid, &bufType);
            if (s32Ret == MI_SUCCESS && bufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
            {
                MI_SYS_IMPL_ChnOutputPortPutBuf(bufHandle);
            }
        }
        else if ((MI_U32)pstResInfo->u64Key == MI_SYS_RES_KEY_MMA)
        {
            if (pstResInfo->pPrivateData)
            {
                MI_SYS_Mma_Free_t *pstMmaFree = (MI_SYS_Mma_Free_t *)pstResInfo->pPrivateData;

                if (MI_SYS_Mma_FindAllocationByPa(pstMmaFree->phyAddr))
                {
                    MI_SYS_Mma_Free(pstMmaFree->phyAddr);
                }
            }
        }
        else if ((MI_U32)pstResInfo->u64Key == MI_SYS_RES_KEY_PRIVATE_POOL)
        {
            if (pstResInfo->pPrivateData)
            {
                MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConfig =
                    (MI_SYS_GlobalPrivPoolConfig_t *)pstResInfo->pPrivateData;

                pstGlobalPrivPoolConfig->bCreate = FALSE;
                MI_SYS_Mma_ConfigPrivatePool(pstGlobalPrivPoolConfig, MI_SYS_USER_CALLER);
            }
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_SYS_RES_KEY_INIT)
        {
            MI_SYS_IMPL_Exit();
        }
    }

    printk(KERN_NOTICE "[MI_SYS]Free Resource Process %d, %llx\n", pstResInfo->eProcessLevel, pstResInfo->u64Key);
    MI_COMMON_DelResource(pstResInfo);
    return MI_SUCCESS;
}

static void mi_sys_process_init(MI_COMMON_Client_t *client)
{
    MI_S32 s32Ret = MI_SUCCESS;

    CamOsTsemDown(&g_miSysProcessConnect);
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    s32Ret = MI_SYS_IMPL_Init();
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;

        memset(&stResInfo, 0, sizeof(stResInfo));
        stResInfo.eModuleId     = E_MI_MODULE_ID_SYS;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
        stResInfo.s32Pid        = client->pid;
        stResInfo.u64Key        = MI_SYS_RES_KEY(MI_SYS_RES_KEY_INIT, 0);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    CamOsTsemUp(&g_miSysProcessConnect);
}

static void mi_sys_process_exit(MI_COMMON_Client_t *client)
{
    CamOsTsemDown(&g_miSysProcessConnect);
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    Chip_Flush_CacheAllOnAllCPUS();
    MI_DEVICE_NotifyMiSysExit();
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_SYS, client->pid, mi_sys_FreeResource);
    CamOsTsemUp(&g_miSysProcessConnect);
}


static MI_DEVICE_Object_t sys__midevice = {
    .name         = "sys",
    .module_id    = E_MI_MODULE_ID_SYS,
    .minor        = 0,
    .ioctl_table  = g_ioctlTable,
    .table_size   = MI_SYS_CMD_MAX,
    .connected    = mi_sys_process_init,
    .disconnected = mi_sys_process_exit,
    .resume       = mi_sys_resume,
    .suspend      = mi_sys_suspend,
    .pstRwsem     = &mi_sysApiCallRwsem,
};

static MI_DBG_LEVEL_e sys_debug_level = MI_DBG_WRN;
static char           sys_debug_file[256];
static char           sys_debug_func[256];
module_param(sys_debug_level, uint, 0644);
module_param_string(sys_debug_file, sys_debug_file, sizeof(sys_debug_file), 0644);
module_param_string(sys_debug_func, sys_debug_func, sizeof(sys_debug_func), 0644);

static CamProcEntry_t *debug_level_file;
static CamProcEntry_t *debug_file_file;
static CamProcEntry_t *debug_func_file;
static CamProcEntry_t *module_version_file;

MI_MODULE_Insmod sys__Insmod __initdata = mi_sys_insmod;
MI_MODULE_Rmmod sys__Rmmod   __exitdata = mi_sys_rmmod;

int __init sys__module_init(void)
{
    INIT_LIST_HEAD(&sys__midevice.list);
    CamOsRwsemInit(&mi_sysApiCallRwsem);
    sys__midevice.dir   = CamProcMkdir("mi_sys", MI_DEVICE_GetProcModuleDir());
    debug_level_file    = CamProcCreate("debug_level", sys__midevice.dir, number_show, number_write, &sys_debug_level);
    debug_file_file     = CamProcCreate("debug_file", sys__midevice.dir, debug_show, debug_write, sys_debug_file);
    debug_func_file     = CamProcCreate("debug_func", sys__midevice.dir, debug_show, debug_write, sys_debug_func);
    module_version_file = CamProcCreate("module_version_file", sys__midevice.dir, version_show, NULL,
                                        "Sigmastar Module version: project_commit.699b9f2 sdk_commit.7d2dfd4 "
                                        "mhal_commit.f76c372 build_time.20240618152514");
    if (sys__Insmod)
    {
        sys__Insmod(sys__midevice.name);
    }

    return MI_DEVICE_Register(&sys__midevice);
}

void __exit sys__module_exit(void)
{
    MI_DEVICE_Unregister(&sys__midevice);
    if (sys__Rmmod)
    {
        sys__Rmmod(sys__midevice.name);
    }
    CamProcRemoveEntry("debug_level", sys__midevice.dir);
    CamProcRemoveEntry("debug_file", sys__midevice.dir);
    CamProcRemoveEntry("debug_func", sys__midevice.dir);
    CamProcRemoveEntry("module_version_file", sys__midevice.dir);
    CamProcRemoveEntry("mi_sys", MI_DEVICE_GetProcModuleDir());
    CamOsRwsemDeinit(&mi_sysApiCallRwsem);
}

inline CamProcEntry_t *MI_DEVICE_GetSelfDir_sys(void)
{
    return sys__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance_sys(void)
{
    return &sys__midevice;
}

MI_BOOL IS_PRINT_MATCH_sys(int level, const char *file, const char *func)
{
    const char *p = NULL;

    if (level <= sys_debug_level)
    {
        return TRUE;
    }

    if (sys_debug_file[0])
    {
        p = strrchr(file, '/');
        if (p)
        {
            file = p + 1;
        }
        if (strstr(sys_debug_file, file))
        {
            return TRUE;
        }
    }

    if (sys_debug_func[0] && strstr(sys_debug_func, func))
    {
        return TRUE;
    }

    return FALSE;
}

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_sys(int cmd)
{
    if (_IOC_NR(cmd) < MI_SYS_CMD_MAX)
    {
        return g_ioctlTable[_IOC_NR(cmd)];
    }

    return NULL;
}
