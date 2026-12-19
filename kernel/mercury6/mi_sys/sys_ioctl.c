#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"
#include "mi_sys_proc_fs_internal.h"
#include "sys_ioctl.h"
#include "mi_sys_debug.h"

#define MI_SYS_USER_CALLER 0x4d495f53

typedef enum
{
    E_MI_COMMON_CALL_FROM_API,
    E_MI_COMMON_CALL_FROM_IOCTL,
} MI_COMMON_CallFrom_e;

struct MI_DEVICE_Object_s;

typedef struct MI_COMMON_Client_s
{
    struct MI_DEVICE_Object_s *pstDevice;
    int pid;
    int tid;
    void *private;
} MI_COMMON_Client_t;

typedef struct MI_DEVICE_Context_s
{
    const char *strModuleName;
    MI_COMMON_CallFrom_e eFrom;
    CamOsMutex_t *pstMutex;
    MI_COMMON_Client_t *pstClient;
} MI_DEVICE_Context_t;

typedef MI_S32 (*MI_DEVICE_WrapperFunction_t)(struct MI_DEVICE_Context_s *, void *);

typedef struct MI_DEVICE_Object_s
{
    struct list_head list;
    struct proc_dir_entry *dir;
    const char *name;
    int minor;
    struct device *this_device;
    MI_DEVICE_WrapperFunction_t *ioctl_table;
    int table_size;
    void (*connected)(MI_COMMON_Client_t *);
    void (*disconnected)(MI_COMMON_Client_t *);
    int (*resume)(void);
    int (*suspend)(void);
} MI_DEVICE_Object_t;

int MI_DEVICE_Register(MI_DEVICE_Object_t *device);
void MI_DEVICE_Unregister(MI_DEVICE_Object_t *device);
void MI_DEVICE_NotifyMiSysExit(void);
struct proc_dir_entry *MI_DEVICE_GetProcModuleDir(void);

extern const struct file_operations mi_device_number_ops;
extern const struct file_operations mi_device_debug_file_ops;
extern const struct file_operations mi_device_debug_func_ops;
extern const struct file_operations mi_device_version_ops;
extern const struct file_operations mi_device_mma_heap_file_ops;

#define AUTO_LOCK(env, mutex)                \
    do                                       \
    {                                        \
        MI_DEVICE_Context_t *_env = env;     \
        CamOsMutexLock(&mutex);              \
        _env->pstMutex = &mutex;             \
    } while (0)

