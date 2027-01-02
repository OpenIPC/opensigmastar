#include "cam_os_wrapper.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_sys_platform.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_adaptor_heap.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_mma.h"
#include "mi_sys_pass.h"
#include "mi_sys_sram.h"
#include "mi_sys_proc_dev.h"
#include "../../interface/include/common/mi_common_process.h"
#include "mi_sys_vma.h"
#include "mi_sys_proc.h"
#include "mdrv_miu.h"
#include "mdrv_mma_heap.h"
#include "ms_msys.h"
#include "ms_platform.h"
#include "cam_proc_wrapper.h"
#include <linux/file.h>
#include <linux/fs.h>
#include <linux/mm.h>
#include <linux/sched.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#define DBG_ERR(line, fmt, args...) MI_SYS_Proc_Print(1, 1, "", "\033[1;31m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_WRN(line, fmt, args...) MI_SYS_Proc_Print(2, 2, "", "\033[1;33m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_ENTER(line, fmt, args...) MI_SYS_Proc_Print(3, 8, "", "\033[1;36m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_EXIT_OK(line, fmt, args...) MI_SYS_Proc_Print(3, 9, "", "\033[1;36m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_EXIT_ERR(line, fmt, args...) MI_SYS_Proc_Print(1, 10, "", "\033[1;31m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)

#define MI_SYS_BUG_ON(line, exp)                      \
    do                                                \
    {                                                 \
        if (exp)                                      \
        {                                             \
            CamOsPrintf("[%d] BUGON!\n", line);       \
            BUG();                                    \
        }                                             \
    } while (0)
#define MI_SYS_BUG(line) MI_SYS_BUG_ON(line, 1)
#define MI_SYS_POISON(line, ptr)                                   \
    do                                                             \
    {                                                              \
        int cur_size = sizeof(*(ptr));                             \
        long unsigned int *local_ptr = (long unsigned int *)(ptr); \
        while (cur_size > 0)                                       \
        {                                                          \
            *local_ptr++ = line;                                   \
            cur_size -= sizeof(long unsigned int);                 \
        }                                                          \
    } while (0)

#define __MI_SYS_MAGIC_NUM__ 0x4d535953
#define __MI_SYS_DEVPASS_MAGIC_NUM__ 0x4d504153
#define __MI_SYS_DEVCHN_MAGIC_NUM__ 0x4d43484e
#define __MI_SYS_CHNPASS_MAGIC_NUM__ 0x4d434153
#define __MI_SYS_INPUTPORT_MAGIC_NUM__ 0x4d5f494e
#define __MI_SYS_OUTPORT_MAGIC_NUM__ 0x4d4f5554
#define __MI_SYS_BUF_REF_MAGIC_NUM__ 0x42554652
#define __MI_SYS_ALLOCATOR_MAGIC_NUM__ 0x4d414c43
#define __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ 0x484d4d41
#define __MI_SYS_DIRECTBUF_MAGIC_NUM__ 0x0454534b
#define __MI_SYS_BUFFIELD_MAGIC_NUM__ 0x4d4e

#define MI_SYS_MAX_CHN_CNT 72
#define MI_SYS_MAX_PASS_CNT 4
#define INVALID_PHY_ADDR 0xffffffff
#define MI_SYS_HANDLE_FLAG_USER_MAPPED 0x80000000
#define MI_SYS_HANDLE_FLAG_REMOVED 0x4000000
#define MI_SYS_INVALID_BUF_HANDLE 0xffffffff
#define MI_SYS_OUTPUT_HANDLE_START 0x2000
#define MI_SYS_OUTPUT_HANDLE_END 0x3fff
#define MI_SYS_INPUT_HANDLE_START 0x40
#define MI_SYS_INPUT_HANDLE_END 0x1fff
#define MI_SYS_VERSION_STRING \
    "Sigmastar Module version: project_commit.699b9f2 sdk_commit.7d2dfd4 mhal_commit.f76c372 build_time.20240618152514"

MI_BOOL IS_PRINT_MATCH_sys(int level, const char *file, const char *func);
MI_S32 MI_SYS_Poll_CreatePoll(MI_COMMON_PollFile_t **ppstPollFile, MI_COMMON_PollFlag_e (*fState)(MI_COMMON_PollFile_t *), void (*fRelease)(MI_COMMON_PollFile_t *));
int MI_SYS_Poll_PollRelease(MI_COMMON_PollFile_t **ppstPollFile);
MI_BOOL MI_SYS_Poll_IsPollFd(struct file *filp);

int MI_SYS_Pass_InternalMainWorkerThread(void *pstDevParam);
int MI_SYS_Pass_InternalAsyncOutputWorkerThread(void *pstDevParam);
MI_S32 MI_SYS_Pass_ExchangeBufInfo(MI_SYS_EXCHANGE_BUFINFO_TYPE_e eBufInfoType, MI_U64 u64Data, MI_VIRTx2 v2Private);
void MI_SYS_ModParam_Init(void);
void MI_SYS_Mma_MmuCallback(unsigned int status, short unsigned int u16PhyAddrEntry, short unsigned int u16ClientId, unsigned char u8IsWriteCmd);

extern CamOsMemCache_t g_miSysMmaAllocationCachep;
extern CamOsMemCache_t g_miSysChunkCachep;
extern CamOsMemCache_t g_miSysCustAllocationCachep;
extern CamOsMemCache_t g_miSysMetaAllocationCachep;
extern CamOsMemCache_t g_miSysRingpoolRecordCachep;
extern struct CamOsListHead_t g_mmaHeapList;
extern CamOsTsem_t g_mmaListSemlock;
extern CamOsTsem_t g_miSysMmaHeapPhyHashSemalock;
extern MI_BOOL g_mmuMmaEnable;
extern MI_U32 g_mmu_entry_real_num;
extern int g_kprotectEnabled;
extern CamOsTsem_t g_miSysGlobalDevLastCmdqLock;
extern CamOsTsem_t g_miSysUserMapHashSemphore;
extern CamOsTsem_t g_miSysGlobalSramInfo;
extern CamOsCondition_t g_miSysSramWaitCond;
extern CamOsTsem_t g_miHwTimerTsem;
extern CamOsSpinlock_t g_miHwTimerSpinlock;
extern struct CamOsListHead_t g_miSysDirectBufInfoList;
extern CamOsMutex_t g_miSysDirectBufInfoListMute;
extern mi_sys_Allocator_t *gp_miSysPstDirectBufAllocator;
extern MI_SYS_FreeLxMem_Cmd_t g_pstFreeLxMemCmdTbl[2];
extern struct MMA_BootArgs_Config mma_config[MAX_MMA_AREAS];
extern int mstar_driver_boot_mma_buffer_num;
extern struct MMA_BootArgs_Config mmap_reserved_config[MAX_MMA_AREAS];
extern int mstar_driver_boot_mmap_reserved_buffer_num;

MI_BOOL MI_SYS_IMPL_bInternalBusExchgmode(MI_SYS_BindType_e eBindType);
MI_BOOL MI_SYS_IMPL_bLowLatencyKickOff(MI_SYS_BindType_e eBindType);
static inline MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetOutputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
static inline MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
static inline MI_SYS_DevChn_t *_MI_SYS_IMPL_GetChannelByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId);
static inline char *mi_strndup(MI_U8 *pu8MMAHeapName, MI_U32 u32MaxLen);
static inline MI_SYS_BindType_e _MI_SYS_IMPL_FilterBindTypePossibilityMask_NoLock(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BindType_e eBindTypeMask);
static inline MI_BOOL _MI_SYS_IMPL_IsOutputPortEnabled(MI_SYS_OutputPort_t *pstOutputPort);
static inline MI_BOOL _MI_SYS_IMPL_IsInputPortEnabled(MI_SYS_InputPort_t *pstInputPort);
static inline void _MI_SYS_IMPL_FlushNReleaseBuf(MI_SYS_Buf_Ref_t *pstBufRef);
static inline MI_S32 _MI_SYS_IMPL_InputPortFinishBuf(MI_SYS_Buf_Ref_t *pstBufRef);
static inline MI_S32 _MI_SYS_IMPL_FinishAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline MI_S32 _MI_SYS_IMPL_CopyBufinfoFromUsr(MI_SYS_BufInfo_t *pstInternalBufInfo, MI_SYS_BufInfo_t *pstUsrBufInfo);
static inline MI_S32 _MI_SYS_IMPL_UnBindAllChnPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId);
static inline MI_S32 _MI_SYS_IMPL_UnBindAllDevPasses(MI_SYS_ModDev_t *pstModDev);
MI_S32 MI_SYS_IMPL_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo);
MI_S32 MI_SYS_IMPL_ChnGetBufHandleType(MI_SYS_BUF_HANDLE BufHandle, MI_S32 s32Pid, MI_SYS_IDR_BUF_TYPE_e *pBufType);
MI_S32 MI_SYS_IMPL_ChnDupBufHandle(MI_SYS_BUF_HANDLE srcBufHandle, MI_SYS_BUF_HANDLE *pDupTargetBufHandle);
inline void _MI_SYS_IMPL_UserPutInputPortBufRefCB(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData);
inline void _MI_SYS_IMPL_OutputUsrBufOnBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData);
MI_S32 MI_SYS_IMPL_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void **ppBufHandle, MI_BOOL bCache, MI_BOOL bFlushCache);
MI_S32 MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache);
static inline MI_S32 _MI_SYS_IMPL_CheckInputOutputBindCoherence(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort);
static inline void _mi_sys_InitBufExtraConf(MI_SYS_FrameBufExtraConfig_t *pstFrameBufExtConf);
static inline void _MI_SYS_IMPL_SetPortBufName(MI_SYS_DevChn_t *pstDevChn, void *pstPort, MI_U8 type);
static inline void _MI_SYS_IMPL_InitUserPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort);
static inline MI_S32 _MI_SYS_IMPL_DeInitUserPort(MI_SYS_InputPort_t *pstInputPort);
static inline void _MI_SYS_IMPL_InitInputPort(MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32PortIndex, MI_SYS_InputPort_t *pstInputPort);
MI_S32 _MI_SYS_IMPL_DeInitInputPort(MI_SYS_InputPort_t *pstInputPort);
MI_S32 _MI_SYS_IMPL_DeInitOutputPort(struct MI_SYS_OutputPort_s *pstOutputPort);
MI_S32 _MI_SYS_IMPL_BindChannelPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BindParam_t *pstBindParam, MI_BOOL bInternalBind);
void MI_SYS_IMPL_FlushRealTimeOutputBuf(MI_SYS_OutputPort_t *pstOutputPort, const char *caller);
MI_S32 _MI_SYS_IMPL_UnBindChannelPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort);
static inline void _MI_SYS_IMPL_InitOutputPort(MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32PortIndex, MI_SYS_OutputPort_t *pstOutputPort);
static inline MI_S32 _MI_SYS_IMPL_InitChnPass(MI_SYS_DevChn_t *pstDevChn, MI_S32 s32PassId, mi_sys_ModuleDevInfo_t *pstModuleInfo);
static inline void _MI_SYS_IMPL_DeInitChnPass(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_DevChn_t *pstDevChn);
static MI_S32 _MI_SYS_CreateThread(CamOsThread *pstTaskHandle, int (*pfnStartRoutine)(void *), void *pArg, char *szName);
static inline MI_S32 _MI_SYS_CreateDevPassThread(MI_SYS_ModDev_t *pstModDev);
static inline void _MI_SYS_IMPL_DestroyThread(CamOsThread *pstTaskHandle);
static inline MI_S32 _MI_SYS_DestroyDevPassThread(MI_SYS_ModDev_t *pstModDev);
static inline MI_S32 _MI_SYS_IMPL_InitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev, mi_sys_DevPassOpsInfo_t *pstDevPassOps);
static MI_S32 _MI_SYS_IMPL_DeInitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev);
void _MI_SYS_IMPL_DeinitChannel(MI_SYS_DevChn_t *pstDevChn);
inline MI_S32 _MI_SYS_IMPL_InitChannel(MI_SYS_DevChn_t *pstDevChn, MI_SYS_ModDev_t *pstModDev, mi_sys_ModuleDevInfo_t *pstModuleInfo);
MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortInfo(MI_SYS_ChnPort_t *pstChnPort);
MI_SYS_OutputPort_t *MI_SYS_Mma_GetOutputPortInfo(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bNeedDefaultPrint);
MI_SYS_ModDev_t *_MI_SYS_IMPL_GetModDevInfoById(MI_ModuleId_e eModId, MI_U32 u32DevId);
MI_SYS_DevChn_t *MI_SYS_IMPL_GetDevChnInfo(MI_VIRTx2 v2BufInfo);
inline MI_SYS_Buf_Ref_t *_MI_SYS_IMPL_UserGetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort);
MI_S32 _MI_SYS_IMPL_MemCacheCreate(void);
MI_S32 _MI_SYS_IMPL_MemCacheDestroy(void);
static inline MI_S32 CreateIMIHeap(void);
static inline MI_S32 _MI_SYS_IMPL_MmaHeapInit(void);
static MI_S32 _MI_SYS_IMPL_SuitHeapBaseAddrForDevice(MI_U64 u64AddrRange, MI_PHY *pphyBaseAddr);
static inline MI_S32 _MI_SYS_IMPL_MmaHeapExit(void);
MI_SYS_Buf_Ref_t *_MI_SYS_IMPL_UserGetInputPortBuf(MI_SYS_InputPort_t *pstInputPort, MI_SYS_BufConf_t *pstBufConfig, MI_S32 s32TimeOutMs);
static inline char *parese_Cmdline(char *str);
static MI_S32 parse_miuprotect_file(void);
static inline void _MI_SYS_IMPL_CheckLXMEMLen(void);
void MI_SYS_IMPL_Suspend(void);
MI_S32 MI_SYS_IMPL_Resume(void);
MI_S32 MI_SYS_IMPL_Init(void);
MI_S32 MI_SYS_IMPL_Exit(void);
inline MI_S32 MI_SYS_IMPL_CheckExitReady(void);
MI_S32 MI_SYS_IMPL_BindChnPortWithParam(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_BindParam_t *pstBindParam);
MI_S32 MI_SYS_IMPL_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_BindType_e eBindType, MI_U32 u32BindParam);
MI_S32 MI_SYS_IMPL_UserSetChnOutPortBufExtConf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_SetChnOutputPortUserFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);
MI_S32 MI_SYS_IMPL_GetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);
MI_S32 MI_SYS_IMPL_SetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);
MI_S32 MI_SYS_IMPL_BindAndEnableAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId);
inline MI_S32 MI_SYS_IMPL_UnBindAndDisableAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId);
MI_S32 MI_SYS_IMPL_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort);
MI_S32 MI_SYS_IMPL_EnsureOutportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U32 u32BkRefFifoDepth);
MI_S32 MI_SYS_IMPL_InjectBuf(MI_SYS_BUF_HANDLE handle, MI_SYS_ChnPort_t *pstChnInputPort);
MI_S32 MI_SYS_IMPL_GetVersion(MI_SYS_Version_t *pstVersion);
MI_S32 MI_SYS_IMPL_GetCurPts(MI_U64 *pu64Pts);
MI_S32 MI_SYS_IMPL_MiPts2BootTimePts(MI_U64 u64MiPts, MI_U64 *pu64BootPts);
MI_S32 MI_SYS_IMPL_InitPtsBase(MI_U64 u64PtsBase);
MI_S32 MI_SYS_IMPL_SyncPts(MI_U64 u64Pts);
MI_S32 MI_SYS_IMPL_Va2Pa(void *pVirAddr, MI_PHY *pPhyAddr);
MI_S32 MI_SYS_IMPL_SetReg(MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask);
MI_S32 MI_SYS_IMPL_GetReg(MI_U32 u32RegAddr, MI_U16 *pu16Value);
MI_S32 MI_SYS_IMPL_SetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U8 *pu8MMAHeapName);
MI_S32 MI_SYS_IMPL_GetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, void *data, MI_U32 u32Length);
inline MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetInputportPeer(MI_SYS_InputPort_t *pstInputPort);
MI_S32 MI_SYS_IMPL_GetBindbyDest(MI_SYS_ChnPort_t *pstChnInputPort, MI_SYS_ChnPort_t *pstChnOutputPort, MI_SYS_BindType_e *peBindType);
MI_S32 MI_SYS_IMPL_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth);
MI_S32 MI_SYS_IMPL_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 *pu32UserFrameDepth, MI_U32 *pu32BufQueueDepth);
MI_S32 MI_SYS_IMPL_EnableChnOutputPortLowLatency(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bEnable, MI_U32 u32Param);
MI_S32 MI_SYS_IMPL_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U32 u32ExtraFlags);
MI_S32 MI_SYS_IMPL_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle);
MI_S32 MI_SYS_IMPL_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_S32 s32TimeOutMS, MI_U32 u32ExtraFlags);
MI_S32 MI_SYS_IMPL_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf);
MI_S32 MI_SYS_IMPL_FreeUsrProcessBufByModule(MI_SYS_ModDev_t *pstModDev);
MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, struct proc_dir_entry *proc_dir_entry);
MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDevRel(mi_sys_ModuleDevInfoRel_t *pstModDevInfo, void *pUsrData, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, struct proc_dir_entry *proc_dir_entry);
MI_S32 MI_SYS_IMPL_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle);
static inline void _mi_sys_setBufClearFlag(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_BOOL bClear);
MI_S32 MI_SYS_IMPL_IsMmuMma(MI_BOOL *pbMmuMma);
MI_BOOL MI_SYS_Mprotect_IsEnableMiuProtect(void);
void MI_SYS_IMPL_FlushInputPortTasks(MI_SYS_InputPort_t *pstNextInputPort, const char *caller);
MI_S32 MI_SYS_IMPL_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
MI_S32 MI_SYS_IMPL_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bIsbBlock, MI_S32 s32TimeOutMs);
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
MI_S32 MI_SYS_IMPL_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bIsbBlock, MI_S32 s32TimeOutMs);
MI_S32 MI_SYS_IMPL_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId);
MI_S32 MI_SYS_IMPL_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId);
MI_S32 MI_SYS_IMPL_SetInputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32InputportId, mi_sys_Allocator_t *pstUserAllocator);
MI_S32 MI_SYS_IMPL_SetOutputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32OutputportId, mi_sys_Allocator_t *pstUserAllocator);
MI_S32 MI_SYS_IMPL_SetPeerOutputPortCusAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32InputportId, mi_sys_Allocator_t *pstUserAllocator);
MI_S32 MI_SYS_IMPL_ReadUuid(MI_U64 *u64Uuid);
static MI_COMMON_PollFlag_e _MI_SYS_IMPL_PollFdState(MI_COMMON_PollFile_t *c);
static inline void _MI_SYS_IMPL_ReleaseFd(MI_COMMON_PollFile_t *c);
MI_S32 MI_SYS_IMPL_GetPollData(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate);
MI_S32 MI_SYS_IMPL_PutPollData(MI_S32 s32Fd);
MI_S32 MI_SYS_IMPL_GetFdFromChnPort(MI_SYS_ChnPort_t *pstChnPort, MI_S32 *s32Fd);
MI_S32 MI_SYS_IMPL_SetFdToChnPort(MI_SYS_ChnPort_t *pstChnPort, MI_S32 s32Fd);
MI_PHY MI_SYS_IMPL_Cpu2MiuBusAddr(MI_PHY cpu_addr);
MI_PHY MI_SYS_IMPL_Miu2CpuBusAddr(MI_PHY miu_phy_addr);
MI_S32 MI_SYS_IMPL_GetModuleMMaHeapName(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize);
MI_S32 MI_SYS_IMPL_GetDeviceBaseAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY *pphyAddr);
MI_S32 MI_SYS_IMPL_FreeMMAPReservedArea(MI_U8 *pMMAPReserverAreaName);
void _MI_SYS_IMPL_file_show(CamProcSeqFile_t *m, void *pData);
void _MI_SYS_IMPL_FreeLxMem_write(char *pBuf, int nLen, void *pData);

CamOsMemCache_t g_miSysBufrefCachep;

CamOsMemCache_t g_miSysOutputtaskinfoCachep;

CamOsMemCache_t g_miSysInputtaskinfoCachep;

CamOsMemCache_t g_miSysBufhandledataCachep;

struct CamOsListHead_t g_miSysGlobalDevList;

CamOsTsem_t g_miSysGlobalDevListSemlock;

CamOsIdr_t g_miSysBufHandleIdr;

CamOsMutex_t g_miSysBufHandleIdrMutex;

static MI_U64 g_ptsBase;

static MI_U64 g_ptsBaseMonoUs;

int g_sysInitCount;

struct CamOsListHead_t g_miSysModulePriMmaHeapDevList[41];

CamOsMutex_t g_miSysModulePriMmaHeapDevListMute[41];

struct CamOsListHead_t g_miSysModuleOutputPriMmaHeapDevList[41];

CamOsMutex_t g_miSysModuleOutputPriMmaHeapDevListMute[41];

struct CamOsListHead_t g_miSysUserGetbufInfoList;

CamOsMutex_t g_miSysUserGetbufInfoListMute;

static CamOsTsem_t g_miSysGlobalSysInit;

MI_BOOL MI_SYS_IMPL_bInternalBusExchgmode(MI_SYS_BindType_e eBindType)
{
    return eBindType == E_MI_SYS_BIND_TYPE_REALTIME;
}

MI_BOOL MI_SYS_IMPL_bLowLatencyKickOff(MI_SYS_BindType_e eBindType)
{
    return eBindType != E_MI_SYS_BIND_TYPE_FRAME_BASE;
}

