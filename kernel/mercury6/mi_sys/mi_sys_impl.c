#include <linux/module.h>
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
#include "mi_sys_cust_heap_impl.h"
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
#include "mi_sys_mma_heap_impl.h"
#include "mi_sys_frc_impl.h"
#include "mi_syscfg_datatype.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "mi_sys_log_impl.h"
#include "mi_sys_directbufwrapper_heap.h"
#include "drv_proc_ext_k.h"
#include "mi_sys_hw_timer.h"
#include "mi_syscfg.h"
#include "drv_proc_ext.h"

#define MI_SYS_IMPL_SRC_FILE "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/interface/src/sys/../../../impl/sys/mi_sys_impl.c"

#define __MI_SYS_MAGIC_NUM__ 0x4d535953
#define __MI_SYS_DEVPASS_MAGIC_NUM__ 0x4d504153
#define __MI_SYS_DEVCHN_MAGIC_NUM__ 0x4d43484e
#define __MI_SYS_CHNPASS_MAGIC_NUM__ 0x4d434153
#define __MI_SYS_INPUTPORT_MAGIC_NUM__ 0x4d5f494e
#define __MI_SYS_OUTPORT_MAGIC_NUM__ 0x4d4f5554
#define __MI_SYS_ALLOCATOR_MAGIC_NUM__ 0x4d414c43
#define __MI_SYS_COLLECTION_MAGIC_NUM__ 0x4d434f4c
#define __MI_SYS_CMDQ_MAGIC_NUM__ 0x434d4451


#define MI_SYS_DBG_ON(lvl) \
    (MI_DEVICE_GetDebugLevel() >= (lvl) || MI_DEVICE_IsDebugFuncMatch(__FUNCTION__) \
     || MI_DEVICE_IsDebugFileMatch(MI_SYS_IMPL_SRC_FILE))

#define MI_SYS_PRINT_LEVEL(lvl, line, fmt, args...) \
    do { \
        if (MI_SYS_DBG_ON(lvl)) \
            MI_SYS_LOG_IMPL_PrintLog(fmt, __FUNCTION__, line, ##args); \
    } while (0)

#define DBG_ERR(line, fmt, args...) \
    MI_SYS_PRINT_LEVEL(MI_DBG_ERR, line, ASCII_COLOR_RED "[MI ERR ]: %s[%d]: " fmt ASCII_COLOR_END, ##args)
#define DBG_WRN(line, fmt, args...) \
    MI_SYS_PRINT_LEVEL(MI_DBG_WRN, line, ASCII_COLOR_YELLOW "[MI WRN ]: %s[%d]: " fmt ASCII_COLOR_END, ##args)
#define DBG_KMSG(line, fmt, args...) \
    MI_SYS_PRINT_LEVEL(MI_DBG_KMSG, line, ASCII_COLOR_GREEN "[MI INFO]: %s[%d]: " fmt ASCII_COLOR_END, ##args)
#define DBG_INFO(line, fmt, args...) \
    MI_SYS_PRINT_LEVEL(MI_DBG_INFO, line, ASCII_COLOR_GREEN "[MI INFO]:%s[%d]: " fmt ASCII_COLOR_END, ##args)
#define DBG_ENTER(line) \
    MI_SYS_PRINT_LEVEL(MI_DBG_API, line, ASCII_COLOR_BLUE ">>>%s[%d] \n" ASCII_COLOR_END)
#define DBG_EXIT_OK(line) \
    MI_SYS_PRINT_LEVEL(MI_DBG_API, line, ASCII_COLOR_BLUE "<<<%s[%d] \n" ASCII_COLOR_END)
#define DBG_EXIT_ERR(line, fmt, args...) \
    MI_SYS_PRINT_LEVEL(MI_DBG_ERR, line, ASCII_COLOR_RED "<<<%s[%d] " fmt ASCII_COLOR_END, ##args)

#define MI_SYS_BUG_ON(line, cond) \
    do { \
        if (unlikely(cond)) { \
            MI_COMMON_Print("[%s][%d]Case %s BUG ON!!!\n", __FUNCTION__, line, #cond); \
            BUG(); \
        } \
    } while (0)

#define MI_SYS_MEM_POISON(line, ptr, size) \
    do { \
        int cur_size; \
        unsigned long *local_ptr = (unsigned long *)(ptr); \
        for (cur_size = 0; cur_size < (int)(size); cur_size += sizeof(unsigned long)) \
            *local_ptr++ = (line); \
    } while (0)

#define MI_SYS_MAX_DEV_PASS_CNT 1
#define MI_SYS_MODULE_PREFIX_NAME_LENGTH 12
#define MI_SYS_THREAD_NAME_LENGTH 16
#define __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ 0x484d4d41
#define __MI_SYS_BUFINFO_MAGIC_NUM__ 0x4d4e000000000000ULL
#define INVALID_PHY_ADDR 0xFFFFFFFFUL
#define MI_SYS_MAGIC_NUM(u64BufInfo) ((u64BufInfo) & 0xffff000000000000ULL)
#define MI_SYS_BUFINFO_CHN_BUF(u64BufInfo) ((MI_BOOL)(((u64BufInfo) >> 15) & 0x1))
#define MI_SYS_INPUT_BUF_HANDLE_MIN 0x40
#define MI_SYS_INPUT_BUF_HANDLE_MAX 0x1fff
#define MI_SYS_OUTPUT_BUF_HANDLE_MIN 0x2000
#define MI_SYS_OUTPUT_BUF_HANDLE_MAX 0x3fff
#define MI_SYS_BUFINFO_MODDEV(u64BufInfo) ((MI_SYS_ModDev_t *)(unsigned long)(MI_U32)((u64BufInfo) >> 16))
#define MI_SYS_BUFINFO_CHNID(u64BufInfo) ((MI_U32)(((u64BufInfo) & 0x7fff) >> 9))
#define MI_SYS_CHN_BUFINFO(pstModDev, u32ChnId) \
    ((MI_U64)__MI_SYS_BUFINFO_MAGIC_NUM__ | ((MI_U64)(unsigned long)(pstModDev) << 16) | (1 << 15) \
     | ((u32ChnId) << 9))
extern CamOsMemCache_t g_miSysMmaAllocationCachep;
extern CamOsMemCache_t g_miSysChunkCachep;
extern CamOsMemCache_t g_miSysCustAllocationCachep;
extern CamOsMemCache_t g_miSysRingpoolRecordCachep;
extern struct CamOsListHead_t g_mmaHeapList;
extern CamOsTsem_t g_mmaListSemlock;
extern MI_BOOL g_mmuMmaEnable;
extern struct MMA_BootArgs_Config mma_config[MAX_MMA_AREAS];
extern int mstar_driver_boot_mma_buffer_num;
void _MI_SYS_IMPL_Proc_Sys_Debug_Register(void);
void _MI_SYS_IMPL_Proc_Sys_Debug_UnRegister(void);
extern int MI_SYS_Is_InsmodModule(const char *name) __attribute__((weak));
void _MI_SYS_MMU_Callback(unsigned int u32IrqStatus, unsigned short u16PhyAddrEntry, unsigned short u16ClientId, unsigned char u8IsWriteCmd);
extern CamOsTsem_t g_miSysMmaHeapPhyHashSemalock;
extern MI_BOOL g_bHwSupportMmu;
extern CamOsTsem_t g_miSysUserMapHashSemphore;
extern CamOsTsem_t g_miSysTsem_hw_timer;
extern CamOsSpinlock_t g_miSysspinlock_hw_timer;
extern CamOsCondition_t g_miSysRwLockWaitqueue;
extern CamOsSpinlock_t g_miSysRwSpinlock;
extern CamOsWorkQueue g_miSysWorkQueue;
extern CamOsWorkQueue gp_miCmdqWorkQueue;
extern int g_kprotectEnabled;
extern char *default_config_path;
#define MI_SYS_VERSION_STRING "Sigmastar Module mi_sys version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181528"
#define MI_SYS_MMA_HEAP_NAME_MAX_LEN 64
extern MI_SYS_DRV_HANDLE g_hSysDrv;
#define MI_SYS_IMI_PHY_ADDR_START 0x60000000ULL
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
MI_BOOL bInternalBusExchgmode(MI_SYS_BindType_e eBindType);
MI_BOOL bLowLatencyKickOff(MI_SYS_BindType_e eBindType);
static inline MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetOutputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
static inline MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
static inline MI_SYS_DevChn_t *_MI_SYS_IMPL_GetChannelByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId);
static inline char *mi_strndup(MI_U8 *pu8MMAHeapName, MI_U32 u32MaxLen);
inline void _MI_SYS_IMPL_UserPutInputPortBuf_Ref_CB(MI_SYS_BufRef_t *pstBufRef, void *pCBData);
inline void _MI_SYS_IMPL_OutputPortOnBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData);
inline void _MI_SYS_IMPL_InputPortOnPipeInBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData);
inline void _MI_SYS_IMPL_InputPortOnUserInjectBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData);
inline void _MI_SYS_IMPL_OutputUsrBufOnBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData);
inline MI_BOOL _MI_SYS_IMPL_IsUnmapVmallocAddr(void *pVirtAddr);
void _MI_SYS_IMPL_OnAllocationFreeCB(MI_SYS_BufferAllocation_t *allocation);
static inline void _MI_SYS_IMPL_Ouputport_wrapper_allocation_on_release(MI_SYS_BufferAllocation_t *pst_allocation);
MI_S32 _MI_SYS_IMPL_UnMmapUserVirAddr(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bFlushCache);
MI_S32 _MI_SYS_IMPL_MmapToUserVirAddr(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bFlushCache);
MI_S32 _MI_SYS_IMPL_Munmap_BufToUser(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bFlushCache);
MI_S32 _MI_SYS_IMPL_Mmap_BufToUser(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bCache, MI_BOOL bFlushCache);
MI_S32 MI_SYS_IMPL_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void **ppBufHandle, MI_BOOL bCache, MI_BOOL bFlushCache);
MI_S32 MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache);
static inline MI_S32 _MI_SYS_IMPL_CheckInputOutputBindCoherence(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort);
static inline MI_BOOL _MI_SYS_IMPL_CheckBufConfValid(MI_SYS_BufConf_t *pstBufConf);
static inline void _mi_sys_InitBufExtraConf(MI_SYS_FrameBufExtraConfig_t *pstFrameBufExtConf);
static void _MI_SYS_IMPL_SetPortBufName(MI_SYS_DevChn_t *pstDevChn, void *pstPort, MI_U8 type);
static inline void _MI_SYS_IMPL_InitInputPort(MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32PortIndex, MI_SYS_InputPort_t *pstInputPort);
MI_U32 MI_SYS_IMPL_GetNewPulseFifoInputQueueCnt(MI_SYS_InputPort_t *pstInputPort);
MI_U32 MI_SYS_IMPL_GetNextTodoPulseFifoInputQueueCnt(MI_SYS_InputPort_t *pstInputPort);
MI_U32 MI_SYS_IMPL_GetCurWorkingFifoInputQueueCnt(MI_SYS_InputPort_t *pstInputPort);
MI_U32 MI_SYS_IMPL_GetWorkingInputTaskCnt(MI_SYS_InputPort_t *pstInputPort);
MI_U32 MI_SYS_IMPL_GetLazzyRewindInputTaskCnt(MI_SYS_InputPort_t *pstInputPort);
MI_U32 MI_SYS_IMPL_GetWorkingOutputTaskCnt(MI_SYS_OutputPort_t *pstOutputPort);
MI_U32 MI_SYS_IMPL_GetFinishedOutputTaskCnt(MI_SYS_OutputPort_t *pstOutputPort);
MI_S32 _MI_SYS_IMPL_DeInitInputPort(MI_SYS_InputPort_t *pstInputPort);
MI_S32 _MI_SYS_IMPL_DeInitOutputPort(struct MI_SYS_OutputPort_s *pstOutputPort);
inline MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetInputportPeer(MI_SYS_InputPort_t *pstInputPort);
static inline MI_SYS_BindType_e _MI_SYS_IMPL_FilterBindTypePossibilityMask_NoLock(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BindType_e eBindTypeMask);
MI_S32 _MI_SYS_IMPL_BindChannelPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate, MI_SYS_BindType_e eBindTypeMask, MI_U32 u32BindParam, MI_BOOL bInternalBind);
void MI_SYS_IMPL_FlushRealTimeOutputBuf(MI_SYS_OutputPort_t *pstOutputPort, const char *caller);
void MI_SYS_IMPL_FlushRingOutputBuf(MI_SYS_InputPort_t *pstInputPort, const char *caller);
MI_S32 _MI_SYS_IMPL_UnBindChannelPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort);
static inline void _MI_SYS_IMPL_InitOutputPort(MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32PortIndex, MI_SYS_OutputPort_t *pstOutputPort);
MI_S32 _MI_SYS_IMPL_ReleaseOutputPort(MI_SYS_OutputPort_t *pstOutputPort);
static MI_S32 _MI_SYS_CreateThread(CamOsThread *pstTaskHandle, int (*pfnStartRoutine)(void *), void *pArg, char *szName);
static inline void _MI_SYS_DestroyThread(CamOsThread *pstTaskHandle);
static inline MI_S32 _MI_SYS_CreateDevPassThread(MI_SYS_ModDev_t *pstModDev);
static inline MI_S32 _MI_SYS_DestroyDevPassThread(MI_SYS_ModDev_t *pstModDev);
static inline MI_S32 _MI_SYS_IMPL_InitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev, mi_sys_DevPassOpsInfo_t *pstDevPassOps);
static MI_S32 _MI_SYS_IMPL_DeInitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev);
static inline MI_S32 _MI_SYS_IMPL_InitChnPass(MI_SYS_DevChn_t *pstDevChn, MI_S32 s32PassId, mi_sys_ModuleDevInfo_t *pstModuleInfo);
static inline void _MI_SYS_IMPL_DeInitChnPass(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_DevChn_t *pstDevChn);
MI_S32 _MI_SYS_IMPL_InitChannel(MI_SYS_DevChn_t *pstDevChn, MI_SYS_ModDev_t *pstModDev, mi_sys_ModuleDevInfo_t *pstModuleInfo);
void _MI_SYS_IMPL_DeinitChannel(MI_SYS_DevChn_t *pstDevChn);
static inline MI_BOOL _MI_SYS_IMPL_IsOutputPortEnabled(MI_SYS_OutputPort_t *pstOutputPort);
static inline MI_BOOL _MI_SYS_IMPL_IsInputPortEnabled(MI_SYS_InputPort_t *pstInputPort);
void _MI_SYS_IMPL_DupBufrefIntoDrvBkRefQueue(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufRef_t *pstBufRef);
void _MI_SYS_IMPL_DupBufrefIntoOutputFifoQueue(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufRef_t *pstBufRef);
void _MI_SYS_IMPL_DupBufrefIntoBindInQueue(MI_SYS_InputPort_t *pstIntputPort, MI_SYS_BufRef_t *pstBufRef);
void _MI_SYS_IMPL_DupBufrefIntoInjectQueue(MI_SYS_InputPort_t *pstIntputPort, MI_SYS_BufRef_t *pstBufRef);
static inline void _MI_SYS_IMPL_AddToListTail(MI_SYS_BufRef_t *pstBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence);
static inline void _MI_SYS_IMPL_AddToListHead(MI_SYS_BufRef_t *pstNewBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence);
MI_S32 _MI_SYS_IMPL_InputPortRewindBuf(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bDirectTask);
static inline void _MI_SYS_IMPL_FlushNReleaseBuf(MI_SYS_BufRef_t *pstBufRef);
static MI_S32 _MI_SYS_IMPL_InputPortFinishBuf(MI_SYS_BufRef_t *pstBufRef);
static MI_S32 _MI_SYS_IMPL_OutputPortRewindBuf(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bDirectTask);
static inline MI_S32 _MI_SYS_IMPL_CopyBufinfoFromUsr(MI_SYS_BufInfo_t *pstInternalBufInfo, MI_SYS_BufInfo_t *pstUsrBufInfo);
MI_SYS_BufRef_t *_MI_SYS_IMPL_AllocBufDefaultPolicy(struct MI_SYS_DevChn_s *pstDevChn, struct MI_SYS_BufConf_s *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, OnBufRefRelFunc onRelCB, void *pCBData, MI_U8 *buf_name);
MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortInfo(MI_SYS_ChnPort_t *pstChnPort);
MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetOutputPortInfo(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bNeedDefaultPrint);
inline MI_SYS_ModDev_t *_MI_SYS_IMPL_GetModDevInfoById(MI_ModuleId_e eModId, MI_U32 u32DevId);
inline MI_SYS_DevChn_t *_MI_SYS_IMPL_GetDevChnInfo(MI_U64 u64BufInfo);
MI_SYS_BufRef_t *_MI_SYS_IMPL_UserGetOutputPortBuf(MI_SYS_ChnPort_t *pstChnPort);
MI_S32 _MI_SYS_IMPL_MemCacheCreate(void);
MI_S32 _MI_SYS_IMPL_MemCacheDestroy(void);
static inline MI_S32 CreateIMIHeap(void);
static inline MI_S32 _MI_SYS_IMPL_MmaHeapInit(void);
static inline MI_S32 _MI_SYS_IMPL_MmaHeapExit(void);
MI_SYS_BufRef_t *_MI_SYS_IMPL_UserGetInputPortBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConfig, MI_S32 s32TimeOutMs);
static inline char *parese_Cmdline(char *str);
static MI_S32 parse_miuprotect_file(void);
static inline void _MI_SYS_IMPL_CheckLXMEMLen(void);
void MI_SYS_IMPL_Suspend(void);
MI_S32 MI_SYS_IMPL_Resume(void);
MI_S32 test_hw_timer(void *pUsrData);
MI_S32 MI_SYS_IMPL_Init(void);
MI_S32 MI_SYS_IMPL_Exit(void);
inline MI_S32 MI_SYS_IMPL_CheckExitReady(void);
MI_S32 MI_SYS_IMPL_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate);
MI_S32 MI_SYS_IMPL_BindChnPort2(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate, MI_SYS_BindType_e eBindType, MI_U32 u32BindParam);
inline MI_S32 MI_SYS_IMPL_BindAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId);
inline MI_S32 MI_SYS_IMPL_UnBindAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId);
static inline MI_S32 _MI_SYS_IMPL_UnBindAllChnPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId);
static inline MI_S32 _MI_SYS_IMPL_UnBindAllDevPasses(MI_SYS_ModDev_t *pstModDev);
MI_S32 MI_SYS_IMPL_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort);
MI_S32 MI_SYS_IMPL_GetChnPortFrameRate(MI_SYS_ChnPort_t *pstChnPort_t, MI_U32 *pu32InPortFrameRate, MI_U32 *pu32OutPortFrameRate);
MI_S32 MI_SYS_IMPL_EnsureOutportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U32 u32BkRefFifoDepth);
MI_S32 MI_SYS_IMPL_InjectBuf(MI_SYS_BUF_HANDLE handle, MI_SYS_ChnPort_t *pstChnInputPort);
MI_S32 MI_SYS_IMPL_GetVersion(MI_SYS_Version_t *pstVersion);
MI_S32 MI_SYS_IMPL_GetCurPts(MI_U64 *pu64Pts);
MI_S32 MI_SYS_IMPL_InitPtsBase(MI_U64 u64PtsBase);
MI_S32 MI_SYS_IMPL_SyncPts(MI_U64 u64Pts);
MI_S32 MI_SYS_IMPL_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCaChe);
MI_S32 MI_SYS_IMPL_Munmap(void *pVirtualAddress, MI_U32 u32Size);
MI_S32 MI_SYS_IMPL_FlushInvCache(void *va, MI_U32 u32Size);
MI_S32 MI_SYS_IMPL_Va2Pa(void *pVirAddr, MI_PHY *pPhyAddr);
MI_S32 MI_SYS_IMPL_SetReg(MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask);
MI_S32 MI_SYS_IMPL_GetReg(MI_U32 u32RegAddr, MI_U16 *pu16Value);
MI_S32 MI_SYS_IMPL_SetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U8 *pu8MMAHeapName);
MI_S32 MI_SYS_IMPL_GetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, void *data, MI_U32 u32Length);
MI_S32 MI_SYS_IMPL_GetBindbyDest(MI_SYS_ChnPort_t *pstChnInputPort, MI_SYS_ChnPort_t *pstChnOutputPort, MI_SYS_BindType_e *peBindType);
MI_S32 MI_SYS_IMPL_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth);
MI_S32 MI_SYS_IMPL_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 *pu32UserFrameDepth, MI_U32 *pu32BufQueueDepth);
MI_S32 MI_SYS_IMPL_EnableChnOutputPortLowLatency(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bEnable, MI_U32 u32Param);
MI_S32 MI_SYS_IMPL_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U32 u32ExtraFlags);
MI_S32 MI_SYS_IMPL_ChnDupBufHandle(MI_SYS_BUF_HANDLE srcBufHandle, MI_SYS_BUF_HANDLE *pDupTargetBufHandle);
MI_S32 MI_SYS_IMPL_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle);
MI_S32 MI_SYS_IMPL_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_S32 s32TimeOutMS, MI_U32 u32ExtraFlags);
MI_S32 MI_SYS_IMPL_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf);
inline MI_S32 mi_sys_hw_timer(void *pUsrData);
MI_S32 MI_SYS_IMPL_EnableUserPicture(MI_SYS_BUF_HANDLE BufHandle);
static int mi_sys_internal_user_picture_worker_thread(void *pData);
MI_S32 MI_SYS_IMPL_ChnInputPortSetUserPicture(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_UserPictureInfo_t *pstUserPictureInfo);
MI_S32 MI_SYS_IMPL_DisableUserPicture(MI_SYS_BUF_HANDLE BufHandle);
MI_S32 _MI_SYS_IMPL_ConfigDevChnPrivateMMAHeap(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize);
MI_S32 _MI_SYS_IMPL_ConfigChnPortBufPrivateMMAHeap(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_U32 u32ChnId, MI_U32 u32Port, MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize);
MI_S32 MI_SYS_IMPL_ConfigPrivateMMAPool(MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf, MI_U32 u32Caller);
MI_S32 MI_SYS_IMPL_PrivateDevChnHeapAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc);
MI_S32 MI_SYS_IMPL_PrivateDevChnHeapAlloc2(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc);
MI_S32 MI_SYS_IMPL_PrivateDevChnHeapFree(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY phyAddr);
MI_S32 MI_SYS_IMPL_PrivateDevChnHeapFree2(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_PHY phyAddr);
MI_S32 MI_SYS_IMPL_FreeUsrProcessBufByModule(MI_SYS_ModDev_t *pstModDev);
MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, struct proc_dir_entry *proc_dir_entry);
MI_S32 MI_SYS_IMPL_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle);
MI_S32 MI_SYS_IMPL_RegistCommand(MI_U8 *u8Cmd, MI_U8 u8MaxPara, MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *), MI_SYS_DRV_HANDLE hHandle);
static inline void _mi_sys_mergeBufExtraRequirement(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_SYS_FrameBufExtraConfig_t *pstSrcConf);
static inline void _mi_sys_setBufClearFlag(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_BOOL bClear);
static inline MI_SYS_FrameData_PhySignalType _MI_SYS_IMPL_GetFramePhySignalType(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_Allocator_t **ppstHWRingBufCusBufAllocator);
MI_S32 MI_SYS_IMPL_DebugSramInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline MI_S32 _MI_SYS_IMPL_OutputPortFinishBuf(mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask, MI_SYS_BufRef_t *pstBufRef);
static inline MI_PHY _MI_SYS_Pass_GetDirectBufPhyAddr(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U32 u32PortId, MI_BOOL bInputPort);
MI_SYS_DirectBufInfo_t *MI_SYS_IMPL_FindDirectBufInfoByAddr(MI_BOOL bInputPortId, MI_U32 u32PortId, MI_SYS_BufInfo_t *pstBufInfo);
static void _MI_SYS_IMPL_InputPortDirectBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData);
static void _MI_SYS_IMPL_OutputPortDirectBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData);
static inline void _MI_SYS_Pass_FillDirectBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bInputPort, MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U32 u32PortId);
static inline MI_S32 MI_SYS_IMPL_InsertDirectBufinfo(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_DirectBufInfo_t *pstDirectBufInfo);
static inline MI_U32 _MI_SYS_Pass_GetDirectBufSize(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U32 u32PortId, MI_BOOL bInputPort);
static inline MI_SYS_BufInfo_t *_MI_SYS_IMPL_GetDircetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_DirectBufInfo_t *pstDirectBufInfo);
MI_S32 MI_SYS_IMPL_DoDirectBufTask(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_S32 s32TimeOutMs);
static MI_SYS_BufInfo_t *_MI_SYS_IMPL_GetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufConf_t *pstBufConfig, MI_BOOL *pbBlockedByRateCtrl);
inline MI_S32 MI_SYS_IMPL_ExchangeBufInfo(MI_SYS_EXCHANGE_BUFINFO_TYPE_e eBufInfoType, MI_U64 u64Data, MI_U64 u64Private);
MI_BOOL MI_SYS_CheckSramFlagDone(MI_SYS_ModDev_t *pstMoveDev);
inline MI_S32 MI_SYS_FreeSramBuf(MI_SYS_ModDev_t *pCurModDev);
MI_S32 _MI_SYS_SyncShareSram(MI_SYS_ModDev_t *pCurModDev, MI_U32 u32RamSize, MI_BOOL *pbUseShareBuf);
void _MI_SYS_GetShareDevSramsize(MI_SYS_ModDev_t *pCurModDev, MI_U32 *pu32ShareDevNeedSize);
MI_S32 MI_SYS_PreAllocSramBuf(MI_SYS_ModDev_t *pCurModDev, MI_U32 u32RamSize, MI_BOOL bAllowPreemptionSram);
static MI_S32 _MI_SYS_IMPL_PrepareOutputTaskBuf(mi_sys_InternalChnInputTaskInfo_t *pstInputTask, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask, mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig);
static MI_S32 MI_SYS_IMPL_FinishAndReleaseOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask);
inline MI_S32 MI_SYS_IMPL_DropAndReleaseOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
static inline MI_S32 _MI_SYS_IMPL_FinishAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline MI_S32 _MI_SYS_IMPL_RewindAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
MI_S32 MI_SYS_IMPL_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo);
MI_S32 MI_SYS_IMPL_MmaAlloc_ByChn(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_U64 u64Private);
static inline MI_S32 _MI_SYS_IMPL_MmaAlloc_ByDev(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_U64 u64Private);
MI_S32 MI_SYS_IMPL_MmaAlloc(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr);
MI_S32 MI_SYS_IMPL_MmaFree(MI_PHY phyAddr);
void _MI_SYS_IMPL_ChnInnerBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData);
void *MI_SYS_IMPL_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache);
void MI_SYS_IMPL_UnVmap(void *pVirtAddr);
MI_S32 MI_SYS_IMPL_IsMmuMma(MI_BOOL *pbMmuMma);
static inline MI_BOOL _MI_SYS_IMPL_IsInputPortInInputTask(MI_SYS_InputPort_t *pstInputPort, mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
void MI_SYS_IMPL_FlushInputPortTasks(MI_SYS_InputPort_t *pstNextInputPort, const char *caller);
static inline MI_BOOL _MI_SYS_IMPL_IsOutputPortInOutputTask(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
MI_S32 MI_SYS_IMPL_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
MI_S32 MI_SYS_IMPL_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bIsBlock, MI_S32 s32TimeOutMs);
MI_S32 MI_SYS_IMPL_SetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_GetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_SetOutputPortBufForceAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL bForceAlloc);
MI_S32 MI_SYS_IMPL_SetOutputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear);
MI_S32 MI_SYS_IMPL_SetOutputPortUserFIFOBlockMode(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL mode);
MI_S32 MI_SYS_IMPL_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_GetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_SetInputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear);
MI_S32 MI_SYS_IMPL_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
MI_S32 MI_SYS_IMPL_SetInputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 u64SidebandMsg);
MI_S32 MI_SYS_IMPL_GetOutputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 *pu64SidebandMsg);
MI_S32 MI_SYS_IMPL_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bIsBlock, MI_S32 s32TimeOutMs);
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
static inline void _MI_SYS_IMPL_SetPollState(MI_SYS_OutputPort_t *pstOutputPort);
static MI_COMMON_PollFlag_e _MI_SYS_IMPL_PollFdState(MI_COMMON_PollFile_t *c);
static inline void _MI_SYS_IMPL_ReleaseFd(MI_COMMON_PollFile_t *c);
MI_S32 MI_SYS_IMPL_GetPollData(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate);
MI_S32 MI_SYS_IMPL_PutPollData(MI_S32 s32Fd);
MI_S32 MI_SYS_IMPL_GetFdFromChnPort(MI_SYS_ChnPort_t *pstChnPort, MI_S32 *s32Fd);
MI_S32 MI_SYS_IMPL_SetFdToChnPort(MI_SYS_ChnPort_t *pstChnPort, MI_S32 s32Fd);
MI_PHY MI_SYS_IMPL_Cpu2Miu_BusAddr(MI_PHY cpu_addr);
MI_PHY MI_SYS_IMPL_Miu2Cpu_BusAddr(MI_PHY miu_phy_addr);
MI_SYS_BufferAllocation_t *MI_SYS_IMPL_AllocMMALowLevelBufAllocation(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_SYS_BufConf_t *pstBufConfig);
MI_U32 MI_SYS_IMPL_Gfx_Ops_Callback(mi_sys_ModuleDevGfxOps_t *ops);
static inline void _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(MI_SYS_DevPass_t *pstDevPass, mi_sys_DevPassRTInfo_t *pstRTInfo, MI_BOOL bForceFlush);
static inline MI_BOOL _MI_SYS_AddDevPassToLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnInputTaskInfo_t *pstInputTask, MI_U32 u32InferFrameNumber, MI_S64 s64TaskBufContentTimeStampInNS);
static inline void _MI_SYS_RemoveDevPassFromLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass);
static inline MI_U16 _MI_SYS_IMPL_GetNextSWFence(mi_sys_DevPassRTInfo_t *pstRTInfo);
static inline MI_BOOL _MI_SYS_IMPL_IsInputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline MI_BOOL _MI_SYS_IMPL_IsOutputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
static inline MI_BOOL _MI_SYS_IMPL_InputTaskMayHang(mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline MI_BOOL _MI_SYS_IMPL_OutputTaskMayHang(mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
void MI_IMPL_Notify_PulseBufReady(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);
static inline void _MI_IMPL_Poll_PulseBufReady(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);
static mi_sys_TaskStatus_e _MI_SYS_KickOff_InputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline mi_sys_InternalChnInputTaskInfo_t *_MI_SYS_IMPL_BuildChnInputTask(MI_SYS_DevPass_t *pstDevPass, MI_S64 s64LEKickoffTimeInNS, MI_U32 u32ChannelId, MI_U32 u32InferFrameNumber);
static inline MI_BOOL _MI_SYS_DEVCHN_HWRING(MI_SYS_DevPass_t *pstDevPass, MI_U32 u32ChannelId);
static inline MI_BOOL MI_IMPL_KickOff_DevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId, MI_U32 u32PendingInputTaskQuota, MI_BOOL bNeedToPreProcessInqueueTasks);
MI_BOOL MI_IMPL_KickOff_SyncInferenced_DevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId);
static inline void _MI_SYS_RescursivelyKickoffDMABasedSyncInferOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo);
static inline void _MI_SYS_ProcessDelayTasks_n_KickOff(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstAsyncOutputTask);
MI_S32 MI_SYS_IMPL_EnqueueBufToInputPort(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_BufRef_t *pstBufRef, MI_SYS_InputPort_t *pstCurInputPort, MI_SYS_OutputPort_t *pstPearOutputPort, MI_BOOL bFromUsrInject);
static void MI_SYS_IMPL_ApplyNewFifoBufsToNextToDoQueue(MI_SYS_DevPass_t *pstDevPass, MI_BOOL bDropLastPendingTasks);
static inline void MI_SYS_IMPL_ApplyNextToDoPulseToCurWorkingQueue(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_BOOL bNeedToBarrier);
static inline MI_BOOL _MI_SYS_IMPL_IsChnOuputPortUsed(MI_SYS_ChnPass_t *pstChnPass);
static inline void _MI_SYS_UpdateDevChnVirtRunCount(MI_SYS_ModDev_t *pstModDev, MI_SYS_DevChn_t *pstDevChn);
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
static MI_BOOL _MI_SYS_IMPL_CheckDevHasJobs(MI_SYS_ModDev_t *pstCurModDev);
static inline MI_U32 _MI_SYS_IMPL_CheckUsePreDevOldSramTaskDone(MI_SYS_ModDev_t *pstCurModDev);
static inline MI_U32 _MI_SYS_IMPL_CheckUseOldSramTaskDone(MI_SYS_ModDev_t *pstCurModDev);
void MI_SYS_IMPL_DequeueInputOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);
inline void MI_SYS_IMPL_FinishOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId);
void MI_SYS_IMPL_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, MI_S32 s32ChnId);
MI_S32 MI_SYS_IMPL_FreeUsrProcessBufById(MI_S32 s32Pid);
MI_S32 MI_SYS_IMPL_GetModuleMMaHeapName(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize);
void _MI_SYS_IMPL_ModuleIdToPrefixName(MI_ModuleId_e eModuleId, char *prefix_name);
inline MI_S32 MI_SYS_IMPL_FreeMMAPReservedArea(MI_U8 *pMMAPReserverAreaName);
MI_S32 MI_SYS_IMPL_FreeMmaHeap(MI_U32 *u32FreeMmaPageNum);
static MI_S32 _MI_SYS_IMPL_FreeMmaHeap(MI_U8 **pszArg, MI_U32 *u32FreeMemPageNum);
static MI_S32 _MI_SYS_IMPL_FreeLogoMem(MI_U8 **pszArg, MI_U32 *u32FreeMemPageNum);
static inline MI_S32 _MI_SYS_IMPL_ForceDropAllBufInQueue(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);
MI_S32 MI_SYS_IMPL_SetOuputPortDepthForDebug(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_IMPL_SetModuleDevWorkThreadPriority(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_IMPL_DumpAllModuleInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *private);
static MI_S32 _MI_SYS_IMPL_file_show(struct seq_file *m, void *v);
static int _MI_SYS_IMPL_FreeLxMem_open(struct inode *inode, struct file *filp);
static MI_S32 _MI_SYS_IMPL_FreeLxMem_write(struct file *filp, const char *buf, MI_U32 size, loff_t *off);

CamOsMemCache_t g_miSysBufrefCachep;
CamOsMemCache_t mi_sys_outputtaskinfo_cachep;
CamOsMemCache_t mi_sys_inputtaskinfo_cachep;
CamOsMemCache_t g_miSysBufhandledataCachep;

static bool bEnableMmuPool;
module_param(bEnableMmuPool, bool, 0644);
MODULE_PARM_DESC(bEnableMmuPool, "enable/disable mmu pool");

struct CamOsListHead_t mi_sys_global_dev_list;
CamOsTsem_t mi_sys_global_dev_list_semlock;
CamOsTsem_t g_miSysGlobalSramInfo;
CamOsCondition_t mi_sys_SramWaitCond;

static MI_U64 g_ptsBase;
static MI_U64 g_ptsBaseMonoUs;

static int gSysInitCount;

MI_BOOL g_bSramChange;

static struct CamOsListHead_t mi_sys_module_pri_mma_heap_dev_list[E_MI_MODULE_ID_MAX];
static CamOsMutex_t g_miSysModulePriMmaHeapDevListMute[E_MI_MODULE_ID_MAX];

static struct CamOsListHead_t mi_sys_module_output_pri_mma_heap_dev_list[E_MI_MODULE_ID_MAX];
static CamOsMutex_t g_miSysModuleOutputPriMmaHeapDevListMute[E_MI_MODULE_ID_MAX];

static struct CamOsListHead_t mi_sys_user_getbuf_info_list;
static CamOsMutex_t g_miSysUserGetbufInfoListMute;
static CamOsIdr_t g_miSysBufHandleIdr;

static struct CamOsListHead_t mi_sys_direct_buf_info_list;
static CamOsMutex_t g_miSysDirectBufInfoListMute;

static CamOsTsem_t mi_sys_global_devLastCmdqLock;
static CamOsTsem_t g_miSysGlobalSysInit;

static mi_sys_Allocator_t *g_miSysPstDirectBufAllocator;

MI_SYS_FreeLxMem_Cmd_t g_pstFreeLxMemCmdTbl[2] = {
    {"mmaheap2free", 0, _MI_SYS_IMPL_FreeMmaHeap, {NULL}},
    {"logo2free", 1, _MI_SYS_IMPL_FreeLogoMem, {NULL}},
};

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

    if (value1 >= value2)
    {
        num1 = value1;
        num2 = value2;
    }
    else
    {
        num1 = value2;
        num2 = value1;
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

static inline MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetOutputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(274, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(275, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
    MI_SYS_BUG_ON(276, u32ChnId >= pstModDev->u32DevChnNum);

    DBG_INFO(278, "u32ChnId:%d, s32PassId:%d, u32PortId:%d\n", u32ChnId, s32PassId, u32PortId);

    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON(281, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(282, pstModDev->u32DevPassNum < 1);

    if (s32PassId < 0)
    {
        s32PassId = pstModDev->u32DevPassNum - 1;
    }
    else
    {
        MI_SYS_BUG_ON(290, s32PassId >= pstModDev->u32DevPassNum);
    }

    pstChnPass = &pstDevChn->astChnPass[s32PassId];
    MI_SYS_BUG_ON(294, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(295, u32PortId >= pstChnPass->u32OutputPortNum);

    pstOutputPort = &pstChnPass->pstOutputPorts[u32PortId];
    MI_SYS_BUG_ON(298, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    return pstOutputPort;
}

static inline MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(311, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(312, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
    MI_SYS_BUG_ON(313, u32ChnId >= pstModDev->u32DevChnNum);

    DBG_INFO(315, "u32ChnId:%d, s32PassId:%d, u32PortId:%d\n", u32ChnId, s32PassId, u32PortId);

    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON(318, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(320, pstModDev->u32DevPassNum < 1);

    if (s32PassId < 0)
    {
        s32PassId = 0;
    }
    else
    {
        MI_SYS_BUG_ON(328, s32PassId >= pstModDev->u32DevPassNum);
    }

    pstChnPass = &pstDevChn->astChnPass[s32PassId];
    MI_SYS_BUG_ON(332, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(333, u32PortId >= pstChnPass->u32InputPortNum);

    pstInputPort = &pstChnPass->pstInputPorts[u32PortId];
    MI_SYS_BUG_ON(336, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    return pstInputPort;
}

static inline MI_SYS_DevChn_t *_MI_SYS_IMPL_GetChannelByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId)
{
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(346, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(347, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
    MI_SYS_BUG_ON(348, u32ChnId >= pstModDev->u32DevChnNum);

    DBG_INFO(350, "u32ChnId:%d\n", u32ChnId);

    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON(352, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);

    return pstDevChn;
}

static inline char *mi_strndup(MI_U8 *pu8MMAHeapName, MI_U32 u32MaxLen)
{
    MI_U32 len;
    char *duplicatedName;

    len = strlen((char *)pu8MMAHeapName);
    if (len >= u32MaxLen)
        len = u32MaxLen;

    duplicatedName = CamOsMemAlloc(len + 1);
    if (!duplicatedName)
    {
        DBG_ERR(367, " fail\n");
        return NULL;
    }

    memcpy(duplicatedName, pu8MMAHeapName, len);
    duplicatedName[len] = '\0';

    return duplicatedName;
}

typedef void (*AllocationOnReleaseCB)(struct MI_SYS_BufferAllocation_s *);

inline void _MI_SYS_IMPL_UserPutInputPortBuf_Ref_CB(MI_SYS_BufRef_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(385, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    val = CamOsAtomicDecReturn(&pstInputPort->usrLockedInjectBufCnt);
    MI_SYS_BUG_ON(389, val < 0);
    CamOsConditionWakeUpAll(&pstInputPort->inputBufCntWaitqueue);
}

inline void _MI_SYS_IMPL_OutputPortOnBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData)
{
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pCBData;

    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
        return;

    if (CamOsAtomicDecReturn(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt) == 0)
        CamOsConditionWakeUpAll(&pstOutputPort->stTcondWaitBufClear);
}

inline void _MI_SYS_IMPL_InputPortOnPipeInBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(402, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    val = CamOsAtomicDecReturn(&pstInputPort->usrInputPortBufQueuePipeInBufCnt);
    MI_SYS_BUG_ON(406, val < 0);
    if (val + CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt) == 0)
        CamOsConditionWakeUpAll(&pstInputPort->stTcondWaitBufClear);
}

inline void _MI_SYS_IMPL_InputPortOnUserInjectBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(412, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    val = CamOsAtomicDecReturn(&pstInputPort->usrInputPortBufQueueInjectBufCnt);
    MI_SYS_BUG_ON(416, val < 0);
    CamOsConditionWakeUpAll(&pstInputPort->inputBufCntWaitqueue);
    if (val + CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt) == 0)
        CamOsConditionWakeUpAll(&pstInputPort->stTcondWaitBufClear);
}

inline void _MI_SYS_IMPL_OutputUsrBufOnBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pCBData;

    MI_SYS_BUG_ON(425, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    val = CamOsAtomicDecReturn(&pstOutputPort->usrLockedBufCnt);
    MI_SYS_BUG_ON(430, val < 0);
}

inline MI_BOOL _MI_SYS_IMPL_IsUnmapVmallocAddr(void *pVirtAddr)
{
    MI_VIRT virtAddr = (MI_VIRT)pVirtAddr;

    if (virtAddr >= VMALLOC_START && virtAddr < VMALLOC_END && !vmalloc_to_page(pVirtAddr))
    {
        DBG_ERR(440, "In %s, output struct pointer unmap, maybe you meet race condition between dev unregister & buf release!!!\n",
                __FUNCTION__);
        return TRUE;
    }

    return FALSE;
}

void _MI_SYS_IMPL_OnAllocationFreeCB(MI_SYS_BufferAllocation_t *allocation)
{
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)allocation->private2;
    MI_SYS_BufInfo_t *pstBufInfo = &allocation->stBufInfo;
    void *pVirtAddr;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ModDev_t *pstModDev;
    MI_BOOL bNeedWakeupWorkThread;
    mi_sys_BindChnPort_t stChnPort;

    MI_SYS_BUG_ON(477, !pstOutputPort);
    MI_SYS_BUG_ON(478, !pstBufInfo);

    if (_MI_SYS_IMPL_IsUnmapVmallocAddr(pstOutputPort))
        return;

    if (pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_ERR(487, "In %s, output magic number[0x%08x] incorrect, maybe you meet race condition between dev unregister & buf release!!!\n",
                __FUNCTION__, pstOutputPort->u32MagicNumber);
        return;
    }

    MI_SYS_BUG_ON(497, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevPass = pstOutputPort->pstDevPass;
    pstDevChn = pstOutputPort->pstChnPass->pstDevChn;
    MI_SYS_BUG_ON(501, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    pstModDev = pstDevChn->pstModDev;
    MI_SYS_BUG_ON(504, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    if (pstDevPass->stPassOpsInfo.OnOutputPortBufRelease)
    {
        stChnPort.eModId = pstModDev->eModuleId;
        stChnPort.u32DevId = pstModDev->u32DevId;
        stChnPort.u32ChnId = pstDevChn->u32ChannelId;
        stChnPort.u32PortId = pstOutputPort->u32PortId;
        stChnPort.u32PassId = pstOutputPort->pstChnPass->s32PassId;
        MI_SYS_BUG_ON(513, stChnPort.u32PortId < 0 || stChnPort.u32PortId >= MI_SYS_MAX_OUTPUT_PORT_CNT);

        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_META)
        {
            pVirtAddr = allocation->ops.vmap_kern(allocation);
            MI_SYS_BUG_ON(517, !pVirtAddr);
            pstBufInfo->stMetaData.pVirAddr = pVirtAddr;
        }

        pstDevPass->stPassOpsInfo.OnOutputPortBufRelease(pstModDev, &stChnPort, pstBufInfo);

        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_META)
        {
            allocation->ops.vunmap_kern(allocation);
            pstBufInfo->stMetaData.pVirAddr = NULL;
        }
    }

    bNeedWakeupWorkThread = CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf) >= pstOutputPort->u32OutputPortBufCntQuota;
    CamOsAtomicDecReturn(&pstOutputPort->totalOutputPortInUsedBuf);
    if (bNeedWakeupWorkThread)
    {
        CamOsConditionWakeUpAll(&pstOutputPort->pstDevPass->input_thread_waitqueue);
        CamOsConditionWakeUpAll(&pstOutputPort->pstDevPass->output_thread_waitqueue);
    }
}

static inline void _MI_SYS_IMPL_Ouputport_wrapper_allocation_on_release(MI_SYS_BufferAllocation_t *pst_allocation)
{
    AllocationOnReleaseCB func = (AllocationOnReleaseCB)pst_allocation->private1;

    MI_SYS_BUG_ON(547, pst_allocation->ops.OnRelease != _MI_SYS_IMPL_Ouputport_wrapper_allocation_on_release);
    MI_SYS_BUG_ON(548, func == NULL);

    pst_allocation->ops.OnRelease = func;
    _MI_SYS_IMPL_OnAllocationFreeCB(pst_allocation);
    pst_allocation->ops.OnRelease(pst_allocation);
}

MI_S32 _MI_SYS_IMPL_UnMmapUserVirAddr(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bFlushCache)
{
    DBG_INFO(557, "pstBufRef:%p\n", pstBufRef);

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (bFlushCache && pstBufRef->bufinfo.stRawData.u32BufSize)
            MI_SYS_IMPL_FlushInvCache(pstBufRef->bufinfo.stRawData.pVirAddr, pstBufRef->bufinfo.stRawData.u32BufSize);
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;

        /* Each plane is its own mapping with its own size. Read as one frame,
         * u32BufSize is the high half of the second plane's u64FrameId, the
         * write DMA it was captured by: 64 MB for the second sensor. */
        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            MI_SYS_FrameDataSubPlane_t *pstSubPlane = &pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i];

            if (bFlushCache && pstSubPlane->u32BufSize)
                MI_SYS_IMPL_FlushInvCache(pstSubPlane->pVirAddr[0], pstSubPlane->u32BufSize);
        }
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
        pstBufRef->bufinfo.stMetaData.pVirAddr = NULL;
        pstBufRef->bufinfo.stMetaData.pVirAddr = pstBufRef->pstBufAllocation->ops.vmap_kern(pstBufRef->pstBufAllocation);
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;

        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[0] = NULL;
            pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[1] = NULL;
        }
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

    if (!pstBufRef->pstBufAllocation)
    {
        DBG_ERR(616, "Not allowed call _MI_SYS_IMPL_MmapToUserVirAddr in realtime mode!\n");
        MI_SYS_BUG_ON(617, !pstBufRef->pstBufAllocation);
    }

    pVirAddr = pstBufRef->pstBufAllocation->ops.map_user(pstBufRef->pstBufAllocation);
    if (!pVirAddr)
    {
        DBG_ERR(624, "failed to map va for pid %d\n");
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
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;
        unsigned long *pUsrVirAddr = (unsigned long *)pVirAddr;

        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            MI_SYS_FrameDataSubPlane_t *pstSubPlane = &pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i];

            if (bFlushCache && pstSubPlane->u32BufSize)
                MI_SYS_IMPL_FlushInvCache((void *)pUsrVirAddr[i], pstSubPlane->u32BufSize);
            pstSubPlane->pVirAddr[0] = (void *)pUsrVirAddr[i];
            if (pUsrVirAddr[i] && pstSubPlane->phyAddr[1])
            {
                u64Offset = pstSubPlane->phyAddr[1] - pstSubPlane->phyAddr[0];
                pstSubPlane->pVirAddr[1] = (void *)(pUsrVirAddr[i] + (unsigned long)u64Offset);
            }
        }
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

    DBG_EXIT_OK(681);
    return MI_SUCCESS;
}

MI_S32 _MI_SYS_IMPL_Munmap_BufToUser(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bFlushCache)
{
    void *pVirAddr;
    MI_U32 u32BufSize;

    DBG_INFO(694, "pstBufRef:%p\n", pstBufRef);

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW || pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        pVirAddr = pstBufRef->bufinfo.stRawData.pVirAddr;
        u32BufSize = pstBufRef->bufinfo.stRawData.u32BufSize;
    }
    else
    {
        pVirAddr = pstBufRef->bufinfo.stFrameData.pVirAddr[0];
        u32BufSize = pstBufRef->bufinfo.stFrameData.u32BufSize;
    }

    if (!pVirAddr)
    {
        DBG_ERR(715, "pVirAddr == NULL\n");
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

MI_S32 _MI_SYS_IMPL_Mmap_BufToUser(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bCache, MI_BOOL bFlushCache)
{
    MI_U64 u64Offset;
    void *pVirAddr = NULL;
    MI_PHY phyAddr;
    MI_U32 u32BufSize;

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW || pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        phyAddr = pstBufRef->bufinfo.stRawData.phyAddr;
        u32BufSize = pstBufRef->bufinfo.stRawData.u32BufSize;
        MI_SYS_IMPL_Mmap(phyAddr, u32BufSize, &pVirAddr, bCache);
        pstBufRef->bufinfo.stRawData.pVirAddr = pVirAddr;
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
            pstBufRef->bufinfo.stFrameData.pVirAddr[1] = (void *)((unsigned long)pVirAddr + (unsigned long)u64Offset);
            if (pstBufRef->bufinfo.stFrameData.phyAddr[2])
            {
                u64Offset = pstBufRef->bufinfo.stFrameData.phyAddr[2] - pstBufRef->bufinfo.stFrameData.phyAddr[0];
                pstBufRef->bufinfo.stFrameData.pVirAddr[2] = (void *)((unsigned long)pVirAddr + (unsigned long)u64Offset);
            }
        }
    }

    if (!pVirAddr)
    {
        DBG_ERR(791, "pVirAddr == NULL\n");
        return MI_ERR_SYS_FAILED;
    }

    if (bFlushCache)
        MI_SYS_IMPL_FlushInvCache(pVirAddr, u32BufSize);

    DBG_EXIT_OK(800);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void **ppBufHandle, MI_BOOL bCache, MI_BOOL bFlushCache)
{
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_BufHandleIdrData_t *phBufIdrData;

    phBufIdrData = CamOsMemCacheAlloc(&g_miSysBufhandledataCachep);
    if (!phBufIdrData)
    {
        DBG_ERR(813, "Malloc BufIdr Faild\n");
        return MI_ERR_SYS_NOMEM;
    }

    DBG_INFO(817, "pstBufInfo:%p\n", pstBufInfo);
    pstBufRef = CAM_OS_CONTAINER_OF(pstBufInfo, MI_SYS_BufRef_t, bufinfo);
    if (!pstBufRef)
    {
        CamOsMemCacheFree(&g_miSysBufhandledataCachep, phBufIdrData);
        DBG_ERR(822, "Get BufRef Faild\n");
        return MI_ERR_SYS_NOBUF;
    }

    phBufIdrData->eBufType = E_MI_SYS_IDR_BUF_TYPE_MMAP_TO_USER_SPACE;
    phBufIdrData->pstBufRef = pstBufRef;
    phBufIdrData->miSysDrvHandle = miSysDrvHandle;
    phBufIdrData->u64BufInfo = 0;

    if (_MI_SYS_IMPL_Mmap_BufToUser(pstBufRef, bCache, bFlushCache) != MI_SUCCESS)
    {
        CamOsMemCacheFree(&g_miSysBufhandledataCachep, phBufIdrData);
        DBG_ERR(835, "Mmap To User Vir Addr Faild\n");
        return MI_ERR_SYS_FAILED;
    }

    *ppBufHandle = phBufIdrData;
    DBG_INFO(840, "ppBufHandle:%p\n", *ppBufHandle);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache)
{
    MI_SYS_BufHandleIdrData_t *pstBufHandleData = (MI_SYS_BufHandleIdrData_t *)pBufHandle;

    DBG_INFO(849, "pstBufHandleData:%p\n", pstBufHandleData);
    MI_SYS_BUG_ON(850, pstBufHandleData->miSysDrvHandle != miSysDrvHandle);
    MI_SYS_BUG_ON(851, pstBufHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_MMAP_TO_USER_SPACE);

    if (_MI_SYS_IMPL_Munmap_BufToUser(pstBufHandleData->pstBufRef, bFlushCache) != MI_SUCCESS)
    {
        DBG_ERR(855, "unmmap buf to user faild\n");
        return MI_ERR_SYS_FAILED;
    }

    *ppstBufInfo = &pstBufHandleData->pstBufRef->bufinfo;
    DBG_INFO(860, "bufinfo:0x%x\n", *ppstBufInfo);
    CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstBufHandleData);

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
            MI_SYS_BUG_ON(880, pstInputportCur->pstBindPeerOutputPort != pstOutputPort);
            find = 1;
            break;
        }
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

    MI_SYS_BUG_ON(886, find == 0);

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
        case E_MI_SYS_BUFDATA_MULTIPLANE:
            if (pstBufConf->stMultiPlaneCfg.stFrameCfg.u16Width && pstBufConf->stMultiPlaneCfg.stFrameCfg.u16Height
                && pstBufConf->stMultiPlaneCfg.stFrameCfg.eFrameScanMode < E_MI_SYS_FRAME_SCAN_MODE_MAX
                && pstBufConf->stMultiPlaneCfg.stFrameCfg.eFormat < E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
                ret = TRUE;
            break;
        default:
            break;
    }

    return ret;
}

static inline void _mi_sys_InitBufExtraConf(MI_SYS_FrameBufExtraConfig_t *pstFrameBufExtConf)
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

    MI_SYS_BUG_ON(947, !pstDevChn || !pstPort);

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

static inline void _MI_SYS_IMPL_InitInputPort(MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32PortIndex, MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(970, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);

    memset(pstInputPort, 0, sizeof(*pstInputPort));
    mi_sys_init_buf_queue(&pstInputPort->stDumpBindInBufQueue, pstChnPass->pstDevChn->pstModDev->eModuleId,
                          MI_SYS_QUEUE_ID_BIND_INPUT, pstChnPass->pstDevChn->pstModDev->u32DevId,
                          pstChnPass->pstDevChn->u32ChannelId, pstChnPass->s32PassId, u32PortIndex, 0);
    mi_sys_init_buf_queue(&pstInputPort->stDumpInjectBufQueue, pstChnPass->pstDevChn->pstModDev->eModuleId,
                          MI_SYS_QUEUE_ID_USR_INJECT, pstChnPass->pstDevChn->pstModDev->u32DevId,
                          pstChnPass->pstDevChn->u32ChannelId, pstChnPass->s32PassId, u32PortIndex, 0);
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->stBindRelationShipList);
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->cur_working_input_queue);
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->direct_input_queue);
    pstInputPort->pstBindPeerOutputPort = NULL;
    pstInputPort->bPortEnable = FALSE;
    pstInputPort->u32MagicNumber = __MI_SYS_INPUTPORT_MAGIC_NUM__;
    pstInputPort->u32PortId = u32PortIndex;
    pstInputPort->u64SidebandMsg = 0;
    pstInputPort->pstCusBufAllocator = NULL;
    pstInputPort->bEnableUserPicture = FALSE;
    CamOsAtomicSet(&pstInputPort->usrLockedInjectBufCnt, 0);
    CamOsAtomicSet(&pstInputPort->usrInputPortBufQueueInjectBufCnt, 0);
    CamOsAtomicSet(&pstInputPort->usrInputPortBufQueuePipeInBufCnt, 0);
    CamOsTsemInit(&pstInputPort->stPortStateSemlock, 1);
    CamOsConditionInit(&pstInputPort->stTcondWaitBufClear);
    CamOsConditionInit(&pstInputPort->inputBufCntWaitqueue);
    pstInputPort->stBindParam.u32HWRingLineCnt = 0;
    pstInputPort->bBindValid = FALSE;
    _MI_SYS_IMPL_SetPortBufName(pstChnPass->pstDevChn, pstInputPort, 0);
    pstInputPort->pstChnPass = pstChnPass;
    pstInputPort->pstDevPass = pstChnPass->pstDevPass;
    _mi_sys_InitBufExtraConf(&pstInputPort->stInputBufExtraConf);
    MI_SYS_IMPL_InitInputPortFRC(pstInputPort);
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

