#include "cam_os_wrapper.h"
#include <linux/mman.h>
#include <linux/delay.h>
#include <linux/module.h>
#include <linux/rwsem.h>
#include <linux/spinlock.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/mm.h>
#include <linux/fs.h>
#include <linux/sched.h>
#include <linux/kthread.h>
#include <linux/wait.h>
#include <linux/uaccess.h>
#include <linux/seq_file.h>
#include <linux/proc_fs.h>
#include <linux/file.h>
#include <linux/string.h>

#include "mdrv_mma_heap.h"
#include "mi_sys_internal_ring_pool_utility.h"
#include "ms_msys.h"
#include "ms_platform.h"
#include "mdrv_miu.h"

#include "mi_sys_internal.h"
#include "mi_sys_impl.h"
#include "mi_sys_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_gfx_datatype.h"
#include "mi_sys_ext_gfx.h"
#include "mi_sys_inferenceGraph.h"
#include "mi_sys_chunk_impl.h"
#include "mi_sys_meta_impl.h"
#include "mi_sys_mma_heap_impl.h"
#include "mi_syscfg_datatype.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "mi_sys_log_impl.h"
#include "mi_sys_debug.h"
#include "drv_proc_ext_k.h"
#include "mi_syscfg.h"
#include "drv_proc_ext.h"

#define __MI_SYS_MAGIC_NUM__ 0x4d535953
#define __MI_SYS_DEVPASS_MAGIC_NUM__ 0x4d504153
#define __MI_SYS_DEVCHN_MAGIC_NUM__ 0x4d43484e
#define __MI_SYS_CHNPASS_MAGIC_NUM__ 0x4d434153
#define __MI_SYS_INPUTPORT_MAGIC_NUM__ 0x4d5f494e
#define __MI_SYS_OUTPORT_MAGIC_NUM__ 0x4d4f5554
#define __MI_SYS_ALLOCATOR_MAGIC_NUM__ 0x4d414c43
#define __MI_SYS_COLLECTION_MAGIC_NUM__ 0x4d434f4c
#define __MI_SYS_CMDQ_MAGIC_NUM__ 0x434d4451

#define MI_SYS_MAX_DEV_PASS_CNT 4
#define MI_SYS_INVALID_PORT 0xFFFF
#define MI_SYS_MODULE_PREFIX_NAME_LENGTH 12

#define MI_SYS_PERF_STATIC_CALL(line, pstPerfChnPass, eOps, u32InfoNs, name, call) do { \
    MI_U64 u64BegTickInNs = mi_sys_get_boot_time_in_ns(); \
    MI_U32 u32DiffNs; \
    call; \
    u32DiffNs = mi_sys_get_boot_time_in_ns() - u64BegTickInNs; \
    _MI_SYS_IMPL_StaticChnPassPerf(pstPerfChnPass, eOps, u32DiffNs); \
    if (u32DiffNs >= 200000000) \
        DBG_WRN(line, "%s costs %dus[M%d:D%d:P%d]\n", name, u32DiffNs / 1000, \
                (pstPerfChnPass)->pstDevPass->pstModDev->eModuleId, (pstPerfChnPass)->pstDevPass->pstModDev->u32DevId, \
                (pstPerfChnPass)->pstDevPass->s32PassId); \
    else if (u32DiffNs >= (u32InfoNs)) \
        DBG_API(line, "%s costs %dus[M%d:D%d:P%d]\n", name, u32DiffNs / 1000, \
                 (pstPerfChnPass)->pstDevPass->pstModDev->eModuleId, (pstPerfChnPass)->pstDevPass->pstModDev->u32DevId, \
                 (pstPerfChnPass)->pstDevPass->s32PassId); \
} while (0)

#define MI_SYS_THREAD_NAME_LENGTH 16
#define __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ 0x484d4d41
#define MI_SYS_USER_PRIVATE_MAGIC 0x4d495f53
#define INVALID_PHY_ADDR 0xFFFFFFFFUL
#define __MI_SYS_BUFINFO_MAGIC_NUM__ 0x4d4e0000
#define MI_SYS_MAGIC_NUM(u32BufInfo) ((u32BufInfo) & 0xffff0000)
#define MI_SYS_BUFINFO_CHN_BUF(u32BufInfo) (((u32BufInfo) >> 15) & 1)
#define MI_SYS_BUFINFO_MODID(u32BufInfo) (((u32BufInfo) >> 9) & 0x3f)
#define MI_SYS_BUFINFO_DEVID(u32BufInfo) (((u32BufInfo) >> 6) & 0x7)
#define MI_SYS_BUFINFO_CHNID(u32BufInfo) ((u32BufInfo) & 0x3f)

extern CamOsMemCache_t mi_sys_mma_allocation_cachep;
extern CamOsMemCache_t g_mi_sys_chunk_cachep;
extern CamOsMemCache_t mi_sys_meta_allocation_cachep;
extern struct CamOsListHead_t g_mma_heap_list;
extern CamOsTsem_t g_mma_list_semlock;
extern MI_BOOL g_mmu_mma_enable;
extern struct MMA_BootArgs_Config mma_config[MAX_MMA_AREAS];
extern int mstar_driver_boot_mma_buffer_num;
extern struct MMA_BootArgs_Config mmap_reserved_config[];
extern int mstar_driver_boot_mmap_reserved_buffer_num;
void _MI_SYS_IMPL_Proc_Sys_Debug_Register(void);
void _MI_SYS_IMPL_Proc_Sys_Debug_UnRegister(void);
extern int MI_SYS_Is_InsmodModule(const char *name) __attribute__((weak));
void _MI_SYS_MMU_Callback(unsigned int u32IrqStatus, unsigned short u16PhyAddrEntry, unsigned short u16ClientId, unsigned char u8IsWriteCmd);
extern CamOsTsem_t g_mi_sys_mma_heap_phy_hash_semalock;
extern MI_BOOL g_bHwSupportMmu;
extern CamOsTsem_t g_mi_sys_user_map_hash_semphore;
extern CamOsTsem_t g_miSysTsem_hw_timer;
extern CamOsSpinlock_t g_miSysspinlock_hw_timer;
extern CamOsTcond_t _mi_sys_rw_lock_waitqueue;
extern CamOsSpinlock_t _mi_sys_rw_spinlock;
extern int g_kprotect_enabled;
extern void Chip_Flush_CacheAll(void);
extern char *default_config_path;
#define MI_SYS_VERSION_STRING "Sigmastar Module version: project_commit.63bd14f sdk_commit.e39ce17 build_time.20200312151935"
#define MI_SYS_MMA_HEAP_NAME_MAX_LEN 64
extern MI_SYS_DRV_HANDLE g_hSysDrv;
#define MI_SYS_IMI_PHY_ADDR_START 0x30000000ULL
#define MI_SYS_IMI_PHY_ADDR_END 0x80000000ULL
#define MI_SYS_INTERNAL_CALLER 0x4d495f53
#define __MI_SYS_DIRECTBUFTASK_MAGIC_NUM__ 0x454534b
#define MI_SYS_SIDEBAND_MSG_ACKED(u64SidebandMsg) ((u64SidebandMsg) & (1ULL << 60))
#define MI_SYS_BUF_CLEAR_WHOLE_FLAG 0x10

MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void);
MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *func);
MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *file);
int MI_COMMON_Print(const char *fmt, ...);

static inline MI_U16 _mi_sys_lcm(MI_U16 value1, MI_U16 value2);
MI_S32 MI_COMMON_CreatePoll(MI_COMMON_PollFile_t **ppstPollFile, MI_COMMON_PollFlag_e (*fState)(MI_COMMON_PollFile_t *),
                            void (*fRelease)(MI_COMMON_PollFile_t *));
MI_S32 MI_COMMON_PollPut(struct file *filp);
void MI_COMMON_PollDetach(MI_COMMON_PollFile_t **ppstPollFile);
MI_BOOL bInternalBusExchgmode(MI_SYS_BindType_e eBindType);
MI_BOOL bLowLatencyKickOff(MI_SYS_BindType_e eBindType);
MI_BOOL bRecurKickOffNextStage(MI_SYS_BindType_e eBindType);
static inline MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetOutputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
static inline MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
static inline MI_SYS_DevChn_t *_MI_SYS_IMPL_GetChannelByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId);
static inline char *mi_strndup(MI_U8 *pu8MMAHeapName, size_t u32MaxLen);
void _MI_SYS_IMPL_UserPutInputPortBuf_Ref_CB(MI_SYS_BufRef_t *pstBufRef, void *pCBData);
void _MI_SYS_IMPL_OutputPortOnBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData);
void _MI_SYS_IMPL_InputPortOnPipeInBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData);
void _MI_SYS_IMPL_InputPortOnUserInjectBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData);
void _MI_SYS_IMPL_OutputUsrBufOnBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData);
void _MI_SYS_IMPL_OnAllocationFreeCB(MI_SYS_BufferAllocation_t *allocation);
static MI_BOOL _MI_SYS_IMPL_TryDetachOutputBufs(MI_SYS_OutputPort_t *pstOutputPort);
static void _MI_SYS_IMPL_Ouputport_wrapper_allocation_on_release(MI_SYS_BufferAllocation_t *pst_allocation);
MI_S32 _MI_SYS_IMPL_UnMmapUserVirAddr(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bFlushCache);
MI_S32 _MI_SYS_IMPL_MmapToUserVirAddr(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bFlushCache);
MI_S32 _MI_SYS_IMPL_Munmap_BufToUser(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bFlushCache);
MI_S32 _MI_SYS_IMPL_Mmap_BufToUser(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bCache)
{
    MI_U64 u64Offset;
    void *pVirAddr = NULL;
    MI_PHY phyAddr;
    MI_U32 u32BufSize;

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        phyAddr = pstBufRef->bufinfo.stRawData.phyAddr;
        u32BufSize = pstBufRef->bufinfo.stRawData.u32BufSize;
        MI_SYS_IMPL_Mmap(phyAddr, u32BufSize, &pVirAddr, bCache);
        pstBufRef->bufinfo.stRawData.pVirAddr = pVirAddr;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        phyAddr = pstBufRef->bufinfo.stMetaData.phyAddr;
        u32BufSize = pstBufRef->bufinfo.stMetaData.u32Size;
        MI_SYS_IMPL_Mmap(phyAddr, u32BufSize, &pVirAddr, bCache);
        pstBufRef->bufinfo.stMetaData.pVirAddr = pVirAddr;
    }
    else
    {
        phyAddr = pstBufRef->bufinfo.stFrameData.phyAddr[0];
        u32BufSize = pstBufRef->bufinfo.stFrameData.u32BufSize;
        MI_SYS_IMPL_Mmap(phyAddr, u32BufSize, &pVirAddr, bCache);
        pstBufRef->bufinfo.stFrameData.pVirAddr[0] = pVirAddr;

        if (pVirAddr && pstBufRef->bufinfo.stFrameData.phyAddr[1])
        {
            u64Offset = pstBufRef->bufinfo.stFrameData.phyAddr[1] - pstBufRef->bufinfo.stFrameData.phyAddr[0];
            pstBufRef->bufinfo.stFrameData.pVirAddr[1] = pVirAddr + u64Offset;

            if (pstBufRef->bufinfo.stFrameData.phyAddr[2])
            {
                u64Offset = pstBufRef->bufinfo.stFrameData.phyAddr[2] - pstBufRef->bufinfo.stFrameData.phyAddr[0];
                pstBufRef->bufinfo.stFrameData.pVirAddr[2] = pVirAddr + u64Offset;
            }
        }
    }

    if (!pVirAddr)
    {
        DBG_ERR(717, "pVirAddr == NULL\n");
        return MI_ERR_SYS_FAILED;
    }
    DBG_EXIT_OK(721);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void **ppBufHandle, MI_BOOL bCache);
MI_S32 MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache);
static inline MI_S32 _MI_SYS_IMPL_CheckInputOutputBindCoherence(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort);
static inline MI_BOOL _MI_SYS_IMPL_CheckBufConfValid(MI_SYS_BufConf_t *pstBufConf);
static void _mi_sys_InitBufExtraConf(MI_SYS_FrameBufExtraConfig_t *pstFrameBufExtConf);
static void _MI_SYS_IMPL_SetPortBufName(MI_SYS_DevChn_t *pstDevChn, void *pstPort, MI_U8 type);
static void _MI_SYS_IMPL_InitInputPort(MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32PortIndex, MI_SYS_InputPort_t *pstInputPort);
MI_U32 MI_SYS_IMPL_GetNewPulseFifoInputQueueCnt(MI_SYS_InputPort_t *pstInputPort);
MI_U32 MI_SYS_IMPL_GetNextTodoPulseFifoInputQueueCnt(MI_SYS_InputPort_t *pstInputPort);
MI_U32 MI_SYS_IMPL_GetCurWorkingFifoInputQueueCnt(MI_SYS_InputPort_t *pstInputPort);
MI_U32 MI_SYS_IMPL_GetWorkingInputTaskCnt(MI_SYS_InputPort_t *pstInputPort);
MI_U32 MI_SYS_IMPL_GetLazzyRewindInputTaskCnt(MI_SYS_InputPort_t *pstInputPort);
MI_U32 MI_SYS_IMPL_GetWorkingOutputTaskCnt(MI_SYS_OutputPort_t *pstOutputPort);
MI_U32 MI_SYS_IMPL_GetFinishedOutputTaskCnt(MI_SYS_OutputPort_t *pstOutputPort);
MI_S32 _MI_SYS_IMPL_DeInitInputPort(MI_SYS_InputPort_t *pstInputPort);
MI_S32 _MI_SYS_IMPL_DeInitOutputPort(struct MI_SYS_OutputPort_s *pstOutputPort);
MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetInputportPeer(MI_SYS_InputPort_t *pstInputPort);
static inline MI_SYS_BindType_e _MI_SYS_IMPL_FilterBindTypePossibilityMask_NoLock(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BindType_e eBindTypeMask);
MI_S32 _MI_SYS_IMPL_BindChannelPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate, MI_SYS_BindType_e eBindTypeMask, MI_U32 u32BindParam, MI_BOOL bInternalBind);
void MI_SYS_IMPL_FlushRingOutputBuf(MI_SYS_InputPort_t *pstInputPort, const char *caller);
MI_S32 _MI_SYS_IMPL_UnBindChannelPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort);
static void _MI_SYS_IMPL_InitOutputPort(MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32PortIndex, MI_SYS_OutputPort_t *pstOutputPort);
MI_S32 _MI_SYS_IMPL_ReleaseOutputPort(MI_SYS_OutputPort_t *pstOutputPort);
static MI_S32 _MI_SYS_CreateThread(CamOsThread *pstTaskHandle, int (*pfnStartRoutine)(void *), void *pArg, char *szName);
static void _MI_SYS_DestroyThread(CamOsThread *pstTaskHandle);
static MI_S32 _MI_SYS_CreateDevPassThread(MI_SYS_ModDev_t *pstModDev);
static MI_S32 _MI_SYS_DestroyDevPassThread(MI_SYS_ModDev_t *pstModDev);
static MI_S32 _MI_SYS_IMPL_InitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev, mi_sys_DevPassOpsInfo_t *pstDevPassOps);
static MI_S32 _MI_SYS_IMPL_DeInitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev);
static MI_S32 _MI_SYS_IMPL_InitChnPass(MI_SYS_DevChn_t *pstDevChn, MI_S32 s32PassId, mi_sys_ModuleDevInfo_t *pstModuleInfo);
static void _MI_SYS_IMPL_DeInitChnPass(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_DevChn_t *pstDevChn);
MI_S32 _MI_SYS_IMPL_InitChannel(MI_SYS_DevChn_t *pstDevChn, MI_SYS_ModDev_t *pstModDev, mi_sys_ModuleDevInfo_t *pstModuleInfo);
void _MI_SYS_IMPL_DeinitChannel(MI_SYS_DevChn_t *pstDevChn);
static MI_BOOL _MI_SYS_IMPL_IsOutputPortEnabled(MI_SYS_OutputPort_t *pstOutputPort);
static MI_BOOL _MI_SYS_IMPL_IsInputPortEnabled(MI_SYS_InputPort_t *pstInputPort);
void _MI_SYS_IMPL_DupBufrefIntoDrvBkRefQueue(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufRef_t *pstBufRef);
void _MI_SYS_IMPL_DupBufrefIntoOutputFifoQueue(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufRef_t *pstBufRef);
void _MI_SYS_IMPL_DupBufrefIntoBindInQueue(MI_SYS_InputPort_t *pstIntputPort, MI_SYS_BufRef_t *pstBufRef);
void _MI_SYS_IMPL_DupBufrefIntoInjectQueue(MI_SYS_InputPort_t *pstIntputPort, MI_SYS_BufRef_t *pstBufRef);
static inline void _MI_SYS_IMPL_AddToListTail(MI_SYS_BufRef_t *pstBufRef, struct CamOsListHead_t *pListHead, size_t nlist_mem_offset, MI_BOOL bCheckChnIdCoherence);
static inline void _MI_SYS_IMPL_AddToListHead(MI_SYS_BufRef_t *pstNewBufRef, struct CamOsListHead_t *pListHead, size_t nlist_mem_offset, MI_BOOL bCheckChnIdCoherence);
MI_S32 _MI_SYS_IMPL_InputPortRewindBuf(MI_SYS_BufRef_t *pstBufRef);
static inline void _MI_SYS_IMPL_FlushNReleaseBuf(MI_SYS_BufRef_t *pstBufRef);
static MI_S32 _MI_SYS_IMPL_InputPortFinishBuf(MI_SYS_BufRef_t *pstBufRef);
static MI_S32 _MI_SYS_IMPL_OutputPortRewindBuf(MI_SYS_BufRef_t *pstBufRef);
static inline MI_S32 _MI_SYS_IMPL_CopyBufinfoFromUsr(MI_SYS_BufInfo_t *pstInternalBufInfo, MI_SYS_BufInfo_t *pstUsrBufInfo);
MI_SYS_BufRef_t *_MI_SYS_IMPL_AllocBufDefaultPolicy(struct MI_SYS_DevChn_s *pstDevChn, struct MI_SYS_BufConf_s *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U8 *buf_name);
MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortInfo(MI_SYS_ChnPort_t *pstChnPort);
MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetOutputPortInfo(MI_SYS_ChnPort_t *pstChnPort);
MI_SYS_BufRef_t *_MI_SYS_IMPL_UserGetOutputPortBuf(MI_SYS_ChnPort_t *pstChnPort);
MI_S32 _MI_SYS_IMPL_MemCacheCreate(void);
MI_S32 _MI_SYS_IMPL_MemCacheDestroy(void);
static MI_S32 _MI_SYS_IMPL_MmaHeapInit(void);
static MI_S32 _MI_SYS_IMPL_MmaHeapExit(void);
MI_SYS_BufRef_t *_MI_SYS_IMPL_UserGetInputPortBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConfig, MI_S32 s32TimeOutMs);
static MI_S32 MI_SYS_getHZ_info(void);
static char *parese_Cmdline(char *str);
static MI_S32 parse_miuprotect_file(void);
MI_S32 MI_SYS_IMPL_Init(void);
MI_S32 MI_SYS_IMPL_InitEarly(void);
MI_S32 MI_SYS_IMPL_Exit(void);
MI_S32 MI_SYS_IMPL_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate);
MI_S32 MI_SYS_IMPL_BindChnPort2(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate, MI_SYS_BindType_e eBindType, MI_U32 u32BindParam);
MI_S32 MI_SYS_IMPL_BindAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId);
MI_S32 MI_SYS_IMPL_UnBindAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId);
MI_S32 MI_SYS_IMPL_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort);
MI_S32 MI_SYS_IMPL_EnsureOutportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U32 u32BkRefFifoDepth);
MI_S32 MI_SYS_IMPL_InjectBuf(MI_SYS_BUF_HANDLE handle, MI_SYS_ChnPort_t *pstChnInputPort);
MI_S32 MI_SYS_IMPL_GetVersion(MI_SYS_Version_t *pstVersion);
MI_S32 MI_SYS_IMPL_GetCurPts(MI_U64 *pu64Pts);
MI_S32 MI_SYS_IMPL_InitPtsBase(MI_U64 u64PtsBase);
MI_S32 MI_SYS_IMPL_SyncPts(MI_U64 u64Pts);
MI_S32 MI_SYS_IMPL_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCaChe);
MI_S32 MI_SYS_IMPL_Munmap(void *pVirtualAddress, MI_U32 u32Size);
MI_S32 MI_SYS_IMPL_FlushInvCache(void *va, MI_U32 u32Size);
MI_S32 MI_SYS_IMPL_SetReg(MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask);
MI_S32 MI_SYS_IMPL_GetReg(MI_U32 u32RegAddr, MI_U16 *pu16Value);
MI_S32 MI_SYS_IMPL_SetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U8 *pu8MMAHeapName);
MI_S32 MI_SYS_IMPL_GetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, void *data, MI_U32 u32Length);
MI_S32 MI_SYS_IMPL_GetBindbyDest(MI_SYS_ChnPort_t *pstChnInputPort, MI_SYS_ChnPort_t *pstChnOutputPort);
MI_S32 MI_SYS_IMPL_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth);
MI_S32 MI_SYS_IMPL_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 *pu32UserFrameDepth, MI_U32 *pu32BufQueueDepth);
MI_S32 MI_SYS_IMPL_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U32 u32ExtraFlags);
MI_S32 MI_SYS_IMPL_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle);
MI_S32 MI_SYS_IMPL_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_S32 s32TimeOutMS, MI_U32 u32ExtraFlags);
MI_S32 MI_SYS_IMPL_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf);
MI_S32 _MI_SYS_IMPL_ConfigDevChnPrivateMMAHeap(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize);
MI_S32 _MI_SYS_IMPL_ConfigChnPortBufPrivateMMAHeap(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_U32 u32ChnId, MI_U32 u32Port, MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize);
MI_S32 MI_SYS_IMPL_ConfigPrivateMMAPool(MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf);
MI_S32 MI_SYS_IMPL_PrivateDevChnHeapAlloc(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc);
MI_S32 MI_SYS_IMPL_PrivateDevChnHeapFree(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_PHY phyAddr);
MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, struct proc_dir_entry *proc_dir_entry);
MI_S32 MI_SYS_IMPL_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle);
MI_S32 MI_SYS_IMPL_RegistCommand(MI_U8 *u8Cmd, MI_U8 u8MaxPara, MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *), MI_SYS_DRV_HANDLE hHandle);
static inline void _mi_sys_mergeBufExtraRequirement(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_SYS_FrameBufExtraConfig_t *pstSrcConf);
static inline void _mi_sys_setBufClearFlag(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_BOOL bClear);
static inline MI_SYS_FrameData_PhySignalType _MI_SYS_IMPL_GetFramePhySignalType(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_Allocator_t **ppstHWRingBufCusBufAllocator);
static MI_S32 _MI_SYS_IMPL_OutputPortFinishBuf(MI_SYS_BufRef_t *pstBufRef);
static MI_SYS_BufInfo_t *_MI_SYS_IMPL_GetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufConf_t *pstBufConfig, MI_BOOL *pbBlockedByRateCtrl);
static MI_S32 _MI_SYS_IMPL_PrepareOutputTaskBuf(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnInputTaskInfo_t
                                        *pstInputTask, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask,
                                        mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig);
static MI_S32 MI_SYS_IMPL_FinishAndReleaseOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask);
MI_S32 MI_SYS_IMPL_DropAndReleaseOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
static inline MI_S32 _MI_SYS_IMPL_FinishAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline MI_S32 _MI_SYS_IMPL_RewindAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
MI_S32 MI_SYS_IMPL_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo);
MI_S32 MI_SYS_IMPL_MmaAlloc(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr);
MI_S32 MI_SYS_IMPL_MmaAlloc_Timeout(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_U32 u32TimeMs);
MI_S32 MI_SYS_IMPL_MmaFree(MI_PHY phyAddr);
void _MI_SYS_IMPL_ChnInnerBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData);
MI_SYS_BufInfo_t *MI_SYS_IMPL_InnerAllocBufFromVbPool(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32blkSize, MI_PHY *phyAddr);
MI_S32 MI_SYS_IMPL_FreeInnerVbPool(MI_SYS_BufInfo_t *stBufInfo);
void *MI_SYS_IMPL_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache);
void MI_SYS_IMPL_UnVmap(void *pVirtAddr);
MI_S32 MI_SYS_IMPL_IsMmuMma(MI_BOOL *pbMmuMma);
MI_S32 mi_sys_vbpool_allocator_proc_dump_attr(MI_SYS_DEBUG_HANDLE_t handle, void *private);
MI_S32 mi_sys_vbpool_allocator_proc_exec_cmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private);
static inline MI_BOOL _MI_SYS_IMPL_IsInputPortInInputTask(MI_SYS_InputPort_t *pstInputPort, mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
void MI_SYS_IMPL_FlushInputPortTasks(MI_SYS_InputPort_t *pstNextInputPort, const char *caller);
void MI_SYS_IMPL_FlushOutputPortTasks(MI_SYS_OutputPort_t *pstOutputPort, const char *caller);
static inline MI_BOOL _MI_SYS_IMPL_IsOutputPortInOutputTask(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
MI_S32 MI_SYS_IMPL_ConfDevPubPools(MI_ModuleId_e eModule, MI_U32 u32DevId, MI_VB_PoolListConf_t stPoolListConf);
MI_S32 MI_SYS_IMPL_RelDevPubPools(MI_ModuleId_e eModule, MI_U32 u32DevId);
MI_S32 MI_SYS_IMPL_ConfGloPubPools(MI_VB_PoolListConf_t stPoolListConf);
MI_S32 MI_SYS_IMPL_RelGloPubPools(void);
MI_S32 MI_SYS_IMPL_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
MI_S32 MI_SYS_IMPL_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
MI_S32 MI_SYS_IMPL_SetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_SetOutputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear);
MI_S32 MI_SYS_IMPL_SetOutputPortUserFIFOBlockMode(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL mode);
MI_S32 MI_SYS_IMPL_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_SetInputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear);
MI_S32 MI_SYS_IMPL_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
MI_S32 MI_SYS_IMPL_SetInputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 u64SidebandMsg);
MI_S32 MI_SYS_IMPL_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
MI_S32 MI_SYS_IMPL_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId);
MI_S32 MI_SYS_IMPL_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId);
MI_S32 MI_SYS_IMPL_SetInputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32InputportId, mi_sys_Allocator_t *pstUserAllocator);
MI_S32 MI_SYS_IMPL_SetOutputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32OutputportId, mi_sys_Allocator_t *pstUserAllocator);
MI_S32 MI_SYS_IMPL_SetPeerOutputPortCusAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32InputportId, mi_sys_Allocator_t *pstUserAllocator);
MI_S32 MI_SYS_IMPL_MemsetPa(MI_PHY pa, MI_U32 u32Val, MI_U32 u32Lenth);
MI_S32 MI_SYS_IMPL_MemcpyPa(MI_PHY paDst, MI_PHY paSrc, MI_U32 u32Lenth);
MI_S32 MI_SYS_IMPL_BufFillPa(MI_SYS_FrameData_t *pstBuf, MI_U32 u32Val, MI_SYS_WindowRect_t *pstRect);
MI_S32 MI_SYS_IMPL_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect, MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect);
MI_S32 MI_SYS_IMPL_Read_Uuid(MI_U64 *u64Uuid);
mi_sys_Allocator_t *MI_SYS_IMPL_SysmemAllocatorGet(void);
MI_S32 MI_SYS_IMPL_Set_VDEC_VBPool_Flag(MI_U32 VdecVbPoolFlag);
MI_U32 MI_SYS_IMPL_Get_VDEC_VBPool_Flag(void);
static MI_COMMON_PollFlag_e _MI_SYS_IMPL_PollFdState(MI_COMMON_PollFile_t *c);
static void _MI_SYS_IMPL_ReleaseFd(MI_COMMON_PollFile_t *c);
MI_S32 MI_SYS_IMPL_GetPollData(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate);
MI_S32 MI_SYS_IMPL_PutPollData(MI_S32 s32Fd);
MI_PHY MI_SYS_IMPL_Cpu2Miu_BusAddr(MI_PHY cpu_addr);
MI_PHY MI_SYS_IMPL_Miu2Cpu_BusAddr(MI_PHY miu_phy_addr);
MI_SYS_BufferAllocation_t *MI_SYS_IMPL_AllocMMALowLevelBufAllocation(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_SYS_BufConf_t *pstBufConfig);
MI_U32 MI_SYS_IMPL_Gfx_Ops_Callback(mi_sys_ModuleDevGfxOps_t *ops);
static inline void _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(MI_SYS_DevPass_t *pstDevPass, mi_sys_DevPassRTInfo_t *pstRTInfo, MI_BOOL bForceFlush);
static inline MI_BOOL _MI_SYS_AddDevPassToLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t
                                        *pstChnPass, MI_U32 u32InferFrameNumber, MI_S64 s64TaskBufContentTimeStampInNS);
static inline void _MI_SYS_RemoveDevPassFromLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass);
static inline MI_U16 _MI_SYS_IMPL_GetNextSWFence(mi_sys_DevPassRTInfo_t *pstRTInfo);
static inline MI_BOOL _MI_SYS_IMPL_IsInputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline MI_BOOL _MI_SYS_IMPL_IsOutputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
static inline MI_BOOL _MI_SYS_IMPL_InputTaskMayHang(mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline MI_BOOL _MI_SYS_IMPL_OutputTaskMayHang(mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
void MI_IMPL_Notify_PulseBufReady(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);
static mi_sys_TaskStatus_e _MI_SYS_KickOff_InputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline mi_sys_InternalChnInputTaskInfo_t *_MI_SYS_IMPL_BuildChnInputTask(mi_sys_DevPassRTInfo_t *pstRTInfo,
                                        MI_SYS_DevPass_t *pstDevPass, MI_S64 s64LEKickoffTimeInNS, MI_U32 u32ChannelId,
                                        MI_U32 u32InferFrameNumber);
static inline MI_BOOL _MI_SYS_DEVCHN_HWRING(MI_SYS_DevPass_t *pstDevPass, MI_U32 u32ChannelId);
static inline MI_BOOL MI_IMPL_KickOff_DevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId, MI_U32 u32PendingInputTaskQuota, MI_BOOL bNeedToPreProcessInqueueTasks);
MI_BOOL MI_IMPL_KickOff_SyncInferenced_DevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId);
static inline void _MI_SYS_RescursivelyKickoffDMABasedSyncInferOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo);
static inline void _MI_SYS_ProcessDelayTasks_n_KickOff(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstAsyncOutputTask);
MI_S32 MI_SYS_IMPL_EnqueueBufToInputPort(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_BufRef_t *pstBufRef, MI_SYS_InputPort_t *pstCurInputPort, MI_SYS_OutputPort_t *pstPearOutputPort, MI_BOOL bFromUsrInject);
static void MI_SYS_IMPL_ApplyNewFifoBufsToNextToDoQueue(MI_SYS_DevPass_t *pstDevPass, MI_BOOL bDropLastPendingTasks);
static void MI_SYS_IMPL_ApplyNextToDoPulseToCurWorkingQueue(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_BOOL bNeedToBarrier);
MI_BOOL _MI_SYS_IMPL_TryProcessAsyncOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);
static void mi_sys_worker_thread_timeout_monitor(long unsigned int data);
static int mi_sys_internal_async_output_worker_thread(void *pstDevParam);
static inline MI_BOOL _MI_SYS_IMPL_MainWorkerThreadHasJobs(MI_SYS_DevPass_t *pstDevPass, MI_U32 lastISRCnt, MI_BOOL *pbBufTaskPending);
static inline MI_BOOL _MI_SYS_IMPL_SelfThreadDrive(MI_SYS_DevPass_t *pstDevPass);
static int mi_sys_internal_main_worker_thread(void *pstDevParam);
static inline MI_U32 _MI_SYS_Debug_DumpInputTaskFence(MI_SYS_DevPass_t *pstDevPass);
static inline MI_U32 _MI_SYS_Debug_DumpOutputTaskFence(MI_SYS_DevPass_t *pstDevPass);
static inline MI_BOOL _MI_SYS_Try_DequeueInputTaskNoLock(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);
static inline MI_BOOL _MI_SYS_Try_DequeueOutputTaskNoLock(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);
void MI_SYS_IMPL_DequeueInputOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);
void MI_SYS_IMPL_FinishOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId);
void MI_SYS_IMPL_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, MI_S32 s32ChnId);
void _MI_SYS_IMPL_ModuleIdToPrefixName(MI_ModuleId_e eModuleId, char *prefix_name);

CamOsMemCache_t mi_sys_bufref_cachep;
CamOsMemCache_t mi_sys_outputtaskinfo_cachep;
CamOsMemCache_t mi_sys_inputtaskinfo_cachep;

struct CamOsListHead_t mi_sys_global_dev_list;
CamOsTsem_t mi_sys_global_dev_list_semlock;

mi_sys_ModuleDevGfxOps_t mi_sys_gfx_ops;
DECLARE_RWSEM(mi_sys_user_buf_rwsem);  /* a port stays while a program's picture call uses it */
static DEFINE_MUTEX(mi_sys_bind_mutex);  /* taken before mi_sys_user_buf_rwsem: a program binds or unbinds, or a device goes */
DECLARE_RWSEM(mi_sys_gfx_rwsem);  /* mi_gfx stays while one of its functions is used */
MI_BOOL mi_sys_gfx_opened;
static MI_U64 g_pts_base;
static MI_U64 g_pts_base_mono_us;

static MI_U32 u32VdecVbPoolFlag;
MI_BOOL mma_config_exist_max_offset_to_curr_lx_mem;
EXPORT_SYMBOL(mma_config_exist_max_offset_to_curr_lx_mem);
MI_U32 SSTAR_CONFIG_HZ = 0;
EXPORT_SYMBOL(SSTAR_CONFIG_HZ);
static int gSysInitCount;

static struct CamOsListHead_t mi_sys_module_pri_mma_heap_dev_list[E_MI_MODULE_ID_MAX];
static CamOsMutex_t mi_sys_module_pri_mma_heap_dev_list_mute[E_MI_MODULE_ID_MAX];

static struct CamOsListHead_t mi_sys_module_output_pri_mma_heap_dev_list[E_MI_MODULE_ID_MAX];
static CamOsMutex_t mi_sys_module_output_pri_mma_heap_dev_list_mute[E_MI_MODULE_ID_MAX];

static struct CamOsListHead_t mi_sys_user_getbuf_info_list;
static CamOsMutex_t mi_sys_user_getbuf_info_list_mute;

static CamOsTsem_t mi_sys_global_devLastCmdqLock;
static CamOsTsem_t mi_sys_global_SysInit;

static struct CamOsHListHead_t g_mi_sys_mmu_mma_heap_ker_vir_hash[256];
CamOsTsem_t g_mi_sys_mmu_mma_heap_ker_vir_hash_semalock;

static inline MI_U16 _mi_sys_lcm(MI_U16 value1, MI_U16 value2)
{
    MI_U16 r;
    MI_U16 num1;
    MI_U16 num2;

    if (value1 == value2)
        return value2;
    if (value1 == 0)
        return value2;
    if (value2 == 0)
        return value1;

    if (value1 < value2)
    {
        num1 = value2;
        num2 = value1;
    }
    else
    {
        num1 = value1;
        num2 = value2;
    }

    while (num2 != 0)
    {
        r = num1 % num2;
        num1 = num2;
        num2 = r;
    }

    return value1 * value2 / num1;
}

MI_BOOL bInternalBusExchgmode(MI_SYS_BindType_e eBindType)
{
    return eBindType == E_MI_SYS_BIND_TYPE_REALTIME;
}

MI_BOOL bLowLatencyKickOff(MI_SYS_BindType_e eBindType)
{
    return eBindType != E_MI_SYS_BIND_TYPE_FRAME_BASE;
}

MI_BOOL bRecurKickOffNextStage(MI_SYS_BindType_e eBindType)
{
    if (eBindType == E_MI_SYS_BIND_TYPE_SW_LOW_LATENCY)
        return FALSE;
    return TRUE;
}

static inline MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetOutputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(308, !pstModDev || pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(309, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
    MI_SYS_BUG_ON(310, u32ChnId >= pstModDev->u32DevChnNum);

    DBG_INFO(312, "u32ChnId:%d, s32PassId:%d, u32PortId:%d\n", u32ChnId, s32PassId, u32PortId);

    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON(315, !pstDevChn || pstDevChn->u32MagicNumber!=__MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(316, pstModDev->u32DevPassNum < 1);

    if (s32PassId < 0)
    {
        s32PassId = pstModDev->u32DevPassNum - 1;
    }
    else
    {
        MI_SYS_BUG_ON(321, s32PassId >= pstModDev->u32DevPassNum);
    }

    pstChnPass = &pstDevChn->astChnPass[s32PassId];
    MI_SYS_BUG_ON(324, !pstChnPass || pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(325, u32PortId >= pstChnPass->u32OutputPortNum);

    pstOutputPort = &pstChnPass->pstOutputPorts[u32PortId];
    MI_SYS_BUG_ON(328, !pstOutputPort || pstOutputPort->u32MagicNumber!=__MI_SYS_OUTPORT_MAGIC_NUM__);

    return pstOutputPort;
}

static inline MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(340, !pstModDev || pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(341, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
    MI_SYS_BUG_ON(342, u32ChnId >= pstModDev->u32DevChnNum);

    DBG_INFO(344, "u32ChnId:%d, s32PassId:%d, u32PortId:%d\n", u32ChnId, s32PassId, u32PortId);

    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON(347, !pstDevChn || pstDevChn->u32MagicNumber!=__MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(349, pstModDev->u32DevPassNum < 1);

    if (s32PassId < 0)
    {
        s32PassId = 0;
    }
    else
    {
        MI_SYS_BUG_ON(354, s32PassId >= pstModDev->u32DevPassNum);
    }

    pstChnPass = &pstDevChn->astChnPass[s32PassId];
    MI_SYS_BUG_ON(357, !pstChnPass || pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(358, u32PortId >= pstChnPass->u32InputPortNum);

    pstInputPort = &pstChnPass->pstInputPorts[u32PortId];
    MI_SYS_BUG_ON(361, !pstInputPort || pstInputPort->u32MagicNumber!=__MI_SYS_INPUTPORT_MAGIC_NUM__);

    return pstInputPort;
}

static inline MI_SYS_DevChn_t *_MI_SYS_IMPL_GetChannelByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId)
{
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(371, !pstModDev || pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(372, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
    MI_SYS_BUG_ON(373, u32ChnId >= pstModDev->u32DevChnNum);

    DBG_INFO(375, "u32ChnId:%d\n", u32ChnId);

    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON(377, !pstDevChn || pstDevChn->u32MagicNumber!=__MI_SYS_DEVCHN_MAGIC_NUM__);

    return pstDevChn;
}

typedef void (*AllocationOnReleaseCB)(struct MI_SYS_BufferAllocation_s *);

static inline char *mi_strndup(MI_U8 *pu8MMAHeapName, size_t u32MaxLen)
{
    size_t len;
    char *duplicatedName;

    len = min(strlen((char *)pu8MMAHeapName), u32MaxLen);

    duplicatedName = CamOsMemAlloc(len + 1);
    if (!duplicatedName)
    {
        DBG_ERR(392, " fail\n");
        return NULL;
    }

    memcpy(duplicatedName, pu8MMAHeapName, len);
    duplicatedName[len] = '\0';

    return duplicatedName;
}

void _MI_SYS_IMPL_UserPutInputPortBuf_Ref_CB(MI_SYS_BufRef_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(410, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    val = CamOsAtomicDecReturn(&pstInputPort->usrLockedInjectBufCnt);
    MI_SYS_BUG_ON(413, val <0);
    CamOsTcondSignalAll(&pstInputPort->inputBufCntWaitqueue);
}

void _MI_SYS_IMPL_OutputPortOnBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData)
{
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pCBData;

    MI_SYS_BUG_ON(419, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    if (CamOsAtomicDecReturn(&pstOutputPort->pipeBufCnt) == 0)
        wake_up_all(&pstOutputPort->stBufClearWait);
}

static MI_BOOL _MI_SYS_IMPL_InputPortIsClear(MI_SYS_InputPort_t *pstInputPort)
{
    return !CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt) && !CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt);
}

void _MI_SYS_IMPL_InputPortOnPipeInBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(425, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    val = CamOsAtomicDecReturn(&pstInputPort->usrInputPortBufQueuePipeInBufCnt);
    MI_SYS_BUG_ON(428, val <0);
    if (_MI_SYS_IMPL_InputPortIsClear(pstInputPort))
        wake_up_all(&pstInputPort->stBufClearWait);
}

void _MI_SYS_IMPL_InputPortOnUserInjectBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(434, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    val = CamOsAtomicDecReturn(&pstInputPort->usrInputPortBufQueueInjectBufCnt);
    MI_SYS_BUG_ON(437, val <0);
    if (_MI_SYS_IMPL_InputPortIsClear(pstInputPort))
        wake_up_all(&pstInputPort->stBufClearWait);
    CamOsTcondSignalAll(&pstInputPort->inputBufCntWaitqueue);
}

void _MI_SYS_IMPL_OutputUsrBufOnBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pCBData;

    MI_SYS_BUG_ON(447, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    val = CamOsAtomicDecReturn(&pstOutputPort->usrLockedBufCnt);
    MI_SYS_BUG_ON(451, val<0);
}

void _MI_SYS_IMPL_OnAllocationFreeCB(MI_SYS_BufferAllocation_t *allocation)
{
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)allocation->private2;
    mi_sys_BindChnPort_t stChnPort;
    MI_SYS_BufInfo_t *pstBufInfo = &allocation->stBufInfo;
    void *pVirtAddr;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ModDev_t *pstModDev;
    MI_BOOL bNeedWakeupWorkThread;

    MI_SYS_BUG_ON(467, !pstOutputPort);
    MI_SYS_BUG_ON(468, !pstBufInfo);

    if (pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_ERR(472, "In %s, output magic number[0x%08x] incorrect, maybe you meet race condition between dev unregister & buf release!!!\n",
                __FUNCTION__, pstOutputPort->u32MagicNumber);
        return;
    }

    pstDevPass = pstOutputPort->pstDevPass;
    MI_SYS_BUG_ON(480, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevChn = pstOutputPort->pstChnPass->pstDevChn;
    MI_SYS_BUG_ON(483, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    pstModDev = pstDevChn->pstModDev;
    MI_SYS_BUG_ON(486, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    if (pstDevPass->stPassOpsInfo.OnOutputPortBufRelease)
    {
        stChnPort.eModId = pstModDev->eModuleId;
        stChnPort.u32DevId = pstModDev->u32DevId;
        stChnPort.u32ChnId = pstDevChn->u32ChannelId;
        stChnPort.u32PortId = pstOutputPort->u32PortId;
        stChnPort.u32PassId = pstOutputPort->pstChnPass->s32PassId;
        MI_SYS_BUG_ON(495, stChnPort.u32PortId<0 || stChnPort.u32PortId>=MI_SYS_MAX_OUTPUT_PORT_CNT);

        pVirtAddr = allocation->ops.vmap_kern(allocation);
        MI_SYS_BUG_ON(497, !pVirtAddr);
        pstBufInfo->stMetaData.pVirAddr = pVirtAddr;
        pstDevPass->stPassOpsInfo.OnOutputPortBufRelease(pstModDev, &stChnPort, pstBufInfo);
        allocation->ops.vunmap_kern(allocation);
        pstBufInfo->stMetaData.pVirAddr = NULL;
    }

    bNeedWakeupWorkThread = CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf) >= pstOutputPort->u32OutputPortBufCntQuota;
    CamOsAtomicDecReturn(&pstOutputPort->totalOutputPortInUsedBuf);
    if (bNeedWakeupWorkThread)
    {
        CamOsTcondSignalAll(&pstOutputPort->pstDevPass->input_thread_waitqueue);
        CamOsTcondSignalAll(&pstOutputPort->pstDevPass->output_thread_waitqueue);
    }
}

/* One picture of an output port that is still in use. The picture may be held by another device for longer than
 * the port lives, so it does not point to the port itself. */
typedef struct
{
    struct list_head list;
    MI_SYS_OutputPort_t *pstOutputPort;  /* NULL: the port is gone */
    MI_BOOL bReleasing;
} mi_sys_OutputBufOwner_t;

static LIST_HEAD(mi_sys_output_buf_owner_list);
static DEFINE_SPINLOCK(mi_sys_output_buf_owner_lock);
static DECLARE_WAIT_QUEUE_HEAD(mi_sys_output_buf_owner_wait);

static MI_BOOL _MI_SYS_IMPL_AttachOutputBuf(MI_SYS_BufferAllocation_t *pstAllocation, MI_SYS_OutputPort_t *pstOutputPort)
{
    mi_sys_OutputBufOwner_t *pstOwner = kmalloc(sizeof(*pstOwner), GFP_KERNEL);

    if (!pstOwner)
        return FALSE;
    pstOwner->pstOutputPort = pstOutputPort;
    pstOwner->bReleasing = FALSE;
    pstAllocation->private2 = pstOwner;
    spin_lock(&mi_sys_output_buf_owner_lock);
    list_add_tail(&pstOwner->list, &mi_sys_output_buf_owner_list);
    spin_unlock(&mi_sys_output_buf_owner_lock);
    return TRUE;
}

static void _MI_SYS_IMPL_FreeOutputBufOwner(mi_sys_OutputBufOwner_t *pstOwner)
{
    spin_lock(&mi_sys_output_buf_owner_lock);
    list_del(&pstOwner->list);
    spin_unlock(&mi_sys_output_buf_owner_lock);
    wake_up_all(&mi_sys_output_buf_owner_wait);
    kfree(pstOwner);
}

/* Returns TRUE when no picture refers to the port any more. A picture whose release is running keeps the port. */
static MI_BOOL _MI_SYS_IMPL_TryDetachOutputBufs(MI_SYS_OutputPort_t *pstOutputPort)
{
    mi_sys_OutputBufOwner_t *pstOwner;
    MI_BOOL bDone = TRUE;

    spin_lock(&mi_sys_output_buf_owner_lock);
    list_for_each_entry(pstOwner, &mi_sys_output_buf_owner_list, list)
    {
        if (pstOwner->pstOutputPort != pstOutputPort)
            continue;
        if (pstOwner->bReleasing)
            bDone = FALSE;
        else
            pstOwner->pstOutputPort = NULL;
    }
    spin_unlock(&mi_sys_output_buf_owner_lock);
    return bDone;
}

static void _MI_SYS_IMPL_Ouputport_wrapper_allocation_on_release(MI_SYS_BufferAllocation_t *pst_allocation)
{
    AllocationOnReleaseCB func = (AllocationOnReleaseCB)pst_allocation->private1;
    mi_sys_OutputBufOwner_t *pstOwner = pst_allocation->private2;

    MI_SYS_BUG_ON(519, pst_allocation->ops.OnRelease != _MI_SYS_IMPL_Ouputport_wrapper_allocation_on_release);
    MI_SYS_BUG_ON(520, func == NULL);

    pst_allocation->ops.OnRelease = func;
    spin_lock(&mi_sys_output_buf_owner_lock);
    pstOwner->bReleasing = TRUE;
    pst_allocation->private2 = pstOwner->pstOutputPort;
    spin_unlock(&mi_sys_output_buf_owner_lock);
    if (pst_allocation->private2)
        _MI_SYS_IMPL_OnAllocationFreeCB(pst_allocation);
    _MI_SYS_IMPL_FreeOutputBufOwner(pstOwner);
    pst_allocation->ops.OnRelease(pst_allocation);
}

MI_S32 _MI_SYS_IMPL_UnMmapUserVirAddr(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bFlushCache)
{
    DBG_INFO(529, "pstBufRef:%p\n", pstBufRef);

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (bFlushCache && pstBufRef->bufinfo.stRawData.u32ContentSize)
            MI_SYS_IMPL_FlushInvCache(pstBufRef->bufinfo.stRawData.pVirAddr, pstBufRef->bufinfo.stRawData.u32ContentSize);
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
    }
    else
    {
        if (bFlushCache && pstBufRef->bufinfo.stFrameData.u32BufSize)
            MI_SYS_IMPL_FlushInvCache(pstBufRef->bufinfo.stFrameData.pVirAddr[0], pstBufRef->bufinfo.stFrameData.u32BufSize);
    }

    pstBufRef->pstBufAllocation->ops.unmap_user(pstBufRef->pstBufAllocation);

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        pstBufRef->bufinfo.stRawData.pVirAddr = NULL;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        pstBufRef->bufinfo.stMetaData.pVirAddr = pstBufRef->pstBufAllocation->ops.vmap_kern(pstBufRef->pstBufAllocation);
    }
    else
    {
        pstBufRef->bufinfo.stFrameData.pVirAddr[0] = NULL;
        pstBufRef->bufinfo.stFrameData.pVirAddr[1] = NULL;
        pstBufRef->bufinfo.stFrameData.pVirAddr[2] = NULL;
    }

    return MI_SUCCESS;
}

MI_S32 _MI_SYS_IMPL_MmapToUserVirAddr(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bFlushCache)
{
    MI_U64 u64Offset;
    void *pVirAddr;

    pVirAddr = pstBufRef->pstBufAllocation->ops.map_user(pstBufRef->pstBufAllocation);
    if (!pVirAddr)
    {
        DBG_ERR(573, "failed to map va for pid %d\n");
        return MI_ERR_SYS_FAILED;
    }

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (bFlushCache && pstBufRef->bufinfo.stRawData.u32ContentSize)
            MI_SYS_IMPL_FlushInvCache(pVirAddr, pstBufRef->bufinfo.stRawData.u32ContentSize);
        pstBufRef->bufinfo.stRawData.pVirAddr = pVirAddr;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        pstBufRef->bufinfo.stMetaData.pVirAddr = pVirAddr;
    }
    else
    {
        if (bFlushCache && pstBufRef->bufinfo.stFrameData.u32BufSize)
            MI_SYS_IMPL_FlushInvCache(pVirAddr, pstBufRef->bufinfo.stFrameData.u32BufSize);
        pstBufRef->bufinfo.stFrameData.pVirAddr[0] = pVirAddr;
        if (pstBufRef->bufinfo.stFrameData.phyAddr[1])
        {
            u64Offset = pstBufRef->bufinfo.stFrameData.phyAddr[1] - pstBufRef->bufinfo.stFrameData.phyAddr[0];
            pstBufRef->bufinfo.stFrameData.pVirAddr[1] = (void *)((unsigned long)pVirAddr + (unsigned long)u64Offset);
            if (pstBufRef->bufinfo.stFrameData.phyAddr[2])
            {
                u64Offset = pstBufRef->bufinfo.stFrameData.phyAddr[2] - pstBufRef->bufinfo.stFrameData.phyAddr[0];
                pstBufRef->bufinfo.stFrameData.pVirAddr[2] = (void *)((unsigned long)pVirAddr + (unsigned long)u64Offset);
            }
        }
    }

    DBG_EXIT_OK(607);
    return MI_SUCCESS;
}

MI_S32 _MI_SYS_IMPL_Munmap_BufToUser(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bFlushCache)
{
    void *pVirAddr;
    MI_U32 u32BufSize;

    DBG_INFO(620, "pstBufRef:%p\n", pstBufRef);

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        pVirAddr = pstBufRef->bufinfo.stRawData.pVirAddr;
        u32BufSize = pstBufRef->bufinfo.stRawData.u32BufSize;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        pVirAddr = pstBufRef->bufinfo.stMetaData.pVirAddr;
        u32BufSize = pstBufRef->bufinfo.stMetaData.u32Size;
    }
    else
    {
        pVirAddr = pstBufRef->bufinfo.stFrameData.pVirAddr[0];
        u32BufSize = pstBufRef->bufinfo.stFrameData.u32BufSize;
    }

    if (!pVirAddr)
    {
        DBG_ERR(641, "pVirAddr == NULL\n");
        return MI_ERR_SYS_FAILED;
    }

    if (bFlushCache)
        MI_SYS_IMPL_FlushInvCache(pVirAddr, u32BufSize);
    MI_SYS_IMPL_Munmap(pVirAddr, u32BufSize);

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        pstBufRef->bufinfo.stRawData.pVirAddr = NULL;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        pstBufRef->bufinfo.stMetaData.pVirAddr = NULL;
    }
    else
    {
        pstBufRef->bufinfo.stFrameData.pVirAddr[0] = NULL;
        pstBufRef->bufinfo.stFrameData.pVirAddr[1] = NULL;
        pstBufRef->bufinfo.stFrameData.pVirAddr[2] = NULL;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void
                                        **ppBufHandle, MI_BOOL bCache)
{
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_BufHandleIdrData_t *phBufIdrData;

    phBufIdrData = CamOsMemAlloc(sizeof(MI_SYS_BufHandleIdrData_t));
    if (!phBufIdrData)
    {
        DBG_ERR(733, "Malloc BufIdr Faild\n");
        return MI_ERR_SYS_NOMEM;
    }

    DBG_INFO(737, "pstBufInfo:%p\n", pstBufInfo);
    pstBufRef = CAM_OS_CONTAINER_OF(pstBufInfo, MI_SYS_BufRef_t, bufinfo);
    if (!pstBufRef)
    {
        CamOsMemRelease(phBufIdrData);
        DBG_ERR(742, "Get BufRef Faild\n");
        return MI_ERR_SYS_NOBUF;
    }

    phBufIdrData->eBufType = E_MI_SYS_IDR_BUF_TYPE_MMAP_TO_USER_SPACE;
    phBufIdrData->pstBufRef = pstBufRef;
    phBufIdrData->miSysDrvHandle = miSysDrvHandle;

    if (_MI_SYS_IMPL_Mmap_BufToUser(pstBufRef, bCache) != MI_SUCCESS)
    {
        CamOsMemRelease(phBufIdrData);
        DBG_ERR(754, "Mmap To User Vir Addr Faild\n");
        return MI_ERR_SYS_FAILED;
    }

    *ppBufHandle = phBufIdrData;
    DBG_INFO(759, "ppBufHandle:%p\n", *ppBufHandle);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache)
{
    MI_SYS_BufHandleIdrData_t *pstBufHandleData = (MI_SYS_BufHandleIdrData_t *)pBufHandle;

    DBG_INFO(767, "pstBufHandleData:%p\n", pstBufHandleData);
    MI_SYS_BUG_ON(768, pstBufHandleData->miSysDrvHandle != miSysDrvHandle);
    MI_SYS_BUG_ON(769, pstBufHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_MMAP_TO_USER_SPACE);

    if (_MI_SYS_IMPL_Munmap_BufToUser(pstBufHandleData->pstBufRef, bFlushCache) != MI_SUCCESS)
    {
        DBG_ERR(773, "unmmap buf to user faild\n");
        return MI_ERR_SYS_FAILED;
    }

    *ppstBufInfo = &pstBufHandleData->pstBufRef->bufinfo;
    DBG_INFO(778, "bufinfo:0x%x\n", *ppstBufInfo);
    CamOsMemRelease(pstBufHandleData);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_CheckInputOutputBindCoherence(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_S32 find = 0;
    struct CamOsListHead_t *pos;
    MI_SYS_InputPort_t *pstInputportCur;

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        pstInputportCur = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
        if (pstInputportCur == pstInputPort)
        {
            MI_SYS_BUG_ON(797, pstInputportCur->pstBindPeerOutputPort != pstOutputPort);
            find = 1;
            break;
        }
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

    MI_SYS_BUG_ON(803, find == 0);

    return MI_SUCCESS;
}

static inline MI_BOOL _MI_SYS_IMPL_CheckBufConfValid(MI_SYS_BufConf_t *pstBufConf)
{
    MI_BOOL ret = FALSE;

    switch (pstBufConf->eBufType)
    {
        case E_MI_SYS_BUFDATA_RAW:
            if (pstBufConf->stRawCfg.u32Size)
                ret = TRUE;
            break;
        case E_MI_SYS_BUFDATA_FRAME:
            if (pstBufConf->stFrameCfg.u16Width && pstBufConf->stFrameCfg.u16Height
                && pstBufConf->stFrameCfg.eFrameScanMode < E_MI_SYS_FRAME_SCAN_MODE_MAX
                && pstBufConf->stFrameCfg.eFormat < E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
                ret = TRUE;
            break;
        case E_MI_SYS_BUFDATA_META:
            if (pstBufConf->stMetaCfg.u32Size)
                ret = TRUE;
            break;
        default:
            break;
    }

    return ret;
}

static void _mi_sys_InitBufExtraConf(MI_SYS_FrameBufExtraConfig_t *pstFrameBufExtConf)
{
    pstFrameBufExtConf->u16BufHAlignment = 2;
    pstFrameBufExtConf->u16BufVAlignment = 1;
    pstFrameBufExtConf->u16BufChromaAlignment = 1;
    pstFrameBufExtConf->bClearPadding = FALSE;
}

static void _MI_SYS_IMPL_SetPortBufName(MI_SYS_DevChn_t *pstDevChn, void *pstPort, MI_U8 type)
{
    MI_U8 *name;
    MI_U16 strLen;
    char modStr[20];

    MI_SYS_BUG_ON(849, !pstDevChn || !pstPort);

    _MI_SYS_IMPL_ModuleIdToPrefixName(pstDevChn->pstModDev->eModuleId, modStr);
    if (type == 0)
    {
        MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pstPort;

        name = pstInputPort->u8PortBufName;
        strLen = sizeof(pstInputPort->u8PortBufName);
        CamOsSnprintf((char *)name, strLen, "%s%d-%s%d-%d", modStr + 3, pstDevChn->pstModDev->u32DevId, "in",
                      pstDevChn->u32ChannelId, pstInputPort->u32PortId);
    }
    else
    {
        MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pstPort;

        name = pstOutputPort->u8PortBufName;
        strLen = sizeof(pstOutputPort->u8PortBufName);
        CamOsSnprintf((char *)name, strLen, "%s%d-%s%d-%d", modStr + 3, pstDevChn->pstModDev->u32DevId, "out",
                      pstDevChn->u32ChannelId, pstOutputPort->u32PortId);
    }
}

static void _MI_SYS_IMPL_InitInputPort(MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32PortIndex, MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(881, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);

    memset(pstInputPort, 0, sizeof(*pstInputPort));
    mi_sys_init_buf_queue(&pstInputPort->stDumpBindInBufQueue, pstChnPass->pstDevChn->pstModDev->eModuleId,
                          MI_SYS_QUEUE_ID_BIND_INPUT, pstChnPass->pstDevChn->pstModDev->u32DevId,
                          pstChnPass->pstDevChn->u32ChannelId, pstChnPass->s32PassId, u32PortIndex, 0);
    mi_sys_init_buf_queue(&pstInputPort->stDumpInjectBufQueue, pstChnPass->pstDevChn->pstModDev->eModuleId,
                          MI_SYS_QUEUE_ID_USR_INJECT, pstChnPass->pstDevChn->pstModDev->u32DevId,
                          pstChnPass->pstDevChn->u32ChannelId, pstChnPass->s32PassId, u32PortIndex, 0);
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->stBindRelationShipList);
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->cur_working_input_queue);
    pstInputPort->pstBindPeerOutputPort = NULL;
    pstInputPort->bPortEnable = FALSE;
    pstInputPort->u32MagicNumber = __MI_SYS_INPUTPORT_MAGIC_NUM__;
    pstInputPort->u64SidebandMsg = 0;
    pstInputPort->pstCusBufAllocator = NULL;
    pstInputPort->u32PortId = u32PortIndex;
    CamOsAtomicSet(&pstInputPort->usrLockedInjectBufCnt, 0);
    CamOsAtomicSet(&pstInputPort->usrInputPortBufQueueInjectBufCnt, 0);
    CamOsAtomicSet(&pstInputPort->usrInputPortBufQueuePipeInBufCnt, 0);
    CamOsTcondInit(&pstInputPort->inputBufCntWaitqueue);
    CamOsTsemInit(&pstInputPort->stPortStateSemlock, 1);
    init_waitqueue_head(&pstInputPort->stBufClearWait);
    pstInputPort->stBindParam.u32HWRingLineCnt = 0;
    pstInputPort->u32LastStaticDelayTotalMS = 0;
    pstInputPort->u32LastStaticDelayTotalCnt = 0;
    pstInputPort->u32StaticDelayAccmMS = 0;
    pstInputPort->u32StaticDelayAccmCnt = 0;
    pstInputPort->bBindValid = FALSE;
    _MI_SYS_IMPL_SetPortBufName(pstChnPass->pstDevChn, pstInputPort, 0);
    pstInputPort->pstChnPass = pstChnPass;
    pstInputPort->pstDevPass = pstChnPass->pstDevPass;
    _mi_sys_InitBufExtraConf(&pstInputPort->stInputBufExtraConf);
    MI_SYS_InferGraph_InitInputPortDAGInfo(pstInputPort);
}

MI_U32 MI_SYS_IMPL_GetNewPulseFifoInputQueueCnt(MI_SYS_InputPort_t *pstInputPort)
{
    MI_U32 u32Count = 0;
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_BufRef_t *pstTempBufRef;

    CamOsTsemDown(&pstInputPort->pstDevPass->new_pulse_fifo_inputqueque_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstTempBufRef, &pstInputPort->pstDevPass->new_pulse_fifo_inputqueue, list_in_pass)
    {
        if (pstBufRef->pCBData == pstInputPort)
            u32Count++;
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->new_pulse_fifo_inputqueque_semlock);

    return u32Count;
}

MI_U32 MI_SYS_IMPL_GetNextTodoPulseFifoInputQueueCnt(MI_SYS_InputPort_t *pstInputPort)
{
    MI_U32 u32Count = 0;
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_BufRef_t *pstTempBufRef;

    CamOsTsemDown(&pstInputPort->pstDevPass->next_todo_pulse_inputqueque_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstTempBufRef, &pstInputPort->pstDevPass->next_todo_pulse_inputqueue, list_in_pass)
    {
        if (pstBufRef->pCBData == pstInputPort)
            u32Count++;
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->next_todo_pulse_inputqueque_semlock);

    return u32Count;
}

MI_U32 MI_SYS_IMPL_GetCurWorkingFifoInputQueueCnt(MI_SYS_InputPort_t *pstInputPort)
{
    MI_U32 u32Count = 0;
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_BufRef_t *pstTempBufRef;

    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstTempBufRef, &pstInputPort->pstDevPass->cur_working_input_queue, list_in_pass)
    {
        if (pstBufRef->pCBData == pstInputPort)
            u32Count++;
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);

    return u32Count;
}

MI_U32 MI_SYS_IMPL_GetWorkingInputTaskCnt(MI_SYS_InputPort_t *pstInputPort)
{
    MI_U32 u32Count = 0;
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask;
    mi_sys_InternalChnInputTaskInfo_t *pstTempInputTask;

    CamOsTsemDown(&pstInputPort->pstDevPass->input_task_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstTempInputTask, &pstInputPort->pstDevPass->input_working_tasklist, list_in_work_queue)
    {
        if (_MI_SYS_IMPL_IsInputPortInInputTask(pstInputPort, pstInputTask))
            u32Count++;
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->input_task_semlock);

    return u32Count;
}

MI_U32 MI_SYS_IMPL_GetLazzyRewindInputTaskCnt(MI_SYS_InputPort_t *pstInputPort)
{
    MI_U32 u32Count = 0;
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask;
    mi_sys_InternalChnInputTaskInfo_t *pstTempInputTask;

    CamOsTsemDown(&pstInputPort->pstDevPass->lazzy_rewind_inputtask_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstTempInputTask, &pstInputPort->pstDevPass->lazzy_rewind_inputtask_list, list_in_work_queue)
    {
        if (_MI_SYS_IMPL_IsInputPortInInputTask(pstInputPort, pstInputTask))
            u32Count++;
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->lazzy_rewind_inputtask_semlock);

    return u32Count;
}

MI_U32 MI_SYS_IMPL_GetWorkingOutputTaskCnt(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_U32 u32Count = 0;
    mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask;
    mi_sys_InternalChnOutputTaskInfo_t *pstTempOutputTask;

    CamOsTsemDown(&pstOutputPort->pstDevPass->output_task_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstOutputTask, pstTempOutputTask, &pstOutputPort->pstDevPass->output_working_tasklist, list_in_work_queue)
    {
        if (_MI_SYS_IMPL_IsOutputPortInOutputTask(pstOutputPort, pstOutputTask))
            u32Count++;
    }
    CamOsTsemUp(&pstOutputPort->pstDevPass->output_task_semlock);

    return u32Count;
}

MI_U32 MI_SYS_IMPL_GetFinishedOutputTaskCnt(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_U32 u32Count = 0;
    mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask;
    mi_sys_InternalChnOutputTaskInfo_t *pstTempOutputTask;

    CamOsTsemDown(&pstOutputPort->pstDevPass->output_task_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstOutputTask, pstTempOutputTask, &pstOutputPort->pstDevPass->output_finished_tasklist, list_in_work_queue)
    {
        if (_MI_SYS_IMPL_IsOutputPortInOutputTask(pstOutputPort, pstOutputTask))
            u32Count++;
    }
    CamOsTsemUp(&pstOutputPort->pstDevPass->output_task_semlock);

    return u32Count;
}

/* the handles a program holds: a handle leaves the list when it is given back, any other value is refused */
static MI_SYS_BufHandleIdrData_t *_MI_SYS_IMPL_TakeUserBufHandle(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_IDR_BUF_TYPE_e eBufType)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;

    CamOsMutexLock(&mi_sys_user_getbuf_info_list_mute);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstHandleData, &mi_sys_user_getbuf_info_list, list)
    {
        if ((MI_SYS_BUF_HANDLE)pstHandleData == BufHandle && pstHandleData->eBufType == eBufType)
        {
            CAM_OS_LIST_DEL(&pstHandleData->list);
            CamOsMutexUnlock(&mi_sys_user_getbuf_info_list_mute);
            return pstHandleData;
        }
    }
    CamOsMutexUnlock(&mi_sys_user_getbuf_info_list_mute);
    return NULL;
}

static MI_SYS_BUF_HANDLE _MI_SYS_IMPL_FindUserBufHandle(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U32 u32PortId,
                                                        MI_SYS_IDR_BUF_TYPE_e eBufType)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_BUF_HANDLE BufHandle = 0;

    CamOsMutexLock(&mi_sys_user_getbuf_info_list_mute);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstHandleData, &mi_sys_user_getbuf_info_list, list)
    {
        if (pstHandleData->stChnPort.eModId == eModId && pstHandleData->stChnPort.u32DevId == u32DevId
            && pstHandleData->stChnPort.u32ChnId == u32ChnId && pstHandleData->stChnPort.u32PortId == u32PortId
            && pstHandleData->eBufType == eBufType)
        {
            BufHandle = (MI_SYS_BUF_HANDLE)pstHandleData;
            break;
        }
    }
    CamOsMutexUnlock(&mi_sys_user_getbuf_info_list_mute);
    return BufHandle;
}

/* The device is no longer in the list, so a call that starts later does not find its ports. */
static void _MI_SYS_IMPL_WaitUserBufCalls(void)
{
    down_write(&mi_sys_user_buf_rwsem);
    up_write(&mi_sys_user_buf_rwsem);
}

/* a program that waits for room in an input port, without a lock */
typedef struct MI_SYS_InputPortWaiter_s
{
    struct list_head list;
    MI_SYS_InputPort_t *pstInputPort;
    MI_BOOL bClosing;
} MI_SYS_InputPortWaiter_t;

static LIST_HEAD(mi_sys_input_waiter_list);
static DEFINE_SPINLOCK(mi_sys_input_waiter_lock);
static DECLARE_WAIT_QUEUE_HEAD(mi_sys_input_waiter_gone);

static MI_BOOL _MI_SYS_IMPL_InputPortHasRoom(MI_SYS_InputPort_t *pstInputPort)
{
    return CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt) + CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt) < 4;
}

/* Called and left with both locks held; look the port up again afterwards. FALSE: the port closes. */
static MI_BOOL _MI_SYS_IMPL_WaitInputPortRoom(MI_SYS_InputPort_t *pstInputPort, MI_U32 u32TimeOutMs)
{
    MI_SYS_InputPortWaiter_t stWaiter = { .pstInputPort = pstInputPort };
    unsigned long ulBegTick = jiffies, ulTimeOut = msecs_to_jiffies(u32TimeOutMs), ulPassed;

    spin_lock(&mi_sys_input_waiter_lock);
    list_add(&stWaiter.list, &mi_sys_input_waiter_list);
    spin_unlock(&mi_sys_input_waiter_lock);
    up_read(&mi_sys_user_buf_rwsem);
    MI_SYS_IOCTL_Unlock();

    /* in slices: a wake-up can be lost when several programs wait, and a killed program has to end */
    while (!READ_ONCE(stWaiter.bClosing) && !fatal_signal_pending(current) && !_MI_SYS_IMPL_InputPortHasRoom(pstInputPort)
           && (ulPassed = jiffies - ulBegTick) < ulTimeOut)
        CamOsTcondTimedWait(&pstInputPort->inputBufCntWaitqueue, min(jiffies_to_msecs(ulTimeOut - ulPassed), 100U));

    spin_lock(&mi_sys_input_waiter_lock);
    list_del(&stWaiter.list);
    wake_up_all(&mi_sys_input_waiter_gone);
    spin_unlock(&mi_sys_input_waiter_lock);
    MI_SYS_IOCTL_Lock();
    down_read(&mi_sys_user_buf_rwsem);
    return !stWaiter.bClosing;
}

static MI_BOOL _MI_SYS_IMPL_InputPortWaited(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_InputPortWaiter_t *pstWaiter;
    MI_BOOL bWaited = FALSE;

    spin_lock(&mi_sys_input_waiter_lock);
    list_for_each_entry(pstWaiter, &mi_sys_input_waiter_list, list)
    {
        if (pstWaiter->pstInputPort == pstInputPort)
        {
            WRITE_ONCE(pstWaiter->bClosing, TRUE);
            bWaited = TRUE;
        }
    }
    spin_unlock(&mi_sys_input_waiter_lock);
    return bWaited;
}

static void _MI_SYS_IMPL_EndInputPortWaits(MI_SYS_InputPort_t *pstInputPort)
{
    while (_MI_SYS_IMPL_InputPortWaited(pstInputPort))
    {
        CamOsTcondSignalAll(&pstInputPort->inputBufCntWaitqueue);
        wait_event_timeout(mi_sys_input_waiter_gone, !_MI_SYS_IMPL_InputPortWaited(pstInputPort), 1);
    }
}

MI_S32 _MI_SYS_IMPL_DeInitInputPort(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_BufRef_t *pstBufTmp;
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask;
    mi_sys_InternalChnInputTaskInfo_t *pstTempInputTask;

    MI_SYS_BUG_ON(1058, !pstInputPort || pstInputPort->u32MagicNumber!= __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1059, !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1060, !pstInputPort->pstDevPass || pstInputPort->pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1061, !pstInputPort->pstChnPass->pstDevChn || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber!=__MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(1062, !pstInputPort->pstChnPass->pstDevChn->pstModDev || pstInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1063, pstInputPort->pstChnPass->u32InputPortNum <= pstInputPort->u32PortId);

    pstInputPort->bPortEnable = FALSE;
    _MI_SYS_IMPL_WaitUserBufCalls();
    _MI_SYS_IMPL_EndInputPortWaits(pstInputPort);
    if (pstInputPort->pstBindPeerOutputPort)
    {
        MI_SYS_OutputPort_t *pstOutputPort = pstInputPort->pstBindPeerOutputPort;

        MI_SYS_BUG_ON(1070, CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
        _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
        MI_SYS_BUG_ON(1072, pstInputPort->pstBindPeerOutputPort);
        MI_SYS_BUG_ON(1073, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
    }

    CamOsTsemDown(&pstInputPort->pstDevPass->new_pulse_fifo_inputqueque_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->pstDevPass->new_pulse_fifo_inputqueue, list_in_pass)
    {
        if (pstBufRef->pCBData == pstInputPort)
        {
            CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
            mi_sys_release_bufref(pstBufRef);
        }
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->new_pulse_fifo_inputqueque_semlock);

    CamOsTsemDown(&pstInputPort->pstDevPass->next_todo_pulse_inputqueque_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->pstDevPass->next_todo_pulse_inputqueue, list_in_pass)
    {
        if (pstBufRef->pCBData == pstInputPort)
        {
            CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
            mi_sys_release_bufref(pstBufRef);
        }
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->next_todo_pulse_inputqueque_semlock);

    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->cur_working_input_queue, list_in_port)
    {
        CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
        CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
        mi_sys_release_bufref(pstBufRef);
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);

    while ((pstBufRef = mi_sys_remove_from_queue_head(&pstInputPort->stDumpBindInBufQueue)))
        mi_sys_release_bufref(pstBufRef);
    CamOsTcondDeinit(&pstInputPort->stDumpBindInBufQueue.dump_buffer_wq);

    while ((pstBufRef = mi_sys_remove_from_queue_head(&pstInputPort->stDumpInjectBufQueue)))
        mi_sys_release_bufref(pstBufRef);

    CamOsTcondDeinit(&pstInputPort->stDumpInjectBufQueue.dump_buffer_wq);

    CamOsTsemDown(&pstInputPort->pstDevPass->input_task_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstTempInputTask, &pstInputPort->pstDevPass->input_working_tasklist, list_in_work_queue)
    {
        CAM_OS_LIST_DEL(&pstInputTask->list_in_work_queue);
        _MI_SYS_IMPL_FinishAndReleaseInputTask(pstInputTask);
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->input_task_semlock);

    CamOsTsemDown(&pstInputPort->pstDevPass->lazzy_rewind_inputtask_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstTempInputTask, &pstInputPort->pstDevPass->lazzy_rewind_inputtask_list, list_in_work_queue)
    {
        CAM_OS_LIST_DEL(&pstInputTask->list_in_work_queue);
        _MI_SYS_IMPL_FinishAndReleaseInputTask(pstInputTask);
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->lazzy_rewind_inputtask_semlock);

    if (CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt) > 0)
    {
        DBG_WRN(1148, "usrInputPortBufQueuePipeInBufCnt[%u] newPulseQ_cnt[%u] nextTodoPulseQ_cnt[%u] curWorkingQ_cnt[%u] workingTask_cnt[%u] lazzyRewindTask_cnt[%u]\n",
                CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt),
                MI_SYS_IMPL_GetNewPulseFifoInputQueueCnt(pstInputPort),
                MI_SYS_IMPL_GetNextTodoPulseFifoInputQueueCnt(pstInputPort),
                MI_SYS_IMPL_GetCurWorkingFifoInputQueueCnt(pstInputPort),
                MI_SYS_IMPL_GetWorkingInputTaskCnt(pstInputPort),
                MI_SYS_IMPL_GetLazzyRewindInputTaskCnt(pstInputPort));
    }

    if (CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt))
    {
        MI_SYS_BUF_HANDLE BufHandle;

        while ((BufHandle = _MI_SYS_IMPL_FindUserBufHandle(pstInputPort->pstDevPass->pstModDev->eModuleId, pstInputPort->pstDevPass->pstModDev->u32DevId,
                                                           pstInputPort->pstChnPass->pstDevChn->u32ChannelId, pstInputPort->u32PortId,
                                                           E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)))
        {
            if (MI_SYS_IMPL_ChnInputPortPutBuf(BufHandle, NULL, TRUE) != MI_SUCCESS)
                DBG_ERR(1166, "user input buf not free moude[%d] dev[%d] ChnId[%d] portId[%d]\n",
                        pstInputPort->pstDevPass->pstModDev->eModuleId, pstInputPort->pstDevPass->pstModDev->u32DevId,
                        pstInputPort->pstChnPass->pstDevChn->u32ChannelId, pstInputPort->u32PortId);
        }
    }
    _MI_SYS_IMPL_WaitUserBufCalls();
    MI_SYS_BUG_ON(1171, CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt));

    MI_SYS_BUG_ON(1174, CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt));
    MI_SYS_BUG_ON(1175, CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt));

    if (pstInputPort->pstCusBufAllocator)
        pstInputPort->pstCusBufAllocator->ops->OnUnref(pstInputPort->pstCusBufAllocator);
    if (pstInputPort->pstHWRingBufCusBufAllocator)
        pstInputPort->pstHWRingBufCusBufAllocator->ops->OnUnref(pstInputPort->pstHWRingBufCusBufAllocator);

    CamOsTcondDeinit(&pstInputPort->inputBufCntWaitqueue);
    CamOsTsemDeinit(&pstInputPort->stPortStateSemlock);
    MI_SYS_FILL_LINE(1184, pstInputPort);

    return MI_SUCCESS;
}

MI_S32 _MI_SYS_IMPL_DeInitOutputPort(struct MI_SYS_OutputPort_s *pstOutputPort)
{
    MI_SYS_BufRef_t *pstBufRef;
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *n;
    MI_SYS_InputPort_t *pstInputPort;

    MI_SYS_BUG_ON(1197, !pstOutputPort || pstOutputPort->u32MagicNumber!= __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1198, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1199, !pstOutputPort->pstDevPass || pstOutputPort->pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1200, !pstOutputPort->pstChnPass->pstDevChn || pstOutputPort->pstChnPass->pstDevChn->u32MagicNumber!=__MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(1201, !pstOutputPort->pstChnPass->pstDevChn->pstModDev || pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1202, pstOutputPort->pstChnPass->u32OutputPortNum <= pstOutputPort->u32PortId);

    CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstOutputPort->stBindPeerInputPortList)
    {
        pstInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
        MI_SYS_BUG_ON(1207, !pstInputPort);
        MI_SYS_BUG_ON(1208, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
        MI_SYS_BUG_ON(1210, pstInputPort->pstBindPeerOutputPort);
        MI_SYS_BUG_ON(1211, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
    }

    while ((pstBufRef = mi_sys_remove_from_queue_head(&pstOutputPort->stUsrGetFifoBufQueue)))
        mi_sys_release_bufref(pstBufRef);
    CamOsTcondDeinit(&pstOutputPort->stUsrGetFifoBufQueue.dump_buffer_wq);

    while ((pstBufRef = mi_sys_remove_from_queue_head(&pstOutputPort->stDrvBkRefFifoQueue)))
        mi_sys_release_bufref(pstBufRef);

    _MI_SYS_IMPL_WaitUserBufCalls();
    if (CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt))
    {
        MI_SYS_BUF_HANDLE BufHandle;

        while ((BufHandle = _MI_SYS_IMPL_FindUserBufHandle(pstOutputPort->pstDevPass->pstModDev->eModuleId, pstOutputPort->pstDevPass->pstModDev->u32DevId,
                                                           pstOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstOutputPort->u32PortId,
                                                           E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)))
        {
            if (MI_SYS_IMPL_ChnOutputPortPutBuf(BufHandle) != MI_SUCCESS)
                DBG_ERR(1244, "user output buf not free moude[%d] dev[%d] ChnId[%d] portId[%d]\n",
                        pstOutputPort->pstDevPass->pstModDev->eModuleId, pstOutputPort->pstDevPass->pstModDev->u32DevId,
                        pstOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstOutputPort->u32PortId);
        }
        _MI_SYS_IMPL_WaitUserBufCalls();
        MI_SYS_BUG_ON(1248, CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt));
    }

    wait_event(mi_sys_output_buf_owner_wait, _MI_SYS_IMPL_TryDetachOutputBufs(pstOutputPort));

    CamOsTcondDeinit(&pstOutputPort->stDrvBkRefFifoQueue.dump_buffer_wq);
    if (pstOutputPort->pstCusBufAllocator)
        pstOutputPort->pstCusBufAllocator->ops->OnUnref(pstOutputPort->pstCusBufAllocator);

    CamOsTsemDeinit(&pstOutputPort->stBindedInputListSemlock);
    MI_COMMON_PollDetach(&pstOutputPort->pstPollFile);
    CamOsTsemDeinit(&pstOutputPort->stPollSemlock);
    CamOsTsemDeinit(&pstOutputPort->stPortStateSemlock);

    MI_SYS_FILL_LINE(1259, pstOutputPort);

    return MI_SUCCESS;
}

MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetInputportPeer(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(1267, !pstInputPort);

    if (CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList))
    {
        MI_SYS_BUG_ON(1271, pstInputPort->pstBindPeerOutputPort);
        return NULL;
    }
    else
    {
        MI_SYS_BUG_ON(1275, !pstInputPort->pstBindPeerOutputPort);
        _MI_SYS_IMPL_CheckInputOutputBindCoherence(pstInputPort, pstInputPort->pstBindPeerOutputPort);
        return pstInputPort->pstBindPeerOutputPort;
    }
}

static inline MI_SYS_BindType_e _MI_SYS_IMPL_FilterBindTypePossibilityMask_NoLock(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BindType_e eBindTypeMask)
{
    MI_U32 i;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_DevPass_t *pstInputDevPass;
    struct CamOsListHead_t *pos;
    struct MI_SYS_InputPort_s *pstCurTmpInputPort;
    MI_U32 u32OutputPortFrameBasedDMABindCnt = 0;

    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        pstCurTmpInputPort = CAM_OS_LIST_ENTRY(pos, struct MI_SYS_InputPort_s, stBindRelationShipList);
        MI_SYS_BUG_ON(1295, pstCurTmpInputPort->pstBindPeerOutputPort != pstOutputPort);
        if (pstCurTmpInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME
            || pstCurTmpInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            DBG_ERR(1300, "Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d already binded as REALTIME or HW ring\n",
                    pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                    pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                    pstOutputPort->pstChnPass->s32PassId,
                    pstOutputPort->pstChnPass->pstDevChn->u32ChannelId,
                    pstOutputPort->u32PortId);
            return 0;
        }
        u32OutputPortFrameBasedDMABindCnt++;
    }

    if (u32OutputPortFrameBasedDMABindCnt)
    {
        DBG_INFO(1314, "Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d already had FrameBased DMA Bind, it can not accept realtime/hwring bind at this time.\n",
                 pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                 pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                 pstOutputPort->pstChnPass->s32PassId,
                 pstOutputPort->pstChnPass->pstDevChn->u32ChannelId,
                 pstOutputPort->u32PortId);
        eBindTypeMask &= ~(E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_RING);
    }

    pstInputDevPass = pstInputPort->pstDevPass;
    MI_SYS_BUG_ON(1318, pstInputDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);

    if (pstInputDevPass->u32InputPortNum != 1)
    {
        DBG_INFO(1324, "Input port MOD%d, DEV%d, PASS%d's inputport number%d is not equal to 1. So it can't accept realtime/hwring input bindtype\n",
                 pstInputDevPass->pstModDev->eModuleId, pstInputDevPass->pstModDev->u32DevId,
                 pstInputDevPass->s32PassId, pstInputDevPass->u32InputPortNum);
        eBindTypeMask &= ~(E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_RING);
    }

    for (i = 0; eBindTypeMask && i < pstInputDevPass->pstModDev->u32DevChnNum; i++)
    {
        pstChnPass = &pstInputDevPass->pstModDev->astDevChn[i].astChnPass[pstInputDevPass->s32PassId];
        MI_SYS_BUG_ON(1331, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        MI_SYS_BUG_ON(1332, pstChnPass->u32InputPortNum != pstInputDevPass->u32InputPortNum);
        pstCurTmpInputPort = pstChnPass->pstInputPorts;
        MI_SYS_BUG_ON(1334, pstCurTmpInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

        if (CAM_OS_LIST_EMPTY(&pstCurTmpInputPort->stBindRelationShipList))
            continue;

        MI_SYS_BUG_ON(1340, !pstCurTmpInputPort->pstBindPeerOutputPort || pstCurTmpInputPort->pstBindPeerOutputPort->u32MagicNumber!=__MI_SYS_OUTPORT_MAGIC_NUM__);

        switch (pstCurTmpInputPort->eBindType)
        {
            case E_MI_SYS_BIND_TYPE_FRAME_BASE:
            case E_MI_SYS_BIND_TYPE_SW_LOW_LATENCY:
            case E_MI_SYS_BIND_TYPE_HW_AUTOSYNC:
                eBindTypeMask &= ~E_MI_SYS_BIND_TYPE_REALTIME;
                break;
            case E_MI_SYS_BIND_TYPE_REALTIME:
                eBindTypeMask &= E_MI_SYS_BIND_TYPE_REALTIME;
                if (!eBindTypeMask)
                    break;
                if (pstCurTmpInputPort->pstBindPeerOutputPort->pstDevPass != pstOutputPort->pstDevPass)
                {
                    DBG_ERR(1356, "Input port MOD%d, DEV%d, PASS%d already had realtime bind to dev%p before, it can't accept realtime bind to dev%p at this time\n",
                            pstInputDevPass->pstModDev->eModuleId, pstInputDevPass->pstModDev->u32DevId,
                            pstInputDevPass->s32PassId, pstCurTmpInputPort->pstBindPeerOutputPort->pstDevPass,
                            pstOutputPort->pstDevPass);
                    eBindTypeMask = 0;
                }
                if (pstCurTmpInputPort->pstBindPeerOutputPort->pstChnPass == pstOutputPort->pstChnPass)
                {
                    DBG_ERR(1363, "Input port MOD%d, DEV%d, PASS%d already had realtime bind to same output dev chn%d before, it can't accept realtime bind to the same output channel at this time\n",
                            pstInputDevPass->pstModDev->eModuleId, pstInputDevPass->pstModDev->u32DevId,
                            pstInputDevPass->s32PassId,
                            pstCurTmpInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->u32ChannelId);
                    eBindTypeMask = 0;
                }
                break;
            case E_MI_SYS_BIND_TYPE_HW_RING:
                eBindTypeMask &= ~(E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_RING);
                break;
            default:
                MI_SYS_BUG_ON(1371, 1);
                break;
        }
    }

    return eBindTypeMask;
}

MI_S32 _MI_SYS_IMPL_BindChannelPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate, MI_SYS_BindType_e eBindTypeMask, MI_U32 u32BindParam, MI_BOOL bInternalBind)
{
    mi_sys_BindChnPort_t stChnInputPort;
    mi_sys_BindChnPort_t stChnOutputPort;
    MI_SYS_DevPass_t *pstOutputPortDevPass, *pstInputPortDevPass;
    mi_sys_PortBindCaps_t stOutputPortBindCaps, stInputPortBindCaps;
    mi_sys_BindSetting_t stBindSetting;
    MI_U32 u32RingModeLineCntExpMask;
    MI_SYS_BindType_e eBindTypeMaskFiltered;

    MI_SYS_BUG_ON(1450, !pstOutputPort || !pstInputPort);
    MI_SYS_BUG_ON(1451, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1452, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    if (!bInternalBind && pstOutputPort->pstChnPass->pstDevChn == pstInputPort->pstChnPass->pstDevChn)
    {
        DBG_ERR(1456, "Same Channel\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    memset(&stChnInputPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stChnOutputPort, 0, sizeof(MI_SYS_ChnPort_t));

    MI_SYS_IMPL_InferGraphLockBindGraph();
    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    if (!CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList))
    {
        MI_S32 s32Ret = MI_ERR_SYS_BUSY;

        DBG_INFO(1482, "Port %p\n", pstInputPort->pstBindPeerOutputPort);
        MI_SYS_BUG_ON(1483, !pstInputPort->pstBindPeerOutputPort);
        if (pstInputPort->pstBindPeerOutputPort == pstOutputPort)
        {
            if (!(pstInputPort->eBindType & eBindTypeMask))
            {
                DBG_ERR(1493, "InputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d & Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d already binded as %d\n",
                        pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                        pstInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                        pstInputPort->pstChnPass->s32PassId,
                        pstInputPort->pstChnPass->pstDevChn->u32ChannelId,
                        pstInputPort->u32PortId,
                        pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                        pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                        pstOutputPort->pstChnPass->s32PassId,
                        pstOutputPort->pstChnPass->pstDevChn->u32ChannelId,
                        pstOutputPort->u32PortId,
                        pstInputPort->eBindType);
            }
            else
            {
                MI_SYS_IMPL_SetFrameRate(pstInputPort, u32SrcFrmrate, u32DstFrmrate);
                s32Ret = MI_SUCCESS;
            }
        }
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        MI_SYS_IMPL_InferGraphUnlockBindGraph();

        if (s32Ret != MI_SUCCESS)
            DBG_ERR(1507, "Chn Already Bind\n");
        return s32Ret;
    }

    eBindTypeMaskFiltered = _MI_SYS_IMPL_FilterBindTypePossibilityMask_NoLock(pstInputPort, pstOutputPort, eBindTypeMask);
    if (!eBindTypeMaskFiltered)
    {
        DBG_ERR(1516, "BindTypeMask not supported %08x\n", eBindTypeMask);
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        MI_SYS_IMPL_InferGraphUnlockBindGraph();
        return MI_ERR_SYS_BUSY;
    }

    MI_SYS_BUG_ON(1523, pstInputPort->pstBindPeerOutputPort);

    stChnInputPort.eModId = pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
    stChnInputPort.u32DevId = pstInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId;
    stChnInputPort.u32ChnId = pstInputPort->pstChnPass->pstDevChn->u32ChannelId;
    stChnInputPort.u32PortId = pstInputPort->u32PortId;
    stChnInputPort.u32PassId = pstInputPort->pstChnPass->s32PassId;

    stChnOutputPort.eModId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
    stChnOutputPort.u32DevId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId;
    stChnOutputPort.u32ChnId = pstOutputPort->pstChnPass->pstDevChn->u32ChannelId;
    stChnOutputPort.u32PortId = pstOutputPort->u32PortId;
    stChnOutputPort.u32PassId = pstOutputPort->pstChnPass->s32PassId;

    pstInputPortDevPass = pstInputPort->pstDevPass;
    pstOutputPortDevPass = pstOutputPort->pstDevPass;

    pstOutputPortDevPass->stPassOpsInfo.OnGetOutputPortBindCapability(pstOutputPort->pstChnPass->pstDevChn->pstModDev,
            &stChnOutputPort, &stChnInputPort, &stOutputPortBindCaps, pstOutputPortDevPass->pstModDev->pUsrData);
    pstInputPortDevPass->stPassOpsInfo.OnGetInputPortBindCapability(pstInputPort->pstChnPass->pstDevChn->pstModDev,
            &stChnInputPort, &stChnOutputPort, &stInputPortBindCaps, pstOutputPortDevPass->pstModDev->pUsrData);

    stBindSetting.u32BindMode = stOutputPortBindCaps.u32ExtSupportedBindMode & stInputPortBindCaps.u32ExtSupportedBindMode;
    stBindSetting.u32HPixelAlignment = _mi_sys_lcm(stOutputPortBindCaps.u32HPixelAlignment, stInputPortBindCaps.u32HPixelAlignment);
    stBindSetting.u32VPixelAlignment = _mi_sys_lcm(stOutputPortBindCaps.u32VPixelAlignment, stInputPortBindCaps.u32VPixelAlignment);
    stBindSetting.u32PitchAlignment = _mi_sys_lcm(stOutputPortBindCaps.u32PitchAlignment, stInputPortBindCaps.u32PitchAlignment);

    u32RingModeLineCntExpMask = stOutputPortBindCaps.u32RingModeLineCntExpMask & stInputPortBindCaps.u32RingModeLineCntExpMask;
    stBindSetting.u32RingLineCnt = ((u32RingModeLineCntExpMask ^ (u32RingModeLineCntExpMask - 1)) + 1) >> 1;

    stBindSetting.u32BindMode &= eBindTypeMaskFiltered;
    if (!stBindSetting.u32BindMode)
    {
        DBG_ERR(1561, "Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d supported bindmask%u[org output%08x, org input%08x],Orignal Proposed BindType%08x, Filtered BindType%08x\n",
                pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                pstOutputPort->pstChnPass->s32PassId,
                pstOutputPort->pstChnPass->pstDevChn->u32ChannelId,
                pstOutputPort->u32PortId,
                stBindSetting.u32BindMode,
                stOutputPortBindCaps.u32ExtSupportedBindMode,
                stInputPortBindCaps.u32ExtSupportedBindMode,
                eBindTypeMask, eBindTypeMaskFiltered);
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        MI_SYS_IMPL_InferGraphUnlockBindGraph();
        return MI_ERR_SYS_NOT_SUPPORT;
    }

    if (stBindSetting.u32BindMode & E_MI_SYS_BIND_TYPE_REALTIME)
    {
        stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_REALTIME;
        pstInputPort->eBindType = E_MI_SYS_BIND_TYPE_REALTIME;
    }
    else if (stBindSetting.u32BindMode & E_MI_SYS_BIND_TYPE_HW_RING)
    {
        stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_HW_RING;
        pstInputPort->eBindType = E_MI_SYS_BIND_TYPE_HW_RING;
        stBindSetting.u32RingLineCnt = u32BindParam;
        pstInputPort->stBindParam.u32HWRingLineCnt = stBindSetting.u32RingLineCnt;
    }
    else if (stBindSetting.u32BindMode & E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
    {
        pstInputPort->eBindType = stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
    }
    else if (stBindSetting.u32BindMode & E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        pstInputPort->eBindType = stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    }
    else if (stBindSetting.u32BindMode & E_MI_SYS_BIND_TYPE_SW_LOW_LATENCY)
    {
        pstInputPort->eBindType = stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_SW_LOW_LATENCY;
        pstInputPort->stBindParam.u32LowLatencyDelayMs = u32BindParam;
    }
    else
    {
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        MI_SYS_IMPL_InferGraphUnlockBindGraph();
        MI_SYS_BUG_ON(1592, 1);
    }

    MI_SYS_BUG_ON(1596, pstInputPort->pstBindPeerOutputPort);
    CAM_OS_LIST_ADD(&pstInputPort->stBindRelationShipList, &pstOutputPort->stBindPeerInputPortList);
    pstInputPort->pstBindPeerOutputPort = pstOutputPort;
    pstInputPort->stSrcFrmrate.u32Num = 1;
    pstInputPort->stSrcFrmrate.u32Den = 1;
    pstInputPort->stDstFrmrate.u32Num = 0;
    pstInputPort->stDstFrmrate.u32Den = 1;
    pstInputPort->u32BufRcParamAlloc = 0;
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

    if (pstInputPortDevPass->stPassOpsInfo.OnBindInputPort)
        pstInputPortDevPass->stPassOpsInfo.OnBindInputPort(pstInputPort->pstChnPass->pstDevChn->pstModDev,
                &stChnInputPort, &stChnOutputPort, &stBindSetting, pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    if (pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPort)
        pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPort(pstOutputPort->pstChnPass->pstDevChn->pstModDev,
                &stChnOutputPort, &stChnInputPort, &stBindSetting, pstOutputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    MI_SYS_InferGraph_OnBind(pstInputPort, pstOutputPort);
    pstInputPort->bBindValid = TRUE;
    MI_SYS_IMPL_SetFrameRate(pstInputPort, u32SrcFrmrate, u32DstFrmrate);
    DBG_API(1620, "InputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d & Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d already binded as %d\n",
             pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
             pstInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
             pstInputPort->pstChnPass->s32PassId,
             pstInputPort->pstChnPass->pstDevChn->u32ChannelId,
             pstInputPort->u32PortId,
             pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
             pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
             pstOutputPort->pstChnPass->s32PassId,
             pstOutputPort->pstChnPass->pstDevChn->u32ChannelId,
             pstOutputPort->u32PortId,
             pstInputPort->eBindType);
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    MI_SYS_IMPL_InferGraphUnlockBindGraph();
    DBG_EXIT_OK(1625);
    return MI_SUCCESS;
}

void MI_SYS_IMPL_FlushRingOutputBuf(MI_SYS_InputPort_t *pstInputPort, const char *caller)
{
    MI_S64 s64BegTime = mi_sys_get_boot_time_in_ns();
    MI_S64 s64CurTime;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_ChnPass_t *pstChnPass;

    MI_SYS_BUG_ON(1636, !pstInputPort || pstInputPort->u32MagicNumber!=__MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstChnPass = pstInputPort->pstChnPass;
    MI_SYS_BUG_ON(1639, !pstChnPass || pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevPass = pstChnPass->pstDevPass;
    MI_SYS_BUG_ON(1642, !pstDevPass || pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1643, pstDevPass != pstInputPort->pstDevPass);

    while (pstInputPort->pstHWRingBufCusBufAllocator)
    {
        if (CamOsAtomicRead(&pstInputPort->pstHWRingBufCusBufAllocator->ref_cnt) != 1)
            goto AGAIN;

        pstInputPort->pstHWRingBufCusBufAllocator->ops->OnUnref(pstInputPort->pstHWRingBufCusBufAllocator);
        pstInputPort->pstHWRingBufCusBufAllocator = NULL;
        break;

AGAIN:
        CamOsMsSleep(10);
        s64CurTime = mi_sys_get_boot_time_in_ns();
        if (s64CurTime - s64BegTime > 1000000000)
        {
            s64BegTime = s64CurTime;
            DBG_ERR(1667, "[waiting channnel taskdone not finished in one seconds[caller:%s].\nmodule id[%u] dev id[%u] pass id[%u] channel id[%d] port id[%u]! workingTask[%u] rewindTask[%u]\n",
                    caller, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                    pstChnPass->pstDevPass->s32PassId, pstChnPass->pstDevChn->u32ChannelId,
                    pstInputPort->u32PortId,
                    MI_SYS_IMPL_GetWorkingInputTaskCnt(pstInputPort),
                    MI_SYS_IMPL_GetLazzyRewindInputTaskCnt(pstInputPort));
        }
    }
}

static bool flushtask;
module_param(flushtask, bool, 0644);
MODULE_PARM_DESC(flushtask, "1: an unbind waits for the running tasks of a closed mi_disp input or mi_vdec output, 0: it does not");

MI_S32 _MI_SYS_IMPL_UnBindChannelPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    mi_sys_BindChnPort_t stChnInputPort;
    mi_sys_BindChnPort_t stChnOutputPort;
    MI_SYS_InputPort_t *pstCur;
    struct CamOsListHead_t *pos;
    MI_SYS_DevPass_t *pstOutputPortDevPass, *pstInputPortDevPass;

    MI_SYS_BUG_ON(1682, !pstOutputPort || !pstInputPort);
    DBG_API(1689, "InputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d & Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d unbind\n",
             pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
             pstInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
             pstInputPort->pstChnPass->s32PassId,
             pstInputPort->pstChnPass->pstDevChn->u32ChannelId,
             pstInputPort->u32PortId,
             pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
             pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
             pstOutputPort->pstChnPass->s32PassId,
             pstOutputPort->pstChnPass->pstDevChn->u32ChannelId,
             pstOutputPort->u32PortId);
    MI_SYS_BUG_ON(1691, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1692, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    if (CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList))
    {
        MI_SYS_BUG_ON(1698, pstInputPort->pstBindPeerOutputPort);
    }
    else
    {
        pstCur = NULL;
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
        {
            pstCur = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
            MI_SYS_BUG_ON(1707, pstCur->pstBindPeerOutputPort != pstOutputPort);
            if (pstCur == pstInputPort)
                break;
        }

        if (pstCur == pstInputPort)
        {
            memset(&stChnInputPort, 0, sizeof(MI_SYS_ChnPort_t));
            memset(&stChnOutputPort, 0, sizeof(MI_SYS_ChnPort_t));
            stChnInputPort.eModId = pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
            stChnInputPort.u32DevId = pstInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId;
            stChnInputPort.u32ChnId = pstInputPort->pstChnPass->pstDevChn->u32ChannelId;
            stChnInputPort.u32PortId = pstInputPort->u32PortId;
            stChnInputPort.u32PassId = pstInputPort->pstChnPass->s32PassId;

            stChnOutputPort.eModId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
            stChnOutputPort.u32DevId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId;
            stChnOutputPort.u32ChnId = pstOutputPort->pstChnPass->pstDevChn->u32ChannelId;
            stChnOutputPort.u32PortId = pstOutputPort->u32PortId;
            stChnOutputPort.u32PassId = pstOutputPort->pstChnPass->s32PassId;

            pstInputPortDevPass = pstInputPort->pstDevPass;
            pstOutputPortDevPass = pstOutputPort->pstDevPass;
            pstInputPort->bBindValid = FALSE;
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

            DBG_API(1736, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n",
                     stChnInputPort.eModId, stChnInputPort.u32DevId, stChnInputPort.u32ChnId, stChnInputPort.u32PortId,
                     stChnOutputPort.eModId, stChnOutputPort.u32DevId, stChnOutputPort.u32ChnId, stChnOutputPort.u32PortId);

            if (pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPort)
                pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPort(pstInputPort->pstChnPass->pstDevChn->pstModDev,
                        &stChnInputPort, &stChnOutputPort, pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
            if (pstOutputPortDevPass->stPassOpsInfo.OnUnBindOutputPort)
                pstOutputPortDevPass->stPassOpsInfo.OnUnBindOutputPort(pstOutputPort->pstChnPass->pstDevChn->pstModDev,
                        &stChnOutputPort, &stChnInputPort, pstOutputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);

            if (pstInputPort->pstChnPass->pstDevChn != pstOutputPort->pstChnPass->pstDevChn
                && (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME))
                MI_SYS_IMPL_FlushInputPortTasks(pstInputPort, __FUNCTION__);
            else if (flushtask && stChnInputPort.eModId == E_MI_MODULE_ID_DISP && !pstInputPort->bPortEnable)
                MI_SYS_IMPL_FlushInputPortTasks(pstInputPort, __FUNCTION__);

            CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
            if (pstInputPort->pstBindPeerOutputPort)
            {
                MI_SYS_BUG_ON(1757, pstInputPort->pstBindPeerOutputPort != pstOutputPort);
                MI_SYS_BUG_ON(1758, CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
                pstInputPort->pstBindPeerOutputPort = NULL;
                CAM_OS_LIST_DEL(&pstInputPort->stBindRelationShipList);
                CAM_OS_INIT_LIST_HEAD(&pstInputPort->stBindRelationShipList);
            }
            else
            {
                DBG_WRN(1765, "inconsistant state in %s\n", __FUNCTION__);
            }
            MI_SYS_InferGraph_OnUnBind(pstInputPort, pstOutputPort);
            DBG_API(1772, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n",
                     stChnInputPort.eModId, stChnInputPort.u32DevId, stChnInputPort.u32ChnId, stChnInputPort.u32PortId,
                     stChnOutputPort.eModId, stChnOutputPort.u32DevId, stChnOutputPort.u32ChnId, stChnOutputPort.u32PortId);
            MI_SYS_IMPL_ResetInputPortFRC(pstInputPort);
            if (CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
                MI_SYS_IMPL_ResetOutputPortFRC(pstOutputPort);
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

            if (flushtask && stChnOutputPort.eModId == E_MI_MODULE_ID_VDEC && !pstOutputPort->bPortEnable)
                MI_SYS_IMPL_FlushOutputPortTasks(pstOutputPort, __FUNCTION__);

            if (pstInputPort->pstChnPass->pstDevChn != pstOutputPort->pstChnPass->pstDevChn
                && (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME))
                MI_SYS_IMPL_FlushRingOutputBuf(pstInputPort, __FUNCTION__);

            return MI_SUCCESS;
        }
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

static void _MI_SYS_IMPL_InitOutputPort(MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32PortIndex, MI_SYS_OutputPort_t *pstOutputPort)
{
    struct CamOsListHead_t *pos;
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_SYS_ChnPortOutputPrivateMMAHeap_t *pstChnPortOutputPrivateMMAHeap;

    memset(pstOutputPort, 0, sizeof(MI_SYS_OutputPort_t));
    mi_sys_init_buf_queue(&pstOutputPort->stUsrGetFifoBufQueue, pstChnPass->pstDevChn->pstModDev->eModuleId,
                          MI_SYS_QUEUE_ID_USR_GET_FIFO, pstChnPass->pstDevChn->pstModDev->u32DevId,
                          pstChnPass->pstDevChn->u32ChannelId, pstChnPass->s32PassId, u32PortIndex, TRUE);
    mi_sys_init_buf_queue(&pstOutputPort->stDrvBkRefFifoQueue, pstChnPass->pstDevChn->pstModDev->eModuleId,
                          MI_SYS_QUEUE_ID_DRIVER_BACK_REF, pstChnPass->pstDevChn->pstModDev->u32DevId,
                          pstChnPass->pstDevChn->u32ChannelId, pstChnPass->s32PassId, u32PortIndex, TRUE);
    CamOsTsemInit(&pstOutputPort->stBindedInputListSemlock, 1);
    CamOsTsemInit(&pstOutputPort->stPollSemlock, 1);
    CamOsTsemInit(&pstOutputPort->stPortStateSemlock, 1);
    CamOsAtomicSet(&pstOutputPort->pipeBufCnt, 0);
    init_waitqueue_head(&pstOutputPort->stBufClearWait);
    CAM_OS_INIT_LIST_HEAD(&pstOutputPort->stBindPeerInputPortList);
    pstOutputPort->u32MagicNumber = __MI_SYS_OUTPORT_MAGIC_NUM__;
    CamOsAtomicSet(&pstOutputPort->usrLockedBufCnt, 0);
    CamOsAtomicSet(&pstOutputPort->totalOutputPortInUsedBuf, 0);
    pstOutputPort->pstCusBufAllocator = NULL;
    pstOutputPort->u64UsrGetFifoBufQueueAddCnt = 0;
    pstOutputPort->u64UsrGetFifoBufQueueDiscardCnt = 0;
    pstOutputPort->bPortEnable = FALSE;
    pstOutputPort->bUserFIFOBlockMode = FALSE;
    pstOutputPort->u32UsrFifoCount = 0;
    pstOutputPort->u32DrvBkRefFifoDepth = 0;
    pstOutputPort->u32OutputPortBufCntQuota = 4;
    pstOutputPort->u32PortId = u32PortIndex;
    _MI_SYS_IMPL_SetPortBufName(pstChnPass->pstDevChn, pstOutputPort, 1);
    pstOutputPort->pstChnPass = pstChnPass;
    pstOutputPort->pstDevPass = pstChnPass->pstDevPass;
    _mi_sys_InitBufExtraConf(&pstOutputPort->stOutputBufExtraRequirements);
    pstOutputPort->stOutputBufExtraRequirements.u16BufHAlignment = 2;

    eModuleId = pstChnPass->pstDevChn->pstModDev->eModuleId;
    u32DevId = pstChnPass->pstDevChn->pstModDev->u32DevId;
    u32ChnId = pstChnPass->pstDevChn->u32ChannelId;
    CamOsMutexLock(&mi_sys_module_output_pri_mma_heap_dev_list_mute[eModuleId]);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_module_output_pri_mma_heap_dev_list[eModuleId])
    {
        pstChnPortOutputPrivateMMAHeap = CAM_OS_LIST_ENTRY(pos, MI_SYS_ChnPortOutputPrivateMMAHeap_t, list_dev_chn_port_buf_heap);
        MI_SYS_BUG_ON(1851, !pstChnPortOutputPrivateMMAHeap);
        if (pstChnPortOutputPrivateMMAHeap->u32Devid == u32DevId
            && pstChnPortOutputPrivateMMAHeap->u32ChnId == u32ChnId
            && pstChnPortOutputPrivateMMAHeap->u32Port == u32PortIndex)
        {
            if (pstChnPortOutputPrivateMMAHeap->pstChnPortBufBufMmaAllocator)
                pstOutputPort->pstOutputBufAllocator = &pstChnPortOutputPrivateMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator;
            break;
        }
    }
    CamOsMutexUnlock(&mi_sys_module_output_pri_mma_heap_dev_list_mute[eModuleId]);
}

MI_S32 _MI_SYS_IMPL_ReleaseOutputPort(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_InputPort_t *pstInputPort;

    MI_SYS_BUG_ON(1869, !pstOutputPort);
    pstOutputPort->bPortEnable = FALSE;

    while (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
    {
        pstInputPort = CAM_OS_LIST_FIRST_ENTRY(&pstOutputPort->stBindPeerInputPortList, MI_SYS_InputPort_t, stBindRelationShipList);
        MI_SYS_BUG_ON(1876, CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
        MI_SYS_BUG_ON(1877, pstInputPort->pstBindPeerOutputPort==NULL);
        _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
        MI_SYS_BUG_ON(1879, pstInputPort->pstBindPeerOutputPort);
        MI_SYS_BUG_ON(1880, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
    }

    pstBufRef = mi_sys_remove_from_queue_tail(&pstOutputPort->stUsrGetFifoBufQueue);
    while (pstBufRef)
    {
        mi_sys_release_bufref(pstBufRef);
        pstBufRef = mi_sys_remove_from_queue_tail(&pstOutputPort->stUsrGetFifoBufQueue);
    }
    pstBufRef = mi_sys_remove_from_queue_tail(&pstOutputPort->stDrvBkRefFifoQueue);
    while (pstBufRef)
    {
        mi_sys_release_bufref(pstBufRef);
        pstBufRef = mi_sys_remove_from_queue_tail(&pstOutputPort->stDrvBkRefFifoQueue);
    }

    memset(pstOutputPort, 0x24, sizeof(MI_SYS_OutputPort_t));
    return MI_SUCCESS;
}

typedef struct MI_SYS_ThreadRequest_s
{
    struct work_struct stWork;
    int (*pfnStartRoutine)(void *);
    void *pArg;
    const char *szName;
    struct task_struct *pstTask;
} MI_SYS_ThreadRequest_t;

static void _MI_SYS_IMPL_CreateThreadWork(struct work_struct *pstWork)
{
    MI_SYS_ThreadRequest_t *pstRequest = container_of(pstWork, MI_SYS_ThreadRequest_t, stWork);

    pstRequest->pstTask = kthread_run(pstRequest->pfnStartRoutine, pstRequest->pArg, "%s", pstRequest->szName);
}

/*
 * CamOsThreadCreate() uses the result of kthread_run() without a check, and
 * kthread_run() fails when the calling program is being killed. A worker of the
 * kernel gets no signals, so only a lack of memory is left as an error.
 */
MI_S32 MI_SYS_IMPL_CreateThread(CamOsThread *pstTaskHandle, int (*pfnStartRoutine)(void *), void *pArg, const char *szName, MI_U32 u32Priority)
{
    MI_SYS_ThreadRequest_t stRequest;

    stRequest.pfnStartRoutine = pfnStartRoutine;
    stRequest.pArg = pArg;
    stRequest.szName = szName;
    INIT_WORK_ONSTACK(&stRequest.stWork, _MI_SYS_IMPL_CreateThreadWork);
    queue_work(system_unbound_wq, &stRequest.stWork);
    flush_work(&stRequest.stWork);
    destroy_work_on_stack(&stRequest.stWork);
    if (IS_ERR(stRequest.pstTask))
        return MI_ERR_SYS_FAILED;
    CamOsThreadChangePriority((CamOsThread)stRequest.pstTask, u32Priority);
    *pstTaskHandle = (CamOsThread)stRequest.pstTask;
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_CreateThread(CamOsThread *pstTaskHandle, int (*pfnStartRoutine)(void *), void *pArg, char *szName)
{
    MI_SYS_DevPass_t *pstDevPass = (MI_SYS_DevPass_t *)pArg;
    MI_SYS_ModDev_t *pstModDev = pstDevPass->pstModDev;

    if (MI_SYS_IMPL_CreateThread(pstTaskHandle, pfnStartRoutine, pArg, szName, pstModDev->u32ThreadPriority ? pstModDev->u32ThreadPriority : 50) != MI_SUCCESS)
    {
        DBG_ERR(1944, "Fail to create thread [%s] Thread.\n", szName);
        return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

static void _MI_SYS_DestroyThread(CamOsThread *pstTaskHandle)
{
    if (*pstTaskHandle)
        CamOsThreadStop(*pstTaskHandle);
}

static MI_S32 _MI_SYS_CreateDevPassThread(MI_SYS_ModDev_t *pstModDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    char module_prefix_name[MI_SYS_MODULE_PREFIX_NAME_LENGTH];
    char thread_name[MI_SYS_THREAD_NAME_LENGTH];
    MI_S32 s32PassId;
    MI_SYS_DevPass_t *pstDevPass;

    memset(module_prefix_name, 0, sizeof(module_prefix_name));
    _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, module_prefix_name);
    MI_SYS_BUG_ON(1969, module_prefix_name[MI_SYS_MODULE_PREFIX_NAME_LENGTH-1]);
    if (strlen(module_prefix_name) > 3)
        strcpy(module_prefix_name, module_prefix_name + 3);

    for (s32PassId = 0; s32PassId < pstModDev->u32DevPassNum; s32PassId++)
    {
        pstDevPass = &pstModDev->astDevPass[s32PassId];

        memset(thread_name, 0, sizeof(thread_name));
        CamOsSnprintf(thread_name, sizeof(thread_name), "%s%d_P%d_MAIN", module_prefix_name, pstModDev->u32DevId, s32PassId);
        MI_SYS_BUG_ON(1981, thread_name[MI_SYS_THREAD_NAME_LENGTH-1]);
        pstDevPass->main_worker_thread_handle = NULL;
        if (pstDevPass->u32InputPortNum || pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig)
            s32Ret = _MI_SYS_CreateThread(&pstDevPass->main_worker_thread_handle, mi_sys_internal_main_worker_thread, pstDevPass, thread_name);
        if (s32Ret != MI_SUCCESS)
            break;

        memset(thread_name, 0, sizeof(thread_name));
        CamOsSnprintf(thread_name, sizeof(thread_name), "%s%d_P%d_ASYNC", module_prefix_name, pstModDev->u32DevId, s32PassId);
        MI_SYS_BUG_ON(1992, thread_name[MI_SYS_THREAD_NAME_LENGTH-1]);
        pstDevPass->async_output_thread_handle = NULL;
        if (pstDevPass->u32InputPortNum && pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig)
            s32Ret = _MI_SYS_CreateThread(&pstDevPass->async_output_thread_handle, mi_sys_internal_async_output_worker_thread, pstDevPass, thread_name);
        if (s32Ret != MI_SUCCESS)
            break;
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_DestroyDevPassThread(MI_SYS_ModDev_t *pstModDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32PassId;
    MI_SYS_DevPass_t *pstDevPass;

    for (s32PassId = pstModDev->u32DevPassNum - 1; s32PassId >= 0; s32PassId--)
    {
        pstDevPass = &pstModDev->astDevPass[s32PassId];
        CamOsTcondSignalAll(&pstDevPass->input_thread_waitqueue);
        CamOsTcondSignalAll(&pstDevPass->output_thread_waitqueue);
        CamOsTcondSignalAll(&pstDevPass->input_buf_monitor_waitqueue);
        _MI_SYS_DestroyThread(&pstDevPass->main_worker_thread_handle);
        _MI_SYS_DestroyThread(&pstDevPass->async_output_thread_handle);
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IMPL_InitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev, mi_sys_DevPassOpsInfo_t *pstDevPassOps)
{
    MI_S32 s32PassId;

    MI_SYS_BUG_ON(2033, !pstDevPass || !pstModDev|| !pstDevPassOps);
    s32PassId = pstDevPass - pstModDev->astDevPass;
    MI_SYS_BUG_ON(2036, s32PassId>=MI_SYS_MAX_DEV_PASS_CNT || s32PassId<0);

    if (pstModDev->u32DevPassNum == 1) {
        pstDevPass->u32InputPortNum = pstModDev->u32DevInputPortNum;
        pstDevPass->u32OutputPortNum = pstModDev->u32DevOutputPortNum;
    } else if (s32PassId == 0) {
        pstDevPass->u32InputPortNum = pstModDev->u32DevInputPortNum;
        pstDevPass->u32OutputPortNum = 1;
    } else if (s32PassId == pstModDev->u32DevPassNum - 1) {
        pstDevPass->u32InputPortNum = 1;
        pstDevPass->u32OutputPortNum = pstModDev->u32DevOutputPortNum;
    } else {
        pstDevPass->u32InputPortNum = 1;
        pstDevPass->u32OutputPortNum = 1;
    }
    if (pstDevPassOps->OnGetPassInputPortNum)
    {
        pstDevPass->u32InputPortNum = pstDevPassOps->OnGetPassInputPortNum();
        MI_SYS_BUG_ON(2071, pstDevPass->u32InputPortNum>MI_SYS_MAX_INPUT_PORT_CNT);
    }
    if (pstDevPassOps->OnGetPassOutputPortNum)
    {
        pstDevPass->u32OutputPortNum = pstDevPassOps->OnGetPassOutputPortNum();
        MI_SYS_BUG_ON(2076, pstDevPass->u32OutputPortNum>MI_SYS_MAX_OUTPUT_PORT_CNT);
    }

    pstDevPass->s32PassId = s32PassId;
    pstDevPass->u32MagicNumber = __MI_SYS_DEVPASS_MAGIC_NUM__;
    pstDevPass->pstModDev = pstModDev;
    pstDevPass->last_inputbuf_process_tick = jiffies;
    pstDevPass->u32ISRCnt = 0;
    pstDevPass->bNewInputEnqueueEvent = 0;

    memcpy(&pstDevPass->stPassOpsInfo, pstDevPassOps, sizeof(mi_sys_DevPassOpsInfo_t));
    CamOsTcondInit(&pstDevPass->input_thread_waitqueue);
    CamOsTcondInit(&pstDevPass->output_thread_waitqueue);
    CamOsTcondInit(&pstDevPass->input_buf_monitor_waitqueue);

    CamOsTsemInit(&pstDevPass->input_task_semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->input_working_tasklist);
    CamOsTsemInit(&pstDevPass->lazzy_rewind_inputtask_semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->lazzy_rewind_inputtask_list);
    CamOsTsemInit(&pstDevPass->output_task_semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->output_working_tasklist);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->output_finished_tasklist);
    CamOsTsemInit(&pstDevPass->input_workingqueue_semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->cur_working_input_queue);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->listhead_in_later_barrier_list);
    CamOsTsemInit(&pstDevPass->new_pulse_fifo_inputqueque_semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->new_pulse_fifo_inputqueue);
    CamOsTsemInit(&pstDevPass->next_todo_pulse_inputqueque_semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->next_todo_pulse_inputqueue);
    pstDevPass->pstLastNeedToBarrierChnPass = NULL;
    pstDevPass->pstLastCmdQ = NULL;
    DBG_API(2113, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%p]\n", __FUNCTION__, 2113,
             pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
             pstDevPass->s32PassId, pstDevPass->pstLastCmdQ);
    MI_SYS_InferGraph_InitDevPassDAGInfo(pstDevPass);
    DBG_API(2117, "mod%u dev%u pass%u devPass create successfully\n",
             pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId);
    DBG_EXIT_OK(2118);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_DeInitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev)
{
    MI_S32 s32PassId;

    MI_SYS_BUG_ON(2125, !pstDevPass || !pstModDev);
    MI_SYS_BUG_ON(2126, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2127, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2128, pstDevPass->pstModDev != pstModDev);
    s32PassId = pstDevPass - pstModDev->astDevPass;
    MI_SYS_BUG_ON(2131, s32PassId>=MI_SYS_MAX_DEV_PASS_CNT || s32PassId<0);
    MI_SYS_BUG_ON(2132, pstDevPass->s32PassId != s32PassId);

    MI_SYS_InferGraph_DeInitDevPassDAGInfo(pstDevPass);
    
    MI_SYS_BUG_ON(2136, !CAM_OS_LIST_EMPTY(&pstDevPass->lazzy_rewind_inputtask_list));
    MI_SYS_BUG_ON(2137, !CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist));
    MI_SYS_BUG_ON(2138, !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist));
    MI_SYS_BUG_ON(2139, !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist));
    MI_SYS_BUG_ON(2140, !CAM_OS_LIST_EMPTY(&pstDevPass->new_pulse_fifo_inputqueue));
    MI_SYS_BUG_ON(2141, !CAM_OS_LIST_EMPTY(&pstDevPass->next_todo_pulse_inputqueue));
    MI_SYS_BUG_ON(2142, !CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue));
    MI_SYS_BUG_ON(2143, !CAM_OS_LIST_EMPTY(&pstDevPass->listhead_in_later_barrier_list));

    CamOsTcondDeinit(&pstDevPass->input_thread_waitqueue);
    CamOsTcondDeinit(&pstDevPass->output_thread_waitqueue);
    CamOsTcondDeinit(&pstDevPass->input_buf_monitor_waitqueue);
    CamOsTsemDeinit(&pstDevPass->input_task_semlock);
    CamOsTsemDeinit(&pstDevPass->lazzy_rewind_inputtask_semlock);
    CamOsTsemDeinit(&pstDevPass->output_task_semlock);
    CamOsTsemDeinit(&pstDevPass->input_workingqueue_semlock);
    CamOsTsemDeinit(&pstDevPass->new_pulse_fifo_inputqueque_semlock);
    CamOsTsemDeinit(&pstDevPass->next_todo_pulse_inputqueque_semlock);

    DBG_API(2157, "mod%d dev%d pass%d dev pass destroy successfully\n",
             pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId);
    memset(pstDevPass, 0x27, sizeof(MI_SYS_DevPass_t));
    DBG_API(2159, "end\n");
    DBG_EXIT_OK(2161);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_InitChnPass(MI_SYS_DevChn_t *pstDevChn, MI_S32 s32PassId, mi_sys_ModuleDevInfo_t *pstModuleInfo)
{
    MI_U32 u32PortId;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_U32 u32Size;

    MI_SYS_BUG_ON(2172, s32PassId>=pstModuleInfo->u32DevPassNum || s32PassId<0);
    pstChnPass = &pstDevChn->astChnPass[s32PassId];
    MI_SYS_BUG_ON(2417, !pstChnPass);

    pstChnPass->pstDevPass = &pstDevChn->pstModDev->astDevPass[s32PassId];
    pstChnPass->u32InputPortNum = pstDevChn->pstModDev->astDevPass[s32PassId].u32InputPortNum;
    pstChnPass->u32OutputPortNum = pstChnPass->pstDevPass->u32OutputPortNum;
    MI_SYS_BUG_ON(2181, pstChnPass->u32InputPortNum==0 && pstChnPass->u32OutputPortNum==0);

    u32Size = pstChnPass->u32InputPortNum * sizeof(MI_SYS_InputPort_t) + pstChnPass->u32OutputPortNum * sizeof(MI_SYS_OutputPort_t);
    pstChnPass->pstInputPorts = CamOsMemAlloc(u32Size);
    if (!pstChnPass->pstInputPorts)
    {
        DBG_ERR(2187, "pstInputPorts malloc failed!\n");
        return MI_ERR_SYS_NOMEM;
    }
    memset(pstChnPass->pstInputPorts, 0, u32Size);
    pstChnPass->pstDevChn = pstDevChn;
    pstChnPass->pstOutputPorts = (MI_SYS_OutputPort_t *)(pstChnPass->pstInputPorts + pstChnPass->u32InputPortNum);
    pstChnPass->s32PassId = s32PassId;
    pstChnPass->u32MagicNumber = __MI_SYS_CHNPASS_MAGIC_NUM__;

    for (u32PortId = 0; u32PortId < pstChnPass->u32InputPortNum; u32PortId++)
        _MI_SYS_IMPL_InitInputPort(pstChnPass, u32PortId, &pstChnPass->pstInputPorts[u32PortId]);
    for (u32PortId = 0; u32PortId < pstChnPass->u32OutputPortNum; u32PortId++)
        _MI_SYS_IMPL_InitOutputPort(pstChnPass, u32PortId, &pstChnPass->pstOutputPorts[u32PortId]);

    MI_SYS_InferGraph_InitChnPassDAGInfo(pstChnPass);
    DBG_INFO(2214, "pstChnPass[%p] mod[%u] dev[%u] chn[%u] pass[%u] u32InputPortNum[%u] u32OutputPortNum[%u] chnPass create successfully\n",
             pstChnPass, pstChnPass->pstDevPass->pstModDev->eModuleId, pstChnPass->pstDevPass->pstModDev->u32DevId,
             pstChnPass->pstDevChn->u32ChannelId, pstChnPass->s32PassId,
             pstChnPass->u32InputPortNum, pstChnPass->u32OutputPortNum);
    DBG_EXIT_OK(2215);
    return MI_SUCCESS;
}

static void _MI_SYS_IMPL_DeInitChnPass(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_DevChn_t *pstDevChn)
{
    MI_U32 u32PortId;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 ret;

    MI_SYS_BUG_ON(2226, pstChnPass->pstDevChn != pstDevChn);
    MI_SYS_InferGraph_DeInitChnPassDAGInfo(pstChnPass);

    for (u32PortId = 0; u32PortId < pstChnPass->u32InputPortNum; u32PortId++)
    {
        pstInputPort = &pstChnPass->pstInputPorts[u32PortId];
        MI_SYS_BUG_ON(2232, !pstInputPort || pstInputPort->u32MagicNumber!=__MI_SYS_INPUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(2233, pstInputPort->pstChnPass != pstChnPass);
        ret = _MI_SYS_IMPL_DeInitInputPort(pstInputPort);
        if (ret != MI_SUCCESS)
        {
            DBG_ERR(2239, "release Input Port(%ul of module%d:%d) fail %d\n",
                    u32PortId, pstDevChn->pstModDev->u32DevId, pstDevChn->pstModDev->eModuleId, ret);
            MI_SYS_BUG_ON(2240, 1);
        }
    }

    for (u32PortId = 0; u32PortId < pstChnPass->u32OutputPortNum; u32PortId++)
    {
        pstOutputPort = &pstChnPass->pstOutputPorts[u32PortId];
        MI_SYS_BUG_ON(2247, !pstOutputPort || pstOutputPort->u32MagicNumber!=__MI_SYS_OUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(2248, pstOutputPort->pstChnPass->pstDevChn != pstDevChn);
        ret = _MI_SYS_IMPL_DeInitOutputPort(pstOutputPort);
        if (ret != MI_SUCCESS)
        {
            DBG_ERR(2254, "release Output Port(%ul of module%d:%d) fail %d\n",
                    u32PortId, pstDevChn->pstModDev->u32DevId, pstDevChn->pstModDev->eModuleId, ret);
            MI_SYS_BUG_ON(2255, 1);
        }
    }

    DBG_API(2261, "mod%u dev%d pass%d chn%d\n", pstChnPass->pstDevChn->pstModDev->eModuleId,
             pstChnPass->pstDevChn->pstModDev->u32DevId, pstChnPass->s32PassId, pstChnPass->pstDevChn->u32ChannelId);
    CamOsMemRelease(pstChnPass->pstInputPorts);
    memset(pstChnPass, 0x25, sizeof(MI_SYS_ChnPass_t));
    DBG_API(2264, "end\n");
    DBG_EXIT_OK(2265);
}

MI_S32 _MI_SYS_IMPL_InitChannel(MI_SYS_DevChn_t *pstDevChn, MI_SYS_ModDev_t *pstModDev, mi_sys_ModuleDevInfo_t *pstModuleInfo)
{
    MI_S32 s32PassId;

    MI_SYS_BUG_ON(2272, !pstDevChn || !pstModDev || !pstModuleInfo);
    DBG_ENTER(2274);

    pstDevChn->pstModDev = pstModDev;
    for (s32PassId = 0; s32PassId < pstModDev->u32DevPassNum; s32PassId++)
        _MI_SYS_IMPL_InitChnPass(pstDevChn, s32PassId, pstModuleInfo);

    pstDevChn->u32MagicNumber = __MI_SYS_DEVCHN_MAGIC_NUM__;
    pstDevChn->pu8MMAHeapName = NULL;
    CamOsAtomicSet(&pstDevChn->chnIsrDone, 0);
    if (pstDevChn->pstModDev->bEnableMmu && !strcmp(mi_sys_GetPlatformName(), "I2M"))
    {
        char *duplicated_name = mi_strndup((MI_U8 *)"MMU_MMA", 64);

        if (!duplicated_name)
        {
            DBG_EXIT_ERR(2292, "\n");
            return MI_ERR_SYS_FAILED;
        }
        pstDevChn->pu8MMAHeapName = duplicated_name;
    }
    mi_sys_init_allocator_collection(&pstDevChn->stAllocatorCollection);
    pstDevChn->bChnEnable = FALSE;

    DBG_EXIT_OK(2301);
    return MI_SUCCESS;
}

void _MI_SYS_IMPL_DeinitChannel(MI_SYS_DevChn_t *pstDevChn)
{
    MI_S32 s32PassId;
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_ChnPass_t *pstChnPass;

    MI_SYS_BUG_ON(2311, !pstDevChn);
    MI_SYS_BUG_ON(2312, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    pstModDev = pstDevChn->pstModDev;
    MI_SYS_BUG_ON(2315, !pstDevChn->pstModDev);
    MI_SYS_BUG_ON(2316, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    for (s32PassId = pstModDev->u32DevPassNum - 1; s32PassId >= 0; s32PassId--)
    {
        pstChnPass = &pstDevChn->astChnPass[s32PassId];
        MI_SYS_BUG_ON(2321, !pstChnPass || pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__);
        _MI_SYS_IMPL_DeInitChnPass(pstChnPass, pstDevChn);
    }
    mi_sys_deinit_allocator_collection(&pstDevChn->stAllocatorCollection);
    if (pstDevChn->pu8MMAHeapName)
        CamOsMemRelease(pstDevChn->pu8MMAHeapName);

    DBG_API(2329, "mod%u dev%d chn%d\n", pstModDev->eModuleId, pstModDev->u32DevId, pstDevChn->u32ChannelId);
    memset(pstDevChn, 0x26, sizeof(MI_SYS_DevChn_t));
    DBG_API(2331, "end\n");
}

static MI_BOOL _MI_SYS_IMPL_IsOutputPortEnabled(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_BUG_ON(2336, !pstOutputPort || !pstOutputPort->pstChnPass || !pstOutputPort->pstChnPass->pstDevChn);
    DBG_INFO(2337, "pstOutputPort:%p, pstChnPass%p, pstDevChn%p bChnEnable[%u] bPortEnable[%u]\n", pstOutputPort,
             pstOutputPort->pstChnPass, pstOutputPort->pstChnPass->pstDevChn,
             pstOutputPort->pstChnPass->pstDevChn->bChnEnable, pstOutputPort->bPortEnable);
    return pstOutputPort->pstChnPass->pstDevChn->bChnEnable && pstOutputPort->bPortEnable;
}

static MI_BOOL _MI_SYS_IMPL_IsInputPortEnabled(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(2342, !pstInputPort || !pstInputPort->pstChnPass || !pstInputPort->pstChnPass->pstDevChn);
    DBG_INFO(2343, "pstInputPort:%p, pstChnPass%p, pstDevChn%p bChnEnable[%u] bPortEnable[%u]\n", pstInputPort,
             pstInputPort->pstChnPass, pstInputPort->pstChnPass->pstDevChn,
             pstInputPort->pstChnPass->pstDevChn->bChnEnable, pstInputPort->bPortEnable);
    return pstInputPort->pstChnPass->pstDevChn->bChnEnable && pstInputPort->bPortEnable;
}

void _MI_SYS_IMPL_DupBufrefIntoDrvBkRefQueue(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufRef_t *pstBufRef)
{
    MI_SYS_BufRef_t *pstNewBufRef;
    MI_S32 isOutputEnabled;

    MI_SYS_BUG_ON(2352, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(2353, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2354, !pstOutputPort->pstChnPass->pstDevChn ||pstOutputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(2355, !pstBufRef);

    isOutputEnabled = _MI_SYS_IMPL_IsOutputPortEnabled(pstOutputPort);
    if (isOutputEnabled && pstOutputPort->u32DrvBkRefFifoDepth)
    {
        pstNewBufRef = mi_sys_dup_bufref(pstBufRef, NULL, NULL, pstOutputPort->pstChnPass->pstDevChn->u32ChannelId);
        if (pstNewBufRef)
            mi_sys_add_to_queue_tail(pstNewBufRef, &pstOutputPort->stDrvBkRefFifoQueue);
    }

    while (!isOutputEnabled || pstOutputPort->stDrvBkRefFifoQueue.queue_buf_count > pstOutputPort->u32DrvBkRefFifoDepth)
    {
        MI_SYS_BufRef_t *pstTmpBufRef = mi_sys_remove_from_queue_head(&pstOutputPort->stDrvBkRefFifoQueue);

        if (!pstTmpBufRef)
            break;
        mi_sys_release_bufref(pstTmpBufRef);
    }
}

void _MI_SYS_IMPL_DupBufrefIntoOutputFifoQueue(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufRef_t *pstBufRef)
{
    MI_SYS_BufRef_t *pstNewBufRef;
    int iValidFifoCnt;

    MI_SYS_BUG_ON(2380, !pstOutputPort ||pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(2381, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2382, !pstOutputPort->pstChnPass->pstDevChn ||pstOutputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(2383, !pstBufRef);

    iValidFifoCnt = pstOutputPort->u32UsrFifoCount - CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt);
    if (iValidFifoCnt > 0 && _MI_SYS_IMPL_IsOutputPortEnabled(pstOutputPort))
    {
        pstNewBufRef = mi_sys_dup_bufref(pstBufRef, NULL, NULL, pstOutputPort->pstChnPass->pstDevChn->u32ChannelId);
        if (!pstNewBufRef)
        {
            DBG_WRN(2392, "mi_sys_dup_bufref_into_output_fifo_queue no mem!\n");
            return;
        }
        mi_sys_add_to_queue_tail(pstNewBufRef, &pstOutputPort->stUsrGetFifoBufQueue);
        pstOutputPort->u64UsrGetFifoBufQueueAddCnt++;

        while (pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count > iValidFifoCnt)
        {
            MI_SYS_BufRef_t *pstTmpBufRef = mi_sys_remove_from_queue_head(&pstOutputPort->stUsrGetFifoBufQueue);

            if (!pstTmpBufRef)
                MI_SYS_BUG(2402);
            mi_sys_release_bufref(pstTmpBufRef);
            pstOutputPort->u64UsrGetFifoBufQueueDiscardCnt++;
        }

        if (pstOutputPort->pstPollFile)
        {
            CamOsTsemDown(&pstOutputPort->stPollSemlock);
            if (pstOutputPort->pstPollFile)
                MI_COMMON_WakeUpClient(pstOutputPort->pstPollFile);
            CamOsTsemUp(&pstOutputPort->stPollSemlock);
        }
    }
    else
    {
        MI_SYS_BufRef_t *pstTmpBufRef;

        while ((pstTmpBufRef = mi_sys_remove_from_queue_head(&pstOutputPort->stUsrGetFifoBufQueue)))
            mi_sys_release_bufref(pstTmpBufRef);
    }
}

void _MI_SYS_IMPL_DupBufrefIntoBindInQueue(MI_SYS_InputPort_t *pstIntputPort, MI_SYS_BufRef_t *pstBufRef)
{
    MI_SYS_BufRef_t *pstNewBufRef;

    MI_SYS_BUG_ON(2425, !pstIntputPort ||pstIntputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(2426, !pstIntputPort->pstChnPass || pstIntputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2427, !pstIntputPort->pstChnPass->pstDevChn ||pstIntputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(2428, !pstBufRef);

    if (_MI_SYS_IMPL_IsInputPortEnabled(pstIntputPort) && pstIntputPort->bNeedLockBindIn)
    {
        pstNewBufRef = mi_sys_dup_bufref(pstBufRef, NULL, NULL, pstIntputPort->pstChnPass->pstDevChn->u32ChannelId);
        if (!pstNewBufRef)
        {
            DBG_WRN(2435, "mi_sys_dup_bufref_into_BindIn_queue no mem!\n");
            return;
        }
        mi_sys_add_to_queue_tail(pstNewBufRef, &pstIntputPort->stDumpBindInBufQueue);

        while (pstIntputPort->stDumpBindInBufQueue.queue_buf_count > 1)
        {
            MI_SYS_BufRef_t *pstTmpBufRef = mi_sys_remove_from_queue_head(&pstIntputPort->stDumpBindInBufQueue);

            if (!pstTmpBufRef)
                MI_SYS_BUG_ON(2444, 1);
            mi_sys_release_bufref(pstTmpBufRef);
        }
    }
    else
    {
        do
        {
            pstNewBufRef = mi_sys_remove_from_queue_head(&pstIntputPort->stDumpBindInBufQueue);
            if (!pstNewBufRef)
                break;
            mi_sys_release_bufref(pstNewBufRef);
        } while (1);
    }
}

void _MI_SYS_IMPL_DupBufrefIntoInjectQueue(MI_SYS_InputPort_t *pstIntputPort, MI_SYS_BufRef_t *pstBufRef)
{
    MI_SYS_BufRef_t *pstNewBufRef;

    MI_SYS_BUG_ON(2465, !pstIntputPort ||pstIntputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(2466, !pstIntputPort->pstChnPass || pstIntputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2467, !pstIntputPort->pstChnPass->pstDevChn ||pstIntputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(2468, !pstBufRef);

    if (_MI_SYS_IMPL_IsInputPortEnabled(pstIntputPort) && pstIntputPort->bNeedLockInject)
    {
        pstNewBufRef = mi_sys_dup_bufref(pstBufRef, NULL, NULL, pstIntputPort->pstChnPass->pstDevChn->u32ChannelId);
        if (!pstNewBufRef)
        {
            DBG_WRN(2475, "mi_sys_dup_bufref_into_BindIn_queue no mem!\n");
            return;
        }
        mi_sys_add_to_queue_tail(pstNewBufRef, &pstIntputPort->stDumpInjectBufQueue);

        while (pstIntputPort->stDumpInjectBufQueue.queue_buf_count > 1)
        {
            MI_SYS_BufRef_t *pstTmpBufRef = mi_sys_remove_from_queue_head(&pstIntputPort->stDumpInjectBufQueue);

            if (!pstTmpBufRef)
                MI_SYS_BUG_ON(2484, 1);
            mi_sys_release_bufref(pstTmpBufRef);
        }
    }
    else
    {
        do
        {
            pstNewBufRef = mi_sys_remove_from_queue_head(&pstIntputPort->stDumpInjectBufQueue);
            if (!pstNewBufRef)
                break;
            mi_sys_release_bufref(pstNewBufRef);
        } while (1);
    }
}

static inline void _MI_SYS_IMPL_AddToListTail(MI_SYS_BufRef_t *pstBufRef, struct CamOsListHead_t *pListHead, size_t
                                        nlist_mem_offset, MI_BOOL bCheckChnIdCoherence)
{
    struct CamOsListHead_t *pCurList;
    struct CamOsListHead_t *insertListhead;
    MI_SYS_BufRef_t *pstCurBuf;

    for (pCurList = pListHead->pPrev; pCurList != pListHead; pCurList = pCurList->pPrev)
    {
        pstCurBuf = (MI_SYS_BufRef_t *)((char *)pCurList - nlist_mem_offset);
        MI_SYS_BUG_ON(2510, bCheckChnIdCoherence && pstCurBuf->u32ChannelId != pstBufRef->u32ChannelId);
        if (pstBufRef->uTimeStamp.s64FireTimeStampInNS >= pstCurBuf->uTimeStamp.s64FireTimeStampInNS)
            break;
    }
    insertListhead = (struct CamOsListHead_t *)((char *)pstBufRef + nlist_mem_offset);
    pCurList->pNext->pPrev = insertListhead;
    insertListhead->pNext = pCurList->pNext;
    pCurList->pNext = insertListhead;
    insertListhead->pPrev = pCurList;
}

static inline void _MI_SYS_IMPL_AddToListHead(MI_SYS_BufRef_t *pstNewBufRef, struct CamOsListHead_t *pListHead, size_t
                                        nlist_mem_offset, MI_BOOL bCheckChnIdCoherence)
{
    struct CamOsListHead_t *pCurList;
    struct CamOsListHead_t *insertListhead;
    MI_SYS_BufRef_t *pstCurBuf;

    CAM_OS_LIST_FOR_EACH(pCurList, pListHead)
    {
        pstCurBuf = (MI_SYS_BufRef_t *)((char *)pCurList - nlist_mem_offset);
        MI_SYS_BUG_ON(2530, bCheckChnIdCoherence && pstCurBuf->u32ChannelId != pstNewBufRef->u32ChannelId);
        if (pstCurBuf->uTimeStamp.s64FireTimeStampInNS >= pstNewBufRef->uTimeStamp.s64FireTimeStampInNS)
            break;
    }
    insertListhead = (struct CamOsListHead_t *)((char *)pstNewBufRef + nlist_mem_offset);

    pCurList->pPrev->pNext = insertListhead;
    insertListhead->pPrev = pCurList->pPrev;
    insertListhead->pNext = pCurList;
    pCurList->pPrev = insertListhead;
}

MI_SYS_Allocator_Collection_t g_stGlobalVBPOOLAllocatorCollection;

MI_S32 _MI_SYS_IMPL_InputPortRewindBuf(MI_SYS_BufRef_t *pstBufRef)
{
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pstBufRef->pCBData;

    MI_SYS_BUG_ON(2548, !pstInputPort ||pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(2549, !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2550, !pstInputPort->pstChnPass->pstDevChn || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(2551, pstInputPort->pstChnPass->pstDevChn->u32ChannelId != pstBufRef->u32ChannelId);
    DBG_INFO(2553, "pstBufRef:%p, pstBufAllocation:%p\n", pstBufRef, pstBufRef->pstBufAllocation);

    if (_MI_SYS_IMPL_IsInputPortEnabled(pstInputPort))
    {
        CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
        _MI_SYS_IMPL_AddToListHead(pstBufRef, &pstInputPort->pstDevPass->cur_working_input_queue,
                                   offsetof(MI_SYS_BufRef_t, list_in_pass), FALSE);
        _MI_SYS_IMPL_AddToListHead(pstBufRef, &pstInputPort->cur_working_input_queue,
                                   offsetof(MI_SYS_BufRef_t, list_in_port), TRUE);
        CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    }
    else
    {
        mi_sys_release_bufref(pstBufRef);
    }
    pstInputPort->u32RewindCnt++;

    return MI_SUCCESS;
}

static inline void _MI_SYS_IMPL_FlushNReleaseBuf(MI_SYS_BufRef_t *pstBufRef)
{
    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (pstBufRef->bufinfo.stRawData.pVirAddr && pstBufRef->bufinfo.stRawData.u32ContentSize)
            MI_SYS_IMPL_FlushInvCache(pstBufRef->bufinfo.stRawData.pVirAddr, pstBufRef->bufinfo.stRawData.u32ContentSize);
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
    }
    else
    {
        if (pstBufRef->bufinfo.stFrameData.pVirAddr[0] && pstBufRef->bufinfo.stFrameData.u32BufSize)
            MI_SYS_IMPL_FlushInvCache(pstBufRef->bufinfo.stFrameData.pVirAddr[0], pstBufRef->bufinfo.stFrameData.u32BufSize);
    }
    mi_sys_release_bufref(pstBufRef);
}

static MI_S32 _MI_SYS_IMPL_InputPortFinishBuf(MI_SYS_BufRef_t *pstBufRef)
{
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pstBufRef->pCBData;

    MI_SYS_BUG_ON(2598, !pstInputPort);
    MI_SYS_BUG_ON(2599, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    DBG_INFO(2600, "pstBufAllocation:%p\n", pstBufRef->pstBufAllocation);

    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
    CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);

    _MI_SYS_IMPL_FlushNReleaseBuf(pstBufRef);
    pstInputPort->u32FinishCnt++;

    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_OutputPortRewindBuf(MI_SYS_BufRef_t *pstBufRef)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON(2615, !pstBufRef);
    pstOutputPort = (MI_SYS_OutputPort_t *)pstBufRef->pCBData;
    MI_SYS_BUG_ON(2617, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    if (!((pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FRAME
           || pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
          && pstBufRef->bufinfo.stFrameData.ePhylayoutType == REALTIME_FRAME_DATA))
    {
        MI_SYS_BUG_ON(2624, pstBufRef->pstBufAllocation==NULL);
        MI_SYS_BUG_ON(2625, pstBufRef->pstBufAllocation->ops.OnRelease != _MI_SYS_IMPL_Ouputport_wrapper_allocation_on_release);
        MI_SYS_BUG_ON(2626, pstBufRef->pstBufAllocation->private1 == NULL);
        pstBufRef->pstBufAllocation->ops.OnRelease = pstBufRef->pstBufAllocation->private1;
        pstBufRef->pstBufAllocation->private1 = NULL;
        _MI_SYS_IMPL_FreeOutputBufOwner(pstBufRef->pstBufAllocation->private2);
        pstBufRef->pstBufAllocation->private2 = NULL;
        CamOsAtomicDecReturn(&pstOutputPort->totalOutputPortInUsedBuf);
    }
    mi_sys_release_bufref(pstBufRef);
    pstOutputPort->u32RewindCnt++;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_CopyBufinfoFromUsr(MI_SYS_BufInfo_t *pstInternalBufInfo, MI_SYS_BufInfo_t *pstUsrBufInfo)
{
    MI_SYS_WindowRect_t *pstUsrCrop;

    pstInternalBufInfo->u64Pts = pstUsrBufInfo->u64Pts;
    pstInternalBufInfo->bEndOfStream = pstUsrBufInfo->bEndOfStream;

    switch (pstInternalBufInfo->eBufType)
    {
        case E_MI_SYS_BUFDATA_RAW:
            if (pstUsrBufInfo->stRawData.u32ContentSize > pstInternalBufInfo->stRawData.u32BufSize)
            {
                DBG_WRN(2649, "Usr BufInfo invalid\n");
                break;
            }
            pstInternalBufInfo->stRawData.u32ContentSize = pstUsrBufInfo->stRawData.u32ContentSize;
            break;
        case E_MI_SYS_BUFDATA_FRAME:
            pstInternalBufInfo->stFrameData.eCompressMode = pstUsrBufInfo->stFrameData.eCompressMode;
            pstInternalBufInfo->stFrameData.eFieldType = pstUsrBufInfo->stFrameData.eFieldType;
            pstInternalBufInfo->stFrameData.eTileMode = pstUsrBufInfo->stFrameData.eTileMode;
            pstUsrCrop = &pstUsrBufInfo->stFrameData.stContentCropWindow;
            /* a window that is empty or not inside the picture is not the program's wish */
            if (pstUsrCrop->u16Width && pstUsrCrop->u16Height
                && pstUsrCrop->u16X + pstUsrCrop->u16Width <= pstInternalBufInfo->stFrameData.u16Width
                && pstUsrCrop->u16Y + pstUsrCrop->u16Height <= pstInternalBufInfo->stFrameData.u16Height)
                pstInternalBufInfo->stFrameData.stContentCropWindow = *pstUsrCrop;
            break;
        case E_MI_SYS_BUFDATA_META:
            DBG_WRN(2662, " should not arrive here!");
            break;
        default:
            MI_SYS_BUG_ON(2665, 1);
    }

    return MI_SUCCESS;
}

MI_SYS_BufRef_t *_MI_SYS_IMPL_AllocBufDefaultPolicy(struct MI_SYS_DevChn_s *pstDevChn, struct MI_SYS_BufConf_s
                                        *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U8 *buf_name)
{
    MI_SYS_BufferAllocation_t *pBufAllocation;
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_ModDev_t *pstModDev;

    MI_SYS_BUG_ON(2677, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(2678, !pstBufConfig);
    pstModDev = pstDevChn->pstModDev;
    MI_SYS_BUG_ON(2681, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pBufAllocation = mi_sys_alloc_from_allocator_collection(&pstModDev->stAllocatorCollection, pstBufConfig);
    if (!pBufAllocation)
        pBufAllocation = mi_sys_alloc_from_allocator_collection(&g_stGlobalVBPOOLAllocatorCollection, pstBufConfig);
    if (!pBufAllocation)
    {
        pBufAllocation = mi_sys_alloc_from_mma_allocators(pstDevChn->pu8MMAHeapName, (char *)buf_name, pstBufConfig);
        if (!pBufAllocation && pstDevChn->pu8MMAHeapName && !strcmp(pstDevChn->pu8MMAHeapName, "MMU_MMA"))
            pBufAllocation = mi_sys_alloc_from_mma_allocators(NULL, (char *)buf_name, pstBufConfig);
    }

    if (!pBufAllocation)
    {
        DBG_WRN(2698, "Can't Find Buf Allocation Error\n");
        return NULL;
    }

    pstBufRef = mi_sys_create_bufref(pBufAllocation, pstBufConfig, onRelCB, pCBData, pstDevChn->u32ChannelId);
    if (!pstBufRef)
    {
        pBufAllocation->ops.OnRelease(pBufAllocation);
        DBG_ERR(2706, "Create BufRef Faild\n");
        return NULL;
    }
    MI_SYS_BUG_ON(2710, CamOsAtomicRead(&pstBufRef->pstBufAllocation->ref_cnt) !=1);

    return pstBufRef;
}

MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortInfo(MI_SYS_ChnPort_t *pstChnPort)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    MI_SYS_InputPort_t *pstInputPort = NULL;
    MI_U32 u32PassId;
    MI_U32 u32PortId;

    MI_SYS_BUG_ON(2722, pstChnPort == NULL);

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(2728, !pstModDev);
        MI_SYS_BUG_ON(2729, pstModDev->u32DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(2730, pstModDev->u32DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(2733, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
        MI_SYS_BUG_ON(2734, pstModDev->u32DevPassNum > MI_SYS_MAX_DEV_PASS_CNT);
        DBG_INFO(2735, " found pstModDev[%d,%u], want pstChnPort[%d,%u]\n", pstModDev->eModuleId, pstModDev->u32DevId,
                 pstChnPort->eModId, pstChnPort->u32DevId);

        if (pstModDev->eModuleId == pstChnPort->eModId && pstModDev->u32DevId == pstChnPort->u32DevId)
        {
            if (pstChnPort->u32PortId >= pstModDev->u32DevInputPortNum)
                break;
            if (pstChnPort->u32ChnId >= pstModDev->u32DevChnNum)
                break;
            if (pstModDev->astModuleDevOps.onGetInterBindInputPortPassId)
            {
                pstModDev->astModuleDevOps.onGetInterBindInputPortPassId(pstModDev, pstChnPort, &u32PassId, &u32PortId,
                                                                        pstModDev->pUsrData);
                MI_SYS_BUG_ON(2745, u32PassId >= pstModDev->u32DevPassNum);
                MI_SYS_BUG_ON(2746, u32PortId >= pstModDev->u32DevInputPortNum);
            }
            else
            {
                u32PassId = 0;
                u32PortId = pstChnPort->u32PortId;
            }
            MI_SYS_BUG_ON(2753, pstChnPort->u32PortId >= pstModDev->astDevPass[u32PassId].u32InputPortNum);

            pstInputPort = &pstModDev->astDevChn[pstChnPort->u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
            break;
        }
    }

    if (!pstInputPort)
        DBG_ERR(2760, "not found [eModId %d,u32DevId %u]\n", pstChnPort->eModId, pstChnPort->u32DevId);
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);
    return pstInputPort;
}

MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetOutputPortInfo(MI_SYS_ChnPort_t *pstChnPort)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    MI_SYS_OutputPort_t *pstOutputPort = NULL;
    MI_U32 u32PassId;
    MI_U32 u32PortId;

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(2779, !pstModDev);
        MI_SYS_BUG_ON(2780, pstModDev->u32DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(2781, pstModDev->u32DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(2784, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
        MI_SYS_BUG_ON(2785, pstModDev->u32DevPassNum > MI_SYS_MAX_DEV_PASS_CNT);

        if (pstModDev->eModuleId == pstChnPort->eModId && pstModDev->u32DevId == pstChnPort->u32DevId)
        {
            if (pstChnPort->u32PortId >= pstModDev->u32DevOutputPortNum)
                break;
            if (pstChnPort->u32ChnId >= pstModDev->u32DevChnNum)
                break;
            if (pstModDev->astModuleDevOps.onGetInterBindOutputPortPassId)
            {
                pstModDev->astModuleDevOps.onGetInterBindOutputPortPassId(pstModDev, pstChnPort, &u32PassId,
                                                                         &u32PortId, pstModDev->pUsrData);
                MI_SYS_BUG_ON(2796, u32PassId >= pstModDev->u32DevPassNum);
                MI_SYS_BUG_ON(2797, u32PortId >= pstModDev->u32DevOutputPortNum);
            }
            else
            {
                u32PassId = pstModDev->u32DevPassNum - 1;
                u32PortId = pstChnPort->u32PortId;
            }
            MI_SYS_BUG_ON(2804, u32PortId >= pstModDev->astDevPass[u32PassId].u32OutputPortNum);

            pstOutputPort = &pstModDev->astDevChn[pstChnPort->u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
            break;
        }
    }

    if (!pstOutputPort)
        DBG_ERR(2812, "not found [eModId %d,u32DevId %u, chnID=%u, outputPortId=%u]\n", pstChnPort->eModId,
                 pstChnPort->u32DevId, pstChnPort->u32ChnId, pstChnPort->u32PortId);
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);
    return pstOutputPort;
}

MI_SYS_BufRef_t *_MI_SYS_IMPL_UserGetOutputPortBuf(MI_SYS_ChnPort_t *pstChnPort)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_BufRef_t *pstRetBufRef;

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstChnPort);
    if (!pstOutputPort)
        return NULL;
    MI_SYS_BUG_ON(2829, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    if (!_MI_SYS_IMPL_IsOutputPortEnabled(pstOutputPort))
        return NULL;

    pstBufRef = mi_sys_remove_from_queue_head(&pstOutputPort->stUsrGetFifoBufQueue);
    if (!pstBufRef)
        return NULL;

    pstRetBufRef = mi_sys_dup_bufref(pstBufRef, _MI_SYS_IMPL_OutputUsrBufOnBufRefRelFunc, pstOutputPort,
                                     pstOutputPort->pstChnPass->pstDevChn->u32ChannelId);
    if (pstRetBufRef)
        CamOsAtomicIncReturn(&pstOutputPort->usrLockedBufCnt);
    mi_sys_release_bufref(pstBufRef);

    return pstRetBufRef;
}

MI_S32 _MI_SYS_IMPL_MemCacheCreate(void)
{
    CamOsMemCacheCreate(&mi_sys_bufref_cachep, "mi_sys_bufref_cachep", sizeof(MI_SYS_BufRef_t), 1);
    CamOsMemCacheCreate(&mi_sys_inputtaskinfo_cachep, "mi_sys_internal_inputtaskinfo_cachep",
                        sizeof(mi_sys_InternalChnInputTaskInfo_t), 1);
    CamOsMemCacheCreate(&mi_sys_outputtaskinfo_cachep, "mi_sys_internal_outputtaskinfo_cachep",
                        sizeof(mi_sys_InternalChnOutputTaskInfo_t), 1);
    CamOsMemCacheCreate(&mi_sys_mma_allocation_cachep, "mi_sys_mma_allocation_cachep", sizeof(mi_sys_mma_buf_allocation_t), 1);
    CamOsMemCacheCreate(&g_mi_sys_chunk_cachep, "g_mi_sys_chunk_cachep", sizeof(mi_sys_chunk_t), 1);
    CamOsMemCacheCreate(&mi_sys_meta_allocation_cachep, "mi_sys_meta_allocation_cachep", sizeof(mi_sys_meta_buf_allocation_t), 1);
    DBG_INFO(2875, "%p, %p, %p\n", &mi_sys_bufref_cachep, &mi_sys_inputtaskinfo_cachep, &mi_sys_outputtaskinfo_cachep);
    DBG_INFO(2876, "%p, %p\n", &mi_sys_mma_allocation_cachep, &g_mi_sys_chunk_cachep);

    return MI_SUCCESS;
}

MI_S32 _MI_SYS_IMPL_MemCacheDestroy(void)
{
    CamOsMemCacheDestroy(&mi_sys_bufref_cachep);
    CamOsMemCacheDestroy(&mi_sys_inputtaskinfo_cachep);
    CamOsMemCacheDestroy(&mi_sys_outputtaskinfo_cachep);
    CamOsMemCacheDestroy(&mi_sys_mma_allocation_cachep);
    CamOsMemCacheDestroy(&g_mi_sys_chunk_cachep);
    CamOsMemCacheDestroy(&mi_sys_meta_allocation_cachep);

    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_MmaHeapInit(void)
{
    int j, k;
    int miu = -1;
    mi_sys_mma_allocator_t *pmma_allocator;
    const MI_SYSCFG_MemoryInfo_t *pstMem = NULL;
    unsigned long mmu_size = 0;
    unsigned long long mmu_reservert_start = 0;

    for (j = 0; j < mstar_driver_boot_mma_buffer_num; j++)
    {
        if (mma_config[j].size == 0)
            continue;

        if (!strncmp("MMU_MMA", mma_config[j].name, 7))
        {
            if (!strcmp(Chip_Get_Platform_Name(), "I2M") && Chip_Get_Revision() == 1)
            {
                MI_SYSCFG_GetMemoryInfo(&pstMem);
                if (pstMem && pstMem->u32TotalSize == 0x4000000)
                {
                    mmu_reservert_start = mma_config[j].reserved_start;
                    miu = mma_config[j].miu;
                    mmu_size = mma_config[j].size;
                    mma_config[j].miu = 0;
                    mma_config[j].size = 0;
                    memset(mma_config[j].name, 0, sizeof(mma_config[j].name));
                    continue;
                }
            }
        }
        else if (mma_config[j].miu == miu && mmu_size)
        {
            if (mma_config[j].reserved_start > mmu_reservert_start)
                mma_config[j].reserved_start = mmu_reservert_start;
            mma_config[j].size += mmu_size;
            miu = -1;
            mmu_size = 0;
        }

        for (k = 0; k < strlen(mma_config[j].name); k++)
            CamOsPrintf("%c", mma_config[j].name[k]);
        CamOsPrintf("    miu=%d,sz=%lx  reserved_start=%p\n", mma_config[j].miu, mma_config[j].size,
               (void *)(unsigned long)mma_config[j].reserved_start);

        if (mma_config[j].reserved_start == INVALID_PHY_ADDR)
        {
            CamOsPrintf("fail,error,reserved size is not 0,but reserved_start is INVALID_PHY_ADDR,may memblock_find_in_range fail\n");
            MI_SYS_BUG_ON(2986, 1);
        }
        MI_SYS_BUG_ON(2999, mma_config[j].reserved_start%PAGE_SIZE);

        if (mma_config[j].max_end_offset_to_curr_bus_base != 0
            && mma_config[j].max_end_offset_to_curr_bus_base != 0xFFFFFFFF)
            mma_config_exist_max_offset_to_curr_lx_mem = TRUE;

        pmma_allocator = mi_sys_mma_allocator_create(mma_config[j].name, mma_config[j].reserved_start, mma_config[j].size);
        if (pmma_allocator)
        {
            CamOsTsemDown(&g_mma_list_semlock);
            CAM_OS_LIST_ADD_TAIL(&pmma_allocator->list, &g_mma_heap_list);
            CamOsTsemUp(&g_mma_list_semlock);
            MI_SYS_BUG_ON(3031, deleteKRange(pmma_allocator->heap_base_cpu_bus_addr, pmma_allocator->length) != MI_SUCCESS);
            CamOsPrintf("mi_sys_mma_allocator_create success, heap_base_addr=%llx length=%lx \n",
                   pmma_allocator->heap_base_cpu_bus_addr, pmma_allocator->length);
        }
        else
        {
            DBG_ERR(3039, "mi_sys_mma_allocator_create fail \n");
            return MI_ERR_SYS_NOMEM;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_MmaHeapExit(void)
{
    int ret;
    int ref_cnt;
    mi_sys_mma_allocator_t *pst_mma_allocator = NULL;
    struct CamOsListHead_t *pos, *q;

    CamOsTsemDown(&g_mma_list_semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mma_heap_list)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        MI_SYS_BUG_ON(3112, pst_mma_allocator->u32MagicNumber!=__MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        MI_SYS_BUG_ON(3113, CAM_OS_LIST_EMPTY(&pst_mma_allocator->list));
        CAM_OS_LIST_DEL(&pst_mma_allocator->list);
        CAM_OS_INIT_LIST_HEAD(&pst_mma_allocator->list);
        break;
    }
    CamOsTsemUp(&g_mma_list_semlock);

    if (pst_mma_allocator)
    {
        CamOsTsemDown(&pst_mma_allocator->semlock);
        mi_sys_deinit_chunk(&pst_mma_allocator->chunk_mgr);
        CamOsTsemUp(&pst_mma_allocator->semlock);
        ref_cnt = CamOsAtomicDecReturn(&pst_mma_allocator->stdAllocator.ref_cnt);
        MI_SYS_BUG_ON(3140, ref_cnt != 0);
        ret = addKRange(pst_mma_allocator->heap_base_cpu_bus_addr, pst_mma_allocator->length);
        MI_SYS_BUG_ON(3143, ret != MI_SUCCESS);
        CamOsTsemDeinit(&pst_mma_allocator->semlock);
        MI_SYS_FILL_LINE(3146, pst_mma_allocator);
        CamOsMemRelease(pst_mma_allocator);
    }

    return MI_SUCCESS;
}

void dump_mi_sys_bufinfo(void)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    MI_U32 u32ChnId, u32PortId, u32PassId;

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);

        CamOsPrintf("=============eModuleId %d==============\n", pstModDev->eModuleId);
        for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
        {
            if (!pstModDev->astDevChn[u32ChnId].bChnEnable)
                continue;
            CamOsPrintf("===========Channel Id(%d)===========\n", u32ChnId);
            for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
            {
                CamOsPrintf("============Pass Id(%d)=============\n", u32PassId);
                for (u32PortId = 0; u32PortId < pstModDev->u32DevInputPortNum; u32PortId++)
                {
                    MI_SYS_InputPort_t *pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];

                    if (pstInputPort && pstInputPort->bPortEnable)
                    {
                        CamOsPrintf("===========Input port(%d)===========\n", u32PortId);
                        CamOsPrintf("BindInputBufQueueCount:%d  UsrInjectBufQueueCount:%d ,usrLockedInjectBufCnt:%d\n",
                                    CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt),
                                    CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt),
                                    CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt));
                    }
                }
                for (u32PortId = 0; u32PortId < pstModDev->u32DevOutputPortNum; u32PortId++)
                {
                    MI_SYS_OutputPort_t *pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];

                    if (pstOutputPort && pstOutputPort->bPortEnable)
                    {
                        CamOsPrintf("===========Output port(%d)===========\n", u32PortId);
                        CamOsPrintf("UsrGetFifoBufQueueCount:%d , totalOutputPortInUsedBufCount:%d ,usrLockedBufCnt:%d\n",
                                    pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count,
                                    CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf),
                                    CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt));
                    }
                }
            }
        }
    }
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);
}

static short unsigned int miuProtectSetValue[16];

MI_SYS_BufRef_t *_MI_SYS_IMPL_UserGetInputPortBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConfig, MI_S32 s32TimeOutMs)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_BufferAllocation_t *pBufAllocation;
    MI_SYS_BufRef_t *pstBufRef;
    MI_BOOL bWaited = FALSE;

    DBG_ENTER(3160);

AGAIN:
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort);
    if (!pstInputPort)
    {
        DBG_ERR(3165, "not found InputPort in [eModId %d,u32DevId %u, u32ChnId %u]\n", pstChnPort->eModId,
                pstChnPort->u32DevId, pstChnPort->u32ChnId);
        return NULL;
    }
    MI_SYS_BUG_ON(3169, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    if (!_MI_SYS_IMPL_IsInputPortEnabled(pstInputPort))
    {
        DBG_WRN(3173, "Input port(%d , %d , %d) is diabled\n", pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                pstInputPort->pstChnPass->pstDevChn->u32ChannelId, pstInputPort->u32PortId);
        return NULL;
    }

    if (!_MI_SYS_IMPL_InputPortHasRoom(pstInputPort))
    {
        if (bWaited || !_MI_SYS_IMPL_WaitInputPortRoom(pstInputPort, s32TimeOutMs < 0 ? 20 : s32TimeOutMs))
            return NULL;
        bWaited = TRUE;
        goto AGAIN;
    }

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        if (pstBufConfig->stFrameCfg.stFrameBufExtraConf.u16BufHAlignment == 0)
            pstBufConfig->stFrameCfg.stFrameBufExtraConf.u16BufHAlignment = pstInputPort->stInputBufExtraConf.u16BufHAlignment;
        if (pstBufConfig->stFrameCfg.stFrameBufExtraConf.u16BufVAlignment == 0)
            pstBufConfig->stFrameCfg.stFrameBufExtraConf.u16BufVAlignment = pstInputPort->stInputBufExtraConf.u16BufVAlignment;
        if (pstBufConfig->stFrameCfg.stFrameBufExtraConf.u16BufChromaAlignment == 0)
            pstBufConfig->stFrameCfg.stFrameBufExtraConf.u16BufChromaAlignment = pstInputPort->stInputBufExtraConf.u16BufChromaAlignment;
    }
    _mi_sys_setBufClearFlag(&pstBufConfig->stFrameCfg.stFrameBufExtraConf,
                            pstBufConfig->stFrameCfg.stFrameBufExtraConf.bClearPadding || pstInputPort->bClearWholeBuf);

    if (pstInputPort->pstCusBufAllocator)
    {
        pBufAllocation = pstInputPort->pstCusBufAllocator->ops->alloc(pstInputPort->pstCusBufAllocator,
                                                                      (char *)pstInputPort->u8PortBufName, pstBufConfig);
        if (!pBufAllocation)
            return NULL;
        pstBufRef = mi_sys_create_bufref(pBufAllocation, pstBufConfig, _MI_SYS_IMPL_UserPutInputPortBuf_Ref_CB,
                                         pstInputPort, pstInputPort->pstChnPass->pstDevChn->u32ChannelId);
        if (!pstBufRef)
        {
            pBufAllocation->ops.OnRelease(pBufAllocation);
            return NULL;
        }
    }
    else
    {
        pstBufRef = _MI_SYS_IMPL_AllocBufDefaultPolicy(pstInputPort->pstChnPass->pstDevChn, pstBufConfig,
                                                       _MI_SYS_IMPL_UserPutInputPortBuf_Ref_CB,
                                                       pstInputPort, pstInputPort->u8PortBufName);
        if (!pstBufRef)
            return NULL;
    }

    MI_SYS_BUG_ON(3221, pstBufRef->onRelCB != _MI_SYS_IMPL_UserPutInputPortBuf_Ref_CB);
    CamOsAtomicIncReturn(&pstInputPort->usrLockedInjectBufCnt);

    return pstBufRef;
}

static MI_S32 MI_SYS_getHZ_info(void)
{
    struct file *filp;
    MI_S8 aStrTimelist[512];
    MI_S32 ret;
    char *pResolutionValue;
    char *pnext = NULL;
    char *pvalue;
    MI_S32 i32HzValue;
    mm_segment_t fs;

    filp = filp_open("/proc/timer_list", O_RDONLY, 0644);
    if (IS_ERR_OR_NULL(filp))
    {
        CamOsPrintf("\x1b[0;36m read /proc/timer_list failed!\n");
        return 100;
    }

    fs = get_fs();
    set_fs(KERNEL_DS);
    filp->f_op->llseek(filp, 0, SEEK_SET);
    ret = vfs_read(filp, (char *)aStrTimelist, sizeof(aStrTimelist) - 1, &filp->f_pos);
    filp_close(filp, NULL);
    set_fs(fs);
    if (!ret)
    {
        CamOsPrintf("\x1b[0;36m read /proc/timer_list failed!\n");
        return 100;
    }

    aStrTimelist[sizeof(aStrTimelist) - 1] = 0;
    pResolutionValue = strstr((char *)aStrTimelist, "CONFIG_HZ:");
    if (!pResolutionValue)
    {
        CamOsPrintf("\x1b[0;36m NO resolution match in /proc/timer_list!\n");
        CamOsPrintf("\x1b[0;36m Please check CONFIG_HZ commit in kernel\n");
        return 100;
    }

    pnext = pResolutionValue;
    pvalue = strsep(&pnext, " ");
    if (!pvalue || !pnext)
    {
        CamOsPrintf("\x1b[0;36m NO resolution match in /proc/timer_list!\n");
        return 100;
    }

    pvalue = strsep(&pnext, " ");
    if (!pvalue || !pnext)
    {
        CamOsPrintf("\x1b[0;36m NO resolution match in /proc/timer_list!\n");
        return 100;
    }

    i32HzValue = simple_strtol(pvalue, NULL, 10);
    CamOsPrintf("Kernel CONFIG_HZ = %d\n", i32HzValue);
    return i32HzValue;
}

static char *parese_Cmdline(char *str)
{
    struct file *filp = NULL;
    int ret = 0;
    unsigned int n = 0;
    mm_segment_t fs;
    char *pCmdline = NULL;
    char cmdline[512];
    static char *pCmd_Section = NULL;

    filp = filp_open("/proc/cmdline", O_RDONLY, 0644);
    if (IS_ERR_OR_NULL(filp))
    {
        CamOsPrintf("\x1b[0;36m read /proc/cmdline failed!\n");
        return NULL;
    }

    fs = get_fs();
    set_fs(KERNEL_DS);
    filp->f_op->llseek(filp, 0, SEEK_SET);
    ret = vfs_read(filp, cmdline, sizeof(cmdline) - 1, &filp->f_pos);
    filp_close(filp, NULL);
    set_fs(fs);
    if (ret == 0)
    {
        CamOsPrintf("\x1b[0;36m read /proc/cmdline failed!\n");
        return NULL;
    }
    cmdline[sizeof(cmdline) - 1] = '\0';

    pCmdline = strstr(cmdline, str);
    if (pCmdline == NULL)
    {
        CamOsPrintf("\x1b[0;36m Can't find str:%s in cmdline failed!\n", str);
        return NULL;
    }
    pCmdline = strchr(pCmdline, '=');
    while (pCmdline[n] != ' ' && pCmdline[n] != '\0')
        n++;

    if (pCmd_Section == NULL)
    {
        pCmd_Section = CamOsMemAlloc(n);
        if (pCmd_Section == NULL)
        {
            CamOsPrintf("\x1b[0;36m malloc fail.. str:%s in cmdline failed!\n", str);
            return NULL;
        }
    }
    strncpy(pCmd_Section, pCmdline + 1, n - 1);
    pCmd_Section[n - 1] = '\0';
    CamOsPrintf("function:%s,pCmd_Section:%s\n", __FUNCTION__, pCmd_Section);

    return pCmd_Section;
}

static MI_S32 parse_miuprotect_file(void)
{
    struct file *filp = NULL;
    MI_S32 ret = 0;
    mm_segment_t fs;
    unsigned char uclength = 0;
    char *dString[16];
    char *ps8After = NULL;
    char *pMiuProtect = NULL;
    char *pNext;
    char strPathDef[128];

    pMiuProtect = CamOsMemAlloc(100);
    if (pMiuProtect == NULL)
    {
        DBG_ERR(3443, "parse_miuprotect_file malloc failed!\n");
        return MI_ERR_SYS_FAILED;
    }
    memset(pMiuProtect, 0, 100);

    snprintf(strPathDef, sizeof(strPathDef), "%smiuprotect.txt",
             strcmp(default_config_path, "ABABABABABABABABABAB") ? default_config_path : "/config/");

    filp = filp_open(strPathDef, O_RDONLY, 0644);
    if (IS_ERR_OR_NULL(filp))
    {
        DBG_INFO(3459, "read miuprotect.txt failed! The miu whitelist will use default values.\n");
        CamOsMemRelease(pMiuProtect);
        return MI_ERR_SYS_FAILED;
    }

    fs = get_fs();
    set_fs(KERNEL_DS);
    filp->f_op->llseek(filp, 0, SEEK_SET);
    ret = vfs_read(filp, pMiuProtect, 99, &filp->f_pos);
    filp_close(filp, NULL);
    set_fs(fs);
    if (ret <= 0)
    {
        DBG_ERR(3473, "read miuprotect.txt failed!\n");
        CamOsMemRelease(pMiuProtect);
        return MI_ERR_SYS_FAILED;
    }

    pNext = pMiuProtect;
    while ((dString[uclength] = strsep(&pNext, ",")) != NULL)
    {
        miuProtectSetValue[uclength] = CamOsStrtoul(dString[uclength], &ps8After, 0);
        uclength++;
        if (uclength >= 16)
            break;
    }
    if (uclength == 0)
    {
        CamOsMemRelease(pMiuProtect);
        return MI_ERR_SYS_FAILED;
    }

    CamOsMemRelease(pMiuProtect);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_Init(void)
{
    MI_S32 ret = MI_SUCCESS;
    char *str;
    const MI_SYSCFG_MmapInfo_t *mmap;
    int k;
    MI_SYS_Version_t mi_version;

    DBG_ENTER(3508);

    if (gSysInitCount == 0)
    {
        CamOsTsemInit(&mi_sys_global_SysInit, 1);
        CamOsTsemInit(&mi_sys_global_devLastCmdqLock, 1);
        CamOsTsemInit(&g_mi_sys_user_map_hash_semphore, 1);
        CamOsTsemInit(&g_mma_list_semlock, 1);
        CamOsTsemInit(&g_mi_sys_mma_heap_phy_hash_semalock, 1);
        CamOsTsemInit(&g_mi_sys_mmu_mma_heap_ker_vir_hash_semalock, 1);
        CamOsTsemInit(&mi_sys_global_dev_list_semlock, 1);
        CamOsTcondInit(&_mi_sys_rw_lock_waitqueue);
    }

    CamOsTsemDown(&mi_sys_global_SysInit);
    if (gSysInitCount == 0)
    {
        int j;

        mi_sys_ProductHashGuard();
        CamOsSpinInit(&_mi_sys_rw_spinlock);
        CAM_OS_INIT_LIST_HEAD(&mi_sys_global_dev_list);
        for (j = 0; j < E_MI_MODULE_ID_MAX; j++)
        {
            CAM_OS_INIT_LIST_HEAD(&mi_sys_module_pri_mma_heap_dev_list[j]);
            CamOsMutexInit(&mi_sys_module_pri_mma_heap_dev_list_mute[j]);
            CAM_OS_INIT_LIST_HEAD(&mi_sys_module_output_pri_mma_heap_dev_list[j]);
            CamOsMutexInit(&mi_sys_module_output_pri_mma_heap_dev_list_mute[j]);
        }
        CAM_OS_INIT_LIST_HEAD(&mi_sys_user_getbuf_info_list);
        CamOsMutexInit(&mi_sys_user_getbuf_info_list_mute);
        _MI_SYS_IMPL_MemCacheCreate();

        if (!MDrv_MIU_Init())
        {
            DBG_EXIT_ERR(3553, "MDrv_MIU_Init FAIL \n");
            ret = MI_ERR_SYS_FAILED;
            goto EXIT;
        }

        _MI_SYS_IMPL_Drv_Proc_Init();
        MI_SYSCFG_SetupMmapLoader();

        if (parse_miuprotect_file() == MI_SUCCESS)
        {
            g_kernel_protect_client_id = miuProtectSetValue;
            g_kprotect_enabled = 0;
        }
        else
        {
            g_kernel_protect_client_id = MDrv_MIU_GetDefaultClientID_KernelProtect();
            g_kprotect_enabled = 1;
        }

        init_glob_miu_kranges();
        DBG_INFO(3575, "debgug:init_glob_miu_kranges done\n");

        DBG_INFO(3578, "[[debug]] INVALID_PHY_ADDR=%lx   %s %d   name:", INVALID_PHY_ADDR, __FUNCTION__, 3578);
        for (j = 0; j < mstar_driver_boot_mma_buffer_num; j++)
        {
            if (mma_config[j].size == 0)
                continue;
            for (k = 0; k < strlen(mma_config[j].name); k++)
                DBG_INFO(3585, "%c", mma_config[j].name[k]);
            DBG_INFO(3587, "    miu=%d,sz=%lx  reserved_start=%lx\n", mma_config[j].miu, mma_config[j].size,
                     mma_config[j].reserved_start);
        }

        MI_SYSCFG_SetupIniLoader();

        str = parese_Cmdline("LX_MEM");
        if (!str)
        {
            CamOsPrintf("\x1b[0;36m LX MEM length is not set in cmdline...\n");
        }
        else
        {
            if (MI_SYSCFG_GetMmapInfo("E_LX_MEM", &mmap))
            {
                if (mmap->u32Size != CamOsStrtoul(str, NULL, 0))
                    CamOsPrintf("\x1b[0;36m sn lx len:mmap->u32Size:0x%x,but kernel len:0x%lx,fail!!!!\n", mmap->u32Size, CamOsStrtoul(str, NULL, 0));
            }
            else
            {
                CamOsPrintf("Get LX_MEM fail in mmap ....\n");
            }
        }

        if (_MI_SYS_IMPL_MmaHeapInit() != MI_SUCCESS)
        {
            DBG_EXIT_ERR(3621, "mma heap init fail\n");
            ret = MI_ERR_SYS_NOMEM;
            goto EXIT;
        }

        SSTAR_CONFIG_HZ = MI_SYS_getHZ_info();
        mi_sys_init_allocator_collection(&g_stGlobalVBPOOLAllocatorCollection);
        MI_SYSCFG_InitCmdqMmapInfo();
        MI_SYS_LOG_IMPL_Init();
        MI_SYS_IMPL_GetVersion(&mi_version);
        CamOsPrintf("%s\n", mi_version.u8Version);
    }

    gSysInitCount++;
    DBG_INFO(3637, "gSysInitCount:%d\n", gSysInitCount);
    DBG_EXIT_OK(3639);

EXIT:
    CamOsTsemUp(&mi_sys_global_SysInit);
    return ret;
}

MI_S32 MI_SYS_IMPL_InitEarly(void)
{
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_Exit(void)
{
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(3657);
    CamOsTsemDown(&mi_sys_global_SysInit);

    if (gSysInitCount == 1)
    {
        int j;

        MI_SYS_LOG_IMPL_Exit();
        mi_sys_deinit_allocator_collection(&g_stGlobalVBPOOLAllocatorCollection);
        MI_SYSCFG_ExitCmdqMmapInfo();
        _MI_SYS_IMPL_MmaHeapExit();
        exit_glob_miu_kranges();
        MI_SYSCFG_ReleaseMmap();
        _MI_SYS_IMPL_Drv_Proc_Exit();
        _MI_SYS_IMPL_MemCacheDestroy();
        for (j = 0; j < E_MI_MODULE_ID_MAX; j++)
        {
            CamOsMutexDestroy(&mi_sys_module_pri_mma_heap_dev_list_mute[j]);
            CamOsMutexDestroy(&mi_sys_module_output_pri_mma_heap_dev_list_mute[j]);
        }
        CamOsTsemDeinit(&mi_sys_global_devLastCmdqLock);
        CamOsTsemDeinit(&g_mi_sys_user_map_hash_semphore);
        CamOsTsemDeinit(&g_mma_list_semlock);
        CamOsTsemDeinit(&g_mi_sys_mma_heap_phy_hash_semalock);
        CamOsTsemDeinit(&g_mi_sys_mmu_mma_heap_ker_vir_hash_semalock);
        CamOsTsemDeinit(&mi_sys_global_dev_list_semlock);
        CamOsTcondDeinit(&_mi_sys_rw_lock_waitqueue);
        CamOsMutexDestroy(&mi_sys_user_getbuf_info_list_mute);
    }

    if (gSysInitCount > 0)
        gSysInitCount--;
    DBG_ERR(3703, "gSysInitCount:%d\n", gSysInitCount);
    DBG_EXIT_OK(3706);

    CamOsTsemUp(&mi_sys_global_SysInit);
    if (gSysInitCount == 0)
        CamOsTsemDeinit(&mi_sys_global_SysInit);
    return ret;
}

/* a program's exit: the count of the module itself stays, the other modules need the heaps and lists */
MI_S32 MI_SYS_IMPL_ExitClient(void)
{
    if (gSysInitCount <= 1)
        return MI_ERR_SYS_NOT_INIT;
    return MI_SYS_IMPL_Exit();
}

MI_S32 MI_SYS_IMPL_ExitSYSForce(void)
{
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pstModDev;
    int i, devs;

    for (i = 0; i < 100; i++)
    {
        /* the own device of mi_sys goes with MI_SYS_IMPL_Exit() */
        devs = 0;
        CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
        {
            pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
            if (pstModDev->eModuleId != E_MI_MODULE_ID_SYS)
                devs++;
        }
        if (!devs)
            break;
        CamOsMsSleep(100);
    }

    if (i >= 100)
    {
        DBG_ERR(3733, "--------------FAIL:MI_SYS_IMPL_ExitSYSForce TimeOut!!!---------------\n");
        CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
        {
            pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
            DBG_ERR(3737, "pstModDev:%d not exit!\n", pstModDev->eModuleId);
        }
        return MI_ERR_SYS_BUSY;
    }

    while (gSysInitCount)
        MI_SYS_IMPL_Exit();
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate,
                               MI_U32 u32DstFrmrate)
{
    MI_S32 ret;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(3757);
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
    if (!pstInputPort)
    {
        DBG_EXIT_ERR(3764, "InputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId,
                     pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstSrcChnPort);
    DBG_INFO(3772, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstDstChnPort->eModId,
             pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId, pstSrcChnPort->eModId,
             pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
    if (!pstOutputPort)
    {
        DBG_EXIT_ERR(3777, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId,
                     pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    ret = _MI_SYS_IMPL_BindChannelPort(pstInputPort, pstOutputPort, u32SrcFrmrate, u32DstFrmrate, E_MI_SYS_BIND_TYPE_FRAME_BASE, 0, FALSE);
    if (ret != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3784, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstDstChnPort->eModId,
                     pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId,
                     pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId,
                     pstSrcChnPort->u32PortId);
    }
    DBG_EXIT_OK(3785);
    return ret;
}

MI_S32 MI_SYS_IMPL_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate,
                               MI_U32 u32DstFrmrate)
{
    MI_S32 ret;

    mutex_lock(&mi_sys_bind_mutex);
    ret = _MI_SYS_IMPL_BindChnPort(pstSrcChnPort, pstDstChnPort, u32SrcFrmrate, u32DstFrmrate);
    mutex_unlock(&mi_sys_bind_mutex);
    return ret;
}

static MI_S32 _MI_SYS_IMPL_BindChnPort2(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate,
                               MI_U32 u32DstFrmrate, MI_SYS_BindType_e eBindType, MI_U32 u32BindParam)
{
    MI_S32 ret;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(3797);
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
    if (!pstInputPort)
    {
        DBG_EXIT_ERR(3804, "InputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId,
                     pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstSrcChnPort);
    DBG_INFO(3812, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstDstChnPort->eModId,
             pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId, pstSrcChnPort->eModId,
             pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
    if (!pstOutputPort)
    {
        DBG_EXIT_ERR(3817, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId,
                     pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    ret = _MI_SYS_IMPL_BindChannelPort(pstInputPort, pstOutputPort, u32SrcFrmrate, u32DstFrmrate, eBindType,
                                       u32BindParam, FALSE);
    if (ret != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3825, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstDstChnPort->eModId,
                     pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId,
                     pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId,
                     pstSrcChnPort->u32PortId);
    }
    DBG_EXIT_OK(3826);
    return ret;
}

MI_S32 MI_SYS_IMPL_BindChnPort2(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate,
                               MI_U32 u32DstFrmrate, MI_SYS_BindType_e eBindType, MI_U32 u32BindParam)
{
    MI_S32 ret;

    mutex_lock(&mi_sys_bind_mutex);
    ret = _MI_SYS_IMPL_BindChnPort2(pstSrcChnPort, pstDstChnPort, u32SrcFrmrate, u32DstFrmrate, eBindType, u32BindParam);
    mutex_unlock(&mi_sys_bind_mutex);
    return ret;
}

MI_S32 MI_SYS_IMPL_GetChnPortFrameRate(MI_SYS_ChnPort_t *pstChnPort_t, MI_U32 *pu32InPortFrameRate, MI_U32 *pu32OutPortFrameRate)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(3985);
    MI_SYS_BUG_ON(3986, !pstChnPort_t);

    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort_t);
    if (pstInputPort)
    {
        MI_SYS_BUG_ON(3994, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        if (pu32InPortFrameRate)
            *pu32InPortFrameRate = (pstInputPort->stDstFrmrate.u32Num << 16) + (pstInputPort->stDstFrmrate.u32Den & 0xFFFF);
    }
    else
    {
        *pu32InPortFrameRate = 0;
    }

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstChnPort_t);
    if (pstOutputPort)
    {
        MI_SYS_BUG_ON(4010, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        DBG_INFO(4012, "ChnPort(%d %d %d %d)\n", pstChnPort_t->eModId, pstChnPort_t->u32DevId, pstChnPort_t->u32ChnId, pstChnPort_t->u32PortId);
        if (pu32OutPortFrameRate)
        {
            CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
            *pu32OutPortFrameRate = (pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num << 16) + (pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den & 0xFFFF);
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        }
    }
    else
    {
        *pu32OutPortFrameRate = 0;
        MI_SYS_BUG_ON(4027, !pstInputPort && !pstOutputPort);
    }

    DBG_EXIT_OK(4028);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_BindAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevPass_t *pstDevPassNext, *pstDevPassPrev = NULL;
    MI_S32 s32PassIdxPrev, s32PassIdxNext;
    MI_SYS_ChnPass_t *pstPassPrev, *pstPassNext;
    MI_U32 u32InnerBindInputPortId, u32InnerBindOutputPortId;

    MI_SYS_BUG_ON(3843, u32ChnId >= pstModDev->u32DevChnNum);
    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON(3847, !pstModDev->u32DevPassNum);

    for (s32PassIdxPrev = 0; s32PassIdxPrev < pstModDev->u32DevPassNum; s32PassIdxPrev++)
    {
        pstDevPassPrev = &pstModDev->astDevPass[s32PassIdxPrev];
        MI_SYS_BUG_ON(3854, !pstDevPassPrev);
        MI_SYS_BUG_ON(3855, pstDevPassPrev->u32MagicNumber !=__MI_SYS_DEVPASS_MAGIC_NUM__);
        if (!pstDevPassPrev->stPassOpsInfo.CheckPassSkipMode
            || pstDevPassPrev->stPassOpsInfo.CheckPassSkipMode(pstModDev, u32ChnId, pstModDev->pUsrData))
            break;
    }

    MI_SYS_BUG_ON(3861, s32PassIdxPrev>pstModDev->u32DevPassNum);
    pstPassPrev = &pstDevChn->astChnPass[s32PassIdxPrev];

    for (s32PassIdxNext = s32PassIdxPrev + 1; s32PassIdxNext < pstModDev->u32DevPassNum; s32PassIdxNext++)
    {
        pstDevPassNext = &pstModDev->astDevPass[s32PassIdxNext];
        MI_SYS_BUG_ON(3867, !pstDevPassNext);
        MI_SYS_BUG_ON(3868, pstDevPassNext->u32MagicNumber !=__MI_SYS_DEVPASS_MAGIC_NUM__);
        if (pstDevPassNext->stPassOpsInfo.CheckPassSkipMode
            && pstDevPassNext->stPassOpsInfo.CheckPassSkipMode(pstModDev, u32ChnId, pstModDev->pUsrData))
            continue;

        if (pstDevPassNext->stPassOpsInfo.OnGetPassInnerBindInputPort)
        {
            u32InnerBindInputPortId = pstDevPassNext->stPassOpsInfo.OnGetPassInnerBindInputPort(
                pstModDev, u32ChnId, s32PassIdxPrev, pstModDev->pUsrData);
            MI_SYS_BUG_ON(3877, u32InnerBindInputPortId>=pstDevPassNext->u32InputPortNum);
        }
        else
        {
            u32InnerBindInputPortId = 0;
        }

        MI_SYS_BUG_ON(3883, !pstDevPassPrev);
        if (pstDevPassPrev->stPassOpsInfo.OnGetPassInnerBindOutputPort)
        {
            u32InnerBindOutputPortId = pstDevPassPrev->stPassOpsInfo.OnGetPassInnerBindOutputPort(
                pstModDev, u32ChnId, s32PassIdxNext, pstModDev->pUsrData);
            MI_SYS_BUG_ON(3887, u32InnerBindOutputPortId>=pstDevPassPrev->u32OutputPortNum);
        }
        else
        {
            u32InnerBindOutputPortId = pstDevPassPrev->u32OutputPortNum - 1;
        }
        pstPassNext = &pstDevChn->astChnPass[s32PassIdxNext];
        pstOutputPort = &pstPassPrev->pstOutputPorts[u32InnerBindOutputPortId];
        pstInputPort = &pstPassNext->pstInputPorts[u32InnerBindInputPortId];

        ret = _MI_SYS_IMPL_BindChannelPort(pstInputPort, pstOutputPort, 1, 1,
                                           E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_AUTOSYNC, 0, TRUE);
        pstPassPrev = pstPassNext;
        s32PassIdxPrev = s32PassIdxNext;
        pstDevPassPrev = pstDevPassNext;
    }

    return ret;
}

MI_S32 MI_SYS_IMPL_UnBindAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId)
{
    MI_S32 ret = MI_ERR_SYS_FAILED;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_InputPort_t *pstInputPort;
    MI_S32 s32PassIdx;
    MI_SYS_ChnPass_t *pstPassCur;
    MI_SYS_OutputPort_t *pstBindPeerOutputPort;
    MI_U32 u32BindInputPortId;

    MI_SYS_BUG_ON(3918, u32ChnId >= pstModDev->u32DevChnNum);
    pstDevChn = &pstModDev->astDevChn[u32ChnId];

    for (s32PassIdx = pstModDev->u32DevPassNum - 1; s32PassIdx > 0; s32PassIdx--)
    {
        pstPassCur = &pstDevChn->astChnPass[s32PassIdx];
        u32BindInputPortId = 0;
        if (pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindInputPort)
        {
            u32BindInputPortId = pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindInputPort(
                pstModDev, u32ChnId, s32PassIdx, pstModDev->pUsrData);
            MI_SYS_BUG_ON(3928, u32BindInputPortId >=pstPassCur->pstDevPass->u32InputPortNum);
        }

        pstInputPort = &pstPassCur->pstInputPorts[u32BindInputPortId];
        pstBindPeerOutputPort = pstInputPort->pstBindPeerOutputPort;
        if (pstBindPeerOutputPort && pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev == pstModDev)
            ret = _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstBindPeerOutputPort);
    }
    return ret;
}

static MI_S32 _MI_SYS_IMPL_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 ret;

    DBG_ENTER(3952);
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
    if (!pstInputPort)
    {
        DBG_EXIT_ERR(3957, "InputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId,
                     pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstSrcChnPort);
    if (!pstOutputPort)
    {
        DBG_EXIT_ERR(3965, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId,
                     pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    ret = _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
    if (ret != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3974, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d) , ret = %d\n", pstDstChnPort->eModId,
                     pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId,
                     pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId,
                     pstSrcChnPort->u32PortId, ret);
    }
    DBG_EXIT_OK(3975);
    return ret;
}

MI_S32 MI_SYS_IMPL_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort)
{
    MI_S32 ret;

    mutex_lock(&mi_sys_bind_mutex);
    ret = _MI_SYS_IMPL_UnBindChnPort(pstSrcChnPort, pstDstChnPort);
    mutex_unlock(&mi_sys_bind_mutex);
    return ret;
}

MI_S32 MI_SYS_IMPL_EnsureOutportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId,
                                               MI_U32 u32PortId, MI_U32 u32BkRefFifoDepth)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(4038);
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    if (u32BkRefFifoDepth > pstOutputPort->u32OutputPortBufCntQuota - 1)
    {
        DBG_EXIT_ERR(4045, "u32BkRefFifoDepth:%d ,u32OutputPortBufCntQuota:%d\n", u32BkRefFifoDepth,
                     pstOutputPort->u32OutputPortBufCntQuota);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstOutputPort->u32DrvBkRefFifoDepth = u32BkRefFifoDepth;
    while (pstOutputPort->stDrvBkRefFifoQueue.queue_buf_count > pstOutputPort->u32DrvBkRefFifoDepth)
    {
        MI_SYS_BufRef_t *pstTmpBufRef = mi_sys_remove_from_queue_head(&pstOutputPort->stDrvBkRefFifoQueue);

        if (!pstTmpBufRef)
            MI_SYS_BUG_ON(4054, 1);
        mi_sys_release_bufref(pstTmpBufRef);
    }

    DBG_EXIT_OK(4057);
    return ret;
}

static MI_S32 _MI_SYS_IMPL_InjectBuf(MI_SYS_BUF_HANDLE handle, MI_SYS_ChnPort_t *pstChnInputPort)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_InputPort_t *pstInputPort;
    MI_S32 ret;

    DBG_ENTER(4069);
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnInputPort);
    if (!pstInputPort)
    {
        DBG_EXIT_ERR(4090, "InputPort(%d %d %d %d)\n", pstChnInputPort->eModId, pstChnInputPort->u32DevId,
                     pstChnInputPort->u32ChnId, pstChnInputPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstHandleData = _MI_SYS_IMPL_TakeUserBufHandle(handle, E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(4074, "handle illegal %d\n", handle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    _MI_SYS_IMPL_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
    ret = MI_SYS_IMPL_EnqueueBufToInputPort(NULL, pstHandleData->pstBufRef, pstInputPort, NULL, TRUE);
    mi_sys_release_bufref(pstHandleData->pstBufRef);
    MI_SYS_FILL_LINE(4102, pstHandleData);
    CamOsMemRelease(pstHandleData);

    if (ret != MI_SUCCESS)
        DBG_EXIT_ERR(4105, "AddBufrefIntoInputUsrInjectQueue Fail ret = %d\n", ret);
    DBG_EXIT_OK(4106);
    return ret;
}

MI_S32 MI_SYS_IMPL_InjectBuf(MI_SYS_BUF_HANDLE handle, MI_SYS_ChnPort_t *pstChnInputPort)
{
    MI_S32 ret;

    down_read(&mi_sys_user_buf_rwsem);
    ret = _MI_SYS_IMPL_InjectBuf(handle, pstChnInputPort);
    up_read(&mi_sys_user_buf_rwsem);
    return ret;
}

MI_S32 MI_SYS_IMPL_GetVersion(MI_SYS_Version_t *pstVersion)
{
    DBG_ENTER(4113);
    memset(pstVersion, 0, sizeof(*pstVersion));
    memcpy(pstVersion->u8Version, MI_SYS_VERSION_STRING, strlen(MI_SYS_VERSION_STRING));
    DBG_INFO(4116, "%s:%d\n", pstVersion->u8Version, sizeof(*pstVersion));
    DBG_EXIT_OK(4117);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetCurPts(MI_U64 *pu64Pts)
{
    CamOsTimespec_t ts;
    MI_U64 u64CurrentBootUs;

    DBG_ENTER(4126);
    CamOsGetMonotonicTime(&ts);
    u64CurrentBootUs = (MI_U64)ts.nSec * 1000000 + ts.nNanoSec / 1000;
    *pu64Pts = g_pts_base + (u64CurrentBootUs - g_pts_base_mono_us);
    DBG_EXIT_OK(4132);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_InitPtsBase(MI_U64 u64PtsBase)
{
    CamOsTimespec_t ts;

    DBG_ENTER(4140);
    g_pts_base = u64PtsBase;
    CamOsGetMonotonicTime(&ts);
    g_pts_base_mono_us = (MI_U64)ts.nSec * 1000000 + ts.nNanoSec / 1000;
    DBG_EXIT_OK(4145);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SyncPts(MI_U64 u64Pts)
{
    CamOsTimespec_t ts;

    DBG_ENTER(4153);
    g_pts_base = u64Pts;
    CamOsGetMonotonicTime(&ts);
    g_pts_base_mono_us = (MI_U64)ts.nSec * 1000000 + ts.nNanoSec / 1000;
    DBG_EXIT_OK(4157);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCaChe)
{
    MI_SYS_BufferAllocation_t *tmp;
    MI_S32 ret = MI_SUCCESS;

    tmp = mi_sys_mma_find_allocation_by_pa(phyAddr);
    if (!tmp || !tmp->bMmuAddr || (phyAddr >= MI_SYS_IMI_PHY_ADDR_START && strcmp(mi_sys_GetPlatformName(), "I2M")))
    {
        unsigned long populate;
        unsigned long pfn;
        unsigned long pages;
        unsigned long long cpu_bus_addr;
        unsigned long vm_len;
        struct vm_area_struct *vma;

        u32Size = PAGE_ALIGN(u32Size);
        DBG_ENTER(4190);

        if (phyAddr & ~PAGE_MASK)
        {
            ret = MI_ERR_SYS_ILLEGAL_PARAM;
            DBG_EXIT_ERR(4195, "phyAddr:%lld u32Size:%d\n", phyAddr, u32Size);
            goto EXIT;
        }
        if (!u32Size || !ppVirtualAddress)
        {
            ret = MI_ERR_SYS_ILLEGAL_PARAM;
            DBG_EXIT_ERR(4202, "\n");
            goto EXIT;
        }

        cpu_bus_addr = mi_sys_Miu2Cpu_BusAddr(phyAddr);
        *ppVirtualAddress = NULL;
        pfn = __phys_to_pfn(cpu_bus_addr);
        pages = u32Size >> PAGE_SHIFT;
        if (pfn + pages <= pfn)
        {
            ret = MI_ERR_SYS_ILLEGAL_PARAM;
            DBG_EXIT_ERR(4216, "\n");
            goto EXIT;
        }
        if (!mi_sys_check_page_range_mapable(pfn, pages))
        {
            ret = MI_ERR_SYS_ILLEGAL_PARAM;
            DBG_EXIT_ERR(4225, "mi_sys_check_page_range_mapable failed\n");
            goto EXIT;
        }

        down_write(&current->mm->mmap_sem);
        *ppVirtualAddress = (void *)do_mmap_pgoff(NULL, 0, u32Size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_NORESERVE, 0, &populate);
        up_write(&current->mm->mmap_sem);
        if (IS_ERR(*ppVirtualAddress))
        {
            *ppVirtualAddress = NULL;
            ret = MI_ERR_SYS_FAILED;
            DBG_EXIT_ERR(4239, "anon_inode_getfile failed \n");
            goto EXIT;
        }
        if (populate)
            mm_populate((unsigned long)*ppVirtualAddress, populate);

        vma = find_vma(current->mm, (unsigned long)*ppVirtualAddress);
        vm_len = vma->vm_end - vma->vm_start;
        if ((vm_len >> PAGE_SHIFT) > pages)
        {
            return -EINVAL;
        }
        vma->vm_pgoff = 0;
        if (bCaChe)
            vma->vm_page_prot = vm_get_page_prot(vma->vm_flags);
        else
            vma->vm_page_prot = pgprot_writecombine(vma->vm_page_prot);
        remap_pfn_range(vma, vma->vm_start, pfn, vm_len, vma->vm_page_prot);
    }
    else
    {
        *ppVirtualAddress = tmp->ops.map_user(tmp);
        if (!*ppVirtualAddress)
        {
            ret = MI_ERR_SYS_FAILED;
            goto EXIT;
        }
    }

    ret = MI_SUCCESS;
    DBG_EXIT_OK(4266);

EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_Munmap(void *pVirtualAddress, MI_U32 u32Size)
{
    MI_S32 ret = MI_SUCCESS;
    int retValue;

    DBG_ENTER(4282);

    u32Size = PAGE_ALIGN(u32Size);
    if (!pVirtualAddress || !u32Size)
    {
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        DBG_EXIT_ERR(4288, "pVirtualAddress=%p , u32Size=%d\n", pVirtualAddress, u32Size);
        goto EXIT;
    }

    if (current->mm)
    {
        down_write(&current->mm->mmap_sem);
        retValue = do_munmap(current->mm, (unsigned long)pVirtualAddress, u32Size);
        up_write(&current->mm->mmap_sem);
        if (retValue)
        {
            ret = MI_ERR_SYS_FAILED;
            DBG_EXIT_ERR(4300, "%d \n", retValue);
            goto EXIT;
        }
    }

    ret = MI_SUCCESS;
    DBG_EXIT_OK(4305);

EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_FlushInvCache(void *va, MI_U32 u32Size)
{
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(4323);
    if (!va || !u32Size)
    {
        DBG_EXIT_ERR(4328, "va:%p , u32Size :%d\n", va, u32Size);
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    ret = mi_sys_buf_mgr_flush_inv_cache(va, u32Size);
    if (ret != MI_SUCCESS)
    {
        DBG_EXIT_ERR(4335, "ret = %d\n", ret);
        goto EXIT;
    }
    ret = MI_SUCCESS;
    DBG_EXIT_OK(4339);
EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_SetReg(MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask)
{
    return 0;
}

MI_S32 MI_SYS_IMPL_GetReg(MI_U32 u32RegAddr, MI_U16 *pu16Value)
{
    return 0;
}

MI_S32 MI_SYS_IMPL_SetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U8 *pu8MMAHeapName)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    char *duplicatedName;
    MI_S32 ret;

    DBG_ENTER(4362);
    duplicatedName = mi_strndup(pu8MMAHeapName, MI_SYS_MMA_HEAP_NAME_MAX_LEN);
    if (!duplicatedName)
    {
        DBG_EXIT_ERR(4368, "\n");
        return MI_ERR_SYS_NOMEM;
    }
    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(4376, !pstModDev);
        MI_SYS_BUG_ON(4377, pstModDev->u32DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(4378, pstModDev->u32DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(4381, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
        if (!pstModDev->bEnableMmu)
        {
            if (pstModDev->eModuleId == eModId && pstModDev->u32DevId == u32DevId)
            {
                if (u32ChnId >= pstModDev->u32DevChnNum)
                {
                    DBG_EXIT_ERR(4389, "ModuleId:%d ChnId:%d, DevChnNum:%d", eModId, u32ChnId, pstModDev->u32DevChnNum);
                    CamOsTsemUp(&mi_sys_global_dev_list_semlock);
                    ret = MI_ERR_SYS_ILLEGAL_PARAM;
                    goto EXIT;
                }
                if (pstModDev->astDevChn[u32ChnId].pu8MMAHeapName)
                    CamOsMemRelease(pstModDev->astDevChn[u32ChnId].pu8MMAHeapName);
                pstModDev->astDevChn[u32ChnId].pu8MMAHeapName = duplicatedName;
                DBG_EXIT_OK(4398);
                CamOsTsemUp(&mi_sys_global_dev_list_semlock);
                return MI_SUCCESS;
            }
        }
        else
        {
            CamOsTsemUp(&mi_sys_global_dev_list_semlock);
            DBG_WRN(4407, "Mmu enable ,not support set mma heap! ModuleId:%d ChnId:%d\n", eModId, u32ChnId);
            ret = MI_ERR_SYS_NOT_SUPPORT;
            goto EXIT;
        }
    }
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);
    DBG_EXIT_ERR(4414, "ModuleId:%d ChnId:%d", eModId, u32ChnId);
    ret = MI_ERR_SYS_FAILED;
EXIT:
    CamOsMemRelease(duplicatedName);
    return ret;
}

MI_S32 MI_SYS_IMPL_GetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, void *data, MI_U32 u32Length)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    MI_S32 ret;
    char *pu8MMAHeapName;

    DBG_ENTER(4428);
    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(4436, !pstModDev);
        MI_SYS_BUG_ON(4437, pstModDev->u32DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(4438, pstModDev->u32DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(4441, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
        if (pstModDev->eModuleId == eModId && pstModDev->u32DevId == u32DevId)
        {
            if (u32ChnId >= pstModDev->u32DevChnNum)
            {
                DBG_EXIT_ERR(4448, "ModuleId:%d ChnId:%d, DevChnNum:%d", eModId, u32ChnId, pstModDev->u32DevChnNum);
                ret = MI_ERR_SYS_ILLEGAL_PARAM;
                goto EXIT;
            }
            pu8MMAHeapName = pstModDev->astDevChn[u32ChnId].pu8MMAHeapName;
            if (pu8MMAHeapName)
            {
                if (u32Length > MI_SYS_MMA_HEAP_NAME_MAX_LEN)
                    u32Length = MI_SYS_MMA_HEAP_NAME_MAX_LEN;
                strncpy(data, pu8MMAHeapName, u32Length);
                ((char *)data)[u32Length - 1] = '\0';
            }
            else
            {
                ((char *)data)[0] = '\0';
            }
            DBG_EXIT_OK(4459);
            ret = MI_SUCCESS;
            goto EXIT;
        }
    }
    DBG_EXIT_ERR(4465, "ModuleId:%d ChnId:%d\n", eModId, u32ChnId);
    ret = MI_ERR_SYS_FAILED;
EXIT:
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);
    return ret;
}

static MI_S32 _MI_SYS_IMPL_GetBindbyDest(MI_SYS_ChnPort_t *pstChnInputPort, MI_SYS_ChnPort_t *pstChnOutputPort)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(4477);
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnInputPort);
    if (!pstInputPort)
    {
        DBG_ERR(4479, "no such input port\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstOutputPort = _MI_SYS_IMPL_GetInputportPeer(pstInputPort);
    if (!pstOutputPort)
    {
        DBG_ERR(4482, "the input port is not bound\n");
        return MI_ERR_SYS_FAILED;
    }

    pstChnOutputPort->eModId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
    pstChnOutputPort->u32DevId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId;
    pstChnOutputPort->u32ChnId = pstOutputPort->pstChnPass->pstDevChn->u32ChannelId;
    pstChnOutputPort->u32PortId = pstOutputPort->u32PortId;
    DBG_EXIT_OK(4488);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetBindbyDest(MI_SYS_ChnPort_t *pstChnInputPort, MI_SYS_ChnPort_t *pstChnOutputPort)
{
    MI_S32 ret;

    mutex_lock(&mi_sys_bind_mutex);
    ret = _MI_SYS_IMPL_GetBindbyDest(pstChnInputPort, pstChnOutputPort);
    mutex_unlock(&mi_sys_bind_mutex);
    return ret;
}

static MI_S32 _MI_SYS_IMPL_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(4497);
    if (!pstChnPort || u32UserFrameDepth > u32BufQueueDepth)
    {
        DBG_EXIT_ERR(4502, "\n");
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstChnPort);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(4510, "\n");
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstOutputPort->u32UsrFifoCount = u32UserFrameDepth;
    pstOutputPort->u32OutputPortBufCntQuota = u32BufQueueDepth;
    MI_SYS_InferGraph_OnUsrFifoDepthChanged(pstOutputPort);
    DBG_EXIT_OK(4520);
EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth)
{
    MI_S32 ret;

    down_read(&mi_sys_user_buf_rwsem);
    ret = _MI_SYS_IMPL_SetChnOutputPortDepth(pstChnPort, u32UserFrameDepth, u32BufQueueDepth);
    up_read(&mi_sys_user_buf_rwsem);
    return ret;
}

static MI_S32 _MI_SYS_IMPL_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 *pu32UserFrameDepth, MI_U32 *pu32BufQueueDepth)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(4530);
    if (!pstChnPort || (!pu32UserFrameDepth && !pu32BufQueueDepth))
    {
        DBG_EXIT_ERR(4535, "\n");
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstChnPort);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(4543, "\n");
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    *pu32UserFrameDepth = pstOutputPort->u32UsrFifoCount;
    *pu32BufQueueDepth = pstOutputPort->u32OutputPortBufCntQuota;
    DBG_EXIT_OK(4552);
EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 *pu32UserFrameDepth, MI_U32 *pu32BufQueueDepth)
{
    MI_S32 ret;

    down_read(&mi_sys_user_buf_rwsem);
    ret = _MI_SYS_IMPL_GetChnOutputPortDepth(pstChnPort, pu32UserFrameDepth, pu32BufQueueDepth);
    up_read(&mi_sys_user_buf_rwsem);
    return ret;
}

static MI_S32 _MI_SYS_IMPL_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U32 u32ExtraFlags)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_BufRef_t *pstBufRef;
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevPass_t *pstDevPass;

    DBG_ENTER(4565);
    pstBufRef = _MI_SYS_IMPL_UserGetOutputPortBuf(pstChnPort);
    if (!pstBufRef)
    {
        ret = MI_ERR_SYS_NOBUF;
        goto EXIT;
    }
    pstHandleData = CamOsMemAlloc(sizeof(MI_SYS_BufHandleIdrData_t));
    if (!pstHandleData)
    {
        mi_sys_release_bufref(pstBufRef);
        DBG_EXIT_ERR(4577, "\n");
        ret = MI_ERR_SYS_NOMEM;
        goto EXIT;
    }
    pstHandleData->eBufType = E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT;
    pstHandleData->pstBufRef = pstBufRef;
    pstHandleData->stChnPort = *pstChnPort;
    pstHandleData->pOwner = NULL;
    if (u32ExtraFlags & MI_SYS_MAP_VA)
    {
        ret = _MI_SYS_IMPL_MmapToUserVirAddr(pstBufRef, FALSE);
        if (ret != MI_SUCCESS)
        {
            CamOsMemRelease(pstHandleData);
            mi_sys_release_bufref(pstBufRef);
            *BufHandle = -1;
            DBG_EXIT_ERR(4593, "ret = %d\n", ret);
            goto EXIT;
        }
    }
    memcpy(pstBufInfo, &pstBufRef->bufinfo, sizeof(MI_SYS_BufInfo_t));
    DBG_EXIT_OK(4600);
    *BufHandle = (MI_SYS_BUF_HANDLE)pstHandleData;
    pstHandleData->u32ExtraFlags = u32ExtraFlags;
    CamOsMutexLock(&mi_sys_user_getbuf_info_list_mute);
    CAM_OS_LIST_ADD(&pstHandleData->list, &mi_sys_user_getbuf_info_list);
    CamOsMutexUnlock(&mi_sys_user_getbuf_info_list_mute);
EXIT:
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstChnPort);
    if (!pstOutputPort)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    MI_SYS_BUG_ON(4612, pstOutputPort->u32MagicNumber!=__MI_SYS_OUTPORT_MAGIC_NUM__);
    pstDevPass = pstOutputPort->pstDevPass;
    MI_SYS_BUG_ON(4614, !pstDevPass || pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);
    if (!_MI_SYS_IMPL_SelfThreadDrive(pstDevPass) && !CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt))
        MI_SYS_InferGraph_OnUsrFifoDepthChanged(NULL);
    return ret;
}

MI_S32 MI_SYS_IMPL_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U32 u32ExtraFlags)
{
    MI_S32 ret;

    down_read(&mi_sys_user_buf_rwsem);
    ret = _MI_SYS_IMPL_ChnOutputPortGetBuf(pstChnPort, pstBufInfo, BufHandle, u32ExtraFlags);
    up_read(&mi_sys_user_buf_rwsem);
    return ret;
}

static MI_S32 _MI_SYS_IMPL_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(4629);
    if (!BufHandle)
    {
        DBG_EXIT_ERR(4634, "BufHandle error %p\n", BufHandle);
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstHandleData = _MI_SYS_IMPL_TakeUserBufHandle(BufHandle, E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(4640, "BufHandle %p is not in use\n", BufHandle);
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstHandleData->u32ExtraFlags & MI_SYS_MAP_VA)
        _MI_SYS_IMPL_UnMmapUserVirAddr(pstHandleData->pstBufRef, (pstHandleData->u32ExtraFlags & 0x20000000) ? TRUE : FALSE);
    pstOutputPort = pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(4648, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    mi_sys_release_bufref(pstHandleData->pstBufRef);
    MI_SYS_FILL_LINE(4656, pstHandleData);
    CamOsMemRelease(pstHandleData);
    DBG_EXIT_OK(4659);
EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle)
{
    MI_S32 ret;

    down_read(&mi_sys_user_buf_rwsem);
    ret = _MI_SYS_IMPL_ChnOutputPortPutBuf(BufHandle);
    up_read(&mi_sys_user_buf_rwsem);
    return ret;
}

static MI_S32 _MI_SYS_IMPL_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_S32 s32TimeOutMS, MI_U32 u32ExtraFlags)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_BufRef_t *pstBufRef;
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_DevPass_t *pstDevPass;

    DBG_ENTER(4672);
    pstBufRef = _MI_SYS_IMPL_UserGetInputPortBuf(pstChnPort, pstBufConf, s32TimeOutMS);
    if (!pstBufRef)
    {
        *BufHandle = -1;
        ret = MI_ERR_SYS_NOBUF;
        goto EXIT;
    }
    pstHandleData = CamOsMemAlloc(sizeof(MI_SYS_BufHandleIdrData_t));
    if (!pstHandleData)
    {
        mi_sys_release_bufref(pstBufRef);
        DBG_EXIT_ERR(4685, "\n");
        ret = MI_ERR_SYS_NOBUF;
        goto EXIT;
    }
    pstHandleData->eBufType = E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT;
    pstHandleData->pstBufRef = pstBufRef;
    pstHandleData->stChnPort = *pstChnPort;
    pstHandleData->pOwner = NULL;
    if (u32ExtraFlags & MI_SYS_MAP_VA)
    {
        ret = _MI_SYS_IMPL_MmapToUserVirAddr(pstBufRef, FALSE);
        if (ret != MI_SUCCESS)
        {
            MI_SYS_FILL_LINE(4699, pstHandleData);
            CamOsMemRelease(pstHandleData);
            mi_sys_release_bufref(pstBufRef);
            *BufHandle = -1;
            DBG_EXIT_ERR(4703, "ret = %d\n", ret);
            goto EXIT;
        }
    }
    memcpy(pstBufInfo, &pstBufRef->bufinfo, sizeof(MI_SYS_BufInfo_t));
    pstInputPort = pstBufRef->pCBData;
    MI_SYS_BUG_ON(4711, !pstInputPort || pstInputPort->u32MagicNumber!=__MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstDevPass = pstInputPort->pstDevPass;
    MI_SYS_BUG_ON(4713, !pstDevPass || pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);
    if (!_MI_SYS_IMPL_SelfThreadDrive(pstDevPass) && !pstInputPort->pstBindPeerOutputPort)
        MI_SYS_InferGraph_OnUsrFifoDepthChanged(NULL);
    DBG_EXIT_OK(4719);
    *BufHandle = (MI_SYS_BUF_HANDLE)pstHandleData;
    pstHandleData->u32ExtraFlags = u32ExtraFlags;
    CamOsMutexLock(&mi_sys_user_getbuf_info_list_mute);
    CAM_OS_LIST_ADD(&pstHandleData->list, &mi_sys_user_getbuf_info_list);
    CamOsMutexUnlock(&mi_sys_user_getbuf_info_list_mute);
EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_S32 s32TimeOutMS, MI_U32 u32ExtraFlags)
{
    MI_S32 ret;

    MI_SYS_IOCTL_Lock();
    down_read(&mi_sys_user_buf_rwsem);
    ret = _MI_SYS_IMPL_ChnInputPortGetBuf(pstChnPort, pstBufConf, pstBufInfo, BufHandle, s32TimeOutMS, u32ExtraFlags);
    up_read(&mi_sys_user_buf_rwsem);
    MI_SYS_IOCTL_Unlock();
    return ret;
}

static MI_S32 _MI_SYS_IMPL_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_InputPort_t *pstInputPort;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(4738);
    if (!BufHandle)
    {
        DBG_EXIT_ERR(4744, "BufHandle error %p\n", BufHandle);
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstHandleData = _MI_SYS_IMPL_TakeUserBufHandle(BufHandle, E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(4751, "BufHandle %p is not in use\n", BufHandle);
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (bDropBuf)
    {
        _MI_SYS_IMPL_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
        mi_sys_release_bufref(pstHandleData->pstBufRef);
        MI_SYS_FILL_LINE(4760, pstHandleData);
        CamOsMemRelease(pstHandleData);
        DBG_EXIT_OK(4763);
        goto EXIT;
    }
    _MI_SYS_IMPL_CopyBufinfoFromUsr(&pstHandleData->pstBufRef->bufinfo, pstBufInfo);
    if (pstHandleData->u32ExtraFlags & MI_SYS_MAP_VA)
        _MI_SYS_IMPL_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
    pstInputPort = pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(4774, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstHandleData->pstBufRef->bufinfo.u32SequenceNumber = MI_SYS_INVLAID_SEQUENCE_NUM;
    pstHandleData->pstBufRef->bufinfo.u32SequenceNumber = MI_SYS_INVLAID_SEQUENCE_NUM;
    pstHandleData->pstBufRef->u32InferFrameNumber = MI_SYS_INVLAID_SEQUENCE_NUM;
    pstHandleData->pstBufRef->s64BufContentTimeStampInNS = mi_sys_get_boot_time_in_ns();
    MI_SYS_IMPL_EnqueueBufToInputPort(NULL, pstHandleData->pstBufRef, pstInputPort, NULL, TRUE);
    mi_sys_release_bufref(pstHandleData->pstBufRef);
    MI_SYS_FILL_LINE(4794, pstHandleData);
    CamOsMemRelease(pstHandleData);
    DBG_EXIT_OK(4797);
EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf)
{
    MI_S32 ret;

    down_read(&mi_sys_user_buf_rwsem);
    ret = _MI_SYS_IMPL_ChnInputPortPutBuf(BufHandle, pstBufInfo, bDropBuf);
    up_read(&mi_sys_user_buf_rwsem);
    return ret;
}

void MI_SYS_IMPL_BufSetOwner(MI_SYS_BUF_HANDLE BufHandle, void *pOwner)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;

    CamOsMutexLock(&mi_sys_user_getbuf_info_list_mute);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstHandleData, &mi_sys_user_getbuf_info_list, list)
    {
        if ((MI_SYS_BUF_HANDLE)pstHandleData == BufHandle)
        {
            pstHandleData->pOwner = pOwner;
            break;
        }
    }
    CamOsMutexUnlock(&mi_sys_user_getbuf_info_list_mute);
}

static MI_SYS_BUF_HANDLE _MI_SYS_IMPL_DisownUserBufHandle(void *pOwner, MI_SYS_IDR_BUF_TYPE_e *peBufType)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_BUF_HANDLE BufHandle = 0;

    CamOsMutexLock(&mi_sys_user_getbuf_info_list_mute);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstHandleData, &mi_sys_user_getbuf_info_list, list)
    {
        if (pstHandleData->pOwner == pOwner)
        {
            pstHandleData->pOwner = NULL;
            *peBufType = pstHandleData->eBufType;
            BufHandle = (MI_SYS_BUF_HANDLE)pstHandleData;
            break;
        }
    }
    CamOsMutexUnlock(&mi_sys_user_getbuf_info_list_mute);
    return BufHandle;
}

void MI_SYS_IMPL_BufReleaseOwner(void *pOwner, MI_BOOL bFree)
{
    MI_SYS_IDR_BUF_TYPE_e eBufType;
    MI_SYS_BUF_HANDLE BufHandle;
    MI_BOOL bFlushed = FALSE;

    while ((BufHandle = _MI_SYS_IMPL_DisownUserBufHandle(pOwner, &eBufType)))
    {
        if (!bFree)
            continue;
        /* the addresses of the program are gone, what it wrote can still be in the cache */
        if (!bFlushed)
            Chip_Flush_CacheAll();
        bFlushed = TRUE;
        if (eBufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
            MI_SYS_IMPL_ChnInputPortPutBuf(BufHandle, NULL, TRUE);
        else
            MI_SYS_IMPL_ChnOutputPortPutBuf(BufHandle);
    }
}

MI_S32 _MI_SYS_IMPL_ConfigDevChnPrivateMMAHeap(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize)
{
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *q;
    MI_PHY phyAddr;
    MI_BOOL bFree = FALSE;
    MI_S32 ret = MI_SUCCESS;
    MI_U8 name_buf[64];
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap;
    char module_prefix_name[12];
    mi_sys_mma_allocator_t *pst_mma_allocator;

    CamOsMutexLock(&mi_sys_module_pri_mma_heap_dev_list_mute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_module_pri_mma_heap_dev_list[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_LIST_ENTRY(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
        MI_SYS_BUG_ON(4818, !pstDevChnPriMMAHeap);
        if (pstDevChnPriMMAHeap->u32Devid == u32Devid
            && (pstDevChnPriMMAHeap->s32ChnId == s32ChnId || pstDevChnPriMMAHeap->s32ChnId == -1))
        {
            if (u32PrivateHeapSize)
            {
                CamOsMutexUnlock(&mi_sys_module_pri_mma_heap_dev_list_mute[eModule]);
                return MI_ERR_SYS_EXIST;
            }
            bFree = TRUE;
            break;
        }
    }

    if (bFree)
    {
    if (pstDevChnPriMMAHeap->privheap_chunk_mgr.avail < pstDevChnPriMMAHeap->privheap_chunk_mgr.length)
    {
        dump_chunk_mgr_printk(&pstDevChnPriMMAHeap->privheap_chunk_mgr);
        CamOsMutexUnlock(&mi_sys_module_pri_mma_heap_dev_list_mute[eModule]);
        return MI_ERR_SYS_BUSY;
    }
    CAM_OS_LIST_DEL(pos);
    CamOsMutexUnlock(&mi_sys_module_pri_mma_heap_dev_list_mute[eModule]);

    CamOsTsemDown(&g_mma_list_semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mma_heap_list)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        MI_SYS_BUG_ON(4853, pst_mma_allocator->u32MagicNumber!=__MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        if ((pstDevChnPriMMAHeap->u64DevPrivHeapBasePA >= MI_SYS_IMI_PHY_ADDR_START && pstDevChnPriMMAHeap->u64DevPrivHeapBasePA < MI_SYS_IMI_PHY_ADDR_END)
            || (pst_mma_allocator->heap_base_cpu_bus_addr <= mi_sys_Miu2Cpu_BusAddr(pstDevChnPriMMAHeap->u64DevPrivHeapBasePA)
                && pst_mma_allocator->heap_base_cpu_bus_addr + pst_mma_allocator->length >= mi_sys_Miu2Cpu_BusAddr(pstDevChnPriMMAHeap->u64DevPrivHeapBasePA)))
        {
            CAM_OS_LIST_DEL(&pstDevChnPriMMAHeap->privheap_chunk_mgr.children_list);
            CAM_OS_INIT_LIST_HEAD(&pstDevChnPriMMAHeap->privheap_chunk_mgr.children_list);
            break;
        }
    }
    CamOsTsemUp(&g_mma_list_semlock);

    mi_sys_deinit_chunk(&pstDevChnPriMMAHeap->privheap_chunk_mgr);
    ret = MI_SYS_IMPL_MmaFree(pstDevChnPriMMAHeap->u64DevPrivHeapBasePA);
    pstDevChnPriMMAHeap->u64DevPrivHeapBasePA = 0;
    memset(&pstDevChnPriMMAHeap->privheap_chunk_mgr, 0, sizeof(mi_sys_chunk_mgr_t));
    CamOsMemRelease(pstDevChnPriMMAHeap);
    return ret;
    }
    CamOsMutexUnlock(&mi_sys_module_pri_mma_heap_dev_list_mute[eModule]);

    if (!u32PrivateHeapSize)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    pstDevChnPriMMAHeap = CamOsMemAlloc(sizeof(MI_SYS_DevChnPrivateMMAHeap_t));
    if (!pstDevChnPriMMAHeap)
    {
        DBG_EXIT_ERR(4880, "CamOsMemAlloc pstModDev Faild\n");
        return MI_ERR_SYS_FAILED;
    }
    memset(pstDevChnPriMMAHeap, 0, sizeof(MI_SYS_DevChnPrivateMMAHeap_t));
    pstDevChnPriMMAHeap->u32Devid = u32Devid;
    pstDevChnPriMMAHeap->s32ChnId = s32ChnId;

    _MI_SYS_IMPL_ModuleIdToPrefixName(eModule, module_prefix_name);
    if (s32ChnId >= 0)
        CamOsSnprintf((char *)name_buf, sizeof(name_buf), "%s_chn%d_priMma", module_prefix_name, s32ChnId);
    else
        CamOsSnprintf((char *)name_buf, sizeof(name_buf), "%s_priMma", module_prefix_name);
    u32PrivateHeapSize = ALIGN(u32PrivateHeapSize, 0x1000);
    ret = MI_SYS_IMPL_MmaAlloc(u8MMAHeapName, name_buf + 3, u32PrivateHeapSize, &phyAddr);
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        DBG_EXIT_ERR(4898, "%s mma alloc size(%d) fail \n", u8MMAHeapName, u32PrivateHeapSize);
        return ret;
    }

    ret = mi_sys_init_chunk(&pstDevChnPriMMAHeap->privheap_chunk_mgr, u32PrivateHeapSize);
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        MI_SYS_IMPL_MmaFree(phyAddr);
        DBG_EXIT_ERR(4907, "chunk init fail \n");
        return ret;
    }

    CamOsTsemDown(&g_mma_list_semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mma_heap_list)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        MI_SYS_BUG_ON(4915, pst_mma_allocator->u32MagicNumber!=__MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        if ((phyAddr >= MI_SYS_IMI_PHY_ADDR_START && phyAddr < MI_SYS_IMI_PHY_ADDR_END)
            || (pst_mma_allocator->heap_base_cpu_bus_addr <= mi_sys_Miu2Cpu_BusAddr(phyAddr)
                && pst_mma_allocator->heap_base_cpu_bus_addr + pst_mma_allocator->length >= mi_sys_Miu2Cpu_BusAddr(phyAddr)))
        {
            CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->privheap_chunk_mgr.children_list, &pst_mma_allocator->chunk_mgr.children_list);
            break;
        }
    }
    CamOsTsemUp(&g_mma_list_semlock);

    pstDevChnPriMMAHeap->u64DevPrivHeapBasePA = phyAddr;

    CamOsMutexLock(&mi_sys_module_pri_mma_heap_dev_list_mute[eModule]);
    CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->list_dev_chn_heap, &mi_sys_module_pri_mma_heap_dev_list[eModule]);
    CamOsMutexUnlock(&mi_sys_module_pri_mma_heap_dev_list_mute[eModule]);
    return ret;
}

MI_S32 _MI_SYS_IMPL_ConfigChnPortBufPrivateMMAHeap(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_U32 u32ChnId, MI_U32 u32Port, MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize)
{
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *q;
    MI_PHY phyAddr;
    MI_BOOL bFree = FALSE;
    MI_S32 ret = MI_SUCCESS;
    MI_U8 name_buf[64];
    MI_SYS_ChnPortOutputPrivateMMAHeap_t *pstDevChnPriMMAHeap;
    char module_prefix_name[12];
    mi_sys_mma_allocator_t *pst_mma_allocator;

    CamOsMutexLock(&mi_sys_module_output_pri_mma_heap_dev_list_mute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_module_output_pri_mma_heap_dev_list[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_LIST_ENTRY(pos, MI_SYS_ChnPortOutputPrivateMMAHeap_t, list_dev_chn_port_buf_heap);
        MI_SYS_BUG_ON(4949, !pstDevChnPriMMAHeap);
        if (pstDevChnPriMMAHeap->u32Devid == u32Devid && pstDevChnPriMMAHeap->u32ChnId == u32ChnId
            && pstDevChnPriMMAHeap->u32Port == u32Port)
        {
            if (u32PrivateHeapSize)
            {
                CamOsMutexUnlock(&mi_sys_module_output_pri_mma_heap_dev_list_mute[eModule]);
                return MI_ERR_SYS_EXIST;
            }
            bFree = TRUE;
            break;
        }
    }

    if (bFree)
    {
        int i = 0;
        MI_PHY phyAddr = mi_sys_Cpu2Miu_BusAddr(pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->heap_base_cpu_bus_addr);

        MI_SYS_BUG_ON(4969, !pstDevChnPriMMAHeap || !pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator);
        while (pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator)
        {
            if (CamOsAtomicRead(&pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator.ref_cnt) != 1)
            {
                CamOsMsSleep(10);
                if (++i > 200)
                {
                    CamOsMutexUnlock(&mi_sys_module_output_pri_mma_heap_dev_list_mute[eModule]);
                    return MI_ERR_SYS_BUSY;
                }
            }
            else
            {
                break;
            }
        }

        CAM_OS_LIST_DEL(pos);
        CamOsMutexUnlock(&mi_sys_module_output_pri_mma_heap_dev_list_mute[eModule]);

        pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator.ops->OnUnref(&pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator);
        pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator = NULL;
        ret = MI_SYS_IMPL_MmaFree(phyAddr);
        CamOsMemRelease(pstDevChnPriMMAHeap);
        return ret;
    }
    CamOsMutexUnlock(&mi_sys_module_output_pri_mma_heap_dev_list_mute[eModule]);

    if (!u32PrivateHeapSize)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    pstDevChnPriMMAHeap = CamOsMemAlloc(sizeof(MI_SYS_ChnPortOutputPrivateMMAHeap_t));
    if (!pstDevChnPriMMAHeap)
    {
        DBG_EXIT_ERR(5004, "Kmalloc pstModDev Faild\n");
        return MI_ERR_SYS_FAILED;
    }
    memset(pstDevChnPriMMAHeap, 0, sizeof(MI_SYS_ChnPortOutputPrivateMMAHeap_t));
    pstDevChnPriMMAHeap->u32Devid = u32Devid;
    pstDevChnPriMMAHeap->u32ChnId = u32ChnId;
    pstDevChnPriMMAHeap->u32Port = u32Port;

    _MI_SYS_IMPL_ModuleIdToPrefixName(eModule, module_prefix_name);
    CamOsSnprintf((char *)name_buf, sizeof(name_buf), "%s_C%dP%d_priMma", module_prefix_name, u32ChnId, u32Port);
    u32PrivateHeapSize = ALIGN(u32PrivateHeapSize, 0x1000);
    ret = MI_SYS_IMPL_MmaAlloc(u8MMAHeapName, name_buf + 3, u32PrivateHeapSize, &phyAddr);
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        DBG_EXIT_ERR(5021, "%s mma alloc size(%d) fail \n", u8MMAHeapName, u32PrivateHeapSize);
        return ret;
    }

    pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator =
        mi_sys_mma_allocator_create((char *)name_buf, mi_sys_Miu2Cpu_BusAddr(phyAddr), u32PrivateHeapSize);
    if (!pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator)
    {
        MI_SYS_IMPL_MmaFree(phyAddr);
        CamOsMemRelease(pstDevChnPriMMAHeap);
        DBG_EXIT_ERR(5030, "create mma fail \n");
        return ret;
    }

    CamOsTsemDown(&g_mma_list_semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mma_heap_list)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        MI_SYS_BUG_ON(5038, pst_mma_allocator->u32MagicNumber!=__MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        if ((phyAddr >= MI_SYS_IMI_PHY_ADDR_START && phyAddr < MI_SYS_IMI_PHY_ADDR_END)
            || (pst_mma_allocator->heap_base_cpu_bus_addr <= mi_sys_Miu2Cpu_BusAddr(phyAddr)
                && pst_mma_allocator->heap_base_cpu_bus_addr + pst_mma_allocator->length >= mi_sys_Miu2Cpu_BusAddr(phyAddr)))
        {
            CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->children_list, &pst_mma_allocator->children_list);
            break;
        }
    }
    CamOsTsemUp(&g_mma_list_semlock);

    CamOsMutexLock(&mi_sys_module_output_pri_mma_heap_dev_list_mute[eModule]);
    CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->list_dev_chn_port_buf_heap, &mi_sys_module_output_pri_mma_heap_dev_list[eModule]);
    CamOsMutexUnlock(&mi_sys_module_output_pri_mma_heap_dev_list_mute[eModule]);
    return ret;
}

/* an empty name counts as the MMU heap; a pool there is not made, which is no error */
static MI_BOOL _MI_SYS_IMPL_IsMmuHeap(MI_U8 *pu8MMAHeapName)
{
    if (!g_mmu_mma_enable || strncmp("MMU_MMA", (char *)pu8MMAHeapName, strlen((char *)pu8MMAHeapName)))
        return FALSE;
    DBG_WRN(5136, "The current project supports MMU, and the private pool is disabled by default\n");
    return TRUE;
}

MI_S32 MI_SYS_IMPL_ConfigPrivateMMAPool(MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf)
{
    MI_ModuleId_e eModule;
    MI_U32 u32Devid;
    MI_S32 s32ChnId;
    MI_U32 u32Port;
    MI_U32 u32PrivateHeapSize = 0;
    MI_U8 *pu8MMAHeapName;

    if (pstGlobalPrivPoolConf->eConfigType == E_MI_SYS_PER_CHN_PRIVATE_POOL)
    {
        eModule = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.eModule;
        u32Devid = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Devid;
        s32ChnId = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Channel;
        pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u8MMAHeapName;
        if (pstGlobalPrivPoolConf->bCreate)
            u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize;
    }
    else if (pstGlobalPrivPoolConf->eConfigType == E_MI_SYS_PER_DEV_PRIVATE_POOL)
    {
        eModule = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.eModule;
        u32Devid = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u32Devid;
        s32ChnId = -1;
        pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u8MMAHeapName;
        if (pstGlobalPrivPoolConf->bCreate)
            u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize;
    }
    else if (pstGlobalPrivPoolConf->eConfigType == E_MI_SYS_VPE_TO_VENC_PRIVATE_RING_POOL)
    {
        eModule = E_MI_MODULE_ID_SYS;
        u32Devid = 0;
        s32ChnId = 0;
        pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreVpe2VencRingPrivPoolConfig.u8MMAHeapName;
        if (pstGlobalPrivPoolConf->bCreate)
            u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreVpe2VencRingPrivPoolConfig.u32VencInputRingPoolStaticSize;
    }
    else if (pstGlobalPrivPoolConf->eConfigType == E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL)
    {
        eModule = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.eModule;
        u32Devid = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Devid;
        s32ChnId = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Channel;
        u32Port = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Port;
        pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u8MMAHeapName;
        if (pstGlobalPrivPoolConf->bCreate)
            u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32PrivateHeapSize;
        DBG_INFO(5114, "eModule = %d u32Devid = %d s32ChnId = %d  u32Port = %d u8MMAHeapName = %s  u32PrivateHeapSize = %d\n",
                 eModule, u32Devid, s32ChnId, u32Port, pu8MMAHeapName, u32PrivateHeapSize);
        if ((MI_U32)eModule >= E_MI_MODULE_ID_MAX)
        {
            DBG_ERR(5114, "no module %d\n", eModule);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        if (pstGlobalPrivPoolConf->bCreate && !u32PrivateHeapSize)
            return MI_ERR_SYS_ILLEGAL_PARAM;
        if (_MI_SYS_IMPL_IsMmuHeap(pu8MMAHeapName))
            return MI_SUCCESS;
        return _MI_SYS_IMPL_ConfigChnPortBufPrivateMMAHeap(eModule, u32Devid, s32ChnId, u32Port, pu8MMAHeapName, u32PrivateHeapSize);
    }
    else
    {
        DBG_ERR(5123, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    DBG_INFO(5126, "eModule = %d u32Devid = %d s32ChnId = %d  u8MMAHeapName = %s  u32PrivateHeapSize = %d\n",
             eModule, u32Devid, s32ChnId, pu8MMAHeapName, u32PrivateHeapSize);
    if ((MI_U32)eModule >= E_MI_MODULE_ID_MAX)
    {
        DBG_ERR(5126, "no module %d\n", eModule);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstGlobalPrivPoolConf->bCreate && !u32PrivateHeapSize)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    if (_MI_SYS_IMPL_IsMmuHeap(pu8MMAHeapName))
        return MI_SUCCESS;
    return _MI_SYS_IMPL_ConfigDevChnPrivateMMAHeap(eModule, u32Devid, s32ChnId, pu8MMAHeapName, u32PrivateHeapSize);
}

MI_S32 MI_SYS_IMPL_PrivateDevChnHeapAlloc(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc)
{
    struct CamOsListHead_t *pos;
    unsigned long offset_in_heap;
    MI_BOOL bFind = FALSE;
    MI_S32 ret;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;

    if ((MI_U32)eModule >= E_MI_MODULE_ID_MAX)
    {
        DBG_ERR(5145, "no module %d\n", eModule);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    CamOsMutexLock(&mi_sys_module_pri_mma_heap_dev_list_mute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_module_pri_mma_heap_dev_list[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_LIST_ENTRY(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
        MI_SYS_BUG_ON(5145, !pstDevChnPriMMAHeap);
        if (pstDevChnPriMMAHeap->u32Devid == u32Devid
            && (pstDevChnPriMMAHeap->s32ChnId == s32ChnId || pstDevChnPriMMAHeap->s32ChnId == -1))
        {
            bFind = TRUE;
            break;
        }
    }

    if (!bFind)
    {
        CamOsMutexUnlock(&mi_sys_module_pri_mma_heap_dev_list_mute[eModule]);
        return MI_SYS_IMPL_MmaAlloc(NULL, u8BufName, u32blkSize, phyAddr);
    }

    u32blkSize = ALIGN(u32blkSize, 0x1000);
    ret = mi_sys_alloc_chunk(&pstDevChnPriMMAHeap->privheap_chunk_mgr, u32blkSize, &offset_in_heap, (char *)u8BufName, bTailAlloc);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(5166, " moudle %d, dev%d Chn%d, private heap doesn't have enough space!!\n", eModule, u32Devid, s32ChnId);
        dump_chunk_mgr_printk(&pstDevChnPriMMAHeap->privheap_chunk_mgr);
        CamOsMutexUnlock(&mi_sys_module_pri_mma_heap_dev_list_mute[eModule]);
        return MI_SYS_IMPL_MmaAlloc(NULL, u8BufName, u32blkSize, phyAddr);
    }

    *phyAddr = pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + offset_in_heap;
    CamOsMutexUnlock(&mi_sys_module_pri_mma_heap_dev_list_mute[eModule]);
    return ret;
}

MI_S32 MI_SYS_IMPL_PrivateDevChnHeapFree(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_PHY phyAddr)
{
    struct CamOsListHead_t *pos;
    MI_BOOL bFind = FALSE;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;

    if ((MI_U32)eModule >= E_MI_MODULE_ID_MAX)
    {
        DBG_ERR(5145, "no module %d\n", eModule);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    CamOsMutexLock(&mi_sys_module_pri_mma_heap_dev_list_mute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_module_pri_mma_heap_dev_list[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_LIST_ENTRY(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
        MI_SYS_BUG_ON(5187, !pstDevChnPriMMAHeap);
        if (pstDevChnPriMMAHeap->u32Devid == u32Devid
            && (pstDevChnPriMMAHeap->s32ChnId == s32ChnId || pstDevChnPriMMAHeap->s32ChnId == -1))
        {
            bFind = TRUE;
            break;
        }
    }

    if (!bFind)
    {
        CamOsMutexUnlock(&mi_sys_module_pri_mma_heap_dev_list_mute[eModule]);
        return MI_SYS_IMPL_MmaFree(phyAddr);
    }

    if (!pstDevChnPriMMAHeap->privheap_chunk_mgr.length
        || phyAddr < pstDevChnPriMMAHeap->u64DevPrivHeapBasePA
        || phyAddr >= pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + pstDevChnPriMMAHeap->privheap_chunk_mgr.length)
    {
        CamOsMutexUnlock(&mi_sys_module_pri_mma_heap_dev_list_mute[eModule]);
        return MI_SYS_IMPL_MmaFree(phyAddr);
    }

    mi_sys_free_chunk(&pstDevChnPriMMAHeap->privheap_chunk_mgr, phyAddr - pstDevChnPriMMAHeap->u64DevPrivHeapBasePA);
    CamOsMutexUnlock(&mi_sys_module_pri_mma_heap_dev_list_mute[eModule]);
    return MI_SUCCESS;
}

MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, struct proc_dir_entry *proc_dir_entry)
{
    int size;
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pListCurDev;
    MI_SYS_ModDev_t *pstModDev;
    MI_U32 u32InitedPassCnt = 0;
    MI_U32 u32InitedChnCnt = 0;
    MI_U32 i;

    DBG_ENTER(5232);
    MI_SYS_BUG_ON(5234, pstModuleInfo->u32DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
    MI_SYS_BUG_ON(5235, pstModuleInfo->u32DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
    MI_SYS_BUG_ON(5236, pstModuleInfo->u32DevPassNum > MI_SYS_MAX_DEV_PASS_CNT);
    MI_SYS_BUG_ON(5237, pstModuleInfo->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pListCurDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        if (pListCurDev)
        {
            MI_SYS_BUG_ON(5245, pListCurDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
            if (pListCurDev->eModuleId == pstModuleInfo->eModuleId && pListCurDev->u32DevId == pstModuleInfo->u32DevId)
            {
                CamOsTsemUp(&mi_sys_global_dev_list_semlock);
                DBG_EXIT_OK(5251);
                return pListCurDev;
            }
        }
    }
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);

    size = sizeof(MI_SYS_ModDev_t) + sizeof(MI_SYS_DevChn_t) * pstModuleInfo->u32DevChnNum;
    DBG_INFO(5267, "eModuleId:%d, u32DevPassNum:%d u32DevChnNum:%d, u32DevId:%d, u32InputPortNum:%d, u32OutputPortNum:%d, size:%d\n",
             pstModuleInfo->eModuleId, pstModuleInfo->u32DevPassNum, pstModuleInfo->u32DevChnNum, pstModuleInfo->u32DevId,
             pstModuleInfo->u32DevInputPortNum, pstModuleInfo->u32DevOutputPortNum, size);
    pstModDev = CamOsMemAlloc(size);
    if (!pstModDev)
    {
        DBG_EXIT_ERR(5273, "CamOsMemAlloc pstModDev Faild\n");
        goto EXIT;
    }

    memset(pstModDev, 0, size);
    pstModDev->u32DevInputPortNum = pstModuleInfo->u32DevInputPortNum;
    pstModDev->u32DevOutputPortNum = pstModuleInfo->u32DevOutputPortNum;
    pstModDev->u32DevChnNum = pstModuleInfo->u32DevChnNum;
    pstModDev->u32DevId = pstModuleInfo->u32DevId;
    pstModDev->eModuleId = pstModuleInfo->eModuleId;
    pstModDev->u32DevPassNum = pstModuleInfo->u32DevPassNum;
    pstModDev->bEnableMmu = pstModuleInfo->bEnableMmu;
    pstModDev->bEnableChnIsrCheck = pstModuleInfo->bEnableChnIsrCheck;
    pstModDev->u32ThreadPriority = pstModuleInfo->u32ThreadPriority;
    pstModDev->astModuleDevOps = pstModuleInfo->astModuleDevOps;
    pstModDev->u32MagicNumber = __MI_SYS_MAGIC_NUM__;

    for (i = 0; i < pstModDev->u32DevPassNum; i++)
    {
        _MI_SYS_IMPL_InitDevPass(&pstModDev->astDevPass[i], pstModDev, &pstModuleInfo->astDevPassOps[i]);
        u32InitedPassCnt++;
    }

    CamOsTcondInit(&(pstModDev->inputWaitqueue));
    pstModDev->pUsrData = pUsrData;
    for (i = 0; i < pstModDev->u32DevChnNum; i++)
    {
        pstModDev->astDevChn[i].u32ChannelId = i;
        if (_MI_SYS_IMPL_InitChannel(&pstModDev->astDevChn[i], pstModDev, pstModuleInfo) != MI_SUCCESS)
            goto ERR_REGISTER;
        u32InitedChnCnt++;
    }

    mi_sys_init_allocator_collection(&pstModDev->stAllocatorCollection);
    _MI_SYS_IMPL_Common_RegProc(pstModDev, pstModuleProcfsOps, proc_dir_entry);

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_ADD_TAIL(&pstModDev->listModDev, &mi_sys_global_dev_list);
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);

    if (_MI_SYS_CreateDevPassThread(pstModDev) != MI_SUCCESS)
    {
        MI_SYS_IMPL_UnRegisterDev(pstModDev);
        return NULL;
    }

    DBG_EXIT_OK(5319);
EXIT:
    return pstModDev;

ERR_REGISTER:
    for (i = 0; i < u32InitedChnCnt; i++)
        _MI_SYS_IMPL_DeinitChannel(&pstModDev->astDevChn[i]);
    for (i = 0; i < u32InitedPassCnt; i++)
        _MI_SYS_IMPL_DeInitDevPass(&pstModDev->astDevPass[i], pstModDev);
    MI_SYS_FILL_LINE(5335, pstModDev);
    CamOsMemRelease(pstModDev);
    return NULL;
}

MI_S32 MI_SYS_IMPL_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle)
{
    MI_U32 i;
    struct CamOsListHead_t *pos;
    int find = 0;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5346, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    DBG_API(5355, "eModuleId:%d, u32DevPassNum:%d u32DevChnNum:%d, u32DevId:%d, u32InputPortNum:%d, u32OutputPortNum:%d\n",
             pstModDev->eModuleId, pstModDev->u32DevPassNum, pstModDev->u32DevChnNum, pstModDev->u32DevId,
             pstModDev->u32DevInputPortNum, pstModDev->u32DevOutputPortNum);

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        if (pos == &pstModDev->listModDev)
        {
            find = 1;
            break;
        }
    }
    MI_SYS_BUG_ON(5366, !find);
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);
    /* waits for commands being written, which may need the list */
    _MI_SYS_IMPL_CommonClearCmd(pstModDev);
    _MI_SYS_IMPL_Common_UnRegProc(pstModDev);

    _MI_SYS_DestroyDevPassThread(pstModDev);

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_DEL(&pstModDev->listModDev);
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);

    mutex_lock(&mi_sys_bind_mutex);
    for (i = 0; i < pstModDev->u32DevChnNum; i++)
        _MI_SYS_IMPL_DeinitChannel(&pstModDev->astDevChn[i]);
    mutex_unlock(&mi_sys_bind_mutex);
    for (i = 0; i < pstModDev->u32DevPassNum; i++)
        _MI_SYS_IMPL_DeInitDevPass(&pstModDev->astDevPass[i], pstModDev);

    DBG_API(5391, "end\n");
    mi_sys_deinit_allocator_collection(&pstModDev->stAllocatorCollection);
    CamOsTcondDeinit(&pstModDev->inputWaitqueue);
    MI_SYS_FILL_LINE(5394, pstModDev);
    CamOsMemRelease(pstModDev);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_RegistCommand(MI_U8 *u8Cmd, MI_U8 u8MaxPara, MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *), MI_SYS_DRV_HANDLE hHandle)
{
    MI_SYS_BUG_ON(5404, !hHandle);
    _MI_SYS_IMPL_CommonRegCmd(u8Cmd, u8MaxPara, fpExecCmd, hHandle);
    return MI_SUCCESS;
}

static inline void _mi_sys_mergeBufExtraRequirement(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_SYS_FrameBufExtraConfig_t *pstSrcConf)
{
    MI_U8 bits;

    MI_SYS_BUG_ON(5415, !pstDstConf || !pstSrcConf);
    pstDstConf->u16BufHAlignment = _mi_sys_lcm(pstDstConf->u16BufHAlignment, pstSrcConf->u16BufHAlignment);
    pstDstConf->u16BufVAlignment = _mi_sys_lcm(pstDstConf->u16BufVAlignment, pstSrcConf->u16BufVAlignment);
    pstDstConf->u16BufChromaAlignment = _mi_sys_lcm(pstDstConf->u16BufChromaAlignment, pstSrcConf->u16BufChromaAlignment);
    bits = pstDstConf->bClearPadding;
    if (pstSrcConf->bClearPadding)
        bits |= 0x01;
    pstDstConf->bClearPadding = bits;
}

static inline void _mi_sys_setBufClearFlag(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_BOOL bClear)
{
    MI_U8 bits;

    MI_SYS_BUG_ON(5435, !pstDstConf);
    bits = pstDstConf->bClearPadding & 0x0F;
    if (bClear)
        bits |= MI_SYS_BUF_CLEAR_WHOLE_FLAG;
    pstDstConf->bClearPadding = bits;
}

static inline MI_SYS_FrameData_PhySignalType _MI_SYS_IMPL_GetFramePhySignalType(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_Allocator_t **ppstHWRingBufCusBufAllocator)
{
    struct CamOsListHead_t *pos;
    MI_SYS_FrameData_PhySignalType ePhySignalType = NORMAL_FRAME_DATA;

    *ppstHWRingBufCusBufAllocator = NULL;

    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            ePhySignalType = REALTIME_FRAME_DATA;
            break;
        }
        if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            ePhySignalType = RINGBUF_FRAME_DATA;
            *ppstHWRingBufCusBufAllocator = pstCurInputPort->pstHWRingBufCusBufAllocator;
            break;
        }
    }
    return ePhySignalType;
}

static MI_S32 _MI_SYS_IMPL_OutputPortFinishBuf(MI_SYS_BufRef_t *pstBufRef)
{
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pstBufRef->pCBData;
    MI_SYS_BufInfo_t *pstBufInfo = &pstBufRef->bufinfo;

    MI_SYS_BUG_ON(5963, !pstOutputPort);
    MI_SYS_BUG_ON(5964, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    if (pstBufRef->pstBufAllocation && pstBufRef->pstBufAllocation->ops.shrink_content)
        pstBufRef->pstBufAllocation->ops.shrink_content(pstBufRef->pstBufAllocation);

    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (pstBufInfo->stRawData.pVirAddr && pstBufInfo->stRawData.u32ContentSize)
            MI_SYS_IMPL_FlushInvCache(pstBufInfo->stRawData.pVirAddr, pstBufInfo->stRawData.u32ContentSize);
    }
    else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_META)
    {
    }
    else
    {
        if (pstBufInfo->stFrameData.pVirAddr[0] && pstBufInfo->stFrameData.u32BufSize)
            MI_SYS_IMPL_FlushInvCache(pstBufInfo->stFrameData.pVirAddr[0], pstBufInfo->stFrameData.u32BufSize);
    }

    if (!MI_SYS_SIDEBAND_MSG_ACKED(pstBufInfo->u64SidebandMsg))
        pstBufInfo->u64SidebandMsg = 0;

    _MI_SYS_IMPL_DupBufrefIntoOutputFifoQueue(pstOutputPort, pstBufRef);

    pstOutputPort->u32FinishCnt++;
    return MI_SUCCESS;
}

static MI_SYS_BufInfo_t *_MI_SYS_IMPL_GetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufConf_t *pstBufConfig, MI_BOOL *pbBlockedByRateCtrl)
{
    int iValidFifoCnt;
    MI_SYS_DevChn_t *pstDevChn;
    struct CamOsListHead_t *pos;
    MI_SYS_BufferAllocation_t *pBufAllocation = NULL;
    MI_SYS_BufRef_t *pstBufRef = NULL;
    MI_BOOL bNeedAllocBuf = FALSE;
    MI_BOOL bSideBandMsgSetted = FALSE;
    MI_U64 u64SidebandMsg = 0;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    MI_SYS_FrameData_PhySignalType ePhySignalType;
    MI_BOOL bForce;

    stBufExtraConf = pstOutputPort->stOutputBufExtraRequirements;
    pstDevChn = pstOutputPort->pstChnPass->pstDevChn;

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    pstOutputPort->u32GetTotalCnt++;
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList) {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON(5497, !pstCurInputPort || pstCurInputPort->u32MagicNumber!=__MI_SYS_INPUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(5498, pstCurInputPort->pstBindPeerOutputPort != pstOutputPort);
        if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME
            || pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING) {
            bNeedAllocBuf = TRUE;
            break;
        }
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

    if (!bNeedAllocBuf) {
        MI_SYS_BUG_ON(5510, pstOutputPort->u32OutputPortBufCntQuota == 0);
        if (CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf) >= pstOutputPort->u32OutputPortBufCntQuota) {
            DBG_INFO(5519, "(Module:%d,ChnId:%d,PassId:%d, PortId:%d)User Queue Buffer >= Total Output Port BufferpstOutputPort->u32UsrFifoCount:%d u32OutputPortBufCntQuota:%d totalOutputPortInUsedBuf:%d usr_locked_cnt %d\n",
                     pstDevChn->pstModDev->eModuleId, pstDevChn->u32ChannelId, pstOutputPort->pstDevPass->s32PassId,
                     pstOutputPort->u32PortId, pstOutputPort->u32UsrFifoCount, pstOutputPort->u32OutputPortBufCntQuota,
                     CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf), CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt));
            MI_SYS_IMPL_DebugOutputPortFull(pstOutputPort);
            return NULL;
        }
    }

    iValidFifoCnt = pstOutputPort->u32UsrFifoCount - CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt);
    if (iValidFifoCnt > 0) {
        iValidFifoCnt -= pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count;
        if (iValidFifoCnt > 0 || !pstOutputPort->bUserFIFOBlockMode)
            bNeedAllocBuf = TRUE;
    }

    bForce = xchg(&pstOutputPort->bForceAlloc, FALSE);
    bNeedAllocBuf |= bForce;

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    MI_SYS_IMPL_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_APPLY);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList) {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON(5543, pstCurInputPort->pstBindPeerOutputPort != pstOutputPort);
        if (MI_SYS_IMPL_RcAcceptBufAlloc(pstCurInputPort, bForce)) {
            bNeedAllocBuf = TRUE;
            if (bSideBandMsgSetted) {
                if (u64SidebandMsg != pstCurInputPort->u64SidebandMsg)
                    u64SidebandMsg = 0;
            } else {
                u64SidebandMsg = pstCurInputPort->u64SidebandMsg;
            }
            bSideBandMsgSetted = TRUE;
            if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME) {
                _mi_sys_mergeBufExtraRequirement(&stBufExtraConf, &pstCurInputPort->stInputBufExtraConf);
                pstOutputPort->bClearWholeBuf |= pstCurInputPort->bClearWholeBuf;
            }
        }
    }

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME)
        _mi_sys_mergeBufExtraRequirement(&stBufExtraConf, &pstBufConfig->stFrameCfg.stFrameBufExtraConf);

    if (!bNeedAllocBuf) {
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList) {
            MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

            MI_SYS_IMPL_StepRcBufDispatch(pstCurInputPort);
            MI_SYS_IMPL_StepRcBufAlloc(pstCurInputPort);
        }
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

        *pbBlockedByRateCtrl = !CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList) ? TRUE : FALSE;
        DBG_INFO(5586, "Can't Get Buffer, Frame Rate Control\n");
        return NULL;
    }

    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList) {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_IMPL_StepRcBufAlloc(pstCurInputPort);
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    *pbBlockedByRateCtrl = FALSE;

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME) {
        mi_sys_Allocator_t *pstHWRingBufCusBufAllocator;

        CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
        ePhySignalType = _MI_SYS_IMPL_GetFramePhySignalType(pstOutputPort, &pstHWRingBufCusBufAllocator);
        pstBufConfig->stFrameCfg.stFrameBufExtraConf = stBufExtraConf;
        _mi_sys_setBufClearFlag(&pstBufConfig->stFrameCfg.stFrameBufExtraConf, pstOutputPort->bClearWholeBuf);
        switch (ePhySignalType) {
        case REALTIME_FRAME_DATA:
            pstBufRef = mi_sys_create_realtime_bufref(pstBufConfig, _MI_SYS_IMPL_OutputPortOnBufRefRelFunc, pstOutputPort,
                                                      pstOutputPort->pstChnPass->pstDevChn->u32ChannelId);
            if (!pstBufRef) {
                CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
                DBG_ERR(5619, "Create RealTime Meta Data Buffer Reference Faild\n");
                return NULL;
            }
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
            goto GOT_BUF_REF;
        case RINGBUF_FRAME_DATA:
            if (!pstHWRingBufCusBufAllocator) {
                CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
                return NULL;
            }
            pBufAllocation = pstHWRingBufCusBufAllocator->ops->alloc(pstHWRingBufCusBufAllocator, "HWRingBuf",
                                                                     pstBufConfig);
            if (!pBufAllocation) {
                CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
                return NULL;
            }
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
            goto GOT_BUF_ALLOCATION;
        default:
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
            break;
        }
    } else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META) {
        mi_sys_Allocator_t *pstMetaAllocator = mi_sys_get_global_meta_allocator();

        if (pstMetaAllocator)
            pBufAllocation = pstMetaAllocator->ops->alloc(pstMetaAllocator, "sys-meta", pstBufConfig);
        if (!pBufAllocation) {
            DBG_ERR(5653, "Get Meta Data Buffer Faild\n");
            return NULL;
        }
    }

    if (pstOutputPort->pstOutputBufAllocator) {
        if (pBufAllocation)
            pBufAllocation->ops.OnRelease(pBufAllocation);
        pBufAllocation = pstOutputPort->pstOutputBufAllocator->ops->alloc(pstOutputPort->pstOutputBufAllocator,
                                                                          (char *)pstOutputPort->u8PortBufName,
                                                                          pstBufConfig);
        if (!pBufAllocation)
            return NULL;
    }

    if (pstOutputPort->pstCusBufAllocator) {
        if (pBufAllocation)
            pBufAllocation->ops.OnRelease(pBufAllocation);
        pBufAllocation = pstOutputPort->pstCusBufAllocator->ops->alloc(pstOutputPort->pstCusBufAllocator,
                                                                       (char *)pstOutputPort->u8PortBufName,
                                                                       pstBufConfig);
        if (!pBufAllocation)
            return NULL;
    }

    if (pBufAllocation) {
GOT_BUF_ALLOCATION:
        pstBufRef = mi_sys_create_bufref(pBufAllocation, pstBufConfig, _MI_SYS_IMPL_OutputPortOnBufRefRelFunc, pstOutputPort,
                                         pstOutputPort->pstChnPass->pstDevChn->u32ChannelId);
        if (!pstBufRef) {
            pBufAllocation->ops.OnRelease(pBufAllocation);
            DBG_ERR(5700, "Create BufRef Error in %s\n", __FUNCTION__);
            return NULL;
        }
    } else {
        pstBufRef = _MI_SYS_IMPL_AllocBufDefaultPolicy(pstDevChn, pstBufConfig,
                                                       _MI_SYS_IMPL_OutputPortOnBufRefRelFunc, pstOutputPort,
                                                       pstOutputPort->u8PortBufName);
    }

    if (pstBufRef) {
        MI_BOOL bEnabled;
GOT_BUF_REF:
        CamOsTsemDown(&pstOutputPort->stPortStateSemlock);
        CamOsAtomicIncReturn(&pstOutputPort->pipeBufCnt);
        bEnabled = _MI_SYS_IMPL_IsOutputPortEnabled(pstOutputPort);
        CamOsTsemUp(&pstOutputPort->stPortStateSemlock);
        if (!bEnabled || (pstBufRef->pstBufAllocation && !_MI_SYS_IMPL_AttachOutputBuf(pstBufRef->pstBufAllocation, pstOutputPort))) {
            mi_sys_release_bufref(pstBufRef);
            return NULL;
        }
        MI_SYS_IMPL_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_OBTAIN);
        if (pstBufRef->pstBufAllocation) {
            pstBufRef->pstBufAllocation->private1 = pstBufRef->pstBufAllocation->ops.OnRelease;
            pstBufRef->pstBufAllocation->ops.OnRelease = _MI_SYS_IMPL_Ouputport_wrapper_allocation_on_release;
            CamOsAtomicIncReturn(&pstOutputPort->totalOutputPortInUsedBuf);

            if (pstBufConfig->u32Flags & MI_SYS_MAP_VA)
                mi_sys_buf_map_kern_va(pstBufRef->pstBufAllocation, &pstBufRef->bufinfo, FALSE);

            MI_SYS_BUG_ON(5728, CamOsAtomicRead(&pstBufRef->pstBufAllocation->ref_cnt) !=1);
        }

        MI_SYS_BUG_ON(5731, MI_SYS_SIDEBAND_MSG_ACKED(u64SidebandMsg));
        pstBufRef->bufinfo.u64SidebandMsg = u64SidebandMsg;
        pstBufRef->u32ExtFlag = pstBufConfig->u32Flags;
        pstBufRef->bufinfo.u32SequenceNumber = pstOutputPort->u32SequenceNumber;
        pstBufRef->u32ChannelId = pstDevChn->u32ChannelId;
        pstOutputPort->u32SequenceNumber++;
        if (pstOutputPort->u32SequenceNumber == 0xFFFFFFFF)
            pstOutputPort->u32SequenceNumber = 0;

        return &pstBufRef->bufinfo;
    }

    DBG_EXIT_ERR(5746, "Get Buffer Faild, modId=%d, devId=%d, chnId=%d, portId=%d\n",
                 pstDevChn->pstModDev->eModuleId, pstDevChn->pstModDev->u32DevId, pstDevChn->u32ChannelId,
                 pstOutputPort->u32PortId);
    return NULL;
}

static MI_S32 _MI_SYS_IMPL_PrepareOutputTaskBuf(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnInputTaskInfo_t
                                        *pstInputTask, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask,
                                        mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_BOOL bBlockedByRateCtrl = FALSE;
    MI_U32 u32PortId;
    MI_U32 u32DidSomeProcess = 0;
    MI_SYS_BufRef_t *pstBufRef;
    MI_U32 u32EnabledPortNum = 0;

    MI_SYS_BUG_ON(5762, !pstOutputTask->pstDevPass || pstOutputTask->pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);

    pstChnPass = pstOutputTask->pstChnPass;

    if (pstInputTask && pstChnPass->u32OutputPortNum == 1 && pstOutputTaskBufConfig->bSupportInplaceProcess[0]
        && pstChnPass->u32InputPortNum == 1 && pstOutputTaskBufConfig->bNeedAllocOutputBuf[0]
        && pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0]) {
        MI_SYS_BufRef_t *pstInputBufRef = CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0], MI_SYS_BufRef_t, bufinfo);
        MI_SYS_BufRef_t *pstOutputBufRef;

        pstOutputBufRef = mi_sys_dup_bufref(pstInputBufRef, NULL, NULL, pstChnPass->pstDevChn->u32ChannelId);
        if (!pstOutputBufRef)
            return MI_ERR_SYS_NOMEM;

        pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[0] = &pstOutputBufRef->bufinfo;
        return MI_SUCCESS;
    }

    for (u32PortId = 0; u32PortId < pstChnPass->u32OutputPortNum; u32PortId++) {
        pstOutputPort = &pstChnPass->pstOutputPorts[u32PortId];
        MI_SYS_BUG_ON(5782, pstOutputPort->u32MagicNumber!=__MI_SYS_OUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(5783, pstOutputPort->u32PortId != u32PortId || pstOutputPort->pstChnPass != pstChnPass);

        if (!pstOutputTaskBufConfig->bNeedAllocOutputBuf[u32PortId]
            || !_MI_SYS_IMPL_IsOutputPortEnabled(pstOutputPort))
            continue;

        if (CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList) && pstOutputPort->u32UsrFifoCount == 0)
            continue;

        u32EnabledPortNum++;

        if (!_MI_SYS_IMPL_CheckBufConfValid(&pstOutputTaskBufConfig->astOutputPortPerfBufConfig[u32PortId])) {
            DBG_ERR(5798, "Invalid bufconfig allocated from module%d, pass %d, channel%d, output port %d!\n",
                      pstChnPass->pstDevChn->pstModDev->eModuleId, pstChnPass->s32PassId,
                      pstOutputTask->stOutputTaskInfo.u32ChnId, u32PortId);
            goto ERR_RETURN;
        }

        pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId] =
            _MI_SYS_IMPL_GetOutputPortBuf(pstOutputPort, &pstOutputTaskBufConfig->astOutputPortPerfBufConfig[u32PortId],
                                          &bBlockedByRateCtrl);
        pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u32PortId] = bBlockedByRateCtrl;

        MI_SYS_BUG_ON(5806, bBlockedByRateCtrl && pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId]);
        if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId]) {
            MI_SYS_BUG_ON(5811, CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId], MI_SYS_BufRef_t, bufinfo)->u32ChannelId != pstOutputPort->pstChnPass->pstDevChn->u32ChannelId);
            CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId], MI_SYS_BufRef_t, bufinfo)
                ->u32InferFrameNumber = pstOutputTask->u32InferFrameNumber;
            CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId], MI_SYS_BufRef_t, bufinfo)
                ->s64BufContentTimeStampInNS = pstOutputTask->s64TaskBufContentTimeStampInNS;
        }
        if (bBlockedByRateCtrl || pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId])
            u32DidSomeProcess++;
    }

    if (!u32DidSomeProcess && u32EnabledPortNum)
        return MI_ERR_SYS_NOMEM;
    return MI_SUCCESS;

ERR_RETURN:
    for (u32PortId = 0; u32PortId < pstChnPass->u32OutputPortNum; u32PortId++) {
        if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId]) {
            pstBufRef = CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId], MI_SYS_BufRef_t, bufinfo);
            _MI_SYS_IMPL_OutputPortRewindBuf(pstBufRef);
            pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId] = NULL;
        }
        pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u32PortId] = FALSE;
    }
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

static MI_S32 MI_SYS_IMPL_FinishAndReleaseOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask)
{
    int i;
    MI_SYS_BufRef_t *pstBufRef;

    MI_SYS_BUG_ON(6020, !pstInternalOutputTask->pstDevPass || pstInternalOutputTask->pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);

    MI_SYS_InferGraph_Finish_Output_Task(pstRTInfo, pstInternalOutputTask);

    for (i = 0; i < pstInternalOutputTask->pstChnPass->u32OutputPortNum; i++) {
        if (pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]) {
            pstBufRef = CAM_OS_CONTAINER_OF(pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i], MI_SYS_BufRef_t, bufinfo);
            if (pstInternalOutputTask->stOutputTaskInfo.bRewindOutputPortBuf[i]) {
                _MI_SYS_IMPL_OutputPortRewindBuf(pstBufRef);
            } else {
                _MI_SYS_IMPL_OutputPortFinishBuf(pstBufRef);
            }
            mi_sys_release_bufref(pstBufRef);
        }
    }

    MI_SYS_FILL_LINE(6036, pstInternalOutputTask);
    CamOsMemCacheFree(&mi_sys_outputtaskinfo_cachep, pstInternalOutputTask);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DropAndReleaseOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t
                                        *pstOutputTask)
{
    int i;
    MI_S32 ret;
    MI_SYS_BufRef_t *pstBufRef;

    MI_SYS_BUG_ON(6046, !pstOutputTask->pstDevPass || pstOutputTask->pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);

    for (i = 0; i < pstOutputTask->pstDevPass->u32OutputPortNum; i++) {
        if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]) {
            pstBufRef = CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i], MI_SYS_BufRef_t, bufinfo);
            ret = _MI_SYS_IMPL_OutputPortRewindBuf(pstBufRef);
            if (ret != MI_SUCCESS)
                MI_SYS_BUG(6055);
            pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i] = NULL;
        }
    }

    MI_SYS_InferGraph_Finish_Output_Task(pstRTInfo, pstOutputTask);

    MI_SYS_FILL_LINE(6061, pstOutputTask);
    CamOsMemCacheFree(&mi_sys_outputtaskinfo_cachep, pstOutputTask);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_FinishAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    int i;
    MI_S32 ret;
    MI_SYS_BufRef_t *pstBufRef;

    MI_SYS_BUG_ON(6071, !pstInputTask->pstDevPass || pstInputTask->pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);

    for (i = 0; i < pstInputTask->pstDevPass->u32InputPortNum; i++) {
        if (pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i]) {
            pstBufRef = CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_BufRef_t, bufinfo);
            ret = _MI_SYS_IMPL_InputPortFinishBuf(pstBufRef);
            if (ret != MI_SUCCESS)
                MI_SYS_BUG(6080);
        }
    }

    MI_SYS_FILL_LINE(6082, pstInputTask);
    CamOsMemCacheFree(&mi_sys_inputtaskinfo_cachep, pstInputTask);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_RewindAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    int i;
    MI_S32 ret;
    MI_SYS_BufRef_t *pstBufRef;

    MI_SYS_BUG_ON(6094, !pstInputTask->pstDevPass || pstInputTask->pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);

    for (i = 0; i < pstInputTask->pstDevPass->u32InputPortNum; i++) {
        if (pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i]) {
            pstBufRef = CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_BufRef_t, bufinfo);
            ret = _MI_SYS_IMPL_InputPortRewindBuf(pstBufRef);
            if (ret != MI_SUCCESS)
                MI_SYS_BUG(6103);
        }
    }

    MI_SYS_FILL_LINE(6105, pstInputTask);
    CamOsMemCacheFree(&mi_sys_inputtaskinfo_cachep, pstInputTask);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    int portId;
    int i;

    MI_SYS_BUG_ON(6119, !pstModDev || pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(6120, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);

    MI_SYS_BUG_ON(6122, pstChnBufInfo == NULL);
    if (u32ChnId >= pstModDev->u32DevChnNum || u32PassId >= pstModDev->u32DevPassNum)
    {
        DBG_ERR(6123, "no channel %d pass %d\n", u32ChnId, u32PassId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON(6126, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);

    MI_SYS_BUG_ON(6128, pstModDev->u32DevPassNum < 1);

    memset(pstChnBufInfo, 0, sizeof(*pstChnBufInfo));

    for (i = 0; i < pstModDev->u32DevChnNum; i++) {
        pstChnPass = &pstDevChn->astChnPass[u32PassId];
        MI_SYS_BUG_ON(6135, !pstChnPass || pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__);
        for (portId = 0; portId < pstChnPass->u32InputPortNum; portId++) {
            pstInputPort = &pstChnPass->pstInputPorts[portId];
            pstChnBufInfo->au16InputPortBindConnectBufPendingCnt[portId] =
                CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt);
            pstChnBufInfo->au16InputPortBufHoldByDrv[portId] = 0;
            pstChnBufInfo->au16InputPortUserBufPendingCnt[portId] =
                CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt);
        }
        pstChnBufInfo->u32InputPortNum = pstChnPass->u32InputPortNum;

        MI_SYS_BUG_ON(6146, !pstChnPass || pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__);
        for (portId = 0; portId < pstChnPass->u32OutputPortNum; portId++) {
            pstOutputPort = &pstChnPass->pstOutputPorts[portId];
            pstChnBufInfo->au16OutputPortBufInUsrFIFONum[portId] = pstOutputPort->u32UsrFifoCount;
            pstChnBufInfo->au16OutputPortBufUsrLockedNum[portId] = CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt);
            pstChnBufInfo->au16OutputPortBufHoldByDrv[portId] = CamOsAtomicRead(&pstOutputPort->pipeBufCnt);
            pstChnBufInfo->au16OutputPortBufTotalInUsedNum[portId] =
                CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf);
        }
        pstChnBufInfo->u32OutputPortNum = pstChnPass->u32OutputPortNum;
    }

    return MI_SUCCESS;
}

/* Kernels without boot-reserved mmap areas do not have the table, so it is looked up. */
MI_S32 MI_SYS_IMPL_FreeMMAPReservedArea(MI_U8 *pMMAPReserverAreaName)
{
    struct MMA_BootArgs_Config *pstConfig;
    int *ps32Num;
    MI_S32 s32Ret = MI_ERR_SYS_UNEXIST;
    int i;

    if (!pMMAPReserverAreaName)
        return MI_ERR_SYS_NULL_PTR;

    ps32Num = symbol_get(mstar_driver_boot_mmap_reserved_buffer_num);
    pstConfig = (struct MMA_BootArgs_Config *)symbol_get(mmap_reserved_config);
    for (i = 0; ps32Num && pstConfig && i < *ps32Num; i++)
    {
        phys_addr_t start;

        if (strcmp(pstConfig[i].name, (char *)pMMAPReserverAreaName))
            continue;
        start = xchg(&pstConfig[i].reserved_start, 0);
        if (start)
            free_reserved_area(__va(start), __va(start + pstConfig[i].size), 0, (char *)pMMAPReserverAreaName);
        s32Ret = MI_SUCCESS;
        break;
    }
    if (pstConfig)
        symbol_put(mmap_reserved_config);
    if (ps32Num)
        symbol_put(mstar_driver_boot_mmap_reserved_buffer_num);
    return s32Ret;
}

MI_S32 MI_SYS_IMPL_MmaAlloc(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr)
{
    MI_SYS_BufferAllocation_t *tmp;
    MI_SYS_BufConf_t pstBufConfig;

    if (!u32blkSize)
    {
        DBG_ERR(6165, "size 0\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(6166, !phyAddr);
    memset(&pstBufConfig, 0, sizeof(pstBufConfig));
    pstBufConfig.eBufType = E_MI_SYS_BUFDATA_RAW;
    pstBufConfig.stRawCfg.u32Size = u32blkSize;

    tmp = mi_sys_alloc_from_mma_allocators((char *)u8MMAHeapName, (char *)u8BufName, &pstBufConfig);
    DBG_INFO(6172, "\n");
    if (tmp)
    {
        MI_SYS_BUG_ON(6175, tmp->stBufInfo.eBufType != E_MI_SYS_BUFDATA_RAW);
        MI_SYS_BUG_ON(6176, CamOsAtomicRead(&tmp->ref_cnt) != 0);
        *phyAddr = tmp->stBufInfo.stRawData.phyAddr;
        return MI_SUCCESS;
    }
    else
    {
        DBG_ERR(6183, "fail\n");
        return MI_ERR_SYS_NOMEM;
    }
}

MI_S32 MI_SYS_IMPL_MmaAlloc_Timeout(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_U32 u32TimeMs)
{
    MI_S32 ret = MI_SUCCESS;
    MI_U32 min = 9000;
    MI_U32 max = 10000;
    MI_U32 cnt = u32TimeMs / 10000;

    if (u32TimeMs % 10000)
        cnt++;

    while (cnt--)
    {
        ret = MI_SYS_IMPL_MmaAlloc(u8MMAHeapName, u8BufName, u32blkSize, phyAddr);
        if (ret == MI_SUCCESS)
            break;
        usleep_range(min, max);
    }

    return ret;
}

MI_S32 MI_SYS_IMPL_MmaFree(MI_PHY phyAddr)
{
    MI_SYS_BufferAllocation_t *tmp;

    tmp = mi_sys_mma_find_allocation_by_pa(phyAddr);
    if (tmp) {
        if (CamOsAtomicRead(&tmp->ref_cnt) != 0)
        {
            DBG_ERR(6224, "phyAddr=0x%llx is a buffer in use\n", phyAddr);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        MI_SYS_BUG_ON(6225, tmp->ops.OnRelease == NULL);
        tmp->ops.OnRelease(tmp);
    } else {
        DBG_ERR(6232, "find_allocation_by_pa fail phyAddr=0x%llx\n", phyAddr);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

void MI_SYS_IMPL_MmaSetOwner(MI_PHY phyAddr, void *pOwner)
{
    MI_SYS_BufferAllocation_t *pstAllocation = mi_sys_mma_find_allocation_by_pa(phyAddr);

    if (pstAllocation)
        mi_sys_mma_set_owner(pstAllocation, pOwner);
}

/* the owner goes: its blocks are freed or stay without an owner */
void MI_SYS_IMPL_MmaReleaseOwner(void *pOwner, MI_BOOL bFree)
{
    MI_SYS_BufferAllocation_t *pstAllocation;

    while ((pstAllocation = mi_sys_mma_disown(pOwner)))
    {
        if (bFree && CamOsAtomicRead(&pstAllocation->ref_cnt) == 0)
            pstAllocation->ops.OnRelease(pstAllocation);
    }
}

void _MI_SYS_IMPL_ChnInnerBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData)
{
}

MI_SYS_BufInfo_t *MI_SYS_IMPL_InnerAllocBufFromVbPool(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32blkSize, MI_PHY *phyAddr)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_ModDev_t *pstModDevCh;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_BufferAllocation_t *pBufAllocation;
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_BufConf_t pstBufConfig;

    MI_SYS_BUG_ON(6252, !u32blkSize);
    pstBufConfig.eBufType = E_MI_SYS_BUFDATA_RAW;
    pstBufConfig.stRawCfg.u32Size = u32blkSize;
    DBG_INFO(6256, "u32ChnId:%d, u32DevChnNum:%d, u32blkSize:0x%0x\n", u32ChnId, pstModDev->u32DevChnNum, u32blkSize);
    MI_SYS_BUG_ON(6257, u32ChnId >= pstModDev->u32DevChnNum);

    MI_SYS_BUG_ON(6259, !pstModDev);
    MI_SYS_BUG_ON(6260, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    pstModDevCh = pstDevChn->pstModDev;
    MI_SYS_BUG_ON(7195, !pstDevChn);
    MI_SYS_BUG_ON(6265, !pstModDevCh);

    pBufAllocation = mi_sys_alloc_from_allocator_collection(&pstModDevCh->stAllocatorCollection, &pstBufConfig);
    if (!pBufAllocation)
    {
        pBufAllocation = mi_sys_alloc_from_allocator_collection(&g_stGlobalVBPOOLAllocatorCollection, &pstBufConfig);
        if (!pBufAllocation)
        {
            DBG_WRN(6275, "Can't Find VBPOOL Buf Allocation Error\n");
            return NULL;
        }
    }
    pstBufRef = mi_sys_create_bufref(pBufAllocation, &pstBufConfig, _MI_SYS_IMPL_ChnInnerBufRefRelFunc, pstDevChn, pstDevChn->u32ChannelId);
    if (!pstBufRef)
    {
        pBufAllocation->ops.OnRelease(pBufAllocation);
        DBG_ERR(6283, "Create VBPOOL BufRef Faild\n");
        return NULL;
    }
    MI_SYS_BUG_ON(6287, CamOsAtomicRead(&pstBufRef->pstBufAllocation->ref_cnt) !=1);
    *phyAddr = pstBufRef->bufinfo.stRawData.phyAddr;

    return &pstBufRef->bufinfo;
}

MI_S32 MI_SYS_IMPL_FreeInnerVbPool(MI_SYS_BufInfo_t *stBufInfo)
{
    MI_SYS_BufRef_t *pstBufRef = CAM_OS_CONTAINER_OF(stBufInfo, MI_SYS_BufRef_t, bufinfo);

    DBG_INFO(6304, "MI_SYS_IMPL_FreeInnerVbPool pstBufAllocation:%p\n", pstBufRef->pstBufAllocation);

    MI_SYS_BUG_ON(6306, !pstBufRef);
    MI_SYS_BUG_ON(6307, pstBufRef->onRelCB != _MI_SYS_IMPL_ChnInnerBufRefRelFunc);
    MI_SYS_BUG_ON(6308, CamOsAtomicRead(&pstBufRef->pstBufAllocation->ref_cnt) !=1);

    mi_sys_release_bufref(pstBufRef);

    return MI_SUCCESS;
}

void *MI_SYS_IMPL_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache)
{
    MI_SYS_BufferAllocation_t *tmp;

    tmp = mi_sys_mma_find_allocation_by_pa(u64PhyAddr);
    if (!tmp || !tmp->bMmuAddr || (u64PhyAddr >= MI_SYS_IMI_PHY_ADDR_START && strcmp(mi_sys_GetPlatformName(), "I2M")))
    {
        u32Size = ALIGN(u32Size, 0x1000);
        if (bCache)
            return ioremap_cached(mi_sys_Miu2Cpu_BusAddr(u64PhyAddr), u32Size);
        else
            return ioremap_nocache(mi_sys_Miu2Cpu_BusAddr(u64PhyAddr), u32Size);
    }
    else
    {
        MI_SYS_MmuMmapKernerVirAddrHashMap_t *pstKerVir;
        unsigned long addr;

        pstKerVir = CamOsMemAlloc(sizeof(MI_SYS_MmuMmapKernerVirAddrHashMap_t));
        if (!pstKerVir)
        {
            DBG_ERR(6335, "kmalloc pstKerVir fail\n");
            return NULL;
        }
        addr = (unsigned long)tmp->ops.vmap_kern(tmp);
        pstKerVir->pData = tmp;
        pstKerVir->u32KerVirAddr = addr;
        CamOsTsemDown(&g_mi_sys_mmu_mma_heap_ker_vir_hash_semalock);
        CAM_OS_HASH_ADD(g_mi_sys_mmu_mma_heap_ker_vir_hash, &pstKerVir->hentry, addr);
        CamOsTsemUp(&g_mi_sys_mmu_mma_heap_ker_vir_hash_semalock);
        return (void *)addr;
    }
}

void MI_SYS_IMPL_UnVmap(void *pVirtAddr)
{
    MI_SYS_MmuMmapKernerVirAddrHashMap_t *pstKerVir;
    MI_SYS_BufferAllocation_t *tmp;

    CamOsTsemDown(&g_mi_sys_mmu_mma_heap_ker_vir_hash_semalock);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_mmu_mma_heap_ker_vir_hash, pstKerVir, hentry, (unsigned long)pVirtAddr)
    {
        if (pstKerVir->u32KerVirAddr == (unsigned long)pVirtAddr)
        {
            tmp = pstKerVir->pData;
            BUG_ON(!tmp);
            CAM_OS_HASH_DEL(&pstKerVir->hentry);
            CamOsTsemUp(&g_mi_sys_mmu_mma_heap_ker_vir_hash_semalock);
            tmp->ops.vunmap_kern(tmp);
            CamOsMemRelease(pstKerVir);
            return;
        }
    }
    CamOsTsemUp(&g_mi_sys_mmu_mma_heap_ker_vir_hash_semalock);
    iounmap(pVirtAddr);
}

MI_S32 MI_SYS_IMPL_IsMmuMma(MI_BOOL *pbMmuMma)
{
    *pbMmuMma = g_mmu_mma_enable;
    return MI_SUCCESS;
}

MI_S32 mi_sys_vbpool_allocator_proc_dump_attr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    return MI_SUCCESS;
}

MI_S32 mi_sys_vbpool_allocator_proc_exec_cmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private)
{
    return MI_ERR_SYS_NOT_SUPPORT;
}

static inline MI_BOOL _MI_SYS_IMPL_IsInputPortInInputTask(MI_SYS_InputPort_t *pstInputPort, mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON(6695, !pstInputPort || pstInputPort->u32MagicNumber!=__MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstDevPass = pstInputPort->pstDevPass;
    MI_SYS_BUG_ON(6697, !pstDevPass || pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);
    pstModDev = pstDevPass->pstModDev;
    MI_SYS_BUG_ON(6699, !pstModDev || pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);

    if (pstInputTask->stInputTaskInfo.pastInputPortBufInfo[pstInputPort->u32PortId]
        && pstInputTask->pstChnPass == pstInputPort->pstChnPass)
        return TRUE;
    return FALSE;
}

void MI_SYS_IMPL_FlushInputPortTasks(MI_SYS_InputPort_t *pstNextInputPort, const char *caller)
{
    MI_S64 s64BegTime = mi_sys_get_boot_time_in_ns();
    MI_S64 s64CurTime;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_ChnPass_t *pstChnPass;

    MI_SYS_BUG_ON(6715, !pstNextInputPort || pstNextInputPort->u32MagicNumber!=__MI_SYS_INPUTPORT_MAGIC_NUM__);

    pstChnPass = pstNextInputPort->pstChnPass;
    MI_SYS_BUG_ON(6718, !pstChnPass || pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__);

    pstDevPass = pstChnPass->pstDevPass;
    MI_SYS_BUG_ON(6721, !pstDevPass || pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(6722, pstDevPass != pstNextInputPort->pstDevPass);

    MI_SYS_IMPL_EnsureInputPortFifoEmpty(pstDevPass, pstNextInputPort, FALSE);

    while (1) {
        CamOsTsemDown(&pstDevPass->input_task_semlock);
        if (!CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist)) {
            mi_sys_InternalChnInputTaskInfo_t *pstCurInputTask;

            CAM_OS_LIST_FOR_EACH_ENTRY(pstCurInputTask, &pstDevPass->input_working_tasklist, list_in_work_queue) {
                if (_MI_SYS_IMPL_IsInputPortInInputTask(pstNextInputPort, pstCurInputTask)) {
                    CamOsTsemUp(&pstDevPass->input_task_semlock);
                    goto AGAIN;
                }
            }
        }
        CamOsTsemUp(&pstDevPass->input_task_semlock);
        return;

AGAIN:
        CamOsMsSleep(10);
        s64CurTime = mi_sys_get_boot_time_in_ns();
        if (s64CurTime - s64BegTime > 1000000000) {
            DBG_ERR(6757, "[waiting channnel taskdone not finished in one seconds[caller:%s].\n"
                      "module id[%u] dev id[%u] pass id[%u] channel id[%d] port id[%u]! workingTask[%u] rewindTask[%u]\n",
                      caller, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                      pstChnPass->pstDevPass->s32PassId, pstChnPass->pstDevChn->u32ChannelId,
                      pstNextInputPort->u32PortId, MI_SYS_IMPL_GetWorkingInputTaskCnt(pstNextInputPort),
                      MI_SYS_IMPL_GetLazzyRewindInputTaskCnt(pstNextInputPort));
            s64BegTime = s64CurTime;
        }
    }
}

static inline MI_BOOL _MI_SYS_IMPL_IsOutputPortInOutputTask(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON(6768, !pstOutputPort || pstOutputPort->u32MagicNumber!=__MI_SYS_OUTPORT_MAGIC_NUM__);
    pstDevPass = pstOutputPort->pstDevPass;
    MI_SYS_BUG_ON(6770, !pstDevPass || pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);
    pstModDev = pstDevPass->pstModDev;
    MI_SYS_BUG_ON(6772, !pstModDev || pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);

    if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstOutputPort->u32PortId]
        && pstOutputTask->pstChnPass == pstOutputPort->pstChnPass)
        return TRUE;
    return FALSE;
}

void MI_SYS_IMPL_FlushOutputPortTasks(MI_SYS_OutputPort_t *pstOutputPort, const char *caller)
{
    MI_S64 s64BegTime = mi_sys_get_boot_time_in_ns();
    MI_SYS_DevPass_t *pstDevPass = pstOutputPort->pstDevPass;

    while (1)
    {
        mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask;
        MI_BOOL bBusy = FALSE;

        CamOsTsemDown(&pstDevPass->output_task_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstOutputTask, &pstDevPass->output_working_tasklist, list_in_work_queue)
            bBusy |= _MI_SYS_IMPL_IsOutputPortInOutputTask(pstOutputPort, pstOutputTask);
        CamOsTsemUp(&pstDevPass->output_task_semlock);
        if (!bBusy)
            return;

        CamOsMsSleep(10);
        if (mi_sys_get_boot_time_in_ns() - s64BegTime > 1000000000)
        {
            DBG_ERR(6806, "tasks not finished in one second, caller %s, module %d dev %d pass %d channel %d port %d\n", caller,
                    pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId,
                    pstOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstOutputPort->u32PortId);
            s64BegTime = mi_sys_get_boot_time_in_ns();
        }
    }
}

MI_S32 MI_SYS_IMPL_ConfDevPubPools(MI_ModuleId_e eModule, MI_U32 u32DevId, MI_VB_PoolListConf_t stPoolListConf)
{
    return MI_ERR_SYS_NOT_SUPPORT;
}

MI_S32 MI_SYS_IMPL_RelDevPubPools(MI_ModuleId_e eModule, MI_U32 u32DevId)
{
    return MI_ERR_SYS_NOT_SUPPORT;
}

MI_S32 MI_SYS_IMPL_ConfGloPubPools(MI_VB_PoolListConf_t stPoolListConf)
{
    return MI_ERR_SYS_NOT_SUPPORT;
}

MI_S32 MI_SYS_IMPL_RelGloPubPools(void)
{
    return MI_ERR_SYS_NOT_SUPPORT;
}

MI_S32 MI_SYS_IMPL_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_OutputPort_t *pstOutputPort;

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    pstOutputPort->bPortEnable = TRUE;
    pstOutputPort->u64UsrGetFifoBufQueueAddCnt = 0;
    pstOutputPort->u64UsrGetFifoBufQueueDiscardCnt = 0;

    MI_SYS_IMPL_ResetOutputPortFRC(pstOutputPort);

    DBG_INFO(7004, "eModuleId:%d, u32DevId:%d, u32ChnId:%d, s32PassId:%d u32PortId:%d pstOutputPort[0x%p]\n",
               pstModDev->eModuleId, pstModDev->u32DevId, u32ChnId, s32PassId, u32PortId, pstOutputPort);

    return MI_SUCCESS;
}

static void _MI_SYS_IMPL_EmptyOutputPort(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_BufRef_t *pstBufRef;

    while ((pstBufRef = mi_sys_remove_from_queue_tail(&pstOutputPort->stUsrGetFifoBufQueue)))
        mi_sys_release_bufref(pstBufRef);
    pstOutputPort->u64UsrGetFifoBufQueueAddCnt = 0;
    pstOutputPort->u64UsrGetFifoBufQueueDiscardCnt = 0;

    while ((pstBufRef = mi_sys_remove_from_queue_tail(&pstOutputPort->stDrvBkRefFifoQueue)))
        mi_sys_release_bufref(pstBufRef);
}

static MI_BOOL _MI_SYS_IMPL_CloseOutputPort(MI_SYS_OutputPort_t *pstOutputPort)
{
    if (!pstOutputPort->bPortEnable)
        return FALSE;

    CamOsTsemDown(&pstOutputPort->stPortStateSemlock);
    pstOutputPort->bPortEnable = FALSE;
    CamOsTsemUp(&pstOutputPort->stPortStateSemlock);

    _MI_SYS_IMPL_EmptyOutputPort(pstOutputPort);
    return TRUE;
}

MI_S32 MI_SYS_IMPL_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    _MI_SYS_IMPL_CloseOutputPort(_MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId));
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_BlockingDisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_S32 s32TimeOutMs)
{
    MI_SYS_OutputPort_t *pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    MI_BOOL bWasOpen = _MI_SYS_IMPL_CloseOutputPort(pstOutputPort);

    if (wait_event_timeout(pstOutputPort->stBufClearWait, !CamOsAtomicRead(&pstOutputPort->pipeBufCnt),
                           msecs_to_jiffies(s32TimeOutMs < 0 ? 100 : s32TimeOutMs)))
    {
        /* what the driver finished while the port closed went into the queues */
        _MI_SYS_IMPL_EmptyOutputPort(pstOutputPort);
        return MI_SUCCESS;
    }

    DBG_WRN(7030, "eModuleId:%d, u32DevId:%d, u32ChnId:%d, u32PortId:%d: the driver keeps %d buffers\n",
            pstOutputPort->pstDevPass->pstModDev->eModuleId, pstOutputPort->pstDevPass->pstModDev->u32DevId, u32ChnId, u32PortId,
            CamOsAtomicRead(&pstOutputPort->pipeBufCnt));
    if (bWasOpen)
        pstOutputPort->bPortEnable = TRUE;
    return E_MI_ERR_BUSY;
}

MI_S32 MI_SYS_IMPL_SetOutputPortBufForceAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL bForceAlloc)
{
    _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, -1, u32PortId)->bForceAlloc = bForceAlloc;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetCusFrcChangedCallback(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, mi_sys_OnCusFrcChanged pfnOnCusFrcChanged)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(7060, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(7061, s32PassId < 0 || s32PassId >= pstModDev->u32DevPassNum);
    pstModDev->astDevPass[s32PassId].pfnOnCusFrcChanged = pfnOnCusFrcChanged;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(7046, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(7047, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
    MI_SYS_BUG_ON(7048, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(7049, u32PortId >= pstModDev->u32DevOutputPortNum);

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    if (pstBufExtraConf->u16BufHAlignment == 0 || pstBufExtraConf->u16BufVAlignment == 0
        || pstBufExtraConf->u16BufChromaAlignment == 0) {
        DBG_ERR(7056, "H alignment %d, V alignment %d, Chroma alignment %d can not equal to 0\n",
                  pstBufExtraConf->u16BufHAlignment, pstBufExtraConf->u16BufVAlignment,
                  pstBufExtraConf->u16BufChromaAlignment);
        _mi_sys_mergeBufExtraRequirement(&pstOutputPort->stOutputBufExtraRequirements, pstBufExtraConf);
        pstOutputPort->stOutputBufExtraRequirements.bClearPadding = !!pstBufExtraConf->bClearPadding;
    } else {
        pstOutputPort->stOutputBufExtraRequirements.u16BufHAlignment = pstBufExtraConf->u16BufHAlignment;
        pstOutputPort->stOutputBufExtraRequirements.u16BufVAlignment = pstBufExtraConf->u16BufVAlignment;
        pstOutputPort->stOutputBufExtraRequirements.bClearPadding = pstBufExtraConf->bClearPadding;
        pstOutputPort->stOutputBufExtraRequirements.u16BufChromaAlignment = pstBufExtraConf->u16BufChromaAlignment;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(7076, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(7077, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
    MI_SYS_BUG_ON(7078, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(7079, s32PassId >= pstModDev->u32DevPassNum);
    MI_SYS_BUG_ON(7080, u32PortId >= pstModDev->u32DevOutputPortNum);

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    pstOutputPort->bClearWholeBuf = bClear;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortUserFIFOBlockMode(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL mode)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(7095, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(7096, pstModDev->u32DevChnNum>MI_SYS_MAX_DEV_CHN_CNT);
    MI_SYS_BUG_ON(7097, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(7098, u32PortId >= pstModDev->u32DevOutputPortNum);
    MI_SYS_BUG_ON(7099, mode != FALSE && mode != TRUE);
    MI_SYS_BUG_ON(7100, pstModDev->u32DevPassNum < 1);

    pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[pstModDev->u32DevPassNum - 1].pstOutputPorts[u32PortId];
    MI_SYS_BUG_ON(7103, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    pstOutputPort->bUserFIFOBlockMode = mode;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(7115, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(7116, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
    MI_SYS_BUG_ON(7117, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(7118, s32PassId >= pstModDev->u32DevPassNum);
    MI_SYS_BUG_ON(7119, u32PortId >= pstModDev->u32DevInputPortNum);

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    _mi_sys_mergeBufExtraRequirement(&pstInputPort->stInputBufExtraConf, pstBufExtraConf);
    pstInputPort->stInputBufExtraConf.bClearPadding = !!pstBufExtraConf->bClearPadding;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(7134, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(7135, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
    MI_SYS_BUG_ON(7136, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(7137, s32PassId >= pstModDev->u32DevPassNum);
    MI_SYS_BUG_ON(7138, u32PortId >= pstModDev->u32DevInputPortNum);

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    pstInputPort->bClearWholeBuf = bClear;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    pstInputPort->bPortEnable = TRUE;

    MI_SYS_IMPL_ResetInputPortFRC(pstInputPort);

    DBG_INFO(7168, "eModuleId:%d, u32DevId:%d, u32ChnId:%d, s32PassId:%d u32PortId:%d pstInputPort[0x%p]\n",
               pstModDev->eModuleId, pstModDev->u32DevId, u32ChnId, s32PassId, u32PortId, pstInputPort);
    DBG_EXIT_OK(7170);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 u64SidebandMsg)
{
    MI_SYS_InputPort_t *pstInputPort;

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    pstInputPort->u64SidebandMsg = u64SidebandMsg;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_BufRef_t *pstBufTmp;
    MI_SYS_InputPort_t *pstInputPort;

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    if (pstInputPort->bPortEnable) {
        CamOsTsemDown(&pstInputPort->stPortStateSemlock);
        pstInputPort->bPortEnable = FALSE;
        CamOsTsemUp(&pstInputPort->stPortStateSemlock);
        pstInputPort->u32LastStaticDelayTotalMS = 0;
        pstInputPort->u32LastStaticDelayTotalCnt = 0;
        pstInputPort->u32StaticDelayAccmMS = 0;
        pstInputPort->u32StaticDelayAccmCnt = 0;

        CamOsTsemDown(&pstInputPort->pstDevPass->new_pulse_fifo_inputqueque_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->pstDevPass->new_pulse_fifo_inputqueue, list_in_pass) {
            if (pstBufRef->pCBData == pstInputPort) {
                CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
                mi_sys_release_bufref(pstBufRef);
            }
        }
        CamOsTsemUp(&pstInputPort->pstDevPass->new_pulse_fifo_inputqueque_semlock);

        CamOsTsemDown(&pstInputPort->pstDevPass->next_todo_pulse_inputqueque_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->pstDevPass->next_todo_pulse_inputqueue, list_in_pass) {
            if (pstBufRef->pCBData == pstInputPort) {
                CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
                mi_sys_release_bufref(pstBufRef);
            }
        }
        CamOsTsemUp(&pstInputPort->pstDevPass->next_todo_pulse_inputqueque_semlock);

        CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->cur_working_input_queue, list_in_port) {
            CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
            CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
            mi_sys_release_bufref(pstBufRef);
        }

        CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_BlockingDisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_S32 s32TimeOutMs)
{
    MI_SYS_InputPort_t *pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    MI_BOOL bWasOpen = pstInputPort->bPortEnable;

    MI_SYS_IMPL_DisableInputPort(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    if (wait_event_timeout(pstInputPort->stBufClearWait, _MI_SYS_IMPL_InputPortIsClear(pstInputPort),
                           msecs_to_jiffies(s32TimeOutMs < 0 ? 100 : s32TimeOutMs)))
        return MI_SUCCESS;

    DBG_WRN(7240, "eModuleId:%d, u32DevId:%d, u32ChnId:%d, u32PortId:%d: the driver keeps %d bound and %d injected buffers\n",
            pstInputPort->pstDevPass->pstModDev->eModuleId, pstInputPort->pstDevPass->pstModDev->u32DevId, u32ChnId, u32PortId,
            CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt), CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt));
    if (bWasOpen)
        pstInputPort->bPortEnable = TRUE;
    return E_MI_ERR_BUSY;
}

MI_S32 MI_SYS_IMPL_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId)
{
    MI_S32 s32Ret;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ModDev_t *pstModDev;
    MI_S32 s32PassId;
    MI_U32 u32PortId;
    MI_SYS_ChnPass_t *pstPassCur;

    pstDevChn = _MI_SYS_IMPL_GetChannelByIdInfo(miSysDrvHandle, u32ChnId);
    pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(7249, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(7250, pstModDev->u32DevPassNum < 1);
    s32Ret = MI_SYS_IMPL_BindAllInnerPasses(pstModDev, u32ChnId);
    MI_SYS_BUG_ON(7252, s32Ret != MI_SUCCESS);
    for (s32PassId = 0; s32PassId < pstModDev->u32DevPassNum; s32PassId++) {
        pstPassCur = &pstDevChn->astChnPass[s32PassId];
        if (s32PassId < pstModDev->u32DevPassNum - 1) {
            if (pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindOutputPort) {
                u32PortId = pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindOutputPort(pstModDev, u32ChnId,
                                                                                               s32PassId, pstModDev->pUsrData);
                MI_SYS_BUG_ON(7261, u32PortId >=pstPassCur->pstDevPass->u32OutputPortNum);
            } else {
                u32PortId = 0;
            }
            MI_SYS_IMPL_EnableOutputPort(pstModDev, u32ChnId, s32PassId, u32PortId);
        }
        if (s32PassId > 0) {
            if (pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindInputPort) {
                u32PortId = pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindInputPort(pstModDev, u32ChnId,
                                                                                              s32PassId, pstModDev->pUsrData);
                MI_SYS_BUG_ON(7274, u32PortId >=pstPassCur->pstDevPass->u32InputPortNum);
            } else {
                u32PortId = 0;
            }
            MI_SYS_IMPL_EnableInputPort(pstModDev, u32ChnId, s32PassId, u32PortId);
        }
    }

    pstDevChn->bChnEnable = TRUE;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_DevChn_t *pstDevChn;
    MI_S32 s32PassId;
    MI_U32 u32PortId;
    MI_SYS_ChnPass_t *pstPassCur;

    pstDevChn = _MI_SYS_IMPL_GetChannelByIdInfo(miSysDrvHandle, u32ChnId);
    pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(7300, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(7301, pstModDev->u32DevPassNum < 1);
    if (pstDevChn->bChnEnable) {
        for (s32PassId = pstModDev->u32DevPassNum - 1; s32PassId >= 0; s32PassId--) {
            pstPassCur = &pstDevChn->astChnPass[s32PassId];
            if (s32PassId < pstModDev->u32DevPassNum - 1) {
                if (pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindOutputPort) {
                    u32PortId = pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindOutputPort(pstModDev, u32ChnId,
                                                                                                   s32PassId, pstModDev->pUsrData);
                    MI_SYS_BUG_ON(7313, u32PortId >=pstPassCur->pstDevPass->u32OutputPortNum);
                } else {
                    u32PortId = 0;
                }
                MI_SYS_IMPL_DisableOutputPort(pstModDev, u32ChnId, s32PassId, u32PortId);
            }
            if (s32PassId > 0) {
                if (pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindInputPort) {
                    u32PortId = pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindInputPort(pstModDev, u32ChnId,
                                                                                                  s32PassId, pstModDev->pUsrData);
                    MI_SYS_BUG_ON(7326, u32PortId >=pstPassCur->pstDevPass->u32InputPortNum);
                } else {
                    u32PortId = 0;
                }
                MI_SYS_IMPL_DisableInputPort(pstModDev, u32ChnId, s32PassId, u32PortId);
            }
        }
        pstDevChn->bChnEnable = FALSE;

        MI_SYS_IMPL_UnBindAllInnerPasses(pstModDev, u32ChnId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32InputportId, mi_sys_Allocator_t *pstUserAllocator)
{
    MI_SYS_InputPort_t *pstInputPort;

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32InputportId);

    if (pstUserAllocator)
        pstUserAllocator->ops->OnRef(pstUserAllocator);

    if (pstInputPort->pstCusBufAllocator)
        pstInputPort->pstCusBufAllocator->ops->OnUnref(pstInputPort->pstCusBufAllocator);

    pstInputPort->pstCusBufAllocator = pstUserAllocator;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32OutputportId, mi_sys_Allocator_t *pstUserAllocator)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevChn_t *pstDevChn;

    MI_SYS_BUG_ON(7368, !pstModDev);
    MI_SYS_BUG_ON(7369, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    MI_SYS_BUG_ON(7371, u32ChnId >=pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(7372, u32OutputportId >=pstModDev->u32DevOutputPortNum);

    pstDevChn = &pstModDev->astDevChn[u32ChnId];

    MI_SYS_BUG_ON(7376, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);

    pstOutputPort = &pstDevChn->astChnPass[pstModDev->u32DevPassNum - 1].pstOutputPorts[u32OutputportId];
    MI_SYS_BUG_ON(7379, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    if (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList)) {
        DBG_ERR(7385, "has BindPeerInputPort, do not allowed set UserAllocator again!!\n");
        return MI_ERR_SYS_FAILED;
    }

    if (pstUserAllocator)
        pstUserAllocator->ops->OnRef(pstUserAllocator);

    if (pstOutputPort->pstCusBufAllocator)
        pstOutputPort->pstCusBufAllocator->ops->OnUnref(pstOutputPort->pstCusBufAllocator);

    pstOutputPort->pstCusBufAllocator = pstUserAllocator;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetPeerOutputPortCusAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32InputportId, mi_sys_Allocator_t *pstUserAllocator)
{
    MI_SYS_OutputPort_t *pstPeerOutputPort;
    MI_SYS_InputPort_t *pstInputPort;

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32InputportId);

    pstPeerOutputPort = pstInputPort->pstBindPeerOutputPort;

    if (pstPeerOutputPort) {
        MI_SYS_BUG_ON(7412, CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));

        MI_SYS_BUG_ON(7414, pstPeerOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        _MI_SYS_IMPL_CheckInputOutputBindCoherence(pstInputPort, pstPeerOutputPort);

        if (pstUserAllocator)
            pstUserAllocator->ops->OnRef(pstUserAllocator);

        if (pstPeerOutputPort->pstCusBufAllocator)
            pstPeerOutputPort->pstCusBufAllocator->ops->OnUnref(pstPeerOutputPort->pstCusBufAllocator);

        pstPeerOutputPort->pstCusBufAllocator = pstUserAllocator;

        return MI_SUCCESS;
    }

    MI_SYS_BUG_ON(7429, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_S32 MI_SYS_IMPL_MemsetPa(MI_PHY pa, MI_U32 u32Val, MI_U32 u32Lenth)
{
    int ret;
    MSYS_DMA_FILL stFillConfig;

    if (!pa || !u32Lenth)
    {
        DBG_ERR(7440, "address 0x%llx length 0x%x\n", pa, u32Lenth);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    memset(&stFillConfig, 0, sizeof(stFillConfig));
    stFillConfig.phyaddr = pa;
    stFillConfig.length = u32Lenth;
    stFillConfig.pattern = u32Val;

    ret = msys_dma_fill(&stFillConfig);
    if (ret) {
        DBG_ERR(7450, "Fail!");
        return MI_ERR_SYS_FAILED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_MemcpyPa(MI_PHY paDst, MI_PHY paSrc, MI_U32 u32Lenth)
{
    int ret;
    MSYS_DMA_COPY stCopyConfig;

    if (!paDst || !paSrc || !u32Lenth)
    {
        DBG_ERR(7462, "to 0x%llx from 0x%llx length 0x%x\n", paDst, paSrc, u32Lenth);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    stCopyConfig.phyaddr_dst = paDst;
    stCopyConfig.phyaddr_src = paSrc;
    stCopyConfig.length = u32Lenth;

    if (Chip_Get_Revision() == 1 && g_mmu_mma_enable)
        MDrv_MMU_AddClientId(0x0C);
    ret = msys_dma_copy(&stCopyConfig);
    if (Chip_Get_Revision() == 1 && g_mmu_mma_enable)
        MDrv_MMU_RemoveClientId(0x0C);
    if (ret) {
        DBG_ERR(7484, "Fail!");
        return MI_ERR_SYS_FAILED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_BufFillPa(MI_SYS_FrameData_t *pstBuf, MI_U32 u32Val, MI_SYS_WindowRect_t *pstRect)
{
    MI_U8 u8UsedBufCnt = 0;
    MI_U8 i = 0;
    MI_U32 u32DstWidthDataBytes[3] = {0};
    MI_U32 u32DstWidthOffsetBytes[3] = {0};
    MI_U32 u32DstWriteHeight[3];
    MI_U16 u16WGap = 0;
    MI_U16 u16HGap = 0;
    MI_U16 u16WidthAlign = 0;
    MI_U16 u16XposAlign = 0;
    MI_U32 au32Val[3] = {0};
    MI_U32 au32Y[3] = {0};
    MI_PHY phyTmpBuf = 0;
    MSYS_DMA_BLIT stBlitConfig;
    MSYS_DMA_FILL stFillConfig;
    int ret;

    MI_SYS_BUG_ON(7512, !pstBuf);
    MI_SYS_BUG_ON(7513, !pstRect);
    if (pstRect->u16X >= pstBuf->u16Width || pstRect->u16Y >= pstBuf->u16Height)
        return MI_SUCCESS;

    u16HGap = pstBuf->u16Height - pstRect->u16Y;
    au32Y[0] = au32Y[1] = au32Y[2] = pstRect->u16Y;
    switch (pstBuf->ePixelFormat) {
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        DBG_WRN(7526, "E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 not support yet!\n");
        break;
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420: {
        MI_U8 y, u, v;

        y = (u32Val >> 8) & 0xFF;
        u = (u32Val >> 16) & 0xFF;
        v = u32Val & 0xFF;
        au32Val[0] = (y << 24) | (y << 8) | (y << 16) | y;
        au32Val[1] = (v << 24) | (u << 16) | (v << 8) | u;
        u16WGap = pstBuf->u16Width - pstRect->u16X;

        u32DstWidthDataBytes[0] = min(pstRect->u16Width, u16WGap);
        u32DstWidthOffsetBytes[0] = pstRect->u16X;
        u32DstWriteHeight[0] = min(u16HGap, pstRect->u16Height);

        u32DstWidthDataBytes[1] = min(pstRect->u16Width, u16WGap);
        u32DstWidthOffsetBytes[1] = pstRect->u16X;
        u32DstWriteHeight[1] = min(u16HGap, pstRect->u16Height) / 2;
        au32Y[1] = pstRect->u16Y / 2;
        u8UsedBufCnt = 2;
        break;
    }
    case E_MI_SYS_PIXEL_FRAME_RGB888:
    case E_MI_SYS_PIXEL_FRAME_BGR888:
        au32Val[0] = u32Val;
        u16WGap = pstBuf->u16Width - pstRect->u16X;
        u32DstWidthDataBytes[0] = min(pstRect->u16Width, u16WGap) * 3;
        u32DstWidthOffsetBytes[0] = pstRect->u16X * 3;
        u32DstWriteHeight[0] = min(pstRect->u16Height, u16HGap);
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        au32Val[0] = u32Val;
        u16WGap = pstBuf->u16Width - pstRect->u16X;
        u32DstWidthDataBytes[0] = min(pstRect->u16Width, u16WGap) * 4;
        u32DstWidthOffsetBytes[0] = pstRect->u16X * 4;
        u32DstWriteHeight[0] = min(pstRect->u16Height, u16HGap);
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
    case E_MI_SYS_PIXEL_FRAME_RGB565:
    case E_MI_SYS_PIXEL_FRAME_ARGB1555:
    case E_MI_SYS_PIXEL_FRAME_ARGB4444:
        au32Val[0] = u32Val;
        u16WGap = pstBuf->u16Width - pstRect->u16X;
        u32DstWidthDataBytes[0] = min(pstRect->u16Width, u16WGap) * 2;
        u32DstWidthOffsetBytes[0] = pstRect->u16X * 2;
        u32DstWriteHeight[0] = min(pstRect->u16Height, u16HGap);
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_I2:
        u16WidthAlign = (pstBuf->u16Width + 3) / 4 * 4;
        u16XposAlign = pstRect->u16X & ~0x3;
        u16WGap = u16WidthAlign - u16XposAlign;
        au32Val[0] = u32Val;
        u32DstWidthDataBytes[0] = min(u16WGap, pstRect->u16Width) >> 2;
        u32DstWidthOffsetBytes[0] = pstRect->u16X >> 2;
        u32DstWriteHeight[0] = min(pstRect->u16Height, u16HGap);
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_I4:
        u16WidthAlign = (pstBuf->u16Width + 1) / 2 * 2;
        u16XposAlign = pstRect->u16X & ~0x1;
        u16WGap = u16WidthAlign - u16XposAlign;
        au32Val[0] = u32Val;
        u32DstWidthDataBytes[0] = min(u16WGap, pstRect->u16Width) >> 1;
        u32DstWidthOffsetBytes[0] = pstRect->u16X >> 1;
        u32DstWriteHeight[0] = min(pstRect->u16Height, u16HGap);
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_I8:
        u16WGap = pstBuf->u16Width - pstRect->u16X;
        au32Val[0] = u32Val;
        u32DstWidthDataBytes[0] = min(pstRect->u16Width, u16WGap);
        u32DstWidthOffsetBytes[0] = pstRect->u16X;
        u32DstWriteHeight[0] = min(pstRect->u16Height, u16HGap);
        u8UsedBufCnt = 1;
        break;
    default:
        DBG_ERR(7626, "Not support this format!\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    memset(&stBlitConfig, 0, sizeof(stBlitConfig));
    memset(&stFillConfig, 0, sizeof(stFillConfig));

    for (i = 0; i < u8UsedBufCnt; i++) {
        if (!pstBuf->phyAddr[i] || !pstBuf->u32Stride[i])
        {
            DBG_ERR(7661, "plane %d has no address or stride\n", i);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }

        stBlitConfig.phyaddr_dst = pstBuf->phyAddr[i] + au32Y[i] * pstBuf->u32Stride[i] + u32DstWidthOffsetBytes[i];
        stBlitConfig.lineofst_dst = pstBuf->u32Stride[i];
        stBlitConfig.width_dst = u32DstWidthDataBytes[i];
        stBlitConfig.width_src = u32DstWidthDataBytes[i];
        stBlitConfig.lineofst_src = u32DstWidthDataBytes[i];
        stBlitConfig.length = u32DstWriteHeight[i] * u32DstWidthDataBytes[i];
        if (stBlitConfig.lineofst_dst == stBlitConfig.width_dst) {
            stFillConfig.phyaddr = stBlitConfig.phyaddr_dst;
            stFillConfig.length = stBlitConfig.length;
            stFillConfig.pattern = au32Val[i];
            ret = msys_dma_fill(&stFillConfig);
            if (ret) {
                DBG_ERR(7678, "Fail!");
                return MI_ERR_SYS_FAILED;
            }
        } else {
            if (MI_SYS_IMPL_MmaAlloc(NULL, (MI_U8 *)"SYS DMA", stBlitConfig.length, &phyTmpBuf) != MI_SUCCESS) {
                DBG_ERR(7687, "No buf!\n");
                return MI_ERR_SYS_NOBUF;
            }
            stBlitConfig.phyaddr_src = phyTmpBuf;
            stFillConfig.phyaddr = phyTmpBuf;
            stFillConfig.length = stBlitConfig.length;
            stFillConfig.pattern = au32Val[i];
            ret = msys_dma_fill(&stFillConfig);
            if (ret) {
                DBG_ERR(7696, "Fail!");
                MI_SYS_IMPL_MmaFree(phyTmpBuf);
                return MI_ERR_SYS_FAILED;
            }
            ret = msys_dma_blit(&stBlitConfig);
            if (ret) {
                DBG_ERR(7704, "Fail!");
                MI_SYS_IMPL_MmaFree(phyTmpBuf);
                return MI_ERR_SYS_FAILED;
            }
            MI_SYS_IMPL_MmaFree(phyTmpBuf);
        }
    }

    return MI_SUCCESS;
}

/* bits of one pixel, 0: no bayer format that can be copied */
static MI_U32 _MI_SYS_IMPL_GetBayerBits(MI_SYS_PixelFormat_e ePixelFormat)
{
    static const MI_U8 au8Bits[E_MI_SYS_DATA_PRECISION_MAX] = {8, 10, 12, 14, 16};
    MI_U32 u32Idx = ePixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE;

    if (u32Idx >= E_MI_SYS_DATA_PRECISION_MAX * E_MI_SYS_PIXEL_BAYERID_MAX
        || u32Idx % E_MI_SYS_PIXEL_BAYERID_MAX > E_MI_SYS_PIXEL_BAYERID_GB)
        return 0;
    return au8Bits[u32Idx / E_MI_SYS_PIXEL_BAYERID_MAX];
}

MI_S32 MI_SYS_IMPL_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect, MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect)
{
    MSYS_DMA_BLIT stBlitConfig;
    MSYS_DMA_COPY stCopyConfig;
    MI_U8 u8UsedBufCnt = 0;
    MI_U8 i = 0;
    MI_U32 u32DstWidthDataBytes[3];
    MI_U32 u32DstWidthOffsetBytes[3];
    MI_U32 u32SrcWidthDataBytes[3];
    MI_U32 u32SrcWidthOffsetBytes[3];
    MI_U32 u32Height[3];
    MI_U32 u32SrcY[3];
    MI_U32 u32DstY[3];
    MI_U32 u32BayerBits;
    MI_U16 u16SrcWGap = 0;
    MI_U16 u16SrcHGap = 0;
    MI_U16 u16DstWGap = 0;
    MI_U16 u16DstHGap = 0;

    MI_SYS_BUG_ON(7739, !pstDstBuf);
    MI_SYS_BUG_ON(7740, !pstDstRect);
    MI_SYS_BUG_ON(7741, !pstSrcBuf);
    MI_SYS_BUG_ON(7742, !pstSrcRect);

    if (pstDstBuf->u16Width <= pstDstRect->u16X || pstDstBuf->u16Height <= pstDstRect->u16Y
        || pstSrcBuf->u16Width <= pstSrcRect->u16X || pstSrcBuf->u16Height <= pstSrcRect->u16Y)
        return MI_SUCCESS;

    u16DstWGap = pstDstBuf->u16Width - pstDstRect->u16X;
    u16DstHGap = pstDstBuf->u16Height - pstDstRect->u16Y;
    u16SrcWGap = pstSrcBuf->u16Width - pstSrcRect->u16X;
    u16SrcHGap = pstSrcBuf->u16Height - pstSrcRect->u16Y;

    u32Height[0] = min(min(u16DstHGap, pstDstRect->u16Height), min(u16SrcHGap, pstSrcRect->u16Height));
    u32SrcY[0] = pstSrcRect->u16Y;
    u32DstY[0] = pstDstRect->u16Y;

    u32BayerBits = _MI_SYS_IMPL_GetBayerBits(pstDstBuf->ePixelFormat);
    if (u32BayerBits)
    {
        if (pstSrcBuf->eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
        {
            DBG_ERR(7930, "Not support compressed bayer data!\n");
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        /* four pixels always fill whole bytes */
        u32DstWidthDataBytes[0] = (min(u16DstWGap, pstDstRect->u16Width) & ~3) * u32BayerBits / 8;
        u32DstWidthOffsetBytes[0] = (pstDstRect->u16X & ~3) * u32BayerBits / 8;
        u32SrcWidthDataBytes[0] = (min(u16SrcWGap, pstSrcRect->u16Width) & ~3) * u32BayerBits / 8;
        u32SrcWidthOffsetBytes[0] = (pstSrcRect->u16X & ~3) * u32BayerBits / 8;
        u8UsedBufCnt = 1;
    }
    else switch (pstDstBuf->ePixelFormat) {
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        u32DstWidthDataBytes[0] = u32DstWidthDataBytes[1] = min(u16DstWGap, pstDstRect->u16Width);
        u32DstWidthOffsetBytes[0] = u32DstWidthOffsetBytes[1] = pstDstRect->u16X;
        u32SrcWidthDataBytes[0] = u32SrcWidthDataBytes[1] = min(u16SrcWGap, pstSrcRect->u16Width);
        u32SrcWidthOffsetBytes[0] = u32SrcWidthOffsetBytes[1] = pstSrcRect->u16X;
        u32Height[1] = u32Height[0];
        u32SrcY[1] = u32SrcY[0];
        u32DstY[1] = u32DstY[0];
        if (pstDstBuf->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            u32Height[1] /= 2;
            u32SrcY[1] /= 2;
            u32DstY[1] /= 2;
        }
        u8UsedBufCnt = 2;
        break;
    case E_MI_SYS_PIXEL_FRAME_RGB888:
    case E_MI_SYS_PIXEL_FRAME_BGR888:
        u32DstWidthDataBytes[0] = min(u16DstWGap, pstDstRect->u16Width) * 3;
        u32DstWidthOffsetBytes[0] = pstDstRect->u16X * 3;
        u32SrcWidthDataBytes[0] = min(u16SrcWGap, pstSrcRect->u16Width) * 3;
        u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X * 3;
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        u32DstWidthDataBytes[0] = min(u16DstWGap, pstDstRect->u16Width) * 4;
        u32DstWidthOffsetBytes[0] = pstDstRect->u16X * 4;
        u32SrcWidthDataBytes[0] = min(u16SrcWGap, pstSrcRect->u16Width) * 4;
        u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X * 4;
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
    case E_MI_SYS_PIXEL_FRAME_RGB565:
    case E_MI_SYS_PIXEL_FRAME_ARGB1555:
    case E_MI_SYS_PIXEL_FRAME_ARGB4444:
        u32DstWidthDataBytes[0] = min(u16DstWGap, pstDstRect->u16Width) * 2;
        u32DstWidthOffsetBytes[0] = pstDstRect->u16X * 2;
        u32SrcWidthDataBytes[0] = min(u16SrcWGap, pstSrcRect->u16Width) * 2;
        u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X * 2;
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_I2:
        u32DstWidthDataBytes[0] = ((MI_U32)min(u16DstWGap, pstDstRect->u16Width) + 3) / 4;
        u32DstWidthOffsetBytes[0] = pstDstRect->u16X / 4;
        u32SrcWidthDataBytes[0] = ((MI_U32)min(u16SrcWGap, pstSrcRect->u16Width) + 3) / 4;
        u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X / 4;
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_I4:
        u32DstWidthDataBytes[0] = ((MI_U32)min(u16DstWGap, pstDstRect->u16Width) + 1) / 2;
        u32DstWidthOffsetBytes[0] = pstDstRect->u16X / 2;
        u32SrcWidthDataBytes[0] = ((MI_U32)min(u16SrcWGap, pstSrcRect->u16Width) + 1) / 2;
        u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X / 2;
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_I8:
        u32DstWidthDataBytes[0] = min(u16DstWGap, pstDstRect->u16Width);
        u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
        u32SrcWidthDataBytes[0] = min(u16SrcWGap, pstSrcRect->u16Width);
        u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
        u8UsedBufCnt = 1;
        break;
    default:
        DBG_ERR(7822, "Not support this format!\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    memset(&stBlitConfig, 0, sizeof(stBlitConfig));
    memset(&stCopyConfig, 0, sizeof(stCopyConfig));

    for (i = 0; i < u8UsedBufCnt; i++) {
        if (!pstDstBuf->phyAddr[i] || !pstDstBuf->u32Stride[i] || !pstSrcBuf->phyAddr[i] || !pstSrcBuf->u32Stride[i])
        {
            DBG_ERR(7863, "plane %d has no address or stride\n", i);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }

        stBlitConfig.phyaddr_src = pstSrcBuf->phyAddr[i] + u32SrcWidthOffsetBytes[i] + pstSrcBuf->u32Stride[i] * u32SrcY[i];
        stBlitConfig.phyaddr_dst = pstDstBuf->phyAddr[i] + u32DstWidthOffsetBytes[i] + pstDstBuf->u32Stride[i] * u32DstY[i];
        stBlitConfig.lineofst_src = pstSrcBuf->u32Stride[i];
        stBlitConfig.lineofst_dst = pstDstBuf->u32Stride[i];
        stBlitConfig.width_src = stBlitConfig.width_dst =
            min(u32DstWidthDataBytes[i], u32SrcWidthDataBytes[i]);
        stBlitConfig.length = stBlitConfig.width_src * u32Height[i];
        DBG_INFO(7873, "Src bytes %d src offset %d dst bytes %d dst offset %d\n", u32SrcWidthDataBytes[i],
                   u32SrcWidthOffsetBytes[i], u32DstWidthDataBytes[i], u32DstWidthOffsetBytes[i]);
        DBG_INFO(7876, "phy src %llx phy dst %llx lineoffset_src %d lineoffsetdst %d wid_src %d wid_dst %d size %d\n",
                   stBlitConfig.phyaddr_src, stBlitConfig.phyaddr_dst, stBlitConfig.lineofst_src, stBlitConfig.lineofst_dst,
                   stBlitConfig.width_src, stBlitConfig.width_dst, stBlitConfig.length);

        if (!stBlitConfig.length)
        {
            DBG_ERR(7877, "nothing to copy\n");
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }

        if (pstSrcBuf->u32Stride[i] == u32SrcWidthDataBytes[i] && pstDstBuf->u32Stride[i] == u32DstWidthDataBytes[i]
            && u32SrcWidthDataBytes[i] == u32DstWidthDataBytes[i]) {
            stCopyConfig.phyaddr_src = stBlitConfig.phyaddr_src;
            stCopyConfig.phyaddr_dst = stBlitConfig.phyaddr_dst;
            stCopyConfig.length = stBlitConfig.length;
            DBG_INFO(7887, "BDMA Copy Src 0x%llx Dst 0x%llx length 0x%x\n", stCopyConfig.phyaddr_src,
                     stCopyConfig.phyaddr_dst, stCopyConfig.length);
            if (msys_dma_copy(&stCopyConfig)) {
                DBG_ERR(7891, "Fail!");
                return MI_ERR_SYS_FAILED;
            }
        } else {
            if (msys_dma_blit(&stBlitConfig)) {
                DBG_ERR(7901, "Fail!");
                return MI_ERR_SYS_FAILED;
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_Read_Uuid(MI_U64 *u64Uuid)
{
    int ret;

    ret = msys_read_uuid(u64Uuid);
    if (ret) {
        DBG_ERR(7920, "Fail!");
        return MI_ERR_SYS_FAILED;
    }

    return MI_SUCCESS;
}

mi_sys_Allocator_t *MI_SYS_IMPL_SysmemAllocatorGet(void)
{
    return NULL;
}

MI_S32 MI_SYS_IMPL_Set_VDEC_VBPool_Flag(MI_U32 VdecVbPoolFlag)
{
    u32VdecVbPoolFlag = VdecVbPoolFlag;

    return MI_SUCCESS;
}

MI_U32 MI_SYS_IMPL_Get_VDEC_VBPool_Flag(void)
{
    return u32VdecVbPoolFlag;
}

static MI_COMMON_PollFlag_e _MI_SYS_IMPL_PollFdState(MI_COMMON_PollFile_t *c)
{
    MI_COMMON_PollFlag_e ePollFlag = E_MI_COMMON_POLL_NOT_READY;
    MI_SYS_OutputPort_t *pstOutputPort = c ? c->private : NULL;

    if (pstOutputPort && pstOutputPort->pstPollFile) {
        CamOsTsemDown(&pstOutputPort->stPollSemlock);
        if (pstOutputPort->pstPollFile) {
            if (pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count)
                ePollFlag = E_MI_COMMON_FRAME_READY_FOR_READ;
        }
        CamOsTsemUp(&pstOutputPort->stPollSemlock);
    }
    return ePollFlag;
}

static void _MI_SYS_IMPL_ReleaseFd(MI_COMMON_PollFile_t *c)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON(8104, !c);
    pstOutputPort = c->private;
    if (pstOutputPort) {
        CamOsTsemDown(&pstOutputPort->stPollSemlock);
        if (pstOutputPort->pstPollFile)
            pstOutputPort->pstPollFile = NULL;
        CamOsTsemUp(&pstOutputPort->stPollSemlock);
    }
}

static MI_S32 _MI_SYS_IMPL_GetPollData(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON(8121, !pPrivate);
    MI_SYS_BUG_ON(8122, !pstChnPort);

    DBG_INFO(8128, "eModId:%d, u32DevId:%d, u32ChnId:%d, u32PortId:%d\n", pstChnPort->eModId, pstChnPort->u32DevId,
               pstChnPort->u32ChnId, pstChnPort->u32PortId);

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstChnPort);
    if (!pstOutputPort)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    CamOsTsemDown(&pstOutputPort->stPollSemlock);
    if (MI_COMMON_CreatePoll(&pstOutputPort->pstPollFile, _MI_SYS_IMPL_PollFdState, _MI_SYS_IMPL_ReleaseFd) != MI_SUCCESS)
    {
        CamOsTsemUp(&pstOutputPort->stPollSemlock);
        return MI_ERR_SYS_NOMEM;
    }
    pstOutputPort->pstPollFile->private = pstOutputPort;
    *pPrivate = pstOutputPort->pstPollFile;
    CamOsTsemUp(&pstOutputPort->stPollSemlock);

    DBG_INFO(8147, "pstPollFile:%p\n", pstOutputPort->pstPollFile);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetPollData(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate)
{
    MI_S32 ret;

    down_read(&mi_sys_user_buf_rwsem);
    ret = _MI_SYS_IMPL_GetPollData(pstChnPort, pPrivate);
    up_read(&mi_sys_user_buf_rwsem);
    return ret;
}

MI_S32 MI_SYS_IMPL_PutPollData(MI_S32 s32Fd)
{
    struct file *pFile;
    MI_S32 ret;

    if (s32Fd < 0)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    pFile = fget(s32Fd);
    if (!pFile)
        return MI_ERR_SYS_FAILED;
    ret = MI_COMMON_PollPut(pFile);
    fput(pFile);

    return ret;
}

MI_PHY MI_SYS_IMPL_Cpu2Miu_BusAddr(MI_PHY cpu_addr)
{
    if (cpu_addr >= 0xFFFFFFFFULL)
    {
        return cpu_addr - 0xFFFFFFFFULL + 0xFFFFFFFFULL;
    }
    else if (cpu_addr >= 0xA0000000ULL)
    {
        cpu_addr = cpu_addr - 0xA0000000ULL + 0x80000000ULL;
    }
    else if (cpu_addr >= 0x20000000ULL)
    {
        cpu_addr = cpu_addr - 0x20000000ULL + 0x0ULL;
    }
    else
    {
        DBG_ERR(8203, "cpu_addr=0x%llx\n", cpu_addr);
        DBG_ERR(8204, "ARM_MIU2_BUS_BASE=0x%llx  ARM_MIU2_BASE_ADDR=0x%llx \n", 0xFFFFFFFFULL, 0xFFFFFFFFULL);
        DBG_ERR(8205, "ARM_MIU1_BUS_BASE=0x%llx  ARM_MIU1_BASE_ADDR=0x%llx   \n", 0xA0000000ULL, 0x80000000ULL);
        DBG_ERR(8206, "ARM_MIU0_BUS_BASE=0x%llx  ARM_MIU0_BASE_ADDR=0x%llx    \n", 0x20000000ULL, 0x0ULL);
        MI_SYS_BUG(8207);
    }

    return cpu_addr;
}

MI_PHY MI_SYS_IMPL_Miu2Cpu_BusAddr(MI_PHY miu_phy_addr)
{
    if (miu_phy_addr >= 0xFFFFFFFFULL)
        return miu_phy_addr;
    return miu_phy_addr + 0x20000000ULL;
}

MI_SYS_BufferAllocation_t *MI_SYS_IMPL_AllocMMALowLevelBufAllocation(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_SYS_BufConf_t *pstBufConfig)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(8238, !pstModDev);
    MI_SYS_BUG_ON(8239, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    MI_SYS_BUG_ON(8241, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(8242, !pstBufConfig);

    return mi_sys_alloc_from_mma_allocators(pstModDev->astDevChn[u32ChnId].pu8MMAHeapName, "AllocMMALowLevelBuf", pstBufConfig);
}

MI_U32 MI_SYS_IMPL_Gfx_Ops_Callback(mi_sys_ModuleDevGfxOps_t *ops)
{
    MI_SYS_BUG_ON(8249, !ops);
    down_write(&mi_sys_gfx_rwsem);
    memcpy(&mi_sys_gfx_ops, ops, sizeof(mi_sys_gfx_ops));
    mi_sys_gfx_opened = FALSE;
    up_write(&mi_sys_gfx_rwsem);
    return 0;
}

static inline void _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(MI_SYS_DevPass_t *pstDevPass, mi_sys_DevPassRTInfo_t *pstRTInfo, MI_BOOL bForceFlush)
{
    if (pstRTInfo->pCmdInf != pstDevPass->pstLastCmdQ || bForceFlush) {
        long unsigned int begJiffies = jiffies;
        struct mi_sys_CmdQ_s *pCmdInf;

        pCmdInf = pstRTInfo->pCmdInf;

        DBG_API(8265, " [thread:%d]  switch CMDQ from %p to %p for dev pass module id[%u] dev id[%u] pass id[%u] bForceFlush[%u]\n",
                   CamOsThreadGetID(), pstDevPass->pstLastCmdQ, pstRTInfo->pCmdInf, pstDevPass->pstModDev->eModuleId,
                   pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId, bForceFlush);

        pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;
        while (!CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist)
               || !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist)
               || !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist)) {
            MI_SYS_IMPL_DequeueInputOutputTasks(pstRTInfo, pstDevPass);
            MI_SYS_IMPL_FinishOutputTasks(pstRTInfo, pstDevPass, (MI_U32)-1);

            CamOsMsSleep(1);
            if (jiffies - begJiffies >= HZ) {
                DBG_ERR(8278, "abnormal (dev pass module id[%u] dev id[%u] pass id[%u]) flush input/output task queue more than 1 second!\n",
                          pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId);

                begJiffies = jiffies;
            }
        }

        pstRTInfo->pCmdInf = pCmdInf;

        MI_SYS_IMPL_PutCMDQ(pstDevPass->pstLastCmdQ);
        pstDevPass->pstLastCmdQ = MI_SYS_IMPL_DupCMDQ(pCmdInf);
    }
}

static inline MI_BOOL _MI_SYS_AddDevPassToLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t
                                        *pstChnPass, MI_U32 u32InferFrameNumber, MI_S64 s64TaskBufContentTimeStampInNS)
{
    MI_SYS_DevPass_t *pstDevPass = pstChnPass->pstDevPass;

    if (!CAM_OS_LIST_EMPTY(&pstDevPass->listhead_in_later_barrier_list)) {
        if (!_MI_SYS_IMPL_POS_IN_LIST(&pstDevPass->listhead_in_later_barrier_list, &pstRTInfo->list_of_later_barrier_devpass)) {
            DBG_ERR(8298, "Last logged in RT%p(%s), current RT%p(%s)\n", pstDevPass->pstLoggedRT,
                      pstDevPass->pstLoggedRT ? pstDevPass->pstLoggedRT->comm_name : "", pstRTInfo, pstRTInfo->comm_name);
            if (pstDevPass->pstLoggedRT)
                DBG_ERR(8301, "  Tracked by  RT%p %d\n", pstDevPass->pstLoggedRT,
                          _MI_SYS_IMPL_POS_IN_LIST(&pstDevPass->listhead_in_later_barrier_list, &pstDevPass->pstLoggedRT->list_of_later_barrier_devpass));
            MI_SYS_BUG(8303);
        }
        MI_SYS_BUG_ON(8305, !pstDevPass->pstLastNeedToBarrierChnPass);
        MI_SYS_PERF_STATIC_CALL(8307, pstChnPass, MI_SYS_CHNOPS_BARRIER_INPUTTASK, 2000000, "BarrierInputTask",
                                pstDevPass->stPassOpsInfo.BarrierInputTask(MI_SYS_IMPL_GetBarrierPhaseMHALCMDQ(pstRTInfo->pCmdInf), pstDevPass->pstLastNeedToBarrierChnPass->pstDevChn->u32ChannelId,
                                                                           pstDevPass->pstModDev->pUsrData));

        MI_SYS_BUG_ON(8309, !pstDevPass->pstLastNeedToBarrierChnPass || pstDevPass->pstLastNeedToBarrierChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);

        MI_SYS_InferGraph_RecAction(pstRTInfo, pstDevPass->pstLastNeedToBarrierChnPass, "BarrierInputTask",
                                    pstDevPass->u32LastBarrierInferFrameNumber,
                                    (mi_sys_get_boot_time_in_ns() - pstDevPass->s64LastTaskBufContentTimeStampInNS) / 1000);

        pstDevPass->pstLastNeedToBarrierChnPass = pstChnPass;
    } else {
        CAM_OS_LIST_ADD_TAIL(&pstDevPass->listhead_in_later_barrier_list, &pstRTInfo->list_of_later_barrier_devpass);

        pstDevPass->pstLastNeedToBarrierChnPass = pstChnPass;
        pstDevPass->pstLoggedRT = pstRTInfo;
    }
    pstDevPass->u32LastBarrierInferFrameNumber = u32InferFrameNumber;
    pstDevPass->s64LastTaskBufContentTimeStampInNS = s64TaskBufContentTimeStampInNS;

    return TRUE;
}

static inline void _MI_SYS_RemoveDevPassFromLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass)
{
    MI_SYS_DevPass_t *pstDevPass = pstChnPass->pstDevPass;

    if (!_MI_SYS_IMPL_POS_IN_LIST(&pstDevPass->listhead_in_later_barrier_list, &pstRTInfo->list_of_later_barrier_devpass)) {
        DBG_ERR(8332, "Last logged in RT%p(%s), current RT%p(%s)\n", pstDevPass->pstLoggedRT,
                  pstDevPass->pstLoggedRT ? pstDevPass->pstLoggedRT->comm_name : "", pstRTInfo, pstRTInfo->comm_name);
        if (pstDevPass->pstLoggedRT)
            DBG_ERR(8335, "  Tracked by  RT%p %d\n", pstDevPass->pstLoggedRT,
                      _MI_SYS_IMPL_POS_IN_LIST(&pstDevPass->listhead_in_later_barrier_list, &pstDevPass->pstLoggedRT->list_of_later_barrier_devpass));
        MI_SYS_BUG(8337);
    }
    MI_SYS_BUG_ON(8339, pstDevPass->pstLoggedRT != pstRTInfo || pstDevPass->pstLastNeedToBarrierChnPass!=pstChnPass);
    CAM_OS_LIST_DEL_INIT(&pstDevPass->listhead_in_later_barrier_list);
    pstDevPass->pstLastNeedToBarrierChnPass = NULL;
    pstDevPass->pstLoggedRT = NULL;
}

static inline MI_U16 _MI_SYS_IMPL_GetNextSWFence(mi_sys_DevPassRTInfo_t *pstRTInfo)
{
    if (pstRTInfo->pCmdInf)
        return MI_SYS_IMPL_CMDQ_GetNextSWFence(pstRTInfo->pCmdInf);

    return 0xFFFF;
}

static inline MI_BOOL _MI_SYS_IMPL_IsInputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo,
                                                       mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    if (pstRTInfo->pCmdInf != pstInputTask->pKickoffCmdInf) {
        MI_SYS_DevPass_t *pstDevPass;
        MI_SYS_ModDev_t *pstModDev;

        pstDevPass = pstInputTask->pstDevPass;
        MI_SYS_BUG_ON(8359, !pstDevPass || pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);
        pstModDev = pstDevPass->pstModDev;
        MI_SYS_BUG_ON(8361, !pstModDev || pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);
        DBG_ERR(8364, "[thread:%d] pstRTInfo:pCmdInf[0x%p] pstInputTask:pKickoffCmdInf[0x%p] mod[%u] dev[%u] pass[%u]\n",
                  CamOsThreadGetID(), pstRTInfo->pCmdInf, pstInputTask->pKickoffCmdInf,
                  pstModDev->eModuleId, pstModDev->u32DevId, pstDevPass->s32PassId);
        dump_stack();
    }
    MI_SYS_BUG_ON(8370, pstRTInfo->pCmdInf != pstInputTask->pKickoffCmdInf);
    if (!pstRTInfo->pCmdInf)
        return TRUE;

    return MI_SYS_IMPL_CMDQ_IsSWFenceDone(pstRTInfo->pCmdInf, pstInputTask->u16SWKickOffFence);
}

typedef struct stTimerMonitor_Info_s
{
    CamOsThread *pTask;
    CamOsTimer_t *pCurTimer;
    MI_SYS_DevPass_t *pstDevPass;
} stTimerMonitor_Info_t;

static inline MI_BOOL _MI_SYS_IMPL_IsOutputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo,
                                                        mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    if (pstRTInfo->pCmdInf != pstOutputTask->pKickoffCmdInf) {
        MI_SYS_DevPass_t *pstDevPass;
        MI_SYS_ModDev_t *pstModDev;

        pstDevPass = pstOutputTask->pstDevPass;
        MI_SYS_BUG_ON(8383, !pstDevPass || pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);
        pstModDev = pstDevPass->pstModDev;
        MI_SYS_BUG_ON(8385, !pstModDev || pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);
        DBG_ERR(8388, "[thread:%d] pstRTInfo:pCmdInf[0x%p] pstOutputTask:pKickoffCmdInf[0x%p] mod[%u] dev[%u] pass[%u]\n",
                  CamOsThreadGetID(), pstRTInfo->pCmdInf, pstOutputTask->pKickoffCmdInf,
                  pstModDev->eModuleId, pstModDev->u32DevId, pstDevPass->s32PassId);
        dump_stack();
    }
    MI_SYS_BUG_ON(8394, pstRTInfo->pCmdInf != pstOutputTask->pKickoffCmdInf);
    if (!pstRTInfo->pCmdInf)
        return TRUE;

    return MI_SYS_IMPL_CMDQ_IsSWFenceDone(pstRTInfo->pCmdInf, pstOutputTask->u16SWKickOffFence);
}

static inline MI_BOOL _MI_SYS_IMPL_InputTaskMayHang(mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_U32 u32InputTaskTimeOutHZ = pstInputTask->pstDevPass->stPassOpsInfo.u16InputTaskTimeoutMS ?
                                   msecs_to_jiffies(pstInputTask->pstDevPass->stPassOpsInfo.u16InputTaskTimeoutMS) :
                                   SSTAR_CONFIG_HZ * 2;

    return _mi_time_diff(pstInputTask->u32EqueueJiffies, jiffies) > u32InputTaskTimeOutHZ;
}

static inline MI_BOOL _MI_SYS_IMPL_OutputTaskMayHang(mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32OutputTaskTimeOutHZ = pstOutputTask->pstDevPass->stPassOpsInfo.u16OutputTaskTimeoutMS ?
                                    msecs_to_jiffies(pstOutputTask->pstDevPass->stPassOpsInfo.u16OutputTaskTimeoutMS) :
                                    SSTAR_CONFIG_HZ * 5;

    return _mi_time_diff(pstOutputTask->u32EqueueJiffies, jiffies) > u32OutputTaskTimeOutHZ;
}

void MI_IMPL_Notify_PulseBufReady(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    MI_U32 u32NewEnqueuedDMABasedBufPulseIndex = pstRTInfo->u32InferPulseIndex;

    if (u32NewEnqueuedDMABasedBufPulseIndex == (MI_U32)-1)
        DBG_WRN(8429, "Unknow error(invalid pulse index)(mod%d, dev%d, Pass%d, reject_cmdq%d)!!!!\n",
                  pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId,
                  pstDevPass->stPassOpsInfo.reject_cmdq);

    if (!pstRTInfo->pCmdInf)
        return;

    if (pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive) {
        if (pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr > 0x100200
            && pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr < 0x1A24FF) {
            MHAL_CMDQ_CmdqInterface_t *pMHALCmdInf = MI_SYS_IMPL_GetBarrierPhaseMHALCMDQ(pstRTInfo->pCmdInf);

            pMHALCmdInf->MHAL_CMDQ_WriteRegCmdqMask(pMHALCmdInf,
                                                    pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr,
                                                    0x926 + (pstDevPass->u32NextToDoQueueSequenceNumber & 0x3),
                                                    0xFFFF);
        } else {
            DBG_INFO(8446, "Synchronized inferenced Node(mod%d, dev%d, Pass%d, reject_cmdq%d)Use self CMDQ but no sync dummy reg!!!!\n",
                       pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId,
                       pstDevPass->stPassOpsInfo.reject_cmdq);
        }
    } else {
        DBG_WRN(8452, "Should not arrive here(bUseDevForceSelfThreadDrive=FALSE)(mod%d, dev%d, Pass%d, reject_cmdq%d)!!!!\n",
                  pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId,
                  pstDevPass->stPassOpsInfo.reject_cmdq);
    }
}

static mi_sys_TaskStatus_e _MI_SYS_KickOff_InputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass,
                                                     mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_S32 ret, i;
    MI_BOOL bNeedOutputBuf = FALSE;
    mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask = NULL;
    mi_sys_ChnTaskOutBufConfig_t stOutputTaskBufConfig;
    MI_U32 u32MaxValidOutputPortNum = 0;
    mi_sys_TaskStatus_e eTaskStatus;
    mi_sys_TaskPrepareRes_e eTaskPrepareRes;
    MI_U16 u16SWKickoffFence;

    CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
    _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(pstDevPass, pstRTInfo, FALSE);
    CamOsTsemUp(&mi_sys_global_devLastCmdqLock);

    if (!pstInputTask->pstChnPass->pstDevChn->bChnEnable)
        return E_MI_SYS_TASK_DROP;

    memset(&stOutputTaskBufConfig, 0, sizeof(stOutputTaskBufConfig));

    MI_SYS_PERF_STATIC_CALL(8502, pstInputTask->pstChnPass, MI_SYS_CHNOPS_PREPROCESS_INPUTTASK, 4000000, "OnPreProcessInputTask",
                            eTaskPrepareRes = pstDevPass->stPassOpsInfo.OnPreProcessInputTask(MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                                                              &pstInputTask->stInputTaskInfo,
                                                                                              &stOutputTaskBufConfig,
                                                                                              pstDevPass->pstModDev->pUsrData));


    if (eTaskPrepareRes != E_MI_SYS_TASK_PREPARE_SUCCESS) {
        if (_mi_time_diff(pstInputTask->pstChnPass->u32LastSuccessPreProcessInputTaskJiffies, jiffies)
            >= SSTAR_CONFIG_HZ) {
            DBG_API(8509, " [thread:%s]  module id[%u] dev id[%u] pass id[%u] [chn%d] failed to preprocessInputTask for more than 1 second!!!!\n",
                       pstRTInfo->comm_name, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                       pstInputTask->pstDevPass->s32PassId, pstInputTask->pstChnPass->pstDevChn->u32ChannelId);

            pstInputTask->pstChnPass->u32LastSuccessPreProcessInputTaskJiffies = jiffies;
        }
    } else {
        pstInputTask->pstChnPass->u32LastSuccessPreProcessInputTaskJiffies = jiffies;
    }

    switch (eTaskPrepareRes) {
    case E_MI_SYS_TASK_PREPARE_BUSY:
        return E_MI_SYS_TASK_RETRY_LATER;
    case E_MI_SYS_TASK_PREPARE_DROP:
        return E_MI_SYS_TASK_DROP;
    case E_MI_SYS_TASK_PREPARE_SUCCESS:
        break;
    default:
        MI_SYS_BUG(8526);
    }

    for (i = 0; i < pstDevPass->u32OutputPortNum; i++) {
        if (stOutputTaskBufConfig.bNeedAllocOutputBuf[i]) {
            bNeedOutputBuf = TRUE;
            u32MaxValidOutputPortNum = i + 1;
        }
    }

    if (bNeedOutputBuf) {
        pstOutputTask = CamOsMemCacheAlloc(&mi_sys_outputtaskinfo_cachep);
        if (!pstOutputTask) {
            DBG_ERR(8544, "Alloc mi_sys_innerChnOutputTaskInfo_t from slab Faild\n");
            goto process_input_task;
        }

        memset(pstOutputTask, 0, sizeof(*pstOutputTask));

        pstOutputTask->pstDevPass = pstDevPass;
        pstOutputTask->pstChnPass = pstInputTask->pstChnPass;
        pstOutputTask->stOutputTaskInfo.u32ChnId = pstInputTask->stInputTaskInfo.u32ChnId;
        pstOutputTask->stOutputTaskInfo.u32MaxValidOutputPortNum = u32MaxValidOutputPortNum;
        pstOutputTask->u32InferFrameNumber = pstInputTask->u32InferFrameNumber;
        pstOutputTask->s64TaskBufContentTimeStampInNS = pstInputTask->s64TaskBufContentTimeStampInNS;

        MI_SYS_BUG_ON(8557, pstOutputTask->stOutputTaskInfo.u32MaxValidOutputPortNum > pstOutputTask->pstChnPass->u32OutputPortNum);

        CAM_OS_INIT_LIST_HEAD(&pstOutputTask->list_in_work_queue);

        ret = _MI_SYS_IMPL_PrepareOutputTaskBuf(pstRTInfo, pstInputTask, pstOutputTask, &stOutputTaskBufConfig);
        if (ret != MI_SUCCESS) {
            if (_mi_time_diff(pstOutputTask->pstChnPass->u32LastOutputAllocFailedWarningJiffies, jiffies)
                >= SSTAR_CONFIG_HZ) {
                DBG_INFO(8568, " [thread:%s]  module id[%u] dev id[%u] pass id[%u] [chn%d] outbuf allocation failed more than one second!!!!\n",
                           pstRTInfo->comm_name, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                           pstOutputTask->pstDevPass->s32PassId, pstOutputTask->pstChnPass->pstDevChn->u32ChannelId);

                pstOutputTask->pstChnPass->u32LastOutputAllocFailedWarningJiffies = jiffies;
            }

            MI_SYS_IMPL_DropAndReleaseOutputTask(pstRTInfo, pstOutputTask);
            pstOutputTask = NULL;
        }
    }

process_input_task:
    u16SWKickoffFence = _MI_SYS_IMPL_GetNextSWFence(pstRTInfo);
    pstInputTask->u16SWKickOffFence = u16SWKickoffFence;
    pstInputTask->pKickoffCmdInf = pstRTInfo->pCmdInf;
    pstInputTask->stInputTaskInfo.u16TaskFence = u16SWKickoffFence;

    if (pstOutputTask) {
        pstOutputTask->u16SWKickOffFence = u16SWKickoffFence;
        pstOutputTask->pKickoffCmdInf = pstRTInfo->pCmdInf;
        pstOutputTask->stOutputTaskInfo.u16TaskFence = u16SWKickoffFence;

        if (pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0]
            && pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME) {
            for (i = 0; i < pstDevPass->u32OutputPortNum; i++) {
                if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]
                    && pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]->eBufType == E_MI_SYS_BUFDATA_FRAME)
                    memcpy(&pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]->stFrameData.stFrameIspInfo,
                           &pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0]->stFrameData.stFrameIspInfo,
                           sizeof(MI_SYS_FrameIspInfo_t));
            }
        }
        if (pstDevPass->stPassOpsInfo.OnPrepareOutputTaskMetaInfo)
            pstDevPass->stPassOpsInfo.OnPrepareOutputTaskMetaInfo(MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                                  &pstInputTask->stInputTaskInfo,
                                                                  &pstOutputTask->stOutputTaskInfo,
                                                                  pstDevPass->pstModDev->pUsrData);
        MI_SYS_Kickoff_RealTime_OutputTasks(pstRTInfo, pstOutputTask);
    }

    _MI_SYS_AddDevPassToLaterBarrierList(pstRTInfo, pstInputTask->pstChnPass, pstInputTask->u32InferFrameNumber,
                                         pstInputTask->s64TaskBufContentTimeStampInNS);

    MI_SYS_PERF_STATIC_CALL(8616, pstInputTask->pstChnPass, MI_SYS_CHNOPS_ENQUEUE_INPUTTASK, 4000000, "EnqueueInputTask",
                            eTaskStatus = pstDevPass->stPassOpsInfo.EnqueueInputTask(MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                                                     &pstInputTask->stInputTaskInfo,
                                                                                     pstOutputTask ? &pstOutputTask->stOutputTaskInfo : NULL,
                                                                                     pstDevPass->pstModDev->pUsrData));

    pstInputTask->u32EqueueJiffies = jiffies;
    pstInputTask->u32LastWarningJiffies = jiffies;
    if (pstOutputTask) {
        pstOutputTask->u32EqueueJiffies = jiffies;
        pstOutputTask->u32LastWarningJiffies = jiffies;
    }

    pstDevPass->last_inputbuf_process_tick = jiffies;
    if (eTaskStatus != E_MI_SYS_TASK_RETRY_LATER)
        CamOsTcondSignalAll(&pstDevPass->input_buf_monitor_waitqueue);

    switch (eTaskStatus) {
    case E_MI_SYS_TASK_RETRY_LATER:
    case E_MI_SYS_TASK_DROP:
        DBG_INFO(8636, "EnqueueInputTask() Faild in[%s] for eModuleId%d, DevId%d, PassId%d, ChnId%d\n",
                   pstRTInfo->comm_name, pstInputTask->pstChnPass->pstDevChn->pstModDev->eModuleId,
                   pstInputTask->pstDevPass->pstModDev->u32DevId, pstInputTask->pstDevPass->s32PassId,
                   pstInputTask->pstChnPass->pstDevChn->u32ChannelId);

        _MI_SYS_RemoveDevPassFromLaterBarrierList(pstRTInfo, pstInputTask->pstChnPass);
        if (pstOutputTask)
            MI_SYS_IMPL_DropAndReleaseOutputTask(pstRTInfo, pstOutputTask);
        break;
    case E_MI_SYS_TASK_DONE:
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstInputTask->pstChnPass, "EnqueueInputTask", pstInputTask->u32InferFrameNumber,
                                    (mi_sys_get_boot_time_in_ns() - pstInputTask->s64TaskBufContentTimeStampInNS) / 1000);
        _MI_SYS_RemoveDevPassFromLaterBarrierList(pstRTInfo, pstInputTask->pstChnPass);
        if (pstOutputTask) {
            MI_SYS_ChnPass_t *pstChnPass = pstOutputTask->pstChnPass;
            MI_U32 u32InferFrameNumber = pstOutputTask->u32InferFrameNumber;
            MI_S64 s64TaskBufContentTimeStampInNS = pstOutputTask->s64TaskBufContentTimeStampInNS;

            MI_SYS_Kickoff_DMABasedLowLatency_OutputTasks(pstRTInfo, pstOutputTask);

            MI_SYS_IMPL_FinishAndReleaseOutputTask(pstRTInfo, pstOutputTask);
            MI_SYS_InferGraph_RecAction(pstRTInfo, pstChnPass, "FinDMADispatch", u32InferFrameNumber,
                                        (mi_sys_get_boot_time_in_ns() - s64TaskBufContentTimeStampInNS) / 1000);
        }
        break;
    case E_MI_SYS_TASK_RUNING:
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstInputTask->pstChnPass, "EnqueueInputTask", pstInputTask->u32InferFrameNumber,
                                    (mi_sys_get_boot_time_in_ns() - pstInputTask->s64TaskBufContentTimeStampInNS) / 1000);
        if (pstOutputTask) {
            pstOutputTask->pstDevPass = pstDevPass;
            CAM_OS_LIST_ADD_TAIL(&pstOutputTask->list_in_work_queue, &pstRTInfo->stDMABasedLowLatencyOutputTaskPendingList);
        }
        break;
    default:
        MI_SYS_BUG(8667);
    }

    return eTaskStatus;
}

static inline mi_sys_InternalChnInputTaskInfo_t *_MI_SYS_IMPL_BuildChnInputTask(mi_sys_DevPassRTInfo_t *pstRTInfo,
                                        MI_SYS_DevPass_t *pstDevPass, MI_S64 s64LEKickoffTimeInNS, MI_U32 u32ChannelId,
                                        MI_U32 u32InferFrameNumber)
{
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask = NULL;
    MI_SYS_BufRef_t *pstBufRef;
    MI_U32 u32InputPortNum, index, u32DequeueBufCnt;
    MI_SYS_ModDev_t *pstDev;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;

    pstDev = pstDevPass->pstModDev;
    MI_SYS_BUG_ON(8690, !pstDev);
    MI_SYS_BUG_ON(8691, pstDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstInputTask = CamOsMemCacheAlloc(&mi_sys_inputtaskinfo_cachep);
    if (!pstInputTask) {
        DBG_ERR(8696, "%s, run out of memory\n", __FUNCTION__);
        return NULL;
    }
    memset(pstInputTask, 0, sizeof(mi_sys_InternalChnInputTaskInfo_t));

    if (pstDevPass->s32PassId == 0)
        u32InputPortNum = pstDev->u32DevInputPortNum;
    else
        u32InputPortNum = 1;

    MI_SYS_BUG_ON(8706, u32ChannelId >= pstDev->u32DevChnNum);
    MI_SYS_BUG_ON(8708, pstDevPass->s32PassId >= pstDev->u32DevPassNum);
    pstDevChn = &pstDev->astDevChn[u32ChannelId];
    pstChnPass = &pstDevChn->astChnPass[pstDevPass->s32PassId];

    pstInputTask->u64InputTaskPTS = (MI_U64)-1;
    pstInputTask->stInputTaskInfo.u32ChnId = u32ChannelId;
    CAM_OS_INIT_LIST_HEAD(&pstInputTask->list_in_work_queue);
    pstInputTask->pstChnPass = pstChnPass;
    pstInputTask->pstDevPass = pstDevPass;
    pstInputTask->stInputTaskInfo.u32ChnId = pstChnPass->pstDevChn->u32ChannelId;
    pstInputTask->u32InferFrameNumber = u32InferFrameNumber;

    u32DequeueBufCnt = 0;
    for (index = 0; index < u32InputPortNum; index++) {
        MI_SYS_InputPort_t *pstInputPort = &pstChnPass->pstInputPorts[index];

        if (CAM_OS_LIST_EMPTY(&pstInputPort->cur_working_input_queue))
            continue;

        pstBufRef = CAM_OS_LIST_FIRST_ENTRY(&pstInputPort->cur_working_input_queue, MI_SYS_BufRef_t, list_in_port);
        if (pstBufRef->uTimeStamp.s64FireTimeStampInNS > s64LEKickoffTimeInNS)
            continue;

        MI_SYS_BUG_ON(8729, FALSE == _MI_SYS_IMPL_POS_IN_LIST(&pstBufRef->list_in_pass, &pstDevPass->cur_working_input_queue));
        CAM_OS_LIST_DEL_INIT(&pstBufRef->list_in_port);
        CAM_OS_LIST_DEL_INIT(&pstBufRef->list_in_pass);
        u32DequeueBufCnt++;
        pstInputTask->stInputTaskInfo.u32MaxValidInputPortNum = index + 1;
        pstInputTask->stInputTaskInfo.pastInputPortBufInfo[index] = &pstBufRef->bufinfo;
        if (pstBufRef->bufinfo.u64Pts < pstInputTask->u64InputTaskPTS)
            pstInputTask->u64InputTaskPTS = pstBufRef->bufinfo.u64Pts;
        pstInputTask->s64TaskBufContentTimeStampInNS = pstBufRef->s64BufContentTimeStampInNS;
    }

    MI_SYS_BUG_ON(8742, u32DequeueBufCnt==0);
    return pstInputTask;
}

static inline MI_BOOL _MI_SYS_DEVCHN_HWRING(MI_SYS_DevPass_t *pstDevPass, MI_U32 u32ChannelId)
{
    MI_U32 i;
    MI_SYS_ChnPass_t *pstChnPass;

    MI_SYS_BUG_ON(8751, u32ChannelId >= pstDevPass->pstModDev->u32DevChnNum);
    pstChnPass = &pstDevPass->pstModDev->astDevChn[u32ChannelId].astChnPass[pstDevPass->s32PassId];
    MI_SYS_BUG_ON(8753, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(8754, pstChnPass->u32InputPortNum != pstDevPass->u32InputPortNum);

    for (i = 0; i < pstChnPass->u32InputPortNum; i++) {
        if (pstChnPass->pstInputPorts[i].pstBindPeerOutputPort
            && pstChnPass->pstInputPorts[i].stInferDAGInfo.eInferType == INFER_HWRING) {
            MI_SYS_BUG_ON(8762, pstChnPass->pstInputPorts[i].eBindType != E_MI_SYS_BIND_TYPE_HW_RING);
            return TRUE;
        }
    }
    return FALSE;
}

static inline MI_BOOL MI_IMPL_KickOff_DevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId, MI_U32 u32PendingInputTaskQuota, MI_BOOL bNeedToPreProcessInqueueTasks)
{
    MI_BOOL bFilterOutHWRingChn = TRUE;
    MI_BOOL bHasHWRingChn = FALSE;
    MI_BOOL bSuccessfulFlushTask = FALSE;
    unsigned long skipedChnMask[2];
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask, *pstInputTmpTask;
    MI_SYS_BufRef_t *pstFirstBufRef;
    MI_SYS_BufRef_t *pstTempBufRef;
    MI_S64 s64CurBootTimeInNS;

    s64CurBootTimeInNS = mi_sys_get_boot_time_in_ns();
    _MI_SYS_IMPL_DevChnPassPerf(pstDevPass, MI_SYS_DEVOPS_KICKOFF_INTERVAL,
                                s64CurBootTimeInNS - pstDevPass->s64LastKickoffTimeStamp);
    pstDevPass->s64LastKickoffTimeStamp = s64CurBootTimeInNS;

    if (u32TargetChannelId == (MI_U32)-1) {
        CAM_OS_BITMAP_CLEAR(skipedChnMask);
    } else {
        MI_SYS_BUG_ON(8801, u32TargetChannelId>=MI_SYS_MAX_DEV_CHN_CNT || u32TargetChannelId>=pstDevPass->pstModDev->u32DevChnNum);
        memset(skipedChnMask, 0xff, sizeof(skipedChnMask));
        CAM_OS_CLEAR_BIT(u32TargetChannelId, skipedChnMask);
    }

HWRING_AGAIN_PHASE:
    if (!CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue)) {
        mi_sys_TaskStatus_e eTaskStatus;

        s64CurBootTimeInNS = mi_sys_get_boot_time_in_ns();
        CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
AGAIN_INNER_LOOP:
        if (!u32PendingInputTaskQuota) {
            CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
            goto OUT;
        }

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFirstBufRef, pstTempBufRef, &pstDevPass->cur_working_input_queue, list_in_pass) {
            if (CAM_OS_TEST_BIT(pstFirstBufRef->u32ChannelId, skipedChnMask)) {
                MI_SYS_BUG_ON(8830, pstFirstBufRef->u32ChannelId>=pstDevPass->pstModDev->u32DevChnNum);
                continue;
            }
            if (bFilterOutHWRingChn && _MI_SYS_DEVCHN_HWRING(pstDevPass, pstFirstBufRef->u32ChannelId)) {
                bHasHWRingChn = TRUE;
                continue;
            }
            if (pstFirstBufRef->uTimeStamp.s64FireTimeStampInNS > s64CurBootTimeInNS)
                break;

            pstInputTask = _MI_SYS_IMPL_BuildChnInputTask(pstRTInfo, pstDevPass, s64CurBootTimeInNS,
                                                          pstFirstBufRef->u32ChannelId, pstFirstBufRef->u32InferFrameNumber);
            CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);

            if (bNeedToPreProcessInqueueTasks)
                MI_SYS_ProcessChnPassInqueueTasks(pstRTInfo, pstInputTask->pstChnPass);
            if (!pstInputTask)
                goto OUT;

            eTaskStatus = _MI_SYS_KickOff_InputTask(pstRTInfo, pstDevPass, pstInputTask);

            switch (eTaskStatus) {
            case E_MI_SYS_TASK_DONE:
            case E_MI_SYS_TASK_DROP:
                bSuccessfulFlushTask = TRUE;
                _MI_SYS_IMPL_FinishAndReleaseInputTask(pstInputTask);
                break;
            case E_MI_SYS_TASK_RETRY_LATER:
                CAM_OS_SET_BIT(pstInputTask->stInputTaskInfo.u32ChnId, skipedChnMask);
                CamOsTsemDown(&pstDevPass->lazzy_rewind_inputtask_semlock);
                CAM_OS_LIST_ADD_TAIL(&pstInputTask->list_in_work_queue, &pstDevPass->lazzy_rewind_inputtask_list);
                CamOsTsemUp(&pstDevPass->lazzy_rewind_inputtask_semlock);
                break;
            case E_MI_SYS_TASK_RUNING:
                bSuccessfulFlushTask = TRUE;
                u32PendingInputTaskQuota--;
                CAM_OS_SET_BIT(pstInputTask->stInputTaskInfo.u32ChnId, skipedChnMask);
                CamOsTsemDown(&pstDevPass->input_task_semlock);
                CAM_OS_LIST_ADD_TAIL(&pstInputTask->list_in_work_queue, &pstDevPass->input_working_tasklist);
                CamOsTsemUp(&pstDevPass->input_task_semlock);
                break;
            default:
                MI_SYS_BUG(8877);
            }

            CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
            goto AGAIN_INNER_LOOP;
        }

        CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
        if (bFilterOutHWRingChn && bHasHWRingChn) {
            MI_SYS_BUG_ON(8886, !pstDevPass->stInferDAGInfo.bHasHWRingInInput);
            bFilterOutHWRingChn = FALSE;
            goto HWRING_AGAIN_PHASE;
        }
    }

OUT:
    CamOsTsemDown(&pstDevPass->lazzy_rewind_inputtask_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstInputTmpTask, &pstDevPass->lazzy_rewind_inputtask_list, list_in_work_queue) {
        CAM_OS_LIST_DEL(&pstInputTask->list_in_work_queue);
        _MI_SYS_IMPL_RewindAndReleaseInputTask(pstInputTask);
    }
    CamOsTsemUp(&pstDevPass->lazzy_rewind_inputtask_semlock);

    return bSuccessfulFlushTask;
}

MI_BOOL MI_IMPL_KickOff_SyncInferenced_DevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId)
{
    if (pstDevPass->stInferDAGInfo.bFinalDelayInferenceNode) {
        if (pstRTInfo->bRenderDelayProcDevPassPhase != TRUE) {
            MI_SYS_BUG_ON(8912, pstRTInfo->pstDelayProcDevPass && pstRTInfo->pstDelayProcDevPass!=pstDevPass);
            pstRTInfo->pstDelayProcDevPass = pstDevPass;
            return TRUE;
        } else {
            MI_SYS_BUG_ON(8919, pstRTInfo->pstDelayProcDevPass != pstDevPass);
        }
    }

    MI_SYS_IMPL_ApplyNewFifoBufsToNextToDoQueue(pstDevPass, TRUE);
    if (pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive) {
        MI_IMPL_Notify_PulseBufReady(pstRTInfo, pstDevPass);
        return TRUE;
    }
    MI_SYS_IMPL_ApplyNextToDoPulseToCurWorkingQueue(pstRTInfo, pstDevPass, FALSE);
    return MI_IMPL_KickOff_DevPassInputBufs(pstRTInfo, pstDevPass, u32TargetChannelId, (MI_U32)-1, FALSE);
}

static inline void _MI_SYS_RescursivelyKickoffDMABasedSyncInferOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo)
{
    MI_SYS_DevPass_t *pstDevPass;

    while (!CAM_OS_LIST_EMPTY(&pstRTInfo->stDMABasedLowLatencyOutputTaskPendingList)) {
        mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask =
            CAM_OS_LIST_FIRST_ENTRY(&pstRTInfo->stDMABasedLowLatencyOutputTaskPendingList,
                                    mi_sys_InternalChnOutputTaskInfo_t, list_in_work_queue);

        CAM_OS_LIST_DEL(&pstOutputTask->list_in_work_queue);
        pstDevPass = pstOutputTask->pstDevPass;
        MI_SYS_Kickoff_DMABasedLowLatency_OutputTasks(pstRTInfo, pstOutputTask);
        CamOsTsemDown(&pstDevPass->output_task_semlock);
        CAM_OS_LIST_ADD_TAIL(&pstOutputTask->list_in_work_queue, &pstDevPass->output_working_tasklist);
        CamOsTsemUp(&pstDevPass->output_task_semlock);
    }
}

static inline void _MI_SYS_ProcessDelayTasks_n_KickOff(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstAsyncOutputTask)
{
    MI_SYS_DevPass_t *pstDevPass, *pstDevPassTmp;

    MI_SYS_BUG_ON(8958, pstRTInfo->bRenderDelayProcDevPassPhase);

    _MI_SYS_RescursivelyKickoffDMABasedSyncInferOutputTasks(pstRTInfo);

    if (pstRTInfo->pstDelayProcDevPass) {
        pstRTInfo->bRenderDelayProcDevPassPhase = TRUE;
        MI_IMPL_KickOff_SyncInferenced_DevPassInputBufs(pstRTInfo, pstRTInfo->pstDelayProcDevPass, (MI_U32)-1);
        pstRTInfo->pstDelayProcDevPass = NULL;
        pstRTInfo->bRenderDelayProcDevPassPhase = FALSE;
    }

    _MI_SYS_RescursivelyKickoffDMABasedSyncInferOutputTasks(pstRTInfo);

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevPass, pstDevPassTmp, &pstRTInfo->list_of_later_barrier_devpass, listhead_in_later_barrier_list) {
        MI_SYS_PERF_STATIC_CALL(8977, pstDevPass->pstLastNeedToBarrierChnPass, MI_SYS_CHNOPS_BARRIER_INPUTTASK,
                                       4000000, "BarrierInputTask",
                                       pstDevPass->stPassOpsInfo.BarrierInputTask(MI_SYS_IMPL_GetBarrierPhaseMHALCMDQ(pstRTInfo->pCmdInf), pstDevPass->pstLastNeedToBarrierChnPass->pstDevChn->u32ChannelId,
                                                                                  pstDevPass->pstModDev->pUsrData));
        MI_SYS_BUG_ON(8979, !pstDevPass->pstLastNeedToBarrierChnPass || pstDevPass->pstLastNeedToBarrierChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstDevPass->pstLastNeedToBarrierChnPass, "BarrierInputTask",
                                    pstDevPass->u32LastBarrierInferFrameNumber,
                                    (mi_sys_get_boot_time_in_ns() - pstDevPass->s64LastTaskBufContentTimeStampInNS) / 1000);
        pstDevPass->pstLastNeedToBarrierChnPass = NULL;
        CAM_OS_LIST_DEL_INIT(&pstDevPass->listhead_in_later_barrier_list);
    }

    if (pstAsyncOutputTask) {
        MI_SYS_BUG_ON(8990, pstAsyncOutputTask->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__ || !pstAsyncOutputTask->pstChnPass->pstDevPass->stPassOpsInfo.BarrierAsyncOutputTask);
        MI_SYS_PERF_STATIC_CALL(8993, pstAsyncOutputTask->pstChnPass, MI_SYS_CHNOPS_BARRIER_ASYNC_OUTPUTTASK,
                                       4000000, "BarrierAsyncOutputTask",
                                       pstAsyncOutputTask->pstDevPass->stPassOpsInfo.BarrierAsyncOutputTask(MI_SYS_IMPL_GetBarrierPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                                                                             pstAsyncOutputTask->pstChnPass->pstDevChn->u32ChannelId,
                                                                                                             pstAsyncOutputTask->pstDevPass->pstModDev->pUsrData));
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstAsyncOutputTask->pstChnPass, "BarrierAsyncOutputTask",
                                    pstAsyncOutputTask->u32InferFrameNumber,
                                    (mi_sys_get_boot_time_in_ns() - pstAsyncOutputTask->s64TaskBufContentTimeStampInNS) / 1000);
    }

    if (pstRTInfo->pCmdInf)
        MI_SYS_IMPL_KickOffCMDQ(pstRTInfo->pCmdInf);
}

MI_S32 MI_SYS_IMPL_EnqueueBufToInputPort(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_BufRef_t *pstBufRef, MI_SYS_InputPort_t *pstCurInputPort, MI_SYS_OutputPort_t *pstPearOutputPort, MI_BOOL bFromUsrInject)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_BufRef_t *pstNewBufRef;
    MI_SYS_DevPass_t *pstDevPass;
    MI_S64 s64CurBootTimeInNS;

    MI_SYS_BUG_ON(9014, !pstCurInputPort);

    /* held until the buffer is in the list: a port that closes finds it there */
    CamOsTsemDown(&pstCurInputPort->stPortStateSemlock);
    if (!_MI_SYS_IMPL_IsInputPortEnabled(pstCurInputPort)) {
        CamOsTsemUp(&pstCurInputPort->stPortStateSemlock);
        return ret;
    }

    pstDevPass = pstCurInputPort->pstDevPass;
    pstNewBufRef = mi_sys_dup_bufref(pstBufRef,
                                     bFromUsrInject ? _MI_SYS_IMPL_InputPortOnUserInjectBufRefRelFunc : _MI_SYS_IMPL_InputPortOnPipeInBufRefRelFunc,
                                     pstCurInputPort, pstCurInputPort->pstChnPass->pstDevChn->u32ChannelId);
    if (!pstNewBufRef) {
        CamOsTsemUp(&pstCurInputPort->stPortStateSemlock);
        return MI_ERR_SYS_NOMEM;
    }

    if (bFromUsrInject) {
        MI_SYS_BUG_ON(9027, pstPearOutputPort|| pstRTInfo);
        pstNewBufRef->u32EnqueueInferPulseIndex = (MI_U32)-1;
        CamOsAtomicIncReturn(&pstCurInputPort->usrInputPortBufQueueInjectBufCnt);
    } else {
        MI_SYS_BUG_ON(9034, !pstPearOutputPort||!pstRTInfo);
        if (pstDevPass->stInferDAGInfo.bFinalRenderRootFlag)
            pstNewBufRef->u32EnqueueInferPulseIndex = (MI_U32)-1;
        else
            pstNewBufRef->u32EnqueueInferPulseIndex = pstRTInfo->u32InferPulseIndex;
        CamOsAtomicIncReturn(&pstCurInputPort->usrInputPortBufQueuePipeInBufCnt);
    }

    s64CurBootTimeInNS = mi_sys_get_boot_time_in_ns();
    if (pstPearOutputPort)
    {
        MI_SYS_BUG_ON(9049, pstPearOutputPort &&(pstCurInputPort->pstBindPeerOutputPort != pstPearOutputPort));
        if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_SW_LOW_LATENCY)
            pstNewBufRef->uTimeStamp.s64FireTimeStampInNS = s64CurBootTimeInNS + pstCurInputPort->stBindParam.u32LowLatencyDelayMs * 1000000;
        else
            pstNewBufRef->uTimeStamp.s64FireTimeStampInNS = s64CurBootTimeInNS;
    }
    else
    {
        pstNewBufRef->uTimeStamp.s64FireTimeStampInNS = s64CurBootTimeInNS;
    }

    CamOsTsemDown(&pstDevPass->new_pulse_fifo_inputqueque_semlock);
    CAM_OS_LIST_ADD_TAIL(&pstNewBufRef->list_in_pass, &pstDevPass->new_pulse_fifo_inputqueue);
    pstDevPass->bNewInputEnqueueEvent = TRUE;
    CamOsTsemUp(&pstDevPass->new_pulse_fifo_inputqueque_semlock);
    CamOsTsemUp(&pstCurInputPort->stPortStateSemlock);
    if (pstDevPass->stInferDAGInfo.bFinalRenderRootFlag || pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE) {
        MI_SYS_IMPL_ApplyNewFifoBufsToNextToDoQueue(pstDevPass, FALSE);
        MI_SYS_IMPL_ApplyNextToDoPulseToCurWorkingQueue(pstRTInfo, pstDevPass, pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive);
    }

    return ret;
}

static void MI_SYS_IMPL_ApplyNewFifoBufsToNextToDoQueue(MI_SYS_DevPass_t *pstDevPass, MI_BOOL bDropLastPendingTasks)
{
    MI_SYS_BufRef_t *pstFirstBufRef, *pstTempBufRef;

    if (CAM_OS_LIST_EMPTY(&pstDevPass->new_pulse_fifo_inputqueue))
        return;

    CamOsTsemDown(&pstDevPass->new_pulse_fifo_inputqueque_semlock);
    CamOsTsemDown(&pstDevPass->next_todo_pulse_inputqueque_semlock);
    if (bDropLastPendingTasks) {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFirstBufRef, pstTempBufRef, &pstDevPass->next_todo_pulse_inputqueue, list_in_pass) {
            CAM_OS_LIST_DEL(&pstFirstBufRef->list_in_pass);
            _MI_SYS_IMPL_FlushNReleaseBuf(pstFirstBufRef);
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFirstBufRef, pstTempBufRef, &pstDevPass->new_pulse_fifo_inputqueue, list_in_pass) {
        CAM_OS_LIST_DEL(&pstFirstBufRef->list_in_pass);
        CAM_OS_LIST_ADD_TAIL(&pstFirstBufRef->list_in_pass, &pstDevPass->next_todo_pulse_inputqueue);
    }
    CamOsTsemUp(&pstDevPass->next_todo_pulse_inputqueque_semlock);
    CamOsTsemUp(&pstDevPass->new_pulse_fifo_inputqueque_semlock);

    pstDevPass->s64LastNextToDoQueueApplyTimeStamp = mi_sys_get_boot_time_in_ns();
    pstDevPass->u32NextToDoQueueSequenceNumber++;
    CamOsTcondSignalAll(&pstDevPass->input_thread_waitqueue);
}

static void MI_SYS_IMPL_ApplyNextToDoPulseToCurWorkingQueue(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t
                                        *pstDevPass, MI_BOOL bNeedToBarrier)
{
    MI_SYS_BufRef_t *pstFirstBufRef;
    MI_SYS_BufRef_t *pstTempBufRef;

    if (CAM_OS_LIST_EMPTY(&pstDevPass->next_todo_pulse_inputqueue))
        return;

    CamOsTsemDown(&pstDevPass->next_todo_pulse_inputqueque_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFirstBufRef, pstTempBufRef, &pstDevPass->next_todo_pulse_inputqueue, list_in_pass) {
        MI_SYS_InputPort_t *pstInputPort = pstFirstBufRef->pCBData;

        CAM_OS_LIST_DEL(&pstFirstBufRef->list_in_pass);
        MI_SYS_BUG_ON(9126, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
        _MI_SYS_IMPL_AddToListTail(pstFirstBufRef, &pstDevPass->cur_working_input_queue,
                                   offsetof(MI_SYS_BufRef_t, list_in_pass), FALSE);
        _MI_SYS_IMPL_AddToListTail(pstFirstBufRef, &pstInputPort->cur_working_input_queue,
                                   offsetof(MI_SYS_BufRef_t, list_in_port), TRUE);
        if (pstFirstBufRef->onRelCB == _MI_SYS_IMPL_InputPortOnPipeInBufRefRelFunc)
            _MI_SYS_IMPL_DupBufrefIntoBindInQueue(pstInputPort, pstFirstBufRef);
        else if (pstFirstBufRef->onRelCB == _MI_SYS_IMPL_InputPortOnUserInjectBufRefRelFunc)
            _MI_SYS_IMPL_DupBufrefIntoInjectQueue(pstInputPort, pstFirstBufRef);
        CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
    }
    CamOsTsemUp(&pstDevPass->next_todo_pulse_inputqueque_semlock);

    _MI_SYS_IMPL_DevChnPassPerf(pstDevPass, MI_SYS_DEVOPS_NEXTQUEUE_PENDING_DELAY,
                                mi_sys_get_boot_time_in_ns() - pstDevPass->s64LastKickoffTimeStamp);
}

MI_BOOL _MI_SYS_IMPL_TryProcessAsyncOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    MI_S32 ret, i;
    bool bNoEnabledChannel = TRUE;
    MI_SYS_ModDev_t *pstModDev;
    MI_S32 s32PassId;
    MI_U32 u32MaxValidOutputPortNum;
    mi_sys_ChnTaskOutBufConfig_t stOutputTaskBufConfig;
    mi_sys_InternalChnOutputTaskInfo_t *pstAsyncOutputTask = NULL;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;

    pstModDev = pstDevPass->pstModDev;
    s32PassId = pstDevPass->s32PassId;

    MI_SYS_BUG_ON(9180, !pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig);
    MI_SYS_BUG_ON(9181, s32PassId>=pstModDev->u32DevPassNum);

    for (i = 0; i < pstModDev->u32DevChnNum; i++) {
        MI_SYS_BUG_ON(9184, pstModDev->astDevChn[i].u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
        if (pstModDev->astDevChn[i].bChnEnable
            && (!pstModDev->bEnableChnIsrCheck || CamOsAtomicRead(&pstModDev->astDevChn[i].chnIsrDone) > 0)) {
            MI_SYS_ChnPass_t *pstChnPass = &pstModDev->astDevChn[i].astChnPass[s32PassId];

            MI_SYS_BUG_ON(9188, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
            MI_SYS_ProcessChnPassInqueueTasks(pstRTInfo, pstChnPass);
            bNoEnabledChannel = FALSE;
            if (pstModDev->bEnableChnIsrCheck)
                CamOsAtomicDecReturn(&pstModDev->astDevChn[i].chnIsrDone);
        }
    }

    if (bNoEnabledChannel)
        MI_SYS_IMPL_DequeueInputOutputTasks(pstRTInfo, pstDevPass);

    if (!CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
        MI_SYS_IMPL_FinishOutputTasks(pstRTInfo, pstDevPass, (MI_U32)-1);

    memset(&stOutputTaskBufConfig, 0, sizeof(stOutputTaskBufConfig));

    MI_SYS_PERF_STATIC_CALL(9205, &pstModDev->astDevChn[0].astChnPass[s32PassId],
                              MI_SYS_CHNOPS_POLL_ASYNC_OUTPUTTASK, 2000000, "OnPollingAsyncOutputTaskConfig",
                              ret = pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig(
                                  MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                  &stOutputTaskBufConfig, TRUE, pstDevPass->pstModDev->pUsrData));

    if (ret == MI_SUCCESS) {
        u32MaxValidOutputPortNum = 0;
        for (i = 0; i < pstDevPass->u32OutputPortNum; i++) {
            if (stOutputTaskBufConfig.bNeedAllocOutputBuf[i]) {
                u32MaxValidOutputPortNum = i + 1;
                stOutputTaskBufConfig.astOutputPortPerfBufConfig[i].u64TargetPts = (MI_U64)-1;
            }
        }

        MI_SYS_BUG_ON(9217, u32MaxValidOutputPortNum==0);

        MI_SYS_BUG_ON(9219, stOutputTaskBufConfig.u32ChnId >= pstModDev->u32DevChnNum);
        pstAsyncOutputTask = CamOsMemCacheAlloc(&mi_sys_outputtaskinfo_cachep);
        if (!pstAsyncOutputTask) {
            DBG_ERR(9223, "Alloc mi_sys_innerChnOutputTaskInfo_t from slab Faild\n");
            goto UNLOCK_INFER_GRAPH_RET;
        }

        memset(pstAsyncOutputTask, 0, sizeof(*pstAsyncOutputTask));
        pstAsyncOutputTask->pstDevPass = pstDevPass;
        pstAsyncOutputTask->pstChnPass = &pstModDev->astDevChn[stOutputTaskBufConfig.u32ChnId].astChnPass[s32PassId];
        pstAsyncOutputTask->stOutputTaskInfo.u32ChnId = stOutputTaskBufConfig.u32ChnId;
        pstAsyncOutputTask->stOutputTaskInfo.u32MaxValidOutputPortNum = u32MaxValidOutputPortNum;
        pstAsyncOutputTask->u32InferFrameNumber = pstRTInfo->u32AsyncOutputAccumFrameNumber;
        pstAsyncOutputTask->s64TaskBufContentTimeStampInNS = mi_sys_get_boot_time_in_ns();

        MI_SYS_BUG_ON(9236, pstAsyncOutputTask->stOutputTaskInfo.u32MaxValidOutputPortNum > pstAsyncOutputTask->pstChnPass->u32OutputPortNum);

        CAM_OS_INIT_LIST_HEAD(&pstAsyncOutputTask->list_in_work_queue);

        MI_SYS_BUG_ON(9240, !pstAsyncOutputTask->pstChnPass || pstAsyncOutputTask->pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__);
        MI_SYS_BUG_ON(9241, !pstAsyncOutputTask->pstChnPass->pstDevChn || pstAsyncOutputTask->pstChnPass->pstDevChn->u32MagicNumber!=__MI_SYS_DEVCHN_MAGIC_NUM__);
        MI_SYS_BUG_ON(9242, !pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev || pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);

        ret = _MI_SYS_IMPL_PrepareOutputTaskBuf(pstRTInfo, NULL, pstAsyncOutputTask, &stOutputTaskBufConfig);
        if (ret == MI_SUCCESS) {
            MI_U16 u16SWKickoffFence;

            pstRTInfo->u32InferPulseIndex = (pstRTInfo->u32InferPulseIndex == (MI_U32)-2) ? (MI_U32)-1 : pstRTInfo->u32InferPulseIndex + 2;
            pstRTInfo->u32InferSequenceNumber = 0;

            if (pstDevPass->stPassOpsInfo.OnPrepareAsyncOutputTaskMetaInfo) {
                pstDevPass->stPassOpsInfo.OnPrepareAsyncOutputTaskMetaInfo(MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                                           &pstAsyncOutputTask->stOutputTaskInfo,
                                                                           pstDevPass->pstModDev->pUsrData);
            }

            MI_SYS_Kickoff_RealTime_OutputTasks(pstRTInfo, pstAsyncOutputTask);

            u16SWKickoffFence = _MI_SYS_IMPL_GetNextSWFence(pstRTInfo);
            pstAsyncOutputTask->u16SWKickOffFence = u16SWKickoffFence;
            pstAsyncOutputTask->pKickoffCmdInf = pstRTInfo->pCmdInf;

            MI_SYS_PERF_STATIC_CALL(9263, pstAsyncOutputTask->pstChnPass, MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK, 4000000,
                                      "EnqueueAsyncOutputTask",
                                      eTaskStatus = pstDevPass->stPassOpsInfo.EnqueueAsyncOutputTask(
                                          MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                          &pstAsyncOutputTask->stOutputTaskInfo, pstDevPass->pstModDev->pUsrData));

            pstAsyncOutputTask->u32EqueueJiffies = jiffies;
            pstAsyncOutputTask->u32LastWarningJiffies = jiffies;
            MI_SYS_InferGraph_RecAction(pstRTInfo, pstAsyncOutputTask->pstChnPass, "EnqueueAsyncOutputTask",
                                        pstAsyncOutputTask->u32InferFrameNumber,
                                        (mi_sys_get_boot_time_in_ns() - pstAsyncOutputTask->s64TaskBufContentTimeStampInNS) / 1000);

            if (eTaskStatus == E_MI_SYS_TASK_RETRY_LATER || eTaskStatus == E_MI_SYS_TASK_DROP) {
                DBG_INFO(9276, "EnqueueAsyncOutputTask() Faild in[%s] for eModuleId%d, DevId%d, PassId%d, ChnId%d\n",
                           pstRTInfo->comm_name, pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev->eModuleId,
                           pstAsyncOutputTask->pstDevPass->pstModDev->u32DevId, pstAsyncOutputTask->pstDevPass->s32PassId,
                           pstAsyncOutputTask->pstChnPass->pstDevChn->u32ChannelId);
                MI_SYS_IMPL_DropAndReleaseOutputTask(pstRTInfo, pstAsyncOutputTask);
                pstAsyncOutputTask = NULL;
            } else {
                MI_SYS_Kickoff_DMABasedLowLatency_OutputTasks(pstRTInfo, pstAsyncOutputTask);
                pstRTInfo->u32AsyncOutputAccumFrameNumber++;
                if (eTaskStatus == E_MI_SYS_TASK_DONE) {
                    MI_SYS_ChnPass_t *pstChnPass = pstAsyncOutputTask->pstChnPass;
                    MI_U32 u32InferFrameNumber = pstAsyncOutputTask->u32InferFrameNumber;
                    MI_S64 s64TaskBufContentTimeStampInNS = pstAsyncOutputTask->s64TaskBufContentTimeStampInNS;

                    MI_SYS_IMPL_FinishAndReleaseOutputTask(pstRTInfo, pstAsyncOutputTask);
                    pstAsyncOutputTask = NULL;
                    MI_SYS_InferGraph_RecAction(pstRTInfo, pstChnPass, "FinDMADispatch", u32InferFrameNumber,
                                                (mi_sys_get_boot_time_in_ns() - s64TaskBufContentTimeStampInNS) / 1000);
                }
            }
        } else {
            MI_SYS_FILL_LINE(9297, pstAsyncOutputTask);
            CamOsMemCacheFree(&mi_sys_outputtaskinfo_cachep, pstAsyncOutputTask);
            DBG_INFO(9299, "_MI_SYS_IMPL_PrepareOutputTaskBuf() Faild in[%d]n", CamOsThreadGetID());
            pstAsyncOutputTask = NULL;
        }
    }

UNLOCK_INFER_GRAPH_RET:
    if (pstAsyncOutputTask) {
        _MI_SYS_ProcessDelayTasks_n_KickOff(pstRTInfo, pstAsyncOutputTask);

        if (eTaskStatus == E_MI_SYS_TASK_RUNING) {
            CamOsTsemDown(&pstDevPass->output_task_semlock);
            CAM_OS_LIST_ADD_TAIL(&pstAsyncOutputTask->list_in_work_queue, &pstDevPass->output_working_tasklist);
            CamOsTsemUp(&pstDevPass->output_task_semlock);
        }
    }

    return eTaskStatus != E_MI_SYS_TASK_RETRY_LATER ? TRUE : FALSE;
}

static void mi_sys_worker_thread_timeout_monitor(long unsigned int data)
{
    stTimerMonitor_Info_t *pstTimerInfo = (stTimerMonitor_Info_t *)data;

    DBG_WRN(9333, "mod%u dev%u pass%u infer timeout for 10 seconds\n", pstTimerInfo->pstDevPass->pstModDev->eModuleId,
              pstTimerInfo->pstDevPass->pstModDev->u32DevId, pstTimerInfo->pstDevPass->s32PassId);
    CamOsTimerModify(pstTimerInfo->pCurTimer, 2000);
}

static int mi_sys_internal_async_output_worker_thread(void *pstDevParam)
{
    MI_BOOL bDidSomeProgress;
    mi_sys_DevPassRTInfo_t stRTInfo;
    MI_SYS_DevPass_t *pstDevPass = (MI_SYS_DevPass_t *)pstDevParam;
    MI_SYS_ModDev_t *pstModDev;
    MI_S32 s32PassId;
    MI_S64 s64CurTimeInNS;
    MI_U32 lastWRNJiffiess = jiffies;
    CamOsTimer_t monitorTimer;
    stTimerMonitor_Info_t timerInfo;

    pstModDev = pstDevPass->pstModDev;
    s32PassId = pstDevPass - pstModDev->astDevPass;

    MI_SYS_BUG_ON(9354, s32PassId>=pstModDev->u32DevPassNum);

    stRTInfo.pCmdInf = NULL;
    CAM_OS_INIT_LIST_HEAD(&stRTInfo.list_of_later_barrier_devpass);
    CAM_OS_INIT_LIST_HEAD(&stRTInfo.stDMABasedLowLatencyOutputTaskPendingList);
    stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
    stRTInfo.pstDelayProcDevPass = NULL;
    stRTInfo.u32AsyncOutputAccumFrameNumber = 0;
    stRTInfo.u32InferSequenceNumber = 0;
    stRTInfo.u32InferPulseIndex = 0;
    memset(stRTInfo.comm_name, 0, sizeof(stRTInfo.comm_name));
    task_lock(current);
    memcpy(stRTInfo.comm_name, current->comm, strlen(current->comm));
    task_unlock(current);

    CamOsTimerInit(&monitorTimer);

    timerInfo.pTask = NULL;
    timerInfo.pCurTimer = &monitorTimer;
    timerInfo.pstDevPass = pstDevPass;

    CamOsTimerAdd(&monitorTimer, 10000, &timerInfo, mi_sys_worker_thread_timeout_monitor);

    while (CamOsThreadShouldStop() != CAM_OS_OK) {
        CamOsTimerModify(&monitorTimer, 10000);

        if (!pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig || !pstDevPass->u32InputPortNum)
            MI_SYS_BUG(9375);

        stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
        stRTInfo.pstDelayProcDevPass = NULL;
        stRTInfo.bMainWorkerThread = FALSE;
        MI_SYS_InferGraph_ReadLock();
        bDidSomeProgress = _MI_SYS_IMPL_TryProcessAsyncOutputTask(&stRTInfo, pstDevPass);
        MI_SYS_InferGraph_ReadUnlock();

        if (!bDidSomeProgress) {
            MI_U32 u32ISRCnt = pstDevPass->u32ISRCnt;

            MI_SYS_TCOND_TIMED_WAIT(&pstDevPass->output_thread_waitqueue,
                                    pstDevPass->bInternalInputDequeueEvent || pstDevPass->u32ISRCnt != u32ISRCnt, 100);

            pstDevPass->bInternalInputDequeueEvent = FALSE;

            if (_mi_time_diff(lastWRNJiffiess, jiffies) >= SSTAR_CONFIG_HZ * 5) {
                lastWRNJiffiess = jiffies;
                s64CurTimeInNS = mi_sys_get_boot_time_in_ns();
                if (s64CurTimeInNS - pstDevPass->last_async_wakeup_event_NS >= 5000000000LL) {
                    DBG_INFO(9404, "[%s]ROOT module%d pass %d no wakeup event for more than 5 seconds!\n",
                               stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId, s32PassId);
                }
            }
        }
    }

    stRTInfo.pCmdInf = NULL;
    stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
    stRTInfo.pstDelayProcDevPass = NULL;
    stRTInfo.u32InferPulseIndex = (stRTInfo.u32InferPulseIndex == (MI_U32)-2) ? (MI_U32)-1 : stRTInfo.u32InferPulseIndex + 2;
    stRTInfo.u32InferSequenceNumber = 0;
    stRTInfo.bMainWorkerThread = FALSE;
    /* on this stack, and it sets itself again: wait for its handler */
    del_timer_sync((struct timer_list *)&monitorTimer);

    CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
    _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(pstDevPass, &stRTInfo, TRUE);
    CamOsTsemUp(&mi_sys_global_devLastCmdqLock);

    return 0;
}

static inline MI_BOOL _MI_SYS_IMPL_MainWorkerThreadHasJobs(MI_SYS_DevPass_t *pstDevPass, MI_U32 lastISRCnt, MI_BOOL *pbBufTaskPending)
{
    *pbBufTaskPending = TRUE;
    if (!CAM_OS_LIST_EMPTY(&pstDevPass->new_pulse_fifo_inputqueue)
        || !CAM_OS_LIST_EMPTY(&pstDevPass->next_todo_pulse_inputqueue)
        || !CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue)
        || !CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist)
        || !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist)
        || !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
        return TRUE;

    *pbBufTaskPending = FALSE;

    if (pstDevPass->u32ISRCnt != lastISRCnt)
        return TRUE;

    return FALSE;
}

static inline MI_BOOL _MI_SYS_IMPL_SelfThreadDrive(MI_SYS_DevPass_t *pstDevPass)
{
    return pstDevPass->stInferDAGInfo.bFinalRenderRootFlag || pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive;
}

static int mi_sys_internal_main_worker_thread(void *pstDevParam)
{
    MI_S32 ret;
    MI_S64 s64CurTimeInNS, s64TimeToSleepInNS;
    MI_SYS_BufRef_t *pstBufRef;
    mi_sys_DevPassRTInfo_t stRTInfo;
    MI_SYS_DevPass_t *pstDevPass = (MI_SYS_DevPass_t *)pstDevParam;
    MI_SYS_ModDev_t *pstModDev;
    MI_S32 s32PassId;
    MI_U32 u32PendingInputTaskCnt;
    struct CamOsListHead_t *pos;
    MI_U32 lastWRNJiffiess = jiffies;
    CamOsTimer_t monitorTimer;
    stTimerMonitor_Info_t timerInfo;
    MI_BOOL bBufTaskPending;
    MI_U32 u32LastTaskJiffies = jiffies;
    MI_U32 u32MaxConcurrentInputTaskCnt;

    pstModDev = pstDevPass->pstModDev;
    s32PassId = pstDevPass->s32PassId;
    MI_SYS_BUG_ON(9467, s32PassId >= pstModDev->u32DevPassNum);
    pstDevPass->u32WorkerThreadStartJiffies = jiffies;
    pstDevPass->bInternalInputDequeueEvent = FALSE;

    stRTInfo.pCmdInf = NULL;
    stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
    stRTInfo.pstDelayProcDevPass = NULL;
    CAM_OS_INIT_LIST_HEAD(&stRTInfo.list_of_later_barrier_devpass);
    CAM_OS_INIT_LIST_HEAD(&stRTInfo.stDMABasedLowLatencyOutputTaskPendingList);
    stRTInfo.u32AsyncOutputAccumFrameNumber = 0;
    stRTInfo.u32InferSequenceNumber = 0;
    stRTInfo.u32InferPulseIndex = 0;
    memset(stRTInfo.comm_name, 0, sizeof(stRTInfo.comm_name));
    task_lock(current);
    memcpy(stRTInfo.comm_name, current->comm, strlen(current->comm));
    task_unlock(current);

    CamOsTimerInit(&monitorTimer);

    timerInfo.pCurTimer = &monitorTimer;
    timerInfo.pTask = NULL;
    timerInfo.pstDevPass = pstDevPass;

    CamOsTimerAdd(&monitorTimer, 10000, &timerInfo, mi_sys_worker_thread_timeout_monitor);

    while (CamOsThreadShouldStop() != CAM_OS_OK) {
        MI_U32 u32ISRCnt = pstDevPass->u32ISRCnt;

        CamOsTimerModify(&monitorTimer, 10000);
        pstDevPass->bNewInputEnqueueEvent = 0;

        MI_SYS_InferGraph_ReadLock();

        if (!_MI_SYS_IMPL_SelfThreadDrive(pstDevPass)) {
            if (stRTInfo.pCmdInf) {
                CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
                if (pstDevPass->pstLastCmdQ == stRTInfo.pCmdInf) {
                    _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(pstDevPass, &stRTInfo, TRUE);
                    MI_SYS_IMPL_PutCMDQ(pstDevPass->pstLastCmdQ);
                    DBG_API(9506, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%p] pCmdInf[0x%p]\n",
                               __FUNCTION__, 9506, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                               pstDevPass->s32PassId, pstDevPass->pstLastCmdQ, stRTInfo.pCmdInf);
                    pstDevPass->pstLastCmdQ = NULL;
                }
                pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr = 0;
                MI_SYS_IMPL_PutCMDQ(stRTInfo.pCmdInf);
                stRTInfo.pCmdInf = NULL;
                CamOsTsemUp(&mi_sys_global_devLastCmdqLock);
            }

            if (_MI_SYS_IMPL_MainWorkerThreadHasJobs(pstDevPass, u32ISRCnt, &bBufTaskPending) && bBufTaskPending) {
                if (CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt)
                    && _mi_time_diff(pstDevPass->last_inputbuf_process_tick, jiffies) >= SSTAR_CONFIG_HZ) {
                    DBG_WRN(9523, "[%s] NON-SelfDrive module mod%d pass%d input buffer has not been processed for more than 1 seconds!\n",
                              stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId, s32PassId);
                    pstDevPass->last_inputbuf_process_tick = jiffies;
                }
            }

            MI_SYS_InferGraph_ReadUnlock();

            MI_SYS_TCOND_TIMED_WAIT(&pstDevPass->input_thread_waitqueue, _MI_SYS_IMPL_SelfThreadDrive(pstDevPass), 100);
            continue;
        }

        stRTInfo.bMainWorkerThread = TRUE;
        stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
        stRTInfo.pstDelayProcDevPass = NULL;

        if (pstDevPass->u32InputPortNum == 0) {
            MI_BOOL bDidSomeProgress;

            if (!stRTInfo.pCmdInf) {
                CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
                stRTInfo.pCmdInf = MI_SYS_IMPL_GetCMDQ(pstDevPass);
                if (stRTInfo.pCmdInf)
                    DBG_API(9548, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%p] pCmdInf[0x%p]\n",
                               __FUNCTION__, 9548, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                               pstDevPass->s32PassId, pstDevPass->pstLastCmdQ, stRTInfo.pCmdInf);
                CamOsTsemUp(&mi_sys_global_devLastCmdqLock);
            }

            if (pstDevPass->pstLastCmdQ != stRTInfo.pCmdInf) {
                CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
                _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(pstDevPass, &stRTInfo, TRUE);
                MI_SYS_IMPL_PutCMDQ(pstDevPass->pstLastCmdQ);
                pstDevPass->pstLastCmdQ = MI_SYS_IMPL_DupCMDQ(stRTInfo.pCmdInf);
                DBG_API(9561, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%p] pCmdInf[0x%p]\n",
                           __FUNCTION__, 9561, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                           pstDevPass->s32PassId, pstDevPass->pstLastCmdQ, stRTInfo.pCmdInf);
                CamOsTsemUp(&mi_sys_global_devLastCmdqLock);
            }

            bDidSomeProgress = _MI_SYS_IMPL_TryProcessAsyncOutputTask(&stRTInfo, pstDevPass);
            MI_SYS_InferGraph_ReadUnlock();

            if (!bDidSomeProgress)
                MI_SYS_TCOND_TIMED_WAIT(&pstDevPass->output_thread_waitqueue, pstDevPass->u32ISRCnt != u32ISRCnt, 100);
            continue;
        }

        if (CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue))
            MI_SYS_IMPL_ApplyNextToDoPulseToCurWorkingQueue(&stRTInfo, pstDevPass, pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive);

        if (pstDevPass->stInferDAGInfo.bFinalRenderRootFlag) {
            MI_SYS_IMPL_ApplyNewFifoBufsToNextToDoQueue(pstDevPass, FALSE);
            MI_SYS_IMPL_ApplyNextToDoPulseToCurWorkingQueue(&stRTInfo, pstDevPass, pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive);
        }

        if (!_MI_SYS_IMPL_MainWorkerThreadHasJobs(pstDevPass, u32ISRCnt, &bBufTaskPending)) {
            MI_SYS_InferGraph_ReadUnlock();

            MI_SYS_TCOND_TIMED_WAIT(&pstDevPass->input_thread_waitqueue,
                                    _MI_SYS_IMPL_MainWorkerThreadHasJobs(pstDevPass, u32ISRCnt, &bBufTaskPending), 100);

            if (!bBufTaskPending && _mi_time_diff(u32LastTaskJiffies, jiffies) >= SSTAR_CONFIG_HZ / 10) {
                int i;

                MI_SYS_InferGraph_ReadLock();
                for (i = 0; i < pstModDev->u32DevChnNum; i++) {
                    MI_SYS_ChnPass_t *pstChnPass;

                    MI_SYS_BUG_ON(9601, pstModDev->astDevChn[i].u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                    if (!pstModDev->astDevChn[i].bChnEnable)
                        continue;
                    pstChnPass = &pstModDev->astDevChn[i].astChnPass[s32PassId];
                    MI_SYS_BUG_ON(9605, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
                    DBG_INFO(9607, "[%s] dev%d pass%d,Force Flush channel%d's working queue!\n",
                               stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId, s32PassId, i);
                    MI_SYS_ProcessChnPassInqueueTasks(&stRTInfo, pstChnPass);
                }
                MI_SYS_InferGraph_ReadUnlock();
                u32LastTaskJiffies = jiffies;
            }
            continue;
        }

        u32LastTaskJiffies = jiffies;
        if (!stRTInfo.pCmdInf) {
            CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
            stRTInfo.pCmdInf = MI_SYS_IMPL_GetCMDQ(pstDevPass);
            if (stRTInfo.pCmdInf)
                DBG_API(9625, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%p] pCmdInf[0x%p]\n",
                           __FUNCTION__, 9625, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                           pstDevPass->s32PassId, pstDevPass->pstLastCmdQ, stRTInfo.pCmdInf);
            CamOsTsemUp(&mi_sys_global_devLastCmdqLock);
        }

        if (stRTInfo.pCmdInf
            && (pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr <= 0x100200
                || pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr >= 0x1A24FF))
            pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr = MI_SYS_IMPL_CMDQ_GetCMDQAppEventDummyRegAddr(stRTInfo.pCmdInf);

        if (pstDevPass->pstLastCmdQ != stRTInfo.pCmdInf) {
            CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
            _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(pstDevPass, &stRTInfo, TRUE);
            MI_SYS_IMPL_PutCMDQ(pstDevPass->pstLastCmdQ);
            pstDevPass->pstLastCmdQ = MI_SYS_IMPL_DupCMDQ(stRTInfo.pCmdInf);
            DBG_API(9644, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%p] pCmdInf[0x%p]\n",
                       __FUNCTION__, 9644, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                       pstDevPass->s32PassId, pstDevPass->pstLastCmdQ, stRTInfo.pCmdInf);
            CamOsTsemUp(&mi_sys_global_devLastCmdqLock);
        }

        MI_SYS_IMPL_DequeueInputOutputTasks(&stRTInfo, pstDevPass);
        if (!CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
            MI_SYS_IMPL_FinishOutputTasks(&stRTInfo, pstDevPass, (MI_U32)-1);

        u32PendingInputTaskCnt = 0;
        CamOsTsemDown(&pstDevPass->input_task_semlock);
        CAM_OS_LIST_FOR_EACH(pos, &pstDevPass->input_working_tasklist) {
            u32PendingInputTaskCnt++;
        }
        CamOsTsemUp(&pstDevPass->input_task_semlock);

        if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count > 0) {
            u32MaxConcurrentInputTaskCnt = pstModDev->u32DevChnNum * 4;
            if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count > u32MaxConcurrentInputTaskCnt)
                DBG_WRN(9666, "[%s] module mod%d pass%d has only %d devchns but required %d concurrent tasks, force it to be %d!\n",
                          stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId, s32PassId,
                          pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count, u32MaxConcurrentInputTaskCnt);
            else
                u32MaxConcurrentInputTaskCnt = pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count;
        } else {
            if (stRTInfo.pCmdInf)
                u32MaxConcurrentInputTaskCnt = 2;
            else
                u32MaxConcurrentInputTaskCnt = 1;
        }

        if (u32PendingInputTaskCnt >= u32MaxConcurrentInputTaskCnt) {
            s64TimeToSleepInNS = 100000000;
            goto WAIT_FOR_NEXT_EVENT;
        }

        CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
        if (pstDevPass->u32InputPortNum && CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue)) {
            s64TimeToSleepInNS = 100000000;
            CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
            goto WAIT_FOR_NEXT_EVENT;
        }

        s64CurTimeInNS = mi_sys_get_boot_time_in_ns();
        pstBufRef = CAM_OS_LIST_FIRST_ENTRY(&pstDevPass->cur_working_input_queue, MI_SYS_BufRef_t, list_in_pass);
        s64TimeToSleepInNS = pstBufRef->uTimeStamp.s64FireTimeStampInNS - s64CurTimeInNS;
        CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);

        if (s64TimeToSleepInNS <= 0) {
            stRTInfo.u32InferPulseIndex = (stRTInfo.u32InferPulseIndex + 2) ? (stRTInfo.u32InferPulseIndex + 2) : (MI_U32)-1;
            stRTInfo.u32InferSequenceNumber = 0;
            ret = MI_IMPL_KickOff_DevPassInputBufs(&stRTInfo, pstDevPass, (MI_U32)-1, 1, TRUE);

            if (ret) {
                _MI_SYS_ProcessDelayTasks_n_KickOff(&stRTInfo, NULL);
                MI_SYS_InferGraph_ReadUnlock();
                continue;
            }
            s64TimeToSleepInNS = 100000000;
        } else if (s64TimeToSleepInNS >= 2000000000LL) {
            DBG_WRN(9712, "the buf fire Time stamp abnormal s64TimeToSleepInNS= %lld  s64CurTimeInNS = %lld\n",
                      s64TimeToSleepInNS, s64CurTimeInNS);
            pstBufRef->uTimeStamp.s64FireTimeStampInNS = s64CurTimeInNS;
        }

WAIT_FOR_NEXT_EVENT:
        _MI_SYS_ProcessDelayTasks_n_KickOff(&stRTInfo, NULL);
        MI_SYS_InferGraph_ReadUnlock();

        MI_SYS_TCOND_TIMED_WAIT(&pstDevPass->input_thread_waitqueue,
                                pstDevPass->u32ISRCnt != u32ISRCnt || pstDevPass->bNewInputEnqueueEvent,
                                s64TimeToSleepInNS / 1000000);

        if (_mi_time_diff(lastWRNJiffiess, jiffies) >= SSTAR_CONFIG_HZ * 5) {
            lastWRNJiffiess = jiffies;
            s64CurTimeInNS = mi_sys_get_boot_time_in_ns();
            if (s64CurTimeInNS - pstDevPass->last_async_wakeup_event_NS >= 5000000000LL)
                DBG_WRN(9731, "[%s]ROOT mod%d pass%d s64CurTimeInNS[%lld] s64TimeToSleepInNS[%lld] no wakeup event for more than 5 seconds!\n",
                          stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId, s32PassId, s64CurTimeInNS, s64TimeToSleepInNS);
        }
    }

    stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
    stRTInfo.pstDelayProcDevPass = NULL;
    stRTInfo.u32InferPulseIndex = (stRTInfo.u32InferPulseIndex + 2) ? (stRTInfo.u32InferPulseIndex + 2) : (MI_U32)-1;
    stRTInfo.u32InferSequenceNumber = 0;
    stRTInfo.bMainWorkerThread = TRUE;
    /* on this stack, and it sets itself again: wait for its handler */
    del_timer_sync((struct timer_list *)&monitorTimer);

    CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
    _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(pstDevPass, &stRTInfo, TRUE);
    MI_SYS_IMPL_PutCMDQ(pstDevPass->pstLastCmdQ);
    pstDevPass->pstLastCmdQ = NULL;
    DBG_API(9750, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%p] pCmdInf[0x%p]\n",
               __FUNCTION__, 9750, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
               pstDevPass->s32PassId, pstDevPass->pstLastCmdQ, stRTInfo.pCmdInf);
    CamOsTsemUp(&mi_sys_global_devLastCmdqLock);

    pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr = 0;

    MI_SYS_IMPL_PutCMDQ(stRTInfo.pCmdInf);

    return 0;
}

static inline MI_U32 _MI_SYS_Debug_DumpInputTaskFence(MI_SYS_DevPass_t *pstDevPass)
{
    mi_sys_InternalChnInputTaskInfo_t *pstCurInputTask;
    MI_U32 index = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstCurInputTask, &pstDevPass->input_working_tasklist, list_in_work_queue) {
        MI_SYS_BufRef_t *pstBufRef;

        MI_SYS_BUG_ON(9767, !pstCurInputTask->stInputTaskInfo.pastInputPortBufInfo[0]);
        pstBufRef = CAM_OS_CONTAINER_OF(pstCurInputTask->stInputTaskInfo.pastInputPortBufInfo[0], MI_SYS_BufRef_t, bufinfo);
        if (pstDevPass->pstModDev->eModuleId == E_MI_MODULE_ID_DISP)
            DBG_API(9773, "[%d:%p %p] fence%u pulseindex%d\n", index, pstCurInputTask,
                       pstCurInputTask->stInputTaskInfo.pInputTaskDrvPrivData, pstCurInputTask->u16SWKickOffFence,
                       pstBufRef->u32EnqueueInferPulseIndex);
        else
            DBG_WRN(9778, "[%d:%p %p] fence%u pulseindex%d\n", index, pstCurInputTask,
                      pstCurInputTask->stInputTaskInfo.pInputTaskDrvPrivData, pstCurInputTask->u16SWKickOffFence,
                      pstBufRef->u32EnqueueInferPulseIndex);
        index++;
    }

    return index;
}

static inline MI_U32 _MI_SYS_Debug_DumpOutputTaskFence(MI_SYS_DevPass_t *pstDevPass)
{
    mi_sys_InternalChnOutputTaskInfo_t *pstCurOutputTask;
    MI_U32 index = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstCurOutputTask, &pstDevPass->output_working_tasklist, list_in_work_queue) {
        DBG_WRN(9790, "[%d:%p %p] fence%u\n", index, pstCurOutputTask,
                  pstCurOutputTask->stOutputTaskInfo.pOutputTaskDrvPrivData, pstCurOutputTask->u16SWKickOffFence);
        index++;
    }

    return index;
}

static inline MI_BOOL _MI_SYS_Try_DequeueInputTaskNoLock(mi_sys_DevPassRTInfo_t *pstRTInfo,
                                                         MI_SYS_DevPass_t *pstDevPass)
{
    MI_BOOL bDidSomeProcess = FALSE;
    mi_sys_CmdQ_t *pCmdInf;
    MI_U16 u16LastTskFence = 0xFFFF;
    struct CamOsListHead_t *plist, *plist_tmp;

    pCmdInf = pstRTInfo->pCmdInf;
    pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;

    CamOsTsemDown(&pstDevPass->input_task_semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(plist, plist_tmp, &pstDevPass->input_working_tasklist) {
        mi_sys_InternalChnInputTaskInfo_t *pstCurInputTask;
        mi_sys_TaskStatus_e eTaskStatus;

        pstCurInputTask = CAM_OS_LIST_ENTRY(plist, mi_sys_InternalChnInputTaskInfo_t, list_in_work_queue);

        if (u16LastTskFence != 0xFFFF) {
            if (!MI_SYS_IMPL_CMDQ_IsFenceGE(pstCurInputTask->u16SWKickOffFence, u16LastTskFence)) {
                DBG_ERR(9817, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] last Task Fence is 0x%02x, current Task Fence is0x%02x, is not in sequential order!!!\n",
                          pstRTInfo->comm_name, pstCurInputTask->pstDevPass->pstModDev->eModuleId,
                          pstCurInputTask->pstDevPass->pstModDev->u32DevId, pstCurInputTask->pstDevPass->s32PassId,
                          pstCurInputTask->pstChnPass->pstDevChn->u32ChannelId, u16LastTskFence,
                          pstCurInputTask->u16SWKickOffFence);
                MI_SYS_BUG(9818);
            }
        }
        u16LastTskFence = pstCurInputTask->u16SWKickOffFence;

        if (!_MI_SYS_IMPL_IsInputTaskCMDQDone(pstRTInfo, pstCurInputTask)) {
            MI_BOOL bNeedCheckInputTaskHang;

            if (_mi_time_diff(pstCurInputTask->u32LastWarningJiffies, jiffies)
                >= SSTAR_CONFIG_HZ * 2) {
                DBG_WRN(9833, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask's fence is not finished more than %dms\n",
                          pstRTInfo->comm_name, pstCurInputTask->pstDevPass->pstModDev->eModuleId,
                          pstCurInputTask->pstDevPass->pstModDev->u32DevId, pstCurInputTask->pstDevPass->s32PassId,
                          pstCurInputTask->pstChnPass->pstDevChn->u32ChannelId,
                          jiffies_to_msecs(_mi_time_diff(pstCurInputTask->u32EqueueJiffies, jiffies)));
                _MI_SYS_Debug_DumpInputTaskFence(pstDevPass);
                pstCurInputTask->u32LastWarningJiffies = jiffies;
            }

            bNeedCheckInputTaskHang = _MI_SYS_IMPL_InputTaskMayHang(pstCurInputTask);
            if (!bNeedCheckInputTaskHang)
                goto UPDATE_PENDING_TIME;

            if (_mi_time_diff(pstCurInputTask->u32LastWarningJiffies, jiffies)
                >= SSTAR_CONFIG_HZ * 2) {
                DBG_API(9854, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask is not finished more than %dms\n force check inputtask status!!!!\n",
                           pstRTInfo->comm_name, pstCurInputTask->pstDevPass->pstModDev->eModuleId,
                           pstCurInputTask->pstDevPass->pstModDev->u32DevId, pstCurInputTask->pstDevPass->s32PassId,
                           pstCurInputTask->pstChnPass->pstDevChn->u32ChannelId,
                           jiffies_to_msecs(_mi_time_diff(pstCurInputTask->u32EqueueJiffies, jiffies)));
                _MI_SYS_Debug_DumpInputTaskFence(pstDevPass);
                pstCurInputTask->u32LastWarningJiffies = jiffies;
            }
        }

        MI_SYS_PERF_STATIC_CALL(9863, pstCurInputTask->pstChnPass, MI_SYS_CHNOPS_CHECK_INPUTTASK, 2000000,
                                  "CheckInputTaskStatus",
                                  eTaskStatus = pstDevPass->stPassOpsInfo.CheckInputTaskStatus(
                                      MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                      &pstCurInputTask->stInputTaskInfo,
                                      jiffies_to_msecs(_mi_time_diff(pstCurInputTask->u32EqueueJiffies, jiffies)),
                                      pstDevPass->pstModDev->pUsrData));

        if (eTaskStatus == E_MI_SYS_TASK_RUNING) {
            if (_mi_time_diff(pstCurInputTask->u32LastWarningJiffies, jiffies)
                >= SSTAR_CONFIG_HZ * 2) {
                if (pstDevPass->pstModDev->eModuleId == E_MI_MODULE_ID_DISP)
                    DBG_API(9874, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask CheckInputTaskStatus failed more than %dms,total pending task%d\n",
                               pstRTInfo->comm_name, pstCurInputTask->pstDevPass->pstModDev->eModuleId,
                               pstCurInputTask->pstDevPass->pstModDev->u32DevId, pstCurInputTask->pstDevPass->s32PassId,
                               pstCurInputTask->pstChnPass->pstDevChn->u32ChannelId,
                               jiffies_to_msecs(_mi_time_diff(pstCurInputTask->u32EqueueJiffies, jiffies)));
                else
                    DBG_WRN(9882, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask CheckInputTaskStatus failed more than %dms,total pending task%d\n",
                              pstRTInfo->comm_name, pstCurInputTask->pstDevPass->pstModDev->eModuleId,
                              pstCurInputTask->pstDevPass->pstModDev->u32DevId, pstCurInputTask->pstDevPass->s32PassId,
                              pstCurInputTask->pstChnPass->pstDevChn->u32ChannelId,
                              jiffies_to_msecs(_mi_time_diff(pstCurInputTask->u32EqueueJiffies, jiffies)));
                _MI_SYS_Debug_DumpInputTaskFence(pstDevPass);
                pstCurInputTask->u32LastWarningJiffies = jiffies;
            }
UPDATE_PENDING_TIME:
            continue;
        }

        CAM_OS_LIST_DEL(&pstCurInputTask->list_in_work_queue);
        MI_SYS_PERF_STATIC_CALL(9891, pstCurInputTask->pstChnPass, MI_SYS_CHNOPS_DEQUEUE_INPUTTASK, 2000000,
                                  "DequeueInputTask",
                                  pstDevPass->stPassOpsInfo.DequeueInputTask(
                                      MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                      &pstCurInputTask->stInputTaskInfo, pstDevPass->pstModDev->pUsrData));
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstCurInputTask->pstChnPass, "DequeueInputTask",
                                    pstCurInputTask->u32InferFrameNumber,
                                    (mi_sys_get_boot_time_in_ns() - pstCurInputTask->s64TaskBufContentTimeStampInNS) / 1000);

        if (eTaskStatus == E_MI_SYS_TASK_DONE || eTaskStatus == E_MI_SYS_TASK_DROP) {
            _MI_SYS_IMPL_FinishAndReleaseInputTask(pstCurInputTask);
        } else {
            DBG_INFO(9901, "task is not done\n");
            _MI_SYS_IMPL_RewindAndReleaseInputTask(pstCurInputTask);
        }
        bDidSomeProcess = TRUE;
    }
    CamOsTsemUp(&pstDevPass->input_task_semlock);
    pstRTInfo->pCmdInf = pCmdInf;

    return bDidSomeProcess;
}

static inline MI_BOOL _MI_SYS_Try_DequeueOutputTaskNoLock(mi_sys_DevPassRTInfo_t *pstRTInfo,
                                                          MI_SYS_DevPass_t *pstDevPass)
{
    MI_BOOL bDidSomeProcess = FALSE;
    MI_U32 i;
    mi_sys_CmdQ_t *pCmdInf;
    MI_U16 u16LastTskFence = 0xFFFF;
    MI_BOOL bSupportOutTaskReorder;
    struct CamOsListHead_t *plist, *plist_tmp;
    mi_sys_InternalChnOutputTaskInfo_t *pstCurOutputTask;

    bSupportOutTaskReorder = pstDevPass->stPassOpsInfo.OnSupportOutputTaskReorder
                             && pstDevPass->stPassOpsInfo.OnSupportOutputTaskReorder();

    pCmdInf = pstRTInfo->pCmdInf;
    pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;

AGAIN:
    CamOsTsemDown(&pstDevPass->output_task_semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(plist, plist_tmp, &pstDevPass->output_working_tasklist) {
        mi_sys_TaskStatus_e eTaskStatus;

        pstCurOutputTask = CAM_OS_LIST_ENTRY(plist, mi_sys_InternalChnOutputTaskInfo_t, list_in_work_queue);
        if (u16LastTskFence != 0xFFFF) {
            if (!MI_SYS_IMPL_CMDQ_IsFenceGE(pstCurOutputTask->u16SWKickOffFence, u16LastTskFence)) {
                DBG_ERR(9944, "[thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] last Task Fence is 0x%02x, current Task Fence is0x%02x, is not in sequential order!!!\n",
                          pstRTInfo->comm_name, pstCurOutputTask->pstDevPass->pstModDev->eModuleId,
                          pstCurOutputTask->pstDevPass->pstModDev->u32DevId, pstCurOutputTask->pstDevPass->s32PassId,
                          pstCurOutputTask->pstChnPass->pstDevChn->u32ChannelId, u16LastTskFence,
                          pstCurOutputTask->u16SWKickOffFence);
                MI_SYS_BUG(9945);
            }
        }
        u16LastTskFence = pstCurOutputTask->u16SWKickOffFence;

        if (!_MI_SYS_IMPL_IsOutputTaskCMDQDone(pstRTInfo, pstCurOutputTask)) {
            MI_BOOL bNeedCheckOutputTaskHang;

            if (_mi_time_diff(pstCurOutputTask->u32LastWarningJiffies, jiffies)
                >= SSTAR_CONFIG_HZ * 5) {
                DBG_WRN(9959, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] outputtask's fence is not finished more than %dms\n",
                          pstRTInfo->comm_name, pstCurOutputTask->pstDevPass->pstModDev->eModuleId,
                          pstCurOutputTask->pstDevPass->pstModDev->u32DevId, pstCurOutputTask->pstDevPass->s32PassId,
                          pstCurOutputTask->pstChnPass->pstDevChn->u32ChannelId,
                          jiffies_to_msecs(_mi_time_diff(pstCurOutputTask->u32EqueueJiffies, jiffies)));
                _MI_SYS_Debug_DumpOutputTaskFence(pstDevPass);
                pstCurOutputTask->u32LastWarningJiffies = jiffies;
            }

            bNeedCheckOutputTaskHang = _MI_SYS_IMPL_OutputTaskMayHang(pstCurOutputTask);
            if (!bNeedCheckOutputTaskHang) {
                if (bSupportOutTaskReorder)
                    continue;
                break;
            }

            if (_mi_time_diff(pstCurOutputTask->u32LastWarningJiffies, jiffies)
                >= SSTAR_CONFIG_HZ * 5) {
                DBG_WRN(9983, "[thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] outputtask is not finished more than %dms\n force check output task status!!!!\n",
                          pstRTInfo->comm_name, pstCurOutputTask->pstDevPass->pstModDev->eModuleId,
                          pstCurOutputTask->pstDevPass->pstModDev->u32DevId, pstCurOutputTask->pstDevPass->s32PassId,
                          pstCurOutputTask->pstChnPass->pstDevChn->u32ChannelId,
                          jiffies_to_msecs(_mi_time_diff(pstCurOutputTask->u32EqueueJiffies, jiffies)));
                _MI_SYS_Debug_DumpOutputTaskFence(pstDevPass);
                pstCurOutputTask->u32LastWarningJiffies = jiffies;
            }
        }

        MI_SYS_PERF_STATIC_CALL(9992, pstCurOutputTask->pstChnPass, MI_SYS_CHNOPS_CHECK_OUTPUTTASK, 2000000,
                                  "CheckOutputTaskStatus",
                                  eTaskStatus = pstDevPass->stPassOpsInfo.CheckOutputTaskStatus(
                                      MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                      &pstCurOutputTask->stOutputTaskInfo,
                                      jiffies_to_msecs(_mi_time_diff(pstCurOutputTask->u32EqueueJiffies, jiffies)),
                                      pstDevPass->pstModDev->pUsrData));

        if (eTaskStatus == E_MI_SYS_TASK_RUNING) {
            if (_mi_time_diff(pstCurOutputTask->u32LastWarningJiffies, jiffies)
                >= SSTAR_CONFIG_HZ * 5) {
                DBG_WRN(10001, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] output not finished more than %dms\n",
                          pstRTInfo->comm_name, pstCurOutputTask->pstDevPass->pstModDev->eModuleId,
                          pstCurOutputTask->pstDevPass->pstModDev->u32DevId, pstCurOutputTask->pstDevPass->s32PassId,
                          pstCurOutputTask->pstChnPass->pstDevChn->u32ChannelId,
                          jiffies_to_msecs(_mi_time_diff(pstCurOutputTask->u32EqueueJiffies, jiffies)));
                _MI_SYS_Debug_DumpOutputTaskFence(pstDevPass);
                pstCurOutputTask->u32LastWarningJiffies = jiffies;
            }
            if (bSupportOutTaskReorder)
                continue;
            break;
        }

        CAM_OS_LIST_DEL(&pstCurOutputTask->list_in_work_queue);
        CamOsTsemUp(&pstDevPass->output_task_semlock);
        MI_SYS_PERF_STATIC_CALL(10013, pstCurOutputTask->pstChnPass, MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK, 2000000,
                                  "DequeueOutputTask",
                                  pstDevPass->stPassOpsInfo.DequeueOutputTask(
                                      MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                      &pstCurOutputTask->stOutputTaskInfo, pstDevPass->pstModDev->pUsrData));
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstCurOutputTask->pstChnPass, "DequeueOutputTask",
                                    pstCurOutputTask->u32InferFrameNumber,
                                    (mi_sys_get_boot_time_in_ns() - pstCurOutputTask->s64TaskBufContentTimeStampInNS) / 1000);

        if (eTaskStatus == E_MI_SYS_TASK_DONE) {
            for (i = 0; i < pstDevPass->u32OutputPortNum; i++) {
                MI_SYS_BufInfo_t *pstBufInfo = pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i];

                if (pstBufInfo) {
                    if (pstBufInfo->u64Pts == (MI_U64)-1)
                        pstBufInfo->u64Pts = pstDevPass->last_async_wakeup_event_NS / 1000;
                }
            }
            CAM_OS_LIST_ADD_TAIL(&pstCurOutputTask->list_in_work_queue, &pstDevPass->output_finished_tasklist);
        } else {
            MI_SYS_IMPL_DropAndReleaseOutputTask(pstRTInfo, pstCurOutputTask);
        }
        bDidSomeProcess = TRUE;
        goto AGAIN;
    }
    CamOsTsemUp(&pstDevPass->output_task_semlock);
    pstRTInfo->pCmdInf = pCmdInf;

    return bDidSomeProcess;
}

void MI_SYS_IMPL_DequeueInputOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    MI_BOOL bProcessInputTask = pstRTInfo->bMainWorkerThread;
    MI_BOOL bProcessOutputTask = !pstRTInfo->bMainWorkerThread || !pstDevPass->async_output_thread_handle;

    if (bProcessInputTask && !CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist)) {
        if (_MI_SYS_Try_DequeueInputTaskNoLock(pstRTInfo, pstDevPass)
            && !bProcessOutputTask) {
            pstDevPass->bInternalInputDequeueEvent = TRUE;
            CamOsTcondSignalAll(&pstDevPass->output_thread_waitqueue);
        }
    }

    if (bProcessOutputTask && !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist))
        _MI_SYS_Try_DequeueOutputTaskNoLock(pstRTInfo, pstDevPass);
}

void MI_SYS_IMPL_FinishOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32
                                   u32TargetChannelId)
{
    mi_sys_InternalChnOutputTaskInfo_t *pstCurOutputTask, *pstTmpOutputTask;
    MI_BOOL bProcessOutputTask = !pstRTInfo->bMainWorkerThread || !pstDevPass->async_output_thread_handle;

    if (bProcessOutputTask && !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist)) {
        CamOsTsemDown(&pstDevPass->output_task_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCurOutputTask, pstTmpOutputTask, &pstDevPass->output_finished_tasklist, list_in_work_queue) {
            if (u32TargetChannelId == (MI_U32)-1
                || u32TargetChannelId == pstCurOutputTask->pstChnPass->pstDevChn->u32ChannelId) {
                MI_SYS_ChnPass_t *pstChnPass = pstCurOutputTask->pstChnPass;
                MI_U32 u32InferFrameNumber = pstCurOutputTask->u32InferFrameNumber;
                MI_S64 s64TaskBufContentTimeStampInNS = pstCurOutputTask->s64TaskBufContentTimeStampInNS;

                CAM_OS_LIST_DEL(&pstCurOutputTask->list_in_work_queue);
                MI_SYS_IMPL_FinishAndReleaseOutputTask(pstRTInfo, pstCurOutputTask);
                MI_SYS_InferGraph_RecAction(pstRTInfo, pstChnPass, "FinDMADispatch", u32InferFrameNumber,
                                            (mi_sys_get_boot_time_in_ns() - s64TaskBufContentTimeStampInNS) / 1000);
            }
        }
        CamOsTsemUp(&pstDevPass->output_task_semlock);
    }
}

void MI_SYS_IMPL_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, MI_S32 s32ChnId)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON(10099, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(10100, s32PassId<0 || s32PassId>pstModDev->u32DevPassNum);
    pstDevPass = &pstModDev->astDevPass[s32PassId];
    pstDevPass->last_async_wakeup_event_NS = mi_sys_get_boot_time_in_ns();
    pstDevPass->u32ISRCnt++;
    if (pstDevPass->pstModDev->bEnableChnIsrCheck) {
        BUG_ON(s32ChnId < 0 && s32ChnId >= pstDevPass->pstModDev->u32DevChnNum);
        CamOsAtomicIncReturn(&pstDevPass->pstModDev->astDevChn[s32ChnId].chnIsrDone);
    }
    CamOsTcondSignalAll(&pstDevPass->input_thread_waitqueue);
    CamOsTcondSignalAll(&pstDevPass->output_thread_waitqueue);
}

void _MI_SYS_IMPL_ModuleIdToPrefixName(MI_ModuleId_e eModuleId, char *prefix_name)
{
    switch (eModuleId) {
    case E_MI_MODULE_ID_IVE:
        strcpy(prefix_name, "mi_ive");
        break;
    case E_MI_MODULE_ID_VDF:
        strcpy(prefix_name, "mi_vdf");
        break;
    case E_MI_MODULE_ID_VENC:
        strcpy(prefix_name, "mi_venc");
        break;
    case E_MI_MODULE_ID_RGN:
        strcpy(prefix_name, "mi_rgn");
        break;
    case E_MI_MODULE_ID_AI:
        strcpy(prefix_name, "mi_ai");
        break;
    case E_MI_MODULE_ID_AO:
        strcpy(prefix_name, "mi_ao");
        break;
    case E_MI_MODULE_ID_VIF:
        strcpy(prefix_name, "mi_vif");
        break;
    case E_MI_MODULE_ID_VPE:
        strcpy(prefix_name, "mi_vpe");
        break;
    case E_MI_MODULE_ID_VDEC:
        strcpy(prefix_name, "mi_vdec");
        break;
    case E_MI_MODULE_ID_SYS:
        strcpy(prefix_name, "mi_sys");
        break;
    case E_MI_MODULE_ID_FB:
        strcpy(prefix_name, "mi_fb");
        break;
    case E_MI_MODULE_ID_HDMI:
        strcpy(prefix_name, "mi_hdmi");
        break;
    case E_MI_MODULE_ID_DIVP:
        strcpy(prefix_name, "mi_divp");
        break;
    case E_MI_MODULE_ID_GFX:
        strcpy(prefix_name, "mi_gfx");
        break;
    case E_MI_MODULE_ID_VDISP:
        strcpy(prefix_name, "mi_vdisp");
        break;
    case E_MI_MODULE_ID_DISP:
        strcpy(prefix_name, "mi_disp");
        break;
    case E_MI_MODULE_ID_OS:
        strcpy(prefix_name, "mi_os");
        break;
    case E_MI_MODULE_ID_IAE:
        strcpy(prefix_name, "mi_iae");
        break;
    case E_MI_MODULE_ID_MD:
        strcpy(prefix_name, "mi_md");
        break;
    case E_MI_MODULE_ID_OD:
        strcpy(prefix_name, "mi_od");
        break;
    case E_MI_MODULE_ID_SHADOW:
        strcpy(prefix_name, "mi_shadow");
        break;
    case E_MI_MODULE_ID_WARP:
        strcpy(prefix_name, "mi_warp");
        break;
    case E_MI_MODULE_ID_UAC:
        strcpy(prefix_name, "mi_uac");
        break;
    case E_MI_MODULE_ID_LDC:
        strcpy(prefix_name, "mi_ldc");
        break;
    case E_MI_MODULE_ID_SD:
        strcpy(prefix_name, "mi_sd");
        break;
    case E_MI_MODULE_ID_PANEL:
        strcpy(prefix_name, "mi_panel");
        break;
    case E_MI_MODULE_ID_CIPHER:
        strcpy(prefix_name, "mi_cipher");
        break;
    case E_MI_MODULE_ID_SNR:
        strcpy(prefix_name, "mi_sensor");
        break;
    case E_MI_MODULE_ID_WLAN:
        strcpy(prefix_name, "mi_wlan");
        break;
    case E_MI_MODULE_ID_IPU:
        strcpy(prefix_name, "mi_ipu");
        break;
    case E_MI_MODULE_ID_MIPITX:
        strcpy(prefix_name, "mi_mipitx");
        break;
    default:
        DBG_ERR(10211, "fail,error!!!  eModuleId is %d ,bigger than E_MI_MODULE_ID_MAX=%d\n", eModuleId, E_MI_MODULE_ID_MAX);
        MI_SYS_BUG(10212);
        break;
    }
}