static inline MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetOutputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(201, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(202, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(203, u32ChnId >= pstModDev->u32DevChnNum);
    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON(208, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(209, pstModDev->u32DevPassNum < 1);
    if (s32PassId < 0)
        s32PassId = pstModDev->u32DevPassNum - 1;
    else
        MI_SYS_BUG_ON(217, s32PassId >= pstModDev->u32DevPassNum);
    pstChnPass = &pstDevChn->astChnPass[s32PassId];
    MI_SYS_BUG_ON(221, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(222, u32PortId >= pstChnPass->u32OutputPortNum);
    pstOutputPort = &pstChnPass->pstOutputPorts[u32PortId];
    MI_SYS_BUG_ON(225, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    return pstOutputPort;
}

static inline MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(238, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(239, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(240, u32ChnId >= pstModDev->u32DevChnNum);
    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON(245, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(247, pstModDev->u32DevPassNum < 1);
    if (s32PassId < 0)
        s32PassId = 0;
    else
        MI_SYS_BUG_ON(255, s32PassId >= pstModDev->u32DevPassNum);
    pstChnPass = &pstDevChn->astChnPass[s32PassId];
    MI_SYS_BUG_ON(259, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(260, u32PortId >= pstChnPass->u32InputPortNum);
    pstInputPort = &pstChnPass->pstInputPorts[u32PortId];
    MI_SYS_BUG_ON(263, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    return pstInputPort;
}

static inline MI_SYS_DevChn_t *_MI_SYS_IMPL_GetChannelByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId)
{
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(273, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(274, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(275, u32ChnId >= pstModDev->u32DevChnNum);
    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON(279, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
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
        DBG_ERR(294, " fail\n");
        return NULL;
    }
    memcpy(duplicatedName, pu8MMAHeapName, len);
    duplicatedName[len] = '\0';
    return duplicatedName;
}

static inline MI_SYS_BindType_e _MI_SYS_IMPL_FilterBindTypePossibilityMask_NoLock(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BindType_e eBindTypeMask)
{
    MI_U32 i;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_DevPass_t *pstOutputDevPass = pstOutputPort->pstDevPass;
    MI_SYS_DevPass_t *pstInputDevPass = pstInputPort->pstDevPass;
    MI_SYS_OutputPort_t *pstCurOutputPort;
    MI_SYS_InputPort_t *pstCurInputPort;
    struct CamOsListHead_t *pos;

    for (i = 0; i != pstOutputDevPass->pstModDev->u32DevChnNum; i++)
    {
        pstChnPass = &pstOutputDevPass->pstModDev->astDevChn[i].astChnPass[pstOutputPort->pstChnPass->s32PassId];
        pstCurOutputPort = &pstChnPass->pstOutputPorts[pstOutputPort->u32PortId];
        CAM_OS_LIST_FOR_EACH(pos, &pstCurOutputPort->stBindPeerInputPortList)
        {
            pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
            if (eBindTypeMask != pstCurInputPort->eBindType
                || ((eBindTypeMask == E_MI_SYS_BIND_TYPE_REALTIME || eBindTypeMask == E_MI_SYS_BIND_TYPE_HW_RING) && pstOutputPort == pstCurOutputPort)
                || (eBindTypeMask == E_MI_SYS_BIND_TYPE_REALTIME && pstCurInputPort->pstDevPass != pstInputPort->pstDevPass))
            {
                DBG_ERR(329, "Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d already binded BindType:%d\n",
                        pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                        pstOutputPort->pstChnPass->s32PassId, pstOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstOutputPort->u32PortId,
                        pstCurInputPort->eBindType);
                return 0;
            }
        }
    }

    for (i = 0; i != pstInputDevPass->pstModDev->u32DevChnNum; i++)
    {
        pstChnPass = &pstInputDevPass->pstModDev->astDevChn[i].astChnPass[pstInputPort->pstChnPass->s32PassId];
        pstCurInputPort = &pstChnPass->pstInputPorts[pstInputPort->u32PortId];
        if (CAM_OS_LIST_EMPTY(&pstCurInputPort->stBindRelationShipList))
            continue;
        if (pstInputPort == pstCurInputPort)
            return 0;
        if ((pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME) != (eBindTypeMask == E_MI_SYS_BIND_TYPE_REALTIME))
        {
            DBG_ERR(361, "Input port MOD%d, DEV%d, PASS%d already had BindType:%d bind to dev%px before, it can't accept bind to dev%px at this time\n",
                    pstInputDevPass->pstModDev->eModuleId, pstInputDevPass->pstModDev->u32DevId, pstInputDevPass->s32PassId, pstCurInputPort->eBindType,
                    pstCurInputPort->pstBindPeerOutputPort->pstDevPass, pstOutputPort->pstDevPass);
            return 0;
        }
    }
    return eBindTypeMask;
}

static inline MI_BOOL _MI_SYS_IMPL_IsOutputPortEnabled(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_BUG_ON(377, !pstOutputPort || !pstOutputPort->pstChnPass || !pstOutputPort->pstChnPass->pstDevChn);
    return pstOutputPort->pstChnPass->pstDevChn->bChnEnable && pstOutputPort->bPortEnable;
}

static inline MI_BOOL _MI_SYS_IMPL_IsInputPortEnabled(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(386, !pstInputPort || !pstInputPort->pstChnPass || !pstInputPort->pstChnPass->pstDevChn);
    return pstInputPort->pstChnPass->pstDevChn->bChnEnable && pstInputPort->bPortEnable;
}

static inline void _MI_SYS_IMPL_FlushNReleaseBuf(MI_SYS_Buf_Ref_t *pstBufRef)
{
    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (pstBufRef->bufinfo.stRawData.pVirAddr && pstBufRef->bufinfo.stRawData.u32ContentSize)
            MI_SYS_Vma_FlushInvCache(pstBufRef->bufinfo.stRawData.pVirAddr, pstBufRef->bufinfo.stRawData.u32ContentSize);
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;

        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            if (pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[0] && pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize)
                MI_SYS_Vma_FlushInvCache(pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[0],
                                         pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize);
        }
    }
    else
    {
        if (pstBufRef->bufinfo.stFrameData.ePhylayoutType != REALTIME_FRAME_DATA && pstBufRef->bufinfo.stFrameData.pVirAddr[0]
            && pstBufRef->bufinfo.stFrameData.u32BufSize)
            MI_SYS_Vma_FlushInvCache(pstBufRef->bufinfo.stFrameData.pVirAddr[0], pstBufRef->bufinfo.stFrameData.u32BufSize);
    }
    MI_SYS_Buf_ReleaseBufref(pstBufRef);
}

static inline MI_S32 _MI_SYS_IMPL_InputPortFinishBuf(MI_SYS_Buf_Ref_t *pstBufRef)
{
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pstBufRef->pCBData;

    MI_SYS_BUG_ON(483, !pstInputPort);
    MI_SYS_BUG_ON(484, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
    CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    _MI_SYS_IMPL_FlushNReleaseBuf(pstBufRef);
    pstInputPort->u32FinishCnt++;
    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_FinishAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    int i;

    MI_SYS_BUG_ON(501, !pstInputTask->pstDevPass || pstInputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    for (i = 0; i < pstInputTask->pstDevPass->u32InputPortNum; i++)
    {
        if (pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i])
            _MI_SYS_IMPL_InputPortFinishBuf(CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo));
    }
    MI_SYS_POISON(518, pstInputTask);
    CamOsMemCacheFree(&g_miSysInputtaskinfoCachep, pstInputTask);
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
                DBG_WRN(537, "Usr BufInfo invalid\n");
                return MI_ERR_SYS_ILLEGAL_PARAM;
            }
            pstInternalBufInfo->stRawData.u32ContentSize = pstUsrBufInfo->stRawData.u32ContentSize;
            break;
        case E_MI_SYS_BUFDATA_FRAME:
            pstInternalBufInfo->stFrameData.ePixelFormat = pstUsrBufInfo->stFrameData.ePixelFormat;
            pstInternalBufInfo->stFrameData.eCompressMode = pstUsrBufInfo->stFrameData.eCompressMode;
            pstInternalBufInfo->stFrameData.eFieldType = pstUsrBufInfo->stFrameData.eFieldType;
            pstInternalBufInfo->stFrameData.eTileMode = pstUsrBufInfo->stFrameData.eTileMode;
            pstInternalBufInfo->stFrameData.stContentCropWindow = pstUsrBufInfo->stFrameData.stContentCropWindow;
            pstInternalBufInfo->stFrameData.u16Width = pstUsrBufInfo->stFrameData.u16Width;
            pstInternalBufInfo->stFrameData.u16Height = pstUsrBufInfo->stFrameData.u16Height;
            pstInternalBufInfo->stFrameData.u32BufSize = pstUsrBufInfo->stFrameData.u32BufSize;
            for (i = 0; i < 3; i++)
            {
                pstInternalBufInfo->stFrameData.pVirAddr[i] = pstUsrBufInfo->stFrameData.pVirAddr[i];
                pstInternalBufInfo->stFrameData.phyAddr[i] = pstUsrBufInfo->stFrameData.phyAddr[i];
                pstInternalBufInfo->stFrameData.u32Stride[i] = pstUsrBufInfo->stFrameData.u32Stride[i];
            }
            pstInternalBufInfo->u64SidebandMsg = pstUsrBufInfo->u64SidebandMsg;
            break;
        case E_MI_SYS_BUFDATA_META:
            break;
        case E_MI_SYS_BUFDATA_MULTIPLANE:
            for (i = 0; i < pstInternalBufInfo->stFrameDataMultiPlane.u8SubPlaneNum; i++)
            {
                pstInternalBufInfo->stFrameDataMultiPlane.stSubPlanes[i].eCompressMode = pstUsrBufInfo->stFrameDataMultiPlane.stSubPlanes[i].eCompressMode;
                pstInternalBufInfo->stFrameDataMultiPlane.stSubPlanes[i].ePixelFormat = pstUsrBufInfo->stFrameDataMultiPlane.stSubPlanes[i].ePixelFormat;
            }
            break;
        case E_MI_SYS_BUFDATA_FBC:
            pstInternalBufInfo->stFbcData.eCompressMode = pstUsrBufInfo->stFbcData.eCompressMode;
            pstInternalBufInfo->stFbcData.eTileMode = pstUsrBufInfo->stFbcData.eTileMode;
            pstInternalBufInfo->u64SidebandMsg = pstUsrBufInfo->u64SidebandMsg;
            break;
        default:
            MI_SYS_BUG(586);
    }
    if (memcmp(pstInternalBufInfo, pstUsrBufInfo, sizeof(MI_SYS_BufInfo_t)))
        DBG_WRN(591, "User modified some bufinfo areas that are not allowed to be modified. Ignore them!\n");
    return MI_SUCCESS;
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
    MI_SYS_BUG_ON(610, !pstDevChn);
    MI_SYS_BUG_ON(611, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    for (s32PassId = pstModDev->u32DevPassNum - 1; s32PassId >= 0; s32PassId--)
    {
        pstChnPass = &pstDevChn->astChnPass[s32PassId];
        MI_SYS_BUG_ON(616, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        for (u32PortId = 0; u32PortId < pstChnPass->u32InputPortNum; u32PortId++)
        {
            pstInputPort = &pstChnPass->pstInputPorts[u32PortId];
            MI_SYS_BUG_ON(621, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
            MI_SYS_BUG_ON(622, pstInputPort->pstChnPass != pstChnPass);
            if (pstInputPort->pstBindPeerOutputPort)
            {
                MI_SYS_BUG_ON(628, CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
                _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstInputPort->pstBindPeerOutputPort);
                MI_SYS_BUG_ON(630, pstInputPort->pstBindPeerOutputPort);
                MI_SYS_BUG_ON(631, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
            }
        }
        for (u32PortId = 0; u32PortId < pstChnPass->u32OutputPortNum; u32PortId++)
        {
            pstOutputPort = &pstChnPass->pstOutputPorts[u32PortId];
            MI_SYS_BUG_ON(638, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
            MI_SYS_BUG_ON(639, pstOutputPort->pstChnPass->pstDevChn != pstDevChn);
            CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstOutputPort->stBindPeerInputPortList)
            {
                pstInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
                MI_SYS_BUG_ON(644, !pstInputPort);
                MI_SYS_BUG_ON(645, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
                _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
                MI_SYS_BUG_ON(647, pstInputPort->pstBindPeerOutputPort);
                MI_SYS_BUG_ON(648, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
            }
        }
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_UnBindAllDevPasses(MI_SYS_ModDev_t *pstModDev)
{
    MI_U32 i;

    MI_SYS_BUG_ON(659, !pstModDev);
    MI_SYS_BUG_ON(660, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    for (i = 0; i < pstModDev->u32DevChnNum; i++)
        _MI_SYS_IMPL_UnBindAllChnPasses(pstModDev, i);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo)
{
    MI_U32 i;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(678, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(679, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(681, !pstChnBufInfo);
    MI_SYS_BUG_ON(682, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(683, u32PassId >= pstModDev->u32DevPassNum);
    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON(685, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(687, pstModDev->u32DevPassNum < 1);
    memset(pstChnBufInfo, 0, sizeof(mi_sys_ChnBufInfo_t));
    pstChnPass = &pstDevChn->astChnPass[u32PassId];
    MI_SYS_BUG_ON(692, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    for (i = 0; i < pstChnPass->u32InputPortNum; i++)
    {
        pstInputPort = &pstChnPass->pstInputPorts[i];
        pstChnBufInfo->au16InputPortBindConnectBufPendingCnt[i] = CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt);
        pstChnBufInfo->au16InputPortBufHoldByDrv[i] = 0;
        pstChnBufInfo->au16InputPortUserBufPendingCnt[i] = CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt);
    }
    pstChnBufInfo->u32InputPortNum = i;
    pstChnPass = &pstDevChn->astChnPass[u32PassId];
    MI_SYS_BUG_ON(705, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    for (i = 0; i < pstChnPass->u32OutputPortNum; i++)
    {
        pstOutputPort = &pstChnPass->pstOutputPorts[i];
        pstChnBufInfo->au16OutputPortBufInUsrFIFONum[i] = pstOutputPort->u32UsrFifoCount;
        pstChnBufInfo->au16OutputPortBufUsrLockedNum[i] = CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt);
        pstChnBufInfo->au16OutputPortBufHoldbySelf[i] = CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt);
        pstChnBufInfo->au16OutputPortBufTotalInUsedNum[i] = CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf);
    }
    pstChnBufInfo->u32OutputPortNum = i;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnGetBufHandleType(MI_SYS_BUF_HANDLE BufHandle, MI_S32 s32Pid, MI_SYS_IDR_BUF_TYPE_e *pBufType)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;

    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&g_miSysBufHandleIdr, BufHandle);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    if (!pstHandleData)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    if (pstHandleData->s32Pid != s32Pid)
        return MI_ERR_SYS_UNEXIST;
    *pBufType = pstHandleData->eBufType;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnDupBufHandle(MI_SYS_BUF_HANDLE srcBufHandle, MI_SYS_BUF_HANDLE *pDupTargetBufHandle)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_BufHandleIdrData_t *pstDupHandleData;
    MI_S32 ret;

    DBG_ENTER(742, "");
    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&g_miSysBufHandleIdr, srcBufHandle);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(749, "BufHandle error %d\n", srcBufHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT && pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
    {
        DBG_EXIT_ERR(756, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDupHandleData = CamOsMemCacheAlloc(&g_miSysBufhandledataCachep);
    if (!pstDupHandleData)
    {
        DBG_EXIT_ERR(764, "\n");
        return MI_ERR_SYS_NOMEM;
    }
    *pstDupHandleData = *pstHandleData;
    pstDupHandleData->pstBufRef = MI_SYS_Buf_DupBufref(pstHandleData->pstBufRef, pstHandleData->pstBufRef->onRelCB, pstHandleData->pstBufRef->pCBData,
                                                       pstHandleData->pstBufRef->u32ChannelId);
    if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
        CamOsAtomicIncReturn(&((MI_SYS_OutputPort_t *)pstHandleData->pstBufRef->pCBData)->usrLockedBufCnt);
    if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
        CamOsAtomicIncReturn(&((MI_SYS_InputPort_t *)pstHandleData->pstBufRef->pCBData)->usrLockedInjectBufCnt);
    if (pstDupHandleData->u32ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
    {
        ret = MI_SYS_Vma_MmapToUserVirAddr(pstDupHandleData->pstBufRef, TRUE);
        if (ret != MI_SUCCESS)
        {
            MI_SYS_Buf_ReleaseBufref(pstDupHandleData->pstBufRef);
            MI_SYS_POISON(779, pstDupHandleData);
            CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstDupHandleData);
            *pDupTargetBufHandle = MI_SYS_INVALID_BUF_HANDLE;
            DBG_EXIT_ERR(782, "ret = %d\n", ret);
            return ret;
        }
    }
    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    if (pstDupHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
        *pDupTargetBufHandle = CamOsIdrAlloc(&g_miSysBufHandleIdr, pstDupHandleData, MI_SYS_OUTPUT_HANDLE_START, MI_SYS_OUTPUT_HANDLE_END);
    else if (pstDupHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
        *pDupTargetBufHandle = CamOsIdrAlloc(&g_miSysBufHandleIdr, pstDupHandleData, MI_SYS_INPUT_HANDLE_START, MI_SYS_INPUT_HANDLE_END);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    pstDupHandleData->BufHandle = *pDupTargetBufHandle;
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_ADD(&pstDupHandleData->list, &g_miSysUserGetbufInfoList);
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
    return MI_SUCCESS;
}

inline void _MI_SYS_IMPL_UserPutInputPortBufRefCB(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(843, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    val = CamOsAtomicDecReturn(&pstInputPort->usrLockedInjectBufCnt);
    MI_SYS_BUG_ON(847, val < 0);
    CamOsConditionWakeUpAll(&pstInputPort->inputBufCntWaitqueue);
}

inline void _MI_SYS_IMPL_OutputUsrBufOnBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pCBData;

    MI_SYS_BUG_ON(856, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    val = CamOsAtomicDecReturn(&pstOutputPort->usrLockedBufCnt);
    MI_SYS_BUG_ON(861, val < 0);
}

MI_S32 MI_SYS_IMPL_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void **ppBufHandle, MI_BOOL bCache, MI_BOOL bFlushCache)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_BufHandleIdrData_t *phBufIdrData;

    phBufIdrData = CamOsMemCacheAlloc(&g_miSysBufhandledataCachep);
    if (!phBufIdrData)
    {
        DBG_ERR(873, "Malloc BufIdr Faild\n");
        return MI_ERR_SYS_NOMEM;
    }
    pstBufRef = CAM_OS_CONTAINER_OF(pstBufInfo, MI_SYS_Buf_Ref_t, bufinfo);
    if (!pstBufRef)
    {
        CamOsMemCacheFree(&g_miSysBufhandledataCachep, phBufIdrData);
        DBG_ERR(882, "Get BufRef Faild\n");
        return MI_ERR_SYS_NOBUF;
    }
    phBufIdrData->eBufType = E_MI_SYS_IDR_BUF_TYPE_MMAP_TO_USER_SPACE;
    phBufIdrData->pstBufRef = pstBufRef;
    phBufIdrData->miSysDrvHandle = miSysDrvHandle;
    phBufIdrData->v2BufInfo = 0;
    if (MI_SYS_Vma_MmapBufToUser(pstBufRef, bCache, bFlushCache) != MI_SUCCESS)
    {
        CamOsMemCacheFree(&g_miSysBufhandledataCachep, phBufIdrData);
        DBG_ERR(895, "Mmap To User Vir Addr Faild\n");
        return MI_ERR_SYS_FAILED;
    }
    *ppBufHandle = phBufIdrData;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache)
{
    MI_SYS_BufHandleIdrData_t *pstBufHandleData = (MI_SYS_BufHandleIdrData_t *)pBufHandle;

    MI_SYS_BUG_ON(910, pstBufHandleData->miSysDrvHandle != miSysDrvHandle);
    MI_SYS_BUG_ON(911, pstBufHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_MMAP_TO_USER_SPACE);
    if (MI_SYS_Vma_MunmapBufToUser(pstBufHandleData->pstBufRef, bFlushCache) != MI_SUCCESS)
    {
        DBG_ERR(915, "unmmap buf to user faild\n");
        return MI_ERR_SYS_FAILED;
    }
    *ppstBufInfo = &pstBufHandleData->pstBufRef->bufinfo;
    CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstBufHandleData);
    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_CheckInputOutputBindCoherence(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_S32 find = FALSE;
    struct CamOsListHead_t *pos;
    MI_SYS_InputPort_t *pstInputportCur;

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        pstInputportCur = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
        if (pstInputPort == pstInputportCur)
        {
            MI_SYS_BUG_ON(940, pstInputportCur->pstBindPeerOutputPort != pstOutputPort);
            find = TRUE;
            break;
        }
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    MI_SYS_BUG_ON(946, !find);
    return find;
}

static inline void _mi_sys_InitBufExtraConf(MI_SYS_FrameBufExtraConfig_t *pstFrameBufExtConf)
{
    pstFrameBufExtConf->u16BufHAlignment = 2;
    pstFrameBufExtConf->u16BufVAlignment = 1;
    pstFrameBufExtConf->bClearPadding = FALSE;
    pstFrameBufExtConf->u16BufChromaAlignment = 1;
    pstFrameBufExtConf->u16BufCompressAlignment = 1;
    pstFrameBufExtConf->u16BufExtraSize = 0;
}

static inline void _MI_SYS_IMPL_SetPortBufName(MI_SYS_DevChn_t *pstDevChn, void *pstPort, MI_U8 type)
{
    MI_U8 *name;
    char modStr[20];

    MI_SYS_BUG_ON(969, !pstDevChn || !pstPort);
    MI_COMMON_ModuleIdToPrefixName(pstDevChn->pstModDev->eModuleId, modStr);
    if (type)
    {
        name = ((MI_SYS_OutputPort_t *)pstPort)->u8PortBufName;
        CamOsSnprintf(name, 16, "%s%d-%s%d-%d", modStr + 3, pstDevChn->pstModDev->u32DevId, "out", pstDevChn->u32ChannelId, ((MI_SYS_OutputPort_t *)pstPort)->u32PortId);
    }
    else
    {
        name = ((MI_SYS_InputPort_t *)pstPort)->u8PortBufName;
        CamOsSnprintf(name, 16, "%s%d-%s%d-%d", modStr + 3, pstDevChn->pstModDev->u32DevId, "in", pstDevChn->u32ChannelId, ((MI_SYS_InputPort_t *)pstPort)->u32PortId);
    }
}

static inline void _MI_SYS_IMPL_InitUserPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    memset(pstInputPort, 0, sizeof(MI_SYS_InputPort_t));
    pstInputPort->bPortEnable = TRUE;
    pstInputPort->bVirtualUserPort = TRUE;
    pstInputPort->pstBindPeerOutputPort = pstOutputPort;
    pstInputPort->u32MagicNumber = __MI_SYS_INPUTPORT_MAGIC_NUM__;
    MI_SYS_Frc_InitInputPort(pstInputPort);
}

static inline MI_S32 _MI_SYS_IMPL_DeInitUserPort(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(1003, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    memset(pstInputPort, 0, sizeof(MI_SYS_InputPort_t));
    MI_SYS_POISON(1006, pstInputPort);
    return MI_SUCCESS;
}

static inline void _MI_SYS_IMPL_InitInputPort(MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32PortIndex, MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(1013, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    memset(pstInputPort, 0, sizeof(MI_SYS_InputPort_t));
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->stBindRelationShipList);
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->cur_working_input_queue);
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->direct_input_queue);
    pstInputPort->u32MagicNumber = __MI_SYS_INPUTPORT_MAGIC_NUM__;
    pstInputPort->u32PortId = u32PortIndex;
    CamOsAtomicSet(&pstInputPort->usrLockedInjectBufCnt, 0);
    CamOsAtomicSet(&pstInputPort->usrInputPortBufQueueInjectBufCnt, 0);
    CamOsAtomicSet(&pstInputPort->usrInputPortBufQueuePipeInBufCnt, 0);
    CamOsConditionInit(&pstInputPort->inputBufCntWaitqueue);
    CamOsConditionInit(&pstInputPort->stTcondWaitBufClear);
    CamOsTsemInit(&pstInputPort->stPortSateSemlock, 1);
    pstInputPort->bBindValid = FALSE;
    _MI_SYS_IMPL_SetPortBufName(pstChnPass->pstDevChn, pstInputPort, 0);
    pstInputPort->pstChnPass = pstChnPass;
    pstInputPort->pstDevPass = pstChnPass->pstDevPass;
    _mi_sys_InitBufExtraConf(&pstInputPort->stInputBufExtraConf);
    MI_SYS_Frc_InitInputPort(pstInputPort);
    MI_SYS_InferGraph_InitInputPortDAGInfo(pstInputPort);
}

MI_S32 _MI_SYS_IMPL_DeInitInputPort(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_Buf_Ref_t *pstBufRef, *pstBufTmp;
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask, *pstTempInputTask;
    struct CamOsListHead_t RemoveList;

    MI_SYS_BUG_ON(1052, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1053, !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1055, !pstInputPort->pstDevPass || pstInputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1057, !pstInputPort->pstChnPass->pstDevChn || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(1059, !pstInputPort->pstChnPass->pstDevChn->pstModDev || pstInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1061, pstInputPort->u32PortId >= pstInputPort->pstChnPass->u32InputPortNum);
    MI_SYS_BUG_ON(1062, pstInputPort->pstBindPeerOutputPort);

    pstInputPort->bPortEnable = FALSE;
    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->cur_working_input_queue, list_in_port)
    {
        CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
        CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->direct_input_queue, list_in_port)
    {
        CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
        CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);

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
        DBG_WRN(1101, "usrInputPortBufQueuePipeInBufCnt[%u] curWorkingQ_cnt[%u] workingTask_cnt[%u] lazzyRewindTask_cnt[%u]\n",
                CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt), MI_SYS_Pass_GetCurWorkingFifoInputQueueCnt(pstInputPort),
                MI_SYS_Pass_GetWorkingInputTaskCnt(pstInputPort), MI_SYS_Pass_GetLazzyRewindInputTaskCnt(pstInputPort));

    if (CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt))
    {
        MI_SYS_BufHandleIdrData_t *pstHandleData, *pstHandleDataTmp;

        CAM_OS_INIT_LIST_HEAD(&RemoveList);
        CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &g_miSysUserGetbufInfoList, list)
        {
            if (pstHandleData->stChnPort.eModId == pstInputPort->pstDevPass->pstModDev->eModuleId
                && pstHandleData->stChnPort.u32DevId == pstInputPort->pstDevPass->pstModDev->u32DevId
                && pstHandleData->stChnPort.u32ChnId == pstInputPort->pstChnPass->pstDevChn->u32ChannelId
                && pstHandleData->stChnPort.u32PortId == pstInputPort->u32PortId && pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
            {
                pstHandleData->u32ExtraFlags |= MI_SYS_HANDLE_FLAG_REMOVED;
                CAM_OS_LIST_DEL(&pstHandleData->list);
                CAM_OS_LIST_ADD(&pstHandleData->list, &RemoveList);
            }
        }
        CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &RemoveList, list)
        {
            MI_S32 s32Ret;

            CAM_OS_LIST_DEL(&pstHandleData->list);
            s32Ret = MI_SYS_IMPL_ChnInputPortPutBuf(pstHandleData->BufHandle, NULL, TRUE);
            if (s32Ret != MI_SUCCESS)
                DBG_ERR(1139, "user input buf not free moude[%d] dev[%d] ChnId[%d] portId[%d]\n", pstHandleData->stChnPort, pstHandleData->stChnPort.u32DevId,
                        pstHandleData->stChnPort.u32ChnId, pstHandleData->stChnPort.u32PortId);
        }
        MI_SYS_BUG_ON(1144, CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt));
    }
    MI_SYS_BUG_ON(1147, CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt));
    MI_SYS_BUG_ON(1148, CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt));

    if (pstInputPort->pstCusBufAllocator)
        pstInputPort->pstCusBufAllocator->ops->OnUnref(pstInputPort->pstCusBufAllocator);
    CamOsTsemDeinit(&pstInputPort->stPortSateSemlock);
    MI_SYS_POISON(1159, pstInputPort);
    return MI_SUCCESS;
}

MI_S32 _MI_SYS_IMPL_DeInitOutputPort(struct MI_SYS_OutputPort_s *pstOutputPort)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    struct CamOsListHead_t RemoveList;

    MI_SYS_BUG_ON(1170, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1171, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1173, !pstOutputPort->pstDevPass || pstOutputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1175, !pstOutputPort->pstChnPass->pstDevChn || pstOutputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(1177, !pstOutputPort->pstChnPass->pstDevChn->pstModDev || pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1179, pstOutputPort->u32PortId >= pstOutputPort->pstChnPass->u32OutputPortNum);

    while ((pstBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stUsrGetFifoBufQueue)) != NULL)
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    MI_SYS_Buf_DeinitBufQueue(&pstOutputPort->stUsrGetFifoBufQueue);
    while ((pstBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stDrvBkRefFifoQueue)) != NULL)
        MI_SYS_Buf_ReleaseBufref(pstBufRef);

    if (CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt))
    {
        MI_SYS_BufHandleIdrData_t *pstHandleData, *pstHandleDataTmp;

        CAM_OS_INIT_LIST_HEAD(&RemoveList);
        CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &g_miSysUserGetbufInfoList, list)
        {
            if (pstHandleData->stChnPort.eModId == pstOutputPort->pstDevPass->pstModDev->eModuleId
                && pstHandleData->stChnPort.u32DevId == pstOutputPort->pstDevPass->pstModDev->u32DevId
                && pstHandleData->stChnPort.u32ChnId == pstOutputPort->pstChnPass->pstDevChn->u32ChannelId
                && pstHandleData->stChnPort.u32PortId == pstOutputPort->u32PortId && pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
            {
                pstHandleData->u32ExtraFlags |= MI_SYS_HANDLE_FLAG_REMOVED;
                CAM_OS_LIST_DEL(&pstHandleData->list);
                CAM_OS_LIST_ADD(&pstHandleData->list, &RemoveList);
            }
        }
        CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &RemoveList, list)
        {
            CAM_OS_LIST_DEL(&pstHandleData->list);
            if (MI_SYS_IMPL_ChnOutputPortPutBuf(pstHandleData->BufHandle) != MI_SUCCESS)
                DBG_ERR(1223, "user output buf not free moude[%d] dev[%d] ChnId[%d] portId[%d]\n", pstHandleData->stChnPort, pstHandleData->stChnPort.u32DevId,
                        pstHandleData->stChnPort.u32ChnId, pstHandleData->stChnPort.u32PortId);
        }
        if (CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt))
            DBG_ERR(1230, "Modid:%d, Devid:%d, ChnId:%d, Portid%d, usrLockedBufCnt:%d no zero\n", pstOutputPort->pstDevPass->pstModDev->eModuleId,
                    pstOutputPort->pstDevPass->pstModDev->u32DevId, pstOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstOutputPort->u32PortId,
                    CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt));
    }
    MI_SYS_Buf_DeinitBufQueue(&pstOutputPort->stDrvBkRefFifoQueue);

    if (pstOutputPort->pstCusBufAllocator)
        pstOutputPort->pstCusBufAllocator->ops->OnUnref(pstOutputPort->pstCusBufAllocator);
    if (pstOutputPort->pstPollFile)
        MI_SYS_Poll_PollRelease(&pstOutputPort->pstPollFile);
    if (pstOutputPort->pstUserPort)
    {
        _MI_SYS_IMPL_DeInitUserPort(pstOutputPort->pstUserPort);
        CamOsMemRelease(pstOutputPort->pstUserPort);
        pstOutputPort->pstUserPort = NULL;
    }
    CamOsTsemDeinit(&pstOutputPort->stBindedInputListSemlock);
    CamOsTsemDeinit(&pstOutputPort->stPollSemlock);
    CamOsTsemDeinit(&pstOutputPort->stPortSateSemlock);
    MI_SYS_POISON(1259, pstOutputPort);
    return MI_SUCCESS;
}

MI_S32 _MI_SYS_IMPL_BindChannelPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BindParam_t *pstBindParam, MI_BOOL bInternalBind)
{
    MI_SYS_BindType_e eBindType_tmp;
    mi_sys_BindChnPort_t stChnInputPort;
    mi_sys_BindChnPort_t stChnOutputPort;
    MI_SYS_DevPass_t *pstOutputPortDevPass, *pstInputPortDevPass;
    mi_sys_PortBindCaps_t stOutputPortBindCaps, stInputPortBindCaps;
    mi_sys_BindSetting_t stBindSetting;
    MI_SYS_BindType_e eBindTypeMaskFiltered;
    MI_SYS_BindType_e eBindTypeMask;

    MI_SYS_BUG_ON(1277, !pstOutputPort || !pstInputPort || !pstBindParam);
    MI_SYS_BUG_ON(1278, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1279, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    eBindTypeMask = pstBindParam->eBindType;
    if (!bInternalBind && pstOutputPort->pstChnPass->pstDevChn == pstInputPort->pstChnPass->pstDevChn)
    {
        DBG_ERR(1284, "Same Channel\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstOutputPort->u32UsrFifoCount && eBindTypeMask != E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        pstOutputPort->u32UsrFifoCount = 0;
        DBG_WRN(1291, "Not frame mode, eBindTypeMask = %d, set user depth 0.\n", eBindTypeMask);
    }

    memset(&stChnInputPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stChnOutputPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stOutputPortBindCaps, 0, sizeof(mi_sys_PortBindCaps_t));
    memset(&stInputPortBindCaps, 0, sizeof(mi_sys_PortBindCaps_t));
    memset(&stBindSetting, 0, sizeof(mi_sys_BindSetting_t));

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    if (!CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList))
    {
        MI_S32 s32Ret;

        MI_SYS_BUG_ON(1307, !pstInputPort->pstBindPeerOutputPort);
        if (pstInputPort->pstBindPeerOutputPort == pstOutputPort)
        {
            if (pstInputPort->eBindType & eBindTypeMask)
            {
                s32Ret = MI_SUCCESS;
                goto exit;
            }
            DBG_ERR(1314, "Chn Already Bind in another eBindType!\n");
        }
        else
        {
            DBG_ERR(1320, "Chn Already Bind in another InputPort & OutputPort!\n");
        }
        DBG_ERR(1325, "InputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d & Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d, eBindType=%d\n",
                pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                pstInputPort->pstChnPass->s32PassId, pstInputPort->pstChnPass->pstDevChn->u32ChannelId, pstInputPort->u32PortId,
                pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                pstOutputPort->pstChnPass->s32PassId, pstOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstOutputPort->u32PortId,
                pstInputPort->eBindType);
        s32Ret = MI_ERR_SYS_ILLEGAL_PARAM;
exit:
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        return s32Ret;
    }

    eBindTypeMaskFiltered = _MI_SYS_IMPL_FilterBindTypePossibilityMask_NoLock(pstInputPort, pstOutputPort, eBindTypeMask);
    if (!eBindTypeMaskFiltered)
    {
        DBG_ERR(1344, "BindTypeMask not supported %08x\n", eBindTypeMask);
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        return MI_ERR_SYS_BUSY;
    }
    MI_SYS_BUG_ON(1350, pstInputPort->pstBindPeerOutputPort);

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

    pstOutputPortDevPass->stPassOpsInfo.OnGetOutputPortBindCapability(pstOutputPort->pstChnPass->pstDevChn->pstModDev, &stChnOutputPort, &stChnInputPort,
                                                                      &stOutputPortBindCaps, pstOutputPortDevPass->pstModDev->pUsrData);
    pstInputPortDevPass->stPassOpsInfo.OnGetInputPortBindCapability(pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnInputPort, &stChnOutputPort,
                                                                    &stInputPortBindCaps, pstInputPortDevPass->pstModDev->pUsrData);

    stBindSetting.u32BindMode = stOutputPortBindCaps.u32ExtSupportedBindMode & stInputPortBindCaps.u32ExtSupportedBindMode;
    stBindSetting.u32HPixelAlignment = _MI_SYS_IMPL_Lcm(stOutputPortBindCaps.u32HPixelAlignment, stInputPortBindCaps.u32HPixelAlignment);
    stBindSetting.u32VPixelAlignment = _MI_SYS_IMPL_Lcm(stOutputPortBindCaps.u32VPixelAlignment, stInputPortBindCaps.u32VPixelAlignment);
    stBindSetting.u32PitchAlignment = _MI_SYS_IMPL_Lcm(stOutputPortBindCaps.u32PitchAlignment, stInputPortBindCaps.u32PitchAlignment);
    stBindSetting.u32BindMode &= eBindTypeMaskFiltered;
    if (!stBindSetting.u32BindMode)
    {
        DBG_ERR(1387, "Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d supported bindmask%u[org output%08x, org input%08x],Orignal Proposed BindType%08x, Filtered BindType%08x\n",
                pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                pstOutputPort->pstChnPass->s32PassId, pstOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstOutputPort->u32PortId,
                stBindSetting.u32BindMode, stOutputPortBindCaps.u32ExtSupportedBindMode, stInputPortBindCaps.u32ExtSupportedBindMode, eBindTypeMask,
                eBindTypeMaskFiltered);
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        return MI_ERR_SYS_NOT_SUPPORT;
    }

    eBindType_tmp = pstInputPort->eBindType;
    pstInputPort->stBindParam = *pstBindParam;
    if (stBindSetting.u32BindMode & E_MI_SYS_BIND_TYPE_REALTIME)
    {
        stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_REALTIME;
    }
    else if (stBindSetting.u32BindMode & E_MI_SYS_BIND_TYPE_HW_RING)
    {
        stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_HW_RING;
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
        MI_SYS_BUG(1425);
    }
    pstInputPort->eBindType = stBindSetting.u32BindMode;
    MI_SYS_BUG_ON(1429, pstInputPort->pstBindPeerOutputPort);
    MI_SYS_Frc_StopReceivedFrame(pstInputPort);
    pstInputPort->pstDevPass->last_async_wakeup_event_NS = mi_sys_get_boot_time_in_ns();
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

    if (eBindType_tmp == E_MI_SYS_BIND_TYPE_FRAME_BASE && (stBindSetting.u32BindMode & E_MI_SYS_BIND_TYPE_REALTIME))
    {
        MI_SYS_IMPL_FlushInputPortTasks(pstInputPort, __FUNCTION__);
        MI_SYS_IMPL_FlushRealTimeOutputBuf(pstOutputPort, __FUNCTION__);
    }
    if (pstInputPortDevPass->stPassOpsInfo.OnBindInputPort)
        pstInputPortDevPass->stPassOpsInfo.OnBindInputPort(pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnInputPort, &stChnOutputPort,
                                                           &stBindSetting, pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    if (pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPort)
        pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPort(pstOutputPort->pstChnPass->pstDevChn->pstModDev, &stChnOutputPort, &stChnInputPort,
                                                             &stBindSetting, pstOutputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    CAM_OS_LIST_ADD(&pstInputPort->stBindRelationShipList, &pstOutputPort->stBindPeerInputPortList);
    pstInputPort->pstBindPeerOutputPort = pstOutputPort;
    MI_SYS_InferGraph_OnBind(pstInputPort, pstOutputPort);
    pstInputPort->bBindValid = TRUE;
    pstInputPort->stFrcAttr.eType = E_MI_SYS_FRC_TYPE_PIPELINE;
    MI_SYS_Frc_StartReceivedFrame(pstInputPort);
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

    if (pstInputPortDevPass->stPassOpsInfo.OnBindInputPortPost)
        pstInputPortDevPass->stPassOpsInfo.OnBindInputPortPost(pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnInputPort, &stChnOutputPort,
                                                               &stBindSetting, pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    if (pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPortPost)
        pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPortPost(pstOutputPort->pstChnPass->pstDevChn->pstModDev, &stChnOutputPort, &stChnInputPort,
                                                                 &stBindSetting, pstOutputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    DBG_EXIT_OK(1497, "");
    return MI_SUCCESS;
}

void MI_SYS_IMPL_FlushRealTimeOutputBuf(MI_SYS_OutputPort_t *pstOutputPort, const char *caller)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_ChnPass_t *pstChnPass;

    MI_SYS_BUG_ON(1506, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    pstChnPass = pstOutputPort->pstChnPass;
    MI_SYS_BUG_ON(1509, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevPass = pstChnPass->pstDevPass;
    MI_SYS_BUG_ON(1512, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1513, pstDevPass != pstOutputPort->pstDevPass);
    while (1)
    {
        CamOsConditionTimedWait(&pstOutputPort->stTcondWaitBufClear, !CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt), 1000);
        if (!CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt))
            break;
        DBG_ERR(1521, "[waiting channnel taskdone not finished in one seconds[caller:%s], will keep waiting !\nmodule id[%u] dev id[%u] pass id[%u] channel id[%d] port id[%u]! workingTask[%u] FinishTask[%u]\n",
                caller, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstChnPass->pstDevPass->s32PassId,
                pstChnPass->pstDevChn->u32ChannelId, pstOutputPort->u32PortId, MI_SYS_Pass_GetWorkingOutputTaskCnt(pstOutputPort),
                MI_SYS_Pass_GetFinishedOutputTaskCnt(pstOutputPort));
    }
}

MI_S32 _MI_SYS_IMPL_UnBindChannelPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_U32 u32PortId;
    mi_sys_BindChnPort_t stChnInputPort;
    mi_sys_BindChnPort_t stChnOutputPort;
    MI_SYS_InputPort_t *pstCur;
    struct CamOsListHead_t *pos;
    MI_SYS_DevPass_t *pstOutputPortDevPass, *pstInputPortDevPass;
    MI_SYS_OutputPort_t *pstOutputPorttmp;
    MI_SYS_Buf_Ref_t *pstBufRef, *pstBufTmp;

    MI_SYS_BUG_ON(1549, !pstOutputPort || !pstInputPort);
    MI_SYS_BUG_ON(1559, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1560, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    if (CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList))
    {
        MI_SYS_BUG_ON(1566, pstInputPort->pstBindPeerOutputPort);
        goto unlock;
    }

    pstCur = NULL;
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        pstCur = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
        MI_SYS_BUG_ON(1575, pstCur->pstBindPeerOutputPort != pstOutputPort);
        if (pstCur == pstInputPort)
            break;
    }
    if (pstCur != pstInputPort)
        goto unlock;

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

    if (pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPort)
        pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPort(pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnInputPort, &stChnOutputPort,
                                                             pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    if (pstOutputPortDevPass->stPassOpsInfo.OnUnBindOutputPort)
        pstOutputPortDevPass->stPassOpsInfo.OnUnBindOutputPort(pstOutputPort->pstChnPass->pstDevChn->pstModDev, &stChnOutputPort, &stChnInputPort,
                                                               pstOutputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);

    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->cur_working_input_queue, list_in_port)
    {
        CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
        CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->direct_input_queue, list_in_port)
    {
        CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
        CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);

    if (pstInputPort->pstChnPass->pstDevChn != pstOutputPort->pstChnPass->pstDevChn
        && (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME))
    {
        MI_SYS_IMPL_FlushInputPortTasks(pstInputPort, __FUNCTION__);
        for (u32PortId = 0; u32PortId < pstInputPort->pstChnPass->u32OutputPortNum; u32PortId++)
        {
            pstOutputPorttmp = &pstInputPort->pstChnPass->pstOutputPorts[u32PortId];
            if (pstOutputPorttmp)
                MI_SYS_IMPL_FlushRealTimeOutputBuf(pstOutputPorttmp, __FUNCTION__);
        }
    }

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    if (pstInputPort->pstBindPeerOutputPort)
    {
        MI_SYS_BUG_ON(1659, pstInputPort->pstBindPeerOutputPort != pstOutputPort);
        MI_SYS_BUG_ON(1660, CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
        pstInputPort->pstBindPeerOutputPort = NULL;
        CAM_OS_LIST_DEL(&pstInputPort->stBindRelationShipList);
        CAM_OS_INIT_LIST_HEAD(&pstInputPort->stBindRelationShipList);
    }
    else
    {
        DBG_WRN(1667, "inconsistant state in %s\n", __FUNCTION__);
    }
    MI_SYS_InferGraph_OnUnBind(pstInputPort, pstOutputPort);
    MI_SYS_Frc_ResetInputPort(pstInputPort);
    if (CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
        MI_SYS_Frc_ResetOutputPort(pstOutputPort);
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

    if (pstInputPort->pstChnPass->pstDevChn != pstOutputPort->pstChnPass->pstDevChn
        && (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING))
        MI_SYS_IMPL_FlushRealTimeOutputBuf(pstOutputPort, __FUNCTION__);

    if (pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPortPost)
        pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPortPost(pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnInputPort, &stChnOutputPort,
                                                                 pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    if (pstOutputPortDevPass->stPassOpsInfo.OnUnBindOutputPortPost)
        pstOutputPortDevPass->stPassOpsInfo.OnUnBindOutputPortPost(pstOutputPort->pstChnPass->pstDevChn->pstModDev, &stChnOutputPort, &stChnInputPort,
                                                                   pstOutputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    return MI_SUCCESS;

unlock:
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
    MI_SYS_Buf_InitBufQueue(&pstOutputPort->stUsrGetFifoBufQueue);
    MI_SYS_Buf_InitBufQueue(&pstOutputPort->stDrvBkRefFifoQueue);
    CamOsTsemInit(&pstOutputPort->stBindedInputListSemlock, 1);
    CamOsTsemInit(&pstOutputPort->stPollSemlock, 1);
    CamOsTsemInit(&pstOutputPort->stPortSateSemlock, 1);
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
    pstOutputPort->u32OutputPortBufCntQuota = 4;
    pstOutputPort->bUserFIFOBlockMode = FALSE;
    pstOutputPort->u32UsrFifoCount = 0;
    pstOutputPort->u32DrvBkRefFifoDepth = 0;
    pstOutputPort->u32PortId = u32PortIndex;
    pstOutputPort->pstPollFile = NULL;
    pstOutputPort->s32Fd = -1;
    pstOutputPort->bEnableLowLatency = FALSE;
    pstOutputPort->u32LowLatencyParam = 0;
    pstOutputPort->pstUserPort = NULL;
    _MI_SYS_IMPL_SetPortBufName(pstChnPass->pstDevChn, pstOutputPort, 1);
    pstOutputPort->pstChnPass = pstChnPass;
    pstOutputPort->pstDevPass = pstChnPass->pstDevPass;
    _mi_sys_InitBufExtraConf(&pstOutputPort->stOutputBufExtraRequirements);
    _mi_sys_InitBufExtraConf(&pstOutputPort->stUserOutPutBufExtraRequirements);
    MI_SYS_Frc_InitOutputPort(pstOutputPort);

    eModuleId = pstChnPass->pstDevChn->pstModDev->eModuleId;
    u32DevId = pstChnPass->pstDevChn->pstModDev->u32DevId;
    u32ChnId = pstChnPass->pstDevChn->u32ChannelId;
    CamOsMutexLock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModuleId]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModuleOutputPriMmaHeapDevList[eModuleId])
    {
        pstChnPortOutputPrivateMMAHeap = CAM_OS_LIST_ENTRY(pos, MI_SYS_ChnPortOutputPrivateMMAHeap_t, list_dev_chn_port_buf_heap);
        MI_SYS_BUG_ON(1773, !pstChnPortOutputPrivateMMAHeap);
        if (pstChnPortOutputPrivateMMAHeap->u32Devid == u32DevId && pstChnPortOutputPrivateMMAHeap->u32ChnId == u32ChnId
            && pstChnPortOutputPrivateMMAHeap->u32Port == u32PortIndex)
        {
            if (pstChnPortOutputPrivateMMAHeap->pstChnPortBufBufMmaAllocator)
                pstOutputPort->pstOutputBufAllocator = &pstChnPortOutputPrivateMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator;
            break;
        }
    }
    CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModuleId]);
}

static inline MI_S32 _MI_SYS_IMPL_InitChnPass(MI_SYS_DevChn_t *pstDevChn, MI_S32 s32PassId, mi_sys_ModuleDevInfo_t *pstModuleInfo)
{
    MI_U32 u32PortId;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_U32 u32Size;

    MI_SYS_BUG_ON(1796, s32PassId >= pstModuleInfo->u32DevPassNum || s32PassId < 0);
    pstChnPass = &pstDevChn->astChnPass[s32PassId];
    MI_SYS_BUG_ON(1800, !pstChnPass);
    pstChnPass->pstDevPass = &pstDevChn->pstModDev->pstDevPasses[s32PassId];
    pstChnPass->u32InputPortNum = pstChnPass->pstDevPass->u32InputPortNum;
    pstChnPass->u32OutputPortNum = pstChnPass->pstDevPass->u32OutputPortNum;
    pstChnPass->u8MaxEnqueueTasks = 2;
    CamOsAtomicSet(&pstChnPass->atomDoDirectCnt, 0);
    MI_SYS_BUG_ON(1807, !pstChnPass->u32InputPortNum && !pstChnPass->u32OutputPortNum);

    u32Size = pstChnPass->u32InputPortNum * sizeof(MI_SYS_InputPort_t) + pstChnPass->u32OutputPortNum * sizeof(MI_SYS_OutputPort_t);
    pstChnPass->pstInputPorts = CamOsMemAlloc(u32Size);
    if (!pstChnPass->pstInputPorts)
    {
        DBG_ERR(1814, "pstInputPorts malloc failed!\n");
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
    DBG_EXIT_OK(1841, "");
    return MI_SUCCESS;
}

static inline void _MI_SYS_IMPL_DeInitChnPass(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_DevChn_t *pstDevChn)
{
    MI_U32 u32PortId;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 ret;

    MI_SYS_BUG_ON(1852, pstChnPass->pstDevChn != pstDevChn);
    for (u32PortId = 0; u32PortId < pstChnPass->u32InputPortNum; u32PortId++)
    {
        pstInputPort = &pstChnPass->pstInputPorts[u32PortId];
        MI_SYS_BUG_ON(1857, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(1858, pstInputPort->pstChnPass != pstChnPass);
        ret = _MI_SYS_IMPL_DeInitInputPort(pstInputPort);
        if (ret != MI_SUCCESS)
        {
            DBG_ERR(1862, "release Input Port(%ul of module%d:%d) fail %d\n", u32PortId, pstDevChn->pstModDev->u32DevId, pstDevChn->pstModDev->eModuleId, ret);
            MI_SYS_BUG(1864);
        }
    }
    for (u32PortId = 0; u32PortId < pstChnPass->u32OutputPortNum; u32PortId++)
    {
        pstOutputPort = &pstChnPass->pstOutputPorts[u32PortId];
        MI_SYS_BUG_ON(1871, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(1872, pstOutputPort->pstChnPass->pstDevChn != pstDevChn);
        ret = _MI_SYS_IMPL_DeInitOutputPort(pstOutputPort);
        if (ret != MI_SUCCESS)
        {
            DBG_ERR(1876, "release Output Port(%ul of module%d:%d) fail %d\n", u32PortId, pstDevChn->pstModDev->u32DevId, pstDevChn->pstModDev->eModuleId, ret);
            MI_SYS_BUG(1878);
        }
    }
    CamOsMemRelease(pstChnPass->pstInputPorts);
    memset(pstChnPass, 0x25, sizeof(MI_SYS_ChnPass_t));
    DBG_EXIT_OK(1887, "");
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
    tAttr.nStackSize = 0;
    tAttr.szName = szName;
    eRet = CamOsThreadCreate(pstTaskHandle, &tAttr, (void *)pfnStartRoutine, pArg);
    if (eRet != CAM_OS_OK)
    {
        DBG_ERR(1911, "Fail to create thread [%s] Thread.\n", szName);
        return MI_ERR_SYS_FAILED;
    }
    if (pstModDev->u16CpuMaskAffinity)
    {
        CamOsCpuMask_t stMask;
        MI_U16 bit = 0;
        MI_U16 u16Value = pstModDev->u16CpuMaskAffinity;

        CamOsCpumaskClearAll(&stMask);
        do
        {
            if (u16Value & 1)
                CamOsCpumaskSetCpu(bit, &stMask);
            u16Value >>= 1;
            bit++;
        } while (u16Value);
        CamOsThreadSetAffinity(*pstTaskHandle, &stMask);
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_CreateDevPassThread(MI_SYS_ModDev_t *pstModDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    char modulePrefixName[12];
    char threadName[16];
    MI_S32 s32PassId;
    MI_SYS_DevPass_t *pstDevPass;

    memset(modulePrefixName, 0, sizeof(modulePrefixName));
    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, modulePrefixName);
    MI_SYS_BUG_ON(1948, modulePrefixName[sizeof(modulePrefixName) - 1]);
    if (strlen(modulePrefixName) > 3)
        strcpy(modulePrefixName, modulePrefixName + 3);

    for (s32PassId = 0; s32PassId < pstModDev->u32DevPassNum; s32PassId++)
    {
        pstDevPass = &pstModDev->pstDevPasses[s32PassId];
        memset(threadName, 0, sizeof(threadName));
        CamOsSnprintf(threadName, sizeof(threadName), "%s%d_P%d_MAIN", modulePrefixName, pstModDev->u32DevId, s32PassId);
        MI_SYS_BUG_ON(1963, threadName[sizeof(threadName) - 1]);
        pstDevPass->main_worker_thread_handle = NULL;
        if (pstDevPass->u32InputPortNum || pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig)
        {
            s32Ret = _MI_SYS_CreateThread(&pstDevPass->main_worker_thread_handle, MI_SYS_Pass_InternalMainWorkerThread, pstDevPass, threadName);
            if (s32Ret != MI_SUCCESS)
                pstDevPass->main_worker_thread_handle = NULL;
        }

        memset(threadName, 0, sizeof(threadName));
        CamOsSnprintf(threadName, sizeof(threadName), "%s%d_P%d_ASYNC", modulePrefixName, pstModDev->u32DevId, s32PassId);
        MI_SYS_BUG_ON(1983, threadName[sizeof(threadName) - 1]);
        pstDevPass->async_output_thread_handle = NULL;
        if (pstDevPass->u32InputPortNum && pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig)
        {
            s32Ret = _MI_SYS_CreateThread(&pstDevPass->async_output_thread_handle, MI_SYS_Pass_InternalAsyncOutputWorkerThread, pstDevPass, threadName);
            if (s32Ret != MI_SUCCESS)
                pstDevPass->async_output_thread_handle = NULL;
        }
        if (pstDevPass->main_worker_thread_handle || pstDevPass->async_output_thread_handle)
            pstDevPass->eThreadStatus = E_MI_SYS_THREAD_RUNNING;
    }
    return s32Ret;
}

static inline void _MI_SYS_IMPL_DestroyThread(CamOsThread *pstTaskHandle)
{
    if (*pstTaskHandle)
        CamOsThreadStop(*pstTaskHandle);
}

static inline MI_S32 _MI_SYS_DestroyDevPassThread(MI_SYS_ModDev_t *pstModDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32PassId;
    MI_SYS_DevPass_t *pstDevPass;

    for (s32PassId = pstModDev->u32DevPassNum - 1; s32PassId >= 0; s32PassId--)
    {
        pstDevPass = &pstModDev->pstDevPasses[s32PassId];
        pstDevPass->eThreadStatus = E_MI_SYS_THREAD_EXITING;
        pstDevPass->bNewEvent = TRUE;
        CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->input_buf_monitor_waitqueue);
        _MI_SYS_IMPL_DestroyThread(&pstDevPass->main_worker_thread_handle);
        _MI_SYS_IMPL_DestroyThread(&pstDevPass->async_output_thread_handle);
        pstDevPass->eThreadStatus = E_MI_SYS_THREAD_NONE;
    }
    return s32Ret;
}

static inline MI_S32 _MI_SYS_IMPL_InitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev, mi_sys_DevPassOpsInfo_t *pstDevPassOps)
{
    MI_S32 s32PassId;

    MI_SYS_BUG_ON(2046, !pstDevPass || !pstModDev || !pstDevPassOps);
    s32PassId = pstDevPass - pstModDev->pstDevPasses;
    MI_SYS_BUG_ON(2049, s32PassId >= MI_SYS_MAX_PASS_CNT || s32PassId < 0);
    if (pstModDev->u32DevPassNum == 1)
    {
        pstDevPass->u32InputPortNum = pstModDev->u32DevInputPortNum;
        pstDevPass->u32OutputPortNum = pstModDev->u32DevOutputPortNum;
    }
    else if (s32PassId == 0)
    {
        pstDevPass->u32InputPortNum = pstModDev->u32DevInputPortNum;
        pstDevPass->u32OutputPortNum = 1;
    }
    else if (s32PassId == pstModDev->u32DevPassNum - 1)
    {
        pstDevPass->u32InputPortNum = 1;
        pstDevPass->u32OutputPortNum = pstModDev->u32DevOutputPortNum;
    }
    else
    {
        pstDevPass->u32InputPortNum = 1;
        pstDevPass->u32OutputPortNum = 1;
    }
    if (pstDevPassOps->OnGetPassInputPortNum)
    {
        pstDevPass->u32InputPortNum = pstDevPassOps->OnGetPassInputPortNum();
        MI_SYS_BUG_ON(2084, pstDevPass->u32InputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
    }
    if (pstDevPassOps->OnGetPassOutputPortNum)
    {
        pstDevPass->u32OutputPortNum = pstDevPassOps->OnGetPassOutputPortNum();
        MI_SYS_BUG_ON(2089, pstDevPass->u32OutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
    }
    pstDevPass->s32PassId = s32PassId;
    pstDevPass->u32MagicNumber = __MI_SYS_DEVPASS_MAGIC_NUM__;
    pstDevPass->pstModDev = pstModDev;
    pstDevPass->last_inputbuf_process_tick = CamOsGetJiffies();
    pstDevPass->u32ISRCnt = 0;
    pstDevPass->u32CMDQISRCnt = 0;
    pstDevPass->u32DevISRCnt = 0;
    pstDevPass->bNewEvent = 0;
    pstDevPass->eThreadStatus = E_MI_SYS_THREAD_NONE;
    if (pstDevPass->u32OutputPortNum)
    {
        pstDevPass->pu32OutputPortsSequenceNumber = CamOsMemAlloc(pstDevPass->u32OutputPortNum * sizeof(MI_U32));
        if (!pstDevPass->pu32OutputPortsSequenceNumber)
        {
            DBG_ERR(2107, "pu32OutputPortsSequenceNumber malloc failed!\n");
            return MI_ERR_SYS_NOMEM;
        }
    }
    memcpy(&pstDevPass->stPassOpsInfo, pstDevPassOps, sizeof(mi_sys_DevPassOpsInfo_t));
    CamOsConditionInit(&pstDevPass->input_thread_waitqueue);
    CamOsConditionInit(&pstDevPass->output_thread_waitqueue);
    CamOsConditionInit(&pstDevPass->input_buf_monitor_waitqueue);
    CamOsConditionInit(&pstDevPass->input_buf_monitor_waitqueue);
    CamOsConditionInit(&pstDevPass->directbuftask_waitqueue);
    CamOsConditionInit(&pstDevPass->dev_config_sync_waitqueue);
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
    CamOsTsemInit(&pstDevPass->stSyncDevSemlock, 1);
    pstDevPass->pstLastNeedToBarrierChnPass = NULL;
    pstDevPass->pstLastCmdQ = NULL;
    MI_SYS_InferGraph_InitDevPassDAGInfo(pstDevPass);
    DBG_EXIT_OK(2145, "");
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_DeInitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev)
{
    MI_S32 s32PassId;

    MI_SYS_BUG_ON(2153, !pstDevPass || !pstModDev);
    MI_SYS_BUG_ON(2154, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2155, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2156, pstDevPass->pstModDev != pstModDev);
    s32PassId = pstDevPass - pstDevPass->pstModDev->pstDevPasses;
    MI_SYS_BUG_ON(2159, s32PassId >= MI_SYS_MAX_PASS_CNT || s32PassId < 0);
    MI_SYS_BUG_ON(2160, pstDevPass->s32PassId != s32PassId);
    MI_SYS_InferGraph_DeInitDevPassDAGInfo(pstDevPass);
    if (pstDevPass->u32OutputPortNum)
        CamOsMemRelease(pstDevPass->pu32OutputPortsSequenceNumber);
    MI_SYS_BUG_ON(2168, !CAM_OS_LIST_EMPTY(&pstDevPass->lazzy_rewind_inputtask_list));
    MI_SYS_BUG_ON(2169, !CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist));
    MI_SYS_BUG_ON(2170, !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist));
    MI_SYS_BUG_ON(2171, !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist));
    MI_SYS_BUG_ON(2172, !CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue));
    MI_SYS_BUG_ON(2173, !CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue));
    MI_SYS_BUG_ON(2174, !CAM_OS_LIST_EMPTY(&pstDevPass->listhead_in_later_barrier_list));
    CamOsTsemDeinit(&pstDevPass->stSyncDevSemlock);
    CamOsTsemDeinit(&pstDevPass->input_task_semlock);
    CamOsTsemDeinit(&pstDevPass->lazzy_rewind_inputtask_semlock);
    CamOsTsemDeinit(&pstDevPass->output_task_semlock);
    CamOsTsemDeinit(&pstDevPass->input_workingqueue_semlock);
    memset(pstDevPass, 0x27, sizeof(MI_SYS_DevPass_t));
    DBG_EXIT_OK(2194, "");
    return MI_SUCCESS;
}

void _MI_SYS_IMPL_DeinitChannel(MI_SYS_DevChn_t *pstDevChn)
{
    MI_S32 s32PassId;
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_ChnPass_t *pstChnPass;

    MI_SYS_BUG_ON(2204, !pstDevChn);
    MI_SYS_BUG_ON(2205, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    pstModDev = pstDevChn->pstModDev;
    MI_SYS_BUG_ON(2208, !pstModDev);
    MI_SYS_BUG_ON(2209, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    for (s32PassId = pstModDev->u32DevPassNum - 1; s32PassId >= 0; s32PassId--)
    {
        pstChnPass = &pstDevChn->astChnPass[s32PassId];
        MI_SYS_BUG_ON(2214, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        _MI_SYS_IMPL_DeInitChnPass(pstChnPass, pstDevChn);
    }
    if (pstDevChn->pu8MMAHeapName)
        CamOsMemRelease(pstDevChn->pu8MMAHeapName);
    memset(pstDevChn, 0x26, sizeof(MI_SYS_DevChn_t));
}

inline MI_S32 _MI_SYS_IMPL_InitChannel(MI_SYS_DevChn_t *pstDevChn, MI_SYS_ModDev_t *pstModDev, mi_sys_ModuleDevInfo_t *pstModuleInfo)
{
    MI_S32 s32PassId;

    MI_SYS_BUG_ON(2232, !pstDevChn || !pstModDev || !pstModuleInfo);
    DBG_ENTER(2234, "");
    pstDevChn->pstModDev = pstModDev;
    for (s32PassId = 0; s32PassId < pstModDev->u32DevPassNum; s32PassId++)
    {
        MI_S32 ret = _MI_SYS_IMPL_InitChnPass(pstDevChn, s32PassId, pstModuleInfo);

        if (ret != MI_SUCCESS)
        {
            pstDevChn->u32MagicNumber = __MI_SYS_DEVCHN_MAGIC_NUM__;
            while (--s32PassId >= 0)
                _MI_SYS_IMPL_DeInitChnPass(&pstDevChn->astChnPass[s32PassId], pstDevChn);
            return ret;
        }
    }
    pstDevChn->pu8MMAHeapName = NULL;
    pstDevChn->u32MagicNumber = __MI_SYS_DEVCHN_MAGIC_NUM__;
    pstDevChn->s32Pid = -1;
    CamOsAtomicSet(&pstDevChn->chnIsrDone, 0);
    CamOsAtomicSet(&pstDevChn->s32ChnUsdCurrentBufSize, 0);
    CamOsAtomicSet(&pstDevChn->s32ChnUsdPeakBufSize, 0);
    if (pstDevChn->pstModDev->bEnableMmu && !strcmp(mi_sys_GetPlatformName(), "I2M"))
    {
        char *duplicatedName = mi_strndup((MI_U8 *)"MMU_MMA", 64);

        if (!duplicatedName)
        {
            DBG_EXIT_ERR(2255, "\n");
            return MI_ERR_SYS_FAILED;
        }
        pstDevChn->pu8MMAHeapName = duplicatedName;
    }
    pstDevChn->u32VirtRunCount = 2;
    pstDevChn->bChnEnable = FALSE;
    DBG_EXIT_OK(2264, "");
    return MI_SUCCESS;
}

MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortInfo(MI_SYS_ChnPort_t *pstChnPort)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    MI_SYS_InputPort_t *pstInputPort;
    MI_U32 u32PassId;
    MI_U32 u32PortId;

    MI_SYS_BUG_ON(2276, pstChnPort == NULL);
    CamOsTsemDown(&g_miSysGlobalDevListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(2282, !pstModDev);
        MI_SYS_BUG_ON(2283, pstModDev->u32DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(2284, pstModDev->u32DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(2287, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
        MI_SYS_BUG_ON(2288, pstModDev->u32DevPassNum > MI_SYS_MAX_PASS_CNT);
        if (pstModDev->eModuleId == pstChnPort->eModId && pstModDev->u32DevId == pstChnPort->u32DevId)
        {
            if (pstChnPort->u32PortId >= pstModDev->u32DevInputPortNum || pstChnPort->u32ChnId >= pstModDev->u32DevChnNum)
                break;
            if (pstModDev->astModuleDevOps.onGetInterBindInputPortPassId)
            {
                if (pstModDev->astModuleDevOps.onGetInterBindInputPortPassId(pstModDev, pstChnPort, &u32PassId, &u32PortId, pstModDev->pUsrData)
                    != MI_SUCCESS)
                    break;
                MI_SYS_BUG_ON(2306, u32PassId >= pstModDev->u32DevPassNum);
                MI_SYS_BUG_ON(2307, u32PortId >= pstModDev->pstDevPasses[u32PassId].u32InputPortNum);
            }
            else
            {
                u32PassId = 0;
                u32PortId = pstChnPort->u32PortId;
            }
            MI_SYS_BUG_ON(2321, pstChnPort->u32PortId >= pstModDev->u32DevInputPortNum);
            pstInputPort = &pstModDev->astDevChn[pstChnPort->u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
            if (pstInputPort)
                goto exit;
            break;
        }
    }
    pstInputPort = NULL;
    DBG_WRN(2328, "not found [eModId %d,u32DevId %u]\n", pstChnPort->eModId, pstChnPort->u32DevId);

exit:
    CamOsTsemUp(&g_miSysGlobalDevListSemlock);
    return pstInputPort;
}

MI_SYS_OutputPort_t *MI_SYS_Mma_GetOutputPortInfo(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bNeedDefaultPrint)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_U32 u32PassId;
    MI_U32 u32PortId;

    CamOsTsemDown(&g_miSysGlobalDevListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(2347, !pstModDev);
        MI_SYS_BUG_ON(2348, pstModDev->u32DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(2349, pstModDev->u32DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(2352, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
        MI_SYS_BUG_ON(2353, pstModDev->u32DevPassNum > MI_SYS_MAX_PASS_CNT);
        if (pstModDev->eModuleId == pstChnPort->eModId && pstModDev->u32DevId == pstChnPort->u32DevId)
        {
            if (pstChnPort->u32PortId >= pstModDev->u32DevOutputPortNum || pstChnPort->u32ChnId >= pstModDev->u32DevChnNum)
                break;
            if (pstModDev->astModuleDevOps.onGetInterBindOutputPortPassId)
            {
                if (pstModDev->astModuleDevOps.onGetInterBindOutputPortPassId(pstModDev, pstChnPort, &u32PassId, &u32PortId, pstModDev->pUsrData)
                    != MI_SUCCESS)
                    break;
                MI_SYS_BUG_ON(2370, u32PassId >= pstModDev->u32DevPassNum);
                MI_SYS_BUG_ON(2371, u32PortId >= pstModDev->u32DevOutputPortNum);
            }
            else
            {
                u32PassId = pstModDev->u32DevPassNum - 1;
                u32PortId = pstChnPort->u32PortId;
            }
            MI_SYS_BUG_ON(2384, u32PortId >= pstModDev->pstDevPasses[u32PassId].u32OutputPortNum);
            pstOutputPort = &pstModDev->astDevChn[pstChnPort->u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
            if (pstOutputPort)
                goto exit;
            break;
        }
    }
    if (bNeedDefaultPrint)
        DBG_WRN(2391, "not found [eModId %d,u32DevId %u, chnID=%u, outputPortId=%u]\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                pstChnPort->u32PortId);
    pstOutputPort = NULL;

exit:
    CamOsTsemUp(&g_miSysGlobalDevListSemlock);
    return pstOutputPort;
}

MI_SYS_ModDev_t *_MI_SYS_IMPL_GetModDevInfoById(MI_ModuleId_e eModId, MI_U32 u32DevId)
{
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pListCurDev;
    MI_SYS_ModDev_t *pstModDev = NULL;

    CamOsTsemDown(&g_miSysGlobalDevListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
    {
        pListCurDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        if (pListCurDev)
        {
            MI_SYS_BUG_ON(2411, pListCurDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
            if (pListCurDev->eModuleId == eModId && pListCurDev->u32DevId == u32DevId)
            {
                pstModDev = pListCurDev;
                break;
            }
        }
    }
    CamOsTsemUp(&g_miSysGlobalDevListSemlock);
    return pstModDev;
}

MI_SYS_DevChn_t *MI_SYS_IMPL_GetDevChnInfo(MI_VIRTx2 v2BufInfo)
{
    MI_SYS_DevChn_t *pstDevChnInfo = NULL;

    if (v2BufInfo)
    {
        MI_SYS_BufFieldInfo_t stBufFieldInfo = *(MI_SYS_BufFieldInfo_t *)&v2BufInfo;

        MI_SYS_BUG_ON(2429, stBufFieldInfo.mMagicNum != __MI_SYS_BUFFIELD_MAGIC_NUM__);
        if (stBufFieldInfo.bChnBuf)
        {
            MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)stBufFieldInfo.mModDev;
            MI_U32 u32ChnId = stBufFieldInfo.mChnId;

            if (pstModDev && u32ChnId < pstModDev->u32DevChnNum)
                pstDevChnInfo = &pstModDev->astDevChn[u32ChnId];
        }
    }
    return pstDevChnInfo;
}

inline MI_SYS_Buf_Ref_t *_MI_SYS_IMPL_UserGetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_Buf_Ref_t *pstRetBufRef;

    MI_SYS_BUG_ON(2452, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    if (!_MI_SYS_IMPL_IsOutputPortEnabled(pstOutputPort))
        return NULL;
    pstBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stUsrGetFifoBufQueue);
    if (!pstBufRef)
        return NULL;
    pstRetBufRef = MI_SYS_Buf_DupBufref(pstBufRef, _MI_SYS_IMPL_OutputUsrBufOnBufRefRelFunc, pstOutputPort,
                                        pstOutputPort->pstChnPass->pstDevChn->u32ChannelId);
    if (pstRetBufRef)
        CamOsAtomicIncReturn(&pstOutputPort->usrLockedBufCnt);
    MI_SYS_Buf_ReleaseBufref(pstBufRef);
    return pstRetBufRef;
}

MI_S32 _MI_SYS_IMPL_MemCacheCreate(void)
{
    CamOsMemCacheCreate(&g_miSysBufrefCachep, "g_miSysBufrefCachep", sizeof(MI_SYS_Buf_Ref_t), 1);
    CamOsMemCacheCreate(&g_miSysInputtaskinfoCachep, "mi_sys_internal_inputtaskinfo_cachep", sizeof(mi_sys_InternalChnInputTaskInfo_t), 1);
    CamOsMemCacheCreate(&g_miSysOutputtaskinfoCachep, "mi_sys_internal_inputtaskinfo_cachep", sizeof(mi_sys_InternalChnOutputTaskInfo_t), 1);
    CamOsMemCacheCreate(&g_miSysMmaAllocationCachep, "g_miSysMmaAllocationCachep", sizeof(MI_SYS_Mma_BufAllocation_t), 1);
    CamOsMemCacheCreate(&g_miSysChunkCachep, "g_miSysChunkCachep", 0x48, 1);
    CamOsMemCacheCreate(&g_miSysCustAllocationCachep, "mi_sys_cust_allocation_cachep", sizeof(MI_SYS_Adaptor_BufAllocation_t), 1);
    CamOsMemCacheCreate(&g_miSysMetaAllocationCachep, "mi_sys_meta_buf_allocation_cachep", 0x248, 1);
    CamOsMemCacheCreate(&g_miSysBufhandledataCachep, "mi_sys_bufhandle_cachep", sizeof(MI_SYS_BufHandleIdrData_t), 1);
    CamOsMemCacheCreate(&g_miSysRingpoolRecordCachep, "mi_sys_ringpool_record_cachep", 0x60, 1);
    return MI_SUCCESS;
}

MI_S32 _MI_SYS_IMPL_MemCacheDestroy(void)
{
    CamOsMemCacheDestroy(&g_miSysBufrefCachep);
    CamOsMemCacheDestroy(&g_miSysInputtaskinfoCachep);
    CamOsMemCacheDestroy(&g_miSysOutputtaskinfoCachep);
    CamOsMemCacheDestroy(&g_miSysMmaAllocationCachep);
    CamOsMemCacheDestroy(&g_miSysChunkCachep);
    CamOsMemCacheDestroy(&g_miSysCustAllocationCachep);
    CamOsMemCacheDestroy(&g_miSysMetaAllocationCachep);
    CamOsMemCacheDestroy(&g_miSysBufhandledataCachep);
    CamOsMemCacheDestroy(&g_miSysRingpoolRecordCachep);
    return MI_SUCCESS;
}

static inline MI_S32 CreateIMIHeap(void)
{
    MI_SYS_Mma_Allocator_t *pmmaAllocator;

    pmmaAllocator = MI_SYS_Mma_AllocatorCreate("imi_mma_heap", 0x20000000, 0x3a800);
    if (pmmaAllocator)
    {
        CamOsTsemDown(&g_mmaListSemlock);
        CAM_OS_LIST_ADD_TAIL(&pmmaAllocator->list, &g_mmaHeapList);
        CamOsTsemUp(&g_mmaListSemlock);
        CamOsPrintf("mi_sys_mma_allocator_create success, heap_base_addr=%llx length=%lx \n", pmmaAllocator->heap_base_cpu_bus_addr, pmmaAllocator->length);
    }
    else
    {
        DBG_ERR(2555, "mi_sys_mma_allocator_create fail \n");
        return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_MmaHeapInit(void)
{
    int j, k;
    MI_SYS_Mma_Allocator_t *pmma_allocator;

    for (j = 0; j < mstar_driver_boot_mma_buffer_num; j++)
    {
        if (mma_config[j].size == 0)
            continue;
        for (k = 0; k < strlen(mma_config[j].name); k++)
            printk(KERN_NOTICE "%c", mma_config[j].name[k]);
        printk(KERN_NOTICE "    miu=%d,sz=%lx  reserved_start=%lx\n", mma_config[j].miu, mma_config[j].size, (unsigned long)mma_config[j].reserved_start);
        if (mma_config[j].reserved_start == INVALID_PHY_ADDR)
        {
            CamOsPrintf("fail,error,reserved size is not 0,but reserved_start is INVALID_PHY_ADDR,may memblock_find_in_range fail\n");
            MI_SYS_BUG(2608);
        }
        MI_SYS_BUG_ON(2612, mma_config[j].reserved_start % PAGE_SIZE);
        pmma_allocator = MI_SYS_Mma_AllocatorCreate(mma_config[j].name, mma_config[j].reserved_start, mma_config[j].size);
        if (pmma_allocator)
        {
            CamOsTsemDown(&g_mmaListSemlock);
            CAM_OS_LIST_ADD_TAIL(&pmma_allocator->list, &g_mmaHeapList);
            CamOsTsemUp(&g_mmaListSemlock);
            if (gstMiSysModParam.g_bEnableMiuProtect)
                MI_SYS_BUG_ON(2640, MI_SYS_Mprotect_DeleteKRange(pmma_allocator->heap_base_cpu_bus_addr, pmma_allocator->length));
            if (pmma_allocator->bEnableMmu)
            {
                int miuBlockId = MI_SYS_Mprotect_GetIdleBlockIndx(0, false);

                pmma_allocator->pstMmaMmuInfo->miu_block_id = miuBlockId;
                MI_SYS_Mprotect_SetAccessFromVpaOnly(miuBlockId, pmma_allocator->heap_base_cpu_bus_addr,
                                                     pmma_allocator->heap_base_cpu_bus_addr + pmma_allocator->length, 1);
            }
            printk(KERN_NOTICE "mi_sys_mma_allocator_create success, heap_base_addr=%llx length=%lx \n", pmma_allocator->heap_base_cpu_bus_addr,
                   pmma_allocator->length);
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

static MI_S32 _MI_SYS_IMPL_SuitHeapBaseAddrForDevice(MI_U64 u64AddrRange, MI_PHY *pphyBaseAddr)
{
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;
    MI_SYS_Mma_Allocator_t *pstBestSuitAllocator = NULL;
    struct CamOsListHead_t *pos, *q;

    if (!pphyBaseAddr)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        if (pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ || CAM_OS_LIST_EMPTY(&pstMmaAllocator->list))
        {
            DBG_ERR(2685, "pstMmaAllocator Invalid \n");
            CamOsTsemUp(&g_mmaListSemlock);
            return MI_ERR_SYS_UNEXIST;
        }
        if (!strncmp("imi_mma_heap", pstMmaAllocator->heap_name, strlen(pstMmaAllocator->heap_name))
            || !strncmp("mma_heap_codec", pstMmaAllocator->heap_name, strlen(pstMmaAllocator->heap_name))
            || !strncmp("mma_heap_ipu", pstMmaAllocator->heap_name, strlen(pstMmaAllocator->heap_name))
            || !strncmp("mma_heap_dsp", pstMmaAllocator->heap_name, 12))
            continue;
        if (!pstBestSuitAllocator)
        {
            pstBestSuitAllocator = pstMmaAllocator;
            continue;
        }
        if (pstMmaAllocator->length == u64AddrRange)
        {
            pstBestSuitAllocator = pstMmaAllocator;
            break;
        }
        if (u64AddrRange > pstBestSuitAllocator->length)
        {
            if (u64AddrRange > pstMmaAllocator->length)
            {
                if (pstMmaAllocator->length > pstBestSuitAllocator->length)
                    pstBestSuitAllocator = pstMmaAllocator;
            }
            else if (u64AddrRange < pstMmaAllocator->length)
            {
                pstBestSuitAllocator = pstMmaAllocator;
            }
        }
        else if (u64AddrRange < pstBestSuitAllocator->length && u64AddrRange < pstMmaAllocator->length
                 && pstMmaAllocator->length < pstBestSuitAllocator->length)
        {
            pstBestSuitAllocator = pstMmaAllocator;
        }
    }
    CamOsTsemUp(&g_mmaListSemlock);
    if (!pstBestSuitAllocator)
    {
        DBG_ERR(2728, "can not find pstBestSuitAllocator!!! \n");
        return MI_ERR_SYS_UNEXIST;
    }
    if (pstBestSuitAllocator->bEnableMmu)
        *pphyBaseAddr = pstBestSuitAllocator->mmu_start_addr;
    else
        *pphyBaseAddr = mi_sys_Cpu2Miu_BusAddr(pstBestSuitAllocator->heap_base_cpu_bus_addr);
    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_MmaHeapExit(void)
{
    int ret;
    MI_SYS_Mma_Allocator_t *pst_mma_allocator;
    struct CamOsListHead_t *pos, *q;

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(2755, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        MI_SYS_BUG_ON(2756, CAM_OS_LIST_EMPTY(&pst_mma_allocator->list));
        if (strncmp("imi_mma_heap", pst_mma_allocator->heap_name, strlen(pst_mma_allocator->heap_name)))
        {
            ret = MI_SYS_Mprotect_AddKRange(pst_mma_allocator->heap_base_cpu_bus_addr, pst_mma_allocator->length);
            MI_SYS_BUG_ON(2760, ret);
            if (pst_mma_allocator->bEnableMmu)
                MI_SYS_Mprotect_SetAccessFromVpaOnly(pst_mma_allocator->pstMmaMmuInfo->miu_block_id, pst_mma_allocator->heap_base_cpu_bus_addr,
                                                     pst_mma_allocator->heap_base_cpu_bus_addr + pst_mma_allocator->length, 0);
        }
        ret = MI_SYS_Mma_AllocatorDestory(pst_mma_allocator);
        MI_SYS_BUG_ON(2769, ret);
    }
    CamOsTsemUp(&g_mmaListSemlock);
    g_mmuMmaEnable = FALSE;
    return MI_SUCCESS;
}

MI_SYS_Buf_Ref_t *_MI_SYS_IMPL_UserGetInputPortBuf(MI_SYS_InputPort_t *pstInputPort, MI_SYS_BufConf_t *pstBufConfig, MI_S32 s32TimeOutMs)
{
    MI_SYS_BufferAllocation_t *pBufAllocation;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtraConf;

    memset(&stFrameBufExtraConf, 0, sizeof(stFrameBufExtraConf));
    DBG_ENTER(2789, "");
    MI_SYS_BUG_ON(2791, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!_MI_SYS_IMPL_IsInputPortEnabled(pstInputPort))
    {
        DBG_WRN(2794, "Input port(%d , %d , %d) is diabled\n", pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                pstInputPort->pstChnPass->pstDevChn->u32ChannelId, pstInputPort->u32PortId);
        return NULL;
    }
    if (s32TimeOutMs < 0)
        s32TimeOutMs = 20;
    CamOsConditionTimedWait(&pstInputPort->inputBufCntWaitqueue,
                            CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt) + CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt) < 4,
                            s32TimeOutMs);
    if (CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt) + CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt) >= 4)
        return NULL;

    stFrameBufExtraConf.u16BufHAlignment = pstInputPort->stInputBufExtraConf.u16BufHAlignment;
    stFrameBufExtraConf.u16BufVAlignment = pstInputPort->stInputBufExtraConf.u16BufVAlignment;
    stFrameBufExtraConf.u16BufChromaAlignment = pstInputPort->stInputBufExtraConf.u16BufChromaAlignment;
    stFrameBufExtraConf.u16BufCompressAlignment = pstInputPort->stInputBufExtraConf.u16BufCompressAlignment;
    stFrameBufExtraConf.u16BufExtraSize = pstInputPort->stInputBufExtraConf.u16BufExtraSize;
    stFrameBufExtraConf.bClearPadding = pstInputPort->stInputBufExtraConf.bClearPadding;
    _mi_sys_setBufClearFlag(&stFrameBufExtraConf, pstInputPort->bClearWholeBuf);

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META)
    {
        mi_sys_Allocator_t *pstMetaAllocator = MI_SYS_Buf_GetGlobalMetaAllocator();

        if (!pstMetaAllocator
            || !(pBufAllocation = pstMetaAllocator->ops->alloc(pstMetaAllocator, "sys-meta", pstBufConfig, &stFrameBufExtraConf, NULL)))
        {
            DBG_ERR(2841, "Get Meta Data Buffer Faild\n");
            return NULL;
        }
        pstBufRef = MI_SYS_Buf_CreateBufref(pBufAllocation, pstBufConfig, _MI_SYS_IMPL_UserPutInputPortBufRefCB, pstInputPort,
                                            pstInputPort->pstChnPass->pstDevChn->u32ChannelId);
        if (!pstBufRef)
        {
            pBufAllocation->ops.OnRelease(pBufAllocation);
            return NULL;
        }
    }
    else if (pstInputPort->pstCusBufAllocator)
    {
        pBufAllocation = pstInputPort->pstCusBufAllocator->ops->alloc(pstInputPort->pstCusBufAllocator, (char *)pstInputPort->u8PortBufName, pstBufConfig,
                                                                      &stFrameBufExtraConf, NULL);
        if (!pBufAllocation)
            return NULL;
        pstBufRef = MI_SYS_Buf_CreateBufref(pBufAllocation, pstBufConfig, _MI_SYS_IMPL_UserPutInputPortBufRefCB, pstInputPort,
                                            pstInputPort->pstChnPass->pstDevChn->u32ChannelId);
        if (!pstBufRef)
        {
            pBufAllocation->ops.OnRelease(pBufAllocation);
            return NULL;
        }
    }
    else
    {
        pstBufRef = MI_SYS_Pass_AllocBufDefaultPolicy(pstInputPort->pstChnPass->pstDevChn, pstBufConfig, &stFrameBufExtraConf,
                                                      _MI_SYS_IMPL_UserPutInputPortBufRefCB, pstInputPort, pstInputPort->u8PortBufName);
        if (!pstBufRef)
            return NULL;
    }
    MI_SYS_BUG_ON(2885, pstBufRef->onRelCB != _MI_SYS_IMPL_UserPutInputPortBufRefCB);
    CamOsAtomicIncReturn(&pstInputPort->usrLockedInjectBufCnt);
    return pstBufRef;
}

static inline char *parese_Cmdline(char *str)
{
    struct file *filp;
    int ret;
    unsigned int n = 0;
    mm_segment_t fs;
    char *pCmdline;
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
    ret = kernel_read(filp, cmdline, sizeof(cmdline) - 1, &filp->f_pos);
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
    struct file *filp;
    MI_S32 ret;
    mm_segment_t fs;
    unsigned char uclength = 0;
    char *dString[16];
    char *ps8After = NULL;
    char *pMiuProtect = NULL;
    char *pBuf = NULL;
    char strPathDef[sizeof(gstMiSysModParam.default_config_path) + sizeof("miuprotect.txt")] = "";

    pMiuProtect = CamOsMemAlloc(100);
    if (pMiuProtect == NULL)
    {
        DBG_ERR(2990, "parse_miuprotect_file malloc failed!\n");
        return MI_ERR_SYS_FAILED;
    }
    memset(pMiuProtect, 0, 100);
    pBuf = pMiuProtect;
    if (strcmp(gstMiSysModParam.default_config_path, "ABABABABABABABABABAB") == 0)
        memcpy(strPathDef, "/config/", 8);
    else
        strcpy(strPathDef, gstMiSysModParam.default_config_path);
    strcat(strPathDef, "miuprotect.txt");
    filp = filp_open(strPathDef, O_RDONLY, 0644);
    if (IS_ERR_OR_NULL(filp))
        goto exit;
    fs = get_fs();
    set_fs(KERNEL_DS);
    filp->f_op->llseek(filp, 0, SEEK_SET);
    ret = kernel_read(filp, pMiuProtect, 99, &filp->f_pos);
    filp_close(filp, NULL);
    set_fs(fs);
    if (ret <= 0)
    {
        DBG_ERR(3019, "read miuprotect.txt failed!\n");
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
    CamOsMemRelease(pBuf);
    return MI_SUCCESS;

exit:
    CamOsMemRelease(pBuf);
    return MI_ERR_SYS_FAILED;
}

static inline void _MI_SYS_IMPL_CheckLXMEMLen(void)
{
    char *str;
    MI_U64 lxMem;
    CamOsDramInfo_t ptInfo;

    memset(&ptInfo, 0, sizeof(ptInfo));
    str = parese_Cmdline("LX_MEM");
    if (str == NULL || (lxMem = CamOsStrtoull(str, NULL, 0)) == 0)
    {
        CamOsPrintf("\x1b[0;36m LX MEM length is not set in cmdline...\n");
        return;
    }
    if (CamOsDramInfo(&ptInfo) == CAM_OS_OK)
    {
        if (lxMem > ptInfo.nBytes)
            DBG_ERR(3073, "LX setting(0x%llx) is larger than dram size(0x%llx).\n", lxMem, ptInfo.nBytes);
    }
    else
    {
        DBG_WRN(3078, "cannot get dram info.\n");
    }
}

void MI_SYS_IMPL_Suspend(void)
{
}

MI_S32 MI_SYS_IMPL_Resume(void)
{
    if (!MDrv_MIU_Init())
    {
        DBG_ERR(3099, "MDrv_MIU_Init FAIL \n");
        return MI_ERR_SYS_FAILED;
    }
    MI_SYS_Mprotect_ResumeMiuProtect();

    if (MI_SYS_Mma_IsEnableMMU())
    {
        MI_SYS_Mma_Allocator_t *pst_mma_allocator;
        struct CamOsListHead_t *pos, *q;
        MI_BOOL bEnable = FALSE;
        unsigned short nRegion, nReplaceRegion;
        MI_U16 u16PageMode;

        CamOsTsemDown(&g_mmaListSemlock);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
        {
            pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
            if (pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ || CAM_OS_LIST_EMPTY(&pst_mma_allocator->list))
            {
                DBG_ERR(3119, "pst_mma_allocator Invalid \n");
                goto exit_fail;
            }
            u16PageMode = MI_SYS_Mma_ConfigPageMode(pst_mma_allocator->length, gstMiSysModParam.entrySize, MI_SYS_Mma_MmapTotalSize());
            nReplaceRegion = ((unsigned long)mi_sys_Cpu2Miu_BusAddr(pst_mma_allocator->heap_base_cpu_bus_addr) >> (u16PageMode + 27)) & (0x1f >> u16PageMode);
            nRegion = (0x40000000 >> (u16PageMode + 27)) & (0x1f >> u16PageMode);
            if (nReplaceRegion < nRegion
                && (unsigned long)mi_sys_Cpu2Miu_BusAddr(pst_mma_allocator->heap_base_cpu_bus_addr) + pst_mma_allocator->length
                       <= (unsigned long)((nReplaceRegion + 1) * (0x8000 << u16PageMode)) << PAGE_SHIFT)
                bEnable = TRUE;
            if (strncmp("mma_heap_name", pst_mma_allocator->heap_name, strlen("mma_heap_name")))
            {
                bEnable = FALSE;
                continue;
            }
            if (bEnable && g_mmuMmaEnable)
            {
                unsigned int i;

                MDrv_MMU_Reset();
                MDrv_MMU_SetPageSize(u16PageMode);
                if (MDrv_MMU_SetRegion(nRegion, nReplaceRegion) && MDrv_MMU_SetRegion(nReplaceRegion, nReplaceRegion))
                {
                    DBG_ERR(3151, "MDrv_MMU_SetRegion error\n");
                    goto exit_fail;
                }
                MDrv_MMU_CallbackFunc(MI_SYS_Mma_MmuCallback);
                MDrv_MMU_Enable(1);
                for (i = 0; i < g_mmu_entry_real_num; i++)
                {
                    if (CamOsAtomicRead(&pst_mma_allocator->pstMmaMmuInfo->pstmmu_va_entry_refcnt[i]))
                    {
                        MI_SYS_Mma_MmuPaSlice_t *pstMMUPASlice = pst_mma_allocator->pstMmaMmuInfo->ppstmmu_va2pa_map[i];

                        if (pstMMUPASlice < &pst_mma_allocator->pstMmaMmuInfo->pstmmu_pa_slices[0]
                            || pstMMUPASlice >= &pst_mma_allocator->pstMmaMmuInfo->pstmmu_pa_slices[g_mmu_entry_real_num])
                        {
                            DBG_ERR(3172, "pstMMUPASlice Invalid\n");
                            goto exit_fail;
                        }
                        MDrv_MMU_Map(i, (pstMMUPASlice->phy_addr >> (u16PageMode + 15)) & 0xfff);
                    }
                }
                break;
            }
        }
        CamOsTsemUp(&g_mmaListSemlock);
    }
    return MI_SUCCESS;

exit_fail:
    CamOsTsemUp(&g_mmaListSemlock);
    return MI_ERR_SYS_FAILED;
}

MI_S32 MI_SYS_IMPL_Init(void)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_Version_t miVersion;

    DBG_ENTER(3195, "");
    MI_SYS_ModParam_Init();
    mi_sys_RecodeTimeStamp(3197, "MI_SYS_IMPL_Init");
    if (gstMiSysModParam.g_memAllocAlignSize < 64)
        gstMiSysModParam.g_memAllocAlignSize = 64;
    if (g_sysInitCount == 0)
    {
        CamOsTsemInit(&g_miSysGlobalSysInit, 1);
        CamOsTsemInit(&g_miSysGlobalDevLastCmdqLock, 1);
        CamOsTsemInit(&g_miSysUserMapHashSemphore, 1);
        CamOsTsemInit(&g_mmaListSemlock, 1);
        CamOsTsemInit(&g_miSysMmaHeapPhyHashSemalock, 1);
        CamOsTsemInit(&g_miSysGlobalDevListSemlock, 1);
        CamOsTsemInit(&g_miSysGlobalSramInfo, 1);
        CamOsMutexInit(&g_miSysBufHandleIdrMutex);
        CamOsIdrInitEx(&g_miSysBufHandleIdr, MI_SYS_OUTPUT_HANDLE_END + 1);
        CamOsTsemInit(&g_miHwTimerTsem, 1);
        CamOsConditionInit(&g_miSysSramWaitCond);
    }

    CamOsTsemDown(&g_miSysGlobalSysInit);
    if (g_sysInitCount == 0)
    {
        int j;

        CamOsSpinInit(&g_miHwTimerSpinlock);
        CAM_OS_INIT_LIST_HEAD(&g_miSysGlobalDevList);
        for (j = 0; j < E_MI_MODULE_ID_MAX; j++)
        {
            CAM_OS_INIT_LIST_HEAD(&g_miSysModulePriMmaHeapDevList[j]);
            CamOsMutexInit(&g_miSysModulePriMmaHeapDevListMute[j]);
            CAM_OS_INIT_LIST_HEAD(&g_miSysModuleOutputPriMmaHeapDevList[j]);
            CamOsMutexInit(&g_miSysModuleOutputPriMmaHeapDevListMute[j]);
        }
        CAM_OS_INIT_LIST_HEAD(&g_miSysUserGetbufInfoList);
        CamOsMutexInit(&g_miSysUserGetbufInfoListMute);
        CAM_OS_INIT_LIST_HEAD(&g_miSysDirectBufInfoList);
        CamOsMutexInit(&g_miSysDirectBufInfoListMute);
        _MI_SYS_IMPL_MemCacheCreate();
        if (!MDrv_MIU_Init())
        {
            DBG_EXIT_ERR(3251, "MDrv_MIU_Init FAIL \n");
            ret = MI_ERR_SYS_FAILED;
            goto exit;
        }
        MI_SYS_Proc_DrvInit();
        if (parse_miuprotect_file() == MI_SUCCESS)
        {
            gp_kernelProtectClientId = miuProtectSetValue;
            g_kprotectEnabled = 0;
        }
        else
        {
            gp_kernelProtectClientId = MDrv_MIU_GetDefaultClientID_KernelProtect();
            g_kprotectEnabled = 1;
        }
        if (gstMiSysModParam.g_bEnableMiuProtect)
            MI_SYS_Mprotect_InitGlobMiuKranges();
        _MI_SYS_IMPL_CheckLXMEMLen();
        ret = _MI_SYS_IMPL_MmaHeapInit();
        if (ret != MI_SUCCESS)
        {
            DBG_EXIT_ERR(3306, "mma heap init fail\n");
            goto exit;
        }
        MI_SYS_Cmdq_InitMmapInfo();
        MI_SYS_Proc_DebugRegister();
        MI_SYS_IMPL_GetVersion(&miVersion);
        printk(KERN_NOTICE "%s\n", miVersion.u8Version);
    }
    g_sysInitCount++;
    mi_sys_RecodeTimeStamp(3320, "MI_SYS_IMPL_Init end");
    DBG_EXIT_OK(3322, "");

exit:
    CamOsTsemUp(&g_miSysGlobalSysInit);
    return ret;
}

MI_S32 MI_SYS_IMPL_Exit(void)
{
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(3332, "");
    CamOsTsemDown(&g_miSysGlobalSysInit);
    if (g_sysInitCount == 1)
    {
        int j;

        ret = MI_SYS_IMPL_CheckExitReady();
        if (ret != MI_SUCCESS)
        {
            DBG_EXIT_ERR(3341, "MI_SYS_IMPL_CheckExitReady fail\n");
            goto exit;
        }
        MI_SYS_Buf_DestroyGlobalMetaAllocator();
        MI_SYS_Proc_DebugUnRegister();
        MI_SYS_Cmdq_ExitMmapInfo();
        _MI_SYS_IMPL_MmaHeapExit();
        MI_SYS_Mprotect_ExitGlobMiuKranges();
        MI_SYS_Proc_DrvExit();
        _MI_SYS_IMPL_MemCacheDestroy();
        for (j = 0; j < E_MI_MODULE_ID_MAX; j++)
        {
            CamOsMutexDestroy(&g_miSysModulePriMmaHeapDevListMute[j]);
            CamOsMutexDestroy(&g_miSysModuleOutputPriMmaHeapDevListMute[j]);
        }
        CamOsSpinDeinit(&g_miHwTimerSpinlock);
        CamOsIdrDestroy(&g_miSysBufHandleIdr);
        CamOsMutexDestroy(&g_miSysBufHandleIdrMutex);
        CamOsTsemDeinit(&g_miSysGlobalDevLastCmdqLock);
        CamOsTsemDeinit(&g_miSysUserMapHashSemphore);
        CamOsTsemDeinit(&g_mmaListSemlock);
        CamOsTsemDeinit(&g_miSysMmaHeapPhyHashSemalock);
        CamOsTsemDeinit(&g_miSysGlobalDevListSemlock);
        CamOsTsemDeinit(&g_miSysGlobalSramInfo);
        CamOsMutexDestroy(&g_miSysUserGetbufInfoListMute);
        CamOsMutexDestroy(&g_miSysDirectBufInfoListMute);
        if (gp_miSysPstDirectBufAllocator)
        {
            gp_miSysPstDirectBufAllocator->ops->OnUnref(gp_miSysPstDirectBufAllocator);
            gp_miSysPstDirectBufAllocator = NULL;
        }
    }
    if (g_sysInitCount > 0)
        g_sysInitCount--;
    DBG_EXIT_OK(3395, "");

exit:
    CamOsTsemUp(&g_miSysGlobalSysInit);
    if (g_sysInitCount == 0)
        CamOsTsemDeinit(&g_miSysGlobalSysInit);
    return ret;
}

inline MI_S32 MI_SYS_IMPL_CheckExitReady(void)
{
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pstModDev = NULL;
    int i;
    int miDevNum = 0;

    for (i = 0; i < 100; i++)
    {
        if (CAM_OS_LIST_EMPTY(&g_miSysGlobalDevList))
            return MI_SUCCESS;
        CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
        {
            pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
            miDevNum++;
        }
        if (miDevNum == 1 && pstModDev->eModuleId == E_MI_MODULE_ID_SYS)
        {
            g_ptsBase = 0;
            g_ptsBaseMonoUs = 0;
            return MI_SUCCESS;
        }
        CamOsMsSleep(100);
    }
    DBG_ERR(3441, "--------------FAIL:MI_SYS_IMPL_ExitSYS TimeOut!!!---------------\n");
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        DBG_ERR(3445, "pstModDev:%d not exit!\n", pstModDev->eModuleId);
    }
    return MI_ERR_SYS_BUSY;
}

MI_S32 MI_SYS_IMPL_BindChnPortWithParam(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_BindParam_t *pstBindParam)
{
    MI_S32 ret;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(3460, "");
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
    if (!pstInputPort || !pstBindParam)
    {
        DBG_EXIT_ERR(3467, "InputPort(%d %d %d %d) pstBindParam(%p)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId,
                     pstDstChnPort->u32PortId, pstBindParam);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstSrcChnPort, TRUE);
    if (!pstOutputPort)
    {
        DBG_EXIT_ERR(3482, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    ret = _MI_SYS_IMPL_BindChannelPort(pstInputPort, pstOutputPort, pstBindParam, FALSE);
    if (ret != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3490, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId,
                     pstDstChnPort->u32PortId, pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
        return ret;
    }
    DBG_EXIT_OK(3494, "");
    return ret;
}

MI_S32 MI_SYS_IMPL_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_BindType_e eBindType, MI_U32 u32BindParam)
{
    MI_SYS_BindParam_t stBindParam;

    memset(&stBindParam, 0, sizeof(stBindParam));
    stBindParam.eBindType = eBindType;
    return MI_SYS_IMPL_BindChnPortWithParam(pstSrcChnPort, pstDstChnPort, &stBindParam);
}

MI_S32 MI_SYS_IMPL_UserSetChnOutPortBufExtConf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(3515, "");
    if (!pstChnPort || !pstBufExtraConf)
    {
        DBG_EXIT_ERR(3519, "ILLEGAL_PARAM: pstBufExtraConf: %px\n", pstBufExtraConf);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(3527, "ILLEGAL_PARAM: unkown pstChnPort\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if ((pstBufExtraConf->u16BufHAlignment & 0xf) || pstBufExtraConf->u16BufHAlignment > 256)
        DBG_WRN(3533, "user set u16BufHAlignment:%d need 16 alignment and be less than 256\n", pstBufExtraConf->u16BufHAlignment);
    _mi_sys_InitBufExtraConf(&pstOutputPort->stUserOutPutBufExtraRequirements);
    _MI_SYS_IMPL_MergeBufExtraRequirement(&pstOutputPort->stUserOutPutBufExtraRequirements, pstBufExtraConf);
    DBG_EXIT_OK(3538, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetChnOutputPortUserFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(3548, "");
    if (!pstChnPort || !pstFrcAttr)
    {
        DBG_EXIT_ERR(3553, "ILLEGAL_PARAM: pstChnPort %px pstFrcAttr %px\n", pstChnPort, pstFrcAttr);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(3561, "ILLEGAL_PARAM: unkown pstChnPort(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                     pstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!pstOutputPort->pstUserPort)
    {
        pstOutputPort->pstUserPort = CamOsMemAlloc(sizeof(MI_SYS_InputPort_t));
        if (!pstOutputPort->pstUserPort)
        {
            DBG_EXIT_ERR(3590, "alloc pstUserPort fail!! \n");
            return MI_ERR_SYS_SYS_NOTREADY;
        }
        _MI_SYS_IMPL_InitUserPort(pstOutputPort->pstUserPort, pstOutputPort);
    }
    MI_SYS_Frc_ResetInputPort(pstOutputPort->pstUserPort);
    MI_SYS_Frc_SetFrcAttr(pstOutputPort->pstUserPort, pstFrcAttr);
    DBG_EXIT_OK(3596, "InputPort(%d %d %d %d) pstFrcAttr(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                pstChnPort->u32PortId, pstFrcAttr->eStrategy, pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr)
{
    MI_S32 ret;
    MI_SYS_InputPort_t *pstInputPort;

    DBG_ENTER(3611, "");
    if (!pstChnPort || !pstFrcAttr)
    {
        DBG_EXIT_ERR(3616, "ILLEGAL_PARAM: pstChnPort %px pstFrcAttr %px\n", pstChnPort, pstFrcAttr);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort);
    if (!pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(3625, "ILLEGAL_PARAM: unkown InputPort(%d %d %d %d) \n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                     pstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    ret = MI_SYS_Frc_GetFrcAttr(pstInputPort, pstFrcAttr);
    if (ret == MI_SUCCESS)
        DBG_EXIT_OK(3634, "InputPort(%d %d %d %d) pstFrcAttr(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                    pstChnPort->u32PortId, pstFrcAttr->eStrategy, pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    else
        DBG_EXIT_ERR(3642, "InputPort(%d %d %d %d) pstFrcAttr(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                     pstChnPort->u32PortId, pstFrcAttr->eStrategy, pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    return ret;
}

MI_S32 MI_SYS_IMPL_SetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr)
{
    MI_S32 ret;
    MI_SYS_InputPort_t *pstInputPort;

    DBG_ENTER(3658, "");
    if (!pstChnPort)
    {
        DBG_EXIT_ERR(3663, "ILLEGAL_PARAM: pstChnPort %px pstFrcAttr %px\n", pstChnPort, pstFrcAttr);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort);
    if (!pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__ || !pstFrcAttr)
    {
        DBG_EXIT_ERR(3672, "InputPort(%d %d %d %d) \n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId, pstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstInputPort->pstBindPeerOutputPort && pstFrcAttr->eType == E_MI_SYS_FRC_TYPE_USERINJECT)
    {
        DBG_WRN(3680, "InputPort(%d %d %d %d) has bind relationship, please unbind first!\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                pstChnPort->u32PortId);
        DBG_EXIT_ERR(3683, "MI_ERR_SYS_NOT_SUPPORT: Operation Forbiden!\n");
        return MI_ERR_SYS_NOT_SUPPORT;
    }
    ret = MI_SYS_Frc_SetFrcAttr(pstInputPort, pstFrcAttr);
    if (ret == MI_SUCCESS)
        DBG_EXIT_OK(3690, "InputPort(%d %d %d %d) pstFrcAttr(%d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                    pstChnPort->u32PortId, pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    else
        DBG_EXIT_ERR(3698, "InputPort(%d %d %d %d) pstFrcAttr(%d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                     pstChnPort->u32PortId, pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    return ret;
}

MI_S32 MI_SYS_IMPL_BindAndEnableAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevPass_t *pstDevPassNext, *pstDevPassPrev;
    MI_S32 s32PassIdxPrev, s32PassIdxNext;
    MI_U32 u32InnerBindInputPortId, u32InnerBindOutputPortId;
    MI_SYS_BindParam_t stBindParam;
    MI_SYS_ChnPortFrcAttr_t stFrcAttr;

    memset(&stBindParam, 0, sizeof(stBindParam));
    memset(&stFrcAttr, 0, sizeof(stFrcAttr));
    MI_SYS_BUG_ON(3721, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(3722, !pstModDev->u32DevPassNum);

    for (s32PassIdxPrev = 0; s32PassIdxPrev < pstModDev->u32DevPassNum - 1; s32PassIdxPrev++)
    {
        pstDevPassPrev = &pstModDev->pstDevPasses[s32PassIdxPrev];
        MI_SYS_BUG_ON(3728, !pstDevPassPrev);
        MI_SYS_BUG_ON(3729, pstDevPassPrev->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
        if (pstDevPassPrev->stPassOpsInfo.CheckPassSkipMode
            && pstDevPassPrev->stPassOpsInfo.CheckPassSkipMode(pstModDev, u32ChnId, pstModDev->pUsrData) != E_MI_SYS_PASS_SKIP_NONE)
            continue;

        for (s32PassIdxNext = s32PassIdxPrev + 1; s32PassIdxNext < pstModDev->u32DevPassNum; s32PassIdxNext++)
        {
            pstDevPassNext = &pstModDev->pstDevPasses[s32PassIdxNext];
            MI_SYS_BUG_ON(3743, !pstDevPassNext);
            MI_SYS_BUG_ON(3744, pstDevPassNext->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
            if (pstDevPassNext->stPassOpsInfo.CheckPassSkipMode
                && pstDevPassNext->stPassOpsInfo.CheckPassSkipMode(pstModDev, u32ChnId, pstModDev->pUsrData) != E_MI_SYS_PASS_SKIP_NONE)
                continue;

            u32InnerBindInputPortId = 0;
            if (pstDevPassNext->stPassOpsInfo.OnGetCurPassInnerBindInputPortId)
            {
                u32InnerBindInputPortId = pstDevPassNext->stPassOpsInfo.OnGetCurPassInnerBindInputPortId(pstModDev, u32ChnId, s32PassIdxNext,
                                                                                                          s32PassIdxPrev, pstModDev->pUsrData);
                if (u32InnerBindInputPortId == 0xFFFF)
                    continue;
                MI_SYS_BUG_ON(3762, u32InnerBindInputPortId >= pstDevPassNext->u32InputPortNum);
            }

            if (pstDevPassPrev->stPassOpsInfo.OnGetCurPassInnerBindOutputPortId)
            {
                u32InnerBindOutputPortId = pstDevPassPrev->stPassOpsInfo.OnGetCurPassInnerBindOutputPortId(pstModDev, u32ChnId, s32PassIdxPrev,
                                                                                                            s32PassIdxNext, pstModDev->pUsrData);
                if (u32InnerBindOutputPortId == 0xFFFF)
                    continue;
                MI_SYS_BUG_ON(3777, u32InnerBindOutputPortId >= pstDevPassPrev->u32OutputPortNum);
            }
            else
            {
                u32InnerBindOutputPortId = pstDevPassPrev->u32OutputPortNum - 1;
            }

            pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[s32PassIdxNext].pstInputPorts[u32InnerBindInputPortId];
            pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[s32PassIdxPrev].pstOutputPorts[u32InnerBindOutputPortId];
            stBindParam.eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
            stFrcAttr.eType = E_MI_SYS_FRC_TYPE_PIPELINE;
            stFrcAttr.eStrategy = E_MI_SYS_FRC_STRATEGY_BY_RATIO;
            stFrcAttr.u32SrcFrameRate = 1;
            stFrcAttr.u32DstFrameRate = 1;
            ret |= MI_SYS_Frc_SetFrcAttr(pstInputPort, &stFrcAttr);
            ret |= _MI_SYS_IMPL_BindChannelPort(pstInputPort, pstOutputPort, &stBindParam, TRUE);
            MI_SYS_IMPL_EnableOutputPort(pstModDev, u32ChnId, s32PassIdxPrev, u32InnerBindOutputPortId);
            MI_SYS_IMPL_EnableInputPort(pstModDev, u32ChnId, s32PassIdxNext, u32InnerBindInputPortId);
        }
    }
    return ret;
}

inline MI_S32 MI_SYS_IMPL_UnBindAndDisableAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId)
{
    MI_S32 ret = MI_ERR_SYS_FAILED;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_InputPort_t *pstInputPort;
    MI_S32 s32PassIdx, s32PassNext;
    MI_SYS_ChnPass_t *pstPassNext;
    MI_SYS_OutputPort_t *pstBindPeerOutputPort;
    MI_U32 u32BindInputPortId;

    MI_SYS_BUG_ON(3815, u32ChnId >= pstModDev->u32DevChnNum);
    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    for (s32PassIdx = 0; s32PassIdx < pstModDev->u32DevPassNum - 1; s32PassIdx++)
    {
        for (s32PassNext = s32PassIdx + 1; s32PassNext < pstModDev->u32DevPassNum; s32PassNext++)
        {
            pstPassNext = &pstDevChn->astChnPass[s32PassNext];
            u32BindInputPortId = 0;
            if (pstPassNext->pstDevPass->stPassOpsInfo.OnGetCurPassInnerBindInputPortId)
            {
                u32BindInputPortId = pstPassNext->pstDevPass->stPassOpsInfo.OnGetCurPassInnerBindInputPortId(pstModDev, u32ChnId, s32PassNext, s32PassIdx,
                                                                                                             pstModDev->pUsrData);
                if (u32BindInputPortId == 0xFFFF)
                    continue;
                MI_SYS_BUG_ON(3832, u32BindInputPortId >= pstPassNext->pstDevPass->u32InputPortNum);
            }
            pstInputPort = &pstPassNext->pstInputPorts[u32BindInputPortId];
            pstBindPeerOutputPort = pstInputPort->pstBindPeerOutputPort;
            if (pstBindPeerOutputPort && pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev == pstModDev
                && pstBindPeerOutputPort->pstDevPass->s32PassId == s32PassIdx)
            {
                MI_SYS_IMPL_DisableOutputPort(pstModDev, u32ChnId, s32PassIdx, pstBindPeerOutputPort->u32PortId, FALSE, 0);
                MI_SYS_IMPL_DisableInputPort(pstModDev, u32ChnId, s32PassNext, u32BindInputPortId, FALSE, 0);
                ret = _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstBindPeerOutputPort);
            }
        }
    }
    return ret;
}

MI_S32 MI_SYS_IMPL_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 ret;

    DBG_ENTER(3860, "");
    if (!pstSrcChnPort && !pstDstChnPort)
    {
        DBG_WRN(3864, "PARAM pstSrcChnPort and pstDstChnPort are NULL!!!\n");
        return MI_SUCCESS;
    }
    if (!pstSrcChnPort)
    {
        pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
        if (!pstInputPort)
        {
            DBG_EXIT_ERR(3874, "InputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId);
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

        pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstSrcChnPort, TRUE);
        if (!pstOutputPort)
        {
            DBG_EXIT_ERR(3896, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        ret = MI_ERR_SYS_FAILED;
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstOutputPort->stBindPeerInputPortList)
        {
            pstInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
            ret = _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
            if (ret != MI_SUCCESS)
            {
                DBG_EXIT_ERR(3910, "OutputPort(%d %d %d %d) , ret = %x\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId,
                             pstSrcChnPort->u32PortId, ret);
                return ret;
            }
        }
        return ret;
    }

    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
    if (!pstInputPort)
    {
        DBG_EXIT_ERR(3923, "InputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstSrcChnPort, TRUE);
    if (!pstOutputPort)
    {
        DBG_EXIT_ERR(3931, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    ret = _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
    if (ret != MI_SUCCESS)
        DBG_EXIT_ERR(3939, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d) , ret = %x\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId,
                     pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId, pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId,
                     pstSrcChnPort->u32PortId, ret);
    DBG_EXIT_OK(3943, "");
    return ret;
}

MI_S32 MI_SYS_IMPL_EnsureOutportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U32 u32BkRefFifoDepth)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(3954, "");
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    if (u32BkRefFifoDepth > pstOutputPort->u32OutputPortBufCntQuota - 1)
    {
        DBG_EXIT_ERR(3961, "u32BkRefFifoDepth:%d ,u32OutputPortBufCntQuota:%d\n", u32BkRefFifoDepth, pstOutputPort->u32OutputPortBufCntQuota);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort->u32DrvBkRefFifoDepth = u32BkRefFifoDepth;
    while (pstOutputPort->u32DrvBkRefFifoDepth < pstOutputPort->stDrvBkRefFifoQueue.queue_buf_count)
    {
        MI_SYS_Buf_Ref_t *pstTmpBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stDrvBkRefFifoQueue);

        MI_SYS_BUG_ON(3972, !pstTmpBufRef);
        MI_SYS_Buf_ReleaseBufref(pstTmpBufRef);
    }
    DBG_EXIT_OK(3976, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_InjectBuf(MI_SYS_BUF_HANDLE handle, MI_SYS_ChnPort_t *pstChnInputPort)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_DevPass_t *pstDevPass;
    MI_S32 ret;

    DBG_ENTER(3989, "");
    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&g_miSysBufHandleIdr, handle);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(3995, "handle illegal %d\n", handle);
        CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
    {
        DBG_EXIT_ERR(4002, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);

    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnInputPort);
    if (!pstInputPort)
    {
        DBG_EXIT_ERR(4012, "InputPort(%d %d %d %d)\n", pstChnInputPort->eModId, pstChnInputPort->u32DevId, pstChnInputPort->u32ChnId,
                     pstChnInputPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->u32ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
        MI_SYS_Vma_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
    ret = MI_SYS_Pass_EnqueueBufToInputPort(NULL, pstHandleData->pstBufRef, pstInputPort, NULL, TRUE);

    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    CamOsIdrRemove(&g_miSysBufHandleIdr, handle);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_DEL(&pstHandleData->list);
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
    MI_SYS_Buf_ReleaseBufref(pstHandleData->pstBufRef);
    MI_SYS_POISON(4034, pstHandleData);
    CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstHandleData);
    if (ret != MI_SUCCESS)
        DBG_EXIT_ERR(4038, "AddBufrefIntoInputUsrInjectQueue Fail ret = %d\n", ret);
    pstDevPass = pstInputPort->pstDevPass;
    MI_SYS_BUG_ON(4042, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    DBG_EXIT_OK(4044, "");
    return ret;
}

MI_S32 MI_SYS_IMPL_GetVersion(MI_SYS_Version_t *pstVersion)
{
    DBG_ENTER(4052, "");
    memset(pstVersion->u8Version + sizeof(MI_SYS_VERSION_STRING) - 1, 0, sizeof(pstVersion->u8Version) - sizeof(MI_SYS_VERSION_STRING) + 1);
    memcpy(pstVersion->u8Version, MI_SYS_VERSION_STRING, sizeof(MI_SYS_VERSION_STRING));
    DBG_EXIT_OK(4058, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetCurPts(MI_U64 *pu64Pts)
{
    CamOsTimespec_t ts;
    MI_U64 u64CurrentBootUs;

    DBG_ENTER(4067, "");
    CamOsGetMonotonicTime(&ts);
    u64CurrentBootUs = ts.nSec * 1000000 + ts.nNanoSec / 1000;
    *pu64Pts = g_ptsBase + (u64CurrentBootUs - g_ptsBaseMonoUs);
    DBG_EXIT_OK(4073, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_MiPts2BootTimePts(MI_U64 u64MiPts, MI_U64 *pu64BootPts)
{
    DBG_ENTER(4079, "");
    if (!pu64BootPts)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    *pu64BootPts = u64MiPts - g_ptsBase + g_ptsBaseMonoUs;
    DBG_EXIT_OK(4088, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_InitPtsBase(MI_U64 u64PtsBase)
{
    CamOsTimespec_t ts;

    DBG_ENTER(4096, "");
    g_ptsBase = u64PtsBase;
    CamOsGetMonotonicTime(&ts);
    g_ptsBaseMonoUs = ts.nSec * 1000000 + ts.nNanoSec / 1000;
    DBG_EXIT_OK(4101, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SyncPts(MI_U64 u64Pts)
{
    CamOsTimespec_t ts;

    DBG_ENTER(4109, "");
    g_ptsBase = u64Pts;
    CamOsGetMonotonicTime(&ts);
    g_ptsBaseMonoUs = ts.nSec * 1000000 + ts.nNanoSec / 1000;
    DBG_EXIT_OK(4113, "");
    return MI_SUCCESS;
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
    mmap_write_lock(current->mm);
    vma = find_vma(current->mm, addr);
    if (!vma || addr < vma->vm_start)
    {
        mmap_write_unlock(current->mm);
        DBG_ERR(4150, "not find vma!!\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    ret = follow_pfn(vma, addr, &pfn);
    mmap_write_unlock(current->mm);
    if (ret)
    {
        DBG_WRN(4165, "follow_pfn return:%d!!\n", ret);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    *pPhyAddr = mi_sys_Cpu2Miu_BusAddr((addr & ~PAGE_MASK) + (pfn << PAGE_SHIFT));
    if (*pPhyAddr < 0x40000000 && MI_SYS_Mma_IsEnableMMU())
        *pPhyAddr = MI_SYS_Mma_Pa2Vpa(*pPhyAddr);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetReg(MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask)
{
    MI_PHY phyAddr;
    MI_U32 u32Size;
    MI_U32 u32RegAddrAlign;

    DBG_ENTER(4190, "");
    phyAddr = Chip_Get_RIU_Phys();
    u32Size = Chip_Get_RIU_Size();
    if (u32RegAddr < phyAddr || u32RegAddr >= phyAddr + u32Size)
    {
        DBG_ERR(4205, "RegAddr %lx is overstep, should between %llx and %llx\n", u32RegAddr, phyAddr, phyAddr + u32Size);
        return MI_ERR_SYS_FAILED;
    }
    u32RegAddrAlign = u32RegAddr & ~0x3;
    OUTREGMSK16(u32RegAddrAlign, u16Value, u16Mask);
    DBG_EXIT_OK(4208, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetReg(MI_U32 u32RegAddr, MI_U16 *pu16Value)
{
    MI_PHY phyAddr;
    MI_U32 u32Size;
    MI_U32 u32RegAddrAlign;

    DBG_ENTER(4224, "");
    phyAddr = Chip_Get_RIU_Phys();
    u32Size = Chip_Get_RIU_Size();
    if (u32RegAddr < phyAddr || u32RegAddr >= phyAddr + u32Size)
    {
        DBG_ERR(4239, "RegAddr %lx is overstep, should between %llx and %llx\n", u32RegAddr, phyAddr, phyAddr + u32Size);
        return MI_ERR_SYS_FAILED;
    }
    u32RegAddrAlign = u32RegAddr & ~0x3;
    *pu16Value = INREG16(u32RegAddrAlign);
    DBG_EXIT_OK(4242, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U8 *pu8MMAHeapName)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    char *duplicatedName;
    MI_S32 ret;

    DBG_ENTER(4257, "");
    duplicatedName = mi_strndup(pu8MMAHeapName, 64);
    if (!duplicatedName)
    {
        DBG_EXIT_ERR(4263, "\n");
        return MI_ERR_SYS_NOMEM;
    }
    CamOsTsemDown(&g_miSysGlobalDevListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(4271, !pstModDev);
        MI_SYS_BUG_ON(4272, pstModDev->u32DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(4273, pstModDev->u32DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(4276, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
        if (pstModDev->eModuleId == eModId && pstModDev->u32DevId == u32DevId)
        {
            if (pstModDev->bEnableMmu)
            {
                CamOsTsemUp(&g_miSysGlobalDevListSemlock);
                DBG_WRN(4304, "Mmu enable ,not support set mma heap! ModuleId:%d ChnId:%d\n", eModId, u32ChnId);
                ret = MI_ERR_SYS_NOT_SUPPORT;
                goto EXIT;
            }
            if (u32ChnId >= pstModDev->u32DevChnNum)
            {
                DBG_EXIT_ERR(4284, "ModuleId:%d ChnId:%d, DevChnNum:%d", eModId, u32ChnId, pstModDev->u32DevChnNum);
                CamOsTsemUp(&g_miSysGlobalDevListSemlock);
                ret = MI_ERR_SYS_ILLEGAL_PARAM;
                goto EXIT;
            }
            if (pstModDev->astDevChn[u32ChnId].pu8MMAHeapName)
                CamOsMemRelease(pstModDev->astDevChn[u32ChnId].pu8MMAHeapName);
            pstModDev->astDevChn[u32ChnId].pu8MMAHeapName = duplicatedName;
            DBG_EXIT_OK(4295, "");
            CamOsTsemUp(&g_miSysGlobalDevListSemlock);
            return MI_SUCCESS;
        }
    }
    CamOsTsemUp(&g_miSysGlobalDevListSemlock);
    DBG_EXIT_ERR(4311, "ModuleId:%d ChnId:%d", eModId, u32ChnId);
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

    DBG_ENTER(4327, "");
    CamOsTsemDown(&g_miSysGlobalDevListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(4335, !pstModDev);
        MI_SYS_BUG_ON(4336, pstModDev->u32DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(4337, pstModDev->u32DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(4340, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
        if (pstModDev->eModuleId == eModId && pstModDev->u32DevId == u32DevId)
        {
            if (u32ChnId >= pstModDev->u32DevChnNum)
            {
                DBG_EXIT_ERR(4347, "ModuleId:%d ChnId:%d, DevChnNum:%d", eModId, u32ChnId, pstModDev->u32DevChnNum);
                ret = MI_ERR_SYS_ILLEGAL_PARAM;
                goto EXIT;
            }
            pu8MMAHeapName = pstModDev->astDevChn[u32ChnId].pu8MMAHeapName;
            if (pu8MMAHeapName)
            {
                if (u32Length > 64)
                    u32Length = 64;
                strncpy(data, pu8MMAHeapName, u32Length);
                ((char *)data)[u32Length - 1] = '\0';
            }
            else
            {
                ((char *)data)[0] = '\0';
            }
            DBG_EXIT_OK(4360, "");
            ret = MI_SUCCESS;
            goto EXIT;
        }
    }
    DBG_EXIT_ERR(4367, "ModuleId:%d ChnId:%d\n", eModId, u32ChnId);
    ret = MI_ERR_SYS_FAILED;

EXIT:
    CamOsTsemUp(&g_miSysGlobalDevListSemlock);
    return ret;
}

inline MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetInputportPeer(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(4377, !pstInputPort);
    if (CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList))
    {
        MI_SYS_BUG_ON(4381, pstInputPort->pstBindPeerOutputPort);
        return NULL;
    }
    MI_SYS_BUG_ON(4385, !pstInputPort->pstBindPeerOutputPort);
    _MI_SYS_IMPL_CheckInputOutputBindCoherence(pstInputPort, pstInputPort->pstBindPeerOutputPort);
    return pstInputPort->pstBindPeerOutputPort;
}

MI_S32 MI_SYS_IMPL_GetBindbyDest(MI_SYS_ChnPort_t *pstChnInputPort, MI_SYS_ChnPort_t *pstChnOutputPort, MI_SYS_BindType_e *peBindType)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(4397, "");
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnInputPort);
    if (!pstInputPort || !(pstOutputPort = _MI_SYS_IMPL_GetInputportPeer(pstInputPort)))
        return MI_ERR_SYS_UNEXIST;
    pstChnOutputPort->eModId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
    pstChnOutputPort->u32DevId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId;
    pstChnOutputPort->u32ChnId = pstOutputPort->pstChnPass->pstDevChn->u32ChannelId;
    pstChnOutputPort->u32PortId = pstOutputPort->u32PortId;
    *peBindType = pstInputPort->eBindType;
    DBG_EXIT_OK(4420, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(4430, "");
    if (!pstChnPort || u32UserFrameDepth > u32BufQueueDepth)
    {
        DBG_EXIT_ERR(4435, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(4443, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (u32UserFrameDepth)
    {
        CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
        if (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
        {
            MI_SYS_InputPort_t *pstInputPort = CAM_OS_LIST_ENTRY(pstOutputPort->stBindPeerInputPortList.pNext, MI_SYS_InputPort_t, stBindRelationShipList);

            if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
            {
                CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
                DBG_WRN(4465, "eBindType = %d, Don't Set This OutputPort User Depth.\n", pstInputPort->eBindType);
                return MI_ERR_SYS_NOT_SUPPORT;
            }
        }
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    }
    pstOutputPort->u32UsrFifoCount = u32UserFrameDepth;
    pstOutputPort->u32OutputPortBufCntQuota = u32BufQueueDepth;
    DBG_EXIT_OK(4477, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 *pu32UserFrameDepth, MI_U32 *pu32BufQueueDepth)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(4488, "");
    if (!pstChnPort || !pu32UserFrameDepth || !pu32BufQueueDepth)
    {
        DBG_EXIT_ERR(4493, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(4501, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    *pu32UserFrameDepth = pstOutputPort->u32UsrFifoCount;
    *pu32BufQueueDepth = pstOutputPort->u32OutputPortBufCntQuota;
    DBG_EXIT_OK(4509, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableChnOutputPortLowLatency(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bEnable, MI_U32 u32Param)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(4519, "");
    if (!pstChnPort)
    {
        DBG_EXIT_ERR(4524, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(4532, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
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
    DBG_EXIT_OK(4549, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U32 u32ExtraFlags)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevPass_t *pstDevPass;
    MI_S32 ret;

    DBG_ENTER(4563, "");
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort)
    {
        DBG_ERR(4568, "not found [eModId %d,u32DevId %u, chnID=%u, outputPortId=%u]. check your param!!!\n", pstChnPort->eModId, pstChnPort->u32DevId,
                pstChnPort->u32ChnId, pstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(4574, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    if (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
    {
        MI_SYS_InputPort_t *pstInputPort = CAM_OS_LIST_ENTRY(pstOutputPort->stBindPeerInputPortList.pNext, MI_SYS_InputPort_t, stBindRelationShipList);
        MI_SYS_BindType_e eBindType = pstInputPort->eBindType;

        if (eBindType == E_MI_SYS_BIND_TYPE_HW_RING || eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
            DBG_WRN(4591, "eBindType = %d, Don't Get This OutputPort Buf\n", eBindType);
            return MI_ERR_SYS_NOT_SUPPORT;
        }
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

    pstBufRef = _MI_SYS_IMPL_UserGetOutputPortBuf(pstOutputPort);
    if (!pstBufRef)
        return MI_ERR_SYS_NOBUF;
    pstHandleData = CamOsMemCacheAlloc(&g_miSysBufhandledataCachep);
    if (!pstHandleData)
    {
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
        DBG_EXIT_ERR(4609, "\n");
        return MI_ERR_SYS_NOMEM;
    }
    pstHandleData->eBufType = E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT;
    pstHandleData->pstBufRef = pstBufRef;
    pstHandleData->stChnPort = *pstChnPort;
    pstHandleData->v2BufInfo = 0;
    if (u32ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
    {
        ret = MI_SYS_Vma_MmapToUserVirAddr(pstBufRef, TRUE);
        if (ret != MI_SUCCESS)
        {
            MI_SYS_POISON(4622, pstHandleData);
            CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstHandleData);
            MI_SYS_Buf_ReleaseBufref(pstBufRef);
            *BufHandle = MI_SYS_INVALID_BUF_HANDLE;
            DBG_EXIT_ERR(4626, "ret = %d\n", ret);
            return ret;
        }
    }
    memcpy(pstBufInfo, &pstBufRef->bufinfo, sizeof(MI_SYS_BufInfo_t));
    DBG_EXIT_OK(4633, "");
    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    *BufHandle = CamOsIdrAlloc(&g_miSysBufHandleIdr, pstHandleData, MI_SYS_OUTPUT_HANDLE_START, MI_SYS_OUTPUT_HANDLE_END);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    pstHandleData->BufHandle = *BufHandle;
    if (current->mm)
        pstHandleData->s32Pid = current->tgid;
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_ADD(&pstHandleData->list, &g_miSysUserGetbufInfoList);
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
    pstHandleData->u32ExtraFlags = u32ExtraFlags;
    pstDevPass = pstOutputPort->pstDevPass;
    MI_SYS_BUG_ON(4664, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(4676, "");
    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&g_miSysBufHandleIdr, BufHandle);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(4682, "BufHandle error %d\n", BufHandle);
        CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
    {
        DBG_EXIT_ERR(4689, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsIdrRemove(&g_miSysBufHandleIdr, BufHandle);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    if (pstHandleData->u32ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
        MI_SYS_Vma_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
    pstOutputPort = pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(4702, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_Buf_ReleaseBufref(pstHandleData->pstBufRef);
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    if (!(pstHandleData->u32ExtraFlags & MI_SYS_HANDLE_FLAG_REMOVED))
        CAM_OS_LIST_DEL(&pstHandleData->list);
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
    MI_SYS_POISON(4712, pstHandleData);
    CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstHandleData);
    DBG_EXIT_OK(4715, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_S32 s32TimeOutMS, MI_U32 u32ExtraFlags)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_DevPass_t *pstDevPass;
    MI_S32 ret;

    DBG_ENTER(4730, "");
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort);
    if (!pstInputPort)
    {
        DBG_ERR(4734, "not found [eModId %d,u32DevId %u, chnID=%u, inputPortId=%u]. check your param!!!\n", pstChnPort->eModId, pstChnPort->u32DevId,
                pstChnPort->u32ChnId, pstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(4740, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstBufRef = _MI_SYS_IMPL_UserGetInputPortBuf(pstInputPort, pstBufConf, s32TimeOutMS);
    if (!pstBufRef)
    {
        *BufHandle = MI_SYS_INVALID_BUF_HANDLE;
        return MI_ERR_SYS_NOBUF;
    }
    pstHandleData = CamOsMemCacheAlloc(&g_miSysBufhandledataCachep);
    if (!pstHandleData)
    {
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
        DBG_EXIT_ERR(4754, "\n");
        return MI_ERR_SYS_NOBUF;
    }
    memset(pstHandleData, 0, sizeof(MI_SYS_BufHandleIdrData_t));
    pstHandleData->eBufType = E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT;
    pstHandleData->pstBufRef = pstBufRef;
    pstHandleData->stChnPort = *pstChnPort;
    if (u32ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
    {
        ret = MI_SYS_Vma_MmapToUserVirAddr(pstBufRef, FALSE);
        if (ret != MI_SUCCESS)
        {
            MI_SYS_POISON(4769, pstHandleData);
            CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstHandleData);
            MI_SYS_Buf_ReleaseBufref(pstBufRef);
            *BufHandle = MI_SYS_INVALID_BUF_HANDLE;
            DBG_EXIT_ERR(4773, "ret = %d\n", ret);
            return ret;
        }
    }
    memcpy(pstBufInfo, &pstBufRef->bufinfo, sizeof(MI_SYS_BufInfo_t));
    pstDevPass = pstInputPort->pstDevPass;
    MI_SYS_BUG_ON(4781, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    DBG_EXIT_OK(4783, "");
    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    *BufHandle = CamOsIdrAlloc(&g_miSysBufHandleIdr, pstHandleData, MI_SYS_INPUT_HANDLE_START, MI_SYS_INPUT_HANDLE_END);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    pstHandleData->BufHandle = *BufHandle;
    if (current->mm)
        pstHandleData->s32Pid = current->tgid;
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_ADD(&pstHandleData->list, &g_miSysUserGetbufInfoList);
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
    pstHandleData->u32ExtraFlags = u32ExtraFlags;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_InputPort_t *pstInputPort;

    DBG_ENTER(4822, "");
    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&g_miSysBufHandleIdr, BufHandle);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(4829, "BufHandle error %d\n", BufHandle);
        CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
    {
        DBG_EXIT_ERR(4837, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsIdrRemove(&g_miSysBufHandleIdr, BufHandle);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);

    if (bDropBuf)
    {
        if (pstHandleData->u32ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
            MI_SYS_Vma_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
        MI_SYS_Buf_ReleaseBufref(pstHandleData->pstBufRef);
        CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
        if (!(pstHandleData->u32ExtraFlags & MI_SYS_HANDLE_FLAG_REMOVED))
            CAM_OS_LIST_DEL(&pstHandleData->list);
        CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
        MI_SYS_POISON(4854, pstHandleData);
        CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstHandleData);
        DBG_EXIT_OK(4857, "");
        return MI_SUCCESS;
    }

    _MI_SYS_IMPL_CopyBufinfoFromUsr(&pstHandleData->pstBufRef->bufinfo, pstBufInfo);
    if (pstHandleData->u32ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
        MI_SYS_Vma_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
    pstInputPort = pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(4870, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstHandleData->pstBufRef->bufinfo.u32SequenceNumber = -1;
    MI_SYS_Pass_EnqueueBufToInputPort(NULL, pstHandleData->pstBufRef, pstInputPort, NULL, TRUE);
    MI_SYS_Buf_ReleaseBufref(pstHandleData->pstBufRef);
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    if (!(pstHandleData->u32ExtraFlags & MI_SYS_HANDLE_FLAG_REMOVED))
        CAM_OS_LIST_DEL(&pstHandleData->list);
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
    MI_SYS_POISON(4887, pstHandleData);
    CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstHandleData);
    DBG_EXIT_OK(4890, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_FreeUsrProcessBufByModule(MI_SYS_ModDev_t *pstModDev)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData, *pstHandleDataTmp;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap, *pstDevChnPriMMAHeapTmp;
    struct CamOsListHead_t RemoveList;

    Chip_Flush_CacheAllOnAllCPUS();
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    CAM_OS_INIT_LIST_HEAD(&RemoveList);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &g_miSysUserGetbufInfoList, list)
    {
        if (pstHandleData->v2BufInfo)
        {
            MI_SYS_BufFieldInfo_t stBufFieldInfo = *(MI_SYS_BufFieldInfo_t *)&pstHandleData->v2BufInfo;

            MI_SYS_BUG_ON(4916, stBufFieldInfo.mMagicNum != __MI_SYS_BUFFIELD_MAGIC_NUM__);
            if ((MI_SYS_ModDev_t *)stBufFieldInfo.mModDev == pstModDev)
            {
                pstHandleData->u32ExtraFlags |= MI_SYS_HANDLE_FLAG_REMOVED;
                CAM_OS_LIST_DEL(&pstHandleData->list);
                CAM_OS_LIST_ADD(&pstHandleData->list, &RemoveList);
            }
        }
    }
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &RemoveList, list)
    {
        CAM_OS_LIST_DEL(&pstHandleData->list);
        if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_MMA_ALLOC)
        {
            MI_SYS_Mma_Free(pstHandleData->phyAddr);
            MI_SYS_POISON(4934, pstHandleData);
            CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstHandleData);
        }
        else if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC)
        {
            MI_SYS_BUG_ON(4941, ((MI_SYS_BufFieldInfo_t *)&pstHandleData->v2BufInfo)->mMagicNum != __MI_SYS_BUFFIELD_MAGIC_NUM__);
            MI_SYS_Mma_PrivateDevChnHeapFree(pstModDev, pstHandleData->phyAddr);
            MI_SYS_POISON(4947, pstHandleData);
            CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstHandleData);
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevChnPriMMAHeap, pstDevChnPriMMAHeapTmp, &g_miSysModulePriMmaHeapDevList[pstModDev->eModuleId], list_dev_chn_heap)
    {
        MI_SYS_BUG_ON(4956, !pstDevChnPriMMAHeap);
        if (pstDevChnPriMMAHeap->au8MmaName[0])
            MI_SYS_Mma_ConfigDevChnPrivateHeap(pstModDev->eModuleId, -1, pstDevChnPriMMAHeap->s32ChnId, NULL, 0);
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

    DBG_ENTER(4983, "");
    if ((MI_U32)pstModuleInfo->eModuleId >= E_MI_MODULE_ID_MAX)
    {
        DBG_EXIT_ERR(4984, "ILLEGAL_PARAM: eModuleId %d\n", pstModuleInfo->eModuleId);
        return NULL;
    }
    if (pstModuleInfo->u32DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT || pstModuleInfo->u32DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT
        || pstModuleInfo->u32DevPassNum > MI_SYS_MAX_PASS_CNT || pstModuleInfo->u32DevChnNum > MI_SYS_MAX_CHN_CNT)
    {
        DBG_EXIT_ERR(4985, "ILLEGAL_PARAM: input ports %u output ports %u passes %u channels %u\n", pstModuleInfo->u32DevInputPortNum,
                     pstModuleInfo->u32DevOutputPortNum, pstModuleInfo->u32DevPassNum, pstModuleInfo->u32DevChnNum);
        return NULL;
    }
    CamOsTsemDown(&g_miSysGlobalDevListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
    {
        pListCurDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        if (pListCurDev)
        {
            MI_SYS_BUG_ON(4996, pListCurDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
            if (pListCurDev->eModuleId == pstModuleInfo->eModuleId && pListCurDev->u32DevId == pstModuleInfo->u32DevId)
            {
                CamOsTsemUp(&g_miSysGlobalDevListSemlock);
                if (pListCurDev->pUsrData != pUsrData)
                {
                    DBG_EXIT_ERR(5000, "mod%d dev%d is used by another driver\n", pListCurDev->eModuleId, pListCurDev->u32DevId);
                    return NULL;
                }
                DBG_EXIT_OK(5001, "");
                return pListCurDev;
            }
        }
    }
    CamOsTsemUp(&g_miSysGlobalDevListSemlock);

    size = sizeof(MI_SYS_ModDev_t) + pstModuleInfo->u32DevChnNum * sizeof(MI_SYS_DevChn_t);
    pstModDev = CamOsMemAlloc(size);
    if (!pstModDev)
    {
        DBG_EXIT_ERR(5020, "CamOsMemAlloc pstModDev Faild\n");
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
    pstModDev->u64DevAddrRange = pstModuleInfo->u64DevAddrRange;
    pstModDev->u32ThreadPriority = pstModuleInfo->u32ThreadPriority;
    pstModDev->u16CpuMaskAffinity = pstModuleInfo->u16CpuMaskAffinity;
    pstModDev->astModuleDevOps = pstModuleInfo->astModuleDevOps;
    pstModDev->u32MagicNumber = __MI_SYS_MAGIC_NUM__;
    pstModDev->stDevSramInfo.eSram = E_MI_SYS_NONE;
    pstModDev->stDevSramInfo.phySramAddr = (MI_PHY)-1;
    pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr = (MI_PHY)-1;
    _MI_SYS_IMPL_SuitHeapBaseAddrForDevice(pstModuleInfo->u64DevAddrRange, &pstModDev->phyDevBaseAddr);
    CamOsAtomicSet(&pstModDev->s32DevUsdCurrentBufSize, 0);
    CamOsAtomicSet(&pstModDev->s32DevUsdPeakBufSize, 0);

    if (pstModDev->u32DevPassNum)
    {
        MI_SYS_DevPass_t *pstDevPass = CamOsMemAlloc(pstModDev->u32DevPassNum * sizeof(MI_SYS_DevPass_t));

        if (!pstDevPass)
        {
            DBG_EXIT_ERR(5051, "CamOsMemAlloc pstDevPasses Failed\n");
            goto fail;
        }
        pstModDev->pstDevPasses = pstDevPass;
    }
    for (u32InitedPassCnt = 0; u32InitedPassCnt < pstModDev->u32DevPassNum; u32InitedPassCnt++)
    {
        if (_MI_SYS_IMPL_InitDevPass(&pstModDev->pstDevPasses[u32InitedPassCnt], pstModDev, &pstModuleInfo->astDevPassOps[u32InitedPassCnt]) != MI_SUCCESS)
            goto fail;
    }
    CamOsTsemInit(&pstModDev->stDevSramInfo.stDevSramSemlock, 1);
    pstModDev->pUsrData = pUsrData;
    for (u32InitedChnCnt = 0; u32InitedChnCnt < pstModDev->u32DevChnNum; u32InitedChnCnt++)
    {
        pstModDev->astDevChn[u32InitedChnCnt].u32ChannelId = u32InitedChnCnt;
        if (_MI_SYS_IMPL_InitChannel(&pstModDev->astDevChn[u32InitedChnCnt], pstModDev, pstModuleInfo) != MI_SUCCESS)
            goto fail;
    }

    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[pstModDev->eModuleId]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[pstModDev->eModuleId])
    {
        MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPrivMMAHeap = CAM_OS_LIST_ENTRY(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);

        if (pstDevChnPrivMMAHeap->u32Devid == pstModDev->u32DevId && pstDevChnPrivMMAHeap->ePrivatePoolType == E_MI_SYS_PER_DEV_PRIVATE_RING_POOL
            && pstDevChnPrivMMAHeap->pstCustAlloc)
        {
            pstModDev->pstHWRingBufCusBufAllocator = pstDevChnPrivMMAHeap->pstCustAlloc;
            break;
        }
    }
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[pstModDev->eModuleId]);

    MI_SYS_Proc_DevCommonReg(pstModDev, pstModuleProcfsOps, proc_dir_entry);
    CamOsTsemDown(&g_miSysGlobalDevListSemlock);
    CAM_OS_LIST_ADD_TAIL(&pstModDev->listModDev, &g_miSysGlobalDevList);
    CamOsTsemUp(&g_miSysGlobalDevListSemlock);
    _MI_SYS_CreateDevPassThread(pstModDev);
    DBG_EXIT_OK(5103, "");
    return pstModDev;

fail:
    for (i = 0; i < u32InitedChnCnt; i++)
        _MI_SYS_IMPL_DeinitChannel(&pstModDev->astDevChn[i]);
    for (i = 0; i < u32InitedPassCnt; i++)
        _MI_SYS_IMPL_DeInitDevPass(&pstModDev->pstDevPasses[i], pstModDev);
    if (pstModDev->pstDevPasses)
        CamOsMemRelease(pstModDev->pstDevPasses);
    MI_SYS_POISON(5123, pstModDev);
    CamOsMemRelease(pstModDev);
    return NULL;
}

MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDevRel(mi_sys_ModuleDevInfoRel_t *pstModDevInfo, void *pUsrData, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, struct proc_dir_entry *proc_dir_entry)
{
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pListCurDev;
    MI_SYS_ModDev_t *pstModDev;

    DBG_ENTER(5141, "");
    MI_SYS_BUG_ON(5143, !pstModDevInfo);
    CamOsTsemDown(&g_miSysGlobalDevListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
    {
        pListCurDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        if (pListCurDev)
        {
            MI_SYS_BUG_ON(5151, pListCurDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
            if (pListCurDev->eModuleId == pstModDevInfo->eModuleId && pListCurDev->u32DevId == pstModDevInfo->u32DevId)
            {
                CamOsTsemUp(&g_miSysGlobalDevListSemlock);
                DBG_EXIT_OK(5156, "");
                return pListCurDev;
            }
        }
    }
    CamOsTsemUp(&g_miSysGlobalDevListSemlock);

    pstModDev = CamOsMemAlloc(sizeof(MI_SYS_ModDev_t) + sizeof(MI_SYS_DevChn_t));
    if (!pstModDev)
    {
        DBG_EXIT_ERR(5171, "CamOsMemAlloc pstModDev Faild\n");
        return NULL;
    }
    pstModDev->u32MagicNumber = __MI_SYS_MAGIC_NUM__;
    pstModDev->eModuleId = pstModDevInfo->eModuleId;
    pstModDev->u32DevId = pstModDevInfo->u32DevId;
    pstModDev->stDevSramInfo.eSram = E_MI_SYS_NONE;
    pstModDev->stDevSramInfo.phySramAddr = (MI_PHY)-1;
    pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr = (MI_PHY)-1;
    _MI_SYS_IMPL_SuitHeapBaseAddrForDevice(pstModDevInfo->u64DevAddrRange, &pstModDev->phyDevBaseAddr);
    CamOsAtomicSet(&pstModDev->s32DevUsdCurrentBufSize, 0);
    CamOsAtomicSet(&pstModDev->s32DevUsdPeakBufSize, 0);
    pstModDev->pUsrData = pUsrData;
    MI_SYS_Proc_DevCommonReg(pstModDev, pstModuleProcfsOps, proc_dir_entry);
    CamOsTsemDown(&g_miSysGlobalDevListSemlock);
    CAM_OS_LIST_ADD_TAIL(&pstModDev->listModDev, &g_miSysGlobalDevList);
    CamOsTsemUp(&g_miSysGlobalDevListSemlock);
    DBG_EXIT_OK(5197, "");
    return pstModDev;
}

MI_S32 MI_SYS_IMPL_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle)
{
    MI_U32 i;
    struct CamOsListHead_t *pos;
    int find = 0;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5209, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    CamOsTsemDown(&g_miSysGlobalDevListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
    {
        if (pos == &pstModDev->listModDev)
        {
            find = 1;
            break;
        }
    }
    MI_SYS_BUG_ON(5224, !find);
    CamOsTsemUp(&g_miSysGlobalDevListSemlock);
    /* waits for commands being written, which may need the list */
    MI_SYS_Proc_DevCommonUnReg(pstModDev);

    _MI_SYS_IMPL_UnBindAllDevPasses(pstModDev);
    _MI_SYS_DestroyDevPassThread(pstModDev);
    CamOsTsemDown(&g_miSysGlobalDevListSemlock);
    CAM_OS_LIST_DEL(&pstModDev->listModDev);
    CamOsTsemUp(&g_miSysGlobalDevListSemlock);
    MI_SYS_IMPL_FreeUsrProcessBufByModule(pstModDev);
    MI_SYS_Pass_ExchangeBufInfo(E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE, (MI_VIRT)pstModDev, 0);
    for (i = 0; i < pstModDev->u32DevChnNum; i++)
        _MI_SYS_IMPL_DeinitChannel(&pstModDev->astDevChn[i]);
    for (i = 0; i < pstModDev->u32DevPassNum; i++)
        _MI_SYS_IMPL_DeInitDevPass(&pstModDev->pstDevPasses[i], pstModDev);
    if (pstModDev->pstDevPasses)
        CamOsMemRelease(pstModDev->pstDevPasses);
    MI_SYS_Sram_FreeBuf(pstModDev, TRUE);
    MI_SYS_Pass_ExchangeBufInfo(E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE, (MI_VIRT)pstModDev, 0);
    CamOsTsemDeinit(&pstModDev->stDevSramInfo.stDevSramSemlock);
    MI_SYS_POISON(5260, pstModDev);
    CamOsMemRelease(pstModDev);
    return MI_SUCCESS;
}

static inline void _mi_sys_setBufClearFlag(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_BOOL bClear)
{
    if (bClear)
        pstDstConf->bClearPadding |= 0x10;
}

MI_S32 MI_SYS_IMPL_IsMmuMma(MI_BOOL *pbMmuMma)
{
    *pbMmuMma = g_mmuMmaEnable;
    return MI_SUCCESS;
}

MI_BOOL MI_SYS_Mprotect_IsEnableMiuProtect(void)
{
    return gstMiSysModParam.g_bEnableMiuProtect;
}

void MI_SYS_IMPL_FlushInputPortTasks(MI_SYS_InputPort_t *pstNextInputPort, const char *caller)
{
    MI_S64 s64BegTime;
    MI_S64 s64CurTime;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_ChnPass_t *pstChnPass;

    s64BegTime = mi_sys_get_boot_time_in_ns();
    MI_SYS_BUG_ON(5297, !pstNextInputPort || pstNextInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstChnPass = pstNextInputPort->pstChnPass;
    MI_SYS_BUG_ON(5300, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevPass = pstChnPass->pstDevPass;
    MI_SYS_BUG_ON(5303, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5304, pstNextInputPort->pstDevPass != pstDevPass);
    MI_SYS_InferGraph_EnsureInputPortFifoEmpty(pstDevPass, pstNextInputPort, FALSE);
    while (CamOsAtomicRead(&pstNextInputPort->usrInputPortBufQueueInjectBufCnt) + CamOsAtomicRead(&pstNextInputPort->usrInputPortBufQueuePipeInBufCnt))
    {
        CamOsMsSleep(10);
        s64CurTime = mi_sys_get_boot_time_in_ns();
        if (s64CurTime - s64BegTime > 1000000000)
        {
            DBG_ERR(5320, "[waiting channnel taskdone not finished in one seconds[caller:%s].\nmodule id[%u] dev id[%u] pass id[%u] channel id[%d] port id[%u]! workingTask[%u] rewindTask[%u], usrInputPortBufQueuePipeInBufCnt[%u], usrInputPortBufQueueInjectBufCnt[%u]\n",
                    caller, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstChnPass->pstDevPass->s32PassId,
                    pstChnPass->pstDevChn->u32ChannelId, pstNextInputPort->u32PortId, MI_SYS_Pass_GetWorkingInputTaskCnt(pstNextInputPort),
                    MI_SYS_Pass_GetLazzyRewindInputTaskCnt(pstNextInputPort), CamOsAtomicRead(&pstNextInputPort->usrInputPortBufQueuePipeInBufCnt),
                    CamOsAtomicRead(&pstNextInputPort->usrInputPortBufQueueInjectBufCnt));
            s64BegTime = s64CurTime;
        }
    }
}

MI_S32 MI_SYS_IMPL_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    MI_SYS_OutputPort_t *pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    pstOutputPort->bPortEnable = TRUE;
    pstOutputPort->u64UsrGetFifoBufQueueAddCnt = 0;
    pstOutputPort->u64UsrGetFifoBufQueueDiscardCnt = 0;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bIsbBlock, MI_S32 s32TimeOutMs)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_OutputPort_t *pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    if (!pstOutputPort->bPortEnable)
        return MI_SUCCESS;
    CamOsTsemDown(&pstOutputPort->stPortSateSemlock);
    pstOutputPort->bPortEnable = FALSE;
    CamOsTsemUp(&pstOutputPort->stPortSateSemlock);
    if (bIsbBlock)
    {
        if (s32TimeOutMs < 0)
            s32TimeOutMs = 100;
        CamOsConditionTimedWait(&pstOutputPort->stTcondWaitBufClear, !CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt), s32TimeOutMs);
        if (CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt))
        {
            DBG_WRN(5429, "eModuleId:%d, u32DevId:%d, u32PortId:%d, usrOutputPortBufQueuePipeInBufCnt %d \n", pstOutputPort->pstDevPass->pstModDev->eModuleId,
                    pstOutputPort->pstDevPass->pstModDev->u32DevId, pstOutputPort->u32PortId,
                    CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt));
            pstOutputPort->bPortEnable = TRUE;
            ret = MI_ERR_SYS_BUSY;
        }
    }
    while ((pstBufRef = MI_SYS_Buf_RemoveFromQueueTail(&pstOutputPort->stUsrGetFifoBufQueue)) != NULL)
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    pstOutputPort->u64UsrGetFifoBufQueueAddCnt = 0;
    pstOutputPort->u64UsrGetFifoBufQueueDiscardCnt = 0;
    while ((pstBufRef = MI_SYS_Buf_RemoveFromQueueTail(&pstOutputPort->stDrvBkRefFifoQueue)) != NULL)
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    MI_SYS_Frc_ResetOutputPort(pstOutputPort);
    return ret;
}

MI_S32 MI_SYS_IMPL_SetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5465, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5466, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5467, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(5468, u32PortId >= pstModDev->u32DevOutputPortNum);
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    MI_SYS_BUG_ON(5471, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    _mi_sys_InitBufExtraConf(&pstOutputPort->stOutputBufExtraRequirements);
    _MI_SYS_IMPL_MergeBufExtraRequirement(&pstOutputPort->stOutputBufExtraRequirements, pstBufExtraConf);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    struct CamOsListHead_t *pos;

    MI_SYS_BUG_ON(5487, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5488, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5489, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(5490, u32PortId >= pstModDev->u32DevOutputPortNum);
    MI_SYS_BUG_ON(5491, !pstBufExtraConf);
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    MI_SYS_BUG_ON(5494, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    stBufExtraConf = pstOutputPort->stOutputBufExtraRequirements;
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON(5502, pstCurInputPort->pstBindPeerOutputPort != pstOutputPort);
        _MI_SYS_IMPL_MergeBufExtraRequirement(&stBufExtraConf, &pstCurInputPort->stInputBufExtraConf);
    }
    *pstBufExtraConf = stBufExtraConf;
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortBufForceAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL bForceAlloc)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_S32 s32PassId = 0;

    MI_SYS_BUG_ON(5518, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5519, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5520, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(5521, u32PortId >= pstModDev->u32DevOutputPortNum);
    if (pstModDev->u32DevPassNum)
        s32PassId = pstModDev->u32DevPassNum - 1;
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    MI_SYS_BUG_ON(5528, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    pstOutputPort->bForeAlloc = bForceAlloc;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5540, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5541, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5542, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(5543, s32PassId >= pstModDev->u32DevPassNum);
    MI_SYS_BUG_ON(5544, u32PortId >= pstModDev->u32DevOutputPortNum);
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    MI_SYS_BUG_ON(5547, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    pstOutputPort->bClearWholeBuf = bClear;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortUserFIFOBlockMode(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL mode)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5559, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5560, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5561, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(5562, u32PortId >= pstModDev->u32DevOutputPortNum);
    MI_SYS_BUG_ON(5563, mode != TRUE && mode != FALSE);
    MI_SYS_BUG_ON(5564, !pstModDev->u32DevPassNum);
    pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[pstModDev->u32DevPassNum - 1].pstOutputPorts[u32PortId];
    MI_SYS_BUG_ON(5567, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    pstOutputPort->bUserFIFOBlockMode = mode;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5579, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5580, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5581, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(5582, s32PassId >= pstModDev->u32DevPassNum);
    MI_SYS_BUG_ON(5583, u32PortId >= pstModDev->u32DevInputPortNum);
    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    MI_SYS_BUG_ON(5586, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    _mi_sys_InitBufExtraConf(&pstInputPort->stInputBufExtraConf);
    _MI_SYS_IMPL_MergeBufExtraRequirement(&pstInputPort->stInputBufExtraConf, pstBufExtraConf);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    struct CamOsListHead_t *pos;

    memset(&stBufExtraConf, 0, sizeof(stBufExtraConf));
    MI_SYS_BUG_ON(5601, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5602, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5603, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(5604, s32PassId >= pstModDev->u32DevPassNum);
    MI_SYS_BUG_ON(5605, u32PortId >= pstModDev->u32DevInputPortNum);
    MI_SYS_BUG_ON(5606, !pstBufExtraConf);
    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    MI_SYS_BUG_ON(5609, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstOutputPort = pstInputPort->pstBindPeerOutputPort;
    if (pstOutputPort)
    {
        MI_SYS_BUG_ON(5614, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
        stBufExtraConf = pstOutputPort->stOutputBufExtraRequirements;
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
        {
            MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

            MI_SYS_BUG_ON(5622, pstCurInputPort->pstBindPeerOutputPort != pstOutputPort);
            _MI_SYS_IMPL_MergeBufExtraRequirement(&stBufExtraConf, &pstCurInputPort->stInputBufExtraConf);
        }
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    }
    *pstBufExtraConf = stBufExtraConf;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5637, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5638, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5639, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(5640, s32PassId >= pstModDev->u32DevPassNum);
    MI_SYS_BUG_ON(5641, u32PortId >= pstModDev->u32DevInputPortNum);
    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    MI_SYS_BUG_ON(5644, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstInputPort->bClearWholeBuf = bClear;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    MI_SYS_InputPort_t *pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    pstInputPort->bPortEnable = TRUE;
    DBG_EXIT_OK(5663, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 u64SidebandMsg)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5673, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5674, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5675, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(5676, u32PortId >= pstModDev->u32DevInputPortNum);
    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    MI_SYS_BUG_ON(5679, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstInputPort->u64SidebandMsg = u64SidebandMsg;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetOutputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 *pu64SidebandMsg)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_U64 u64SidebandMsg = 0;
    MI_BOOL bSideBandMsgSetted = FALSE;
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5694, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5695, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5696, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(5697, u32PortId >= pstModDev->u32DevOutputPortNum);
    MI_SYS_BUG_ON(5698, !pu64SidebandMsg);
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    MI_SYS_BUG_ON(5701, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON(5708, pstCurInputPort->pstBindPeerOutputPort != pstOutputPort);
        if (!pstCurInputPort->u64SidebandMsg)
            continue;
        if (!bSideBandMsgSetted)
        {
            u64SidebandMsg = pstCurInputPort->u64SidebandMsg;
            bSideBandMsgSetted = TRUE;
        }
        else if (u64SidebandMsg != pstCurInputPort->u64SidebandMsg)
        {
            DBG_WRN(5716, "pstCurInputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d\n", pstCurInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                    pstCurInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId, pstCurInputPort->pstChnPass->s32PassId,
                    pstCurInputPort->pstChnPass->pstDevChn->u32ChannelId, pstCurInputPort->u32PortId);
            DBG_WRN(5721, "pstOutputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d\n", pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                    pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId, pstOutputPort->pstChnPass->s32PassId,
                    pstOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstOutputPort->u32PortId);
            u64SidebandMsg = 0;
            DBG_WRN(5725, "The side msgs from input ports  are different, we will ingore it instead(%llx %llx).\n", u64SidebandMsg,
                    pstCurInputPort->u64SidebandMsg);
        }
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    *pu64SidebandMsg = u64SidebandMsg;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bIsbBlock, MI_S32 s32TimeOutMs)
{
    MI_SYS_Buf_Ref_t *pstBufRef, *pstBufTmp;
    MI_SYS_InputPort_t *pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    if (!pstInputPort->bPortEnable)
        return MI_SUCCESS;
    CamOsTsemDown(&pstInputPort->stPortSateSemlock);
    pstInputPort->bPortEnable = FALSE;
    CamOsTsemUp(&pstInputPort->stPortSateSemlock);
    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->cur_working_input_queue, list_in_port)
    {
        CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
        CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->direct_input_queue, list_in_port)
    {
        CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
        CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    MI_SYS_Frc_ResetInputPort(pstInputPort);
    if (bIsbBlock)
    {
        if (s32TimeOutMs < 0)
            s32TimeOutMs = 100;
        CamOsConditionTimedWait(&pstInputPort->stTcondWaitBufClear,
                                CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt) + CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt) == 0,
                                s32TimeOutMs);
        if (CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt) + CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt))
        {
            DBG_WRN(5785, "eModuleId:%d, u32DevId:%d, u32PortId:%d, usrInputPortBufQueueInjectBufCnt %d, usrInputPortBufQueuePipeInBufCnt %d\n",
                    pstInputPort->pstDevPass->pstModDev->eModuleId, pstInputPort->pstDevPass->pstModDev->u32DevId, pstInputPort->u32PortId,
                    CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt), CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt));
            pstInputPort->bPortEnable = TRUE;
            return MI_ERR_SYS_BUSY;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId)
{
    MI_SYS_DevChn_t *pstChannel;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    if (!miSysDrvHandle)
    {
        DBG_ERR(5803, "miSysDrvHandle:%px\n", miSysDrvHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChannel = _MI_SYS_IMPL_GetChannelByIdInfo(miSysDrvHandle, u32ChnId);
    MI_SYS_BUG_ON(5810, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5811, !pstModDev->u32DevPassNum);
    MI_SYS_BUG_ON(5813, MI_SYS_IMPL_BindAndEnableAllInnerPasses(pstModDev, u32ChnId));
    if (current->mm)
        pstChannel->s32Pid = current->tgid;
    pstChannel->u32VirtRunCount = 0;
    pstChannel->bChnEnable = TRUE;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId)
{
    MI_SYS_DevChn_t *pstChannel;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    if (!miSysDrvHandle)
    {
        DBG_ERR(5833, "miSysDrvHandle:%px\n", miSysDrvHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChannel = _MI_SYS_IMPL_GetChannelByIdInfo(miSysDrvHandle, u32ChnId);
    MI_SYS_BUG_ON(5840, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5841, !pstModDev->u32DevPassNum);
    if (!pstChannel->bChnEnable)
        return MI_SUCCESS;
    pstChannel->u32VirtRunCount = 2;
    pstChannel->bChnEnable = FALSE;
    MI_SYS_IMPL_UnBindAndDisableAllInnerPasses(pstModDev, u32ChnId);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32InputportId, mi_sys_Allocator_t *pstUserAllocator)
{
    MI_SYS_InputPort_t *pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32InputportId);

    if (pstUserAllocator)
        pstUserAllocator->ops->OnRef(pstUserAllocator);
    if (pstInputPort->pstCusBufAllocator)
        pstInputPort->pstCusBufAllocator->ops->OnUnref(pstInputPort->pstCusBufAllocator);
    pstInputPort->pstCusBufAllocator = pstUserAllocator;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32OutputportId, mi_sys_Allocator_t *pstUserAllocator)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5886, !pstModDev);
    MI_SYS_BUG_ON(5887, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5889, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(5890, u32OutputportId >= pstModDev->u32DevOutputPortNum);
    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON(5894, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    pstOutputPort = &pstDevChn->astChnPass[pstModDev->u32DevPassNum - 1].pstOutputPorts[u32OutputportId];
    MI_SYS_BUG_ON(5897, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    if (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
    {
        DBG_ERR(5903, "has BindPeerInputPort, do not allowed set UserAllocator again!!\n");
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
    MI_SYS_InputPort_t *pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32InputportId);
    MI_SYS_OutputPort_t *pstOutputPort = pstInputPort->pstBindPeerOutputPort;

    if (pstOutputPort)
    {
        MI_SYS_BUG_ON(5934, CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
        MI_SYS_BUG_ON(5936, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        _MI_SYS_IMPL_CheckInputOutputBindCoherence(pstInputPort, pstOutputPort);
        if (pstUserAllocator)
            pstUserAllocator->ops->OnRef(pstUserAllocator);
        if (pstOutputPort->pstCusBufAllocator)
            pstOutputPort->pstCusBufAllocator->ops->OnUnref(pstOutputPort->pstCusBufAllocator);
        pstOutputPort->pstCusBufAllocator = pstUserAllocator;
        return MI_SUCCESS;
    }
    MI_SYS_BUG_ON(5954, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_S32 MI_SYS_IMPL_ReadUuid(MI_U64 *u64Uuid)
{
    int ret = msys_read_uuid(u64Uuid);

    if (ret)
    {
        DBG_ERR(5969, "Fail!");
        return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

static MI_COMMON_PollFlag_e _MI_SYS_IMPL_PollFdState(MI_COMMON_PollFile_t *c)
{
    MI_COMMON_PollFlag_e ePollFlag = E_MI_COMMON_POLL_NOT_READY;
    MI_SYS_OutputPort_t *pstOutputPort;

    if (c)
    {
        pstOutputPort = c->private;
        if (pstOutputPort && pstOutputPort->pstPollFile && pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count)
            ePollFlag = E_MI_COMMON_FRAME_READY_FOR_READ;
    }
    return ePollFlag;
}

static inline void _MI_SYS_IMPL_ReleaseFd(MI_COMMON_PollFile_t *c)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON(6135, !c);
    pstOutputPort = c->private;
    if (pstOutputPort)
    {
        if (pstOutputPort->pstPollFile)
            pstOutputPort->pstPollFile = NULL;
        if (pstOutputPort->s32Fd != -1)
            pstOutputPort->s32Fd = -1;
    }
}

MI_S32 MI_SYS_IMPL_GetPollData(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON(6153, !pPrivate);
    MI_SYS_BUG_ON(6154, !pstChnPort);
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    CamOsTsemDown(&pstOutputPort->stPollSemlock);
    if (MI_SYS_Poll_CreatePoll(&pstOutputPort->pstPollFile, _MI_SYS_IMPL_PollFdState, _MI_SYS_IMPL_ReleaseFd) != MI_SUCCESS)
    {
        CamOsTsemUp(&pstOutputPort->stPollSemlock);
        return MI_ERR_SYS_NOMEM;
    }
    pstOutputPort->pstPollFile->private = pstOutputPort;
    *pPrivate = pstOutputPort->pstPollFile;
    CamOsTsemUp(&pstOutputPort->stPollSemlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_PutPollData(MI_S32 s32Fd)
{
    MI_COMMON_PollFileWrapper_t *pstPollFileWrapper;
    struct file *pFile;

    if (s32Fd < 0)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    pFile = fget(s32Fd);
    if (!pFile)
        return MI_ERR_SYS_FAILED;
    if (!MI_SYS_Poll_IsPollFd(pFile))
    {
        fput(pFile);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstPollFileWrapper = pFile->private_data;
    if (pstPollFileWrapper && pstPollFileWrapper->pstPollFile)
        MI_SYS_Poll_PollRelease(&pstPollFileWrapper->pstPollFile);
    fput(pFile);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetFdFromChnPort(MI_SYS_ChnPort_t *pstChnPort, MI_S32 *s32Fd)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON(6219, !s32Fd);
    MI_SYS_BUG_ON(6220, !pstChnPort);
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    CamOsTsemDown(&pstOutputPort->stPollSemlock);
    if (pstOutputPort->s32Fd < 0)
    {
        CamOsTsemUp(&pstOutputPort->stPollSemlock);
        return MI_ERR_SYS_UNEXIST;
    }
    *s32Fd = pstOutputPort->s32Fd;
    CamOsTsemUp(&pstOutputPort->stPollSemlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetFdToChnPort(MI_SYS_ChnPort_t *pstChnPort, MI_S32 s32Fd)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON(6252, !pstChnPort);
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    CamOsTsemDown(&pstOutputPort->stPollSemlock);
    if (s32Fd < 0 || pstOutputPort->s32Fd >= 0)
    {
        CamOsTsemUp(&pstOutputPort->stPollSemlock);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort->s32Fd = s32Fd;
    CamOsTsemUp(&pstOutputPort->stPollSemlock);
    return MI_SUCCESS;
}

MI_PHY MI_SYS_IMPL_Cpu2MiuBusAddr(MI_PHY cpu_addr)
{
    return CamOsMemPhysToMiu(cpu_addr);
}

MI_PHY MI_SYS_IMPL_Miu2CpuBusAddr(MI_PHY miu_phy_addr)
{
    return CamOsMemMiuToPhys(miu_phy_addr);
}

MI_S32 MI_SYS_IMPL_GetModuleMMaHeapName(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize)
{
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;
    struct CamOsListHead_t *pos, *q;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(6363, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);
    MI_SYS_BUG_ON(6364, !pu8MmaHeapName);
    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(6369, !u32MmaHeapNameSize);
        MI_SYS_BUG_ON(6370, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        MI_SYS_BUG_ON(6371, CAM_OS_LIST_EMPTY(&pstMmaAllocator->list));
        if (pstModDev->eModuleId == E_MI_MODULE_ID_VDEC || pstModDev->eModuleId == E_MI_MODULE_ID_VENC)
        {
            if (strcmp(pstMmaAllocator->heap_name, "mma_heap_codec"))
                continue;
        }
        else if (pstModDev->eModuleId == E_MI_MODULE_ID_IPU)
        {
            if (strcmp(pstMmaAllocator->heap_name, "mma_heap_ipu"))
                continue;
        }
        else if (pstModDev->eModuleId == E_MI_MODULE_ID_DSP)
        {
            if (strncmp(pstMmaAllocator->heap_name, "mma_heap_dsp", 12))
                continue;
        }
        else
        {
            MI_SYS_BUG(6401);
        }
        strncpy(pu8MmaHeapName, pstMmaAllocator->heap_name, u32MmaHeapNameSize);
        CamOsTsemUp(&g_mmaListSemlock);
        return MI_SUCCESS;
    }
    CamOsTsemUp(&g_mmaListSemlock);
    return MI_SYS_Mma_AllocSubHeap(pstModDev, pu8MmaHeapName, u32MmaHeapNameSize, u32MmaSize);
}

MI_S32 MI_SYS_IMPL_GetDeviceBaseAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY *pphyAddr)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(6417, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);
    MI_SYS_BUG_ON(6418, !pphyAddr);
    *pphyAddr = pstModDev->phyDevBaseAddr;
    if (!*pphyAddr)
        return MI_ERR_SYS_FAILED;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_FreeMMAPReservedArea(MI_U8 *pMMAPReserverAreaName)
{
    int i;

    if (!pMMAPReserverAreaName)
        return MI_ERR_SYS_NULL_PTR;
    for (i = 0; i < mstar_driver_boot_mmap_reserved_buffer_num; i++)
    {
        if (!strcmp(mmap_reserved_config[i].name, pMMAPReserverAreaName))
        {
            if (mmap_reserved_config[i].reserved_start)
            {
                free_reserved_area(__va(mmap_reserved_config[i].reserved_start), __va(mmap_reserved_config[i].reserved_start + mmap_reserved_config[i].size),
                                   256, pMMAPReserverAreaName);
                mmap_reserved_config[i].reserved_start = 0;
            }
            return MI_SUCCESS;
        }
    }
    return MI_ERR_SYS_UNEXIST;
}

void _MI_SYS_IMPL_file_show(CamProcSeqFile_t *m, void *pData)
{
    CamProcSeqPrintf(m, "%s\n", pData);
}

void _MI_SYS_IMPL_FreeLxMem_write(char *pBuf, int nLen, void *pData)
{
    int len = nLen < 256 ? nLen : 256;
    char *pstr = pData;
    MI_U32 u32FreeMmaPageNum = 0;
    MI_U8 u8CmdTblSize = sizeof(g_pstFreeLxMemCmdTbl) / sizeof(g_pstFreeLxMemCmdTbl[0]);
    MI_BOOL bIsBadCmd = TRUE;
    char *pszMemArg;
    MI_U8 i, j;
    MI_U8 u8SerialSpaceCount = 0;

    if (len <= 0)
        return;
    memcpy(pstr, pBuf, len - 1);
    pstr[len - 1] = '\0';
    for (i = 0, j = 0; pstr[i] != '\0'; i++)
    {
        if (pstr[i] == ' ')
            u8SerialSpaceCount++;
        else
            u8SerialSpaceCount = 0;
        if (u8SerialSpaceCount < 2 || i == 0)
        {
            if (i == 0 && pstr[0] == ' ')
                continue;
            pstr[j] = pstr[i];
            j++;
        }
    }
    if (j > 0 && pstr[j - 1] == ' ')
        pstr[j - 1] = '\0';
    else
        pstr[j] = '\0';

    pszMemArg = strsep(&pstr, " ");
    CamOsPrintf("cmd:%s.\n", pszMemArg);
    if (pszMemArg)
    {
        for (i = 0; i < u8CmdTblSize; i++)
        {
            if (!strncmp(pszMemArg, g_pstFreeLxMemCmdTbl[i].cmd, strlen(g_pstFreeLxMemCmdTbl[i].cmd)))
            {
                bIsBadCmd = FALSE;
                for (j = 0; j < g_pstFreeLxMemCmdTbl[i].arg_num; j++)
                {
                    char *pszArg = strsep(&pstr, " ");

                    if (!pszArg)
                    {
                        bIsBadCmd = TRUE;
                        break;
                    }
                    g_pstFreeLxMemCmdTbl[i].arg[j] = (MI_U8 *)pszArg;
                    CamOsPrintf("arg[%d]:%s.\n", j, pszArg);
                }
                if (bIsBadCmd)
                    break;
                g_pstFreeLxMemCmdTbl[i].freeMemFunc(g_pstFreeLxMemCmdTbl[i].arg, &u32FreeMmaPageNum);
                CamOsPrintf("free mem page num:0x%x.\n", u32FreeMmaPageNum);
                break;
            }
        }
    }
    if (bIsBadCmd)
        CamOsPrintf("Please echo vaild cmd: [mmaheap2free], [logo2free memName].\n");
}