static MI_S32 _MI_SYS_IMPL_AddBufHandle(MI_SYS_BufHandleIdrData_t *pstHandleData, MI_SYS_BUF_HANDLE *pBufHandle)
{
    MI_BOOL bInput = pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT;

    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    pstHandleData->s32BufHandle = CamOsIdrAlloc(&g_miSysBufHandleIdr, pstHandleData, bInput ? MI_SYS_INPUT_BUF_HANDLE_MIN : MI_SYS_OUTPUT_BUF_HANDLE_MIN,
                                                bInput ? MI_SYS_INPUT_BUF_HANDLE_MAX : MI_SYS_OUTPUT_BUF_HANDLE_MAX);
    if (pstHandleData->s32BufHandle < 0)
    {
        CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
        return MI_ERR_SYS_NOMEM;
    }
    *pBufHandle = pstHandleData->s32BufHandle;
    CAM_OS_LIST_ADD(&pstHandleData->list, &mi_sys_user_getbuf_info_list);
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
    return MI_SUCCESS;
}

static void _MI_SYS_IMPL_DetachBufHandleNolock(MI_SYS_BufHandleIdrData_t *pstHandleData)
{
    if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT || pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
        CamOsIdrRemove(&g_miSysBufHandleIdr, pstHandleData->s32BufHandle);
    CAM_OS_LIST_DEL(&pstHandleData->list);
}

static MI_SYS_BufHandleIdrData_t *_MI_SYS_IMPL_FindBufHandle(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_IDR_BUF_TYPE_e eBufType, MI_BOOL bDetach)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;

    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    pstHandleData = CamOsIdrFind(&g_miSysBufHandleIdr, BufHandle);
    if (pstHandleData && pstHandleData->eBufType != eBufType)
        pstHandleData = NULL;
    if (pstHandleData && bDetach)
        _MI_SYS_IMPL_DetachBufHandleNolock(pstHandleData);
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
    return pstHandleData;
}

static void _MI_SYS_IMPL_FreeBufHandleData(MI_SYS_BufHandleIdrData_t *pstHandleData)
{
    MI_SYS_MEM_POISON(5426, pstHandleData, sizeof(*pstHandleData));
    CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstHandleData);
}

static void _MI_SYS_IMPL_StopUserPicture(MI_SYS_BufHandleIdrData_t *pstHandleData);

static void _MI_SYS_IMPL_ReleaseBufHandleData(MI_SYS_BufHandleIdrData_t *pstHandleData)
{
    if (pstHandleData->pstUserPictureWorkThreadInfo)
        _MI_SYS_IMPL_StopUserPicture(pstHandleData);
    if (pstHandleData->u32ExtraFlags & MI_SYS_MAP_VA)
        _MI_SYS_IMPL_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
    mi_sys_release_bufref(pstHandleData->pstBufRef);
    _MI_SYS_IMPL_FreeBufHandleData(pstHandleData);
}

static void _MI_SYS_IMPL_ReleasePortBufHandles(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_IDR_BUF_TYPE_e eBufType, CamOsAtomic_t *pstLockedCnt)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_BufHandleIdrData_t *pstHandleDataTmp;
    struct CamOsListHead_t stRemoveList;
    int i;

    CAM_OS_INIT_LIST_HEAD(&stRemoveList);
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &mi_sys_user_getbuf_info_list, list)
    {
        if (pstHandleData->eBufType == eBufType
            && pstHandleData->stChnPort.eModId == pstChnPort->eModId
            && pstHandleData->stChnPort.u32DevId == pstChnPort->u32DevId
            && pstHandleData->stChnPort.u32ChnId == pstChnPort->u32ChnId
            && pstHandleData->stChnPort.u32PortId == pstChnPort->u32PortId)
        {
            _MI_SYS_IMPL_DetachBufHandleNolock(pstHandleData);
            CAM_OS_LIST_ADD_TAIL(&pstHandleData->list, &stRemoveList);
        }
    }
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &stRemoveList, list)
    {
        CAM_OS_LIST_DEL(&pstHandleData->list);
        _MI_SYS_IMPL_ReleaseBufHandleData(pstHandleData);
    }

    for (i = 0; i < 100 && CamOsAtomicRead(pstLockedCnt); i++)
        CamOsMsSleep(1);
}

MI_S32 _MI_SYS_IMPL_DeInitInputPort(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_BufRef_t *pstBufTmp;
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask;
    mi_sys_InternalChnInputTaskInfo_t *pstTempInputTask;

    MI_SYS_BUG_ON(1157, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1158, !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1160, !pstInputPort->pstDevPass || pstInputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1162, !pstInputPort->pstChnPass->pstDevChn || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(1164, !pstInputPort->pstChnPass->pstDevChn->pstModDev || pstInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1166, pstInputPort->pstChnPass->u32InputPortNum <= pstInputPort->u32PortId);
    MI_SYS_BUG_ON(1167, pstInputPort->pstBindPeerOutputPort);

    pstInputPort->bPortEnable = FALSE;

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
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->direct_input_queue, list_in_port)
    {
        CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
        CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
        mi_sys_release_bufref(pstBufRef);
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);

    while ((pstBufRef = mi_sys_remove_from_queue_head(&pstInputPort->stDumpBindInBufQueue)))
        mi_sys_release_bufref(pstBufRef);
    while ((pstBufRef = mi_sys_remove_from_queue_head(&pstInputPort->stDumpInjectBufQueue)))
        mi_sys_release_bufref(pstBufRef);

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
        DBG_WRN(1246, "usrInputPortBufQueuePipeInBufCnt[%u] newPulseQ_cnt[%u] nextTodoPulseQ_cnt[%u] curWorkingQ_cnt[%u] workingTask_cnt[%u] lazzyRewindTask_cnt[%u]\n",
                CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt),
                MI_SYS_IMPL_GetNewPulseFifoInputQueueCnt(pstInputPort),
                MI_SYS_IMPL_GetNextTodoPulseFifoInputQueueCnt(pstInputPort),
                MI_SYS_IMPL_GetCurWorkingFifoInputQueueCnt(pstInputPort),
                MI_SYS_IMPL_GetWorkingInputTaskCnt(pstInputPort),
                MI_SYS_IMPL_GetLazzyRewindInputTaskCnt(pstInputPort));
    }

    if (CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt))
    {
        MI_SYS_ChnPort_t stChnPort;

        stChnPort.eModId = pstInputPort->pstDevPass->pstModDev->eModuleId;
        stChnPort.u32DevId = pstInputPort->pstDevPass->pstModDev->u32DevId;
        stChnPort.u32ChnId = pstInputPort->pstChnPass->pstDevChn->u32ChannelId;
        stChnPort.u32PortId = pstInputPort->u32PortId;
        _MI_SYS_IMPL_ReleasePortBufHandles(&stChnPort, E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT, &pstInputPort->usrLockedInjectBufCnt);
        MI_SYS_BUG_ON(1285, CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt));
    }

    MI_SYS_BUG_ON(1288, CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt));
    MI_SYS_BUG_ON(1289, CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt));

    if (pstInputPort->pstCusBufAllocator)
        pstInputPort->pstCusBufAllocator->ops->OnUnref(pstInputPort->pstCusBufAllocator);
    if (pstInputPort->pstHWRingBufCusBufAllocator)
        pstInputPort->pstHWRingBufCusBufAllocator->ops->OnUnref(pstInputPort->pstHWRingBufCusBufAllocator);

    CamOsTsemDeinit(&pstInputPort->stPortStateSemlock);
    MI_SYS_MEM_POISON(1302, pstInputPort, sizeof(*pstInputPort));

    return MI_SUCCESS;
}