static MI_S32 MI_SYS_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_Exit(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_BindChnPort(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_BindChnPort2(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_Read_Uuid(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_UnBindChnPort(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_GetBindbyDest(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_GetVersion(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_GetCurPts(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_InitPtsBase(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_SyncPts(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_Mmap(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_Munmap(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_Va2Pa(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_SetReg(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_GetReg(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_SetChnMMAConf(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_GetChnMMAConf(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_ChnInputPortGetBuf(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_ChnInputPortPutBuf(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_ChnOutputPortGetBuf(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_ChnOutputPortPutBuf(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_SetChnOutputPortDepth(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_GetChnOutputPortDepth(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_ChnPortInjectBuf(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_MmaAlloc(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_MmaFree(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_FlushInvCache(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_GetPollPrivatePoll(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_PutPollPrivatePoll(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_GetFdFromChnPort(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_SetFdToChnPort(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_ConfigPrivateMMAHeap(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_MemsetPa(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_MemcpyPa(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_BufFillPa(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_BufBlitPa(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_PrivateDevChnHeapAlloc(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_PrivateDevChnHeapFree(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_EnableChnOuputPortLowLatency(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_ChnDupBufHandle(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_ChnInputPortSetUserPicture(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_ChnInputPortEnableUserPicture(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_SYS_IOCTL_ChnInputPortDisableUserPicture(MI_DEVICE_Context_t *env, void *ptr);
static int mi_sys_resume(void);
static int mi_sys_suspend(void);
static inline void mi_sys_insmod(const char *name);
static void mi_sys_process_init(MI_COMMON_Client_t *client);
static void mi_sys_process_exit(MI_COMMON_Client_t *client);
MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void);
inline struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
MI_DEVICE_Object_t *MI_DEVICE_Instance(void);
MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *str);
MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *str);
MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd);

static CamOsMutex_t mutex;

static MI_S32 MI_SYS_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_Init();
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_Exit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_Exit();
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_BindChnPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPortArg_t *arg = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *pSrcChn = &arg->stSrcChnPort;
    MI_SYS_ChnPort_t *pDstChn = &arg->stDstChnPort;
    MI_U32 u32SrcFrmrate = arg->u32SrcFrmrate;
    MI_U32 u32DstFrmrate = arg->u32DstFrmrate;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_BindChnPort(pSrcChn, pDstChn, u32SrcFrmrate, u32DstFrmrate);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_BindChnPort2(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPortArg_t *arg = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *pSrcChn = &arg->stSrcChnPort;
    MI_SYS_ChnPort_t *pDstChn = &arg->stDstChnPort;
    MI_U32 u32SrcFrmrate = arg->u32SrcFrmrate;
    MI_U32 u32DstFrmrate = arg->u32DstFrmrate;
    MI_SYS_BindType_e eBindType = arg->eBindType;
    MI_U32 u32BindParam = arg->u32BindParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_BindChnPort2(pSrcChn, pDstChn, u32SrcFrmrate, u32DstFrmrate, eBindType, u32BindParam);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_Read_Uuid(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U64 *u64Uuid = (MI_U64 *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_Read_Uuid(u64Uuid);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_UnBindChnPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPortArg_t *arg = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *pSrcChn = &arg->stSrcChnPort;
    MI_SYS_ChnPort_t *pDstChn = &arg->stDstChnPort;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_UnBindChnPort(pSrcChn, pDstChn);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_GetBindbyDest(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPortArg_t *arg = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *pSrcChn = &arg->stSrcChnPort;
    MI_SYS_ChnPort_t *pDstChn = &arg->stDstChnPort;
    MI_SYS_BindType_e *peBindType = &arg->eBindType;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_GetBindbyDest(pDstChn, pSrcChn, peBindType);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_GetVersion(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_Version_t *arg = (MI_SYS_Version_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_GetVersion(arg);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_GetCurPts(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U64 *arg = (MI_U64 *)ptr;
    MI_U64 u64Pts;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_GetCurPts(&u64Pts);
    *arg = u64Pts;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_InitPtsBase(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U64 *arg = (MI_U64 *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_InitPtsBase(*arg);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_SyncPts(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U64 *arg = (MI_U64 *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_SyncPts(*arg);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_Mmap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_Mmap_t *arg = (MI_SYS_Mmap_t *)ptr;
    MI_PHY phyAddr = arg->phyAddr;
    MI_U32 u32Size = arg->u32Size;
    MI_BOOL bCache = arg->bCache;
    void *pVirtualAddress;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_Mmap(phyAddr, u32Size, &pVirtualAddress, bCache);
    arg->pVirtualAddress = pVirtualAddress;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_Munmap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_Munmap_t *arg = (MI_SYS_Munmap_t *)ptr;
    void *pVirtualAddress = arg->pVirtualAddress;
    MI_U32 u32Size = arg->u32Size;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_Munmap(pVirtualAddress, u32Size);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_Va2Pa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_VA2PA_t *arg = (MI_SYS_VA2PA_t *)ptr;
    void *pVirtualAddress = arg->pVirtualAddress;
    MI_PHY phyAddr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_Va2Pa(pVirtualAddress, &phyAddr);
    arg->phyAddr = phyAddr;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_SetReg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_SetReg_t *arg = (MI_SYS_SetReg_t *)ptr;
    MI_U32 u32RegAddr = arg->u32RegAddr;
    MI_U16 u16Value = arg->u16Value;
    MI_U16 u16Mask = arg->u16Mask;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_SetReg(u32RegAddr, u16Value, u16Mask);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_GetReg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_GetReg_t *arg = (MI_SYS_GetReg_t *)ptr;
    MI_U32 u32RegAddr = arg->u32RegAddr;
    MI_U16 u16Value = 0;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_GetReg(u32RegAddr, &u16Value);
    arg->u16Value = u16Value;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_SetChnMMAConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_SetChnPortMMAConf_t *arg = (MI_SYS_SetChnPortMMAConf_t *)ptr;
    MI_U8 *pu8MMAHeapName = arg->u8MMAHeapName;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_SetChnMMAConf(arg->eModId, arg->u32DevId, arg->u32ChnId, pu8MMAHeapName);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_GetChnMMAConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_GetChnPortMMAConf_t *arg = (MI_SYS_GetChnPortMMAConf_t *)ptr;
    MI_U32 u32Length = arg->u32Length;
    MI_U8 u8Data[64] = {0};

    AUTO_LOCK(env, mutex);
    u32Length = min_t(MI_U32, u32Length, sizeof(u8Data));
    s32Ret = MI_SYS_IMPL_GetChnMMAConf(arg->eModId, arg->u32DevId, arg->u32ChnId, u8Data, u32Length);
    memcpy(arg->u8Data, u8Data, u32Length);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_ChnInputPortGetBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_ChnInputPortGetBuf_t *arg = (MI_SYS_ChnInputPortGetBuf_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stChnPort;
    MI_SYS_BufConf_t *pstBufConf = &arg->stBufConf;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE BufHandle;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_ChnInputPortGetBuf(pstChnPort, pstBufConf, &stBufInfo, &BufHandle, arg->s32TimeOutMs, arg->u32ExtraFlags);
    memcpy(&arg->stBufInfo, &stBufInfo, sizeof(MI_SYS_BufInfo_t));
    arg->BufHandle = BufHandle;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_ChnInputPortPutBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_ChnInputPortPutBuf_t *arg = (MI_SYS_ChnInputPortPutBuf_t *)ptr;
    MI_SYS_BUF_HANDLE BufHandle = arg->BufHandle;
    MI_SYS_BufInfo_t *pstBufInfo = &arg->stBufInfo;
    MI_BOOL bDropBuf = arg->bDropBuf;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_ChnInputPortPutBuf(BufHandle, pstBufInfo, bDropBuf);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_ChnOutputPortGetBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_ChnOutputPortGetBuf_t *arg = (MI_SYS_ChnOutputPortGetBuf_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE BufHandle;

    memcpy(&stBufInfo, &arg->stBufInfo, sizeof(MI_SYS_BufInfo_t));
    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_ChnOutputPortGetBuf(pstChnPort, &stBufInfo, &BufHandle, arg->u32ExtraFlags);
    memcpy(&arg->stBufInfo, &stBufInfo, sizeof(MI_SYS_BufInfo_t));
    arg->BufHandle = BufHandle;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_ChnOutputPortPutBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_BUF_HANDLE *arg = (MI_SYS_BUF_HANDLE *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_ChnOutputPortPutBuf(*arg);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_SetChnOutputPortDepth(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_SetChnOutputPortDepth_t *arg = (MI_SYS_SetChnOutputPortDepth_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stChnPort;
    MI_U32 u32UserFrameDepth = arg->u32UserFrameDepth;
    MI_U32 u32BufQueueDepth = arg->u32BufQueueDepth;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_SetChnOutputPortDepth(pstChnPort, u32UserFrameDepth, u32BufQueueDepth);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_GetChnOutputPortDepth(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_GetChnOutputPortDepth_t *arg = (MI_SYS_GetChnOutputPortDepth_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stChnPort;
    MI_U32 u32UserFrameDepth = 0;
    MI_U32 u32BufQueueDepth = 0;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_GetChnOutputPortDepth(pstChnPort, &u32UserFrameDepth, &u32BufQueueDepth);
    arg->u32UserFrameDepth = u32UserFrameDepth;
    arg->u32BufQueueDepth = u32BufQueueDepth;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_ChnPortInjectBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPortInjectBuf_t *arg = (MI_SYS_ChnPortInjectBuf_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stChnPort;
    MI_SYS_BUF_HANDLE hBufHandle = arg->BufHandle;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_InjectBuf(hBufHandle, pstChnPort);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_MmaAlloc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_Mma_Alloc_t *stMmaAlloc = (MI_SYS_Mma_Alloc_t *)ptr;

    AUTO_LOCK(env, mutex);
    stMmaAlloc->szBufName = "app-mmaAlloc";
    s32Ret = MI_SYS_IMPL_MmaAlloc_ByChn((MI_U8 *)stMmaAlloc->szMMAHeapName, (MI_U8 *)stMmaAlloc->szBufName, stMmaAlloc->blkSize, &stMmaAlloc->pu64PhyAddr, MI_SYS_USER_CALLER);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_MmaFree(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_Mma_Free_t *stMmaFree = (MI_SYS_Mma_Free_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_MmaFree(stMmaFree->phyAddr);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_FlushInvCache(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_FlushInvCache_t *pstFlushInvCache = (MI_SYS_FlushInvCache_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_FlushInvCache(pstFlushInvCache->pVirtualAddress, pstFlushInvCache->length);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_GetPollPrivatePoll(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_GetPollData_t *arg = (MI_SYS_GetPollData_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stChnPort;
    void *pPrivateData;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_GetPollData(pstChnPort, &pPrivateData);
    arg->pPrivateData = pPrivateData;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_PutPollPrivatePoll(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_S32 s32Fd = *(MI_S32 *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_PutPollData(s32Fd);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_GetFdFromChnPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPort_Fd_t *arg = (MI_SYS_ChnPort_Fd_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stChnPort;
    MI_S32 s32Fd;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_GetFdFromChnPort(pstChnPort, &s32Fd);
    arg->s32Fd = s32Fd;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_SetFdToChnPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPort_Fd_t *arg = (MI_SYS_ChnPort_Fd_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stChnPort;
    MI_S32 s32Fd = arg->s32Fd;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_SetFdToChnPort(pstChnPort, s32Fd);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_ConfigPrivateMMAHeap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_GlobalPrivPoolConfig_t stGlobalPrivPoolConfig;
    MI_SYS_ConfigPrivateHeap_t *pstGlobalPrivPoolConf = (MI_SYS_ConfigPrivateHeap_t *)ptr;

    AUTO_LOCK(env, mutex);
    memset(&stGlobalPrivPoolConfig, 0, sizeof(stGlobalPrivPoolConfig));
    stGlobalPrivPoolConfig.bCreate = pstGlobalPrivPoolConf->bCreate;
    stGlobalPrivPoolConfig.eConfigType = pstGlobalPrivPoolConf->eInsidePrivatePoolType;
    if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_VPE_TO_VENC_PRIVATE_RING_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stPreVpe2VencRingPrivPoolConfig.u32VencInputRingPoolStaticSize = pstGlobalPrivPoolConf->u32PrivateHeapSize;
        snprintf(stGlobalPrivPoolConfig.uConfig.stPreVpe2VencRingPrivPoolConfig.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%.*s", (int)sizeof(pstGlobalPrivPoolConf->u8MMAHeapName), (char *)pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    else if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_PER_CHN_PRIVATE_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.eModule = pstGlobalPrivPoolConf->eModule;
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u32Devid = pstGlobalPrivPoolConf->u32DevId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u32Channel = pstGlobalPrivPoolConf->u32ChnId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize = pstGlobalPrivPoolConf->u32PrivateHeapSize;
        snprintf(stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%.*s", (int)sizeof(pstGlobalPrivPoolConf->u8MMAHeapName), (char *)pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    else if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_PER_DEV_PRIVATE_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.eModule = pstGlobalPrivPoolConf->eModule;
        stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.u32Devid = pstGlobalPrivPoolConf->u32DevId;
        stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize = pstGlobalPrivPoolConf->u32PrivateHeapSize;
        snprintf(stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%.*s", (int)sizeof(pstGlobalPrivPoolConf->u8MMAHeapName), (char *)pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    else if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.eModule = pstGlobalPrivPoolConf->eModule;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32Devid = pstGlobalPrivPoolConf->u32DevId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32Channel = pstGlobalPrivPoolConf->u32ChnId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32Port = pstGlobalPrivPoolConf->u32Port;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32PrivateHeapSize = pstGlobalPrivPoolConf->u32PrivateHeapSize;
        snprintf(stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%.*s", (int)sizeof(pstGlobalPrivPoolConf->u8MMAHeapName), (char *)pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    s32Ret = MI_SYS_IMPL_ConfigPrivateMMAPool(&stGlobalPrivPoolConfig, MI_SYS_USER_CALLER);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_MemsetPa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_MemsetPaPara_t *pstMemsetPaPara = (MI_SYS_MemsetPaPara_t *)ptr;
    MI_PHY phyPa = pstMemsetPaPara->phyPa;
    MI_U32 u32Val = pstMemsetPaPara->u32Val;
    MI_U32 u32Lenth = pstMemsetPaPara->u32Lenth;

    AUTO_LOCK(env, mutex);
    return MI_SYS_IMPL_MemsetPa(phyPa, u32Val, u32Lenth);
}

static MI_S32 MI_SYS_IOCTL_MemcpyPa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_MemcpyPaPara_t *pstMemcpyPaPara = (MI_SYS_MemcpyPaPara_t *)ptr;
    MI_PHY phyDst = pstMemcpyPaPara->phyDst;
    MI_PHY phySrc = pstMemcpyPaPara->phySrc;
    MI_U32 u32Lenth = pstMemcpyPaPara->u32Lenth;

    AUTO_LOCK(env, mutex);
    return MI_SYS_IMPL_MemcpyPa(phyDst, phySrc, u32Lenth);
}

static MI_S32 MI_SYS_IOCTL_BufFillPa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_BufFillPaPara_t *pstBufFillPaPara = (MI_SYS_BufFillPaPara_t *)ptr;
    MI_SYS_FrameData_t *pstBuf = &pstBufFillPaPara->stBuf;
    MI_U32 u32Val = pstBufFillPaPara->u32Val;
    MI_SYS_WindowRect_t *pstRect = &pstBufFillPaPara->stRect;

    AUTO_LOCK(env, mutex);
    return MI_SYS_IMPL_BufFillPa(pstBuf, u32Val, pstRect);
}

static MI_S32 MI_SYS_IOCTL_BufBlitPa(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_BufBlitPaPara_t *pstBufBlitPaPara = (MI_SYS_BufBlitPaPara_t *)ptr;
    MI_SYS_FrameData_t *pstDstBuf = &pstBufBlitPaPara->stDstBuf;
    MI_SYS_WindowRect_t *pstDstRect = &pstBufBlitPaPara->stDstRect;
    MI_SYS_FrameData_t *pstSrcBuf = &pstBufBlitPaPara->stSrcBuf;
    MI_SYS_WindowRect_t *pstSrcRect = &pstBufBlitPaPara->stSrcRect;

    AUTO_LOCK(env, mutex);
    return MI_SYS_IMPL_BufBlitPa(pstDstBuf, pstDstRect, pstSrcBuf, pstSrcRect);
}

static MI_S32 MI_SYS_IOCTL_PrivateDevChnHeapAlloc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_PrivateDevChnHeapAlloc_t *pstPrivHeapAlloc = (MI_SYS_PrivateDevChnHeapAlloc_t *)ptr;
    char *strtoken;

    AUTO_LOCK(env, mutex);
    pstPrivHeapAlloc->pu8BufName[sizeof(pstPrivHeapAlloc->pu8BufName) - 1] = '\0';
    pstPrivHeapAlloc->pu8MmaName = NULL;
    strtoken = strchr(pstPrivHeapAlloc->pu8BufName, '#');
    if (strtoken && strtoken != (char *)&pstPrivHeapAlloc->pu8BufName[sizeof(pstPrivHeapAlloc->pu8BufName)])
    {
        pstPrivHeapAlloc->pu8MmaName = strtoken + 1;
        *strtoken = '\0';
    }
    return MI_SYS_IMPL_PrivateDevChnHeapAlloc2(pstPrivHeapAlloc->eModule, pstPrivHeapAlloc->u32DevId, pstPrivHeapAlloc->s32ChnId,
                                               pstPrivHeapAlloc->pu8MmaName, pstPrivHeapAlloc->pu8BufName,
                                               pstPrivHeapAlloc->u32BlkSize, &pstPrivHeapAlloc->phyAddr, pstPrivHeapAlloc->bTailAlloc);
}

static MI_S32 MI_SYS_IOCTL_PrivateDevChnHeapFree(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_PrivateDevChnHeapFree_t *pstPrivHeapFree = (MI_SYS_PrivateDevChnHeapFree_t *)ptr;

    AUTO_LOCK(env, mutex);
    return MI_SYS_IMPL_PrivateDevChnHeapFree2(pstPrivHeapFree->eModule, pstPrivHeapFree->u32DevId, pstPrivHeapFree->s32ChnId, pstPrivHeapFree->phyAddr);
}

static MI_S32 MI_SYS_IOCTL_EnableChnOuputPortLowLatency(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_ChnOutputPortLowLatency_t *pstChnOutputPortLowLatency = (MI_SYS_ChnOutputPortLowLatency_t *)ptr;

    AUTO_LOCK(env, mutex);
    return MI_SYS_IMPL_EnableChnOutputPortLowLatency(&pstChnOutputPortLowLatency->stChnPort, pstChnOutputPortLowLatency->bEnable,
                                                     pstChnOutputPortLowLatency->u32Param);
}

static MI_S32 MI_SYS_IOCTL_ChnDupBufHandle(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_ChnDupBufHandle_t *pstChnDupBufHandle = (MI_SYS_ChnDupBufHandle_t *)ptr;

    AUTO_LOCK(env, mutex);
    return MI_SYS_IMPL_ChnDupBufHandle(pstChnDupBufHandle->srcBufHandle, &pstChnDupBufHandle->dupTargetBufHandle);
}

static MI_S32 MI_SYS_IOCTL_ChnInputPortSetUserPicture(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_ChnInputPortUserPicture_t *pstChnUserPicture = (MI_SYS_ChnInputPortUserPicture_t *)ptr;

    AUTO_LOCK(env, mutex);
    return MI_SYS_IMPL_ChnInputPortSetUserPicture(pstChnUserPicture->BufHandle, &pstChnUserPicture->stBufInfo,
                                                  &pstChnUserPicture->stUserPictureInfo);
}

static MI_S32 MI_SYS_IOCTL_ChnInputPortEnableUserPicture(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_BUF_HANDLE *arg = (MI_SYS_BUF_HANDLE *)ptr;

    AUTO_LOCK(env, mutex);
    return MI_SYS_IMPL_EnableUserPicture(*arg);
}

static MI_S32 MI_SYS_IOCTL_ChnInputPortDisableUserPicture(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_BUF_HANDLE *arg = (MI_SYS_BUF_HANDLE *)ptr;

    AUTO_LOCK(env, mutex);
    return MI_SYS_IMPL_DisableUserPicture(*arg);
}

static MI_DEVICE_WrapperFunction_t ioctl_table[E_MI_SYS_CMD_MAX] = {
    [E_MI_SYS_CMD_INIT] = MI_SYS_IOCTL_Init,
    [E_MI_SYS_CMD_EXIT] = MI_SYS_IOCTL_Exit,
    [E_MI_SYS_CMD_BIND_CHN_PORT] = MI_SYS_IOCTL_BindChnPort,
    [E_MI_SYS_CMD_BIND_CHN_PORT2] = MI_SYS_IOCTL_BindChnPort2,
    [E_MI_SYS_CMD_UNBIND_CHN_PORT] = MI_SYS_IOCTL_UnBindChnPort,
    [E_MI_SYS_CMD_GET_BIND_BY_DEST] = MI_SYS_IOCTL_GetBindbyDest,
    [E_MI_SYS_CMD_GET_VERSION] = MI_SYS_IOCTL_GetVersion,
    [E_MI_SYS_CMD_GET_CUR_PTS] = MI_SYS_IOCTL_GetCurPts,
    [E_MI_SYS_CMD_INIT_PTS_BASE] = MI_SYS_IOCTL_InitPtsBase,
    [E_MI_SYS_CMD_SYNC_PTS] = MI_SYS_IOCTL_SyncPts,
    [E_MI_SYS_CMD_MMAP] = MI_SYS_IOCTL_Mmap,
    [E_MI_SYS_CMD_MUNMAP] = MI_SYS_IOCTL_Munmap,
    [E_MI_SYS_CMD_VA2PA] = MI_SYS_IOCTL_Va2Pa,
    [E_MI_SYS_CMD_SET_REG] = MI_SYS_IOCTL_SetReg,
    [E_MI_SYS_CMD_GET_REG] = MI_SYS_IOCTL_GetReg,
    [E_MI_SYS_CMD_SET_CHN_MMA_CONF] = MI_SYS_IOCTL_SetChnMMAConf,
    [E_MI_SYS_CMD_GET_CHN_MMA_CONF] = MI_SYS_IOCTL_GetChnMMAConf,
    [E_MI_SYS_CMD_CHN_INPUT_PORT_GET_BUF] = MI_SYS_IOCTL_ChnInputPortGetBuf,
    [E_MI_SYS_CMD_CHN_INPUT_PORT_PUT_BUF] = MI_SYS_IOCTL_ChnInputPortPutBuf,
    [E_MI_SYS_CMD_CHN_OUTPUT_PORT_GET_BUF] = MI_SYS_IOCTL_ChnOutputPortGetBuf,
    [E_MI_SYS_CMD_CHN_OUTPUT_PORT_PUT_BUF] = MI_SYS_IOCTL_ChnOutputPortPutBuf,
    [E_MI_SYS_CMD_SET_CHN_OUTPUT_PORT_DEPTH] = MI_SYS_IOCTL_SetChnOutputPortDepth,
    [E_MI_SYS_CMD_GET_CHN_OUTPUT_PORT_DEPTH] = MI_SYS_IOCTL_GetChnOutputPortDepth,
    [E_MI_SYS_CMD_GET_POLL_PRIVATE_POLL] = MI_SYS_IOCTL_GetPollPrivatePoll,
    [E_MI_SYS_CMD_PUT_POLL_PRIVATE_POLL] = MI_SYS_IOCTL_PutPollPrivatePoll,
    [E_MI_SYS_CMD_GET_FD_FROM_CHN_PORT] = MI_SYS_IOCTL_GetFdFromChnPort,
    [E_MI_SYS_CMD_SET_FD_TO_CHN_PORT] = MI_SYS_IOCTL_SetFdToChnPort,
    [E_MI_SYS_CMD_CHN_PORT_INJECT_BUF] = MI_SYS_IOCTL_ChnPortInjectBuf,
    [E_MI_SYS_CMD_MMA_ALLOC] = MI_SYS_IOCTL_MmaAlloc,
    [E_MI_SYS_CMD_MMA_FREE] = MI_SYS_IOCTL_MmaFree,
    [E_MI_SYS_CMD_FLUSH_INV_CACHE] = MI_SYS_IOCTL_FlushInvCache,
    [E_MI_SYS_CMD_READ_UUID] = MI_SYS_IOCTL_Read_Uuid,
    [E_MI_SYS_CMD_CONFIG_PRIVATE_MMA_HEAP] = MI_SYS_IOCTL_ConfigPrivateMMAHeap,
    [E_MI_SYS_CMD_MEMSET_PA] = MI_SYS_IOCTL_MemsetPa,
    [E_MI_SYS_CMD_MEMCPY_PA] = MI_SYS_IOCTL_MemcpyPa,
    [E_MI_SYS_CMD_BUF_FILL_PA] = MI_SYS_IOCTL_BufFillPa,
    [E_MI_SYS_CMD_BUF_BLIT_PA] = MI_SYS_IOCTL_BufBlitPa,
    [E_MI_SYS_CMD_PRIVATE_DEV_CHN_HEAP_ALLOC] = MI_SYS_IOCTL_PrivateDevChnHeapAlloc,
    [E_MI_SYS_CMD_PRIVATE_DEV_CHN_HEAP_FREE] = MI_SYS_IOCTL_PrivateDevChnHeapFree,
    [E_MI_SYS_CMD_ENABLE_CHN_OUTPUT_PORT_LOW_LATENCY] = MI_SYS_IOCTL_EnableChnOuputPortLowLatency,
    [E_MI_SYS_CMD_CHN_DUP_BUF_HANDLE] = MI_SYS_IOCTL_ChnDupBufHandle,
    [E_MI_SYS_CMD_CHN_INPUT_PORT_SET_USER_PICTURE] = MI_SYS_IOCTL_ChnInputPortSetUserPicture,
    [E_MI_SYS_CMD_CHN_INPUT_PORT_ENABLE_USER_PICTURE] = MI_SYS_IOCTL_ChnInputPortEnableUserPicture,
    [E_MI_SYS_CMD_CHN_INPUT_PORT_DISABLE_USER_PICTURE] = MI_SYS_IOCTL_ChnInputPortDisableUserPicture,
};

static struct proc_dir_entry *mma_heap_ctrl_file;
static char mma_heap_file[256];

static CamOsTsem_t mi_sys_process_connect;

static int mi_sys_resume(void)
{
    MI_COMMON_Print("mi_sys_resume\n");
    MI_SYS_IMPL_Resume();
    return 0;
}

static int mi_sys_suspend(void)
{
    MI_SYS_IMPL_Suspend();
    return 0;
}

static inline void mi_sys_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
    CamOsTsemInit(&mi_sys_process_connect, 1);
    MI_COMMON_CreatePollDev();
    MI_SYS_IMPL_Init();
    mma_heap_ctrl_file = proc_create_data("reserve_2_free", 0640, MI_DEVICE_GetSelfDir(), &mi_device_mma_heap_file_ops, mma_heap_file);
}

static inline void mi_sys_rmmod(void)
{
    proc_remove(mma_heap_ctrl_file);
    MI_SYS_IMPL_ExitAll();
    MI_COMMON_DestoryPollDev();
}

static void mi_sys_process_init(MI_COMMON_Client_t *client)
{
    CamOsTsemDown(&mi_sys_process_connect);
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_SYS_IMPL_Init();
    CamOsTsemUp(&mi_sys_process_connect);
}

static void mi_sys_process_exit(MI_COMMON_Client_t *client)
{
    CamOsTsemDown(&mi_sys_process_connect);
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_SYS_IMPL_FreeUsrProcessBufById(client->pid);
    MI_DEVICE_NotifyMiSysExit();
    MI_SYS_IMPL_Exit();
    CamOsTsemUp(&mi_sys_process_connect);
}

MODULE_LICENSE("Proprietary");
MODULE_AUTHOR("colin.hu <colin.hu@sigmastar.com.cn>");

static MI_DEVICE_Object_t EXTRA_MODULE_NAME__midevice = {
    .name = "sys",
    .minor = 0,
    .ioctl_table = ioctl_table,
    .table_size = E_MI_SYS_CMD_MAX,
    .connected = mi_sys_process_init,
    .disconnected = mi_sys_process_exit,
    .resume = mi_sys_resume,
    .suspend = mi_sys_suspend,
};

static MI_DBG_LEVEL_e debug_level = MI_DBG_WRN;
static char debug_file[256];
static char debug_func[256];
module_param(debug_level, uint, 0644);
module_param_string(debug_file, debug_file, sizeof(debug_file), 0644);
module_param_string(debug_func, debug_func, sizeof(debug_func), 0644);

static struct proc_dir_entry *debug_level_file;
static struct proc_dir_entry *debug_file_file;
static struct proc_dir_entry *debug_func_file;
static struct proc_dir_entry *module_version_file;

MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void)
{
    return debug_level;
}

inline struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
{
    return EXTRA_MODULE_NAME__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance(void)
{
    return &EXTRA_MODULE_NAME__midevice;
}

MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *str)
{
    const char *p;

    if (!debug_file[0])
        return FALSE;
    p = strrchr(str, '/');
    if (p)
        str = p + 1;
    return strstr(debug_file, str) ? TRUE : FALSE;
}

MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *str)
{
    if (!debug_func[0])
        return FALSE;
    return strstr(debug_func, str) ? TRUE : FALSE;
}

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd)
{
    int nr = _IOC_NR(cmd);

    if (nr < E_MI_SYS_CMD_MAX)
        return ioctl_table[nr];
    return NULL;
}

static int __init mi_sys_module_init(void)
{
    INIT_LIST_HEAD(&EXTRA_MODULE_NAME__midevice.list);
    CamOsMutexInit(&mutex);
    EXTRA_MODULE_NAME__midevice.dir = proc_mkdir("mi_sys", MI_DEVICE_GetProcModuleDir());
    debug_level_file = proc_create_data("debug_level", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_number_ops, &debug_level);
    debug_file_file = proc_create_data("debug_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_file_ops, debug_file);
    debug_func_file = proc_create_data("debug_func", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_func_ops, debug_func);
    module_version_file = proc_create_data("module_version_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_version_ops,
                                           "Sigmastar Module mi_sys version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181528");
    mi_sys_insmod(EXTRA_MODULE_NAME__midevice.name);
    return MI_DEVICE_Register(&EXTRA_MODULE_NAME__midevice);
}

static void __exit mi_sys_module_exit(void)
{
    mi_sys_rmmod();
    proc_remove(debug_level_file);
    proc_remove(debug_file_file);
    proc_remove(debug_func_file);
    proc_remove(module_version_file);
    proc_remove(EXTRA_MODULE_NAME__midevice.dir);
    CamOsMutexDestroy(&mutex);
    MI_DEVICE_Unregister(&EXTRA_MODULE_NAME__midevice);
}

module_init(mi_sys_module_init);
module_exit(mi_sys_module_exit);
