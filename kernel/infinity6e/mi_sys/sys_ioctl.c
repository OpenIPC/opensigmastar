#include <linux/delay.h>
#include "mdrv_miu.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"
#include "mi_sys_proc_fs_internal.h"
#include "sys_ioctl.h"
void mi_sys_sysmem_allocator_exit(void);
/* the MMU interrupt, the log thread, the files in /proc, the shrinker and /dev/mi_poll would go on calling a module that is gone */
#define MI_MODULE_EXIT_HOOK()          \
    do                                 \
    {                                  \
        MDrv_MMU_CallbackFunc(NULL);   \
        MI_COMMON_DestoryPollDev();    \
        MI_SYS_IMPL_Exit();            \
        mi_sys_sysmem_allocator_exit();\
    } while (0)
#include "mi_module.h"

#define MI_SYS_USER_CALLER 0x4d495f53

static DEFINE_MUTEX(mutex);

static MI_S32 MI_SYS_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    AUTO_LOCK(env, mutex);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_Exit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    AUTO_LOCK(env, mutex);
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

static MI_S32 MI_SYS_IOCTL_SetChnOutputPortUserFrc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPortArg_t *arg = (MI_SYS_ChnPortArg_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stDstChnPort;
    MI_U32 u32Frmrate = arg->u32DstFrmrate;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_SetChnOutputPortUserFrc(pstChnPort, u32Frmrate);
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
    MI_SYS_ChnPort_t stChnPort = {0};

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_GetBindbyDest(pDstChn, &stChnPort);
    memcpy(pSrcChn, &stChnPort, sizeof(MI_SYS_ChnPort_t));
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
    MI_U64 u64Pts = 0;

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
    void *pVirtualAddress = NULL;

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
    MI_PHY phyAddr = 0;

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
    MI_SYS_BUF_HANDLE BufHandle = 0;
    unsigned long ulEnd;

    memset(&stBufInfo, 0, sizeof(stBufInfo));
    ulEnd = jiffies + msecs_to_jiffies(arg->s32TimeOutMs < 0 ? 20 : arg->s32TimeOutMs);
    AUTO_LOCK(env, mutex);
    /* Without the mutex, or no program could call MI_SYS meanwhile. The port may go, so it is looked up each time. */
    while (MI_SYS_IMPL_IsInputPortFull(pstChnPort) && time_before(jiffies, ulEnd) && !fatal_signal_pending(current))
    {
        mutex_unlock(&mutex);
        usleep_range(1000, 2000);
        mutex_lock(&mutex);
    }
    s32Ret = MI_SYS_IMPL_ChnInputPortGetBuf(pstChnPort, pstBufConf, &stBufInfo, &BufHandle, 0, arg->u32ExtraFlags);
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
    MI_SYS_BUF_HANDLE BufHandle = 0;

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
    const char *szBufName = "app-mmaAlloc";  /* not in the argument: that goes back to the program */

    AUTO_LOCK(env, mutex);
    if (stMmaAlloc->szBufName)
    {
        /* the program sends the offset of the name in the argument, which has at least 4096 bytes */
        if ((MI_U32)stMmaAlloc->szBufName >= 4096)
            return MI_ERR_SYS_ILLEGAL_PARAM;
        ((char *)stMmaAlloc)[4095] = '\0';
        szBufName = (char *)stMmaAlloc + (MI_U32)stMmaAlloc->szBufName;
    }
    s32Ret = MI_SYS_IMPL_MmaAlloc_ByChn((MI_U8 *)stMmaAlloc->szMMAHeapName, (MI_U8 *)szBufName, stMmaAlloc->blkSize, &stMmaAlloc->pu64PhyAddr, (void *)MI_SYS_USER_CALLER);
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

/* The cache of an address without a mapping cannot be flushed: the kernel would stop. */
static MI_BOOL MI_SYS_IOCTL_IsMapped(unsigned long addr, unsigned long len)
{
    struct mm_struct *mm = current->mm;
    struct vm_area_struct *vma;
    unsigned long end = addr + len;

    if (!mm || end < addr || end > TASK_SIZE)
        return FALSE;
    down_read(&mm->mmap_sem);
    while (addr < end)
    {
        vma = find_vma(mm, addr);
        if (!vma || addr < vma->vm_start || !(vma->vm_flags & VM_READ))
            break;
        addr = vma->vm_end;
    }
    up_read(&mm->mmap_sem);
    return addr >= end;
}

static MI_S32 MI_SYS_IOCTL_FlushInvCache(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_FlushInvCache_t *pstFlushInvCache = (MI_SYS_FlushInvCache_t *)ptr;

    AUTO_LOCK(env, mutex);
    if (!MI_SYS_IOCTL_IsMapped((unsigned long)pstFlushInvCache->pVirtualAddress, pstFlushInvCache->length))
        return MI_ERR_SYS_ILLEGAL_PARAM;
    s32Ret = MI_SYS_IMPL_FlushInvCache(pstFlushInvCache->pVirtualAddress, pstFlushInvCache->length);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_ConfDevPubPools(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_ConfDevPubPools_t *stConfDevPubPools = (MI_SYS_ConfDevPubPools_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_ConfDevPubPools(stConfDevPubPools->eModule, stConfDevPubPools->u32DevId, stConfDevPubPools->stPoolListConf);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_RelDevPubPools(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_RelDevPubPools_t *stRelDevPubPools = (MI_SYS_RelDevPubPools_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_RelDevPubPools(stRelDevPubPools->eModule, stRelDevPubPools->u32DevId);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_ConfGloPubPools(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_ConfGloPubPools_t *stConfGloPubPools = (MI_SYS_ConfGloPubPools_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_ConfGloPubPools(stConfGloPubPools->stPoolListConf);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_RelGloPubPools(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_RelGloPubPools();
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_Set_Vdec_UseVbPool_Flag(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U32 *pu32Value = (MI_U32 *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_Set_VDEC_VBPool_Flag(*pu32Value);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_GetPollPrivatePoll(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_GetPollData_t *arg = (MI_SYS_GetPollData_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stChnPort;
    void *pPrivateData = NULL;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_GetPollData(pstChnPort, &pPrivateData);
    arg->pPrivateData = pPrivateData;
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_PutPollPrivatePoll(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_S32 *arg = (MI_S32 *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SYS_IMPL_PutPollData(*arg);
    return s32Ret;
}

static MI_S32 MI_SYS_IOCTL_GetFdFromChnPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPort_Fd_t *arg = (MI_SYS_ChnPort_Fd_t *)ptr;
    MI_SYS_ChnPort_t *pstChnPort = &arg->stChnPort;
    MI_S32 s32Fd = -1;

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
        snprintf(stGlobalPrivPoolConfig.uConfig.stPreVpe2VencRingPrivPoolConfig.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%s", pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    else if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_PER_CHN_PRIVATE_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.eModule = pstGlobalPrivPoolConf->eModule;
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u32Devid = pstGlobalPrivPoolConf->u32DevId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u32Channel = pstGlobalPrivPoolConf->u32ChnId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize = pstGlobalPrivPoolConf->u32PrivateHeapSize;
        snprintf(stGlobalPrivPoolConfig.uConfig.stPreChnPrivPoolConfig.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%s", pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    else if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_PER_DEV_PRIVATE_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.eModule = pstGlobalPrivPoolConf->eModule;
        stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.u32Devid = pstGlobalPrivPoolConf->u32DevId;
        stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize = pstGlobalPrivPoolConf->u32PrivateHeapSize;
        snprintf(stGlobalPrivPoolConfig.uConfig.stPreDevPrivPoolConfig.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%s", pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    else if (pstGlobalPrivPoolConf->eInsidePrivatePoolType == E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL)
    {
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.eModule = pstGlobalPrivPoolConf->eModule;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32Devid = pstGlobalPrivPoolConf->u32DevId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32Channel = pstGlobalPrivPoolConf->u32ChnId;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32Port = pstGlobalPrivPoolConf->u32Port;
        stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u32PrivateHeapSize = pstGlobalPrivPoolConf->u32PrivateHeapSize;
        snprintf(stGlobalPrivPoolConfig.uConfig.stPreChnPortOutputPrivPool.u8MMAHeapName, MI_MAX_MMA_HEAP_LENGTH, "%s", pstGlobalPrivPoolConf->u8MMAHeapName);
    }
    s32Ret = MI_SYS_IMPL_ConfigPrivateMMAPool(&stGlobalPrivPoolConfig);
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

    AUTO_LOCK(env, mutex);
    if (pstPrivHeapAlloc->pu8BufName[0] == 0)
        strcpy((char *)pstPrivHeapAlloc->pu8BufName, "app-privAlloc");
    else if (pstPrivHeapAlloc->pu8MmaName)
    {
        /* an offset in the argument, as above */
        if ((MI_U32)pstPrivHeapAlloc->pu8MmaName >= 4096)
            return MI_ERR_SYS_ILLEGAL_PARAM;
        ((char *)pstPrivHeapAlloc)[4095] = '\0';
        pstPrivHeapAlloc->pu8MmaName = pstPrivHeapAlloc->pu8BufName + (MI_U32)pstPrivHeapAlloc->pu8MmaName;
    }
    return MI_SYS_IMPL_PrivateDevChnHeapAlloc2(pstPrivHeapAlloc->eModule, pstPrivHeapAlloc->u32DevId, pstPrivHeapAlloc->s32ChnId,
                                               pstPrivHeapAlloc->pu8MmaName, pstPrivHeapAlloc->pu8BufName,
                                               pstPrivHeapAlloc->u32BlkSize, &pstPrivHeapAlloc->phyAddr, pstPrivHeapAlloc->bTailAlloc);
}

static MI_S32 MI_SYS_IOCTL_PrivateDevChnHeapFree(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SYS_PrivateDevChnHeapFree_t *pstPrivHeapFree = (MI_SYS_PrivateDevChnHeapFree_t *)ptr;

    AUTO_LOCK(env, mutex);
    return MI_SYS_IMPL_PrivateDevChnHeapFree(pstPrivHeapFree->eModule, pstPrivHeapFree->u32DevId, pstPrivHeapFree->s32ChnId, pstPrivHeapFree->phyAddr);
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
    [E_MI_SYS_CMD_CONF_DEV_PUB_POOLS] = MI_SYS_IOCTL_ConfDevPubPools,
    [E_MI_SYS_CMD_REL_DEV_PUB_POOLS] = MI_SYS_IOCTL_RelDevPubPools,
    [E_MI_SYS_CMD_CONF_GLO_PUB_POOLS] = MI_SYS_IOCTL_ConfGloPubPools,
    [E_MI_SYS_CMD_REL_GLO_PUB_POOLS] = MI_SYS_IOCTL_RelGloPubPools,
    [E_MI_SYS_CMD_SET_VDEC_USE_VBPOOL_FLAG] = MI_SYS_IOCTL_Set_Vdec_UseVbPool_Flag,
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
    [E_MI_SYS_CMD_SET_CHN_OUTPUT_PORT_USER_FRC] = MI_SYS_IOCTL_SetChnOutputPortUserFrc,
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

static void mi_sys_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
    CamOsTsemInit(&mi_sys_process_connect, 1);
    MI_SYS_IMPL_InitEarly();
    MI_SYS_IMPL_Init();
    MI_COMMON_CreatePollDev();
    mma_heap_ctrl_file = proc_create_data("reserve_2_free", 0640, MI_DEVICE_GetSelfDir(), &mi_device_mma_heap_file_ops, mma_heap_file);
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
    MI_SYS_IMPL_Exit();
    CamOsTsemUp(&mi_sys_process_connect);
}

MI_MODULE_DECLARE(sys, "20220607095135", ioctl_table, E_MI_SYS_CMD_MAX, mi_sys_insmod, mi_sys_process_init, mi_sys_process_exit, mi_sys_resume, mi_sys_suspend);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("colin.hu <colin.hu@sigmastar.com.cn>");