MI_S32 _MI_SYS_IMPL_DeInitOutputPort(struct MI_SYS_OutputPort_s *pstOutputPort)
{
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_GlobalPrivPoolConfig_t stGlobalPrivPoolConf;

    MI_SYS_BUG_ON(1312, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1313, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1315, !pstOutputPort->pstDevPass || pstOutputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1317, !pstOutputPort->pstChnPass->pstDevChn || pstOutputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(1319, !pstOutputPort->pstChnPass->pstDevChn->pstModDev || pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1321, pstOutputPort->pstChnPass->u32OutputPortNum <= pstOutputPort->u32PortId);

    while ((pstBufRef = mi_sys_remove_from_queue_head(&pstOutputPort->stUsrGetFifoBufQueue)))
        mi_sys_release_bufref(pstBufRef);
    while ((pstBufRef = mi_sys_remove_from_queue_head(&pstOutputPort->stDrvBkRefFifoQueue)))
        mi_sys_release_bufref(pstBufRef);

    if (CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt))
    {
        MI_SYS_ChnPort_t stChnPort;

        stChnPort.eModId = pstOutputPort->pstDevPass->pstModDev->eModuleId;
        stChnPort.u32DevId = pstOutputPort->pstDevPass->pstModDev->u32DevId;
        stChnPort.u32ChnId = pstOutputPort->pstChnPass->pstDevChn->u32ChannelId;
        stChnPort.u32PortId = pstOutputPort->u32PortId;
        _MI_SYS_IMPL_ReleasePortBufHandles(&stChnPort, E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT, &pstOutputPort->usrLockedBufCnt);
        MI_SYS_BUG_ON(1357, CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt));
    }

    if (pstOutputPort->pstCusBufAllocator)
        pstOutputPort->pstCusBufAllocator->ops->OnUnref(pstOutputPort->pstCusBufAllocator);

    if (pstOutputPort->pstOutputBufAllocator)
    {
        memset(&stGlobalPrivPoolConf, 0, sizeof(stGlobalPrivPoolConf));
        stGlobalPrivPoolConf.eConfigType = E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL;
        stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.eModule = pstOutputPort->pstDevPass->pstModDev->eModuleId;
        stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.u32Devid = pstOutputPort->pstDevPass->pstModDev->u32DevId;
        stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.u32Channel = pstOutputPort->pstChnPass->pstDevChn->u32ChannelId;
        stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.u32Port = pstOutputPort->u32PortId;
        MI_SYS_IMPL_ConfigPrivateMMAPool(&stGlobalPrivPoolConf, 0);
        pstOutputPort->pstOutputBufAllocator = NULL;
    }

    if (pstOutputPort->pstPollFile)
        MI_COMMON_PollRelease(&pstOutputPort->pstPollFile);

    CamOsTsemDeinit(&pstOutputPort->stBindedInputListSemlock);
    CamOsTsemDeinit(&pstOutputPort->stPollSemlock);
    CamOsTsemDeinit(&pstOutputPort->stPortStateSemlock);

    MI_SYS_MEM_POISON(1393, pstOutputPort, sizeof(*pstOutputPort));

    return MI_SUCCESS;
}

inline MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetInputportPeer(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(1401, !pstInputPort);

    if (CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList))
    {
        MI_SYS_BUG_ON(1405, pstInputPort->pstBindPeerOutputPort);
        return NULL;
    }
    else
    {
        MI_SYS_BUG_ON(1409, !pstInputPort->pstBindPeerOutputPort);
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
        MI_SYS_BUG_ON(1431, pstCurTmpInputPort->pstBindPeerOutputPort != pstOutputPort);
        if (pstCurTmpInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME
            || pstCurTmpInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            DBG_ERR(1435, "Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d already binded as REALTIME or HW ring\n",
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
        DBG_INFO(1448, "Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d already had FrameBased DMA Bind, it can not accept realtime/hwring bind at this time.\n",
                 pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                 pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                 pstOutputPort->pstChnPass->s32PassId,
                 pstOutputPort->pstChnPass->pstDevChn->u32ChannelId,
                 pstOutputPort->u32PortId);
        eBindTypeMask &= ~(E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_RING);
    }

    pstInputDevPass = pstInputPort->pstDevPass;
    MI_SYS_BUG_ON(1457, pstInputDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);

    for (i = 0; eBindTypeMask && i < pstInputDevPass->pstModDev->u32DevChnNum; i++)
    {
        pstChnPass = &pstInputDevPass->pstModDev->astDevChn[i].astChnPass[pstInputDevPass->s32PassId];
        MI_SYS_BUG_ON(1462, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        MI_SYS_BUG_ON(1463, pstChnPass->u32InputPortNum != pstInputDevPass->u32InputPortNum);
        pstCurTmpInputPort = pstChnPass->pstInputPorts;
        MI_SYS_BUG_ON(1465, pstCurTmpInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

        if (CAM_OS_LIST_EMPTY(&pstCurTmpInputPort->stBindRelationShipList))
            continue;

        MI_SYS_BUG_ON(1472, !pstCurTmpInputPort->pstBindPeerOutputPort || pstCurTmpInputPort->pstBindPeerOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

        switch (pstCurTmpInputPort->eBindType)
        {
            case E_MI_SYS_BIND_TYPE_REALTIME:
                if (pstCurTmpInputPort->pstBindPeerOutputPort->pstDevPass != pstOutputPort->pstDevPass
                    && (eBindTypeMask & E_MI_SYS_BIND_TYPE_REALTIME))
                {
                    DBG_ERR(1486, "Input port MOD%d, DEV%d, PASS%d already had realtime bind to dev%p before, it can't accept realtime bind to dev%p at this time\n",
                            pstInputDevPass->pstModDev->eModuleId, pstInputDevPass->pstModDev->u32DevId,
                            pstInputDevPass->s32PassId, pstCurTmpInputPort->pstBindPeerOutputPort->pstDevPass,
                            pstOutputPort->pstDevPass);
                    eBindTypeMask = 0;
                }
                if (pstCurTmpInputPort->pstBindPeerOutputPort->pstChnPass == pstOutputPort->pstChnPass
                    && pstCurTmpInputPort->pstBindPeerOutputPort->u32PortId == pstOutputPort->u32PortId)
                {
                    DBG_ERR(1497, "Input port MOD%d, DEV%d, PASS%d already had realtime bind to same output dev chn%d before, it can't accept realtime bind to the same output channel at this time\n",
                            pstInputDevPass->pstModDev->eModuleId, pstInputDevPass->pstModDev->u32DevId,
                            pstInputDevPass->s32PassId,
                            pstCurTmpInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->u32ChannelId);
                    eBindTypeMask = 0;
                }
                break;
            case E_MI_SYS_BIND_TYPE_FRAME_BASE:
            case E_MI_SYS_BIND_TYPE_HW_AUTOSYNC:
            case E_MI_SYS_BIND_TYPE_HW_RING:
                break;
            default:
                MI_SYS_BUG_ON(1510, 1);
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

    MI_SYS_BUG_ON(1528, !pstOutputPort || !pstInputPort);
    MI_SYS_BUG_ON(1529, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1530, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    if (!bInternalBind && pstOutputPort->pstChnPass->pstDevChn == pstInputPort->pstChnPass->pstDevChn)
    {
        DBG_ERR(1534, "Same Channel\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    if (pstOutputPort->bPortEnable && pstOutputPort->u32UsrFifoCount && eBindTypeMask != E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        DBG_ERR(1541, "OutputPort is start, and BindTypeMask is %08x, not frame mode\n", eBindTypeMask);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    memset(&stChnInputPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stChnOutputPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stOutputPortBindCaps, 0, sizeof(mi_sys_PortBindCaps_t));
    memset(&stInputPortBindCaps, 0, sizeof(mi_sys_PortBindCaps_t));

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    if (!CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList))
    {
        MI_S32 s32Ret;

        DBG_INFO(1555, "Port %p\n", pstInputPort->pstBindPeerOutputPort);
        MI_SYS_BUG_ON(1556, !pstInputPort->pstBindPeerOutputPort);
        if (pstInputPort->pstBindPeerOutputPort == pstOutputPort)
        {
            if (pstInputPort->eBindType & eBindTypeMask)
            {
                MI_SYS_IMPL_SetFrameRate(pstInputPort, u32SrcFrmrate, u32DstFrmrate);
                s32Ret = MI_SUCCESS;
                goto exit;
            }
            DBG_ERR(1562, "Chn Already Bind in another eBindType!\n");
        }
        else
        {
            DBG_ERR(1568, "Chn Already Bind in another InputPort & OutputPort!\n");
        }
        DBG_ERR(1573, "InputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d & Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d, eBindType=%d\n",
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
        s32Ret = MI_ERR_SYS_ILLEGAL_PARAM;
exit:
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        return s32Ret;
    }

    eBindTypeMaskFiltered = _MI_SYS_IMPL_FilterBindTypePossibilityMask_NoLock(pstInputPort, pstOutputPort, eBindTypeMask);
    if (!eBindTypeMaskFiltered)
    {
        DBG_ERR(1597, "BindTypeMask not supported %08x\n", eBindTypeMask);
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        return MI_ERR_SYS_BUSY;
    }

    MI_SYS_BUG_ON(1603, pstInputPort->pstBindPeerOutputPort);

    pstOutputPortDevPass = pstOutputPort->pstDevPass;
    pstInputPortDevPass = pstInputPort->pstDevPass;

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

    pstOutputPortDevPass->stPassOpsInfo.OnGetOutputPortBindCapability(pstOutputPort->pstChnPass->pstDevChn->pstModDev,
            &stChnOutputPort, &stChnInputPort, &stOutputPortBindCaps, pstOutputPortDevPass->pstModDev->pUsrData);
    pstInputPortDevPass->stPassOpsInfo.OnGetInputPortBindCapability(pstInputPort->pstChnPass->pstDevChn->pstModDev,
            &stChnInputPort, &stChnOutputPort, &stInputPortBindCaps, pstInputPortDevPass->pstModDev->pUsrData);

    stBindSetting.u32HPixelAlignment = _mi_sys_lcm(stInputPortBindCaps.u32HPixelAlignment, stOutputPortBindCaps.u32HPixelAlignment);
    stBindSetting.u32VPixelAlignment = _mi_sys_lcm(stInputPortBindCaps.u32VPixelAlignment, stOutputPortBindCaps.u32VPixelAlignment);
    stBindSetting.u32PitchAlignment = _mi_sys_lcm(stInputPortBindCaps.u32PitchAlignment, stOutputPortBindCaps.u32PitchAlignment);

    u32RingModeLineCntExpMask = stInputPortBindCaps.u32RingModeLineCntExpMask & stOutputPortBindCaps.u32RingModeLineCntExpMask;
    stBindSetting.u32RingLineCnt = ((u32RingModeLineCntExpMask ^ (u32RingModeLineCntExpMask - 1)) + 1) >> 1;

    stBindSetting.u32BindMode = stOutputPortBindCaps.u32ExtSupportedBindMode & stInputPortBindCaps.u32ExtSupportedBindMode & eBindTypeMaskFiltered;
    if (!stBindSetting.u32BindMode)
    {
        DBG_ERR(1644, "Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d supported bindmask%u[org output%08x, org input%08x],Orignal Proposed BindType%08x, Filtered BindType%08x\n",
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
        return MI_ERR_SYS_NOT_SUPPORT;
    }

    if (stBindSetting.u32BindMode & E_MI_SYS_BIND_TYPE_REALTIME)
    {
        stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_REALTIME;
    }
    else if (stBindSetting.u32BindMode & E_MI_SYS_BIND_TYPE_HW_RING)
    {
        stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_HW_RING;
        stBindSetting.u32RingLineCnt = u32BindParam;
        pstInputPort->stBindParam.u32HWRingLineCnt = u32BindParam;
    }
    else if (stBindSetting.u32BindMode & E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    }
    else if (stBindSetting.u32BindMode & E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
    {
        stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
    }
    else
    {
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        MI_SYS_BUG_ON(1681, 1);
    }
    pstInputPort->eBindType = stBindSetting.u32BindMode;

    MI_SYS_BUG_ON(1685, pstInputPort->pstBindPeerOutputPort);
    MI_SYS_IMPL_SetFrameRate(pstInputPort, 1, 0);
    pstInputPort->pstDevPass->last_async_wakeup_event_NS = mi_sys_get_boot_time_in_ns();
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

    if (pstInputPortDevPass->stPassOpsInfo.OnBindInputPort)
        pstInputPortDevPass->stPassOpsInfo.OnBindInputPort(pstInputPort->pstChnPass->pstDevChn->pstModDev,
                &stChnInputPort, &stChnOutputPort, &stBindSetting, pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    if (pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPort)
        pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPort(pstOutputPort->pstChnPass->pstDevChn->pstModDev,
                &stChnOutputPort, &stChnInputPort, &stBindSetting, pstOutputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);

    MI_SYS_IMPL_InferGraphLockBindGraph();
    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    CAM_OS_LIST_ADD(&pstInputPort->stBindRelationShipList, &pstOutputPort->stBindPeerInputPortList);
    pstInputPort->pstBindPeerOutputPort = pstOutputPort;
    MI_SYS_InferGraph_OnBind(pstInputPort, pstOutputPort);
    pstInputPort->bBindValid = TRUE;
    MI_SYS_IMPL_SetFrameRate(pstInputPort, u32SrcFrmrate, u32DstFrmrate);
    DBG_KMSG(1713, "InputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d & Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d already binded as %d, frame:(%d,%d)\n",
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
             pstInputPort->eBindType, u32SrcFrmrate, u32DstFrmrate);
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    MI_SYS_IMPL_InferGraphUnlockBindGraph();

    if (pstInputPortDevPass->stPassOpsInfo.OnBindInputPortPost)
        pstInputPortDevPass->stPassOpsInfo.OnBindInputPortPost(pstInputPort->pstChnPass->pstDevChn->pstModDev,
                &stChnInputPort, &stChnOutputPort, &stBindSetting, pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    if (pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPortPost)
        pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPortPost(pstOutputPort->pstChnPass->pstDevChn->pstModDev,
                &stChnOutputPort, &stChnInputPort, &stBindSetting, pstOutputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);

    DBG_EXIT_OK(1745);
    return MI_SUCCESS;
}

void MI_SYS_IMPL_FlushRealTimeOutputBuf(MI_SYS_OutputPort_t *pstOutputPort, const char *caller)
{
    MI_S64 s64BegTime = mi_sys_get_boot_time_in_ns();
    MI_S64 s64CurTime;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_ChnPass_t *pstChnPass;

    MI_SYS_BUG_ON(1756, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    pstChnPass = pstOutputPort->pstChnPass;
    MI_SYS_BUG_ON(1759, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevPass = pstChnPass->pstDevPass;
    MI_SYS_BUG_ON(1762, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1763, pstDevPass != pstOutputPort->pstDevPass);

    while (1)
    {
        mi_sys_InternalChnOutputTaskInfo_t *pstCurOutputTask;

        CamOsTsemDown(&pstDevPass->output_task_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstCurOutputTask, &pstDevPass->output_working_tasklist, list_in_work_queue)
        {
            if (_MI_SYS_IMPL_IsOutputPortInOutputTask(pstOutputPort, pstCurOutputTask))
                goto wait;
        }
        CAM_OS_LIST_FOR_EACH_ENTRY(pstCurOutputTask, &pstDevPass->output_finished_tasklist, list_in_work_queue)
        {
            if (_MI_SYS_IMPL_IsOutputPortInOutputTask(pstOutputPort, pstCurOutputTask))
                goto wait;
        }
        CamOsTsemUp(&pstDevPass->output_task_semlock);
        return;
wait:
        CamOsTsemUp(&pstDevPass->output_task_semlock);
        CamOsMsSleep(10);
        s64CurTime = mi_sys_get_boot_time_in_ns();
        if (s64CurTime - s64BegTime > 1000000000)
        {
            s64BegTime = s64CurTime;
            DBG_ERR(1798, "[waiting channnel taskdone not finished in one seconds[caller:%s].\nmodule id[%u] dev id[%u] pass id[%u] channel id[%d] port id[%u]! workingTask[%u] FinishTask[%u]\n",
                    caller, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                    pstChnPass->pstDevPass->s32PassId, pstChnPass->pstDevChn->u32ChannelId,
                    pstOutputPort->u32PortId,
                    MI_SYS_IMPL_GetWorkingOutputTaskCnt(pstOutputPort),
                    MI_SYS_IMPL_GetFinishedOutputTaskCnt(pstOutputPort));
        }
    }
}

void MI_SYS_IMPL_FlushRingOutputBuf(MI_SYS_InputPort_t *pstInputPort, const char *caller)
{
    MI_S64 s64BegTime = mi_sys_get_boot_time_in_ns();
    MI_S64 s64CurTime;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_ChnPass_t *pstChnPass;

    MI_SYS_BUG_ON(1817, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstChnPass = pstInputPort->pstChnPass;
    MI_SYS_BUG_ON(1820, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevPass = pstChnPass->pstDevPass;
    MI_SYS_BUG_ON(1823, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1824, pstDevPass != pstInputPort->pstDevPass);

    while (pstInputPort->pstHWRingBufCusBufAllocator)
    {
        if (CamOsAtomicRead(&pstInputPort->pstHWRingBufCusBufAllocator->ref_cnt) == 1)
        {
            pstInputPort->pstHWRingBufCusBufAllocator->ops->OnUnref(pstInputPort->pstHWRingBufCusBufAllocator);
            pstInputPort->pstHWRingBufCusBufAllocator = NULL;
            break;
        }
        CamOsMsSleep(10);
        s64CurTime = mi_sys_get_boot_time_in_ns();
        if (s64CurTime - s64BegTime > 1000000000)
        {
            s64BegTime = s64CurTime;
            DBG_ERR(1840, "[waiting channnel taskdone not finished in one seconds[caller:%s].\nmodule id[%u] dev id[%u] pass id[%u] channel id[%d] port id[%u]! workingTask[%u] rewindTask[%u]\n",
                    caller, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                    pstChnPass->pstDevPass->s32PassId, pstChnPass->pstDevChn->u32ChannelId,
                    pstInputPort->u32PortId,
                    MI_SYS_IMPL_GetWorkingInputTaskCnt(pstInputPort),
                    MI_SYS_IMPL_GetLazzyRewindInputTaskCnt(pstInputPort));
        }
    }
}

MI_S32 _MI_SYS_IMPL_UnBindChannelPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    mi_sys_BindChnPort_t stChnInputPort;
    mi_sys_BindChnPort_t stChnOutputPort;
    MI_SYS_InputPort_t *pstCur;
    struct CamOsListHead_t *pos;
    MI_SYS_DevPass_t *pstOutputPortDevPass, *pstInputPortDevPass;

    MI_SYS_BUG_ON(1859, !pstOutputPort || !pstInputPort);
    DBG_KMSG(1861, "InputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d & Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d unbind\n",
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
    MI_SYS_BUG_ON(1869, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1870, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    if (CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList))
    {
        MI_SYS_BUG_ON(1876, pstInputPort->pstBindPeerOutputPort);
    }
    else
    {
        pstCur = NULL;
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
        {
            pstCur = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
            MI_SYS_BUG_ON(1885, pstCur->pstBindPeerOutputPort != pstOutputPort);
            if (pstCur == pstInputPort)
                break;
        }

        if (pstCur == pstInputPort)
        {
            memset(&stChnInputPort, 0, sizeof(MI_SYS_ChnPort_t));
            memset(&stChnOutputPort, 0, sizeof(MI_SYS_ChnPort_t));
            pstOutputPortDevPass = pstOutputPort->pstDevPass;
            pstInputPortDevPass = pstInputPort->pstDevPass;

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

            pstInputPort->bBindValid = FALSE;
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

            DBG_KMSG(1914, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n",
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

            MI_SYS_IMPL_InferGraphLockBindGraph();
            CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
            if (pstInputPort->pstBindPeerOutputPort)
            {
                MI_SYS_BUG_ON(1946, pstInputPort->pstBindPeerOutputPort != pstOutputPort);
                MI_SYS_BUG_ON(1947, CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
                pstInputPort->pstBindPeerOutputPort = NULL;
                CAM_OS_LIST_DEL(&pstInputPort->stBindRelationShipList);
                CAM_OS_INIT_LIST_HEAD(&pstInputPort->stBindRelationShipList);
            }
            else
            {
                DBG_WRN(1954, "inconsistant state in %s\n", __FUNCTION__);
            }
            MI_SYS_InferGraph_OnUnBind(pstInputPort, pstOutputPort);
            DBG_KMSG(1959, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n",
                     stChnInputPort.eModId, stChnInputPort.u32DevId, stChnInputPort.u32ChnId, stChnInputPort.u32PortId,
                     stChnOutputPort.eModId, stChnOutputPort.u32DevId, stChnOutputPort.u32ChnId, stChnOutputPort.u32PortId);
            MI_SYS_IMPL_ResetInputPortFRC(pstInputPort);
            if (CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
                MI_SYS_IMPL_ResetOutputPortFRC(pstOutputPort);
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
            MI_SYS_IMPL_InferGraphUnlockBindGraph();

            if (pstInputPort->pstChnPass->pstDevChn != pstOutputPort->pstChnPass->pstDevChn)
            {
                if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                    MI_SYS_IMPL_FlushRingOutputBuf(pstInputPort, __FUNCTION__);
                else if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
                    MI_SYS_IMPL_FlushRealTimeOutputBuf(pstOutputPort, __FUNCTION__);
            }

            if (pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPortPost)
                pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPortPost(pstInputPort->pstChnPass->pstDevChn->pstModDev,
                        &stChnInputPort, &stChnOutputPort, pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
            if (pstOutputPortDevPass->stPassOpsInfo.OnUnBindOutputPortPost)
                pstOutputPortDevPass->stPassOpsInfo.OnUnBindOutputPortPost(pstOutputPort->pstChnPass->pstDevChn->pstModDev,
                        &stChnOutputPort, &stChnInputPort, pstOutputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
            return MI_SUCCESS;
        }
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

static inline void _MI_SYS_IMPL_InitOutputPort(MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32PortIndex, MI_SYS_OutputPort_t *pstOutputPort)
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
    CamOsConditionInit(&pstOutputPort->stTcondWaitBufClear);
    CamOsAtomicSet(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt, 0);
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
    pstOutputPort->pstPollFile = NULL;
    pstOutputPort->s32Fd = -1;
    pstOutputPort->bEnableLowLatency = FALSE;
    pstOutputPort->u32LowLatencyParam = 0;
    pstOutputPort->u32PortId = u32PortIndex;
    _MI_SYS_IMPL_SetPortBufName(pstChnPass->pstDevChn, pstOutputPort, 1);
    pstOutputPort->pstChnPass = pstChnPass;
    pstOutputPort->pstDevPass = pstChnPass->pstDevPass;
    pstOutputPort->stOutputBufExtraRequirements.u16BufHAlignment = 2;
    pstOutputPort->stOutputBufExtraRequirements.u16BufVAlignment = 1;
    pstOutputPort->stOutputBufExtraRequirements.u16BufChromaAlignment = 1;
    pstOutputPort->stOutputBufExtraRequirements.bClearPadding = FALSE;
    MI_SYS_IMPL_InitOutputPortFRC(pstOutputPort);

    eModuleId = pstChnPass->pstDevChn->pstModDev->eModuleId;
    u32DevId = pstChnPass->pstDevChn->pstModDev->u32DevId;
    u32ChnId = pstChnPass->pstDevChn->u32ChannelId;
    CamOsMutexLock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModuleId]);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_module_output_pri_mma_heap_dev_list[eModuleId])
    {
        pstChnPortOutputPrivateMMAHeap = CAM_OS_LIST_ENTRY(pos, MI_SYS_ChnPortOutputPrivateMMAHeap_t, list_dev_chn_port_buf_heap);
        MI_SYS_BUG_ON(2063, !pstChnPortOutputPrivateMMAHeap);
        if (pstChnPortOutputPrivateMMAHeap->u32Devid == u32DevId
            && pstChnPortOutputPrivateMMAHeap->u32ChnId == u32ChnId
            && pstChnPortOutputPrivateMMAHeap->u32Port == u32PortIndex)
        {
            if (pstChnPortOutputPrivateMMAHeap->pstChnPortBufBufMmaAllocator)
                pstOutputPort->pstOutputBufAllocator = &pstChnPortOutputPrivateMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator;
            break;
        }
    }
    CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModuleId]);
}

MI_S32 _MI_SYS_IMPL_ReleaseOutputPort(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_InputPort_t *pstInputPort;

    MI_SYS_BUG_ON(2083, !pstOutputPort);
    pstOutputPort->bPortEnable = FALSE;

    while (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
    {
        pstInputPort = CAM_OS_LIST_FIRST_ENTRY(&pstOutputPort->stBindPeerInputPortList, MI_SYS_InputPort_t, stBindRelationShipList);
        MI_SYS_BUG_ON(2091, CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
        MI_SYS_BUG_ON(2092, pstInputPort->pstBindPeerOutputPort == NULL);
        _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
        MI_SYS_BUG_ON(2094, pstInputPort->pstBindPeerOutputPort);
        MI_SYS_BUG_ON(2095, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
    }

    while ((pstBufRef = mi_sys_remove_from_queue_tail(&pstOutputPort->stUsrGetFifoBufQueue)))
        mi_sys_release_bufref(pstBufRef);
    while ((pstBufRef = mi_sys_remove_from_queue_tail(&pstOutputPort->stDrvBkRefFifoQueue)))
        mi_sys_release_bufref(pstBufRef);

    memset(pstOutputPort, 0x24, sizeof(MI_SYS_OutputPort_t));
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_CreateThread(CamOsThread *pstTaskHandle, int (*pfnStartRoutine)(void *), void *pArg, char *szName)
{
    CamOsRet_e eRet;
    CamOsThreadAttrb_t tAttr;
    MI_SYS_DevPass_t *pstDevPass = (MI_SYS_DevPass_t *)pArg;
    MI_SYS_ModDev_t *pstModDev = pstDevPass->pstModDev;

    memset(&tAttr, 0, sizeof(tAttr));
    tAttr.nPriority = pstModDev->u32ThreadPriority;
    if (!tAttr.nPriority)
        tAttr.nPriority = 50;

    switch (pstModDev->eModuleId)
    {
        case E_MI_MODULE_ID_VDF:
        case E_MI_MODULE_ID_AI:
            tAttr.nStackSize = 3072;
            break;
        case E_MI_MODULE_ID_VENC:
            tAttr.nStackSize = 4096;
            break;
        case E_MI_MODULE_ID_VIF:
            tAttr.nStackSize = 2048;
            break;
        case E_MI_MODULE_ID_ISP:
        case E_MI_MODULE_ID_SCL:
            tAttr.nStackSize = 5120;
            break;
        default:
            break;
    }
    tAttr.szName = szName;

    eRet = CamOsThreadCreate(pstTaskHandle, &tAttr, (void *(*)(void *))pfnStartRoutine, pArg);
    if (eRet != CAM_OS_OK)
    {
        DBG_ERR(2162, "Fail to create thread [%s] Thread.\n", szName);
        return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

static inline void _MI_SYS_DestroyThread(CamOsThread *pstTaskHandle)
{
    if (*pstTaskHandle)
        CamOsThreadStop(*pstTaskHandle);
}

static inline MI_S32 _MI_SYS_CreateDevPassThread(MI_SYS_ModDev_t *pstModDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    char module_prefix_name[MI_SYS_MODULE_PREFIX_NAME_LENGTH];
    char threadName[MI_SYS_THREAD_NAME_LENGTH];
    MI_S32 s32PassId;
    MI_SYS_DevPass_t *pstDevPass;

    memset(module_prefix_name, 0, sizeof(module_prefix_name));
    _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, module_prefix_name);
    MI_SYS_BUG_ON(2187, module_prefix_name[MI_SYS_MODULE_PREFIX_NAME_LENGTH - 1]);
    if (strlen(module_prefix_name) > 3)
        memmove(module_prefix_name, module_prefix_name + 3, strlen(module_prefix_name + 3) + 1);

    for (s32PassId = 0; s32PassId < pstModDev->u32DevPassNum; s32PassId++)
    {
        pstDevPass = &pstModDev->astDevPass[s32PassId];

        memset(threadName, 0, sizeof(threadName));
        CamOsSnprintf(threadName, sizeof(threadName), "%s%d_P%d_MAIN", module_prefix_name, pstModDev->u32DevId, s32PassId);
        MI_SYS_BUG_ON(2202, threadName[MI_SYS_THREAD_NAME_LENGTH - 1]);
        pstDevPass->main_worker_thread_handle = NULL;
        if (pstDevPass->u32InputPortNum || pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig)
            s32Ret = _MI_SYS_CreateThread(&pstDevPass->main_worker_thread_handle, mi_sys_internal_main_worker_thread, pstDevPass, threadName);
        MI_SYS_BUG_ON(2213, s32Ret != MI_SUCCESS);

        memset(threadName, 0, sizeof(threadName));
        CamOsSnprintf(threadName, sizeof(threadName), "%s%d_P%d_ASYNC", module_prefix_name, pstModDev->u32DevId, s32PassId);
        MI_SYS_BUG_ON(2219, threadName[MI_SYS_THREAD_NAME_LENGTH - 1]);
        pstDevPass->async_output_thread_handle = NULL;
        if (pstDevPass->u32InputPortNum && pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig)
            s32Ret = _MI_SYS_CreateThread(&pstDevPass->async_output_thread_handle, mi_sys_internal_async_output_worker_thread, pstDevPass, threadName);
        pstDevPass->bThreadExist = TRUE;
        MI_SYS_BUG_ON(2231, s32Ret != MI_SUCCESS);
    }
    return s32Ret;
}

static inline MI_S32 _MI_SYS_DestroyDevPassThread(MI_SYS_ModDev_t *pstModDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32PassId;
    MI_SYS_DevPass_t *pstDevPass;

    for (s32PassId = pstModDev->u32DevPassNum - 1; s32PassId >= 0; s32PassId--)
    {
        pstDevPass = &pstModDev->astDevPass[s32PassId];
        CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->input_buf_monitor_waitqueue);
        _MI_SYS_DestroyThread(&pstDevPass->main_worker_thread_handle);
        _MI_SYS_DestroyThread(&pstDevPass->async_output_thread_handle);
        pstDevPass->bThreadExist = FALSE;
    }
    return s32Ret;
}

static inline MI_S32 _MI_SYS_IMPL_InitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev, mi_sys_DevPassOpsInfo_t *pstDevPassOps)
{
    MI_S32 s32PassId;

    MI_SYS_BUG_ON(2268, !pstDevPass || !pstModDev || !pstDevPassOps);
    s32PassId = pstDevPass - pstModDev->astDevPass;
    MI_SYS_BUG_ON(2271, s32PassId >= MI_SYS_MAX_DEV_PASS_CNT || s32PassId < 0);

    pstDevPass->u32InputPortNum = pstModDev->u32DevInputPortNum;
    pstDevPass->u32OutputPortNum = (s32PassId == pstModDev->u32DevPassNum - 1) ? pstModDev->u32DevOutputPortNum : 1;
    if (pstDevPassOps->OnGetPassInputPortNum)
    {
        pstDevPass->u32InputPortNum = pstDevPassOps->OnGetPassInputPortNum();
        MI_SYS_BUG_ON(2306, pstDevPass->u32InputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
    }
    if (pstDevPassOps->OnGetPassOutputPortNum)
    {
        pstDevPass->u32OutputPortNum = pstDevPassOps->OnGetPassOutputPortNum();
        MI_SYS_BUG_ON(2311, pstDevPass->u32OutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
    }

    pstDevPass->s32PassId = s32PassId;
    pstDevPass->u32MagicNumber = __MI_SYS_DEVPASS_MAGIC_NUM__;
    pstDevPass->pstModDev = pstModDev;
    pstDevPass->last_inputbuf_process_tick = CamOsGetJiffies();
    pstDevPass->u32ISRCnt = 0;
    pstDevPass->bNewInputEnqueueEvent = 0;
    pstDevPass->bThreadExist = FALSE;

    if (pstDevPass->u32OutputPortNum)
    {
        pstDevPass->pu32OutputPortsSequenceNumber = CamOsMemAlloc(pstDevPass->u32OutputPortNum * sizeof(MI_U32));
        if (!pstDevPass->pu32OutputPortsSequenceNumber)
        {
            DBG_ERR(2327, "pu32OutputPortsSequenceNumber malloc failed!\n");
            return MI_ERR_SYS_NOMEM;
        }
    }

    memcpy(&pstDevPass->stPassOpsInfo, pstDevPassOps, sizeof(mi_sys_DevPassOpsInfo_t));
    CamOsConditionInit(&pstDevPass->input_thread_waitqueue);
    CamOsConditionInit(&pstDevPass->output_thread_waitqueue);
    CamOsConditionInit(&pstDevPass->input_buf_monitor_waitqueue);
    CamOsConditionInit(&pstDevPass->input_buf_monitor_waitqueue);
    CamOsConditionInit(&pstDevPass->directbuftask_waitqueue);

    CamOsTsemInit(&pstDevPass->input_task_semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->input_working_tasklist);
    CamOsTsemInit(&pstDevPass->lazzy_rewind_inputtask_semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->lazzy_rewind_inputtask_list);
    CamOsTsemInit(&pstDevPass->output_task_semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->output_working_tasklist);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->output_finished_tasklist);
    CamOsTsemInit(&pstDevPass->input_workingqueue_semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->cur_working_input_queue);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->direct_input_queue);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->listhead_in_later_barrier_list);
    CamOsTsemInit(&pstDevPass->new_pulse_fifo_inputqueque_semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->new_pulse_fifo_inputqueue);
    CamOsTsemInit(&pstDevPass->next_todo_pulse_inputqueque_semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->next_todo_pulse_inputqueue);
    pstDevPass->pstLastNeedToBarrierChnPass = NULL;
    pstDevPass->pstLastCmdQ = NULL;
    DBG_KMSG(2360, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%p]\n", __FUNCTION__, 2360,
             pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
             pstDevPass->s32PassId, pstDevPass->pstLastCmdQ);
    MI_SYS_InferGraph_InitDevPassDAGInfo(pstDevPass);
    DBG_KMSG(2365, "mod%u dev%u pass%u devPass create successfully\n",
             pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId);
    DBG_EXIT_OK(2367);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_DeInitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev)
{
    MI_S32 s32PassId;

    MI_SYS_BUG_ON(2374, !pstDevPass || !pstModDev);
    MI_SYS_BUG_ON(2375, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2376, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2377, pstDevPass->pstModDev != pstModDev);
    s32PassId = pstDevPass - pstModDev->astDevPass;
    MI_SYS_BUG_ON(2380, s32PassId >= MI_SYS_MAX_DEV_PASS_CNT || s32PassId < 0);
    MI_SYS_BUG_ON(2381, pstDevPass->s32PassId != s32PassId);

    MI_SYS_InferGraph_DeInitDevPassDAGInfo(pstDevPass);
    if (pstDevPass->u32OutputPortNum)
        CamOsMemRelease(pstDevPass->pu32OutputPortsSequenceNumber);

    MI_SYS_BUG_ON(2389, !CAM_OS_LIST_EMPTY(&pstDevPass->lazzy_rewind_inputtask_list));
    MI_SYS_BUG_ON(2390, !CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist));
    MI_SYS_BUG_ON(2391, !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist));
    MI_SYS_BUG_ON(2392, !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist));
    MI_SYS_BUG_ON(2393, !CAM_OS_LIST_EMPTY(&pstDevPass->new_pulse_fifo_inputqueue));
    MI_SYS_BUG_ON(2394, !CAM_OS_LIST_EMPTY(&pstDevPass->next_todo_pulse_inputqueue));
    MI_SYS_BUG_ON(2395, !CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue));
    MI_SYS_BUG_ON(2396, !CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue));
    MI_SYS_BUG_ON(2397, !CAM_OS_LIST_EMPTY(&pstDevPass->listhead_in_later_barrier_list));

    CamOsTsemDeinit(&pstDevPass->input_task_semlock);
    CamOsTsemDeinit(&pstDevPass->lazzy_rewind_inputtask_semlock);
    CamOsTsemDeinit(&pstDevPass->output_task_semlock);
    CamOsTsemDeinit(&pstDevPass->input_workingqueue_semlock);
    CamOsTsemDeinit(&pstDevPass->new_pulse_fifo_inputqueque_semlock);
    CamOsTsemDeinit(&pstDevPass->next_todo_pulse_inputqueque_semlock);

    DBG_KMSG(2412, "mod%d dev%d pass%d dev pass destroy successfully\n",
             pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId);
    memset(pstDevPass, 0x27, sizeof(MI_SYS_DevPass_t));
    DBG_KMSG(2415, "end\n");
    DBG_EXIT_OK(2417);
    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_InitChnPass(MI_SYS_DevChn_t *pstDevChn, MI_S32 s32PassId, mi_sys_ModuleDevInfo_t *pstModuleInfo)
{
    MI_U32 u32PortId;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_U32 u32Size;

    MI_SYS_BUG_ON(2429, s32PassId >= pstModuleInfo->u32DevPassNum || s32PassId < 0);
    pstChnPass = &pstDevChn->astChnPass[s32PassId];
    MI_SYS_BUG_ON(2433, !pstChnPass);

    pstChnPass->pstDevPass = &pstDevChn->pstModDev->astDevPass[s32PassId];
    pstChnPass->u32InputPortNum = pstDevChn->pstModDev->astDevPass[s32PassId].u32InputPortNum;
    pstChnPass->u32OutputPortNum = pstChnPass->pstDevPass->u32OutputPortNum;
    CamOsAtomicSet(&pstChnPass->atomDoDirectCnt, 0);
    MI_SYS_BUG_ON(2439, pstChnPass->u32InputPortNum == 0 && pstChnPass->u32OutputPortNum == 0);

    u32Size = pstChnPass->u32InputPortNum * sizeof(MI_SYS_InputPort_t) + pstChnPass->u32OutputPortNum * sizeof(MI_SYS_OutputPort_t);
    pstChnPass->pstInputPorts = CamOsMemAlloc(u32Size);
    if (!pstChnPass->pstInputPorts)
    {
        DBG_ERR(2446, "pstInputPorts malloc failed!\n");
        return MI_ERR_SYS_NOMEM;
    }
    pstChnPass->pstDevChn = pstDevChn;
    pstChnPass->s32PassId = s32PassId;
    pstChnPass->pstOutputPorts = (MI_SYS_OutputPort_t *)(pstChnPass->pstInputPorts + pstChnPass->u32InputPortNum);
    pstChnPass->u32MagicNumber = __MI_SYS_CHNPASS_MAGIC_NUM__;

    for (u32PortId = 0; u32PortId < pstChnPass->u32InputPortNum; u32PortId++)
        _MI_SYS_IMPL_InitInputPort(pstChnPass, u32PortId, &pstChnPass->pstInputPorts[u32PortId]);
    for (u32PortId = 0; u32PortId < pstChnPass->u32OutputPortNum; u32PortId++)
        _MI_SYS_IMPL_InitOutputPort(pstChnPass, u32PortId, &pstChnPass->pstOutputPorts[u32PortId]);

    MI_SYS_InferGraph_InitChnPassDAGInfo(pstChnPass);
    DBG_INFO(2469, "pstChnPass[%p] mod[%u] dev[%u] chn[%u] pass[%u] u32InputPortNum[%u] u32OutputPortNum[%u] chnPass create successfully\n",
             pstChnPass, pstChnPass->pstDevPass->pstModDev->eModuleId, pstChnPass->pstDevPass->pstModDev->u32DevId,
             pstChnPass->pstDevChn->u32ChannelId, pstChnPass->s32PassId,
             pstChnPass->u32InputPortNum, pstChnPass->u32OutputPortNum);
    DBG_EXIT_OK(2475);
    return MI_SUCCESS;
}

static inline void _MI_SYS_IMPL_DeInitChnPass(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_DevChn_t *pstDevChn)
{
    MI_U32 u32PortId;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 ret;

    MI_SYS_BUG_ON(2486, pstChnPass->pstDevChn != pstDevChn);
    MI_SYS_InferGraph_DeInitChnPassDAGInfo(pstChnPass);

    for (u32PortId = 0; u32PortId < pstChnPass->u32InputPortNum; u32PortId++)
    {
        pstInputPort = &pstChnPass->pstInputPorts[u32PortId];
        MI_SYS_BUG_ON(2492, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(2493, pstInputPort->pstChnPass != pstChnPass);
        ret = _MI_SYS_IMPL_DeInitInputPort(pstInputPort);
        if (ret != MI_SUCCESS)
        {
            DBG_ERR(2497, "release Input Port(%ul of module%d:%d) fail %d\n",
                    u32PortId, pstDevChn->pstModDev->u32DevId, pstDevChn->pstModDev->eModuleId, ret);
            MI_SYS_BUG_ON(2499, 1);
        }
    }

    for (u32PortId = 0; u32PortId < pstChnPass->u32OutputPortNum; u32PortId++)
    {
        pstOutputPort = &pstChnPass->pstOutputPorts[u32PortId];
        MI_SYS_BUG_ON(2506, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(2507, pstOutputPort->pstChnPass->pstDevChn != pstDevChn);
        ret = _MI_SYS_IMPL_DeInitOutputPort(pstOutputPort);
        if (ret != MI_SUCCESS)
        {
            DBG_ERR(2511, "release Output Port(%ul of module%d:%d) fail %d\n",
                    u32PortId, pstDevChn->pstModDev->u32DevId, pstDevChn->pstModDev->eModuleId, ret);
            MI_SYS_BUG_ON(2513, 1);
        }
    }

    DBG_KMSG(2517, "mod%u dev%d pass%d chn%d\n", pstChnPass->pstDevChn->pstModDev->eModuleId,
             pstChnPass->pstDevChn->pstModDev->u32DevId, pstChnPass->s32PassId, pstChnPass->pstDevChn->u32ChannelId);
    CamOsMemRelease(pstChnPass->pstInputPorts);
    memset(pstChnPass, 0x25, sizeof(MI_SYS_ChnPass_t));
    DBG_KMSG(2521, "end\n");
    DBG_EXIT_OK(2522);
}

MI_S32 _MI_SYS_IMPL_InitChannel(MI_SYS_DevChn_t *pstDevChn, MI_SYS_ModDev_t *pstModDev, mi_sys_ModuleDevInfo_t *pstModuleInfo)
{
    MI_S32 s32PassId;

    MI_SYS_BUG_ON(2530, !pstDevChn || !pstModDev || !pstModuleInfo);
    DBG_ENTER(2532);

    pstDevChn->pstModDev = pstModDev;
    for (s32PassId = 0; s32PassId < pstModDev->u32DevPassNum; s32PassId++)
        _MI_SYS_IMPL_InitChnPass(pstDevChn, s32PassId, pstModuleInfo);

    pstDevChn->pu8MMAHeapName = NULL;
    pstDevChn->u32MagicNumber = __MI_SYS_DEVCHN_MAGIC_NUM__;
    pstDevChn->s32Pid = -1;
    CamOsAtomicSet(&pstDevChn->chnIsrDone, 0);
    CamOsAtomicSet(&pstDevChn->s32ChnUsdCurrentBufSize, 0);
    CamOsAtomicSet(&pstDevChn->s32ChnUsdPeakBufSize, 0);
    if (pstDevChn->pstModDev->bEnableMmu && !strcmp(mi_sys_GetPlatformName(), "I2M"))
    {
        pstDevChn->pu8MMAHeapName = mi_strndup((MI_U8 *)"MMU_MMA", 64);
        if (!pstDevChn->pu8MMAHeapName)
        {
            DBG_EXIT_ERR(2553, "\n");
            return MI_ERR_SYS_FAILED;
        }
    }
    mi_sys_init_allocator_collection(&pstDevChn->stAllocatorCollection);
    pstDevChn->u32VirtRunCount = 2;
    pstDevChn->bChnEnable = FALSE;

    DBG_EXIT_OK(2563);
    return MI_SUCCESS;
}

void _MI_SYS_IMPL_DeinitChannel(MI_SYS_DevChn_t *pstDevChn)
{
    MI_S32 s32PassId;
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_ChnPass_t *pstChnPass;

    MI_SYS_BUG_ON(2573, !pstDevChn);
    MI_SYS_BUG_ON(2574, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    pstModDev = pstDevChn->pstModDev;
    MI_SYS_BUG_ON(2577, !pstDevChn->pstModDev);
    MI_SYS_BUG_ON(2578, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    for (s32PassId = pstModDev->u32DevPassNum - 1; s32PassId >= 0; s32PassId--)
    {
        pstChnPass = &pstDevChn->astChnPass[s32PassId];
        MI_SYS_BUG_ON(2583, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        _MI_SYS_IMPL_DeInitChnPass(pstChnPass, pstDevChn);
    }
    mi_sys_deinit_allocator_collection(&pstDevChn->stAllocatorCollection);
    if (pstDevChn->pu8MMAHeapName)
        CamOsMemRelease(pstDevChn->pu8MMAHeapName);

    DBG_KMSG(2593, "mod%u dev%d chn%d\n", pstModDev->eModuleId, pstModDev->u32DevId, pstDevChn->u32ChannelId);
    memset(pstDevChn, 0x26, sizeof(MI_SYS_DevChn_t));
    DBG_KMSG(2595, "end\n");
}

static inline MI_BOOL _MI_SYS_IMPL_IsOutputPortEnabled(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_BUG_ON(2600, !pstOutputPort || !pstOutputPort->pstChnPass || !pstOutputPort->pstChnPass->pstDevChn);
    DBG_INFO(2601, "pstOutputPort:%p, pstChnPass%p, pstDevChn%p bChnEnable[%u] bPortEnable[%u]\n", pstOutputPort,
             pstOutputPort->pstChnPass, pstOutputPort->pstChnPass->pstDevChn,
             pstOutputPort->pstChnPass->pstDevChn->bChnEnable, pstOutputPort->bPortEnable);
    return pstOutputPort->pstChnPass->pstDevChn->bChnEnable && pstOutputPort->bPortEnable;
}

static inline MI_BOOL _MI_SYS_IMPL_IsInputPortEnabled(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(2608, !pstInputPort || !pstInputPort->pstChnPass || !pstInputPort->pstChnPass->pstDevChn);
    DBG_INFO(2609, "pstInputPort:%p, pstChnPass%p, pstDevChn%p bChnEnable[%u] bPortEnable[%u]\n", pstInputPort,
             pstInputPort->pstChnPass, pstInputPort->pstChnPass->pstDevChn,
             pstInputPort->pstChnPass->pstDevChn->bChnEnable, pstInputPort->bPortEnable);
    return pstInputPort->pstChnPass->pstDevChn->bChnEnable && pstInputPort->bPortEnable;
}

void _MI_SYS_IMPL_DupBufrefIntoDrvBkRefQueue(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufRef_t *pstBufRef)
{
    MI_SYS_BufRef_t *pstNewBufRef;
    MI_S32 isOutputEnabled;

    MI_SYS_BUG_ON(2620, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(2621, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2623, !pstOutputPort->pstChnPass->pstDevChn || pstOutputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(2625, !pstBufRef);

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

    MI_SYS_BUG_ON(2657, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(2658, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2660, !pstOutputPort->pstChnPass->pstDevChn || pstOutputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(2662, !pstBufRef);

    iValidFifoCnt = pstOutputPort->u32UsrFifoCount - CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt);
    if (iValidFifoCnt > 0 && _MI_SYS_IMPL_IsOutputPortEnabled(pstOutputPort))
    {
        pstNewBufRef = mi_sys_dup_bufref(pstBufRef, NULL, NULL, pstOutputPort->pstChnPass->pstDevChn->u32ChannelId);
        if (!pstNewBufRef)
        {
            DBG_WRN(2675, "mi_sys_dup_bufref_into_output_fifo_queue no mem!\n");
            return;
        }
        mi_sys_add_to_queue_tail(pstNewBufRef, &pstOutputPort->stUsrGetFifoBufQueue);
        pstOutputPort->u64UsrGetFifoBufQueueAddCnt++;

        while (pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count > iValidFifoCnt)
        {
            MI_SYS_BufRef_t *pstTmpBufRef = mi_sys_remove_from_queue_head(&pstOutputPort->stUsrGetFifoBufQueue);

            if (!pstTmpBufRef)
                return;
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

    MI_SYS_BUG_ON(2711, !pstIntputPort || pstIntputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(2712, !pstIntputPort->pstChnPass || pstIntputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2714, !pstIntputPort->pstChnPass->pstDevChn || pstIntputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(2716, !pstBufRef);

    if (!_MI_SYS_IMPL_IsInputPortEnabled(pstIntputPort) || !pstIntputPort->bNeedLockBindIn)
    {
        MI_SYS_BufRef_t *pstTmpBufRef;

        while ((pstTmpBufRef = mi_sys_remove_from_queue_head(&pstIntputPort->stDumpBindInBufQueue)))
            mi_sys_release_bufref(pstTmpBufRef);
        return;
    }

    pstNewBufRef = mi_sys_dup_bufref(pstBufRef, NULL, NULL, pstIntputPort->pstChnPass->pstDevChn->u32ChannelId);
    if (!pstNewBufRef)
    {
        DBG_WRN(2727, "mi_sys_dup_bufref_into_BindIn_queue no mem!\n");
        return;
    }
    mi_sys_add_to_queue_tail(pstNewBufRef, &pstIntputPort->stDumpBindInBufQueue);

    while (pstIntputPort->stDumpBindInBufQueue.queue_buf_count > 1)
    {
        MI_SYS_BufRef_t *pstTmpBufRef = mi_sys_remove_from_queue_head(&pstIntputPort->stDumpBindInBufQueue);

        if (!pstTmpBufRef)
            MI_SYS_BUG_ON(2737, 1);
        mi_sys_release_bufref(pstTmpBufRef);
    }
}

void _MI_SYS_IMPL_DupBufrefIntoInjectQueue(MI_SYS_InputPort_t *pstIntputPort, MI_SYS_BufRef_t *pstBufRef)
{
    MI_SYS_BufRef_t *pstNewBufRef;

    MI_SYS_BUG_ON(2760, !pstIntputPort || pstIntputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(2761, !pstIntputPort->pstChnPass || pstIntputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2763, !pstIntputPort->pstChnPass->pstDevChn || pstIntputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(2765, !pstBufRef);

    if (!_MI_SYS_IMPL_IsInputPortEnabled(pstIntputPort) || !pstIntputPort->bNeedLockInject)
    {
        MI_SYS_BufRef_t *pstTmpBufRef;

        while ((pstTmpBufRef = mi_sys_remove_from_queue_head(&pstIntputPort->stDumpInjectBufQueue)))
            mi_sys_release_bufref(pstTmpBufRef);
        return;
    }

    pstNewBufRef = mi_sys_dup_bufref(pstBufRef, NULL, NULL, pstIntputPort->pstChnPass->pstDevChn->u32ChannelId);
    if (!pstNewBufRef)
    {
        DBG_WRN(2776, "mi_sys_dup_bufref_into_BindIn_queue no mem!\n");
        return;
    }
    mi_sys_add_to_queue_tail(pstNewBufRef, &pstIntputPort->stDumpInjectBufQueue);

    while (pstIntputPort->stDumpInjectBufQueue.queue_buf_count > 1)
    {
        MI_SYS_BufRef_t *pstTmpBufRef = mi_sys_remove_from_queue_head(&pstIntputPort->stDumpInjectBufQueue);

        if (!pstTmpBufRef)
            MI_SYS_BUG_ON(2786, 1);
        mi_sys_release_bufref(pstTmpBufRef);
    }
}

static inline void _MI_SYS_IMPL_AddToListTail(MI_SYS_BufRef_t *pstBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence)
{
    struct CamOsListHead_t *pCurList;
    struct CamOsListHead_t *insertListhead = (struct CamOsListHead_t *)((char *)pstBufRef + nlist_mem_offset);
    MI_SYS_BufRef_t *pstCurBuf;

    for (pCurList = pListHead->pPrev; pCurList != pListHead; pCurList = pCurList->pPrev)
    {
        pstCurBuf = (MI_SYS_BufRef_t *)((char *)pCurList - nlist_mem_offset);
        MI_SYS_BUG_ON(2814, bCheckChnIdCoherence && pstCurBuf->u32ChannelId != pstBufRef->u32ChannelId);
        if (pstBufRef->uTimeStamp.s64FireTimeStampInNS >= pstCurBuf->uTimeStamp.s64FireTimeStampInNS)
            break;
    }
    CAM_OS_LIST_ADD(insertListhead, pCurList);
}

static inline void _MI_SYS_IMPL_AddToListHead(MI_SYS_BufRef_t *pstNewBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence)
{
    struct CamOsListHead_t *pCurList;
    struct CamOsListHead_t *insertListhead = (struct CamOsListHead_t *)((char *)pstNewBufRef + nlist_mem_offset);
    MI_SYS_BufRef_t *pstCurBuf;

    CAM_OS_LIST_FOR_EACH(pCurList, pListHead)
    {
        pstCurBuf = (MI_SYS_BufRef_t *)((char *)pCurList - nlist_mem_offset);
        MI_SYS_BUG_ON(2837, bCheckChnIdCoherence && pstCurBuf->u32ChannelId != pstNewBufRef->u32ChannelId);
        if (pstCurBuf->uTimeStamp.s64FireTimeStampInNS >= pstNewBufRef->uTimeStamp.s64FireTimeStampInNS)
            break;
    }
    CAM_OS_LIST_ADD_TAIL(insertListhead, pCurList);
}

MI_S32 _MI_SYS_IMPL_InputPortRewindBuf(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bDirectTask)
{
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pstBufRef->pCBData;

    MI_SYS_BUG_ON(2856, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(2857, !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2859, !pstInputPort->pstChnPass->pstDevChn || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(2861, pstInputPort->pstChnPass->pstDevChn->u32ChannelId != pstBufRef->u32ChannelId);
    DBG_INFO(2863, "pstBufRef:%p, pstBufAllocation:%p\n", pstBufRef, pstBufRef->pstBufAllocation);

    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    if (_MI_SYS_IMPL_IsInputPortEnabled(pstInputPort))
    {
        if (!bDirectTask)
        {
            _MI_SYS_IMPL_AddToListHead(pstBufRef, &pstInputPort->pstDevPass->cur_working_input_queue,
                                       offsetof(MI_SYS_BufRef_t, list_in_pass), FALSE);
            _MI_SYS_IMPL_AddToListHead(pstBufRef, &pstInputPort->cur_working_input_queue,
                                       offsetof(MI_SYS_BufRef_t, list_in_port), TRUE);
        }
        else
        {
            _MI_SYS_IMPL_AddToListHead(pstBufRef, &pstInputPort->pstDevPass->direct_input_queue,
                                       offsetof(MI_SYS_BufRef_t, list_in_pass), FALSE);
            _MI_SYS_IMPL_AddToListHead(pstBufRef, &pstInputPort->direct_input_queue,
                                       offsetof(MI_SYS_BufRef_t, list_in_port), TRUE);
        }
        CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    }
    else
    {
        CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);
        mi_sys_release_bufref(pstBufRef);
    }
    pstInputPort->u32RewindCnt++;

    return MI_SUCCESS;
}

MI_SYS_Allocator_Collection_t g_stGlobalVBPOOLAllocatorCollection;

static inline void _MI_SYS_IMPL_FlushNReleaseBuf(MI_SYS_BufRef_t *pstBufRef)
{
    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (pstBufRef->bufinfo.stRawData.pVirAddr && pstBufRef->bufinfo.stRawData.u32ContentSize)
            MI_SYS_IMPL_FlushInvCache(pstBufRef->bufinfo.stRawData.pVirAddr, pstBufRef->bufinfo.stRawData.u32ContentSize);
    }
    else if (pstBufRef->bufinfo.eBufType != E_MI_SYS_BUFDATA_META
             && pstBufRef->bufinfo.stFrameData.ePhylayoutType != REALTIME_FRAME_DATA)
    {
        if (pstBufRef->bufinfo.stFrameData.pVirAddr[0] && pstBufRef->bufinfo.stFrameData.u32BufSize)
            MI_SYS_IMPL_FlushInvCache(pstBufRef->bufinfo.stFrameData.pVirAddr[0], pstBufRef->bufinfo.stFrameData.u32BufSize);
    }
    mi_sys_release_bufref(pstBufRef);
}

static MI_S32 _MI_SYS_IMPL_InputPortFinishBuf(MI_SYS_BufRef_t *pstBufRef)
{
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pstBufRef->pCBData;

    MI_SYS_BUG_ON(2925, !pstInputPort);
    MI_SYS_BUG_ON(2926, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    DBG_INFO(2927, "pstBufAllocation:%p\n", pstBufRef->pstBufAllocation);

    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
    CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);

    _MI_SYS_IMPL_FlushNReleaseBuf(pstBufRef);
    pstInputPort->u32FinishCnt++;

    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_OutputPortRewindBuf(MI_SYS_BufRef_t *pstBufRef, MI_BOOL bDirectTask)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON(2942, !pstBufRef);
    pstOutputPort = (MI_SYS_OutputPort_t *)pstBufRef->pCBData;
    MI_SYS_BUG_ON(2944, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    if (!((pstBufRef->bufinfo.eBufType >= E_MI_SYS_BUFDATA_FRAME && pstBufRef->bufinfo.eBufType <= E_MI_SYS_BUFDATA_MULTIPLANE
           && pstBufRef->bufinfo.stFrameData.ePhylayoutType == REALTIME_FRAME_DATA)
          || bDirectTask))
    {
        MI_SYS_BUG_ON(2952, pstBufRef->pstBufAllocation == NULL);
        MI_SYS_BUG_ON(2953, pstBufRef->pstBufAllocation->ops.OnRelease != _MI_SYS_IMPL_Ouputport_wrapper_allocation_on_release);
        MI_SYS_BUG_ON(2955, pstBufRef->pstBufAllocation->private1 == NULL);
        pstBufRef->pstBufAllocation->ops.OnRelease = pstBufRef->pstBufAllocation->private1;
        pstBufRef->pstBufAllocation->private1 = NULL;
        pstBufRef->pstBufAllocation->private2 = NULL;
        CamOsAtomicDecReturn(&pstOutputPort->totalOutputPortInUsedBuf);
    }
    mi_sys_release_bufref(pstBufRef);
    pstOutputPort->u32RewindCnt++;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_CopyBufinfoFromUsr(MI_SYS_BufInfo_t *pstInternalBufInfo, MI_SYS_BufInfo_t *pstUsrBufInfo)
{
    int i;

    pstInternalBufInfo->u64Pts = pstUsrBufInfo->u64Pts;
    pstInternalBufInfo->bEndOfStream = pstUsrBufInfo->bEndOfStream;

    switch (pstInternalBufInfo->eBufType)
    {
        case E_MI_SYS_BUFDATA_RAW:
            if (pstUsrBufInfo->stRawData.u32ContentSize > pstInternalBufInfo->stRawData.u32BufSize)
            {
                DBG_WRN(2980, "Usr BufInfo invalid\n");
                break;
            }
            pstInternalBufInfo->stRawData.u32ContentSize = pstUsrBufInfo->stRawData.u32ContentSize;
            break;
        case E_MI_SYS_BUFDATA_FRAME:
            pstInternalBufInfo->stFrameData.eCompressMode = pstUsrBufInfo->stFrameData.eCompressMode;
            pstInternalBufInfo->stFrameData.eFieldType = pstUsrBufInfo->stFrameData.eFieldType;
            pstInternalBufInfo->stFrameData.eTileMode = pstUsrBufInfo->stFrameData.eTileMode;
            pstInternalBufInfo->stFrameData.stContentCropWindow = pstUsrBufInfo->stFrameData.stContentCropWindow;
            pstInternalBufInfo->u64SidebandMsg = pstUsrBufInfo->u64SidebandMsg;
            break;
        case E_MI_SYS_BUFDATA_META:
            DBG_WRN(3004, " should not arrive here!");
            break;
        case E_MI_SYS_BUFDATA_MULTIPLANE:
            for (i = 0; i < pstInternalBufInfo->stFrameDataMultiPlane.u8SubPlaneNum; i++)
            {
                pstInternalBufInfo->stFrameDataMultiPlane.stSubPlanes[i].eCompressMode =
                    pstUsrBufInfo->stFrameDataMultiPlane.stSubPlanes[i].eCompressMode;
                pstInternalBufInfo->stFrameDataMultiPlane.stSubPlanes[i].ePixelFormat =
                    pstUsrBufInfo->stFrameDataMultiPlane.stSubPlanes[i].ePixelFormat;
            }
            break;
        default:
            MI_SYS_BUG_ON(3007, 1);
    }

    return MI_SUCCESS;
}

MI_SYS_BufRef_t *_MI_SYS_IMPL_AllocBufDefaultPolicy(struct MI_SYS_DevChn_s *pstDevChn, struct MI_SYS_BufConf_s *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, OnBufRefRelFunc onRelCB, void *pCBData, MI_U8 *buf_name)
{
    MI_SYS_BufferAllocation_t *pBufAllocation;
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_ModDev_t *pstModDev;

    MI_SYS_BUG_ON(3021, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(3022, !pstBufConfig);
    MI_SYS_BUG_ON(3023, !pstBufExtraConf);
    pstModDev = pstDevChn->pstModDev;
    MI_SYS_BUG_ON(3026, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pBufAllocation = mi_sys_alloc_from_allocator_collection(&pstModDev->stAllocatorCollection, pstBufConfig, pstBufExtraConf);
    if (!pBufAllocation)
        pBufAllocation = mi_sys_alloc_from_allocator_collection(&g_stGlobalVBPOOLAllocatorCollection, pstBufConfig, pstBufExtraConf);
    if (!pBufAllocation)
    {
        MI_U64 u64BufInfo = MI_SYS_CHN_BUFINFO(pstDevChn->pstModDev, pstDevChn->u32ChannelId);

        pBufAllocation = mi_sys_alloc_from_mma_allocators(pstDevChn->pu8MMAHeapName, (char *)buf_name, pstBufConfig,
                                                          pstBufExtraConf, u64BufInfo);
        if (!pBufAllocation && pstDevChn->pu8MMAHeapName && !strcmp(pstDevChn->pu8MMAHeapName, "MMU_MMA"))
            pBufAllocation = mi_sys_alloc_from_mma_allocators(NULL, (char *)buf_name, pstBufConfig, pstBufExtraConf, u64BufInfo);
        if (!pBufAllocation)
        {
            DBG_WRN(3048, "Can't Find Buf Allocation Error\n");
            return NULL;
        }
    }

    pstBufRef = mi_sys_create_bufref(pBufAllocation, pstBufConfig, onRelCB, pCBData, pstDevChn->u32ChannelId);
    if (!pstBufRef)
    {
        pBufAllocation->ops.OnRelease(pBufAllocation);
        DBG_ERR(3056, "Create BufRef Faild\n");
        return NULL;
    }
    MI_SYS_BUG_ON(3060, CamOsAtomicRead(&pstBufRef->pstBufAllocation->ref_cnt) != 1);

    return pstBufRef;
}

MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortInfo(MI_SYS_ChnPort_t *pstChnPort)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    MI_SYS_InputPort_t *pstInputPort;
    MI_U32 u32PassId;
    MI_U32 u32PortId;

    MI_SYS_BUG_ON(3072, pstChnPort == NULL);

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(3078, !pstModDev);
        MI_SYS_BUG_ON(3079, pstModDev->u32DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(3080, pstModDev->u32DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(3083, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
        MI_SYS_BUG_ON(3084, pstModDev->u32DevPassNum > MI_SYS_MAX_DEV_PASS_CNT);
        DBG_INFO(3085, " found pstModDev[%d,%u], want pstChnPort[%d,%u]\n", pstModDev->eModuleId, pstModDev->u32DevId,
                 pstChnPort->eModId, pstChnPort->u32DevId);

        if (pstModDev->eModuleId == pstChnPort->eModId && pstModDev->u32DevId == pstChnPort->u32DevId)
        {
            if (pstChnPort->u32PortId < pstModDev->u32DevInputPortNum && pstChnPort->u32ChnId < pstModDev->u32DevChnNum)
            {
                if (pstModDev->astModuleDevOps.onGetInterBindInputPortPassId)
                {
                    pstModDev->astModuleDevOps.onGetInterBindInputPortPassId(pstModDev, pstChnPort, &u32PassId, &u32PortId,
                                                                            pstModDev->pUsrData);
                    MI_SYS_BUG_ON(3101, u32PassId >= pstModDev->u32DevPassNum);
                    MI_SYS_BUG_ON(3102, u32PortId >= pstModDev->astDevPass[u32PassId].u32InputPortNum);
                }
                else
                {
                    u32PassId = 0;
                    u32PortId = pstChnPort->u32PortId;
                }
                MI_SYS_BUG_ON(3110, pstChnPort->u32PortId >= pstModDev->u32DevInputPortNum);

                pstInputPort = &pstModDev->astDevChn[pstChnPort->u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
                if (pstInputPort)
                    goto exit;
            }
            break;
        }
    }

    DBG_ERR(3117, "not found [eModId %d,u32DevId %u]\n", pstChnPort->eModId, pstChnPort->u32DevId);
    pstInputPort = NULL;

exit:
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);
    return pstInputPort;
}

MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetOutputPortInfo(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bNeedDefaultPrint)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_U32 u32PassId;
    MI_U32 u32PortId;

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(3136, !pstModDev);
        MI_SYS_BUG_ON(3137, pstModDev->u32DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(3138, pstModDev->u32DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(3141, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
        MI_SYS_BUG_ON(3142, pstModDev->u32DevPassNum > MI_SYS_MAX_DEV_PASS_CNT);

        if (pstModDev->eModuleId == pstChnPort->eModId && pstModDev->u32DevId == pstChnPort->u32DevId)
        {
            if (pstChnPort->u32PortId < pstModDev->u32DevOutputPortNum && pstChnPort->u32ChnId < pstModDev->u32DevChnNum)
            {
                if (pstModDev->astModuleDevOps.onGetInterBindOutputPortPassId)
                {
                    pstModDev->astModuleDevOps.onGetInterBindOutputPortPassId(pstModDev, pstChnPort, &u32PassId,
                                                                             &u32PortId, pstModDev->pUsrData);
                    MI_SYS_BUG_ON(3158, u32PassId >= pstModDev->u32DevPassNum);
                    MI_SYS_BUG_ON(3159, u32PortId >= pstModDev->u32DevOutputPortNum);
                }
                else
                {
                    u32PassId = pstModDev->u32DevPassNum - 1;
                    u32PortId = pstChnPort->u32PortId;
                }
                MI_SYS_BUG_ON(3166, u32PortId >= pstModDev->astDevPass[u32PassId].u32OutputPortNum);

                pstOutputPort = &pstModDev->astDevChn[pstChnPort->u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                if (pstOutputPort)
                    goto exit;
            }
            break;
        }
    }

    if (bNeedDefaultPrint)
        DBG_WRN(3173, "not found [eModId %d,u32DevId %u, chnID=%u, outputPortId=%u]\n", pstChnPort->eModId,
                pstChnPort->u32DevId, pstChnPort->u32ChnId, pstChnPort->u32PortId);
    pstOutputPort = NULL;

exit:
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);
    return pstOutputPort;
}

inline MI_SYS_ModDev_t *_MI_SYS_IMPL_GetModDevInfoById(MI_ModuleId_e eModId, MI_U32 u32DevId)
{
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pListCurDev;
    MI_SYS_ModDev_t *pstModDev = NULL;

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pListCurDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        if (pListCurDev)
        {
            MI_SYS_BUG_ON(3193, pListCurDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
            if (pListCurDev->eModuleId == eModId && pListCurDev->u32DevId == u32DevId)
            {
                pstModDev = pListCurDev;
                break;
            }
        }
    }
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);

    return pstModDev;
}

inline MI_SYS_DevChn_t *_MI_SYS_IMPL_GetDevChnInfo(MI_U64 u64BufInfo)
{
    MI_SYS_DevChn_t *pstDevChnInfo = NULL;
    MI_BOOL bChnBuf;

    if (u64BufInfo)
    {
        MI_SYS_BUG_ON(3211, MI_SYS_MAGIC_NUM(u64BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
        bChnBuf = MI_SYS_BUFINFO_CHN_BUF(u64BufInfo);
        if (bChnBuf)
        {
            struct MI_SYS_ModDev_s *pstModDev = MI_SYS_BUFINFO_MODDEV(u64BufInfo);
            MI_U32 u32ChnId = MI_SYS_BUFINFO_CHNID(u64BufInfo);

            if (pstModDev && u32ChnId < pstModDev->u32DevChnNum)
                pstDevChnInfo = &pstModDev->astDevChn[u32ChnId];
        }
    }

    return pstDevChnInfo;
}

MI_SYS_BufRef_t *_MI_SYS_IMPL_UserGetOutputPortBuf(MI_SYS_ChnPort_t *pstChnPort)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_BufRef_t *pstRetBufRef;

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort)
        return NULL;
    MI_SYS_BUG_ON(3241, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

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
    CamOsMemCacheCreate(&g_miSysBufrefCachep, "g_miSysBufrefCachep", sizeof(MI_SYS_BufRef_t), 1);
    CamOsMemCacheCreate(&mi_sys_inputtaskinfo_cachep, "mi_sys_internal_inputtaskinfo_cachep",
                        sizeof(mi_sys_InternalChnInputTaskInfo_t), 1);
    CamOsMemCacheCreate(&mi_sys_outputtaskinfo_cachep, "mi_sys_internal_inputtaskinfo_cachep",
                        sizeof(mi_sys_InternalChnOutputTaskInfo_t), 1);
    CamOsMemCacheCreate(&g_miSysMmaAllocationCachep, "g_miSysMmaAllocationCachep", sizeof(mi_sys_mma_buf_allocation_t), 1);
    CamOsMemCacheCreate(&g_miSysChunkCachep, "g_miSysChunkCachep", sizeof(mi_sys_chunk_t), 1);
    CamOsMemCacheCreate(&g_miSysCustAllocationCachep, "mi_sys_cust_allocation_cachep",
                        sizeof(mi_sys_cust_buf_allocation_t), 1);
    DBG_INFO(3288, "%p, %p, %p\n", &g_miSysBufrefCachep, &mi_sys_inputtaskinfo_cachep, &mi_sys_outputtaskinfo_cachep);
    DBG_INFO(3289, "%p, %p\n", &g_miSysMmaAllocationCachep, &g_miSysChunkCachep);
    CamOsMemCacheCreate(&g_miSysBufhandledataCachep, "mi_sys_bufhandle_cachep", sizeof(MI_SYS_BufHandleIdrData_t), 1);
    CamOsMemCacheCreate(&g_miSysRingpoolRecordCachep, "mi_sys_ringpool_record_cachep", sizeof(mi_sys_internal_record_t), 1);

    return MI_SUCCESS;
}

MI_S32 _MI_SYS_IMPL_MemCacheDestroy(void)
{
    CamOsMemCacheDestroy(&g_miSysBufrefCachep);
    CamOsMemCacheDestroy(&mi_sys_inputtaskinfo_cachep);
    CamOsMemCacheDestroy(&mi_sys_outputtaskinfo_cachep);
    CamOsMemCacheDestroy(&g_miSysMmaAllocationCachep);
    CamOsMemCacheDestroy(&g_miSysChunkCachep);
    CamOsMemCacheDestroy(&g_miSysCustAllocationCachep);
    CamOsMemCacheDestroy(&g_miSysBufhandledataCachep);
    CamOsMemCacheDestroy(&g_miSysRingpoolRecordCachep);

    return MI_SUCCESS;
}

static inline MI_S32 CreateIMIHeap(void)
{
    mi_sys_mma_allocator_t *pmmaAllocator;

    pmmaAllocator = mi_sys_mma_allocator_create("imi_mma_heap", 0x20000000, 0x43800);
    if (pmmaAllocator)
    {
        CamOsTsemDown(&g_mmaListSemlock);
        CAM_OS_LIST_ADD_TAIL(&pmmaAllocator->list, &g_mmaHeapList);
        CamOsTsemUp(&g_mmaListSemlock);
        CamOsPrintf("mi_sys_mma_allocator_create success, heap_base_addr=%llx length=%lx \n",
                    pmmaAllocator->heap_base_cpu_bus_addr, pmmaAllocator->length);
    }
    else
    {
        DBG_ERR(3356, "mi_sys_mma_allocator_create fail \n");
        return MI_ERR_SYS_FAILED;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_MmaHeapInit(void)
{
    int j, k;
    int miu = -1;
    mi_sys_mma_allocator_t *pmma_allocator;
    const MI_SYSCFG_MemoryInfo_t *pstMem = NULL;
    unsigned long mmuSize = 0;
    unsigned long long mmuReservertStart = 0;

    for (j = 0; j < mstar_driver_boot_mma_buffer_num; j++)
    {
        if (mma_config[j].size == 0)
            continue;

        if (!strncmp("MMU_MMA", mma_config[j].name, 7))
        {
            char *szChipName = mi_sys_GetPlatformName();

            if (!strcmp(szChipName, "I2M") && CamOsChipRevision() == 1)
            {
                MI_SYSCFG_GetMemoryInfo(&pstMem);
                if (pstMem && pstMem->u32TotalSize == 0x4000000)
                {
                    mmuReservertStart = mma_config[j].reserved_start;
                    miu = mma_config[j].miu;
                    mmuSize = mma_config[j].size;
                    mma_config[j].miu = 0;
                    mma_config[j].size = 0;
                    memset(mma_config[j].name, 0, sizeof(mma_config[j].name));
                    continue;
                }
            }
        }
        else if (mma_config[j].miu == miu && mmuSize)
        {
            if (mma_config[j].reserved_start > mmuReservertStart)
                mma_config[j].reserved_start = mmuReservertStart;
            mma_config[j].size += mmuSize;
            miu = -1;
            mmuSize = 0;
        }

        for (k = 0; k < strlen(mma_config[j].name); k++)
            printk(KERN_NOTICE "%c", mma_config[j].name[k]);
        printk(KERN_NOTICE "    miu=%d,sz=%lx  reserved_start=%p\n", mma_config[j].miu, mma_config[j].size,
               (void *)(unsigned long)mma_config[j].reserved_start);

        if (mma_config[j].reserved_start == INVALID_PHY_ADDR)
        {
            CamOsPrintf("fail,error,reserved size is not 0,but reserved_start is INVALID_PHY_ADDR,may memblock_find_in_range fail\n");
            MI_SYS_BUG_ON(3417, 1);
        }
        MI_SYS_BUG_ON(3421, mma_config[j].reserved_start % PAGE_SIZE);

        pmma_allocator = mi_sys_mma_allocator_create(mma_config[j].name, mma_config[j].reserved_start, mma_config[j].size);
        if (pmma_allocator)
        {
            CamOsTsemDown(&g_mmaListSemlock);
            CAM_OS_LIST_ADD_TAIL(&pmma_allocator->list, &g_mmaHeapList);
            CamOsTsemUp(&g_mmaListSemlock);
            MI_SYS_BUG_ON(3444, deleteKRange(pmma_allocator->heap_base_cpu_bus_addr, pmma_allocator->length) != MI_SUCCESS);
            if (pmma_allocator->bEnableMmu)
            {
                int miuBlockId = mi_sys_GetIdleBlockIndx(0, false);

                pmma_allocator->pstMmaMmuInfo->miu_block_id = miuBlockId;
                mi_sys_SetAccessFromVpaOnly(miuBlockId, pmma_allocator->heap_base_cpu_bus_addr,
                                            pmma_allocator->heap_base_cpu_bus_addr + pmma_allocator->length, 1);
            }
            printk(KERN_NOTICE "mi_sys_mma_allocator_create success, heap_base_addr=%llx length=%lx \n",
                   pmma_allocator->heap_base_cpu_bus_addr, pmma_allocator->length);
        }
        else
        {
            CamOsPrintf("mi_sys_mma_allocator_create fail \n");
            return MI_ERR_SYS_NOMEM;
        }
    }

    CreateIMIHeap();

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_MmaHeapExit(void)
{
    int ret;
    mi_sys_mma_allocator_t *pst_mma_allocator;
    struct CamOsListHead_t *pos, *q;

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        MI_SYS_BUG_ON(3478, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        MI_SYS_BUG_ON(3479, CAM_OS_LIST_EMPTY(&pst_mma_allocator->list));
        if (strncmp("imi_mma_heap", pst_mma_allocator->heap_name, strlen(pst_mma_allocator->heap_name)))
        {
            ret = addKRange(pst_mma_allocator->heap_base_cpu_bus_addr, pst_mma_allocator->length);
            MI_SYS_BUG_ON(3483, ret != MI_SUCCESS);
            if (pst_mma_allocator->bEnableMmu)
                mi_sys_SetAccessFromVpaOnly(pst_mma_allocator->pstMmaMmuInfo->miu_block_id,
                                            pst_mma_allocator->heap_base_cpu_bus_addr,
                                            pst_mma_allocator->heap_base_cpu_bus_addr + pst_mma_allocator->length, 0);
        }
        ret = mi_sys_mma_allocator_destory(pst_mma_allocator);
        MI_SYS_BUG_ON(3492, ret != MI_SUCCESS);
    }
    CamOsTsemUp(&g_mmaListSemlock);
    g_mmuMmaEnable = FALSE;

    return MI_SUCCESS;
}

MI_SYS_BufRef_t *_MI_SYS_IMPL_UserGetInputPortBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConfig, MI_S32 s32TimeOutMs)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_BufferAllocation_t *pBufAllocation;
    MI_SYS_BufRef_t *pstBufRef;
    MI_BOOL bHaveInputBuf;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtraConf;

    memset(&stFrameBufExtraConf, 0, sizeof(stFrameBufExtraConf));
    DBG_ENTER(3513);

    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort);
    if (!pstInputPort)
    {
        DBG_ERR(3518, "not found InputPort in [eModId %d,u32DevId %u, u32ChnId %u]\n", pstChnPort->eModId,
                pstChnPort->u32DevId, pstChnPort->u32ChnId);
        return NULL;
    }
    MI_SYS_BUG_ON(3523, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    if (!_MI_SYS_IMPL_IsInputPortEnabled(pstInputPort))
    {
        DBG_WRN(3526, "Input port(%d , %d , %d) is diabled\n", pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                pstInputPort->pstChnPass->pstDevChn->u32ChannelId, pstInputPort->u32PortId);
        return NULL;
    }

    if (s32TimeOutMs < 0)
        s32TimeOutMs = 20;
    CamOsConditionTimedWait(&pstInputPort->inputBufCntWaitqueue,
                            CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt)
                                    + CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt)
                                < 4,
                            s32TimeOutMs);
    bHaveInputBuf = CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt)
                        + CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt)
                    < 4;
    if (!bHaveInputBuf)
        return NULL;

    stFrameBufExtraConf.u16BufHAlignment = pstInputPort->stInputBufExtraConf.u16BufHAlignment;
    stFrameBufExtraConf.u16BufVAlignment = pstInputPort->stInputBufExtraConf.u16BufVAlignment;
    stFrameBufExtraConf.u16BufChromaAlignment = pstInputPort->stInputBufExtraConf.u16BufChromaAlignment;
    _mi_sys_setBufClearFlag(&stFrameBufExtraConf, pstInputPort->bClearWholeBuf);

    if (pstInputPort->pstCusBufAllocator)
    {
        pBufAllocation = pstInputPort->pstCusBufAllocator->ops->alloc(pstInputPort->pstCusBufAllocator,
                                                                      (char *)pstInputPort->u8PortBufName,
                                                                      pstBufConfig, &stFrameBufExtraConf);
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
                                                       &stFrameBufExtraConf, _MI_SYS_IMPL_UserPutInputPortBuf_Ref_CB,
                                                       pstInputPort, pstInputPort->u8PortBufName);
        if (!pstBufRef)
            return NULL;
    }

    MI_SYS_BUG_ON(3583, pstBufRef->onRelCB != _MI_SYS_IMPL_UserPutInputPortBuf_Ref_CB);
    CamOsAtomicIncReturn(&pstInputPort->usrLockedInjectBufCnt);

    return pstBufRef;
}

static inline char *parese_Cmdline(char *str)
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
    printk(KERN_NOTICE "function:%s,pCmd_Section:%s\n", __FUNCTION__, pCmd_Section);

    return pCmd_Section;
}

static short unsigned int miuProtectSetValue[16];

static MI_S32 parse_miuprotect_file(void)
{
    struct file *filp = NULL;
    MI_S32 ret = 0;
    mm_segment_t fs;
    unsigned char uclength = 0;
    char *dString[16];
    char *ps8After = NULL;
    char *pMiuProtect = NULL;
    char *pMiuProtectBuf;
    char strPathDef[50] = "";

    pMiuProtect = CamOsMemAlloc(100);
    if (pMiuProtect == NULL)
    {
        DBG_ERR(3691, "parse_miuprotect_file malloc failed!\n");
        return MI_ERR_SYS_FAILED;
    }
    pMiuProtectBuf = pMiuProtect;
    memset(pMiuProtect, 0, 100);

    if (strcmp(default_config_path, "ABABABABABABABABABAB") == 0)
        strncpy(strPathDef, "/config/", strlen("/config/"));
    else
        strcpy(strPathDef, default_config_path);
    strcat(strPathDef, "miuprotect.txt");

    filp = filp_open(strPathDef, O_RDONLY, 0644);
    if (IS_ERR_OR_NULL(filp))
    {
        DBG_INFO(3707, "read miuprotect.txt failed! The miu whitelist will use default values.\n");
        goto exit;
    }

    fs = get_fs();
    set_fs(KERNEL_DS);
    filp->f_op->llseek(filp, 0, SEEK_SET);
    ret = vfs_read(filp, pMiuProtect, 100, &filp->f_pos);
    filp_close(filp, NULL);
    set_fs(fs);
    if (ret == 0)
    {
        DBG_ERR(3721, "read miuprotect.txt failed!\n");
        goto exit;
    }

    while ((dString[uclength] = strsep(&pMiuProtect, ",")) != NULL)
    {
        miuProtectSetValue[uclength] = CamOsStrtoul(dString[uclength], &ps8After, 0);
        uclength++;
        if (uclength >= 16)
            break;
    }
    if (uclength == 0)
        goto exit;

    CamOsMemRelease(pMiuProtectBuf);
    return MI_SUCCESS;

exit:
    CamOsMemRelease(pMiuProtectBuf);
    return MI_ERR_SYS_FAILED;
}

static inline void _MI_SYS_IMPL_CheckLXMEMLen(void)
{
    char *str = NULL;
    const MI_SYSCFG_MmapInfo_t *mmap = NULL;

    str = parese_Cmdline("LX_MEM");
    if (str == NULL)
    {
        CamOsPrintf("\x1b[0;36m LX MEM length is not set in cmdline...\n");
        return;
    }
    if (!MI_SYSCFG_GetMmapInfo("E_LX_MEM", &mmap))
    {
        CamOsPrintf("Get LX_MEM fail in mmap ....\n");
        return;
    }
    if (mmap->u32Size != CamOsStrtoul(str, NULL, 0))
        CamOsPrintf("\x1b[0;36m sn lx len:mmap->u32Size:0x%x,but kernel len:0x%lx,fail!!!!\n", mmap->u32Size,
                    CamOsStrtoul(str, NULL, 0));
}

static void _MI_SYS_IMPL_SetMmuHeapVpaOnly(MI_BOOL bEnable)
{
    mi_sys_mma_allocator_t *pst_mma_allocator = NULL;
    struct CamOsListHead_t *pos, *q;

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        if (pst_mma_allocator->bEnableMmu)
        {
            mi_sys_SetAccessFromVpaOnly(pst_mma_allocator->pstMmaMmuInfo->miu_block_id, pst_mma_allocator->heap_base_cpu_bus_addr,
                                        pst_mma_allocator->heap_base_cpu_bus_addr + pst_mma_allocator->length, bEnable);
            break;
        }
    }
    CamOsTsemUp(&g_mmaListSemlock);
}

void MI_SYS_IMPL_Suspend(void)
{
    if (g_bHwSupportMmu && g_mmuMmaEnable)
        _MI_SYS_IMPL_SetMmuHeapVpaOnly(FALSE);
}

MI_S32 MI_SYS_IMPL_Resume(void)
{
    if (!MDrv_MIU_Init())
    {
        DBG_ERR(3806, "MDrv_MIU_Init FAIL \n");
        return MI_ERR_SYS_FAILED;
    }

    mi_sys_ResumeMiuProtect();

    if (g_bHwSupportMmu && g_mmuMmaEnable)
    {
        mi_sys_mma_allocator_t *pst_mma_allocator = NULL;
        struct CamOsListHead_t *pos, *q;
        MI_U16 u16PageMode = mi_sys_mma_GetPageMode();
        unsigned short nRegion, nReplaceRegion;

        CamOsTsemDown(&g_mmaListSemlock);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
        {
            pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
            if (pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__
                || CAM_OS_LIST_EMPTY(&pst_mma_allocator->list))
            {
                DBG_ERR(3826, "pst_mma_allocator Invalid \n");
                goto exit_fail;
            }

            if (pst_mma_allocator->bEnableMmu)
            {
                int i;
                MI_S32 s32ret;

                nRegion = (mi_sys_Cpu2Miu_BusAddr(pst_mma_allocator->heap_base_cpu_bus_addr) >> (27 + u16PageMode)) & (0x1f >> u16PageMode);
                nReplaceRegion = (0x60000000 >> (27 + u16PageMode)) & (0x1f >> u16PageMode);
                MDrv_MMU_Reset();
                MDrv_MMU_SetPageSize(u16PageMode);
                s32ret = MDrv_MMU_SetRegion(nReplaceRegion, nRegion);
                if (s32ret)
                    s32ret = MDrv_MMU_SetRegion(nRegion, nRegion);
                if (s32ret)
                {
                    DBG_ERR(3862, "MDrv_MMU_SetRegion error\n");
                    goto exit_fail;
                }
                MDrv_MMU_CallbackFunc(_MI_SYS_MMU_Callback);
                MDrv_MMU_Enable(1);

                for (i = 0; i < 1024; i++)
                {
                    if (CamOsAtomicRead(&pst_mma_allocator->pstMmaMmuInfo->mmu_va_entry_refcnt[i]))
                    {
                        MMU_MMA_PA_Slice_t *pstMMUPASlice = pst_mma_allocator->pstMmaMmuInfo->mmu_va2pa_map[i];
                        unsigned short u16entry;

                        if (pstMMUPASlice < &pst_mma_allocator->pstMmaMmuInfo->mmu_pa_slices[0]
                            || pstMMUPASlice >= &pst_mma_allocator->pstMmaMmuInfo->mmu_pa_slices[1024])
                        {
                            DBG_ERR(3883, "pstMMUPASlice Invalid\n");
                            goto exit_fail;
                        }
                        u16entry = i;
                        MDrv_MMU_Map(u16entry, (pstMMUPASlice->phy_addr >> (17 + u16PageMode)) & 0x3FF);
                    }
                }
                break;
            }
        }
        CamOsTsemUp(&g_mmaListSemlock);
        _MI_SYS_IMPL_SetMmuHeapVpaOnly(TRUE);
    }
    return MI_SUCCESS;

exit_fail:
    CamOsTsemUp(&g_mmaListSemlock);
    return MI_ERR_SYS_FAILED;
}

MI_S32 test_hw_timer(void *pUsrData)
{
    CamOsPrintf("test \n");
    return 0;
}

MI_S32 MI_SYS_IMPL_Init(void)
{
    MI_S32 ret = MI_SUCCESS;
    int k;
    MI_SYS_Version_t mi_version;

    DBG_ENTER(3912);
    mi_sys_RecodeTimeStamp(3913, "MI_SYS_IMPL_Init");

    if (gSysInitCount == 0)
    {
        CamOsTsemInit(&g_miSysGlobalSysInit, 1);
        CamOsTsemInit(&mi_sys_global_devLastCmdqLock, 1);
        CamOsTsemInit(&g_miSysUserMapHashSemphore, 1);
        CamOsTsemInit(&g_mmaListSemlock, 1);
        CamOsTsemInit(&g_miSysMmaHeapPhyHashSemalock, 1);
        CamOsTsemInit(&mi_sys_global_dev_list_semlock, 1);
        CamOsTsemInit(&g_miSysGlobalSramInfo, 1);
        CamOsTsemInit(&g_miSysTsem_hw_timer, 1);
        init_waitqueue_head(&mi_sys_SramWaitCond);
        init_waitqueue_head(&g_miSysRwLockWaitqueue);
        CamOsWorkQueueCreate(&g_miSysWorkQueue, "mi_wq", 128);
        CamOsWorkQueueCreate(&gp_miCmdqWorkQueue, "mi_cmdq_wq", 128);
    }

    CamOsTsemDown(&g_miSysGlobalSysInit);
    if (gSysInitCount == 0)
    {
        int j;

        mi_sys_ProductHashGuard();
        CamOsSpinInit(&g_miSysRwSpinlock);
        CamOsSpinInit(&g_miSysspinlock_hw_timer);
        CAM_OS_INIT_LIST_HEAD(&mi_sys_global_dev_list);
        for (j = 0; j < E_MI_MODULE_ID_MAX; j++)
        {
            CAM_OS_INIT_LIST_HEAD(&mi_sys_module_pri_mma_heap_dev_list[j]);
            CamOsMutexInit(&g_miSysModulePriMmaHeapDevListMute[j]);
            CAM_OS_INIT_LIST_HEAD(&mi_sys_module_output_pri_mma_heap_dev_list[j]);
            CamOsMutexInit(&g_miSysModuleOutputPriMmaHeapDevListMute[j]);
        }
        CAM_OS_INIT_LIST_HEAD(&mi_sys_user_getbuf_info_list);
        CamOsMutexInit(&g_miSysUserGetbufInfoListMute);
        CamOsIdrInit(&g_miSysBufHandleIdr);
        CAM_OS_INIT_LIST_HEAD(&mi_sys_direct_buf_info_list);
        CamOsMutexInit(&g_miSysDirectBufInfoListMute);
        _MI_SYS_IMPL_MemCacheCreate();

        if (!MDrv_MIU_Init())
        {
            DBG_EXIT_ERR(3962, "MDrv_MIU_Init FAIL \n");
            ret = MI_ERR_SYS_FAILED;
            goto exit;
        }

        DBG_INFO(3967, "[[debug]] INVALID_PHY_ADDR=%lx   %s %d   name:", INVALID_PHY_ADDR, __FUNCTION__, 3967);
        for (j = 0; j < mstar_driver_boot_mma_buffer_num; j++)
        {
            if (mma_config[j].size == 0)
                continue;
            for (k = 0; k < strlen(mma_config[j].name); k++)
                DBG_INFO(3974, "%c", mma_config[j].name[k]);
            DBG_INFO(3976, "    miu=%d,sz=%lx  reserved_start=%lx\n", mma_config[j].miu, mma_config[j].size,
                     mma_config[j].reserved_start);
        }

        _MI_SYS_IMPL_Drv_Proc_Init();
        MI_SYSCFG_SetupMmapLoader();

        if (parse_miuprotect_file() == MI_SUCCESS)
        {
            g_kernelProtectClientId = miuProtectSetValue;
            g_kprotectEnabled = 0;
        }
        else
        {
            g_kernelProtectClientId = MDrv_MIU_GetDefaultClientID_KernelProtect();
            g_kprotectEnabled = 1;
        }
        init_glob_miu_kranges();
        DBG_INFO(4001, "debgug:init_glob_miu_kranges done\n");

        MI_SYSCFG_SetupIniLoader();
        _MI_SYS_IMPL_CheckLXMEMLen();

        if (_MI_SYS_IMPL_MmaHeapInit() != MI_SUCCESS)
        {
            DBG_EXIT_ERR(4013, "mma heap init fail\n");
            ret = MI_ERR_SYS_NOMEM;
            goto exit;
        }

        mi_sys_init_allocator_collection(&g_stGlobalVBPOOLAllocatorCollection);
        MI_SYSCFG_InitCmdqMmapInfo();
        _MI_SYS_IMPL_Proc_Sys_Debug_Register();
        MI_SYS_LOG_IMPL_Init();
        MI_SYS_IMPL_GetVersion(&mi_version);
        printk(KERN_NOTICE "%s\n", mi_version.u8Version);
    }

    gSysInitCount++;
    DBG_INFO(4044, "gSysInitCount:%d\n", gSysInitCount);
    mi_sys_RecodeTimeStamp(4045, "MI_SYS_IMPL_Init end");
    DBG_EXIT_OK(4047);

exit:
    CamOsTsemUp(&g_miSysGlobalSysInit);
    return ret;
}

MI_S32 MI_SYS_IMPL_Exit(void)
{
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(4057);
    CamOsTsemDown(&g_miSysGlobalSysInit);

    if (gSysInitCount == 1)
    {
        int j;

        ret = MI_SYS_IMPL_CheckExitReady();
        if (ret != MI_SUCCESS)
        {
            DBG_EXIT_ERR(4082, "MI_SYS_IMPL_CheckExitReady fail\n");
            goto exit;
        }

        MI_SYS_LOG_IMPL_Exit();
        _MI_SYS_IMPL_Proc_Sys_Debug_UnRegister();
        mi_sys_deinit_allocator_collection(&g_stGlobalVBPOOLAllocatorCollection);
        MI_SYSCFG_ExitCmdqMmapInfo();
        _MI_SYS_IMPL_MmaHeapExit();
        exit_glob_miu_kranges();
        MI_SYSCFG_MmapLoaderExit();
        MI_SYSCFG_ReleaseIniLoader();
        _MI_SYS_IMPL_Drv_Proc_Exit();
        _MI_SYS_IMPL_MemCacheDestroy();
        for (j = 0; j < E_MI_MODULE_ID_MAX; j++)
        {
            CamOsMutexDestroy(&g_miSysModulePriMmaHeapDevListMute[j]);
            CamOsMutexDestroy(&g_miSysModuleOutputPriMmaHeapDevListMute[j]);
        }
        CamOsTsemDeinit(&mi_sys_global_devLastCmdqLock);
        CamOsTsemDeinit(&g_miSysUserMapHashSemphore);
        CamOsTsemDeinit(&g_mmaListSemlock);
        CamOsTsemDeinit(&g_miSysMmaHeapPhyHashSemalock);
        CamOsTsemDeinit(&mi_sys_global_dev_list_semlock);
        CamOsTsemDeinit(&g_miSysGlobalSramInfo);
        CamOsIdrDestroy(&g_miSysBufHandleIdr);
        CamOsMutexDestroy(&g_miSysUserGetbufInfoListMute);
        CamOsMutexDestroy(&g_miSysDirectBufInfoListMute);
        CamOsWorkQueueDestroy(g_miSysWorkQueue);
        CamOsWorkQueueDestroy(gp_miCmdqWorkQueue);
        if (g_miSysPstDirectBufAllocator)
        {
            g_miSysPstDirectBufAllocator->ops->OnRelease(g_miSysPstDirectBufAllocator);
            g_miSysPstDirectBufAllocator = NULL;
        }
    }

    if (gSysInitCount > 0)
        gSysInitCount--;
    DBG_INFO(4142, "gSysInitCount:%d\n", gSysInitCount);
    DBG_EXIT_OK(4145);

exit:
    CamOsTsemUp(&g_miSysGlobalSysInit);
    if (gSysInitCount == 0)
        CamOsTsemDeinit(&g_miSysGlobalSysInit);
    return ret;
}

void MI_SYS_IMPL_ExitAll(void)
{
    while (gSysInitCount && MI_SYS_IMPL_Exit() == MI_SUCCESS)
        ;
}

inline MI_S32 MI_SYS_IMPL_CheckExitReady(void)
{
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pstModDev = NULL;
    int i;
    int miDevNum = 0;

    for (i = 0; i < 100; i++)
    {
        if (CAM_OS_LIST_EMPTY(&mi_sys_global_dev_list))
            return MI_SUCCESS;

        CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
        {
            pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
            miDevNum++;
        }
        if (miDevNum == 1 && pstModDev->eModuleId == E_MI_MODULE_ID_SYS)
            return MI_SUCCESS;

        CamOsMsSleep(100);
    }

    DBG_ERR(4189, "--------------FAIL:MI_SYS_IMPL_ExitSYS TimeOut!!!---------------\n");
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        DBG_ERR(4193, "pstModDev:%d not exit!\n", pstModDev->eModuleId);
    }
    return MI_ERR_SYS_BUSY;
}

MI_S32 MI_SYS_IMPL_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate,
                               MI_U32 u32DstFrmrate)
{
    MI_S32 ret;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(4208);
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
    if (!pstInputPort || pstInputPort->bEnableUserPicture)
    {
        DBG_EXIT_ERR(4215, "InputPort(%d %d %d %d) userPicture (%d)\n", pstDstChnPort->eModId,
                     pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId,
                     pstInputPort ? pstInputPort->bEnableUserPicture : 0);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstSrcChnPort, TRUE);
    DBG_INFO(4222, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstDstChnPort->eModId,
             pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId, pstSrcChnPort->eModId,
             pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
    if (!pstOutputPort)
    {
        DBG_EXIT_ERR(4229, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId,
                     pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    ret = _MI_SYS_IMPL_BindChannelPort(pstInputPort, pstOutputPort, u32SrcFrmrate, u32DstFrmrate,
                                       E_MI_SYS_BIND_TYPE_FRAME_BASE, 0, FALSE);
    if (ret != MI_SUCCESS)
    {
        DBG_EXIT_ERR(4237, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstDstChnPort->eModId,
                     pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId,
                     pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId,
                     pstSrcChnPort->u32PortId);
    }
    DBG_EXIT_OK(4241);
    return ret;
}

MI_S32 MI_SYS_IMPL_BindChnPort2(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate,
                                MI_U32 u32DstFrmrate, MI_SYS_BindType_e eBindType, MI_U32 u32BindParam)
{
    MI_S32 ret;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(4253);
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
    if (!pstInputPort || pstInputPort->bEnableUserPicture)
    {
        DBG_EXIT_ERR(4260, "InputPort(%d %d %d %d) userPicture (%d)\n", pstDstChnPort->eModId,
                     pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId,
                     pstInputPort ? pstInputPort->bEnableUserPicture : 0);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstSrcChnPort, TRUE);
    DBG_INFO(4267, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstDstChnPort->eModId,
             pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId, pstSrcChnPort->eModId,
             pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
    if (!pstOutputPort)
    {
        DBG_EXIT_ERR(4274, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId,
                     pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    ret = _MI_SYS_IMPL_BindChannelPort(pstInputPort, pstOutputPort, u32SrcFrmrate, u32DstFrmrate, eBindType,
                                       u32BindParam, FALSE);
    if (ret != MI_SUCCESS)
    {
        DBG_EXIT_ERR(4283, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstDstChnPort->eModId,
                     pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId,
                     pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId,
                     pstSrcChnPort->u32PortId);
    }
    DBG_EXIT_OK(4287);
    return ret;
}

inline MI_S32 MI_SYS_IMPL_BindAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevPass_t *pstDevPassNext, *pstDevPassPrev;
    MI_S32 s32PassIdxPrev, s32PassIdxNext;
    MI_U32 u32InnerBindInputPortId, u32InnerBindOutputPortId;

    MI_SYS_BUG_ON(4302, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(4303, !pstModDev->u32DevPassNum);

    for (s32PassIdxPrev = 0; s32PassIdxPrev < pstModDev->u32DevPassNum - 1; s32PassIdxPrev++)
    {
        pstDevPassPrev = &pstModDev->astDevPass[s32PassIdxPrev];
        MI_SYS_BUG_ON(4309, !pstDevPassPrev);
        MI_SYS_BUG_ON(4310, pstDevPassPrev->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
        if (pstDevPassPrev->stPassOpsInfo.CheckPassSkipMode
            && pstDevPassPrev->stPassOpsInfo.CheckPassSkipMode(pstModDev, u32ChnId, pstModDev->pUsrData)
                   != E_MI_SYS_PASS_SKIP_NONE)
            continue;

        for (s32PassIdxNext = s32PassIdxPrev + 1; s32PassIdxNext < pstModDev->u32DevPassNum; s32PassIdxNext++)
        {
            pstDevPassNext = &pstModDev->astDevPass[s32PassIdxNext];
            MI_SYS_BUG_ON(4324, !pstDevPassNext);
            MI_SYS_BUG_ON(4325, pstDevPassNext->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
            if (pstDevPassNext->stPassOpsInfo.CheckPassSkipMode
                && pstDevPassNext->stPassOpsInfo.CheckPassSkipMode(pstModDev, u32ChnId, pstModDev->pUsrData)
                       != E_MI_SYS_PASS_SKIP_NONE)
                continue;

            if (pstDevPassNext->stPassOpsInfo.OnGetPassInnerBindInputPort)
            {
                u32InnerBindInputPortId = pstDevPassNext->stPassOpsInfo.OnGetPassInnerBindInputPort(
                    pstModDev, u32ChnId, s32PassIdxPrev, pstModDev->pUsrData);
                if (u32InnerBindInputPortId == 0xFFFF)
                    continue;
                MI_SYS_BUG_ON(4343, u32InnerBindInputPortId >= pstDevPassNext->u32InputPortNum);
            }
            else
            {
                u32InnerBindInputPortId = 0;
            }

            if (pstDevPassPrev->stPassOpsInfo.OnGetPassInnerBindOutputPort)
            {
                u32InnerBindOutputPortId = pstDevPassPrev->stPassOpsInfo.OnGetPassInnerBindOutputPort(
                    pstModDev, u32ChnId, s32PassIdxNext, pstModDev->pUsrData);
                if (u32InnerBindOutputPortId == 0xFFFF)
                    continue;
                MI_SYS_BUG_ON(4358, u32InnerBindOutputPortId >= pstDevPassPrev->u32OutputPortNum);
            }
            else
            {
                u32InnerBindOutputPortId = pstDevPassPrev->u32OutputPortNum - 1;
            }

            pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[s32PassIdxNext].pstInputPorts[u32InnerBindInputPortId];
            pstOutputPort =
                &pstModDev->astDevChn[u32ChnId].astChnPass[s32PassIdxPrev].pstOutputPorts[u32InnerBindOutputPortId];
            ret = _MI_SYS_IMPL_BindChannelPort(pstInputPort, pstOutputPort, 1, 1,
                                               E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME
                                                   | E_MI_SYS_BIND_TYPE_HW_AUTOSYNC,
                                               0, TRUE);
            break;
        }
    }
    return ret;
}

inline MI_S32 MI_SYS_IMPL_UnBindAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId)
{
    MI_S32 ret = MI_ERR_SYS_FAILED;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_InputPort_t *pstInputPort;
    MI_S32 s32PassIdx, s32PassNext;
    MI_SYS_ChnPass_t *pstPassNext;
    MI_SYS_OutputPort_t *pstBindPeerOutputPort;
    MI_U32 u32BindInputPortId;

    MI_SYS_BUG_ON(4389, u32ChnId >= pstModDev->u32DevChnNum);
    pstDevChn = &pstModDev->astDevChn[u32ChnId];

    for (s32PassIdx = 0; s32PassIdx < pstModDev->u32DevPassNum - 1; s32PassIdx++)
    {
        for (s32PassNext = s32PassIdx + 1; s32PassNext < pstModDev->u32DevPassNum; s32PassNext++)
        {
            pstPassNext = &pstDevChn->astChnPass[s32PassNext];
            u32BindInputPortId = 0;
            if (pstPassNext->pstDevPass->stPassOpsInfo.OnGetPassInnerBindInputPort)
            {
                u32BindInputPortId = pstPassNext->pstDevPass->stPassOpsInfo.OnGetPassInnerBindInputPort(
                    pstModDev, u32ChnId, s32PassIdx, pstModDev->pUsrData);
                if (u32BindInputPortId == 0xFFFF)
                    continue;
                MI_SYS_BUG_ON(4406, u32BindInputPortId >= pstPassNext->pstDevPass->u32InputPortNum);
            }

            pstInputPort = &pstPassNext->pstInputPorts[u32BindInputPortId];
            pstBindPeerOutputPort = pstInputPort->pstBindPeerOutputPort;
            if (pstBindPeerOutputPort && pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev == pstModDev)
                ret = _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstBindPeerOutputPort);
        }
    }
    return ret;
}

static inline MI_S32 _MI_SYS_IMPL_UnBindAllChnPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId)
{
    MI_SYS_DevChn_t *pstDevChn;
    MI_S32 s32PassId;
    MI_U32 u32PortId;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *n;

    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON(4439, !pstDevChn);
    MI_SYS_BUG_ON(4440, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);

    for (s32PassId = pstModDev->u32DevPassNum - 1; s32PassId >= 0; s32PassId--)
    {
        pstChnPass = &pstDevChn->astChnPass[s32PassId];
        MI_SYS_BUG_ON(4445, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);

        for (u32PortId = 0; u32PortId < pstChnPass->u32InputPortNum; u32PortId++)
        {
            pstInputPort = &pstChnPass->pstInputPorts[u32PortId];
            MI_SYS_BUG_ON(4450, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
            MI_SYS_BUG_ON(4451, pstInputPort->pstChnPass != pstChnPass);
            if (pstInputPort->pstBindPeerOutputPort)
            {
                MI_SYS_BUG_ON(4457, CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
                _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstInputPort->pstBindPeerOutputPort);
                MI_SYS_BUG_ON(4459, pstInputPort->pstBindPeerOutputPort);
                MI_SYS_BUG_ON(4460, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
            }
        }

        for (u32PortId = 0; u32PortId < pstChnPass->u32OutputPortNum; u32PortId++)
        {
            pstOutputPort = &pstChnPass->pstOutputPorts[u32PortId];
            MI_SYS_BUG_ON(4467, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
            MI_SYS_BUG_ON(4468, pstOutputPort->pstChnPass->pstDevChn != pstDevChn);
            CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstOutputPort->stBindPeerInputPortList)
            {
                pstInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
                MI_SYS_BUG_ON(4473, !pstInputPort);
                MI_SYS_BUG_ON(4474, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
                _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
                MI_SYS_BUG_ON(4476, pstInputPort->pstBindPeerOutputPort);
                MI_SYS_BUG_ON(4477, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
            }
        }
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_UnBindAllDevPasses(MI_SYS_ModDev_t *pstModDev)
{
    MI_S32 i;

    MI_SYS_BUG_ON(4488, !pstModDev);
    MI_SYS_BUG_ON(4489, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    for (i = 0; i < pstModDev->u32DevChnNum; i++)
        _MI_SYS_IMPL_UnBindAllChnPasses(pstModDev, i);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 ret;

    DBG_ENTER(4504);
    if (!pstSrcChnPort && !pstDstChnPort)
    {
        DBG_WRN(4508, "PARAM pstSrcChnPort and pstDstChnPort are NULL!!!\n");
        return MI_SUCCESS;
    }

    if (!pstSrcChnPort)
    {
        pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
        if (!pstInputPort)
        {
            DBG_EXIT_ERR(4518, "InputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId,
                         pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        if (!pstInputPort->pstBindPeerOutputPort)
            return MI_ERR_SYS_UNEXIST;
        return _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstInputPort->pstBindPeerOutputPort);
    }

    if (!pstDstChnPort)
    {
        struct CamOsListHead_t *pos;
        struct CamOsListHead_t *n;

        pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstSrcChnPort, TRUE);
        if (!pstOutputPort)
        {
            DBG_EXIT_ERR(4540, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId,
                         pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }

        ret = MI_ERR_SYS_FAILED;
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstOutputPort->stBindPeerInputPortList)
        {
            pstInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
            ret = _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
            if (ret != MI_SUCCESS)
            {
                DBG_EXIT_ERR(4554, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d) , ret = %x\n",
                             pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                             pstInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                             pstInputPort->pstChnPass->pstDevChn->u32ChannelId, pstInputPort->u32PortId,
                             pstSrcChnPort->eModId, pstSrcChnPort->u32DevId,
                             pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId, ret);
                return ret;
            }
        }
        return ret;
    }

    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
    if (!pstInputPort)
    {
        DBG_EXIT_ERR(4567, "InputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId,
                     pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstSrcChnPort, TRUE);
    if (!pstOutputPort)
    {
        DBG_EXIT_ERR(4576, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId,
                     pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    ret = _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
    if (ret != MI_SUCCESS)
    {
        DBG_EXIT_ERR(4585, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d) , ret = %x\n", pstDstChnPort->eModId,
                     pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId,
                     pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId,
                     pstSrcChnPort->u32PortId, ret);
    }
    DBG_EXIT_OK(4589);
    return ret;
}

MI_S32 MI_SYS_IMPL_GetChnPortFrameRate(MI_SYS_ChnPort_t *pstChnPort_t, MI_U32 *pu32InPortFrameRate,
                                       MI_U32 *pu32OutPortFrameRate)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(4600);
    MI_SYS_BUG_ON(4601, !pstChnPort_t);

    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort_t);
    if (pstInputPort)
    {
        MI_SYS_BUG_ON(4608, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        if (pu32InPortFrameRate)
            *pu32InPortFrameRate =
                (pstInputPort->stDstFrmrate.u32Num << 16) + (pstInputPort->stDstFrmrate.u32Den & 0xFFFF);
    }
    else if (pu32InPortFrameRate)
    {
        *pu32InPortFrameRate = 0;
    }

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstChnPort_t, TRUE);
    if (pstOutputPort)
    {
        MI_SYS_BUG_ON(4626, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        DBG_INFO(4627, "ChnPort(%d %d %d %d)\n", pstChnPort_t->eModId, pstChnPort_t->u32DevId,
                 pstChnPort_t->u32ChnId, pstChnPort_t->u32PortId);
        if (pu32OutPortFrameRate)
        {
            CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
            *pu32OutPortFrameRate = (pstOutputPort->stRtFRC[1].stFR.u32Num << 16)
                                    + (pstOutputPort->stRtFRC[1].stFR.u32Den & 0xFFFF);
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        }
    }
    else if (pu32OutPortFrameRate)
    {
        *pu32OutPortFrameRate = 0;
    }

    MI_SYS_BUG_ON(4643, !pstInputPort && !pstOutputPort);
    DBG_EXIT_OK(4644);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnsureOutportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId,
                                               MI_U32 u32PortId, MI_U32 u32BkRefFifoDepth)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(4654);
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    if (u32BkRefFifoDepth > pstOutputPort->u32OutputPortBufCntQuota - 1)
    {
        DBG_EXIT_ERR(4661, "u32BkRefFifoDepth:%d ,u32OutputPortBufCntQuota:%d\n", u32BkRefFifoDepth,
                     pstOutputPort->u32OutputPortBufCntQuota);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstOutputPort->u32DrvBkRefFifoDepth = u32BkRefFifoDepth;
    while (pstOutputPort->u32DrvBkRefFifoDepth < pstOutputPort->stDrvBkRefFifoQueue.queue_buf_count)
    {
        MI_SYS_BufRef_t *pstTmpBufRef = mi_sys_remove_from_queue_head(&pstOutputPort->stDrvBkRefFifoQueue);

        if (!pstTmpBufRef)
            MI_SYS_BUG_ON(4672, 1);
        mi_sys_release_bufref(pstTmpBufRef);
    }

    DBG_EXIT_OK(4676);
    return ret;
}

MI_S32 MI_SYS_IMPL_InjectBuf(MI_SYS_BUF_HANDLE handle, MI_SYS_ChnPort_t *pstChnInputPort)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_InputPort_t *pstInputPort;
    MI_S32 ret;

    DBG_ENTER(4688);
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnInputPort);
    if (!pstInputPort)
    {
        DBG_EXIT_ERR(4709, "InputPort(%d %d %d %d)\n", pstChnInputPort->eModId, pstChnInputPort->u32DevId,
                     pstChnInputPort->u32ChnId, pstChnInputPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstHandleData = _MI_SYS_IMPL_FindBufHandle(handle, E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT, TRUE);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(4693, "handle illegal %d\n", handle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    _MI_SYS_IMPL_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
    ret = MI_SYS_IMPL_EnqueueBufToInputPort(NULL, pstHandleData->pstBufRef, pstInputPort, NULL, TRUE);

    mi_sys_release_bufref(pstHandleData->pstBufRef);
    _MI_SYS_IMPL_FreeBufHandleData(pstHandleData);

    if (ret != MI_SUCCESS)
        DBG_EXIT_ERR(4726, "AddBufrefIntoInputUsrInjectQueue Fail ret = %d\n", ret);
    DBG_EXIT_OK(4728);
    return ret;
}

MI_S32 MI_SYS_IMPL_GetVersion(MI_SYS_Version_t *pstVersion)
{
    MI_U32 len;

    DBG_ENTER(4736);
    len = sizeof(MI_SYS_VERSION_STRING);
    memset(pstVersion->u8Version + len, 0, sizeof(pstVersion->u8Version) - len);
    memcpy(pstVersion->u8Version, MI_SYS_VERSION_STRING, len);
    DBG_INFO(4741, "%s:%d\n", pstVersion->u8Version, strlen((char *)pstVersion->u8Version));
    DBG_EXIT_OK(4742);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetCurPts(MI_U64 *pu64Pts)
{
    CamOsTimespec_t ts;
    MI_U64 u64CurrentBootUs;

    DBG_ENTER(4751);
    CamOsGetMonotonicTime(&ts);
    u64CurrentBootUs = (MI_U64)ts.nSec * 1000000 + ts.nNanoSec / 1000;
    *pu64Pts = g_ptsBase + (u64CurrentBootUs - g_ptsBaseMonoUs);
    DBG_EXIT_OK(4757);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_MiPts2BootTimePts(MI_U64 u64MiPts, MI_U64 *pu64BootPts)
{
    if (!pu64BootPts)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    *pu64BootPts = u64MiPts - g_ptsBase + g_ptsBaseMonoUs;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_InitPtsBase(MI_U64 u64PtsBase)
{
    CamOsTimespec_t ts;

    DBG_ENTER(4765);
    g_ptsBase = u64PtsBase;
    CamOsGetMonotonicTime(&ts);
    g_ptsBaseMonoUs = (MI_U64)ts.nSec * 1000000 + ts.nNanoSec / 1000;
    DBG_EXIT_OK(4770);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SyncPts(MI_U64 u64Pts)
{
    CamOsTimespec_t ts;

    DBG_ENTER(4778);
    g_ptsBase = u64Pts;
    CamOsGetMonotonicTime(&ts);
    g_ptsBaseMonoUs = (MI_U64)ts.nSec * 1000000 + ts.nNanoSec / 1000;
    DBG_EXIT_OK(4782);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCaChe)
{
    MI_S32 ret = MI_SUCCESS;
    unsigned long long cpuBusAddr;

    DBG_ENTER(4792);
    u32Size = PAGE_ALIGN(u32Size);
    if (phyAddr & ~PAGE_MASK)
    {
        DBG_EXIT_ERR(4796, "phyAddr:%lld u32Size:%d\n", phyAddr, u32Size);
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (!u32Size || !ppVirtualAddress)
    {
        DBG_EXIT_ERR(4803, "\n");
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    cpuBusAddr = mi_sys_Miu2Cpu_BusAddr(phyAddr);
    if (!strcmp(mi_sys_GetPlatformName(), "M6") && phyAddr >= 0x60000000)
        cpuBusAddr = phyAddr + 0x100000000ULL;
    *ppVirtualAddress = NULL;
    if (!mi_sys_check_addr_range_mapable(cpuBusAddr, u32Size))
    {
        DBG_EXIT_ERR(4822, "mi_sys_check_addr_range_mapable failed\n");
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    *ppVirtualAddress = mi_sys_do_map_user(cpuBusAddr, u32Size, bCaChe);
    if (!*ppVirtualAddress)
    {
        DBG_EXIT_ERR(4829, "mmap fail\n");
        ret = MI_ERR_SYS_FAILED;
        goto EXIT;
    }
    DBG_EXIT_OK(4833);
EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_Munmap(void *pVirtualAddress, MI_U32 u32Size)
{
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(4842);
    u32Size = PAGE_ALIGN(u32Size);
    if (!pVirtualAddress || !u32Size)
    {
        DBG_EXIT_ERR(4848, "pVirtualAddress=%p , u32Size=%d\n", pVirtualAddress, u32Size);
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    mi_sys_do_unmap_user(pVirtualAddress, u32Size);
    DBG_EXIT_OK(4857);
EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_FlushInvCache(void *va, MI_U32 u32Size)
{
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(4866);
    if (!va || !u32Size)
    {
        DBG_EXIT_ERR(4871, "va:%p , u32Size :%d\n", va, u32Size);
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    if ((unsigned long)va < PAGE_OFFSET && !current->mm)
        goto EXIT;
    CamOsMemFlush(va, u32Size);
    DBG_EXIT_OK(4885);
EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_Va2Pa(void *pVirAddr, MI_PHY *pPhyAddr)
{
    MI_S32 ret;
    unsigned long pfn;
    unsigned long addr = (unsigned long)pVirAddr;
    struct vm_area_struct *vma;

    *pPhyAddr = 0;
    if (!current->mm)
        return MI_ERR_SYS_UNEXIST;
    down_write(&current->mm->mmap_sem);
    vma = find_vma(current->mm, addr);
    if (!vma)
    {
        up_write(&current->mm->mmap_sem);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(4918, addr < vma->vm_start || addr > vma->vm_end);
    ret = follow_pfn(vma, addr, &pfn);
    up_write(&current->mm->mmap_sem);
    if (ret)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    *pPhyAddr = mi_sys_Cpu2Miu_BusAddr(((MI_PHY)pfn << PAGE_SHIFT) + (addr & ~PAGE_MASK));
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetReg(MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask)
{
    MI_PHY phyAddr;
    MI_U32 u32Size;
    MI_U32 u32RegAddrAlign;

    DBG_ENTER(4942);
    phyAddr = Chip_Get_RIU_Phys();
    u32Size = Chip_Get_RIU_Size();
    if (u32RegAddr < phyAddr || u32RegAddr >= phyAddr + u32Size)
    {
        DBG_ERR(4952, "RegAddr %lx is overstep, should between %llx and %llx\n", u32RegAddr, phyAddr, phyAddr + u32Size);
        return MI_ERR_SYS_FAILED;
    }
    u32RegAddrAlign = u32RegAddr & ~0x3;
    OUTREGMSK16(u32RegAddrAlign, u16Value, u16Mask);
    DBG_EXIT_OK(4955);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetReg(MI_U32 u32RegAddr, MI_U16 *pu16Value)
{
    MI_PHY phyAddr;
    MI_U32 u32Size;
    MI_U32 u32RegAddrAlign;

    DBG_ENTER(4971);
    phyAddr = Chip_Get_RIU_Phys();
    u32Size = Chip_Get_RIU_Size();
    if (u32RegAddr < phyAddr || u32RegAddr >= phyAddr + u32Size)
    {
        DBG_ERR(4981, "RegAddr %lx is overstep, should between %llx and %llx\n", u32RegAddr, phyAddr, phyAddr + u32Size);
        return MI_ERR_SYS_FAILED;
    }
    u32RegAddrAlign = u32RegAddr & ~0x3;
    *pu16Value = INREG16(u32RegAddrAlign);
    DBG_EXIT_OK(4984);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U8 *pu8MMAHeapName)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    char *duplicatedName;
    MI_S32 ret;

    DBG_ENTER(4999);
    duplicatedName = mi_strndup(pu8MMAHeapName, MI_SYS_MMA_HEAP_NAME_MAX_LEN);
    if (!duplicatedName)
    {
        DBG_EXIT_ERR(5005, "\n");
        return MI_ERR_SYS_NOMEM;
    }
    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(5013, !pstModDev);
        MI_SYS_BUG_ON(5014, pstModDev->u32DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(5015, pstModDev->u32DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(5018, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
        if (!pstModDev->bEnableMmu)
        {
            if (pstModDev->eModuleId == eModId && pstModDev->u32DevId == u32DevId)
            {
                if (u32ChnId >= pstModDev->u32DevChnNum)
                {
                    DBG_EXIT_ERR(5026, "ModuleId:%d ChnId:%d, DevChnNum:%d", eModId, u32ChnId, pstModDev->u32DevChnNum);
                    CamOsTsemUp(&mi_sys_global_dev_list_semlock);
                    ret = MI_ERR_SYS_ILLEGAL_PARAM;
                    goto EXIT;
                }
                if (pstModDev->astDevChn[u32ChnId].pu8MMAHeapName)
                    CamOsMemRelease(pstModDev->astDevChn[u32ChnId].pu8MMAHeapName);
                pstModDev->astDevChn[u32ChnId].pu8MMAHeapName = duplicatedName;
                DBG_EXIT_OK(5037);
                CamOsTsemUp(&mi_sys_global_dev_list_semlock);
                return MI_SUCCESS;
            }
        }
        else if (pstModDev->eModuleId == eModId && pstModDev->u32DevId == u32DevId)
        {
            CamOsTsemUp(&mi_sys_global_dev_list_semlock);
            DBG_WRN(5046, "Mmu enable ,not support set mma heap! ModuleId:%d ChnId:%d\n", eModId, u32ChnId);
            ret = MI_ERR_SYS_NOT_SUPPORT;
            goto EXIT;
        }
    }
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);
    DBG_EXIT_ERR(5053, "ModuleId:%d ChnId:%d", eModId, u32ChnId);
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

    DBG_ENTER(5069);
    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(5077, !pstModDev);
        MI_SYS_BUG_ON(5078, pstModDev->u32DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(5079, pstModDev->u32DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(5082, pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);
        if (pstModDev->eModuleId == eModId && pstModDev->u32DevId == u32DevId)
        {
            if (u32ChnId >= pstModDev->u32DevChnNum)
            {
                DBG_EXIT_ERR(5089, "ModuleId:%d ChnId:%d, DevChnNum:%d", eModId, u32ChnId, pstModDev->u32DevChnNum);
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
            DBG_EXIT_OK(5102);
            ret = MI_SUCCESS;
            goto EXIT;
        }
    }
    DBG_EXIT_ERR(5109, "ModuleId:%d ChnId:%d\n", eModId, u32ChnId);
    ret = MI_ERR_SYS_FAILED;
EXIT:
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);
    return ret;
}

MI_S32 MI_SYS_IMPL_GetBindbyDest(MI_SYS_ChnPort_t *pstChnInputPort, MI_SYS_ChnPort_t *pstChnOutputPort, MI_SYS_BindType_e *peBindType)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(5122);
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnInputPort);
    pstOutputPort = pstInputPort ? _MI_SYS_IMPL_GetInputportPeer(pstInputPort) : NULL;
    if (!pstInputPort || !pstOutputPort)
    {
        DBG_INFO(5131, "check pstInputPort:0x%x,pstOutputPort:0x%x\n", pstInputPort, pstOutputPort);
        return MI_ERR_SYS_UNEXIST;
    }
    pstChnOutputPort->eModId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
    pstChnOutputPort->u32DevId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId;
    pstChnOutputPort->u32ChnId = pstOutputPort->pstChnPass->pstDevChn->u32ChannelId;
    pstChnOutputPort->u32PortId = pstOutputPort->u32PortId;
    *peBindType = pstInputPort->eBindType;
    DBG_EXIT_OK(5141);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(5151);
    if (!pstChnPort || u32UserFrameDepth > u32BufQueueDepth)
    {
        DBG_EXIT_ERR(5156, "\n");
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(5164, "\n");
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstOutputPort->u32UsrFifoCount = u32UserFrameDepth;
    pstOutputPort->u32OutputPortBufCntQuota = u32BufQueueDepth;
    MI_SYS_InferGraph_OnUsrFifoDepthChanged(pstOutputPort);
    DBG_EXIT_OK(5173);
EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 *pu32UserFrameDepth, MI_U32 *pu32BufQueueDepth)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(5184);
    if (!pstChnPort || (!pu32UserFrameDepth && !pu32BufQueueDepth))
    {
        DBG_EXIT_ERR(5189, "\n");
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(5197, "\n");
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pu32UserFrameDepth)
        *pu32UserFrameDepth = pstOutputPort->u32UsrFifoCount;
    if (pu32BufQueueDepth)
        *pu32BufQueueDepth = pstOutputPort->u32OutputPortBufCntQuota;
    DBG_EXIT_OK(5205);
EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_EnableChnOutputPortLowLatency(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bEnable, MI_U32 u32Param)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(5215);
    if (!pstChnPort)
    {
        DBG_EXIT_ERR(5220, "\n");
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(5228, "\n");
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (bEnable)
    {
        if (u32Param)
        {
            pstOutputPort->bEnableLowLatency = bEnable;
            pstOutputPort->u32LowLatencyParam = u32Param;
        }
    }
    else
    {
        pstOutputPort->bEnableLowLatency = FALSE;
        pstOutputPort->u32LowLatencyParam = 0;
    }
    DBG_EXIT_OK(5245);
EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U32 u32ExtraFlags)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_BufRef_t *pstBufRef;
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevPass_t *pstDevPass;

    DBG_ENTER(5259);
    pstBufRef = _MI_SYS_IMPL_UserGetOutputPortBuf(pstChnPort);
    if (!pstBufRef)
    {
        ret = MI_ERR_SYS_NOBUF;
        goto EXIT;
    }
    pstHandleData = CamOsMemCacheAlloc(&g_miSysBufhandledataCachep);
    if (!pstHandleData)
    {
        mi_sys_release_bufref(pstBufRef);
        DBG_EXIT_ERR(5271, "\n");
        ret = MI_ERR_SYS_NOMEM;
        goto EXIT;
    }
    memset(pstHandleData, 0, sizeof(*pstHandleData));
    pstHandleData->eBufType = E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT;
    pstHandleData->pstBufRef = pstBufRef;
    pstHandleData->stChnPort = *pstChnPort;
    pstHandleData->u32ExtraFlags = u32ExtraFlags;
    if (current->mm)
        pstHandleData->s32Pid = current->tgid;
    if (u32ExtraFlags & MI_SYS_MAP_VA)
    {
        ret = _MI_SYS_IMPL_MmapToUserVirAddr(pstBufRef, TRUE);
        if (ret != MI_SUCCESS)
        {
            MI_SYS_MEM_POISON(5284, pstHandleData, sizeof(*pstHandleData));
            CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstHandleData);
            mi_sys_release_bufref(pstBufRef);
            *BufHandle = -1;
            DBG_EXIT_ERR(5288, "ret = %d\n", ret);
            goto EXIT;
        }
    }
    memcpy(pstBufInfo, &pstBufRef->bufinfo, sizeof(MI_SYS_BufInfo_t));
    DBG_EXIT_OK(5295);
    ret = _MI_SYS_IMPL_AddBufHandle(pstHandleData, BufHandle);
    if (ret != MI_SUCCESS)
    {
        _MI_SYS_IMPL_ReleaseBufHandleData(pstHandleData);
        *BufHandle = -1;
        DBG_EXIT_ERR(5288, "ret = %d\n", ret);
    }
EXIT:
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);
    MI_SYS_BUG_ON(5312, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    pstDevPass = pstOutputPort->pstDevPass;
    MI_SYS_BUG_ON(5314, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    if (!_MI_SYS_IMPL_SelfThreadDrive(pstDevPass) && !CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt))
        MI_SYS_InferGraph_OnUsrFifoDepthChanged(NULL);
    return ret;
}

MI_S32 MI_SYS_IMPL_ChnDupBufHandle(MI_SYS_BUF_HANDLE srcBufHandle, MI_SYS_BUF_HANDLE *pDupTargetBufHandle)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_BufHandleIdrData_t *pstDupHandleData;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(5328);
    pstDupHandleData = CamOsMemCacheAlloc(&g_miSysBufhandledataCachep);
    if (!pstDupHandleData)
    {
        DBG_EXIT_ERR(5348, "\n");
        ret = MI_ERR_SYS_NOMEM;
        goto EXIT;
    }

    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    pstHandleData = CamOsIdrFind(&g_miSysBufHandleIdr, srcBufHandle);
    if (!pstHandleData)
    {
        CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
        _MI_SYS_IMPL_FreeBufHandleData(pstDupHandleData);
        DBG_EXIT_ERR(5333, "BufHandle error %d\n", srcBufHandle);
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    *pstDupHandleData = *pstHandleData;
    pstDupHandleData->pstUserPictureWorkThreadInfo = NULL;
    pstDupHandleData->pstBufRef = mi_sys_dup_bufref(pstHandleData->pstBufRef, pstHandleData->pstBufRef->onRelCB,
                                                    pstHandleData->pstBufRef->pCBData, pstHandleData->pstBufRef->u32ChannelId);
    if (!pstDupHandleData->pstBufRef)
    {
        CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
        _MI_SYS_IMPL_FreeBufHandleData(pstDupHandleData);
        ret = MI_ERR_SYS_NOMEM;
        goto EXIT;
    }
    if (pstDupHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
    {
        MI_SYS_OutputPort_t *pstOutputPort = pstDupHandleData->pstBufRef->pCBData;

        CamOsAtomicIncReturn(&pstOutputPort->usrLockedBufCnt);
    }
    else
    {
        MI_SYS_InputPort_t *pstInputPort = pstDupHandleData->pstBufRef->pCBData;

        CamOsAtomicIncReturn(&pstInputPort->usrLockedInjectBufCnt);
    }
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);

    if (pstDupHandleData->u32ExtraFlags & MI_SYS_MAP_VA)
    {
        ret = _MI_SYS_IMPL_MmapToUserVirAddr(pstDupHandleData->pstBufRef, TRUE);
        if (ret != MI_SUCCESS)
        {
            mi_sys_release_bufref(pstDupHandleData->pstBufRef);
            _MI_SYS_IMPL_FreeBufHandleData(pstDupHandleData);
            *pDupTargetBufHandle = -1;
            DBG_EXIT_ERR(5366, "ret = %d\n", ret);
            goto EXIT;
        }
    }
    ret = _MI_SYS_IMPL_AddBufHandle(pstDupHandleData, pDupTargetBufHandle);
    if (ret != MI_SUCCESS)
    {
        _MI_SYS_IMPL_ReleaseBufHandleData(pstDupHandleData);
        *pDupTargetBufHandle = -1;
        DBG_EXIT_ERR(5366, "ret = %d\n", ret);
    }
EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(5397);
    pstHandleData = _MI_SYS_IMPL_FindBufHandle(BufHandle, E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT, TRUE);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(5402, "BufHandle error %d\n", BufHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(5418, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    _MI_SYS_IMPL_ReleaseBufHandleData(pstHandleData);
    DBG_EXIT_OK(5429);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_S32 s32TimeOutMS, MI_U32 u32ExtraFlags)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_BufRef_t *pstBufRef;
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_DevPass_t *pstDevPass;

    DBG_ENTER(5444);
    pstBufRef = _MI_SYS_IMPL_UserGetInputPortBuf(pstChnPort, pstBufConf, s32TimeOutMS);
    if (!pstBufRef)
    {
        *BufHandle = -1;
        ret = MI_ERR_SYS_NOBUF;
        goto EXIT;
    }
    pstHandleData = CamOsMemCacheAlloc(&g_miSysBufhandledataCachep);
    if (!pstHandleData)
    {
        mi_sys_release_bufref(pstBufRef);
        DBG_EXIT_ERR(5457, "\n");
        ret = MI_ERR_SYS_NOBUF;
        goto EXIT;
    }
    memset(pstHandleData, 0, sizeof(*pstHandleData));
    pstHandleData->eBufType = E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT;
    pstHandleData->pstBufRef = pstBufRef;
    pstHandleData->stChnPort = *pstChnPort;
    pstHandleData->u32ExtraFlags = u32ExtraFlags;
    if (current->mm)
        pstHandleData->s32Pid = current->tgid;
    if (u32ExtraFlags & MI_SYS_MAP_VA)
    {
        ret = _MI_SYS_IMPL_MmapToUserVirAddr(pstBufRef, FALSE);
        if (ret != MI_SUCCESS)
        {
            MI_SYS_MEM_POISON(5472, pstHandleData, sizeof(*pstHandleData));
            CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstHandleData);
            mi_sys_release_bufref(pstBufRef);
            *BufHandle = -1;
            DBG_EXIT_ERR(5476, "ret = %d\n", ret);
            goto EXIT;
        }
    }
    memcpy(pstBufInfo, &pstBufRef->bufinfo, sizeof(MI_SYS_BufInfo_t));
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort);
    MI_SYS_BUG_ON(5484, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstDevPass = pstInputPort->pstDevPass;
    MI_SYS_BUG_ON(5486, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    if (!_MI_SYS_IMPL_SelfThreadDrive(pstDevPass) && !pstInputPort->pstBindPeerOutputPort)
        MI_SYS_InferGraph_OnUsrFifoDepthChanged(NULL);
    DBG_EXIT_OK(5492);
    ret = _MI_SYS_IMPL_AddBufHandle(pstHandleData, BufHandle);
    if (ret != MI_SUCCESS)
    {
        _MI_SYS_IMPL_ReleaseBufHandleData(pstHandleData);
        *BufHandle = -1;
        DBG_EXIT_ERR(5476, "ret = %d\n", ret);
    }
EXIT:
    return ret;
}

MI_S32 MI_SYS_IMPL_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_InputPort_t *pstInputPort;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(5516);
    pstHandleData = _MI_SYS_IMPL_FindBufHandle(BufHandle, E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT, TRUE);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(5522, "BufHandle error %d\n", BufHandle);
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstHandleData->pstUserPictureWorkThreadInfo)
        _MI_SYS_IMPL_StopUserPicture(pstHandleData);
    if (bDropBuf)
    {
        _MI_SYS_IMPL_ReleaseBufHandleData(pstHandleData);
        DBG_EXIT_OK(5544);
        goto EXIT;
    }
    _MI_SYS_IMPL_CopyBufinfoFromUsr(&pstHandleData->pstBufRef->bufinfo, pstBufInfo);
    if (pstHandleData->u32ExtraFlags & MI_SYS_MAP_VA)
        _MI_SYS_IMPL_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
    pstInputPort = pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(5557, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstHandleData->pstBufRef->bufinfo.u32SequenceNumber = MI_SYS_INVLAID_SEQUENCE_NUM;
    pstHandleData->pstBufRef->bufinfo.u32SequenceNumber = MI_SYS_INVLAID_SEQUENCE_NUM;
    pstHandleData->pstBufRef->u32InferFrameNumber = MI_SYS_INVLAID_SEQUENCE_NUM;
    pstHandleData->pstBufRef->s64BufContentTimeStampInNS = mi_sys_get_boot_time_in_ns();
    MI_SYS_IMPL_EnqueueBufToInputPort(NULL, pstHandleData->pstBufRef, pstInputPort, NULL, TRUE);
    mi_sys_release_bufref(pstHandleData->pstBufRef);
    _MI_SYS_IMPL_FreeBufHandleData(pstHandleData);
    DBG_EXIT_OK(5580);
EXIT:
    return ret;
}

inline MI_S32 mi_sys_hw_timer(void *pUsrData)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData = (MI_SYS_BufHandleIdrData_t *)pUsrData;

    MI_SYS_BUG_ON(5590, !pstHandleData || pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT);
    CamOsAtomicSet(&pstHandleData->pstUserPictureWorkThreadInfo->bWakeUp, 1);
    CamOsConditionWakeUpAll(&pstHandleData->pstUserPictureWorkThreadInfo->user_picture_thread_waitqueue);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableUserPicture(MI_SYS_BUF_HANDLE BufHandle)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_InputPort_t *pstInputPort;
    MI_S32 ret = MI_SUCCESS;

    pstHandleData = _MI_SYS_IMPL_FindBufHandle(BufHandle, E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT, FALSE);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(5607, "BufHandle error %d\n", BufHandle);
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (!pstHandleData->pstUserPictureWorkThreadInfo)
    {
        DBG_EXIT_ERR(5612, "BufHandle %d has no user picture\n", BufHandle);
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstInputPort = pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(5619, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (pstInputPort->bEnableUserPicture)
        goto EXIT;
    if (pstInputPort->pstBindPeerOutputPort)
    {
        DBG_EXIT_ERR(5624, "input port  [M:%d CH:%d IN:%d] already bind\n", pstInputPort->pstDevPass->pstModDev->eModuleId,
                     pstInputPort->pstChnPass->pstDevChn->u32ChannelId, pstInputPort->u32PortId);
        ret = MI_ERR_SYS_FAILED;
        goto EXIT;
    }
    ret = MI_SYS_IMPL_RegisterHwTimer(g_hSysDrv, mi_sys_hw_timer, (void *)pstHandleData,
                                      1000 / pstHandleData->pstUserPictureWorkThreadInfo->stUserPictureInfo.u32SrcFrc,
                                      &pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle);
    if (ret != MI_SUCCESS)
        goto EXIT;
    MI_SYS_IMPL_EnableTimer(g_hSysDrv, pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle);
    pstInputPort->bEnableUserPicture = TRUE;
    CamOsAtomicSet(&pstHandleData->pstUserPictureWorkThreadInfo->bEnable, 1);
EXIT:
    return ret;
}

static int mi_sys_internal_user_picture_worker_thread(void *pData)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData = (MI_SYS_BufHandleIdrData_t *)pData;
    MI_SYS_InputPort_t *pstInputPort;

    MI_SYS_BUG_ON(5649, !pstHandleData || pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT);
    pstInputPort = pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(5652, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    while (CAM_OS_OK != CamOsThreadShouldStop())
    {
        if (CamOsAtomicRead(&pstHandleData->pstUserPictureWorkThreadInfo->bEnable)
            && CamOsAtomicRead(&pstHandleData->pstUserPictureWorkThreadInfo->bWakeUp))
        {
            CamOsAtomicSet(&pstHandleData->pstUserPictureWorkThreadInfo->bWakeUp, 0);
            pstHandleData->pstBufRef->bufinfo.u32SequenceNumber = MI_SYS_INVLAID_SEQUENCE_NUM;
            pstHandleData->pstBufRef->bufinfo.u32SequenceNumber = MI_SYS_INVLAID_SEQUENCE_NUM;
            pstHandleData->pstBufRef->u32InferFrameNumber = MI_SYS_INVLAID_SEQUENCE_NUM;
            pstHandleData->pstBufRef->s64BufContentTimeStampInNS = mi_sys_get_boot_time_in_ns();
            MI_SYS_IMPL_GetCurPts(&pstHandleData->pstBufRef->bufinfo.u64Pts);
            if (!pstInputPort->pstBindPeerOutputPort)
                MI_SYS_IMPL_EnqueueBufToInputPort(NULL, pstHandleData->pstBufRef, pstInputPort, NULL, TRUE);
            else
                DBG_ERR(5671, "input port already bind (%d %d %d)\n", pstInputPort->pstDevPass->pstModDev->eModuleId,
                        pstInputPort->pstChnPass->pstDevChn->u32ChannelId, pstInputPort->u32PortId);
        }
        CamOsConditionTimedWait(&pstHandleData->pstUserPictureWorkThreadInfo->user_picture_thread_waitqueue,
                                CamOsAtomicRead(&pstHandleData->pstUserPictureWorkThreadInfo->bWakeUp), 100);
    }
    return 0;
}

MI_S32 MI_SYS_IMPL_ChnInputPortSetUserPicture(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_UserPictureInfo_t *pstUserPictureInfo)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_S32 ret = MI_SUCCESS;
    CamOsThreadAttrb_t tAttr;
    MI_SYS_InputPort_t *pstInputPort;
    char threadName[16];

    memset(&tAttr, 0, sizeof(tAttr));
    pstHandleData = _MI_SYS_IMPL_FindBufHandle(BufHandle, E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT, FALSE);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(5607, "BufHandle error %d\n", BufHandle);
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstInputPort = pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(5710, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (pstHandleData->pstUserPictureWorkThreadInfo)
    {
        DBG_WRN(5714, "BufHandle %d has a user picture already\n", BufHandle);
        ret = MI_ERR_SYS_BUSY;
        goto EXIT;
    }
    if (pstUserPictureInfo->u32SrcFrc == 0 || pstUserPictureInfo->u32SrcFrc > 1000)
    {
        DBG_EXIT_ERR(5715, "u32SrcFrc %d out of range 1~1000\n", pstUserPictureInfo->u32SrcFrc);
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstInputPort->bEnableUserPicture)
    {
        DBG_EXIT_ERR(5714, "input port has a user picture already\n");
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstHandleData->pstUserPictureWorkThreadInfo = CamOsMemAlloc(sizeof(MI_SYS_UserPictureWotkThreadInfo_t));
    if (!pstHandleData->pstUserPictureWorkThreadInfo)
    {
        DBG_EXIT_ERR(5723, "alloc pstUserPictureWorkThreadInfo fail\n");
        ret = MI_ERR_SYS_NOMEM;
        goto EXIT;
    }
    pstHandleData->pstUserPictureWorkThreadInfo->stUserPictureInfo.u32SrcFrc = pstUserPictureInfo->u32SrcFrc;
    CamOsConditionInit(&pstHandleData->pstUserPictureWorkThreadInfo->user_picture_thread_waitqueue);
    tAttr.szName = threadName;
    memcpy(threadName, "user_picture", sizeof("user_picture"));
    tAttr.nPriority = 95;
    tAttr.nStackSize = 0;
    if (CamOsThreadCreate(&pstHandleData->pstUserPictureWorkThreadInfo->user_picture_thread_handle, &tAttr,
                          (void *(*)(void *))mi_sys_internal_user_picture_worker_thread, (void *)pstHandleData) != CAM_OS_OK)
    {
        CamOsMemRelease(pstHandleData->pstUserPictureWorkThreadInfo);
        pstHandleData->pstUserPictureWorkThreadInfo = NULL;
        DBG_EXIT_ERR(5741, "create user picture work thread fail\n");
        ret = MI_ERR_SYS_FAILED;
        goto EXIT;
    }
EXIT:
    return ret;
}

static void _MI_SYS_IMPL_StopUserPicture(MI_SYS_BufHandleIdrData_t *pstHandleData)
{
    MI_SYS_InputPort_t *pstInputPort = pstHandleData->pstBufRef->pCBData;

    MI_SYS_BUG_ON(5773, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstInputPort->bEnableUserPicture = FALSE;
    CamOsAtomicSet(&pstHandleData->pstUserPictureWorkThreadInfo->bEnable, 0);
    if (pstHandleData->pstUserPictureWorkThreadInfo->user_picture_thread_handle)
    {
        if (pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle)
            MI_SYS_IMPL_ModTimer(g_hSysDrv, pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle, 1);
        _MI_SYS_DestroyThread(&pstHandleData->pstUserPictureWorkThreadInfo->user_picture_thread_handle);
    }
    if (pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle)
    {
        MI_SYS_IMPL_DisableTimer(g_hSysDrv, pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle);
        MI_SYS_IMPL_UnRegisterHwTimer(g_hSysDrv, pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle);
    }
    CamOsMemRelease(pstHandleData->pstUserPictureWorkThreadInfo);
    pstHandleData->pstUserPictureWorkThreadInfo = NULL;
}

MI_S32 MI_SYS_IMPL_DisableUserPicture(MI_SYS_BUF_HANDLE BufHandle)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;

    pstHandleData = _MI_SYS_IMPL_FindBufHandle(BufHandle, E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT, FALSE);
    if (!pstHandleData || !pstHandleData->pstUserPictureWorkThreadInfo)
    {
        DBG_EXIT_ERR(5761, "BufHandle error %d\n", BufHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    return MI_SYS_IMPL_ChnInputPortPutBuf(BufHandle, NULL, TRUE);
}

MI_S32 _MI_SYS_IMPL_ConfigDevChnPrivateMMAHeap(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize)
{
    struct CamOsListHead_t *pos, *q;
    MI_PHY phyAddr;
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap;
    mi_sys_mma_allocator_t *pst_mma_allocator;
    char modulePrefixName[12];
    char szMMAHeapName[32];
    MI_U8 nameBuf[64];
    char *strtoken;
    MI_U32 u32blkSize;

    memset(szMMAHeapName, 0, sizeof(szMMAHeapName));
    if (u8MMAHeapName)
        strncpy(szMMAHeapName, (char *)u8MMAHeapName, min(strlen((char *)u8MMAHeapName), sizeof(szMMAHeapName) - 1));
    strtoken = strchr(szMMAHeapName, '#');
    if (strtoken)
    {
        if (strtoken == szMMAHeapName + sizeof(szMMAHeapName))
            strtoken = NULL;
        else
            *strtoken++ = '\0';
    }

    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &mi_sys_module_pri_mma_heap_dev_list[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_LIST_ENTRY(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
        MI_SYS_BUG_ON(5839, !pstDevChnPriMMAHeap);
        if ((!strtoken && pstDevChnPriMMAHeap->u32Devid == u32Devid && pstDevChnPriMMAHeap->s32ChnId == s32ChnId)
            || (strtoken && !strncmp(strtoken, (char *)pstDevChnPriMMAHeap->au8MmaName, strlen(strtoken))))
        {
            if (u32PrivateHeapSize)
            {
                CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
                return MI_ERR_SYS_EXIST;
            }
            if (pstDevChnPriMMAHeap->privheap_chunk_mgr.avail < pstDevChnPriMMAHeap->privheap_chunk_mgr.length)
            {
                dump_chunk_mgr_printk(&pstDevChnPriMMAHeap->privheap_chunk_mgr);
                CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
                return MI_ERR_SYS_BUSY;
            }
            CAM_OS_LIST_DEL(pos);
            CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);

            CamOsTsemDown(&g_mmaListSemlock);
            CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
            {
                pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
                MI_SYS_BUG_ON(5887, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
                phyAddr = pstDevChnPriMMAHeap->u64DevPrivHeapBasePA;
                if ((phyAddr >= MI_SYS_IMI_PHY_ADDR_START && phyAddr < MI_SYS_IMI_PHY_ADDR_END)
                    || (mi_sys_Miu2Cpu_BusAddr(phyAddr) >= pst_mma_allocator->heap_base_cpu_bus_addr
                        && mi_sys_Miu2Cpu_BusAddr(phyAddr) <= pst_mma_allocator->heap_base_cpu_bus_addr + pst_mma_allocator->length))
                {
                    CAM_OS_LIST_DEL(&pstDevChnPriMMAHeap->privheap_chunk_mgr.children_list);
                    CAM_OS_INIT_LIST_HEAD(&pstDevChnPriMMAHeap->privheap_chunk_mgr.children_list);
                    break;
                }
            }
            CamOsTsemUp(&g_mmaListSemlock);

            mi_sys_deinit_chunk(&pstDevChnPriMMAHeap->privheap_chunk_mgr);
            ret = MI_SYS_IMPL_MmaFree(pstDevChnPriMMAHeap->u64DevPrivHeapBasePA);
            pstDevChnPriMMAHeap->u64DevPrivHeapBasePA = 0;
            memset(&pstDevChnPriMMAHeap->privheap_chunk_mgr, 0, sizeof(mi_sys_chunk_mgr_t));
            CamOsMemRelease(pstDevChnPriMMAHeap);
            return ret;
        }
    }
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);

    if (!u32PrivateHeapSize)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    pstDevChnPriMMAHeap = CamOsMemAlloc(sizeof(MI_SYS_DevChnPrivateMMAHeap_t));
    if (!pstDevChnPriMMAHeap)
    {
        DBG_EXIT_ERR(5917, "CamOsMemAlloc pstModDev Faild\n");
        return MI_ERR_SYS_FAILED;
    }
    memset(pstDevChnPriMMAHeap, 0, sizeof(MI_SYS_DevChnPrivateMMAHeap_t));
    pstDevChnPriMMAHeap->s32Pid = -1;
    pstDevChnPriMMAHeap->u32Devid = u32Devid;
    pstDevChnPriMMAHeap->s32ChnId = s32ChnId;
    if (current->mm)
        pstDevChnPriMMAHeap->s32Pid = current->tgid;

    if (strtoken)
    {
        u32blkSize = ALIGN(u32PrivateHeapSize, 0x2000);
        ret = MI_SYS_IMPL_MmaAlloc_ByChn((MI_U8 *)szMMAHeapName, (MI_U8 *)strtoken, u32blkSize + 0x2000, &phyAddr, 0);
        pstDevChnPriMMAHeap->u32Devid = -1;
        pstDevChnPriMMAHeap->u32AlignUp = 0x2000;
    }
    else
    {
        u32blkSize = ALIGN(u32PrivateHeapSize, 0x1000);
        pstDevChnPriMMAHeap->u32AlignUp = 0x1000;
        _MI_SYS_IMPL_ModuleIdToPrefixName(eModule, modulePrefixName);
        if (s32ChnId >= 0)
            CamOsSnprintf((char *)nameBuf, sizeof(nameBuf), "%s_chn%d_priMma", modulePrefixName, s32ChnId);
        else
            CamOsSnprintf((char *)nameBuf, sizeof(nameBuf), "%s_priMma", modulePrefixName);
        ret = MI_SYS_IMPL_MmaAlloc_ByChn((MI_U8 *)szMMAHeapName, nameBuf + 3, u32blkSize, &phyAddr, 0);
    }
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        DBG_EXIT_ERR(5957, "%s mma alloc size(%d) fail \n", u8MMAHeapName, u32blkSize);
        return ret;
    }

    ret = mi_sys_init_chunk(&pstDevChnPriMMAHeap->privheap_chunk_mgr, u32blkSize);
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        MI_SYS_IMPL_MmaFree(phyAddr);
        DBG_EXIT_ERR(5966, "chunk init fail \n");
        return ret;
    }

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        MI_SYS_BUG_ON(5974, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        if ((phyAddr >= MI_SYS_IMI_PHY_ADDR_START && phyAddr < MI_SYS_IMI_PHY_ADDR_END)
            || (mi_sys_Miu2Cpu_BusAddr(phyAddr) >= pst_mma_allocator->heap_base_cpu_bus_addr
                && mi_sys_Miu2Cpu_BusAddr(phyAddr) <= pst_mma_allocator->heap_base_cpu_bus_addr + pst_mma_allocator->length))
        {
            CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->privheap_chunk_mgr.children_list, &pst_mma_allocator->chunk_mgr.children_list);
            break;
        }
    }
    CamOsTsemUp(&g_mmaListSemlock);

    pstDevChnPriMMAHeap->u64DevPrivHeapBasePA = phyAddr;
    if (strtoken)
        memcpy(pstDevChnPriMMAHeap->au8MmaName, strtoken, strlen(strtoken));

    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->list_dev_chn_heap, &mi_sys_module_pri_mma_heap_dev_list[eModule]);
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    return ret;
}

MI_S32 _MI_SYS_IMPL_ConfigChnPortBufPrivateMMAHeap(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_U32 u32ChnId, MI_U32 u32Port, MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize)
{
    struct CamOsListHead_t *pos, *q;
    MI_PHY phyAddr;
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_ChnPortOutputPrivateMMAHeap_t *pstDevChnPriMMAHeap;
    mi_sys_mma_allocator_t *pst_mma_allocator;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ChnPort_t stChnPort;
    char modulePrefixName[12];
    MI_U8 nameBuf[64];

    CamOsMutexLock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &mi_sys_module_output_pri_mma_heap_dev_list[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_LIST_ENTRY(pos, MI_SYS_ChnPortOutputPrivateMMAHeap_t, list_dev_chn_port_buf_heap);
        MI_SYS_BUG_ON(6018, !pstDevChnPriMMAHeap);
        if (pstDevChnPriMMAHeap->u32Devid == u32Devid && pstDevChnPriMMAHeap->u32ChnId == u32ChnId
            && pstDevChnPriMMAHeap->u32Port == u32Port)
        {
            if (u32PrivateHeapSize)
            {
                CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
                return MI_ERR_SYS_EXIST;
            }
            MI_SYS_BUG_ON(6035, !pstDevChnPriMMAHeap || !pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator);
            CAM_OS_LIST_DEL(pos);
            CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);

            stChnPort.eModId = eModule;
            stChnPort.u32DevId = u32Devid;
            stChnPort.u32ChnId = u32ChnId;
            stChnPort.u32PortId = u32Port;
            pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(&stChnPort, FALSE);
            if (pstOutputPort)
                pstOutputPort->pstOutputBufAllocator = NULL;
            pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator.ops->OnUnref(&pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator);
            pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator = NULL;
            CamOsMemRelease(pstDevChnPriMMAHeap);
            return ret;
        }
    }
    CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);

    if (!u32PrivateHeapSize)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    pstDevChnPriMMAHeap = CamOsMemAlloc(sizeof(MI_SYS_ChnPortOutputPrivateMMAHeap_t));
    if (!pstDevChnPriMMAHeap)
    {
        DBG_EXIT_ERR(6066, "Kmalloc pstModDev Faild\n");
        return MI_ERR_SYS_FAILED;
    }
    memset(pstDevChnPriMMAHeap, 0, sizeof(MI_SYS_ChnPortOutputPrivateMMAHeap_t));
    pstDevChnPriMMAHeap->u32ChnId = u32ChnId;
    pstDevChnPriMMAHeap->u32Devid = u32Devid;
    pstDevChnPriMMAHeap->u32Port = u32Port;
    pstDevChnPriMMAHeap->s32Pid = -1;
    if (current->mm)
        pstDevChnPriMMAHeap->s32Pid = current->tgid;

    _MI_SYS_IMPL_ModuleIdToPrefixName(eModule, modulePrefixName);
    u32PrivateHeapSize = ALIGN(u32PrivateHeapSize, 0x1000);
    CamOsSnprintf((char *)nameBuf, sizeof(nameBuf), "%s_C%dP%d_priMma", modulePrefixName, u32ChnId, u32Port);
    ret = MI_SYS_IMPL_MmaAlloc_ByChn(u8MMAHeapName, nameBuf + 3, u32PrivateHeapSize, &phyAddr, 1);
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        DBG_EXIT_ERR(6088, "%s mma alloc size(%d) fail \n", u8MMAHeapName, u32PrivateHeapSize);
        return ret;
    }

    pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator =
        mi_sys_mma_allocator_create((char *)nameBuf, mi_sys_Miu2Cpu_BusAddr(phyAddr), u32PrivateHeapSize);
    if (!pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator)
    {
        MI_SYS_IMPL_MmaFree(phyAddr);
        CamOsMemRelease(pstDevChnPriMMAHeap);
        DBG_EXIT_ERR(6098, "create mma fail \n");
        return ret;
    }

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        MI_SYS_BUG_ON(6106, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        if ((phyAddr >= MI_SYS_IMI_PHY_ADDR_START && phyAddr < MI_SYS_IMI_PHY_ADDR_END)
            || (mi_sys_Miu2Cpu_BusAddr(phyAddr) >= pst_mma_allocator->heap_base_cpu_bus_addr
                && mi_sys_Miu2Cpu_BusAddr(phyAddr) <= pst_mma_allocator->heap_base_cpu_bus_addr + pst_mma_allocator->length))
        {
            CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->list, &pst_mma_allocator->children_list);
            break;
        }
    }
    CamOsTsemUp(&g_mmaListSemlock);

    stChnPort.eModId = eModule;
    stChnPort.u32DevId = u32Devid;
    stChnPort.u32ChnId = u32ChnId;
    stChnPort.u32PortId = u32Port;
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(&stChnPort, FALSE);
    if (pstOutputPort && !pstOutputPort->pstOutputBufAllocator)
        pstOutputPort->pstOutputBufAllocator = &pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator;

    CamOsMutexLock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->list_dev_chn_port_buf_heap, &mi_sys_module_output_pri_mma_heap_dev_list[eModule]);
    CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
    return ret;
}

MI_S32 MI_SYS_IMPL_ConfigPrivateMMAPool(MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf, MI_U32 u32Caller)
{
    MI_ModuleId_e eModule;
    MI_U32 u32Devid;
    MI_S32 s32ChnId;
    MI_U32 u32Port;
    MI_U32 u32PrivateHeapSize;
    MI_U8 *pu8MMAHeapName;

    if (g_mmuMmaEnable && u32Caller == MI_SYS_INTERNAL_CALLER)
    {
        DBG_KMSG(6150, "The current project supports MMU, and the private pool is disabled by default\n");
        return MI_SUCCESS;
    }

    switch (pstGlobalPrivPoolConf->eConfigType)
    {
    case E_MI_SYS_VPE_TO_VENC_PRIVATE_RING_POOL:
        eModule = E_MI_MODULE_ID_SYS;
        u32Devid = 0;
        s32ChnId = 0;
        pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreVpe2VencRingPrivPoolConfig.u8MMAHeapName;
        u32PrivateHeapSize = pstGlobalPrivPoolConf->bCreate ? pstGlobalPrivPoolConf->uConfig.stPreVpe2VencRingPrivPoolConfig.u32VencInputRingPoolStaticSize : 0;
        break;
    case E_MI_SYS_PER_CHN_PRIVATE_POOL:
        eModule = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.eModule;
        u32Devid = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Devid;
        s32ChnId = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Channel;
        pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u8MMAHeapName;
        u32PrivateHeapSize = pstGlobalPrivPoolConf->bCreate ? pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize : 0;
        break;
    case E_MI_SYS_PER_DEV_PRIVATE_POOL:
        eModule = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.eModule;
        u32Devid = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u32Devid;
        s32ChnId = -1;
        pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u8MMAHeapName;
        u32PrivateHeapSize = pstGlobalPrivPoolConf->bCreate ? pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize : 0;
        break;
    case E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL:
        eModule = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.eModule;
        u32Devid = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Devid;
        s32ChnId = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Channel;
        u32Port = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Port;
        pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u8MMAHeapName;
        u32PrivateHeapSize = pstGlobalPrivPoolConf->bCreate ? pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32PrivateHeapSize : 0;
        DBG_INFO(6214, "eModule = %d u32Devid = %d s32ChnId = %d  u32Port = %d u8MMAHeapName = %s  u32PrivateHeapSize = %d\n",
                 eModule, u32Devid, s32ChnId, u32Port, pu8MMAHeapName, u32PrivateHeapSize);
        if (pstGlobalPrivPoolConf->bCreate && !u32PrivateHeapSize)
            return MI_ERR_SYS_ILLEGAL_PARAM;
        return _MI_SYS_IMPL_ConfigChnPortBufPrivateMMAHeap(eModule, u32Devid, s32ChnId, u32Port, pu8MMAHeapName, u32PrivateHeapSize);
    default:
        DBG_ERR(6225, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    DBG_INFO(6228, "eModule = %d u32Devid = %d s32ChnId = %d  u8MMAHeapName = %s  u32PrivateHeapSize = %d\n",
             eModule, u32Devid, s32ChnId, pu8MMAHeapName, u32PrivateHeapSize);
    if (pstGlobalPrivPoolConf->bCreate && !u32PrivateHeapSize)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    return _MI_SYS_IMPL_ConfigDevChnPrivateMMAHeap(eModule, u32Devid, s32ChnId, pu8MMAHeapName, u32PrivateHeapSize);
}

MI_S32 MI_SYS_IMPL_PrivateDevChnHeapAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc)
{
    struct CamOsListHead_t *pos;
    MI_BOOL bFind = FALSE;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;
    MI_SYS_DevChnPrivateMMAHeap_t *pstTmpDevChnPrivMMAHeap;
    MI_ModuleId_e eModule;
    MI_U32 u32Devid;
    MI_U64 u64BufInfo;
    MI_S32 ret;
    unsigned long offsetInHeap;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(6250, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    u32Devid = pstModDev->u32DevId;
    if (u8MmaName)
        eModule = E_MI_MODULE_ID_SYS;
    else
        eModule = pstModDev->eModuleId;

    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_module_pri_mma_heap_dev_list[eModule])
    {
        pstTmpDevChnPrivMMAHeap = CAM_OS_LIST_ENTRY(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
        MI_SYS_BUG_ON(6264, !pstTmpDevChnPrivMMAHeap);
        if (!u8MmaName)
        {
            if (pstTmpDevChnPrivMMAHeap->u32Devid == u32Devid)
            {
                if (pstTmpDevChnPrivMMAHeap->s32ChnId == s32ChnId)
                {
                    bFind = TRUE;
                    pstDevChnPriMMAHeap = pstTmpDevChnPrivMMAHeap;
                    break;
                }
                if (pstTmpDevChnPrivMMAHeap->s32ChnId == -1)
                {
                    bFind = TRUE;
                    pstDevChnPriMMAHeap = pstTmpDevChnPrivMMAHeap;
                }
            }
        }
        else if (pstTmpDevChnPrivMMAHeap->au8MmaName[0]
                 && !strncmp((char *)u8MmaName, (char *)pstTmpDevChnPrivMMAHeap->au8MmaName,
                             strlen((char *)pstTmpDevChnPrivMMAHeap->au8MmaName)))
        {
            bFind = TRUE;
            pstDevChnPriMMAHeap = pstTmpDevChnPrivMMAHeap;
            break;
        }
    }

    u64BufInfo = (MI_U64)__MI_SYS_BUFINFO_MAGIC_NUM__ | ((MI_U64)(unsigned long)pstModDev << 16)
                 | (MI_U32)(s32ChnId != -1 ? (0x8000 | (s32ChnId << 9)) : 0);
    u32blkSize = ALIGN(u32blkSize, 0x1000);
    if (bFind)
    {
        pstDevChnPriMMAHeap->privheap_chunk_mgr.u64Private = u64BufInfo;
        ret = mi_sys_alloc_chunk(&pstDevChnPriMMAHeap->privheap_chunk_mgr, u32blkSize, &offsetInHeap, (char *)u8BufName, bTailAlloc);
        if (ret == MI_SUCCESS)
        {
            *phyAddr = (pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + pstDevChnPriMMAHeap->u32AlignUp - 1)
                       / pstDevChnPriMMAHeap->u32AlignUp * pstDevChnPriMMAHeap->u32AlignUp + offsetInHeap;
            if (pstModDev && pstModDev->u32DevChnNum)
            {
                MI_SYS_BufHandleIdrData_t *pstHandleData;

                pstHandleData = CamOsMemCacheAlloc(&g_miSysBufhandledataCachep);
                if (!pstHandleData)
                {
                    ret = MI_ERR_SYS_NOMEM;
                    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
                    MI_SYS_IMPL_PrivateDevChnHeapFree(miSysDrvHandle, *phyAddr);
                    return ret;
                }
                pstHandleData->eBufType = E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC;
                pstHandleData->u64BufInfo = u64BufInfo;
                pstHandleData->phyAddr = *phyAddr;
                pstHandleData->s32Pid = -1;
                if (s32ChnId != -1)
                {
                    if (current->mm)
                        pstHandleData->s32Pid = current->tgid;
                    else
                        pstHandleData->s32Pid = pstModDev->astDevChn[s32ChnId].s32Pid;
                }
                CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
                CAM_OS_LIST_ADD(&pstHandleData->list, &mi_sys_user_getbuf_info_list);
                CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
            }
            CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
            return ret;
        }
        DBG_ERR(6311, " moudle %d, dev%d Chn%d, private heap doesn't have enough space!!\n",
                pstModDev->eModuleId, u32Devid, s32ChnId);
        dump_chunk_mgr_printk(&pstDevChnPriMMAHeap->privheap_chunk_mgr);
    }
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    ret = MI_SYS_IMPL_MmaAlloc_ByChn(u8MmaName, u8BufName, u32blkSize, phyAddr, u64BufInfo);
    return ret;
}

MI_S32 MI_SYS_IMPL_PrivateDevChnHeapAlloc2(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc)
{
    MI_SYS_ModDev_t *pstModDev = _MI_SYS_IMPL_GetModDevInfoById(eModule, u32Devid);

    MI_SYS_BUG_ON(6358, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    return MI_SYS_IMPL_PrivateDevChnHeapAlloc(pstModDev, s32ChnId, u8MmaName, u8BufName, u32blkSize, phyAddr, bTailAlloc);
}

MI_S32 MI_SYS_IMPL_PrivateDevChnHeapFree(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY phyAddr)
{
    struct CamOsListHead_t *pos;
    MI_BOOL bFind = FALSE;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_BufHandleIdrData_t *pstHandleDataTmp;
    MI_ModuleId_e eModule;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(6371, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    eModule = pstModDev->eModuleId;
    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_module_pri_mma_heap_dev_list[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_LIST_ENTRY(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
        MI_SYS_BUG_ON(6377, !pstDevChnPriMMAHeap);
        if (phyAddr >= pstDevChnPriMMAHeap->u64DevPrivHeapBasePA
            && phyAddr < pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + pstDevChnPriMMAHeap->privheap_chunk_mgr.length)
        {
            bFind = TRUE;
            break;
        }
    }
    if (!bFind)
    {
        CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
        eModule = E_MI_MODULE_ID_SYS;
        CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
        CAM_OS_LIST_FOR_EACH(pos, &mi_sys_module_pri_mma_heap_dev_list[eModule])
        {
            pstDevChnPriMMAHeap = CAM_OS_LIST_ENTRY(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
            MI_SYS_BUG_ON(6395, !pstDevChnPriMMAHeap);
            if (phyAddr >= pstDevChnPriMMAHeap->u64DevPrivHeapBasePA
                && phyAddr < pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + pstDevChnPriMMAHeap->privheap_chunk_mgr.length)
            {
                bFind = TRUE;
                break;
            }
        }
    }

    if (bFind && pstDevChnPriMMAHeap->privheap_chunk_mgr.length
        && phyAddr >= pstDevChnPriMMAHeap->u64DevPrivHeapBasePA
        && phyAddr < pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + pstDevChnPriMMAHeap->privheap_chunk_mgr.length)
    {
        CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &mi_sys_user_getbuf_info_list, list)
        {
            if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC && pstHandleData->phyAddr == phyAddr)
            {
                CAM_OS_LIST_DEL(&pstHandleData->list);
                MI_SYS_MEM_POISON(6425, pstHandleData, sizeof(*pstHandleData));
                CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstHandleData);
                break;
            }
        }
        CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
        mi_sys_free_chunk(&pstDevChnPriMMAHeap->privheap_chunk_mgr,
                          phyAddr - (pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + pstDevChnPriMMAHeap->u32AlignUp - 1)
                                    / pstDevChnPriMMAHeap->u32AlignUp * pstDevChnPriMMAHeap->u32AlignUp);
        CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
        return MI_SUCCESS;
    }
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    return MI_SYS_IMPL_MmaFree(phyAddr);
}

MI_S32 MI_SYS_IMPL_PrivateDevChnHeapFree2(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_PHY phyAddr)
{
    MI_SYS_ModDev_t *pstModDev = _MI_SYS_IMPL_GetModDevInfoById(eModule, u32Devid);

    MI_SYS_BUG_ON(6442, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    return MI_SYS_IMPL_PrivateDevChnHeapFree(pstModDev, phyAddr);
}

MI_S32 MI_SYS_IMPL_FreeUsrProcessBufByModule(MI_SYS_ModDev_t *pstModDev)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_BufHandleIdrData_t *pstHandleDataTmp;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeapTmp;
    struct CamOsListHead_t stRemoveList;
    MI_PHY phyAddr;
    MI_SYS_IDR_BUF_TYPE_e eBufType;

    Chip_Flush_CacheAll();
    CAM_OS_INIT_LIST_HEAD(&stRemoveList);
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &mi_sys_user_getbuf_info_list, list)
    {
        if (!pstHandleData->u64BufInfo)
            continue;
        MI_SYS_BUG_ON(6458, MI_SYS_MAGIC_NUM(pstHandleData->u64BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
        if (MI_SYS_BUFINFO_MODDEV(pstHandleData->u64BufInfo) == pstModDev)
        {
            _MI_SYS_IMPL_DetachBufHandleNolock(pstHandleData);
            CAM_OS_LIST_ADD_TAIL(&pstHandleData->list, &stRemoveList);
        }
    }
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &stRemoveList, list)
    {
        CAM_OS_LIST_DEL(&pstHandleData->list);
        eBufType = pstHandleData->eBufType;
        phyAddr = pstHandleData->phyAddr;
        _MI_SYS_IMPL_FreeBufHandleData(pstHandleData);
        if (eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_MMA_ALLOC)
            MI_SYS_IMPL_MmaFree(phyAddr);
        else
            MI_SYS_IMPL_PrivateDevChnHeapFree(pstModDev, phyAddr);
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevChnPriMMAHeap, pstDevChnPriMMAHeapTmp,
                                    &mi_sys_module_pri_mma_heap_dev_list[pstModDev->eModuleId], list_dev_chn_heap)
    {
        MI_SYS_BUG_ON(6481, !pstDevChnPriMMAHeap);
        if (pstDevChnPriMMAHeap->au8MmaName[0])
            _MI_SYS_IMPL_ConfigDevChnPrivateMMAHeap(pstModDev->eModuleId, -1, pstDevChnPriMMAHeap->s32ChnId, NULL, 0);
    }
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

    DBG_ENTER(6511);
    MI_SYS_BUG_ON(6513, pstModuleInfo->u32DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
    MI_SYS_BUG_ON(6514, pstModuleInfo->u32DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
    MI_SYS_BUG_ON(6515, pstModuleInfo->u32DevPassNum > MI_SYS_MAX_DEV_PASS_CNT);
    MI_SYS_BUG_ON(6516, pstModuleInfo->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT);

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pListCurDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        if (pListCurDev)
        {
            MI_SYS_BUG_ON(6524, pListCurDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
            if (pListCurDev->eModuleId == pstModuleInfo->eModuleId && pListCurDev->u32DevId == pstModuleInfo->u32DevId)
            {
                CamOsTsemUp(&mi_sys_global_dev_list_semlock);
                DBG_EXIT_OK(6529);
                return pListCurDev;
            }
        }
    }
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);

    size = sizeof(MI_SYS_ModDev_t) + sizeof(MI_SYS_DevChn_t) * pstModuleInfo->u32DevChnNum;
    DBG_INFO(6538, "eModuleId:%d, u32DevPassNum:%d u32DevChnNum:%d, u32DevId:%d, u32InputPortNum:%d, u32OutputPortNum:%d, size:%d\n",
             pstModuleInfo->eModuleId, pstModuleInfo->u32DevPassNum, pstModuleInfo->u32DevChnNum, pstModuleInfo->u32DevId,
             pstModuleInfo->u32DevInputPortNum, pstModuleInfo->u32DevOutputPortNum, size);
    pstModDev = CamOsMemAlloc(size);
    if (!pstModDev)
    {
        DBG_EXIT_ERR(6548, "CamOsMemAlloc pstModDev Faild\n");
        return NULL;
    }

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
    pstModDev->stDevSramInfo.phySramAddr = -1;
    pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr = -1;
    CamOsAtomicSet(&pstModDev->s32DevUsdCurrentBufSize, 0);
    CamOsAtomicSet(&pstModDev->s32DevUsdPeakBufSize, 0);

    for (i = 0; i < pstModDev->u32DevPassNum; i++)
    {
        if (_MI_SYS_IMPL_InitDevPass(&pstModDev->astDevPass[i], pstModDev, &pstModuleInfo->astDevPassOps[i]) != MI_SUCCESS)
            goto failed;
        u32InitedPassCnt++;
    }

    CamOsTsemInit(&pstModDev->stDevSramInfo.stDevSramSemlock, 1);
    pstModDev->pUsrData = pUsrData;
    for (i = 0; i < pstModDev->u32DevChnNum; i++)
    {
        pstModDev->astDevChn[i].u32ChannelId = i;
        if (_MI_SYS_IMPL_InitChannel(&pstModDev->astDevChn[i], pstModDev, pstModuleInfo) != MI_SUCCESS)
            goto failed;
        u32InitedChnCnt++;
    }

    mi_sys_init_allocator_collection(&pstModDev->stAllocatorCollection);
    _MI_SYS_IMPL_Common_RegProc(pstModDev, pstModuleProcfsOps, proc_dir_entry);

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_ADD_TAIL(&pstModDev->listModDev, &mi_sys_global_dev_list);
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);

    _MI_SYS_CreateDevPassThread(pstModDev);

    DBG_EXIT_OK(6602);
    return pstModDev;

failed:
    for (i = 0; i < u32InitedChnCnt; i++)
        _MI_SYS_IMPL_DeinitChannel(&pstModDev->astDevChn[i]);
    for (i = 0; i < u32InitedPassCnt; i++)
        _MI_SYS_IMPL_DeInitDevPass(&pstModDev->astDevPass[i], pstModDev);
    MI_SYS_MEM_POISON(6618, pstModDev, sizeof(*pstModDev));
    CamOsMemRelease(pstModDev);
    return NULL;
}

MI_S32 MI_SYS_IMPL_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle)
{
    MI_U32 i;
    struct CamOsListHead_t *pos;
    int find = 0;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(6629, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    DBG_KMSG(6631, "eModuleId:%d, u32DevPassNum:%d u32DevChnNum:%d, u32DevId:%d, u32InputPortNum:%d, u32OutputPortNum:%d\n",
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
    MI_SYS_BUG_ON(6644, !find);
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);
    /* waits for commands being written, which may need the list */
    _MI_SYS_IMPL_CommonClearCmd(pstModDev);
    _MI_SYS_IMPL_Common_UnRegProc(pstModDev);

    _MI_SYS_IMPL_UnBindAllDevPasses(pstModDev);
    _MI_SYS_DestroyDevPassThread(pstModDev);

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_DEL(&pstModDev->listModDev);
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);

    MI_SYS_IMPL_FreeUsrProcessBufByModule(pstModDev);
    MI_SYS_IMPL_ExchangeBufInfo(E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE, (MI_U64)(unsigned long)pstModDev, 0);

    for (i = 0; i < pstModDev->u32DevChnNum; i++)
        _MI_SYS_IMPL_DeinitChannel(&pstModDev->astDevChn[i]);
    for (i = 0; i < pstModDev->u32DevPassNum; i++)
        _MI_SYS_IMPL_DeInitDevPass(&pstModDev->astDevPass[i], pstModDev);

    DBG_KMSG(6673, "end\n");
    mi_sys_deinit_allocator_collection(&pstModDev->stAllocatorCollection);
    MI_SYS_FreeSramBuf(pstModDev);
    MI_SYS_IMPL_ExchangeBufInfo(E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE, (MI_U64)(unsigned long)pstModDev, 0);
    CamOsTsemDeinit(&pstModDev->stDevSramInfo.stDevSramSemlock);
    MI_SYS_MEM_POISON(6678, pstModDev, sizeof(*pstModDev));
    CamOsMemRelease(pstModDev);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_RegistCommand(MI_U8 *u8Cmd, MI_U8 u8MaxPara, MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *), MI_SYS_DRV_HANDLE hHandle)
{
    MI_SYS_BUG_ON(6688, !hHandle);
    _MI_SYS_IMPL_CommonRegCmd(u8Cmd, u8MaxPara, fpExecCmd, hHandle);
    return MI_SUCCESS;
}

static inline void _mi_sys_mergeBufExtraRequirement(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_SYS_FrameBufExtraConfig_t *pstSrcConf)
{
    MI_SYS_BUG_ON(6700, !pstDstConf || !pstSrcConf);
    pstDstConf->u16BufHAlignment = _mi_sys_lcm(pstDstConf->u16BufHAlignment, pstSrcConf->u16BufHAlignment);
    pstDstConf->u16BufVAlignment = _mi_sys_lcm(pstDstConf->u16BufVAlignment, pstSrcConf->u16BufVAlignment);
    pstDstConf->u16BufChromaAlignment = _mi_sys_lcm(pstDstConf->u16BufChromaAlignment, pstSrcConf->u16BufChromaAlignment);
    if (pstSrcConf->bClearPadding)
        pstDstConf->bClearPadding |= TRUE;
}

static inline void _mi_sys_setBufClearFlag(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_BOOL bClear)
{
    MI_SYS_BUG_ON(6717, !pstDstConf);
    if (bClear)
        pstDstConf->bClearPadding |= MI_SYS_BUF_CLEAR_WHOLE_FLAG;
}

static inline MI_SYS_FrameData_PhySignalType _MI_SYS_IMPL_GetFramePhySignalType(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_Allocator_t **ppstHWRingBufCusBufAllocator)
{
    struct CamOsListHead_t *pos;
    MI_SYS_FrameData_PhySignalType ePhySignalType = NORMAL_FRAME_DATA;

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

MI_S32 MI_SYS_IMPL_DebugSramInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    MI_U8 moduleName[24];

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    handle.OnPrintOut(handle, "Dump Sram Info:\n");
    handle.OnPrintOut(handle, "%9s%8s%14s%11s%8s%18s%13s%13s\n", "Module", "DevId", "phySramAddr", "SramSize", "eSram",
                      "AllowPreemption", "SramStatus", "IsAllocDev");
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(6780, !pstModDev);
        if (pstModDev->stDevSramInfo.phySramAddr != -1)
        {
            memset(moduleName, 0, sizeof(moduleName));
            _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, (char *)moduleName);
            handle.OnPrintOut(handle, "%9s%8d%14llx%11x", moduleName, pstModDev->u32DevId,
                              pstModDev->stDevSramInfo.phySramAddr, pstModDev->stDevSramInfo.u32SramSize);
            handle.OnPrintOut(handle, "%8d%18d%13d%13d\n", pstModDev->stDevSramInfo.eSram,
                              pstModDev->stDevSramInfo.bAllowPreemptionSram, pstModDev->stDevSramInfo.eSramStatus,
                              pstModDev->stDevSramInfo.bIsAllocDev);
        }
    }

    handle.OnPrintOut(handle, "Dump Use PreDevSram Info:\n");
    handle.OnPrintOut(handle, "%9s%8s%14s%11s%8s%13s\n", "Module", "DevId", "phySramAddr", "SramSize", "eSram", "SramStatus");
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(6799, !pstModDev);
        if (pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr != -1)
        {
            memset(moduleName, 0, sizeof(moduleName));
            _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, (char *)moduleName);
            handle.OnPrintOut(handle, "%9s%8d%14llx%11x", moduleName, pstModDev->u32DevId,
                              pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr,
                              pstModDev->stDevSramInfo.stUsePreDevSraminfo.u32SramSize);
            handle.OnPrintOut(handle, "%8d%13d\n", pstModDev->stDevSramInfo.stUsePreDevSraminfo.eSram,
                              pstModDev->stDevSramInfo.stUsePreDevSraminfo.eSramStatus);
        }
    }
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);
    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_OutputPortFinishBuf(mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask, MI_SYS_BufRef_t *pstBufRef)
{
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pstBufRef->pCBData;
    MI_SYS_BufInfo_t *pstBufInfo = &pstBufRef->bufinfo;

    MI_SYS_BUG_ON(6821, !pstOutputPort);
    MI_SYS_BUG_ON(6822, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    if (pstBufRef->pstBufAllocation && pstBufRef->pstBufAllocation->ops.shrink_content)
        pstBufRef->pstBufAllocation->ops.shrink_content(pstBufRef->pstBufAllocation);

    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (pstBufInfo->stRawData.pVirAddr && pstBufInfo->stRawData.u32ContentSize)
            MI_SYS_IMPL_FlushInvCache(pstBufInfo->stRawData.pVirAddr, pstBufInfo->stRawData.u32ContentSize);
    }
    else if (pstBufInfo->eBufType != E_MI_SYS_BUFDATA_META)
    {
        if (pstBufInfo->stFrameData.pVirAddr[0] && pstBufInfo->stFrameData.u32BufSize)
            MI_SYS_IMPL_FlushInvCache(pstBufInfo->stFrameData.pVirAddr[0], pstBufInfo->stFrameData.u32BufSize);
    }

    if (!MI_SYS_SIDEBAND_MSG_ACKED(pstBufInfo->u64SidebandMsg))
        pstBufInfo->u64SidebandMsg = 0;

    if (!pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask
        && (!pstOutputPort->bEnableLowLatency
            || CAM_OS_TEST_BIT(pstOutputPort->u32PortId, pstInternalOutputTask->stOutputTaskInfo.bPartialDone)))
        _MI_SYS_IMPL_DupBufrefIntoOutputFifoQueue(pstOutputPort, pstBufRef);
    if (!pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask)
        _MI_SYS_IMPL_DupBufrefIntoDrvBkRefQueue(pstOutputPort, pstBufRef);

    pstOutputPort->u32FinishCnt++;
    mi_sys_release_bufref(pstBufRef);
    return MI_SUCCESS;
}

static inline MI_PHY _MI_SYS_Pass_GetDirectBufPhyAddr(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U32 u32PortId, MI_BOOL bInputPort)
{
    MI_PHY phyCurAddr = 0;
    MI_SYS_BufConf_t *pstBufConf;

    if (bInputPort)
        pstBufConf = &pstDirectBufTask->stInputPortBufConf[u32PortId];
    else
        pstBufConf = &pstDirectBufTask->stOutputPortBufConf[u32PortId];
    MI_SYS_BUG_ON(6900, !pstBufConf);
    if (pstBufConf->eBufType == E_MI_SYS_BUFDATA_FRAME)
        phyCurAddr = pstBufConf->stFrameMetaCfg.phyAddr[0];
    else if (pstBufConf->eBufType == E_MI_SYS_BUFDATA_FBC)
        phyCurAddr = pstBufConf->stFbcCfg.phyAddr[0];
    return phyCurAddr;
}

MI_SYS_DirectBufInfo_t *MI_SYS_IMPL_FindDirectBufInfoByAddr(MI_BOOL bInputPortId, MI_U32 u32PortId, MI_SYS_BufInfo_t *pstBufInfo)
{
    struct CamOsListHead_t *pos, *q;
    MI_SYS_DirectBufInfo_t *pstDirectBufInfo;
    MI_PHY phyAddr;

    switch (pstBufInfo->eBufType)
    {
    case E_MI_SYS_BUFDATA_RAW:
        phyAddr = pstBufInfo->stRawData.phyAddr;
        break;
    case E_MI_SYS_BUFDATA_META:
        phyAddr = pstBufInfo->stMetaData.phyAddr;
        break;
    case E_MI_SYS_BUFDATA_FRAME:
        phyAddr = pstBufInfo->stFrameData.phyAddr[0];
        break;
    case E_MI_SYS_BUFDATA_MULTIPLANE:
        phyAddr = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[0];
        break;
    case E_MI_SYS_BUFDATA_FBC:
        phyAddr = pstBufInfo->stFbcData.phyAddr[0];
        break;
    default:
        MI_SYS_BUG_ON(6936, 1);
    }

    CamOsMutexLock(&g_miSysDirectBufInfoListMute);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &mi_sys_direct_buf_info_list)
    {
        MI_PHY phyCurAddr;

        pstDirectBufInfo = CAM_OS_LIST_ENTRY(pos, MI_SYS_DirectBufInfo_t, list_in_DirectInfoQueue);
        MI_SYS_BUG_ON(6943, pstDirectBufInfo->u32MagicNumber != __MI_SYS_DIRECTBUFTASK_MAGIC_NUM__);
        phyCurAddr = _MI_SYS_Pass_GetDirectBufPhyAddr(&pstDirectBufInfo->stDirectBufTask, u32PortId, bInputPortId);
        if (phyCurAddr == phyAddr)
        {
            CamOsMutexUnlock(&g_miSysDirectBufInfoListMute);
            return pstDirectBufInfo;
        }
    }
    CamOsMutexUnlock(&g_miSysDirectBufInfoListMute);
    return NULL;
}

static void _MI_SYS_IMPL_InputPortDirectBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData)
{
    MI_SYS_DirectBufInfo_t *pstDirectBufInfo;
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(6960, !pstInputPort);
    MI_SYS_BUG_ON(6961, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstDirectBufInfo = MI_SYS_IMPL_FindDirectBufInfoByAddr(TRUE, pstInputPort->u32PortId, &pstBufRef->bufinfo);
    if (pstDirectBufInfo)
    {
        MI_SYS_DevPass_t *pstDevPass = pstDirectBufInfo->pstDevPass;
        MI_BOOL bBlock = pstDirectBufInfo->bBlock;

        if (CamOsAtomicDecReturn(&pstDirectBufInfo->s32DirectBufInfoRefCnt) == 0)
        {
            if (bBlock)
            {
                wake_up_all(&pstDevPass->directbuftask_waitqueue);
            }
            else
            {
                MI_SYS_BUG_ON(6975, CamOsAtomicDecReturn(&pstInputPort->pstChnPass->atomDoDirectCnt) < 0);
                CamOsMutexLock(&g_miSysDirectBufInfoListMute);
                CAM_OS_LIST_DEL(&pstDirectBufInfo->list_in_DirectInfoQueue);
                CamOsMutexUnlock(&g_miSysDirectBufInfoListMute);
                CamOsMemRelease(pstDirectBufInfo);
            }
        }
    }
    else
    {
        DBG_WRN(6986, "direct buf has been free ?\n");
    }
}

static void _MI_SYS_IMPL_OutputPortDirectBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData)
{
    MI_SYS_DirectBufInfo_t *pstDirectBufInfo;
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pCBData;

    MI_SYS_BUG_ON(6994, !pstOutputPort);
    MI_SYS_BUG_ON(6995, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    pstDirectBufInfo = MI_SYS_IMPL_FindDirectBufInfoByAddr(FALSE, pstOutputPort->u32PortId, &pstBufRef->bufinfo);
    if (pstDirectBufInfo)
    {
        MI_SYS_DevPass_t *pstDevPass = pstDirectBufInfo->pstDevPass;
        MI_BOOL bBlock = pstDirectBufInfo->bBlock;

        if (CamOsAtomicDecReturn(&pstDirectBufInfo->s32DirectBufInfoRefCnt) == 0)
        {
            if (bBlock)
            {
                wake_up_all(&pstDevPass->directbuftask_waitqueue);
            }
            else
            {
                MI_SYS_BUG_ON(7013, CamOsAtomicDecReturn(&pstOutputPort->pstChnPass->atomDoDirectCnt) < 0);
                CamOsMutexLock(&g_miSysDirectBufInfoListMute);
                CAM_OS_LIST_DEL(&pstDirectBufInfo->list_in_DirectInfoQueue);
                CamOsMutexUnlock(&g_miSysDirectBufInfoListMute);
                CamOsMemRelease(pstDirectBufInfo);
            }
        }
    }
    else
    {
        DBG_WRN(7024, "direct buf has been free ?\n");
    }
}

static inline void _MI_SYS_Pass_FillDirectBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bInputPort, MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U32 u32PortId)
{
    MI_PHY phyCurAddr;

    MI_SYS_BUG_ON(7032, !pstBufInfo);
    MI_SYS_BUG_ON(7033, !pstDirectBufTask);
    phyCurAddr = _MI_SYS_Pass_GetDirectBufPhyAddr(pstDirectBufTask, u32PortId, bInputPort);
    if (bInputPort)
        mi_sys_buf_mgr_fill_bufinfo(pstBufInfo, &pstDirectBufTask->stInputPortBufConf[u32PortId], NULL, &phyCurAddr, TRUE);
    else
        mi_sys_buf_mgr_fill_bufinfo(pstBufInfo, &pstDirectBufTask->stOutputPortBufConf[u32PortId], NULL, &phyCurAddr, TRUE);
}

static inline MI_S32 MI_SYS_IMPL_InsertDirectBufinfo(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_DirectBufInfo_t *pstDirectBufInfo)
{
    MI_SYS_DevPass_t *pstDevPass = pstChnPass->pstDevPass;
    MI_SYS_BufferAllocation_t *pBufAllocation;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_BufRef_t *pastBufRefTemp[MI_SYS_MAX_INPUT_PORT_CNT];
    MI_U32 u32InputPortId;

    memset(pastBufRefTemp, 0, sizeof(pastBufRefTemp));
    CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
    for (u32InputPortId = 0; u32InputPortId < pstChnPass->u32InputPortNum; u32InputPortId++)
    {
        if (!_MI_SYS_Pass_GetDirectBufPhyAddr(&pstDirectBufInfo->stDirectBufTask, u32InputPortId, TRUE))
            continue;
        pstInputPort = &pstChnPass->pstInputPorts[u32InputPortId];
        pBufAllocation = g_miSysPstDirectBufAllocator->ops->alloc(g_miSysPstDirectBufAllocator, "directbuf_in",
                                                                  &pstDirectBufInfo->stDirectBufTask.stInputPortBufConf[u32InputPortId],
                                                                  &pstInputPort->stInputBufExtraConf);
        if (!pBufAllocation)
            continue;
        pstBufRef = mi_sys_create_bufref(pBufAllocation, &pstDirectBufInfo->stDirectBufTask.stInputPortBufConf[u32InputPortId],
                                         _MI_SYS_IMPL_InputPortDirectBufRefRelFunc, pstInputPort,
                                         pstChnPass->pstDevChn->u32ChannelId);
        if (!pstBufRef)
        {
            DBG_ERR(7076, "create bufref fail\n");
            pBufAllocation->ops.OnRelease(pBufAllocation);
            while (u32InputPortId-- > 0)
            {
                if (pastBufRefTemp[u32InputPortId])
                {
                    CAM_OS_LIST_DEL(&pastBufRefTemp[u32InputPortId]->list_in_pass);
                    CAM_OS_LIST_DEL(&pastBufRefTemp[u32InputPortId]->list_in_port);
                    pastBufRefTemp[u32InputPortId]->onRelCB = NULL;
                    mi_sys_release_bufref(pastBufRefTemp[u32InputPortId]);
                    CamOsAtomicDecReturn(&pstDirectBufInfo->s32DirectBufInfoRefCnt);
                    pastBufRefTemp[u32InputPortId] = NULL;
                }
            }
            CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
            return MI_ERR_SYS_NOMEM;
        }
        pastBufRefTemp[u32InputPortId] = pstBufRef;
        _MI_SYS_Pass_FillDirectBufinfo(&pstBufRef->bufinfo, TRUE, &pstDirectBufInfo->stDirectBufTask, u32InputPortId);
        pstBufRef->u32EnqueueInferPulseIndex = -1;
        pstBufRef->uTimeStamp.s64FireTimeStampInNS = mi_sys_get_boot_time_in_ns();
        _MI_SYS_IMPL_AddToListHead(pstBufRef, &pstDevPass->direct_input_queue, offsetof(MI_SYS_BufRef_t, list_in_pass), FALSE);
        _MI_SYS_IMPL_AddToListHead(pstBufRef, &pstInputPort->direct_input_queue, offsetof(MI_SYS_BufRef_t, list_in_port), TRUE);
        CamOsAtomicIncReturn(&pstDirectBufInfo->s32DirectBufInfoRefCnt);
    }
    CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
    return MI_SUCCESS;
}

#include "mi_sys_impl_2.inc"
