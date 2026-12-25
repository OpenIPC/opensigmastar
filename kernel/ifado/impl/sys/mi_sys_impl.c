#include "cam_os_wrapper.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_inferGraph.h"
#include "../common/hal_common/mhal_common.h"
#include "hal_common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "mi_sys_ringbuf_cust_heap.h"
#include "mi_sys_mprotect.h"
#include "hal_common/hashtable.h"
#include "hal_common/hal_cmdq_reg.h"
#include "hal_common/hal_cmdq_misc.h"
#include "hal_common/drvcmdq_stat.h"
#include "mi_sys_proc.h"
#include "mi_sys_common_param.h"
#include "mi_sys_mma.h"
#include "../../linux/init/common/common_init.h"
#include "mi_sys_pass.h"
#include "mi_sys_sram.h"
#include "mi_sys_adaptor_heap.h"
#include "mi_sys_timer.h"
#include "mi_sys_vma.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "cam_fs_wrapper.h"
#include "drv_miu.h"
#include "ms_msys.h"
#include "mi_sys_local.h"
#include "mi_sys_pass.h"
#include "mi_sys_ringpool.h"

#define MI_SYS_MAX_CHN_CNT             72
#define MI_SYS_HANDLE_FLAG_USER_MAPPED 0x8
#define MI_SYS_INVALID_BUF_HANDLE      ((MI_SYS_BUF_HANDLE)-1)
#define MI_SYS_VERSION_STRING          "Sigmastar Module version: OpenIPC ifado"
#define MI_SYS_HANDLE_FLAG_REMOVED     0x40

#define MI_SYS_MAX_PASS_CNT            4
#define INVALID_PHY_ADDR               ((MI_PHY)-1)
#define __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ 0x484d4d41
#define MI_SYS_ALIGN_CACHELINE(size) \
    (((size) - 1 + CamOsGetCacheLineSize()) / CamOsGetCacheLineSize() * CamOsGetCacheLineSize())

extern int                        g_kprotectEnabled;
extern CamOsMemCache_t            g_miSysMmaAllocationCachep;
extern CamOsMemCache_t            g_miSysChunkCachep;
extern CamOsMemCache_t            g_miSysCustAllocationCachep;
extern CamOsMemCache_t            g_miSysRingpoolRecordCachep;
extern struct CamOsListHead_t     g_mmaHeapList;
extern CamOsTsem_t                g_miSysGlobalDevLastCmdqLock;
extern CamOsTsem_t                g_miSysUserMapHashSemphore;
extern CamOsMutex_t               g_miSysMmaHeapPhyHashMutexlock;
extern CamOsTsem_t                g_miSysGlobalSramInfo;
extern CamOsTsem_t                g_miHwTimerTsem;
extern CamOsSpinlock_t            g_miHwTimerSpinlock;
extern struct CamOsListHead_t     g_miSysDirectBufInfoList;
extern CamOsMutex_t               g_miSysDirectBufInfoListMute;
extern mi_sys_Allocator_t *       gp_miSysPstDirectBufAllocator;
extern struct MMA_BootArgs_Config mma_config[MAX_MMA_AREAS];
extern int                        mstar_driver_boot_mma_buffer_num;
extern struct MMA_BootArgs_Config mmap_reserved_config[MAX_MMA_AREAS];
extern int                        mstar_driver_boot_mmap_reserved_buffer_num;

void *MI_SYS_Pass_InternalMainWorkerThread(void *pstDevParam);
void *MI_SYS_Pass_InternalAsyncOutputWorkerThread(void *pstDevParam);
char *parese_Cmdline(char *str);
MI_U32 MI_SYS_FreeReservedArea(ss_phys_addr_t start, ss_phys_addr_t end, int poison, const char *s);
MI_S32 MI_SYS_GetPid(void);

struct CamOsListHead_t g_miSysModulePriMmaHeapDevList[E_MI_MODULE_ID_MAX];
CamOsRwsem_t           g_miSysDevPassIdrRWLock;
CamOsMutex_t           g_miSysModulePriMmaHeapDevListMute[E_MI_MODULE_ID_MAX];
int                    g_sysInitCount;
static CamOsTsem_t     g_miSysGlobalSysInit;
static MI_U64          g_ptsBaseMonoUs;
static MI_U64          g_ptsBase;
CamOsMemCache_t        g_miSysOutputtaskinfoCachep;
CamOsMemCache_t        g_miSysBufAllocationCachep;
CamOsMemCache_t        g_miSysBufrefCachep;
struct CamOsListHead_t g_miSysUserGetbufInfoList;
CamOsMutex_t           g_miSysUserGetbufInfoListMute;
CamOsIdr_t             g_miSysBufHandleIdr;
CamOsMutex_t           g_miSysBufHandleIdrMutex;
CamOsIdr_t             g_miSysDevPassIdr;
static unsigned short  miuProtectSetValue[16];
struct CamOsListHead_t g_miSysModuleOutputPriMmaHeapDevList[E_MI_MODULE_ID_MAX];
CamOsMutex_t           g_miSysModuleOutputPriMmaHeapDevListMute[E_MI_MODULE_ID_MAX];
CamOsMemCache_t        g_miSysInputtaskinfoCachep;
/*P*/
MI_BOOL MI_SYS_IMPL_bInternalBusExchgmode(MI_SYS_BindType_e eBindType);
MI_BOOL MI_SYS_IMPL_bLowLatencyKickOff(MI_SYS_BindType_e eBindType);
static MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetOutputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId);
static MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId);
static MI_SYS_DevChn_t *_MI_SYS_IMPL_GetChannelByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId);
static char *mi_strndup(MI_U8 *pu8MMAHeapName, MI_U32 u32MaxLen);
static MI_SYS_BindType_e _MI_SYS_IMPL_FilterBindTypePossibilityMask_NoLock(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BindType_e eBindTypeMask, MI_U16 u16SupportedParalleBindMode);
static MI_BOOL _MI_SYS_IMPL_IsOutputPortEnabled(MI_SYS_OutputPort_t *pstOutputPort);
static MI_BOOL _MI_SYS_IMPL_IsInputPortEnabled(MI_SYS_InputPort_t *pstInputPort);
static void _MI_SYS_IMPL_FlushNReleaseBuf(MI_SYS_Buf_Ref_t *pstBufRef);
static MI_S32 _MI_SYS_IMPL_InputPortFinishBuf(MI_SYS_Buf_Ref_t *pstBufRef);
static MI_S32 _MI_SYS_IMPL_FinishAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static MI_S32 _MI_SYS_IMPL_CopyBufinfoFromUsr(MI_SYS_BufInfo_t *pstInternalBufInfo, MI_SYS_BufInfo_t *pstUsrBufInfo);
static MI_S32 _MI_SYS_IMPL_UnBindAllChnPasses(MI_SYS_ModDev_t *pstModDev, MI_U16 u16ChnId);
static MI_S32 _MI_SYS_IMPL_UnBindAllDevPasses(MI_SYS_ModDev_t *pstModDev);
MI_S32 MI_SYS_IMPL_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo);
MI_S32 MI_SYS_IMPL_GetChnBufInfo2(MI_ModuleId_e eModuleId, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo);
MI_S32 MI_SYS_IMPL_ChnGetBufHandleType(MI_SYS_BUF_HANDLE BufHandle, MI_S32 s32Pid, MI_SYS_IDR_BUF_TYPE_e *pBufType);
MI_S32 MI_SYS_IMPL_ChnDupBufHandle(MI_SYS_BUF_HANDLE srcBufHandle, MI_SYS_BUF_HANDLE *pDupTargetBufHandle);
void _MI_SYS_IMPL_UserPutInputPortBufRefCB(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData);
void _MI_SYS_IMPL_OutputUsrBufOnBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData);
MI_S32 MI_SYS_IMPL_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void **ppBufHandle, MI_BOOL bCache, MI_BOOL bFlushCache);
MI_S32 MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache);
static MI_S32 _MI_SYS_IMPL_CheckInputOutputBindCoherence(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort);
static void _mi_sys_InitBufExtraConf(MI_SYS_FrameBufExtraConfig_t *pstFrameBufExtConf);
static void _MI_SYS_IMPL_SetPortBufName(MI_SYS_DevChn_t *pstDevChn, void *pstPort, MI_U8 type);
static void _MI_SYS_IMPL_InitUserPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort);
static MI_S32 _MI_SYS_IMPL_DeInitUserPort(MI_SYS_InputPort_t *pstInputPort);
static void _MI_SYS_IMPL_InitInputPort(MI_SYS_ChnPass_t *pstChnPass, MI_U8 u8PortIndex, MI_SYS_InputPort_t *pstInputPort);
static void _MI_SYS_IMPL_FlushUsrLockedBufsByPort(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_IDR_BUF_TYPE_e eBufHandleType);
MI_S32 _MI_SYS_IMPL_DeInitInputPort(MI_SYS_InputPort_t *pstInputPort);
MI_S32 _MI_SYS_IMPL_DeInitOutputPort(struct MI_SYS_OutputPort_s *pstOutputPort);
MI_S32 _MI_SYS_IMPL_BindChannelPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BindParam_t *pstBindParam, MI_BOOL bInternalBind);
void MI_SYS_IMPL_FlushRealTimeOutputBuf(MI_SYS_OutputPort_t *pstOutputPort, const char *caller);
MI_S32 _MI_SYS_IMPL_UnBindChannelPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort);
static void _MI_SYS_IMPL_InitOutputPort(MI_SYS_ChnPass_t *pstChnPass, MI_U8 u8PortIndex, MI_SYS_OutputPort_t *pstOutputPort);
static MI_S32 _MI_SYS_IMPL_InitChnPass(MI_SYS_DevChn_t *pstDevChn, MI_U8 u8PassId, mi_sys_ModuleDevInfo_t *pstModuleInfo);
static void _MI_SYS_IMPL_DeInitChnPass(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_DevChn_t *pstDevChn);
static MI_S32 _MI_SYS_CreateThread(CamOsThread *pstTaskHandle, void *(*pfnStartRoutine)(void *), void *pArg, char *szName);
static MI_S32 _MI_SYS_CreateDevPassThread(MI_SYS_ModDev_t *pstModDev);
static void _MI_SYS_IMPL_DestroyThread(CamOsThread stTaskHandle);
static MI_S32 _MI_SYS_DestroyDevPassThread(MI_SYS_ModDev_t *pstModDev);
static MI_S32 _MI_SYS_IMPL_InitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev, mi_sys_DevPassOpsInfo_t *pstDevPassOps);
static MI_S32 _MI_SYS_IMPL_DeInitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev);
void _MI_SYS_IMPL_DeinitChannel(MI_SYS_DevChn_t *pstDevChn);
MI_S32 _MI_SYS_IMPL_InitChannel(MI_SYS_DevChn_t *pstDevChn, MI_SYS_ModDev_t *pstModDev, mi_sys_ModuleDevInfo_t *pstModuleInfo);
MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortInfo(MI_SYS_ChnPort_t *pstChnPort);
MI_SYS_OutputPort_t *MI_SYS_Mma_GetOutputPortInfo(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bNeedDefaultPrint);
MI_SYS_ModDev_t *_MI_SYS_IMPL_GetModDevInfoById(MI_ModuleId_e eModId, MI_U8 u8DevId);
MI_SYS_DevChn_t *MI_SYS_IMPL_GetDevChnInfo(MI_VIRTx2 v2BufInfo);
MI_SYS_Buf_Ref_t *_MI_SYS_IMPL_UserGetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort);
MI_S32 _MI_SYS_IMPL_MemCacheCreate(void);
MI_S32 _MI_SYS_IMPL_MemCacheDestroy(void);
static MI_S32 _MI_SYS_IMPL_MmaHeapInit(void);
static MI_S32 _MI_SYS_IMPL_SuitHeapBaseAddrForDevice(MI_U64 u64AddrRange, MI_PHY *pphyBaseAddr);
static MI_S32 _MI_SYS_IMPL_MmaHeapExit(void);
MI_SYS_Buf_Ref_t *_MI_SYS_IMPL_UserGetInputPortBuf(MI_SYS_InputPort_t *pstInputPort, MI_SYS_BufConf_t *pstBufConfig, MI_S32 s32TimeOutMs);
static void *mi_sys_internal_user_picture_worker_thread(void *pData);
static MI_S32 parse_miuprotect_file(void);
static void _MI_SYS_IMPL_CheckLXMEMLen(void);
MI_S32 MI_SYS_IMPL_Init(void);
MI_S32 MI_SYS_IMPL_Exit(void);
MI_S32 MI_SYS_IMPL_CheckExitReady(void);
MI_S32 MI_SYS_IMPL_BindChnPortWithParam(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_BindParam_t *pstBindParam);
MI_S32 MI_SYS_IMPL_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_BindType_e eBindType);
MI_S32 MI_SYS_IMPL_UserSetChnOutPortBufExtConf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_SetChnOutputPortUserFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);
MI_S32 MI_SYS_IMPL_GetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);
MI_S32 MI_SYS_IMPL_SetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);
MI_S32 MI_SYS_IMPL_QueryDevChnPortState(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bIsInputPort, MI_SYS_ChnPortState_t *pstState);
MI_S32 MI_SYS_IMPL_BindAndEnableAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U16 u16ChnId);
MI_S32 MI_SYS_IMPL_UnBindAndDisableAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u16ChnId);
MI_S32 MI_SYS_IMPL_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort);
MI_S32 MI_SYS_IMPL_InjectBuf(MI_SYS_BUF_HANDLE handle, MI_SYS_ChnPort_t *pstChnInputPort);
MI_S32 MI_SYS_IMPL_GetVersion(MI_SYS_Version_t *pstVersion);
MI_S32 MI_SYS_IMPL_GetCurPts(MI_U64 *pu64Pts);
MI_S32 MI_SYS_IMPL_InitPtsBase(MI_U64 u64PtsBase);
MI_S32 MI_SYS_IMPL_SyncPts(MI_U64 u64Pts);
MI_S32 MI_SYS_IMPL_SetReg(MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask);
MI_S32 MI_SYS_IMPL_GetReg(MI_U32 u32RegAddr, MI_U16 *pu16Value);
MI_S32 MI_SYS_IMPL_SetChnMMAConf(MI_ModuleId_e eModId, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 *pu8MMAHeapName);
MI_S32 MI_SYS_IMPL_GetChnMMAConf(MI_ModuleId_e eModId, MI_U8 u8DevId, MI_U16 u16ChnId, void *data, MI_U32 u32Length);
MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetInputportPeer(MI_SYS_InputPort_t *pstInputPort);
MI_S32 MI_SYS_IMPL_GetBindbyDest(MI_SYS_ChnPort_t *pstChnInputPort, MI_SYS_ChnPort_t *pstChnOutputPort, MI_SYS_BindType_e *peBindType);
MI_S32 MI_SYS_IMPL_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U8 u8UserFrameDepth, MI_U8 u8BufQueueDepth);
MI_S32 MI_SYS_IMPL_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U8 *pu8UserFrameDepth, MI_U8 *pu8BufQueueDepth);
MI_S32 MI_SYS_IMPL_EnableChnOutputPortLowLatency(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bEnable, MI_U32 u32Param);
MI_S32 MI_SYS_IMPL_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U8 u8ExtraFlags);
MI_S32 MI_SYS_IMPL_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle);
MI_S32 MI_SYS_IMPL_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_S32 s32TimeOutMS, MI_U8 u8ExtraFlags);
MI_S32 MI_SYS_IMPL_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf);
MI_S32 MI_SYS_IMPL_HwTimer(void *pUsrData);
MI_S32 MI_SYS_IMPL_EnableUserPicture(MI_SYS_BUF_HANDLE BufHandle);
MI_S32 MI_SYS_IMPL_ChnInputPortSetUserPicture(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_UserPictureInfo_t *pstUserPictureInfo);
MI_S32 MI_SYS_IMPL_DisableUserPicture(MI_SYS_BUF_HANDLE BufHandle);
MI_S32 MI_SYS_IMPL_FreeUsrProcessBufByModule(MI_SYS_ModDev_t *pstModDev);
MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, void *pstModuleParam, CamProcEntry_t *proc_dir_entry);
MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDevRel(mi_sys_ModuleDevInfoRel_t *pstModDevInfo, void *pUsrData, void *pstModuleParam, CamProcEntry_t *proc_dir_entry);
MI_S32 MI_SYS_IMPL_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle);
MI_BOOL MI_SYS_Mprotect_IsEnableMiuProtect(void);
void MI_SYS_IMPL_FlushInputPortTasks(MI_SYS_InputPort_t *pstNextInputPort, const char *caller);
MI_S32 MI_SYS_IMPL_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId);
MI_S32 MI_SYS_IMPL_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_S32 s32TimeOutMs);
MI_S32 MI_SYS_IMPL_SetMaxEnqueueTasks(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_U16 u16ChannelId, MI_U32 u32MaxTasksNum);
MI_S32 MI_SYS_IMPL_SetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_GetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_SetOutputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_BOOL bClear);
MI_S32 MI_SYS_IMPL_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_GetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_SetInputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_BOOL bClear);
MI_S32 MI_SYS_IMPL_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId);
MI_S32 MI_SYS_IMPL_SetInputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U64 u64SidebandMsg);
MI_S32 MI_SYS_IMPL_GetOutputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U64 *pu64SidebandMsg, MI_BOOL bClearSidebandMsg);
MI_S32 MI_SYS_IMPL_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_S32 s32TimeOutMs);
MI_S32 MI_SYS_IMPL_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId);
MI_S32 MI_SYS_IMPL_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId);
MI_S32 MI_SYS_IMPL_SetInputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8InputportId, mi_sys_Allocator_t *pstUserAllocator);
MI_S32 MI_SYS_IMPL_SetPeerOutputPortCusAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8InputportId, mi_sys_Allocator_t *pstUserAllocator);
MI_S32 MI_SYS_IMPL_ReadUuid(MI_U64 *u64Uuid);
static MI_COMMON_PollFlag_e _MI_SYS_IMPL_PollFdState(MI_COMMON_PollFile_t *c);
static void _MI_SYS_IMPL_ReleaseFd(MI_COMMON_PollFile_t *c);
MI_S32 MI_SYS_IMPL_GetPollData(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate, MI_S32 s32Fd);
MI_S32 MI_SYS_IMPL_GetModuleMMaHeapName(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize);
MI_S32 MI_SYS_IMPL_GetDeviceBaseAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY *pphyAddr);
MI_S32 MI_SYS_IMPL_FreeMMAPReservedArea(MI_U8 *pMMAPReserverAreaName);
MI_S32 MI_SYS_IMPL_GetPeerInputPortsBufExtConf(mi_sys_BindChnPort_t *pstChnPort, MI_SYS_FrameBufExtraConfig_t *pstRetConf);
MI_S32 MI_SYS_IMPL_EarlyInitConfig(MI_BOOL bInit);

MI_BOOL MI_SYS_IMPL_bInternalBusExchgmode(MI_SYS_BindType_e eBindType)
{
    return eBindType == E_MI_SYS_BIND_TYPE_REALTIME;
}

MI_BOOL MI_SYS_IMPL_bLowLatencyKickOff(MI_SYS_BindType_e eBindType)
{
    return eBindType != E_MI_SYS_BIND_TYPE_FRAME_BASE;
}

static MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetOutputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(201, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(202, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(203, u16ChnId >= pstModDev->u16DevChnNum);
    DBG_INFO(205, "u16ChnId:%d, u8PassId:%d, u8PortId:%d\n", u16ChnId, u8PassId, u8PortId);
    pstDevChn = &pstModDev->astDevChn[u16ChnId];
    MI_SYS_BUG_ON(208, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(209, pstModDev->u8DevPassNum < 1);
    MI_SYS_BUG_ON(217, u8PassId >= pstModDev->u8DevPassNum);
    pstChnPass = &pstDevChn->astChnPass[u8PassId];
    MI_SYS_BUG_ON(221, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(222, u8PortId >= pstChnPass->u8OutputPortNum);
    pstOutputPort = &pstChnPass->pstOutputPorts[u8PortId];
    MI_SYS_BUG_ON(225, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    return pstOutputPort;
}

static MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(238, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(239, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(240, u16ChnId >= pstModDev->u16DevChnNum);
    DBG_INFO(242, "u16ChnId:%d, u8PassId:%d, u8PortId:%d\n", u16ChnId, u8PassId, u8PortId);
    pstDevChn = &pstModDev->astDevChn[u16ChnId];
    MI_SYS_BUG_ON(245, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(247, pstModDev->u8DevPassNum < 1);
    MI_SYS_BUG_ON(255, u8PassId >= pstModDev->u8DevPassNum);
    pstChnPass = &pstDevChn->astChnPass[u8PassId];
    MI_SYS_BUG_ON(259, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(260, u8PortId >= pstChnPass->u8InputPortNum);
    pstInputPort = &pstChnPass->pstInputPorts[u8PortId];
    MI_SYS_BUG_ON(263, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    return pstInputPort;
}

static MI_SYS_DevChn_t *_MI_SYS_IMPL_GetChannelByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId)
{
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(273, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(274, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(275, u16ChnId >= pstModDev->u16DevChnNum);
    DBG_INFO(277, "u16ChnId:%d\n", u16ChnId);
    pstDevChn = &pstModDev->astDevChn[u16ChnId];
    MI_SYS_BUG_ON(279, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    return pstDevChn;
}

static char *mi_strndup(MI_U8 *pu8MMAHeapName, MI_U32 u32MaxLen)
{
    MI_U32 len;
    char *duplicatedName;

    len = CamOsStrlen((char *)pu8MMAHeapName);
    if (len >= u32MaxLen)
        len = u32MaxLen;
    duplicatedName = CamOsMemAlloc(len + 1);
    if (!duplicatedName)
    {
        DBG_ERR(294, " fail\n");
        return NULL;
    }
    CamOsMemcpy(duplicatedName, pu8MMAHeapName, len);
    duplicatedName[len] = '\0';
    return duplicatedName;
}

static MI_SYS_BindType_e _MI_SYS_IMPL_FilterBindTypePossibilityMask_NoLock(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BindType_e eBindTypeMask, MI_U16 u16SupportedParalleBindMode)
{
    struct CamOsListHead_t *pos;
    struct MI_SYS_InputPort_s *pstCurTmpInputPort;
    struct MI_SYS_OutputPort_s *pstCurTmpOutputPort;
    MI_U16 u16ChnId;
    MI_U8 u8PassId;

    u8PassId = pstOutputPort->pstChnPass->u8PassId;
    for (u16ChnId = 0; u16ChnId < pstOutputPort->pstDevPass->pstModDev->u16DevChnNum; u16ChnId++)
    {
        pstCurTmpOutputPort = &pstOutputPort->pstDevPass->pstModDev->astDevChn[u16ChnId].astChnPass[u8PassId].pstOutputPorts[pstOutputPort->u8PortId];
        CAM_OS_LIST_FOR_EACH(pos, &pstCurTmpOutputPort->stBindPeerInputPortList)
        {
            pstCurTmpInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);
            if ((!(pstCurTmpInputPort->eBindType & eBindTypeMask)
                 && !((pstCurTmpInputPort->eBindType & u16SupportedParalleBindMode) && (eBindTypeMask & u16SupportedParalleBindMode)))
                || ((pstCurTmpInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || pstCurTmpInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                    && pstOutputPort == pstCurTmpOutputPort && pstOutputPort->pstDevPass->pstModDev->eModuleId != E_MI_MODULE_ID_HVP)
                || (eBindTypeMask == E_MI_SYS_BIND_TYPE_REALTIME && pstCurTmpInputPort->pstDevPass != pstInputPort->pstDevPass
                    && pstOutputPort->pstDevPass->pstModDev->eModuleId != E_MI_MODULE_ID_HVP))
            {
                DBG_ERR(334, "Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d already binded BindType:%d\n",
                        pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
                        pstOutputPort->pstChnPass->u8PassId, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId,
                        pstCurTmpInputPort->eBindType);
                return 0;
            }
        }
    }

    u8PassId = pstInputPort->pstChnPass->u8PassId;
    for (u16ChnId = 0; u16ChnId < pstInputPort->pstDevPass->pstModDev->u16DevChnNum; u16ChnId++)
    {
        pstCurTmpInputPort = &pstInputPort->pstDevPass->pstModDev->astDevChn[u16ChnId].astChnPass[u8PassId].pstInputPorts[pstInputPort->u8PortId];
        if (CAM_OS_LIST_EMPTY(&pstCurTmpInputPort->stBindRelationShipList))
            continue;
        if (pstInputPort == pstCurTmpInputPort)
            return 0;
        if ((pstCurTmpInputPort->eBindType != E_MI_SYS_BIND_TYPE_REALTIME && eBindTypeMask == E_MI_SYS_BIND_TYPE_REALTIME)
            || (pstCurTmpInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME && eBindTypeMask != E_MI_SYS_BIND_TYPE_REALTIME))
        {
            DBG_ERR(366,
                    "Input port MOD%d, DEV%d, PASS%d already had BindType:%d bind to mod%d dev%d(pass:0x%px) before, it can't accept bind to mod%d "
                    "dev%d(pass:0x%px) at this time\n",
                    pstInputPort->pstDevPass->pstModDev->eModuleId, pstInputPort->pstDevPass->pstModDev->u8DevId, pstInputPort->pstDevPass->u8PassId,
                    pstCurTmpInputPort->eBindType, pstCurTmpInputPort->pstBindPeerOutputPort->pstDevPass->pstModDev->eModuleId,
                    pstCurTmpInputPort->pstBindPeerOutputPort->pstDevPass->pstModDev->u8DevId, pstCurTmpInputPort->pstBindPeerOutputPort->pstDevPass,
                    pstOutputPort->pstDevPass->pstModDev->eModuleId, pstOutputPort->pstDevPass->pstModDev->u8DevId, pstOutputPort->pstDevPass);
            return 0;
        }
    }
    return eBindTypeMask;
}

static MI_BOOL _MI_SYS_IMPL_IsOutputPortEnabled(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_BUG_ON(387, !pstOutputPort || !pstOutputPort->pstChnPass || !pstOutputPort->pstChnPass->pstDevChn);
    DBG_INFO(388, "pstOutputPort:%px, pstChnPass%px, pstDevChn%px bChnEnable[%u] bPortEnable[%u]\n", pstOutputPort, pstOutputPort->pstChnPass,
             pstOutputPort->pstChnPass->pstDevChn, pstOutputPort->pstChnPass->pstDevChn->bChnEnable, pstOutputPort->bPortEnable);
    return pstOutputPort->pstChnPass->pstDevChn->bChnEnable && pstOutputPort->bPortEnable;
}

static MI_BOOL _MI_SYS_IMPL_IsInputPortEnabled(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(396, !pstInputPort || !pstInputPort->pstChnPass || !pstInputPort->pstChnPass->pstDevChn);
    DBG_INFO(397, "pstInputPort:%px, pstChnPass%px, pstDevChn%px bChnEnable[%u] bPortEnable[%u]\n", pstInputPort, pstInputPort->pstChnPass,
             pstInputPort->pstChnPass->pstDevChn, pstInputPort->pstChnPass->pstDevChn->bChnEnable, pstInputPort->bPortEnable);
    return pstInputPort->pstChnPass->pstDevChn->bChnEnable && pstInputPort->bPortEnable;
}

static void _MI_SYS_IMPL_FlushNReleaseBuf(MI_SYS_Buf_Ref_t *pstBufRef)
{
    int i;

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (pstBufRef->bufinfo.stRawData.p64VirAddr && pstBufRef->bufinfo.stRawData.u32ContentSize)
            MI_SYS_Vma_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stRawData.p64VirAddr,
                                     MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stRawData.u32ContentSize));
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            if (pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].ePhySignalType != REALTIME_FRAME_DATA
                && pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[0]
                && pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize)
                MI_SYS_Vma_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[0],
                                         MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize));
        }
    }
    else
    {
        if (pstBufRef->bufinfo.stFrameData.ePhylayoutType != REALTIME_FRAME_DATA && pstBufRef->bufinfo.stFrameData.p64VirAddr[0]
            && pstBufRef->bufinfo.stFrameData.u32BufSize)
            MI_SYS_Vma_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stFrameData.p64VirAddr[0],
                                     MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stFrameData.u32BufSize));
    }
    MI_SYS_Buf_ReleaseBufref(pstBufRef);
}

static MI_S32 _MI_SYS_IMPL_InputPortFinishBuf(MI_SYS_Buf_Ref_t *pstBufRef)
{
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pstBufRef->pCBData;

    MI_SYS_BUG_ON(494, !pstInputPort);
    MI_SYS_BUG_ON(495, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    DBG_INFO(496, "pstBufAllocation:%px\n", pstBufRef->pstBufAllocation);
    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
    CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    _MI_SYS_IMPL_FlushNReleaseBuf(pstBufRef);
    pstInputPort->u32FinishCnt++;
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_FinishAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    int i;

    MI_SYS_BUG_ON(512, !pstInputTask->pstDevPass || pstInputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    for (i = 0; i < pstInputTask->pstDevPass->u8InputPortNum; i++)
    {
        if (pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i])
            MI_SYS_BUG_ON(526, _MI_SYS_IMPL_InputPortFinishBuf(CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo)));
    }
    CamOsMemCacheFree(&g_miSysInputtaskinfoCachep, pstInputTask);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_CopyBufinfoFromUsr(MI_SYS_BufInfo_t *pstInternalBufInfo, MI_SYS_BufInfo_t *pstUsrBufInfo)
{
    int i;

    pstInternalBufInfo->u64Pts = pstUsrBufInfo->u64Pts;
    pstInternalBufInfo->bEndOfStream = pstUsrBufInfo->bEndOfStream;
    switch (pstInternalBufInfo->eBufType)
    {
        case E_MI_SYS_BUFDATA_RAW:
            if (pstUsrBufInfo->stRawData.u32ContentSize > pstInternalBufInfo->stRawData.u32BufSize)
                return MI_ERR_SYS_ILLEGAL_PARAM;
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
            pstInternalBufInfo->stFrameData.p64VirAddr[0] = pstUsrBufInfo->stFrameData.p64VirAddr[0];
            pstInternalBufInfo->stFrameData.p64VirAddr[1] = pstUsrBufInfo->stFrameData.p64VirAddr[1];
            pstInternalBufInfo->stFrameData.p64VirAddr[2] = pstUsrBufInfo->stFrameData.p64VirAddr[2];
            pstInternalBufInfo->stFrameData.phyAddr[0] = pstUsrBufInfo->stFrameData.phyAddr[0];
            pstInternalBufInfo->stFrameData.phyAddr[1] = pstUsrBufInfo->stFrameData.phyAddr[1];
            pstInternalBufInfo->stFrameData.phyAddr[2] = pstUsrBufInfo->stFrameData.phyAddr[2];
            pstInternalBufInfo->stFrameData.u32Stride[0] = pstUsrBufInfo->stFrameData.u32Stride[0];
            pstInternalBufInfo->stFrameData.u32Stride[1] = pstUsrBufInfo->stFrameData.u32Stride[1];
            pstInternalBufInfo->stFrameData.u32Stride[2] = pstUsrBufInfo->stFrameData.u32Stride[2];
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
            MI_SYS_BUG(595);
            break;
    }
    if (CamOsMemcmp(pstInternalBufInfo, pstUsrBufInfo, sizeof(MI_SYS_BufInfo_t)))
        return MI_ERR_SYS_ILLEGAL_PARAM;
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_UnBindAllChnPasses(MI_SYS_ModDev_t *pstModDev, MI_U16 u16ChnId)
{
    MI_SYS_DevChn_t *pstDevChn;
    MI_S16 s16PassId;
    MI_U8 u8PortId;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    struct CamOsListHead_t *pos, *n;

    MI_SYS_BUG_ON(619, u16ChnId >= pstModDev->u16DevChnNum);
    pstDevChn = &pstModDev->astDevChn[u16ChnId];
    MI_SYS_BUG_ON(622, !pstDevChn);
    MI_SYS_BUG_ON(623, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    for (s16PassId = pstModDev->u8DevPassNum - 1; s16PassId >= 0; s16PassId--)
    {
        pstChnPass = &pstDevChn->astChnPass[s16PassId];
        MI_SYS_BUG_ON(628, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        for (u8PortId = 0; u8PortId < pstChnPass->u8InputPortNum; u8PortId++)
        {
            pstInputPort = &pstChnPass->pstInputPorts[u8PortId];
            MI_SYS_BUG_ON(633, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
            MI_SYS_BUG_ON(634, pstInputPort->pstChnPass != pstChnPass);
            pstOutputPort = pstInputPort->pstBindPeerOutputPort;
            if (pstOutputPort)
            {
                MI_SYS_BUG_ON(640, CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
                _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
                MI_SYS_BUG_ON(642, pstInputPort->pstBindPeerOutputPort);
                MI_SYS_BUG_ON(643, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
            }
        }
        for (u8PortId = 0; u8PortId < pstChnPass->u8OutputPortNum; u8PortId++)
        {
            pstOutputPort = &pstChnPass->pstOutputPorts[u8PortId];
            MI_SYS_BUG_ON(650, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
            MI_SYS_BUG_ON(651, pstOutputPort->pstChnPass->pstDevChn != pstDevChn);
            CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstOutputPort->stBindPeerInputPortList)
            {
                pstInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);
                MI_SYS_BUG_ON(656, !pstInputPort);
                MI_SYS_BUG_ON(657, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
                _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
                MI_SYS_BUG_ON(659, pstInputPort->pstBindPeerOutputPort);
                MI_SYS_BUG_ON(660, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_UnBindAllDevPasses(MI_SYS_ModDev_t *pstModDev)
{
    int i;

    MI_SYS_BUG_ON(671, !pstModDev);
    MI_SYS_BUG_ON(672, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    for (i = 0; (MI_U16)i < pstModDev->u16DevChnNum; i++)
        _MI_SYS_IMPL_UnBindAllChnPasses(pstModDev, i);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    int portId;

    MI_SYS_BUG_ON(690, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(691, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(693, !pstChnBufInfo);
    MI_SYS_BUG_ON(694, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(695, u8PassId >= pstModDev->u8DevPassNum);
    pstDevChn = &pstModDev->astDevChn[u16ChnId];
    MI_SYS_BUG_ON(697, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(699, pstModDev->u8DevPassNum < 1);
    CamOsMemset(pstChnBufInfo, 0, sizeof(mi_sys_ChnBufInfo_t));
    pstChnPass = &pstDevChn->astChnPass[u8PassId];
    MI_SYS_BUG_ON(704, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    for (portId = 0; portId < pstChnPass->u8InputPortNum; portId++)
    {
        pstInputPort = &pstChnPass->pstInputPorts[portId];
        pstChnBufInfo->au16InputPortBufPendingCnt[portId] = CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt) + CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt);
    }
    pstChnBufInfo->u8InputPortNum = pstChnPass->u8InputPortNum;
    MI_SYS_BUG_ON(715, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    for (portId = 0; portId < pstChnPass->u8OutputPortNum; portId++)
    {
        pstOutputPort = &pstChnPass->pstOutputPorts[portId];
        pstChnBufInfo->au16OutputPortBufInUsrFIFONum[portId] = pstOutputPort->u8UsrFifoCount;
        pstChnBufInfo->au16OutputPortBufUsrLockedNum[portId] = CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt);
        pstChnBufInfo->au16OutputPortBufHoldbySelf[portId] = CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt);
        pstChnBufInfo->au16OutputPortBufTotalInUsedNum[portId] = CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf);
    }
    pstChnBufInfo->u8OutputPortNum = pstChnPass->u8OutputPortNum;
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
    MI_SYS_BufHandleIdrData_t *pstHandleData, *pstDupHandleData;
    MI_S32 ret;

    DBG_ENTER(754, "");
    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&g_miSysBufHandleIdr, srcBufHandle);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(761, "BufHandle error %d\n", srcBufHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT && pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
    {
        DBG_EXIT_ERR(768, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDupHandleData = CamOsMemCacheAlloc(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep);
    if (!pstDupHandleData)
    {
        DBG_EXIT_ERR(776, "\n");
        return MI_ERR_SYS_NOMEM;
    }
    CamOsMemcpy(pstDupHandleData, pstHandleData, sizeof(MI_SYS_BufHandleIdrData_t));
    pstDupHandleData->pstBufRef = MI_SYS_Buf_DupBufref(pstHandleData->pstBufRef, pstHandleData->pstBufRef->onRelCB, pstHandleData->pstBufRef->pCBData,
                                                       pstHandleData->pstBufRef->u16ChannelId);
    if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
    {
        MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pstHandleData->pstBufRef->pCBData;

        CamOsAtomicIncReturn(&pstOutputPort->usrLockedBufCnt);
    }
    if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
    {
        MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pstHandleData->pstBufRef->pCBData;

        CamOsAtomicIncReturn(&pstInputPort->usrLockedInjectBufCnt);
    }
    if (pstDupHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
    {
        ret = MI_SYS_Vma_MmapToUserVirAddr(pstDupHandleData->pstBufRef, TRUE);
        if (ret != MI_SUCCESS)
        {
            MI_SYS_Buf_ReleaseBufref(pstDupHandleData->pstBufRef);
            CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, pstDupHandleData);
            *pDupTargetBufHandle = MI_SYS_INVALID_BUF_HANDLE;
            DBG_EXIT_ERR(792, "ret = %d\n", ret);
            return ret;
        }
    }
    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    if (pstDupHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
        *pDupTargetBufHandle = CamOsIdrAlloc(&g_miSysBufHandleIdr, pstDupHandleData, 0x2000, 0x3fff);
    else if (pstDupHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
        *pDupTargetBufHandle = CamOsIdrAlloc(&g_miSysBufHandleIdr, pstDupHandleData, 0x40, 0x1fff);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    if ((MI_S32)*pDupTargetBufHandle < 0)
    {
        MI_SYS_Vma_UnMmapUserVirAddr(pstDupHandleData->pstBufRef, FALSE);
        MI_SYS_Buf_ReleaseBufref(pstDupHandleData->pstBufRef);
        CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, pstDupHandleData);
        DBG_EXIT_ERR(817, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDupHandleData->BufHandle = *pDupTargetBufHandle;
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_ADD(&pstDupHandleData->list, &g_miSysUserGetbufInfoList);
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
    return MI_SUCCESS;
}

void _MI_SYS_IMPL_UserPutInputPortBufRefCB(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(852, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    val = CamOsAtomicDecReturn(&pstInputPort->usrLockedInjectBufCnt);
    MI_SYS_BUG_ON(856, val < 0);
    CamOsConditionWakeUpAll(&pstInputPort->inputBufCntWaitqueue);
}

void _MI_SYS_IMPL_OutputUsrBufOnBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pCBData;

    MI_SYS_BUG_ON(865, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    val = CamOsAtomicDecReturn(&pstOutputPort->usrLockedBufCnt);
    MI_SYS_BUG_ON(870, val < 0);
}

MI_S32 MI_SYS_IMPL_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void **ppBufHandle, MI_BOOL bCache, MI_BOOL bFlushCache)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_BufHandleIdrData_t *phBufIdrData;

    phBufIdrData = CamOsMemCacheAlloc(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep);
    if (!phBufIdrData)
    {
        DBG_ERR(882, "Malloc BufIdr Faild\n");
        return MI_ERR_SYS_NOMEM;
    }
    DBG_INFO(886, "pstBufInfo:%px\n", pstBufInfo);
    pstBufRef = CAM_OS_CONTAINER_OF(pstBufInfo, MI_SYS_Buf_Ref_t, bufinfo);
    phBufIdrData->eBufType = E_MI_SYS_IDR_BUF_TYPE_MMAP_TO_USER_SPACE;
    phBufIdrData->pstBufRef = pstBufRef;
    phBufIdrData->miSysDrvHandle = miSysDrvHandle;
    phBufIdrData->v2BufInfo = 0;
    if (MI_SYS_Vma_MmapBufToUser(pstBufRef, bCache, bFlushCache))
    {
        CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, phBufIdrData);
        DBG_ERR(898, "Mmap To User Vir Addr Faild\n");
        return MI_ERR_SYS_FAILED;
    }
    *ppBufHandle = phBufIdrData;
    DBG_INFO(903, "ppBufHandle:%px\n", *ppBufHandle);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache)
{
    MI_SYS_BufHandleIdrData_t *pstBufHandleData = (MI_SYS_BufHandleIdrData_t *)pBufHandle;

    DBG_INFO(912, "pstBufHandleData:%px\n", pstBufHandleData);
    MI_SYS_BUG_ON(913, pstBufHandleData->miSysDrvHandle != miSysDrvHandle);
    MI_SYS_BUG_ON(914, pstBufHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_MMAP_TO_USER_SPACE);
    if (MI_SYS_Vma_MunmapBufToUser(pstBufHandleData->pstBufRef, bFlushCache))
    {
        DBG_ERR(918, "unmmap buf to user faild\n");
        return MI_ERR_SYS_FAILED;
    }
    *ppstBufInfo = &pstBufHandleData->pstBufRef->bufinfo;
    DBG_INFO(923, "bufinfo:0x%x\n", *ppstBufInfo);
    CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, pstBufHandleData);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_CheckInputOutputBindCoherence(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_S32 find = FALSE;
    struct CamOsListHead_t *pos;
    MI_SYS_InputPort_t *pstInputportCur;

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        pstInputportCur = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);
        if (pstInputPort == pstInputportCur)
        {
            MI_SYS_BUG_ON(943, pstInputportCur->pstBindPeerOutputPort != pstOutputPort);
            find = TRUE;
            break;
        }
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    MI_SYS_BUG_ON(949, !find);
    return find;
}

static void _mi_sys_InitBufExtraConf(MI_SYS_FrameBufExtraConfig_t *pstFrameBufExtConf)
{
    pstFrameBufExtConf->u16BufHAlignment = 2;
    pstFrameBufExtConf->u16BufVAlignment = 1;
    pstFrameBufExtConf->bClearPadding = FALSE;
    pstFrameBufExtConf->u16BufChromaAlignment = 1;
    pstFrameBufExtConf->u16BufCompressAlignment = 1;
    pstFrameBufExtConf->u16BufExtraSize = 0;
}

static void _MI_SYS_IMPL_SetPortBufName(MI_SYS_DevChn_t *pstDevChn, void *pstPort, MI_U8 type)
{
    MI_U8 *name;
    char modStr[20];

    MI_SYS_BUG_ON(972, !pstDevChn || !pstPort);
    MI_COMMON_ModuleIdToPrefixName(pstDevChn->pstModDev->eModuleId, modStr);
    if (type == 0)
    {
        name = ((MI_SYS_InputPort_t *)pstPort)->u8PortBufName;
        CamOsSnprintf(name, 16, "%s%d-%s%d-%d", modStr + CamOsStrlen("mi_"), pstDevChn->pstModDev->u8DevId, "in", pstDevChn->u16ChannelId, ((MI_SYS_InputPort_t *)pstPort)->u8PortId);
    }
    else
    {
        name = ((MI_SYS_OutputPort_t *)pstPort)->u8PortBufName;
        CamOsSnprintf(name, 16, "%s%d-%s%d-%d", modStr + CamOsStrlen("mi_"), pstDevChn->pstModDev->u8DevId, "out", pstDevChn->u16ChannelId, ((MI_SYS_OutputPort_t *)pstPort)->u8PortId);
    }
}

static void _MI_SYS_IMPL_InitUserPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    CamOsMemset(pstInputPort, 0, sizeof(MI_SYS_InputPort_t));
    pstInputPort->u32MagicNumber = __MI_SYS_INPUTPORT_MAGIC_NUM__;
    pstInputPort->bVirtualUserPort = TRUE;
    pstInputPort->bPortPrepared = TRUE;
    pstInputPort->bPortEnable = TRUE;
    pstInputPort->pstBindPeerOutputPort = pstOutputPort;
    MI_SYS_Frc_InitInputPort(pstInputPort);
}

static MI_S32 _MI_SYS_IMPL_DeInitUserPort(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(1007, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    CamOsMemset(pstInputPort, 0, sizeof(MI_SYS_InputPort_t));
    return MI_SUCCESS;
}

static void _MI_SYS_IMPL_InitInputPort(MI_SYS_ChnPass_t *pstChnPass, MI_U8 u8PortIndex, MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(1016, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1017, u8PortIndex >= pstChnPass->u8InputPortNum);
    CamOsMemset(pstInputPort, 0, sizeof(MI_SYS_InputPort_t));
    MI_SYS_Buf_InitBufQueue(&pstInputPort->stDrvBkRefFifoQueue, pstChnPass->pstDevChn->pstModDev->eModuleId, E_MI_SYS_QUEUE_ID_DRIVER_BACK_REF,
                            pstChnPass->pstDevChn->pstModDev->u8DevId, pstChnPass->pstDevChn->u16ChannelId, pstChnPass->u8PassId, u8PortIndex, 0);
    MI_SYS_Buf_InitBufQueue(&pstInputPort->stDumpBindInBufQueue, pstChnPass->pstDevChn->pstModDev->eModuleId, E_MI_SYS_QUEUE_ID_BIND_INPUT,
                            pstChnPass->pstDevChn->pstModDev->u8DevId, pstChnPass->pstDevChn->u16ChannelId, pstChnPass->u8PassId, u8PortIndex, 0);
    MI_SYS_Buf_InitBufQueue(&pstInputPort->stDumpInjectBufQueue, pstChnPass->pstDevChn->pstModDev->eModuleId, E_MI_SYS_QUEUE_ID_USR_INJECT,
                            pstChnPass->pstDevChn->pstModDev->u8DevId, pstChnPass->pstDevChn->u16ChannelId, pstChnPass->u8PassId, u8PortIndex, 0);
    pstInputPort->pstBindPeerOutputPort = NULL;
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->stBindRelationShipList);
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->cur_working_input_queue);
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->direct_input_queue);
    pstInputPort->u32MagicNumber = __MI_SYS_INPUTPORT_MAGIC_NUM__;
    pstInputPort->bPortEnable = FALSE;
    pstInputPort->bPortPrepared = FALSE;
    pstInputPort->u8PortId = u8PortIndex;
    pstInputPort->u64SidebandMsg = 0;
    pstInputPort->pstCusBufAllocator = NULL;
    pstInputPort->bEnableUserPicture = FALSE;
    pstInputPort->bVirtualUserPort = FALSE;
    pstInputPort->u8DrvBkRefFifoDepth = 0;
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

static void _MI_SYS_IMPL_FlushUsrLockedBufsByPort(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_IDR_BUF_TYPE_e eBufHandleType)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData, *pstHandleDataTmp;
    struct CamOsListHead_t RemoveList;

    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    CAM_OS_INIT_LIST_HEAD(&RemoveList);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &g_miSysUserGetbufInfoList, list)
    {
        if (pstHandleData->stChnPort.eModId == eModuleId && pstHandleData->stChnPort.u32DevId == u32DevId && pstHandleData->stChnPort.u32ChnId == u32ChnId
            && pstHandleData->stChnPort.u32PortId == u32PortId && pstHandleData->eBufType == eBufHandleType)
        {
            pstHandleData->u8ExtraFlags |= MI_SYS_HANDLE_FLAG_REMOVED;
            CAM_OS_LIST_DEL(&pstHandleData->list);
            CAM_OS_LIST_ADD(&pstHandleData->list, &RemoveList);
        }
    }
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &RemoveList, list)
    {
        MI_S32 s32Ret;

        CAM_OS_LIST_DEL(&pstHandleData->list);
        if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
        {
            if (pstHandleData->pstUserPictureWorkThreadInfo)
                s32Ret = MI_SYS_IMPL_DisableUserPicture(pstHandleData->BufHandle);
            else
                s32Ret = MI_SYS_IMPL_ChnInputPortPutBuf(pstHandleData->BufHandle, NULL, TRUE);
            if (s32Ret)
                DBG_ERR(1108, "user input buf not free moude[%d] dev[%d] ChnId[%d] portId[%d]\n", pstHandleData->stChnPort.eModId, pstHandleData->stChnPort.u32DevId,
                        pstHandleData->stChnPort.u32ChnId, pstHandleData->stChnPort.u32PortId);
        }
        else if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
        {
            s32Ret = MI_SYS_IMPL_ChnOutputPortPutBuf(pstHandleData->BufHandle);
            if (s32Ret)
                DBG_ERR(1117, "user output buf not free moude[%d] dev[%d] ChnId[%d] portId[%d]\n", pstHandleData->stChnPort.eModId, pstHandleData->stChnPort.u32DevId,
                        pstHandleData->stChnPort.u32ChnId, pstHandleData->stChnPort.u32PortId);
        }
    }
}

MI_S32 _MI_SYS_IMPL_DeInitInputPort(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_Buf_Ref_t *pstBufRef, *pstBufTmp;
    struct CamOsListHead_t *pos, *q;

    MI_SYS_BUG_ON(1130, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1131, !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1133, !pstInputPort->pstDevPass || pstInputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1135, !pstInputPort->pstChnPass->pstDevChn || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(1137, !pstInputPort->pstChnPass->pstDevChn->pstModDev || pstInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1139, pstInputPort->u8PortId >= pstInputPort->pstChnPass->u8InputPortNum);
    MI_SYS_BUG_ON(1140, pstInputPort->pstBindPeerOutputPort);
    pstInputPort->bPortEnable = FALSE;
    pstInputPort->bPortPrepared = FALSE;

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

    while ((pstBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstInputPort->stDrvBkRefFifoQueue)) != NULL)
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    MI_SYS_Buf_DeinitBufQueue(&pstInputPort->stDrvBkRefFifoQueue);
    while ((pstBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstInputPort->stDumpBindInBufQueue)) != NULL)
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    MI_SYS_Buf_DeinitBufQueue(&pstInputPort->stDumpBindInBufQueue);
    while ((pstBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstInputPort->stDumpInjectBufQueue)) != NULL)
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    MI_SYS_Buf_DeinitBufQueue(&pstInputPort->stDumpInjectBufQueue);

    CamOsTsemDown(&pstInputPort->pstDevPass->input_task_semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &pstInputPort->pstDevPass->input_working_tasklist)
    {
        CAM_OS_LIST_DEL(pos);
        _MI_SYS_IMPL_FinishAndReleaseInputTask(CAM_OS_CONTAINER_OF(pos, mi_sys_InternalChnInputTaskInfo_t, list_in_work_queue));
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->input_task_semlock);
    CamOsTsemDown(&pstInputPort->pstDevPass->lazzy_rewind_inputtask_semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &pstInputPort->pstDevPass->lazzy_rewind_inputtask_list)
    {
        CAM_OS_LIST_DEL(pos);
        _MI_SYS_IMPL_FinishAndReleaseInputTask(CAM_OS_CONTAINER_OF(pos, mi_sys_InternalChnInputTaskInfo_t, list_in_work_queue));
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->lazzy_rewind_inputtask_semlock);

    if (CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt) > 0)
        DBG_WRN(1204, "usrInputPortBufQueuePipeInBufCnt[%u] curWorkingQ_cnt[%u] workingTask_cnt[%u] lazzyRewindTask_cnt[%u]\n",
                CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt), MI_SYS_Pass_GetCurWorkingFifoInputQueueCnt(pstInputPort),
                MI_SYS_Pass_GetWorkingInputTaskCnt(pstInputPort), MI_SYS_Pass_GetLazzyRewindInputTaskCnt(pstInputPort));
    if (CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt))
    {
        _MI_SYS_IMPL_FlushUsrLockedBufsByPort(pstInputPort->pstDevPass->pstModDev->eModuleId, pstInputPort->pstDevPass->pstModDev->u8DevId,
                                              pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId, E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT);
        MI_SYS_BUG_ON(1219, CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt));
    }
    MI_SYS_BUG_ON(1222, CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt));
    MI_SYS_BUG_ON(1223, CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt));
    if (pstInputPort->pstCusBufAllocator)
        pstInputPort->pstCusBufAllocator->ops->OnUnref(pstInputPort->pstCusBufAllocator);
    CamOsConditionDeinit(&pstInputPort->inputBufCntWaitqueue);
    CamOsConditionDeinit(&pstInputPort->stTcondWaitBufClear);
    CamOsTsemDeinit(&pstInputPort->stPortSateSemlock);
    return MI_SUCCESS;
}

MI_S32 _MI_SYS_IMPL_DeInitOutputPort(struct MI_SYS_OutputPort_s *pstOutputPort)
{
    MI_SYS_Buf_Ref_t *pstBufRef;

    MI_SYS_BUG_ON(1242, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1243, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1245, !pstOutputPort->pstDevPass || pstOutputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1247, !pstOutputPort->pstChnPass->pstDevChn || pstOutputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(1249, !pstOutputPort->pstChnPass->pstDevChn->pstModDev || pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1251, pstOutputPort->u8PortId >= pstOutputPort->pstChnPass->u8OutputPortNum);

    while ((pstBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stUsrGetFifoBufQueue)) != NULL)
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    MI_SYS_Buf_DeinitBufQueue(&pstOutputPort->stUsrGetFifoBufQueue);
    while ((pstBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stDrvBkRefFifoQueue)) != NULL)
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    if (CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt))
    {
        _MI_SYS_IMPL_FlushUsrLockedBufsByPort(pstOutputPort->pstDevPass->pstModDev->eModuleId, pstOutputPort->pstDevPass->pstModDev->u8DevId,
                                              pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId, E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT);
        if (CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt))
            DBG_ERR(1277, "Modid:%d, Devid:%d, ChnId:%d, Portid%d, usrLockedBufCnt:%d no zero\n", pstOutputPort->pstDevPass->pstModDev->eModuleId,
                    pstOutputPort->pstDevPass->pstModDev->u8DevId, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId,
                    CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt));
    }
    MI_SYS_Buf_DeinitBufQueue(&pstOutputPort->stDrvBkRefFifoQueue);
    if (pstOutputPort->pstCusBufAllocator)
        pstOutputPort->pstCusBufAllocator->ops->OnUnref(pstOutputPort->pstCusBufAllocator);
    if (pstOutputPort->pstOutputBufAllocator)
    {
        MI_SYS_GlobalPrivPoolConfig_t stGlobalPrivPoolConf;

        CamOsMemset(&stGlobalPrivPoolConf, 0, sizeof(MI_SYS_GlobalPrivPoolConfig_t));
        stGlobalPrivPoolConf.eConfigType = E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL;
        stGlobalPrivPoolConf.bCreate = FALSE;
        stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.eModule = pstOutputPort->pstDevPass->pstModDev->eModuleId;
        stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.u32Devid = pstOutputPort->pstDevPass->pstModDev->u8DevId;
        stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.u32Channel = pstOutputPort->pstChnPass->pstDevChn->u16ChannelId;
        stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.u32Port = pstOutputPort->u8PortId;
        stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.u32PrivateHeapSize = 0;
        MI_SYS_Mma_ConfigPrivatePool(&stGlobalPrivPoolConf, 0);
        pstOutputPort->pstOutputBufAllocator = NULL;
    }
    if (pstOutputPort->pstPollFile)
        MI_COMMON_ReleasePollFd(&pstOutputPort->pstPollFile);
    if (pstOutputPort->pstUserPort)
    {
        _MI_SYS_IMPL_DeInitUserPort(pstOutputPort->pstUserPort);
        CamOsMemRelease(pstOutputPort->pstUserPort);
        pstOutputPort->pstUserPort = NULL;
    }
    CamOsTsemDeinit(&pstOutputPort->stCusBufAllocatorSemlock);
    CamOsTsemDeinit(&pstOutputPort->stBindedInputListSemlock);
    CamOsTsemDeinit(&pstOutputPort->stReservedSemlock);
    CamOsTsemDeinit(&pstOutputPort->stPortSateSemlock);
    CamOsConditionDeinit(&pstOutputPort->stTcondWaitBufClear);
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
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SYS_BUG_ON(1341, !pstOutputPort || !pstInputPort || !pstBindParam);
    MI_SYS_BUG_ON(1342, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1343, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    eBindTypeMask = pstBindParam->eBindType;
    if (!bInternalBind && pstOutputPort->pstChnPass->pstDevChn == pstInputPort->pstChnPass->pstDevChn)
    {
        DBG_ERR(1348, "Same Channel\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstOutputPort->u8UsrFifoCount && eBindTypeMask != E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        pstOutputPort->u8UsrFifoCount = 0;
        DBG_WRN(1355, "Not frame mode, eBindTypeMask = %d, set user depth 0.\n", eBindTypeMask);
    }
    CamOsMemset(&stChnInputPort, 0, sizeof(stChnInputPort));
    CamOsMemset(&stChnOutputPort, 0, sizeof(stChnOutputPort));
    CamOsMemset(&stOutputPortBindCaps, 0, sizeof(stOutputPortBindCaps));
    CamOsMemset(&stInputPortBindCaps, 0, sizeof(stInputPortBindCaps));
    CamOsMemset(&stBindSetting, 0, sizeof(stBindSetting));

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    if (!CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList))
    {
        DBG_INFO(1369, "Port %px\n", pstInputPort->pstBindPeerOutputPort);
        MI_SYS_BUG_ON(1370, !pstInputPort->pstBindPeerOutputPort);
        if (pstInputPort->pstBindPeerOutputPort == pstOutputPort)
        {
            if (pstInputPort->eBindType & eBindTypeMask)
            {
                CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
                return MI_SUCCESS;
            }
            DBG_ERR(1377, "Chn Already Bind in another eBindType!\n");
        }
        else
        {
            DBG_ERR(1383, "Chn Already Bind in another InputPort & OutputPort!\n");
        }
        DBG_ERR(1388, "InputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d & Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d, eBindType=%d\n",
                pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstInputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
                pstInputPort->pstChnPass->u8PassId, pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId,
                pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
                pstOutputPort->pstChnPass->u8PassId, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId,
                pstInputPort->eBindType);
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(1403, pstInputPort->pstBindPeerOutputPort);

    pstOutputPortDevPass = pstOutputPort->pstDevPass;
    pstInputPortDevPass = pstInputPort->pstDevPass;

    stChnInputPort.eModId = pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
    stChnInputPort.u8DevId = pstInputPort->pstChnPass->pstDevChn->pstModDev->u8DevId;
    stChnInputPort.u16ChnId = pstInputPort->pstChnPass->pstDevChn->u16ChannelId;
    stChnInputPort.u8PortId = pstInputPort->u8PortId;
    stChnInputPort.u8PassId = pstInputPort->pstChnPass->u8PassId;

    stChnOutputPort.eModId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
    stChnOutputPort.u8DevId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId;
    stChnOutputPort.u16ChnId = pstOutputPort->pstChnPass->pstDevChn->u16ChannelId;
    stChnOutputPort.u8PortId = pstOutputPort->u8PortId;
    stChnOutputPort.u8PassId = pstOutputPort->pstChnPass->u8PassId;

    pstOutputPortDevPass->stPassOpsInfo.OnGetOutputPortBindCapability(pstOutputPort->pstChnPass->pstDevChn->pstModDev, &stChnOutputPort, &stChnInputPort,
                                                                      &stOutputPortBindCaps, pstOutputPortDevPass->pstModDev->pUsrData);
    pstInputPortDevPass->stPassOpsInfo.OnGetInputPortBindCapability(pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnInputPort, &stChnOutputPort,
                                                                    &stInputPortBindCaps, pstInputPortDevPass->pstModDev->pUsrData);

    eBindTypeMaskFiltered = _MI_SYS_IMPL_FilterBindTypePossibilityMask_NoLock(pstInputPort, pstOutputPort, eBindTypeMask, stOutputPortBindCaps.u16ExtSupportedParallelBindMode);
    if (!eBindTypeMaskFiltered)
    {
        DBG_ERR(1430, "BindTypeMask not supported %08x\n", eBindTypeMask);
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        return MI_ERR_SYS_BUSY;
    }

    stBindSetting.u16BindMode = stOutputPortBindCaps.u16ExtSupportedBindMode & stInputPortBindCaps.u16ExtSupportedBindMode;
    stBindSetting.u16HPixelAlignment = _MI_SYS_IMPL_Lcm(stOutputPortBindCaps.u16HPixelAlignment, stInputPortBindCaps.u16HPixelAlignment);
    stBindSetting.u16VPixelAlignment = _MI_SYS_IMPL_Lcm(stOutputPortBindCaps.u16VPixelAlignment, stInputPortBindCaps.u16VPixelAlignment);
    stBindSetting.u16PitchAlignment = _MI_SYS_IMPL_Lcm(stOutputPortBindCaps.u16PitchAlignment, stInputPortBindCaps.u16PitchAlignment);
    stBindSetting.u16BindMode &= eBindTypeMaskFiltered;
    if (!stBindSetting.u16BindMode)
    {
        DBG_ERR(1449,
                "Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d supported bindmask%u[org output%08x, org input%08x],Orignal Proposed BindType%08x, "
                "Filtered BindType%08x\n",
                pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
                pstOutputPort->pstChnPass->u8PassId, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId,
                stBindSetting.u16BindMode, stOutputPortBindCaps.u16ExtSupportedBindMode, stInputPortBindCaps.u16ExtSupportedBindMode, eBindTypeMask,
                eBindTypeMaskFiltered);
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        return MI_ERR_SYS_NOT_SUPPORT;
    }

    eBindType_tmp = pstInputPort->eBindType;
    pstInputPort->stBindParam = *pstBindParam;
    if (stBindSetting.u16BindMode & E_MI_SYS_BIND_TYPE_REALTIME)
    {
        stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_REALTIME;
        pstInputPort->eBindType = E_MI_SYS_BIND_TYPE_REALTIME;
    }
    else if (stBindSetting.u16BindMode & E_MI_SYS_BIND_TYPE_HW_RING)
    {
        stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_HW_RING;
        pstInputPort->eBindType = E_MI_SYS_BIND_TYPE_HW_RING;
    }
    else if (stBindSetting.u16BindMode & E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        pstInputPort->eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    }
    else if (stBindSetting.u16BindMode & E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
    {
        stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
        pstInputPort->eBindType = E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
    }
    else
    {
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        MI_SYS_BUG(1487);
        return MI_ERR_SYS_BUSY;
    }
    MI_SYS_Frc_StopReceivedFrame(pstInputPort);
    pstInputPort->pstDevPass->last_async_wakeup_event_NS = mi_sys_get_boot_time_in_ns();
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

    if ((eBindType_tmp == E_MI_SYS_BIND_TYPE_FRAME_BASE || eBindType_tmp == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
        && (stBindSetting.u16BindMode & E_MI_SYS_BIND_TYPE_REALTIME))
    {
        MI_SYS_IMPL_FlushInputPortTasks(pstInputPort, __FUNCTION__);
        MI_SYS_IMPL_FlushRealTimeOutputBuf(pstOutputPort, __FUNCTION__);
    }
    if (pstInputPortDevPass->stPassOpsInfo.OnBindInputPort)
    {
        s32Ret = pstInputPortDevPass->stPassOpsInfo.OnBindInputPort(pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnInputPort, &stChnOutputPort,
                                                                    &stBindSetting, pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
        if (s32Ret)
        {
            DBG_ERR(1513, "OnBindInputPort fail,for eModuleId%d, DevId%d, PassId%d, ChnId%d, Port%d, s32Ret = 0x%x\n",
                    pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstInputPort->pstDevPass->pstModDev->u8DevId, pstInputPort->pstDevPass->u8PassId,
                    pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId, s32Ret);
            pstInputPort->eBindType = eBindType_tmp;
            MI_SYS_Frc_StartReceivedFrame(pstInputPort);
            return s32Ret;
        }
    }
    if (pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPort)
    {
        s32Ret = pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPort(pstOutputPort->pstChnPass->pstDevChn->pstModDev, &stChnOutputPort, &stChnInputPort,
                                                                      &stBindSetting, pstOutputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
        if (s32Ret)
        {
            DBG_ERR(1527, "OnBindOutputPort fail,for eModuleId%d, DevId%d, PassId%d, ChnId%d, Port%d, s32Ret = 0x%x\n",
                    pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstDevPass->pstModDev->u8DevId, pstOutputPort->pstDevPass->u8PassId,
                    pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId, s32Ret);
            if (pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPort)
                pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPort(pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnInputPort, &stChnOutputPort,
                                                                     pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
            pstInputPort->eBindType = eBindType_tmp;
            MI_SYS_Frc_StartReceivedFrame(pstInputPort);
            return s32Ret;
        }
        g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstOutputPort->pstChnPass->pstDevChn->pstModDev, 0, 0, FALSE);
    }

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    CAM_OS_LIST_ADD(&pstInputPort->stBindRelationShipList, &pstOutputPort->stBindPeerInputPortList);
    pstInputPort->pstBindPeerOutputPort = pstOutputPort;
    MI_SYS_InferGraph_OnBind(pstInputPort, pstOutputPort);
    pstInputPort->bBindValid = TRUE;
    pstInputPort->stFrcAttr.eType = E_MI_SYS_FRC_TYPE_PIPELINE;
    MI_SYS_Frc_StartReceivedFrame(pstInputPort);
    DBG_KMSG(1551, "InputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d & Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d already binded as %d\n",
             pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstInputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
             pstInputPort->pstChnPass->u8PassId, pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId,
             pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
             pstOutputPort->pstChnPass->u8PassId, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId, pstInputPort->eBindType);
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

    if (pstInputPortDevPass->stPassOpsInfo.OnBindInputPortPost)
        pstInputPortDevPass->stPassOpsInfo.OnBindInputPortPost(pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnInputPort, &stChnOutputPort,
                                                               &stBindSetting, pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    if (pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPortPost)
        pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPortPost(pstOutputPort->pstChnPass->pstDevChn->pstModDev, &stChnOutputPort, &stChnInputPort,
                                                                 &stBindSetting, pstOutputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    if (!pstOutputPortDevPass->u8InputPortNum && (stBindSetting.u16BindMode & E_MI_SYS_BIND_TYPE_REALTIME))
        pstOutputPortDevPass->bAsyncOutRealtime = TRUE;
    if (!pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevInputPortNum)
    {
        pstOutputPort->pstDevPass->bNewEvent = TRUE;
        CamOsConditionWakeUpAll(&pstOutputPort->pstDevPass->output_thread_waitqueue);
    }
    DBG_EXIT_OK(1596, "");
    return MI_SUCCESS;
}

void MI_SYS_IMPL_FlushRealTimeOutputBuf(MI_SYS_OutputPort_t *pstOutputPort, const char *caller)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_ChnPass_t *pstChnPass;

    MI_SYS_BUG_ON(1605, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    pstChnPass = pstOutputPort->pstChnPass;
    MI_SYS_BUG_ON(1608, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevPass = pstChnPass->pstDevPass;
    MI_SYS_BUG_ON(1611, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1612, pstDevPass != pstOutputPort->pstDevPass);
    while (1)
    {
        CamOsConditionTimedWait(&pstOutputPort->stTcondWaitBufClear, !CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt), 1000);
        if (!CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt))
            break;
        DBG_ERR(1620, "[waiting channnel taskdone not finished in one seconds[caller:%s], will keep waiting !\nmodule id[%u] dev id[%u] pass id[%u] channel id[%d] port id[%u]! workingTask[%u] FinishTask[%u]\n",
                caller, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstChnPass->pstDevPass->u8PassId,
                pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId, MI_SYS_Pass_GetWorkingOutputTaskCnt(pstOutputPort),
                MI_SYS_Pass_GetFinishedOutputTaskCnt(pstOutputPort));
    }
}

MI_S32 _MI_SYS_IMPL_UnBindChannelPort(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_U8 u8PortId;
    mi_sys_BindChnPort_t stChnInputPort;
    mi_sys_BindChnPort_t stChnOutputPort;
    MI_SYS_InputPort_t *pstCur = NULL;
    struct CamOsListHead_t *pos;
    MI_SYS_DevPass_t *pstOutputPortDevPass, *pstInputPortDevPass;
    MI_SYS_OutputPort_t *pstOutputPorttmp;
    MI_SYS_Buf_Ref_t *pstBufRef, *pstBufTmp;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SYS_BUG_ON(1649, !pstOutputPort || !pstInputPort);
    DBG_KMSG(1651, "InputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d & Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d unbind\n",
             pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstInputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
             pstInputPort->pstChnPass->u8PassId, pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId,
             pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
             pstOutputPort->pstChnPass->u8PassId, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId);
    MI_SYS_BUG_ON(1659, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1660, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    if (CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList))
    {
        MI_SYS_BUG_ON(1666, pstInputPort->pstBindPeerOutputPort);
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        pstCur = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);
        MI_SYS_BUG_ON(1675, pstCur->pstBindPeerOutputPort != pstOutputPort);
        if (pstCur == pstInputPort)
            break;
    }
    if (pstCur != pstInputPort)
    {
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    CamOsMemset(&stChnInputPort, 0, sizeof(stChnInputPort));
    CamOsMemset(&stChnOutputPort, 0, sizeof(stChnOutputPort));
    stChnInputPort.eModId = pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
    stChnInputPort.u8DevId = pstInputPort->pstChnPass->pstDevChn->pstModDev->u8DevId;
    stChnInputPort.u16ChnId = pstInputPort->pstChnPass->pstDevChn->u16ChannelId;
    stChnInputPort.u8PortId = pstInputPort->u8PortId;
    stChnInputPort.u8PassId = pstInputPort->pstChnPass->u8PassId;

    stChnOutputPort.eModId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
    stChnOutputPort.u8DevId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId;
    stChnOutputPort.u16ChnId = pstOutputPort->pstChnPass->pstDevChn->u16ChannelId;
    stChnOutputPort.u8PortId = pstOutputPort->u8PortId;
    stChnOutputPort.u8PassId = pstOutputPort->pstChnPass->u8PassId;

    pstInputPortDevPass = pstInputPort->pstDevPass;
    pstOutputPortDevPass = pstOutputPort->pstDevPass;
    pstInputPort->bBindValid = FALSE;
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    DBG_KMSG(1704, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", stChnInputPort.eModId, stChnInputPort.u8DevId, stChnInputPort.u16ChnId,
             stChnInputPort.u8PortId, stChnOutputPort.eModId, stChnOutputPort.u8DevId, stChnOutputPort.u16ChnId, stChnOutputPort.u8PortId);

    if (pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPort)
    {
        s32Ret = pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPort(pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnInputPort, &stChnOutputPort,
                                                                      pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
        if (s32Ret)
        {
            pstInputPort->bBindValid = TRUE;
            DBG_ERR(1715, "OnUnBindInputPort fail,for eModuleId%d, DevId%d, PassId%d, ChnId%d, Port%d, s32Ret = 0x%x\n",
                    pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstInputPort->pstDevPass->pstModDev->u8DevId, pstInputPort->pstDevPass->u8PassId,
                    pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId, s32Ret);
            return s32Ret;
        }
    }
    if (pstOutputPortDevPass->stPassOpsInfo.OnUnBindOutputPort)
    {
        s32Ret = pstOutputPortDevPass->stPassOpsInfo.OnUnBindOutputPort(pstOutputPort->pstChnPass->pstDevChn->pstModDev, &stChnOutputPort, &stChnInputPort,
                                                                        pstOutputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
        if (s32Ret)
        {
            pstInputPort->bBindValid = TRUE;
            DBG_ERR(1730, "OnUnBindOutputPort fail,for eModuleId%d, DevId%d, PassId%d, ChnId%d, Port%d, s32Ret = 0x%x\n",
                    pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstDevPass->pstModDev->u8DevId, pstOutputPort->pstDevPass->u8PassId,
                    pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId, s32Ret);
            return s32Ret;
        }
    }
    if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        MI_SYS_IMPL_FlushRealTimeOutputBuf(pstOutputPort, __FUNCTION__);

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
        for (u8PortId = 0; u8PortId < pstInputPort->pstChnPass->u8OutputPortNum; u8PortId++)
        {
            pstOutputPorttmp = &pstInputPort->pstChnPass->pstOutputPorts[u8PortId];
            if (pstOutputPorttmp)
                MI_SYS_IMPL_FlushRealTimeOutputBuf(pstOutputPorttmp, __FUNCTION__);
        }
    }

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    pstInputPort->pstBindPeerOutputPort = NULL;
    CAM_OS_LIST_DEL(&pstInputPort->stBindRelationShipList);
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->stBindRelationShipList);
    MI_SYS_InferGraph_OnUnBind(pstInputPort, pstOutputPort);
    DBG_KMSG(1789, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", stChnInputPort.eModId, stChnInputPort.u8DevId, stChnInputPort.u16ChnId,
             stChnInputPort.u8PortId, stChnOutputPort.eModId, stChnOutputPort.u8DevId, stChnOutputPort.u16ChnId, stChnOutputPort.u8PortId);
    MI_SYS_Frc_ResetInputPort(pstInputPort);
    if (CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
        MI_SYS_Frc_ResetOutputPort(pstOutputPort);
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

    if (pstInputPort->pstChnPass->pstDevChn != pstOutputPort->pstChnPass->pstDevChn
        && (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        && CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
        MI_SYS_IMPL_FlushRealTimeOutputBuf(pstOutputPort, __FUNCTION__);

    if (pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPortPost)
        pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPortPost(pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnInputPort, &stChnOutputPort,
                                                                 pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    if (pstOutputPortDevPass->stPassOpsInfo.OnUnBindOutputPortPost)
        pstOutputPortDevPass->stPassOpsInfo.OnUnBindOutputPortPost(pstOutputPort->pstChnPass->pstDevChn->pstModDev, &stChnOutputPort, &stChnInputPort,
                                                                   pstOutputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    pstOutputPortDevPass->bAsyncOutRealtime = FALSE;
    return MI_SUCCESS;
}

static void _MI_SYS_IMPL_InitOutputPort(MI_SYS_ChnPass_t *pstChnPass, MI_U8 u8PortIndex, MI_SYS_OutputPort_t *pstOutputPort)
{
    struct CamOsListHead_t *pos;
    MI_ModuleId_e eModuleId;
    MI_U8 u8DevId;
    MI_U16 u16ChnId;
    MI_SYS_ChnPortOutputPrivateMMAHeap_t *pstChnPortOutputPrivateMMAHeap;

    MI_SYS_BUG_ON(1845, !pstChnPass);
    MI_SYS_BUG_ON(1847, u8PortIndex >= pstChnPass->u8OutputPortNum);
    CamOsMemset(pstOutputPort, 0, sizeof(MI_SYS_OutputPort_t));
    MI_SYS_Buf_InitBufQueue(&pstOutputPort->stUsrGetFifoBufQueue, pstChnPass->pstDevChn->pstModDev->eModuleId, E_MI_SYS_QUEUE_ID_USR_GET_FIFO,
                            pstChnPass->pstDevChn->pstModDev->u8DevId, pstChnPass->pstDevChn->u16ChannelId, pstChnPass->u8PassId, u8PortIndex, 1);
    MI_SYS_Buf_InitBufQueue(&pstOutputPort->stDrvBkRefFifoQueue, pstChnPass->pstDevChn->pstModDev->eModuleId, E_MI_SYS_QUEUE_ID_DRIVER_BACK_REF,
                            pstChnPass->pstDevChn->pstModDev->u8DevId, pstChnPass->pstDevChn->u16ChannelId, pstChnPass->u8PassId, u8PortIndex, 1);
    CamOsTsemInit(&pstOutputPort->stCusBufAllocatorSemlock, 1);
    CamOsTsemInit(&pstOutputPort->stBindedInputListSemlock, 1);
    CamOsTsemInit(&pstOutputPort->stReservedSemlock, 1);
    CamOsTsemInit(&pstOutputPort->stPortSateSemlock, 1);
    CamOsConditionInit(&pstOutputPort->stTcondWaitBufClear);
    CamOsAtomicSet(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt, 0);
    CAM_OS_INIT_LIST_HEAD(&pstOutputPort->stBindPeerInputPortList);
    pstOutputPort->u32MagicNumber = __MI_SYS_OUTPORT_MAGIC_NUM__;
    CamOsAtomicSet(&pstOutputPort->usrLockedBufCnt, 0);
    CamOsAtomicSet(&pstOutputPort->totalOutputPortInUsedBuf, 0);
    CamOsAtomicSet(&pstOutputPort->InplaceCnt, 0);
    pstOutputPort->pstCusBufAllocator = NULL;
    pstOutputPort->u32UsrGetFifoBufQueueAddCnt = 0;
    pstOutputPort->u32UsrGetFifoBufQueueDiscardCnt = 0;
    pstOutputPort->bPortEnable = FALSE;
    pstOutputPort->u8OutputPortBufCntQuota = 4;
    pstOutputPort->bUserFIFOBlockMode = FALSE;
    pstOutputPort->u8UsrFifoCount = 0;
    pstOutputPort->u8DrvBkRefFifoDepth = 0;
    pstOutputPort->u8PortId = u8PortIndex;
    pstOutputPort->pstPollFile = NULL;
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
    u8DevId = pstChnPass->pstDevChn->pstModDev->u8DevId;
    u16ChnId = pstChnPass->pstDevChn->u16ChannelId;
    CamOsMutexLock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModuleId]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModuleOutputPriMmaHeapDevList[eModuleId])
    {
        pstChnPortOutputPrivateMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_ChnPortOutputPrivateMMAHeap_t, list_dev_chn_port_buf_heap);
        MI_SYS_BUG_ON(1899, !pstChnPortOutputPrivateMMAHeap);
        if (pstChnPortOutputPrivateMMAHeap->u8DevId == u8DevId && pstChnPortOutputPrivateMMAHeap->u16ChnId == u16ChnId
            && pstChnPortOutputPrivateMMAHeap->u8Port == u8PortIndex)
        {
            if (pstChnPortOutputPrivateMMAHeap->pstChnPortBufBufMmaAllocator)
                pstOutputPort->pstOutputBufAllocator = &pstChnPortOutputPrivateMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator;
            break;
        }
    }
    CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModuleId]);
}

static MI_S32 _MI_SYS_IMPL_InitChnPass(MI_SYS_DevChn_t *pstDevChn, MI_U8 u8PassId, mi_sys_ModuleDevInfo_t *pstModuleInfo)
{
    MI_U8 u8PortId;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_U32 u32Size;

    MI_SYS_BUG_ON(1921, !pstDevChn || !pstModuleInfo);
    MI_SYS_BUG_ON(1922, u8PassId >= pstModuleInfo->u8DevPassNum);
    pstChnPass = &pstDevChn->astChnPass[u8PassId];
    MI_SYS_BUG_ON(1926, !pstChnPass);
    pstChnPass->pstDevPass = &pstDevChn->pstModDev->pstDevPasses[u8PassId];
    pstChnPass->u8InputPortNum = pstChnPass->pstDevPass->u8InputPortNum;
    pstChnPass->u8OutputPortNum = pstChnPass->pstDevPass->u8OutputPortNum;
    pstChnPass->u8MaxEnqueueTasks = 2;
    CamOsAtomicSet(&pstChnPass->atomDoDirectCnt, 0);
    CamOsAtomicSet(&pstChnPass->atomChnBufQueuePipeBufCnt, 0);
    MI_SYS_BUG_ON(1934, !pstChnPass->u8InputPortNum && !pstChnPass->u8OutputPortNum);

    u32Size = pstChnPass->u8InputPortNum * sizeof(MI_SYS_InputPort_t) + pstChnPass->u8OutputPortNum * sizeof(MI_SYS_OutputPort_t);
    pstChnPass->pstInputPorts = CamOsMemAlloc(u32Size);
    if (!pstChnPass->pstInputPorts)
    {
        DBG_ERR(1941, "pstInputPorts malloc failed!\n");
        return MI_ERR_SYS_FAILED;
    }
    pstChnPass->pstDevChn = pstDevChn;
    pstChnPass->u8PassId = u8PassId;
    pstChnPass->pstOutputPorts = (MI_SYS_OutputPort_t *)(pstChnPass->pstInputPorts + pstChnPass->u8InputPortNum);
    pstChnPass->u32MagicNumber = __MI_SYS_CHNPASS_MAGIC_NUM__;
    for (u8PortId = 0; u8PortId < pstChnPass->u8InputPortNum; u8PortId++)
        _MI_SYS_IMPL_InitInputPort(pstChnPass, u8PortId, &pstChnPass->pstInputPorts[u8PortId]);
    for (u8PortId = 0; u8PortId < pstChnPass->u8OutputPortNum; u8PortId++)
        _MI_SYS_IMPL_InitOutputPort(pstChnPass, u8PortId, &pstChnPass->pstOutputPorts[u8PortId]);
    MI_SYS_InferGraph_InitChnPassDAGInfo(pstChnPass);
    DBG_INFO(1964, "pstChnPass[%px] mod[%u] dev[%u] chn[%u] pass[%u] u8InputPortNum[%u] u8OutputPortNum[%u] chnPass create successfully\n", pstChnPass,
             pstChnPass->pstDevPass->pstModDev->eModuleId, pstChnPass->pstDevPass->pstModDev->u8DevId, pstChnPass->pstDevChn->u16ChannelId,
             pstChnPass->u8PassId, pstChnPass->u8InputPortNum, pstChnPass->u8OutputPortNum);
    DBG_EXIT_OK(1970, "");
    return MI_SUCCESS;
}

static void _MI_SYS_IMPL_DeInitChnPass(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_DevChn_t *pstDevChn)
{
    MI_U8 u8PortId;
    MI_S32 ret;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON(1981, pstChnPass->pstDevChn != pstDevChn);
    MI_SYS_InferGraph_DeInitChnPassDAGInfo(pstChnPass);
    for (u8PortId = 0; u8PortId < pstChnPass->u8InputPortNum; u8PortId++)
    {
        pstInputPort = &pstChnPass->pstInputPorts[u8PortId];
        MI_SYS_BUG_ON(1987, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(1988, pstInputPort->pstChnPass != pstChnPass);
        ret = _MI_SYS_IMPL_DeInitInputPort(pstInputPort);
        if (ret)
        {
            DBG_ERR(1992, "release Input Port(%ul of module%d:%d) fail %d\n", u8PortId, pstDevChn->pstModDev->u8DevId, pstDevChn->pstModDev->eModuleId, ret);
            MI_SYS_BUG(1994);
        }
    }
    for (u8PortId = 0; u8PortId < pstChnPass->u8OutputPortNum; u8PortId++)
    {
        pstOutputPort = &pstChnPass->pstOutputPorts[u8PortId];
        MI_SYS_BUG_ON(2001, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(2002, pstOutputPort->pstChnPass->pstDevChn != pstDevChn);
        ret = _MI_SYS_IMPL_DeInitOutputPort(pstOutputPort);
        if (ret)
        {
            DBG_ERR(2006, "release Output Port(%ul of module%d:%d) fail %d\n", u8PortId, pstDevChn->pstModDev->u8DevId, pstDevChn->pstModDev->eModuleId, ret);
            MI_SYS_BUG(2008);
        }
    }
    DBG_KMSG(2012, "mod%u dev%d pass%d chn%d\n", pstChnPass->pstDevChn->pstModDev->eModuleId, pstChnPass->pstDevChn->pstModDev->u8DevId, pstChnPass->u8PassId,
             pstChnPass->pstDevChn->u16ChannelId);
    CamOsMemRelease(pstChnPass->pstInputPorts);
    CamOsMemset(pstChnPass, 0x25, sizeof(MI_SYS_ChnPass_t));
    DBG_KMSG(2016, "end\n");
    DBG_EXIT_OK(2017, "");
}

static MI_S32 _MI_SYS_CreateThread(CamOsThread *pstTaskHandle, void *(*pfnStartRoutine)(void *), void *pArg, char *szName)
{
    CamOsRet_e eRet;
    CamOsThreadAttrb_t tAttr = {0};
    MI_SYS_DevPass_t *pstDevPass = (MI_SYS_DevPass_t *)pArg;
    MI_SYS_ModDev_t *pstModDev = pstDevPass->pstModDev;

    tAttr.szName = szName;
    tAttr.nPriority = pstModDev->u8ThreadPriority ? pstModDev->u8ThreadPriority : 50;
    if (pstModDev->u32SchedRuntime && pstModDev->u32SchedDeadline)
    {
        tAttr.Sched.SchedDeadlineEn.nRuntime = pstModDev->u32SchedRuntime;
        tAttr.Sched.SchedDeadlineEn.nDeadline = pstModDev->u32SchedDeadline;
    }
    else if (pstModDev->bSchedFifo)
    {
        tAttr.Sched.SchedFifoEn = TRUE;
    }
    eRet = CamOsThreadCreate(pstTaskHandle, &tAttr, pfnStartRoutine, pArg);
    if (eRet != CAM_OS_OK)
    {
        DBG_ERR(2050, "Fail to create thread [%s] Thread.\n", szName);
        return MI_ERR_SYS_FAILED;
    }
    if (pstDevPass->pstModDev->u16CpuMaskAffinity)
    {
        CamOsCpuMask_t stMask;
        MI_U16 bit;
        MI_U16 u16Value;

        u16Value = pstDevPass->pstModDev->u16CpuMaskAffinity;
        CamOsCpumaskClearAll(&stMask);
        for (bit = 0; u16Value; bit++, u16Value >>= 1)
        {
            if (u16Value & 1)
                CamOsCpumaskSetCpu(bit % 32, &stMask);
        }
        CamOsThreadSetAffinity(*pstTaskHandle, &stMask);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_CreateDevPassThread(MI_SYS_ModDev_t *pstModDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    char modulePrefixName[12];
    char threadName[16];
    MI_U8 u8PassId;
    MI_SYS_DevPass_t *pstDevPass;

    CamOsMemset(modulePrefixName, 0, sizeof(modulePrefixName));
    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, modulePrefixName);
    MI_SYS_BUG_ON(2087, modulePrefixName[11] != 0);
    if (CamOsStrlen(modulePrefixName) > 3 && CamOsStrlen(modulePrefixName + 3) < 12)
        CamOsStrncpy(modulePrefixName, modulePrefixName + 3, CamOsStrlen(modulePrefixName));
    for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
    {
        pstDevPass = &pstModDev->pstDevPasses[u8PassId];
        CamOsMemset(threadName, 0, sizeof(threadName));
        CamOsSnprintf(threadName, sizeof(threadName), "%s%d_P%d_MAIN", modulePrefixName, pstModDev->u8DevId, u8PassId);
        MI_SYS_BUG_ON(2102, threadName[15] != 0);
        pstDevPass->main_worker_thread_handle = NULL;
        if (pstDevPass->u8InputPortNum || pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig)
        {
            s32Ret = _MI_SYS_CreateThread(&pstDevPass->main_worker_thread_handle, MI_SYS_Pass_InternalMainWorkerThread, pstDevPass, threadName);
            if (s32Ret)
                pstDevPass->main_worker_thread_handle = NULL;
        }
        CamOsMemset(threadName, 0, sizeof(threadName));
        CamOsSnprintf(threadName, sizeof(threadName), "%s%d_P%d_ASYNC", modulePrefixName, pstModDev->u8DevId, u8PassId);
        MI_SYS_BUG_ON(2122, threadName[15] != 0);
        pstDevPass->async_output_thread_handle = NULL;
        if (pstDevPass->u8InputPortNum && pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig)
        {
            s32Ret = _MI_SYS_CreateThread(&pstDevPass->async_output_thread_handle, MI_SYS_Pass_InternalAsyncOutputWorkerThread, pstDevPass, threadName);
            if (s32Ret)
                pstDevPass->async_output_thread_handle = NULL;
        }
        if (pstDevPass->main_worker_thread_handle || pstDevPass->async_output_thread_handle)
            pstDevPass->eThreadStatus = E_MI_SYS_THREAD_RUNNING;
    }
    return s32Ret;
}

static void _MI_SYS_IMPL_DestroyThread(CamOsThread stTaskHandle)
{
    CamOsThreadStop(stTaskHandle);
}

static MI_S32 _MI_SYS_DestroyDevPassThread(MI_SYS_ModDev_t *pstModDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S16 s16PassId;
    MI_SYS_DevPass_t *pstDevPass;

    for (s16PassId = pstModDev->u8DevPassNum - 1; s16PassId >= 0; s16PassId--)
    {
        pstDevPass = &pstModDev->pstDevPasses[s16PassId];
        pstDevPass->eThreadStatus = E_MI_SYS_THREAD_EXITING;
        pstDevPass->bNewEvent = TRUE;
        CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->input_buf_monitor_waitqueue);
        if (pstDevPass->main_worker_thread_handle)
            _MI_SYS_IMPL_DestroyThread(pstDevPass->main_worker_thread_handle);
        if (pstDevPass->async_output_thread_handle)
            _MI_SYS_IMPL_DestroyThread(pstDevPass->async_output_thread_handle);
        pstDevPass->eThreadStatus = E_MI_SYS_THREAD_NONE;
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IMPL_InitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev, mi_sys_DevPassOpsInfo_t *pstDevPassOps)
{
    MI_U8 u8PassId;

    MI_SYS_BUG_ON(2194, !pstDevPass || !pstModDev || !pstDevPassOps);
    u8PassId = pstDevPass - pstModDev->pstDevPasses;
    MI_SYS_BUG_ON(2197, u8PassId >= MI_SYS_MAX_PASS_CNT);
    if (pstModDev->u8DevPassNum == 1)
    {
        pstDevPass->u8InputPortNum = pstModDev->u8DevInputPortNum;
        pstDevPass->u8OutputPortNum = pstModDev->u8DevOutputPortNum;
    }
    else if (u8PassId == 0)
    {
        pstDevPass->u8InputPortNum = pstModDev->u8DevInputPortNum;
        pstDevPass->u8OutputPortNum = 1;
    }
    else if (u8PassId == pstModDev->u8DevPassNum - 1)
    {
        pstDevPass->u8InputPortNum = 1;
        pstDevPass->u8OutputPortNum = pstModDev->u8DevOutputPortNum;
    }
    else
    {
        pstDevPass->u8InputPortNum = 1;
        pstDevPass->u8OutputPortNum = 1;
    }
    if (pstDevPassOps->OnGetPassInputPortNum)
    {
        pstDevPass->u8InputPortNum = pstDevPassOps->OnGetPassInputPortNum();
        MI_SYS_BUG_ON(2232, pstDevPass->u8InputPortNum > 1);
    }
    if (pstDevPassOps->OnGetPassOutputPortNum)
    {
        pstDevPass->u8OutputPortNum = pstDevPassOps->OnGetPassOutputPortNum();
        MI_SYS_BUG_ON(2237, pstDevPass->u8OutputPortNum > 3);
    }
    pstDevPass->u32MagicNumber = __MI_SYS_DEVPASS_MAGIC_NUM__;
    pstDevPass->pstModDev = pstModDev;
    pstDevPass->u8PassId = u8PassId;
    pstDevPass->last_inputbuf_process_tick = CamOsGetJiffies();
    pstDevPass->u32ISRCnt = 0;
    pstDevPass->u32CMDQISRCnt = 0;
    pstDevPass->u32DevISRCnt = 0;
    pstDevPass->bNewEvent = FALSE;
    pstDevPass->eThreadStatus = E_MI_SYS_THREAD_NONE;
    pstDevPass->s32DevPassIdr = CamOsIdrAllocCyclic(&g_miSysDevPassIdr, pstDevPass, 1, 0x400);
    pstDevPass->u64DevPassTS = mi_sys_get_boot_time_in_ns();
    pstDevPass->ePmStatus = 1;
    pstDevPass->u16PmFlags = 0;
    pstDevPass->u16DelayCmdqResetMs = 0xffff;
    if (pstDevPass->u8OutputPortNum)
    {
        pstDevPass->pu32OutputPortsSequenceNumber = CamOsMemAlloc(pstDevPass->u8OutputPortNum * sizeof(MI_U32));
        if (!pstDevPass->pu32OutputPortsSequenceNumber)
        {
            DBG_ERR(2260, "pu32OutputPortsSequenceNumber malloc failed!\n");
            CamOsIdrRemove(&g_miSysDevPassIdr, pstDevPass->s32DevPassIdr);
            return MI_ERR_SYS_FAILED;
        }
    }
    CamOsMemcpy(&pstDevPass->stPassOpsInfo, pstDevPassOps, sizeof(mi_sys_DevPassOpsInfo_t));
    CamOsConditionInit(&pstDevPass->input_thread_waitqueue);
    CamOsConditionInit(&pstDevPass->output_thread_waitqueue);
    CamOsConditionInit(&pstDevPass->input_buf_monitor_waitqueue);
    CamOsConditionInit(&pstDevPass->directbuftask_waitqueue);
    CamOsConditionInit(&pstDevPass->dev_config_sync_waitqueue);
    CamOsConditionInit(&pstDevPass->dev_reset_waitqueue);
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
    CamOsTsemInit(&pstDevPass->PmStatusSemlock, 1);
    CamOsAtomicSet(&pstDevPass->stPmIoctlWakeCnt, 0);
    CamOsTsemInit(&pstDevPass->stLastBarrierSemlock, 1);
    pstDevPass->pstLastNeedToBarrierChnPass = NULL;
    pstDevPass->pstLastCmdQ = NULL;
    DBG_KMSG(2296, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%px]\n", __FUNCTION__, 2296, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
             pstDevPass->u8PassId, pstDevPass->pstLastCmdQ);
    MI_SYS_InferGraph_InitDevPassDAGInfo(pstDevPass);
    DBG_KMSG(2309, "mod%u dev%u pass%u devPass create successfully\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
    DBG_EXIT_OK(2311, "");
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_DeInitDevPass(MI_SYS_DevPass_t *pstDevPass, MI_SYS_ModDev_t *pstModDev)
{
    MI_U8 u8PassId;

    MI_SYS_BUG_ON(2319, !pstDevPass || !pstModDev);
    MI_SYS_BUG_ON(2320, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2321, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2322, pstDevPass->pstModDev != pstModDev);
    u8PassId = pstDevPass - pstModDev->pstDevPasses;
    MI_SYS_BUG_ON(2325, u8PassId >= MI_SYS_MAX_PASS_CNT);
    MI_SYS_BUG_ON(2326, pstDevPass->u8PassId != u8PassId);
    MI_SYS_InferGraph_DeInitDevPassDAGInfo(pstDevPass);
    if (pstDevPass->u8OutputPortNum)
        CamOsMemRelease(pstDevPass->pu32OutputPortsSequenceNumber);
    MI_SYS_BUG_ON(2334, !CAM_OS_LIST_EMPTY(&pstDevPass->lazzy_rewind_inputtask_list));
    MI_SYS_BUG_ON(2335, !CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist));
    MI_SYS_BUG_ON(2336, !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist));
    MI_SYS_BUG_ON(2337, !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist));
    MI_SYS_BUG_ON(2338, !CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue));
    MI_SYS_BUG_ON(2339, !CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue));
    MI_SYS_BUG_ON(2340, !CAM_OS_LIST_EMPTY(&pstDevPass->listhead_in_later_barrier_list));
    CamOsConditionDeinit(&pstDevPass->directbuftask_waitqueue);
    CamOsConditionDeinit(&pstDevPass->input_thread_waitqueue);
    CamOsConditionDeinit(&pstDevPass->output_thread_waitqueue);
    CamOsConditionDeinit(&pstDevPass->input_buf_monitor_waitqueue);
    CamOsConditionDeinit(&pstDevPass->dev_config_sync_waitqueue);
    CamOsConditionDeinit(&pstDevPass->dev_reset_waitqueue);
    CamOsTsemDeinit(&pstDevPass->stSyncDevSemlock);
    CamOsTsemDeinit(&pstDevPass->input_task_semlock);
    CamOsTsemDeinit(&pstDevPass->lazzy_rewind_inputtask_semlock);
    CamOsTsemDeinit(&pstDevPass->output_task_semlock);
    CamOsTsemDeinit(&pstDevPass->input_workingqueue_semlock);
    CamOsTsemDeinit(&pstDevPass->PmStatusSemlock);
    CamOsTsemDeinit(&pstDevPass->stLastBarrierSemlock);
    DBG_KMSG(2357, "mod%d dev%d pass%d dev pass destroy successfully\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
    CamOsMemset(pstDevPass, 0x27, sizeof(MI_SYS_DevPass_t));
    DBG_KMSG(2360, "end\n");
    DBG_EXIT_OK(2370, "");
    return MI_SUCCESS;
}

void _MI_SYS_IMPL_DeinitChannel(MI_SYS_DevChn_t *pstDevChn)
{
    MI_S8 s8PassId;
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_ChnPass_t *pstChnPass;

    MI_SYS_BUG_ON(2380, !pstDevChn);
    MI_SYS_BUG_ON(2381, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    pstModDev = pstDevChn->pstModDev;
    MI_SYS_BUG_ON(2384, !pstModDev);
    MI_SYS_BUG_ON(2385, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    for (s8PassId = pstModDev->u8DevPassNum - 1; s8PassId >= 0; s8PassId--)
    {
        pstChnPass = &pstDevChn->astChnPass[s8PassId];
        MI_SYS_BUG_ON(2390, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        _MI_SYS_IMPL_DeInitChnPass(pstChnPass, pstDevChn);
    }
    if (pstDevChn->pu8MMAHeapName)
        CamOsMemRelease(pstDevChn->pu8MMAHeapName);
    DBG_KMSG(2398, "mod%u dev%d chn%d\n", pstModDev->eModuleId, pstModDev->u8DevId, pstDevChn->u16ChannelId);
    CamOsMemset(pstDevChn, 0x26, sizeof(MI_SYS_DevChn_t));
    DBG_KMSG(2400, "end\n");
}

MI_S32 _MI_SYS_IMPL_InitChannel(MI_SYS_DevChn_t *pstDevChn, MI_SYS_ModDev_t *pstModDev, mi_sys_ModuleDevInfo_t *pstModuleInfo)
{
    MI_U8 u8PassId;

    MI_SYS_BUG_ON(2408, !pstDevChn || !pstModDev || !pstModuleInfo);
    DBG_ENTER(2410, "");
    pstDevChn->pstModDev = pstModDev;
    for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
    {
        MI_S32 s32Ret = _MI_SYS_IMPL_InitChnPass(pstDevChn, u8PassId, pstModuleInfo);

        if (s32Ret)
        {
            while (u8PassId--)
                _MI_SYS_IMPL_DeInitChnPass(&pstDevChn->astChnPass[u8PassId], pstDevChn);
            return s32Ret;
        }
    }
    pstDevChn->pu8MMAHeapName = NULL;
    pstDevChn->u32MagicNumber = __MI_SYS_DEVCHN_MAGIC_NUM__;
    pstDevChn->s32Pid = -1;
    CamOsAtomicSet(&pstDevChn->chnIsrDone, 0);
    CamOsAtomicSet(&pstDevChn->s32ChnUsdCurrentBufSize, 0);
    CamOsAtomicSet(&pstDevChn->s32ChnUsdPeakBufSize, 0);
    pstDevChn->u32VirtRunCount = 2;
    pstDevChn->bChnEnable = FALSE;
    DBG_EXIT_OK(2429, "");
    return MI_SUCCESS;
}

MI_SYS_InputPort_t *_MI_SYS_IMPL_GetInputPortInfo(MI_SYS_ChnPort_t *pstChnPort)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    MI_SYS_InputPort_t *pstInputPort;
    MI_U8 u8PassId;
    MI_U8 u8PortId;

    MI_SYS_BUG_ON(2441, !pstChnPort);
    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(2447, !pstModDev);
        MI_SYS_BUG_ON(2448, pstModDev->u8DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(2449, pstModDev->u8DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(2452, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
        MI_SYS_BUG_ON(2453, pstModDev->u8DevPassNum > MI_SYS_MAX_PASS_CNT);
        DBG_INFO(2454, " found pstModDev[%d,%u], want pstChnPort[%d,%u]\n", pstModDev->eModuleId, pstModDev->u8DevId, pstChnPort->eModId, pstChnPort->u32DevId);
        if (pstModDev->eModuleId == pstChnPort->eModId && pstModDev->u8DevId == pstChnPort->u32DevId)
        {
            if (pstChnPort->u32PortId >= pstModDev->u8DevInputPortNum || pstChnPort->u32ChnId >= pstModDev->u16DevChnNum)
                break;
            if (pstModDev->astModuleDevOps.onGetInterBindInputPortPassId)
            {
                if (pstModDev->astModuleDevOps.onGetInterBindInputPortPassId(pstModDev, pstChnPort, &u8PassId, &u8PortId, pstModDev->pUsrData))
                    break;
                MI_SYS_BUG_ON(2471, u8PassId >= pstModDev->u8DevPassNum);
                MI_SYS_BUG_ON(2472, u8PortId >= pstModDev->pstDevPasses[u8PassId].u8InputPortNum);
            }
            else
            {
                u8PassId = 0;
                u8PortId = pstChnPort->u32PortId;
            }
            pstInputPort = &pstModDev->astDevChn[pstChnPort->u32ChnId].astChnPass[u8PassId].pstInputPorts[u8PortId];
            if (pstInputPort)
                goto exit;
            break;
        }
    }
    DBG_WRN(2492, "not found [eModId %d,u8DevId %u]\n", pstChnPort->eModId, pstChnPort->u32DevId);
    pstInputPort = NULL;

exit:
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    return pstInputPort;
}

MI_SYS_OutputPort_t *MI_SYS_Mma_GetOutputPortInfo(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bNeedDefaultPrint)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_U8 u8PassId;
    MI_U8 u8PortId;

    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(2511, !pstModDev);
        MI_SYS_BUG_ON(2512, pstModDev->u8DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(2513, pstModDev->u8DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(2516, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
        MI_SYS_BUG_ON(2517, pstModDev->u8DevPassNum > MI_SYS_MAX_PASS_CNT);
        if (pstModDev->eModuleId == pstChnPort->eModId && pstModDev->u8DevId == pstChnPort->u32DevId)
        {
            if (pstChnPort->u32PortId >= pstModDev->u8DevOutputPortNum || pstChnPort->u32ChnId >= pstModDev->u16DevChnNum)
                break;
            if (pstModDev->astModuleDevOps.onGetInterBindOutputPortPassId)
            {
                if (pstModDev->astModuleDevOps.onGetInterBindOutputPortPassId(pstModDev, pstChnPort, &u8PassId, &u8PortId, pstModDev->pUsrData))
                    break;
                MI_SYS_BUG_ON(2534, u8PassId >= pstModDev->u8DevPassNum);
                MI_SYS_BUG_ON(2535, u8PortId >= pstModDev->u8DevOutputPortNum);
            }
            else
            {
                u8PassId = pstModDev->u8DevPassNum - 1;
                u8PortId = pstChnPort->u32PortId;
            }
            MI_SYS_BUG_ON(2548, u8PortId >= pstModDev->pstDevPasses[u8PassId].u8OutputPortNum);
            pstOutputPort = &pstModDev->astDevChn[pstChnPort->u32ChnId].astChnPass[u8PassId].pstOutputPorts[u8PortId];
            if (pstOutputPort)
                goto exit;
            break;
        }
    }
    if (bNeedDefaultPrint)
        DBG_WRN(2555, "not found [eModId %d,u8DevId %u, chnID=%u, outputPortId=%u]\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                pstChnPort->u32PortId);
    pstOutputPort = NULL;

exit:
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    return pstOutputPort;
}

MI_SYS_ModDev_t *_MI_SYS_IMPL_GetModDevInfoById(MI_ModuleId_e eModId, MI_U8 u8DevId)
{
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pListCurDev;
    MI_SYS_ModDev_t *pstModDev = NULL;

    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.g_miSysGlobalDevList)
    {
        pListCurDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        if (pListCurDev)
        {
            MI_SYS_BUG_ON(2575, pListCurDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
            if (pListCurDev->eModuleId == eModId && pListCurDev->u8DevId == u8DevId)
            {
                pstModDev = pListCurDev;
                break;
            }
        }
    }
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    return pstModDev;
}

MI_SYS_DevChn_t *MI_SYS_IMPL_GetDevChnInfo(MI_VIRTx2 v2BufInfo)
{
    if (v2BufInfo)
    {
        MI_U8 u8ChnId;
        MI_SYS_ModDev_t *pstModDev;

        MI_SYS_BUG_ON(2593, ((MI_SYS_BufFieldInfo_t *)&v2BufInfo)->mMagicNum != __MI_SYS_BUFINFO_MAGIC_NUM__);
        if (!((MI_SYS_BufFieldInfo_t *)&v2BufInfo)->bChnBuf)
            return NULL;
        MI_SYS_BUG_ON(2598, ((MI_SYS_BufFieldInfo_t *)&v2BufInfo)->mMagicNum != __MI_SYS_BUFINFO_MAGIC_NUM__);
        MI_SYS_BUG_ON(2599, ((MI_SYS_BufFieldInfo_t *)&v2BufInfo)->mMagicNum != __MI_SYS_BUFINFO_MAGIC_NUM__);
        u8ChnId = ((MI_SYS_BufFieldInfo_t *)&v2BufInfo)->mChnId;
        MI_SYS_BUG_ON(2600, ((MI_SYS_BufFieldInfo_t *)&v2BufInfo)->mMagicNum != __MI_SYS_BUFINFO_MAGIC_NUM__);
        pstModDev = (MI_SYS_ModDev_t *)((MI_SYS_BufFieldInfo_t *)&v2BufInfo)->mModDev;
        if (pstModDev && u8ChnId < pstModDev->u16DevChnNum)
            return &pstModDev->astDevChn[u8ChnId];
    }
    return NULL;
}

MI_SYS_Buf_Ref_t *_MI_SYS_IMPL_UserGetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_Buf_Ref_t *pstRetBufRef;

    MI_SYS_BUG_ON(2616, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    if (!_MI_SYS_IMPL_IsOutputPortEnabled(pstOutputPort))
        return NULL;
    pstBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stUsrGetFifoBufQueue);
    if (!pstBufRef)
        return NULL;
    pstRetBufRef = MI_SYS_Buf_DupBufref(pstBufRef, _MI_SYS_IMPL_OutputUsrBufOnBufRefRelFunc, pstOutputPort,
                                        pstOutputPort->pstChnPass->pstDevChn->u16ChannelId);
    if (pstRetBufRef)
        CamOsAtomicIncReturn(&pstOutputPort->usrLockedBufCnt);
    MI_SYS_Buf_ReleaseBufref(pstBufRef);
    return pstRetBufRef;
}

MI_S32 _MI_SYS_IMPL_MemCacheCreate(void)
{
    CamOsMemCacheCreate(&g_miSysBufrefCachep, "g_miSysBufrefCachep", sizeof(MI_SYS_Buf_Ref_t), TRUE);
    CamOsMemCacheCreate(&g_miSysBufAllocationCachep, "g_miSysBufAllocationCachep", sizeof(MI_SYS_BufferAllocation_t), TRUE);
    CamOsMemCacheCreate(&g_miSysInputtaskinfoCachep, "mi_sys_internal_inputtaskinfo_cachep", sizeof(mi_sys_InternalChnInputTaskInfo_t), TRUE);
    CamOsMemCacheCreate(&g_miSysOutputtaskinfoCachep, "mi_sys_internal_outputtaskinfo_cachep", sizeof(mi_sys_InternalChnOutputTaskInfo_t), TRUE);
    CamOsMemCacheCreate(&g_miSysMmaAllocationCachep, "g_miSysMmaAllocationCachep", sizeof(MI_SYS_Mma_BufAllocation_t), TRUE);
    CamOsMemCacheCreate(&g_miSysChunkCachep, "g_miSysChunkCachep", sizeof(MI_SYS_Chunk_Info_t), TRUE);
    CamOsMemCacheCreate(&g_miSysCustAllocationCachep, "mi_sys_cust_allocation_cachep", sizeof(MI_SYS_Adaptor_BufAllocation_t), TRUE);
    CamOsMemCacheCreate(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, "mi_sys_bufhandle_cachep", sizeof(MI_SYS_BufHandleIdrData_t), TRUE);
    CamOsMemCacheCreate(&g_miSysRingpoolRecordCachep, "mi_sys_ringpool_record_cachep", sizeof(MI_SYS_Ringpool_Record_t), TRUE);
    return MI_SUCCESS;
}

MI_S32 _MI_SYS_IMPL_MemCacheDestroy(void)
{
    CamOsMemCacheDestroy(&g_miSysBufrefCachep);
    CamOsMemCacheDestroy(&g_miSysBufAllocationCachep);
    CamOsMemCacheDestroy(&g_miSysInputtaskinfoCachep);
    CamOsMemCacheDestroy(&g_miSysOutputtaskinfoCachep);
    CamOsMemCacheDestroy(&g_miSysMmaAllocationCachep);
    CamOsMemCacheDestroy(&g_miSysChunkCachep);
    CamOsMemCacheDestroy(&g_miSysCustAllocationCachep);
    CamOsMemCacheDestroy(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep);
    CamOsMemCacheDestroy(&g_miSysRingpoolRecordCachep);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_MmaHeapInit(void)
{
    int j;
    MI_SYS_Mma_Allocator_t *pmmaAllocator;

    for (j = 0; j < mstar_driver_boot_mma_buffer_num; j++)
    {
        if (mma_config[j].size == 0)
            continue;
        CamOsPrintf("%s,miu=%d,sz=%lx,reserved_start=%lx\n", mma_config[j].name, mma_config[j].miu, mma_config[j].size, (unsigned long)mma_config[j].reserved_start);
        if (mma_config[j].reserved_start == INVALID_PHY_ADDR)
        {
            CamOsPrintf("fail,error,reserved size is not 0,but reserved_start is INVALID_PHY_ADDR,may memblock_find_in_range fail\n");
            MI_SYS_BUG(2755);
            return MI_ERR_SYS_FAILED;
        }
        MI_SYS_BUG_ON(2759, mma_config[j].reserved_start % 4096);
        pmmaAllocator = MI_SYS_Mma_AllocatorCreate(mma_config[j].name, mma_config[j].reserved_start, mma_config[j].size);
        if (!pmmaAllocator)
        {
            CamOsPrintf("mi_sys_mma_allocator_create fail \n");
            return MI_ERR_SYS_NOMEM;
        }
        CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
        CAM_OS_LIST_ADD_TAIL(&pmmaAllocator->list, &g_mmaHeapList);
        CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
        if (gstMiSysModParam.g_bEnableMiuProtect)
            MI_SYS_BUG_ON(2786, MI_SYS_Mprotect_DeleteKRange(pmmaAllocator->heap_base_cpu_bus_addr, pmmaAllocator->length));
        CamOsPrintf("mi_sys_mma_allocator_create success, heap_base_addr=%llx length=%lx \n", pmmaAllocator->heap_base_cpu_bus_addr, pmmaAllocator->length);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_SuitHeapBaseAddrForDevice(MI_U64 u64AddrRange, MI_PHY *pphyBaseAddr)
{
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;
    MI_SYS_Mma_Allocator_t *pstBestSuitAllocator = NULL;
    struct CamOsListHead_t *pos, *q;

    if (!pphyBaseAddr)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_CONTAINER_OF(pos, MI_SYS_Mma_Allocator_t, list);
        if (pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ || CAM_OS_LIST_EMPTY(&pstMmaAllocator->list))
        {
            DBG_ERR(2825, "pstMmaAllocator Invalid \n");
            CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
            return MI_ERR_SYS_UNEXIST;
        }
        if (!CamOsStrncmp("imi_mma_heap", pstMmaAllocator->heap_name, CamOsStrlen(pstMmaAllocator->heap_name))
            || !CamOsStrncmp("mma_heap_codec", pstMmaAllocator->heap_name, CamOsStrlen(pstMmaAllocator->heap_name))
            || !CamOsStrncmp("mma_heap_ipu", pstMmaAllocator->heap_name, CamOsStrlen(pstMmaAllocator->heap_name))
            || !CamOsStrncmp("mma_heap_dsp", pstMmaAllocator->heap_name, CamOsStrlen("mma_heap_dsp")))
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
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    if (!pstBestSuitAllocator)
    {
        DBG_ERR(2867, "can not find pstBestSuitAllocator!!! \n");
        return MI_ERR_SYS_UNEXIST;
    }
    *pphyBaseAddr = CamOsMemPhysToMiu(pstBestSuitAllocator->heap_base_cpu_bus_addr);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_MmaHeapExit(void)
{
    MI_SYS_Mma_Allocator_t *pst_mma_allocator;
    struct CamOsListHead_t *pos, *q;

    CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pst_mma_allocator = CAM_OS_CONTAINER_OF(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(2887, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        MI_SYS_BUG_ON(2888, CAM_OS_LIST_EMPTY(&pst_mma_allocator->list));
        if (CamOsStrncmp("imi_mma_heap", pst_mma_allocator->heap_name, CamOsStrlen(pst_mma_allocator->heap_name)))
            MI_SYS_BUG_ON(2892, MI_SYS_Mprotect_AddKRange(pst_mma_allocator->heap_base_cpu_bus_addr, pst_mma_allocator->length));
        MI_SYS_BUG_ON(2895, MI_SYS_Mma_AllocatorDestory(pst_mma_allocator));
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    return MI_SUCCESS;
}

MI_SYS_Buf_Ref_t *_MI_SYS_IMPL_UserGetInputPortBuf(MI_SYS_InputPort_t *pstInputPort, MI_SYS_BufConf_t *pstBufConfig, MI_S32 s32TimeOutMs)
{
    MI_SYS_BufferAllocation_t *pBufAllocation;
    MI_SYS_Buf_Ref_t *pstBufRef = NULL;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtraConf = {0};

    DBG_ENTER(2910, "");
    MI_SYS_BUG_ON(2912, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!_MI_SYS_IMPL_IsInputPortEnabled(pstInputPort))
    {
        DBG_WRN(2915, "Input port(%d , %d , %d) is diabled\n", pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId);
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
    MI_SYS_Pass_SetBufClearFlag(&stFrameBufExtraConf, pstInputPort->bClearWholeBuf);

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META)
        return NULL;
    if (pstInputPort->pstCusBufAllocator)
    {
        pBufAllocation = pstInputPort->pstCusBufAllocator->ops->alloc(pstInputPort->pstCusBufAllocator, (char *)pstInputPort->u8PortBufName, pstBufConfig,
                                                                      &stFrameBufExtraConf, NULL);
        if (!pBufAllocation)
            return NULL;
        pstBufRef = MI_SYS_Buf_CreateBufref(pBufAllocation, pstBufConfig, _MI_SYS_IMPL_UserPutInputPortBufRefCB, pstInputPort,
                                            pstInputPort->pstChnPass->pstDevChn->u16ChannelId, 0);
        if (!pstBufRef)
        {
            pBufAllocation->ops.OnRelease(pBufAllocation);
            return NULL;
        }
    }
    else
    {
        pstBufRef = MI_SYS_Pass_AllocBufDefaultPolicy(pstInputPort->pstChnPass->pstDevChn, pstBufConfig, &stFrameBufExtraConf,
                                                      _MI_SYS_IMPL_UserPutInputPortBufRefCB, pstInputPort, pstInputPort->u8PortBufName, 0);
        if (!pstBufRef)
            return NULL;
    }
    MI_SYS_BUG_ON(3006, pstBufRef->onRelCB != _MI_SYS_IMPL_UserPutInputPortBufRefCB);
    CamOsAtomicIncReturn(&pstInputPort->usrLockedInjectBufCnt);
    return pstBufRef;
}

static void *mi_sys_internal_user_picture_worker_thread(void *pData)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData = (MI_SYS_BufHandleIdrData_t *)pData;
    MI_SYS_InputPort_t *pstInputPort;

    MI_SYS_BUG_ON(3017, !pstHandleData || pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT);
    pstInputPort = (MI_SYS_InputPort_t *)pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(3020, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        if (CamOsAtomicRead(&pstHandleData->pstUserPictureWorkThreadInfo->bEnable) && CamOsAtomicRead(&pstHandleData->pstUserPictureWorkThreadInfo->bWakeUp))
        {
            CamOsAtomicSet(&pstHandleData->pstUserPictureWorkThreadInfo->bWakeUp, FALSE);
            pstHandleData->pstBufRef->bufinfo.u32SequenceNumber = -1;
            pstHandleData->pstBufRef->bufinfo.u32SequenceNumber = -1;
            pstHandleData->pstBufRef->u32InferFrameNumber = -1;
            MI_SYS_IMPL_GetCurPts(&pstHandleData->pstBufRef->bufinfo.u64Pts);
            pstHandleData->pstBufRef->stChnPipeLatency.s64TaskBufContentTimeStampInNS = mi_sys_get_boot_time_in_ns();
            if (pstInputPort->pstBindPeerOutputPort)
                DBG_ERR(3039, "input port already bind (%d %d %d)\n", pstInputPort->pstDevPass->pstModDev->eModuleId,
                        pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId);
            else
                MI_SYS_Pass_EnqueueBufToInputPort(NULL, pstHandleData->pstBufRef, pstInputPort, NULL, TRUE);
        }
        CamOsConditionTimedWait(&pstHandleData->pstUserPictureWorkThreadInfo->user_picture_thread_waitqueue,
                                CamOsAtomicRead(&pstHandleData->pstUserPictureWorkThreadInfo->bWakeUp), 100);
    }
    return NULL;
}

static MI_S32 parse_miuprotect_file(void)
{
    CamFsFd fd;
    MI_S32 ret;
    unsigned char uclength = 0;
    char *dString[16];
    char *ps8After = NULL;
    char *pMiuProtect = NULL;
    char *pBuf;
    char strPathDef[sizeof(gstMiSysModParam.default_config_path) + sizeof("miuprotect.txt")] = "\0";

    pMiuProtect = CamOsMemAlloc(100);
    if (!pMiuProtect)
    {
        DBG_ERR(3094, "parse_miuprotect_file malloc failed!\n");
        return MI_ERR_SYS_FAILED;
    }
    CamOsMemset(pMiuProtect, 0, 100);
    pBuf = pMiuProtect;
    if (CamOsStrncmp(gstMiSysModParam.default_config_path, "ABABABABABABABABABAB", sizeof("ABABABABABABABABABAB")))
        CamOsMemcpy(strPathDef, gstMiSysModParam.default_config_path, CamOsStrlen(gstMiSysModParam.default_config_path) + 1);
    else
        CamOsMemcpy(strPathDef, "/config/", 8);
    CamOsStrcat(strPathDef, "miuprotect.txt");
    ret = CamFsOpen(&fd, strPathDef, CAM_FS_O_RDONLY, 0644);
    if (ret)
    {
        DBG_INFO(3109, "read miuprotect.txt failed! The miu whitelist will use default values.\n");
        goto exit;
    }
    ret = CamFsRead(fd, pMiuProtect, 99);
    CamFsClose(fd);
    if (ret <= 0)
    {
        DBG_ERR(3118, "read miuprotect.txt failed!\n");
        goto exit;
    }
    while ((dString[uclength] = CamOsStrsep(&pMiuProtect, ",")) != NULL)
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

static void _MI_SYS_IMPL_CheckLXMEMLen(void)
{
    char *str;
    MI_U64 lxMem;
    CamOsDramInfo_t ptInfo = {0};

    str = parese_Cmdline("LX_MEM");
    if (!str || (lxMem = CamOsStrtoull(str, NULL, 0)) == 0)
    {
        CamOsPrintf("\x1b[0;36m LX MEM length is not set in cmdline...\n");
        return;
    }
    if (CamOsDramInfo(&ptInfo) == CAM_OS_OK)
    {
        if (lxMem > ptInfo.nBytes)
            DBG_ERR(3178, "LX setting(0x%llx) is larger than dram size(0x%llx).\n", lxMem, ptInfo.nBytes);
    }
    else
    {
        DBG_WRN(3183, "cannot get dram info.\n");
    }
}

MI_S32 MI_SYS_IMPL_Init(void)
{
    MI_S32 ret = MI_SUCCESS;
    int j;
    MI_SYS_Version_t miVersion;

    DBG_ENTER(3202, "");
    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(3203, "MI_SYS_IMPL_Init");
    MI_SYS_ModParam_Init();
    if (gstMiSysModParam.g_memAllocAlignSize < 64)
        gstMiSysModParam.g_memAllocAlignSize = 64;
    if (!g_sysInitCount)
    {
        CamOsTsemInit(&g_miSysGlobalSysInit, 1);
        CamOsTsemInit(&g_miSysGlobalDevLastCmdqLock, 1);
        CamOsTsemInit(&g_miSysUserMapHashSemphore, 1);
        CamOsTsemInit(&g_stMiSysModRefDbgParam.g_mmaListSemlock, 1);
        CamOsMutexInit(&g_miSysMmaHeapPhyHashMutexlock);
        CamOsRwsemInit(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
        CamOsTsemInit(&g_miSysGlobalSramInfo, 1);
        CamOsMutexInit(&g_miSysBufHandleIdrMutex);
        CamOsIdrInitEx(&g_miSysBufHandleIdr, 0x4000);
        CamOsTsemInit(&g_miHwTimerTsem, 1);
        CamOsRwsemInit(&g_miSysDevPassIdrRWLock);
        CamOsIdrInitEx(&g_miSysDevPassIdr, 0x400);
    }
    CamOsTsemDown(&g_miSysGlobalSysInit);
    if (!g_sysInitCount)
    {
        CamOsSpinInit(&g_miHwTimerSpinlock);
        CAM_OS_INIT_LIST_HEAD(&g_stMiSysModRefDbgParam.g_miSysGlobalDevList);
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
        if (sstar_miu_init())
        {
            DBG_EXIT_ERR(3258, "sstar_miu_init FAIL \n");
            ret = MI_ERR_SYS_FAILED;
            goto exit;
        }
        MI_SYS_Proc_DrvInit();
        if (parse_miuprotect_file())
        {
            gp_kernelProtectClientId = sstar_miu_protect_default_kernel_whitelist();
            g_kprotectEnabled = 1;
        }
        else
        {
            g_kprotectEnabled = 0;
            gp_kernelProtectClientId = miuProtectSetValue;
        }
        if (gstMiSysModParam.g_bEnableMiuProtect)
        {
            MI_SYS_Mprotect_InitGlobMiuKranges();
            DBG_INFO(3288, "debgug:MI_SYS_Mprotect_InitGlobMiuKranges done\n");
        }
        _MI_SYS_IMPL_CheckLXMEMLen();
        ret = _MI_SYS_IMPL_MmaHeapInit();
        if (ret)
        {
            DBG_EXIT_ERR(3300, "mma heap init fail\n");
            goto exit;
        }
        if (!gstMiSysModParam.g_bEnableMiuPanic)
            sstar_miu_protect_set_panic(FALSE);
        MI_SYS_Cmdq_InitMmapInfo();
        MI_SYS_Proc_DebugRegister();
        MI_SYS_IMPL_GetVersion(&miVersion);
        CamOsPrintf(KERN_DEBUG "%s\n", miVersion.u8Version);
    }
    g_sysInitCount++;
    DBG_INFO(3335, "g_sysInitCount:%d\n", g_sysInitCount);
    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(3336, "MI_SYS_IMPL_Init end");
    DBG_EXIT_OK(3338, "");

exit:
    CamOsTsemUp(&g_miSysGlobalSysInit);
    return ret;
}

static void _MI_SYS_IMPL_StopRemainingDevs(void)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_ModDev_t *pstNext;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstModDev, pstNext, &g_stMiSysModRefDbgParam.g_miSysGlobalDevList, listModDev)
    {
        if (pstModDev->eModuleId == E_MI_MODULE_ID_SYS)
            continue;
        CamOsPrintf("mi_sys: mod%d dev%d is still busy, its threads are stopped and its memory is lost\n", pstModDev->eModuleId, pstModDev->u8DevId);
        MI_SYS_Proc_DevCommonUnReg(pstModDev);
        _MI_SYS_DestroyDevPassThread(pstModDev);
        CamOsRwsemDownWrite(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
        CAM_OS_LIST_DEL(&pstModDev->listModDev);
        CamOsRwsemUpWrite(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    }
}

MI_S32 MI_SYS_IMPL_Exit(void)
{
    MI_S32 ret = MI_SUCCESS;
    int j;

    DBG_ENTER(3348, "");
    CamOsTsemDown(&g_miSysGlobalSysInit);
    if (g_sysInitCount == 1)
    {
        ret = MI_SYS_IMPL_CheckExitReady();
        if (ret)
        {
            DBG_ERR(3357, "MI_SYS_IMPL_CheckExitReady fail\n");
            _MI_SYS_IMPL_StopRemainingDevs();
        }
        MI_SYS_Cmdq_ExitMmapInfo();
        MI_SYS_Proc_DebugUnRegister();
        if (!ret)
            _MI_SYS_IMPL_MmaHeapExit();
        MI_SYS_Mprotect_ExitGlobMiuKranges();
        if (!ret)
            _MI_SYS_IMPL_MemCacheDestroy();
        for (j = 0; j < E_MI_MODULE_ID_MAX; j++)
        {
            CamOsMutexDestroy(&g_miSysModulePriMmaHeapDevListMute[j]);
            CamOsMutexDestroy(&g_miSysModuleOutputPriMmaHeapDevListMute[j]);
        }
        CamOsSpinDeinit(&g_miHwTimerSpinlock);
        CamOsIdrDestroy(&g_miSysBufHandleIdr);
        CamOsTsemDeinit(&g_miHwTimerTsem);
        CamOsMutexDestroy(&g_miSysBufHandleIdrMutex);
        CamOsTsemDeinit(&g_miSysGlobalDevLastCmdqLock);
        CamOsTsemDeinit(&g_miSysUserMapHashSemphore);
        CamOsTsemDeinit(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
        CamOsMutexDestroy(&g_miSysMmaHeapPhyHashMutexlock);
        CamOsRwsemDeinit(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
        CamOsTsemDeinit(&g_miSysGlobalSramInfo);
        CamOsMutexDestroy(&g_miSysUserGetbufInfoListMute);
        CamOsMutexDestroy(&g_miSysDirectBufInfoListMute);
        CamOsIdrDestroy(&g_miSysDevPassIdr);
        CamOsRwsemDeinit(&g_miSysDevPassIdrRWLock);
        if (gp_miSysPstDirectBufAllocator)
        {
            gp_miSysPstDirectBufAllocator->ops->OnUnref(gp_miSysPstDirectBufAllocator);
            gp_miSysPstDirectBufAllocator = NULL;
        }
        MI_SYS_Proc_DrvExit();
    }
    if (g_sysInitCount > 0)
        g_sysInitCount--;
    ret = MI_SUCCESS;
    DBG_INFO(3426, "g_sysInitCount:%d\n", g_sysInitCount);
    DBG_EXIT_OK(3429, "");

    CamOsTsemUp(&g_miSysGlobalSysInit);
    if (!g_sysInitCount)
        CamOsTsemDeinit(&g_miSysGlobalSysInit);
    return ret;
}

MI_S32 MI_SYS_IMPL_CheckExitReady(void)
{
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pstModDev = NULL;
    int i;
    int miDevNum;

    for (i = 0; i < 100; i++)
    {
        if (CAM_OS_LIST_EMPTY(&g_stMiSysModRefDbgParam.g_miSysGlobalDevList))
            return MI_SUCCESS;
        miDevNum = 0;
        CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.g_miSysGlobalDevList)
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
    DBG_ERR(3475, "--------------FAIL:MI_SYS_IMPL_ExitSYS TimeOut!!!---------------\n");
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        DBG_ERR(3479, "pstModDev:%d not exit!\n", pstModDev->eModuleId);
    }
    return MI_ERR_SYS_BUSY;
}

MI_S32 MI_SYS_IMPL_BindChnPortWithParam(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_BindParam_t *pstBindParam)
{
    MI_S32 ret;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(3494, "");
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
    if (!pstInputPort || pstInputPort->bEnableUserPicture || !pstBindParam)
    {
        DBG_EXIT_ERR(3501, "InputPort(%d %d %d %d) userPicture (%d) pstBindParam(%p)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId,
                     pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId, pstInputPort ? pstInputPort->bEnableUserPicture : 0, pstBindParam);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstSrcChnPort, TRUE);
    DBG_INFO(3509, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId,
             pstDstChnPort->u32PortId, pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
    DBG_INFO(3512, "pstBindParam(%d)\n", pstBindParam->eBindType);
    if (!pstOutputPort)
    {
        DBG_EXIT_ERR(3517, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    ret = _MI_SYS_IMPL_BindChannelPort(pstInputPort, pstOutputPort, pstBindParam, FALSE);
    if (ret != MI_SUCCESS)
        DBG_EXIT_ERR(3525, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId,
                     pstDstChnPort->u32PortId, pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
    DBG_EXIT_OK(3529, "");
    return ret;
}

MI_S32 MI_SYS_IMPL_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_BindType_e eBindType)
{
    MI_SYS_BindParam_t stBindParam = {.eBindType = eBindType};

    return MI_SYS_IMPL_BindChnPortWithParam(pstSrcChnPort, pstDstChnPort, &stBindParam);
}

MI_S32 MI_SYS_IMPL_UserSetChnOutPortBufExtConf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_U16 u16BufHAlignment;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(3550, "");
    if (!pstChnPort || !pstBufExtraConf)
    {
        DBG_EXIT_ERR(3554, "ILLEGAL_PARAM: pstBufExtraConf: %px\n", pstBufExtraConf);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(3562, "ILLEGAL_PARAM: unkown pstChnPort\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    u16BufHAlignment = pstBufExtraConf->u16BufHAlignment;
    if ((u16BufHAlignment & 0xf) || u16BufHAlignment > 256)
        DBG_WRN(3568, "user set u16BufHAlignment:%d need 16 alignment and be less than 256\n", u16BufHAlignment);
    _mi_sys_InitBufExtraConf(&pstOutputPort->stUserOutPutBufExtraRequirements);
    _MI_SYS_IMPL_MergeBufExtraRequirement(&pstOutputPort->stUserOutPutBufExtraRequirements, pstBufExtraConf);
    DBG_EXIT_OK(3573, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetChnOutputPortUserFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(3583, "");
    if (!pstChnPort || !pstFrcAttr)
    {
        DBG_EXIT_ERR(3588, "ILLEGAL_PARAM: pstChnPort %px pstFrcAttr %px\n", pstChnPort, pstFrcAttr);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(3596, "ILLEGAL_PARAM: unkown pstChnPort(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                     pstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!pstOutputPort->pstUserPort)
    {
        pstOutputPort->pstUserPort = CamOsMemAlloc(sizeof(MI_SYS_InputPort_t));
        if (!pstOutputPort->pstUserPort)
        {
            DBG_EXIT_ERR(3625, "alloc pstUserPort fail!! \n");
            return MI_ERR_SYS_SYS_NOTREADY;
        }
        _MI_SYS_IMPL_InitUserPort(pstOutputPort->pstUserPort, pstOutputPort);
    }
    MI_SYS_Frc_ResetInputPort(pstOutputPort->pstUserPort);
    MI_SYS_Frc_SetFrcAttr(pstOutputPort->pstUserPort, pstFrcAttr);
    DBG_EXIT_OK(3631, "InputPort(%d %d %d %d) pstFrcAttr(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                pstChnPort->u32PortId, pstFrcAttr->eStrategy, pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr)
{
    MI_S32 ret;
    MI_SYS_InputPort_t *pstInputPort;

    DBG_ENTER(3646, "");
    if (!pstChnPort || !pstFrcAttr)
    {
        DBG_EXIT_ERR(3651, "ILLEGAL_PARAM: pstChnPort %px pstFrcAttr %px\n", pstChnPort, pstFrcAttr);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort);
    if (!pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(3660, "ILLEGAL_PARAM: unkown InputPort(%d %d %d %d) \n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                     pstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    ret = MI_SYS_Frc_GetFrcAttr(pstInputPort, pstFrcAttr);
    if (ret == MI_SUCCESS)
        DBG_EXIT_OK(3669, "InputPort(%d %d %d %d) pstFrcAttr(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                    pstChnPort->u32PortId, pstFrcAttr->eStrategy, pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    else
        DBG_EXIT_ERR(3677, "InputPort(%d %d %d %d) pstFrcAttr(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                     pstChnPort->u32PortId, pstFrcAttr->eStrategy, pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    return ret;
}

MI_S32 MI_SYS_IMPL_SetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr)
{
    MI_S32 ret;
    MI_SYS_InputPort_t *pstInputPort;

    DBG_ENTER(3700, "");
    if (!pstChnPort)
    {
        DBG_EXIT_ERR(3705, "ILLEGAL_PARAM: pstChnPort %px pstFrcAttr %px\n", pstChnPort, pstFrcAttr);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort);
    if (!pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__ || !pstFrcAttr)
    {
        DBG_EXIT_ERR(3714, "InputPort(%d %d %d %d) \n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId, pstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstInputPort->pstBindPeerOutputPort && pstFrcAttr->eType == E_MI_SYS_FRC_TYPE_USERINJECT)
    {
        DBG_WRN(3722, "InputPort(%d %d %d %d) has bind relationship, please unbind first!\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                pstChnPort->u32PortId);
        DBG_EXIT_ERR(3725, "MI_ERR_SYS_NOT_SUPPORT: Operation Forbiden!\n");
        return MI_ERR_SYS_NOT_SUPPORT;
    }
    ret = MI_SYS_Frc_SetFrcAttr(pstInputPort, pstFrcAttr);
    if (ret == MI_SUCCESS)
        DBG_EXIT_OK(3732, "InputPort(%d %d %d %d) pstFrcAttr(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                    pstChnPort->u32PortId, pstFrcAttr->eStrategy, pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    else
        DBG_EXIT_ERR(3740, "InputPort(%d %d %d %d) pstFrcAttr(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                     pstChnPort->u32PortId, pstFrcAttr->eStrategy, pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    return ret;
}

MI_S32 MI_SYS_IMPL_QueryDevChnPortState(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bIsInputPort, MI_SYS_ChnPortState_t *pstState)
{
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pListCurDev = NULL;
    int find = 0;

    DBG_ENTER(3758, "");
    if (pstChnPort->eModId >= E_MI_MODULE_ID_MAX)
    {
        DBG_EXIT_ERR(3763, "ILLEGAL_PARAM: eModId %d\n", pstChnPort->eModId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.g_miSysGlobalDevList)
    {
        pListCurDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        if (pListCurDev)
        {
            MI_SYS_BUG_ON(3773, pListCurDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
            if (pListCurDev->eModuleId == pstChnPort->eModId && pListCurDev->u8DevId == pstChnPort->u32DevId)
            {
                find = 1;
                break;
            }
        }
    }
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    if (!find)
    {
        DBG_EXIT_ERR(3786, "DEV_NOT_STARTED: eModId %d u32DevId %d\n", pstChnPort->eModId, pstChnPort->u32DevId);
        return MI_ERR_SYS_DEV_NOT_STARTED;
    }
    if (pstChnPort->u32ChnId == (MI_U32)-1)
    {
        pstState->bEnable = TRUE;
        return MI_SUCCESS;
    }
    if (pstChnPort->u32ChnId >= pListCurDev->u16DevChnNum || pListCurDev->astDevChn[pstChnPort->u32ChnId].bChnEnable != TRUE)
        return MI_ERR_SYS_CHN_NOT_STARTED;
    if (pstChnPort->u32PortId == (MI_U32)-1)
    {
        pstState->bEnable = TRUE;
        return MI_SUCCESS;
    }
    if (bIsInputPort)
    {
        MI_SYS_InputPort_t *pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort);

        if (!pstInputPort)
            return MI_ERR_SYS_FAILED;
        pstState->bEnable = pstInputPort->bPortEnable;
        if (!pstState->bEnable)
            return MI_ERR_SYS_FAILED;
    }
    else
    {
        MI_SYS_OutputPort_t *pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);

        if (!pstOutputPort)
            return MI_ERR_SYS_FAILED;
        pstState->bEnable = pstOutputPort->bPortEnable;
        if (!pstState->bEnable)
            return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_BindAndEnableAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U16 u16ChnId)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevPass_t *pstDevPassNext, *pstDevPassPrev;
    MI_U8 u8PassIdxPrev, u8PassIdxNext;
    MI_U8 u8InnerBindInputPortId, u8InnerBindOutputPortId;
    MI_SYS_BindParam_t stBindParam;
    MI_SYS_ChnPortFrcAttr_t stFrcAttr;

    memset(&stBindParam, 0, sizeof(stBindParam));
    memset(&stFrcAttr, 0, sizeof(stFrcAttr));
    MI_SYS_BUG_ON(3845, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(3846, !pstModDev->u8DevPassNum);

    for (u8PassIdxPrev = 0; u8PassIdxPrev < pstModDev->u8DevPassNum - 1; u8PassIdxPrev++)
    {
        pstDevPassPrev = &pstModDev->pstDevPasses[u8PassIdxPrev];
        MI_SYS_BUG_ON(3852, !pstDevPassPrev);
        MI_SYS_BUG_ON(3853, pstDevPassPrev->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
        if (pstDevPassPrev->stPassOpsInfo.CheckPassSkipMode
            && pstDevPassPrev->stPassOpsInfo.CheckPassSkipMode(pstModDev, u16ChnId, pstModDev->pUsrData) != E_MI_SYS_PASS_SKIP_NONE)
            continue;

        for (u8PassIdxNext = u8PassIdxPrev + 1; u8PassIdxNext < pstModDev->u8DevPassNum; u8PassIdxNext++)
        {
            pstDevPassNext = &pstModDev->pstDevPasses[u8PassIdxNext];
            MI_SYS_BUG_ON(3867, !pstDevPassNext);
            MI_SYS_BUG_ON(3868, pstDevPassNext->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
            if (pstDevPassNext->stPassOpsInfo.CheckPassSkipMode
                && pstDevPassNext->stPassOpsInfo.CheckPassSkipMode(pstModDev, u16ChnId, pstModDev->pUsrData) != E_MI_SYS_PASS_SKIP_NONE)
                continue;

            u8InnerBindInputPortId = 0;
            if (pstDevPassNext->stPassOpsInfo.OnGetCurPassInnerBindInputPortId)
            {
                u8InnerBindInputPortId = pstDevPassNext->stPassOpsInfo.OnGetCurPassInnerBindInputPortId(pstModDev, u16ChnId, u8PassIdxNext, u8PassIdxPrev,
                                                                                                        pstModDev->pUsrData);
                MI_SYS_BUG_ON(3886, u8InnerBindInputPortId >= pstDevPassNext->u8InputPortNum);
            }

            if (pstDevPassPrev->stPassOpsInfo.OnGetCurPassInnerBindOutputPortId)
            {
                u8InnerBindOutputPortId = pstDevPassPrev->stPassOpsInfo.OnGetCurPassInnerBindOutputPortId(pstModDev, u16ChnId, u8PassIdxPrev, u8PassIdxNext,
                                                                                                          pstModDev->pUsrData);
                MI_SYS_BUG_ON(3901, u8InnerBindOutputPortId >= pstDevPassPrev->u8OutputPortNum);
            }
            else
            {
                u8InnerBindOutputPortId = pstDevPassPrev->u8OutputPortNum - 1;
            }

            pstInputPort = &pstModDev->astDevChn[u16ChnId].astChnPass[u8PassIdxNext].pstInputPorts[u8InnerBindInputPortId];
            pstOutputPort = &pstModDev->astDevChn[u16ChnId].astChnPass[u8PassIdxPrev].pstOutputPorts[u8InnerBindOutputPortId];
            stBindParam.eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
            stFrcAttr.eType = E_MI_SYS_FRC_TYPE_PIPELINE;
            stFrcAttr.eStrategy = E_MI_SYS_FRC_STRATEGY_BY_RATIO;
            stFrcAttr.u32SrcFrameRate = 1;
            stFrcAttr.u32DstFrameRate = 1;
            ret |= MI_SYS_Frc_SetFrcAttr(pstInputPort, &stFrcAttr);
            ret |= _MI_SYS_IMPL_BindChannelPort(pstInputPort, pstOutputPort, &stBindParam, TRUE);
            MI_SYS_IMPL_EnableOutputPort(pstModDev, u16ChnId, u8PassIdxPrev, u8InnerBindOutputPortId);
            MI_SYS_IMPL_EnableInputPort(pstModDev, u16ChnId, u8PassIdxNext, u8InnerBindInputPortId);
        }
    }
    return ret;
}

MI_S32 MI_SYS_IMPL_UnBindAndDisableAllInnerPasses(MI_SYS_ModDev_t *pstModDev, MI_U32 u16ChnId)
{
    MI_S32 ret = MI_ERR_SYS_FAILED;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_InputPort_t *pstInputPort;
    MI_U8 u8PassIdx, u8PassNext;
    MI_SYS_ChnPass_t *pstPassNext;
    MI_SYS_OutputPort_t *pstBindPeerOutputPort;
    MI_U8 u8BindInputPortId;

    MI_SYS_BUG_ON(3939, u16ChnId >= pstModDev->u16DevChnNum);
    pstDevChn = &pstModDev->astDevChn[u16ChnId];
    for (u8PassIdx = 0; u8PassIdx < pstModDev->u8DevPassNum - 1; u8PassIdx++)
    {
        for (u8PassNext = u8PassIdx + 1; u8PassNext < pstModDev->u8DevPassNum; u8PassNext++)
        {
            pstPassNext = &pstDevChn->astChnPass[u8PassNext];
            u8BindInputPortId = 0;
            if (pstPassNext->pstDevPass->stPassOpsInfo.OnGetCurPassInnerBindInputPortId)
            {
                u8BindInputPortId = pstPassNext->pstDevPass->stPassOpsInfo.OnGetCurPassInnerBindInputPortId(pstModDev, u16ChnId, u8PassNext, u8PassIdx,
                                                                                                            pstModDev->pUsrData);
                MI_SYS_BUG_ON(3956, u8BindInputPortId >= pstPassNext->pstDevPass->u8InputPortNum);
            }
            pstInputPort = &pstPassNext->pstInputPorts[u8BindInputPortId];
            pstBindPeerOutputPort = pstInputPort->pstBindPeerOutputPort;
            if (pstBindPeerOutputPort && pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev == pstModDev
                && pstBindPeerOutputPort->pstDevPass->u8PassId == u8PassIdx)
            {
                MI_SYS_IMPL_DisableOutputPort(pstModDev, u16ChnId, u8PassIdx, pstBindPeerOutputPort->u8PortId, 0);
                MI_SYS_IMPL_DisableInputPort(pstModDev, u16ChnId, u8PassNext, u8BindInputPortId, 0);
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

    DBG_ENTER(3984, "");
    if (!pstSrcChnPort && !pstDstChnPort)
    {
        DBG_WRN(3988, "PARAM pstSrcChnPort and pstDstChnPort are NULL!!!\n");
        return MI_SUCCESS;
    }
    if (!pstSrcChnPort)
    {
        pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
        if (!pstInputPort)
        {
            DBG_EXIT_ERR(3998, "InputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId);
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
            DBG_EXIT_ERR(4020, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        ret = MI_ERR_SYS_FAILED;
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstOutputPort->stBindPeerInputPortList)
        {
            pstInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
            ret = _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
            if (ret != MI_SUCCESS)
            {
                DBG_EXIT_ERR(4034, "OutputPort(%d %d %d %d) , ret = %x\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId,
                             pstSrcChnPort->u32PortId, ret);
                return ret;
            }
        }
        return ret;
    }

    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
    if (!pstInputPort)
    {
        DBG_EXIT_ERR(4045, "InputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstSrcChnPort, TRUE);
    if (!pstOutputPort)
    {
        DBG_EXIT_ERR(4053, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    ret = _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
    if (ret != MI_SUCCESS)
        DBG_EXIT_ERR(4061, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d) , ret = %x\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId,
                     pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId, pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId,
                     pstSrcChnPort->u32PortId, ret);
    DBG_EXIT_OK(4065, "");
    return ret;
}

MI_S32 MI_SYS_IMPL_InjectBuf(MI_SYS_BUF_HANDLE handle, MI_SYS_ChnPort_t *pstChnInputPort)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_InputPort_t *pstInputPort;
    MI_S32 ret;
    struct MI_SYS_DevPass_s *pstDevPass;

    DBG_ENTER(4077, "");
    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&g_miSysBufHandleIdr, handle);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(4083, "handle illegal %d\n", handle);
        CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT && pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
    {
        DBG_EXIT_ERR(4090, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnInputPort);
    if (!pstInputPort)
    {
        DBG_EXIT_ERR(4100, "InputPort(%d %d %d %d)\n", pstChnInputPort->eModId, pstChnInputPort->u32DevId, pstChnInputPort->u32ChnId,
                     pstChnInputPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
        MI_SYS_Vma_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
    ret = MI_SYS_Pass_EnqueueBufToInputPort(NULL, pstHandleData->pstBufRef, pstInputPort, NULL, TRUE);
    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    CamOsIdrRemove(&g_miSysBufHandleIdr, handle);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_DEL(&pstHandleData->list);
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
    MI_SYS_Buf_ReleaseBufref(pstHandleData->pstBufRef);
    CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, pstHandleData);
    if (ret)
        DBG_EXIT_ERR(4125, "AddBufrefIntoInputUsrInjectQueue Fail ret = %d\n", ret);
    pstDevPass = pstInputPort->pstDevPass;
    MI_SYS_BUG_ON(4129, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    DBG_EXIT_OK(4131, "");
    return ret;
}

MI_S32 MI_SYS_IMPL_GetVersion(MI_SYS_Version_t *pstVersion)
{
    MI_U32 len;

    DBG_ENTER(4139, "");
    CamOsMemset(pstVersion->u8Version, 0, sizeof(pstVersion->u8Version));
    len = CamOsStrlen(MI_SYS_VERSION_STRING);
    if (len >= sizeof(pstVersion->u8Version) - 1)
        len = sizeof(pstVersion->u8Version) - 1;
    CamOsMemcpy(pstVersion->u8Version, MI_SYS_VERSION_STRING, len);
    DBG_INFO(4144, "%s:%d\n", pstVersion->u8Version, CamOsStrlen((char *)pstVersion->u8Version));
    DBG_EXIT_OK(4145, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetCurPts(MI_U64 *pu64Pts)
{
    CamOsTimespec_t ts;

    DBG_ENTER(4154, "");
    CamOsGetMonotonicTime(&ts);
    *pu64Pts = g_ptsBase - g_ptsBaseMonoUs + (MI_U64)ts.nSec * 1000000 + ts.nNanoSec / 1000;
    DBG_EXIT_OK(4160, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_InitPtsBase(MI_U64 u64PtsBase)
{
    CamOsTimespec_t ts;

    DBG_ENTER(4168, "");
    g_ptsBase = u64PtsBase;
    CamOsGetMonotonicTime(&ts);
    g_ptsBaseMonoUs = (MI_U64)ts.nSec * 1000000 + ts.nNanoSec / 1000;
    DBG_EXIT_OK(4173, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SyncPts(MI_U64 u64Pts)
{
    CamOsTimespec_t ts;

    DBG_ENTER(4181, "");
    g_ptsBase = u64Pts;
    CamOsGetMonotonicTime(&ts);
    g_ptsBaseMonoUs = (MI_U64)ts.nSec * 1000000 + ts.nNanoSec / 1000;
    DBG_EXIT_OK(4185, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetReg(MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask)
{
    MI_PHY phyAddr;
    MI_U32 u32Size;
    MI_U32 u32RegAddrAlign;

    DBG_ENTER(4196, "");
    phyAddr = Chip_Get_RIU_Phys();
    u32Size = Chip_Get_RIU_Size();
    if (u32RegAddr >= phyAddr && u32RegAddr < phyAddr + u32Size)
    {
        u32RegAddrAlign = u32RegAddr & ~0x3;
        OUTREGMSK16(u32RegAddrAlign, u16Value, u16Mask);
    }
    else
    {
        DBG_ERR(4211, "RegAddr %lx is overstep, should between %llx and %llx\n", u32RegAddr, phyAddr, phyAddr + u32Size);
        return MI_ERR_SYS_FAILED;
    }
    DBG_EXIT_OK(4214, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetReg(MI_U32 u32RegAddr, MI_U16 *pu16Value)
{
    MI_PHY phyAddr;
    MI_U32 u32Size;
    MI_U32 u32RegAddrAlign;

    DBG_ENTER(4230, "");
    phyAddr = Chip_Get_RIU_Phys();
    u32Size = Chip_Get_RIU_Size();
    if (u32RegAddr >= phyAddr && u32RegAddr < phyAddr + u32Size)
    {
        u32RegAddrAlign = u32RegAddr & ~0x3;
        *pu16Value = INREG16(u32RegAddrAlign);
    }
    else
    {
        DBG_ERR(4245, "RegAddr %lx is overstep, should between %llx and %llx\n", u32RegAddr, phyAddr, phyAddr + u32Size);
        return MI_ERR_SYS_FAILED;
    }
    DBG_EXIT_OK(4248, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetChnMMAConf(MI_ModuleId_e eModId, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 *pu8MMAHeapName)
{
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pstModDev;
    char *duplicatedName;

    DBG_ENTER(4263, "");
    duplicatedName = mi_strndup(pu8MMAHeapName, 64);
    if (!duplicatedName)
    {
        DBG_EXIT_ERR(4269, "\n");
        return MI_ERR_SYS_NOMEM;
    }
    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(4277, !pstModDev);
        MI_SYS_BUG_ON(4278, pstModDev->u8DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(4279, pstModDev->u8DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(4282, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
        if (pstModDev->eModuleId == eModId && pstModDev->u8DevId == u8DevId)
        {
            if (u16ChnId >= pstModDev->u16DevChnNum)
            {
                DBG_EXIT_ERR(4288, "ModuleId:%d ChnId:%d, DevChnNum:%d", eModId, u16ChnId, pstModDev->u16DevChnNum);
                CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
                CamOsMemRelease(duplicatedName);
                return MI_ERR_SYS_ILLEGAL_PARAM;
            }
            if (pstModDev->astDevChn[u16ChnId].pu8MMAHeapName)
                CamOsMemRelease(pstModDev->astDevChn[u16ChnId].pu8MMAHeapName);
            pstModDev->astDevChn[u16ChnId].pu8MMAHeapName = duplicatedName;
            DBG_EXIT_OK(4299, "");
            CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
            return MI_SUCCESS;
        }
    }
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    DBG_EXIT_ERR(4307, "ModuleId:%d DevId:%d ChnId:%d", eModId, u8DevId, u16ChnId);
    CamOsMemRelease(duplicatedName);
    return MI_ERR_SYS_FAILED;
}

MI_S32 MI_SYS_IMPL_GetChnMMAConf(MI_ModuleId_e eModId, MI_U8 u8DevId, MI_U16 u16ChnId, void *data, MI_U32 u32Length)
{
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pstModDev;

    DBG_ENTER(4323, "");
    if (!u32Length)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(4331, !pstModDev);
        MI_SYS_BUG_ON(4332, pstModDev->u8DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(4333, pstModDev->u8DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(4336, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
        if (pstModDev->eModuleId == eModId && pstModDev->u8DevId == u8DevId)
        {
            if (u16ChnId >= pstModDev->u16DevChnNum)
            {
                DBG_EXIT_ERR(4343, "ModuleId:%d ChnId:%d, DevChnNum:%d", eModId, u16ChnId, pstModDev->u16DevChnNum);
                CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
                return MI_ERR_SYS_ILLEGAL_PARAM;
            }
            if (pstModDev->astDevChn[u16ChnId].pu8MMAHeapName)
            {
                u32Length = u32Length >= 64 ? 64 : u32Length;
                CamOsStrncpy(data, pstModDev->astDevChn[u16ChnId].pu8MMAHeapName, u32Length);
                ((char *)data)[u32Length - 1] = 0;
            }
            else
            {
                ((char *)data)[0] = 0;
            }
            DBG_EXIT_OK(4356, "");
            CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
            return MI_SUCCESS;
        }
    }
    DBG_EXIT_ERR(4363, "ModuleId:%d DevId:%d ChnId:%d", eModId, u8DevId, u16ChnId);
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    return MI_ERR_SYS_FAILED;
}

MI_SYS_OutputPort_t *_MI_SYS_IMPL_GetInputportPeer(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(4373, !pstInputPort);
    if (CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList))
    {
        MI_SYS_BUG_ON(4377, pstInputPort->pstBindPeerOutputPort);
        return NULL;
    }
    MI_SYS_BUG_ON(4381, !pstInputPort->pstBindPeerOutputPort);
    _MI_SYS_IMPL_CheckInputOutputBindCoherence(pstInputPort, pstInputPort->pstBindPeerOutputPort);
    return pstInputPort->pstBindPeerOutputPort;
}

MI_S32 MI_SYS_IMPL_GetBindbyDest(MI_SYS_ChnPort_t *pstChnInputPort, MI_SYS_ChnPort_t *pstChnOutputPort, MI_SYS_BindType_e *peBindType)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(4393, "");
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnInputPort);
    if (!pstInputPort)
    {
        DBG_INFO(4398, "check pstInputPort:0x%x\n", pstInputPort);
        return MI_ERR_SYS_UNEXIST;
    }
    pstOutputPort = _MI_SYS_IMPL_GetInputportPeer(pstInputPort);
    if (!pstOutputPort)
    {
        DBG_INFO(4406, "check pstOutputPort:0x%x\n", pstOutputPort);
        return MI_ERR_SYS_UNEXIST;
    }
    pstChnOutputPort->eModId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
    pstChnOutputPort->u32DevId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId;
    pstChnOutputPort->u32ChnId = pstOutputPort->pstChnPass->pstDevChn->u16ChannelId;
    pstChnOutputPort->u32PortId = pstOutputPort->u8PortId;
    *peBindType = pstInputPort->eBindType;
    DBG_EXIT_OK(4416, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U8 u8UserFrameDepth, MI_U8 u8BufQueueDepth)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_InputPort_t *pstInputPort;

    DBG_ENTER(4427, "");
    if (!pstChnPort || !u8BufQueueDepth || u8UserFrameDepth > u8BufQueueDepth)
    {
        DBG_EXIT_ERR(4432, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(4440, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (u8UserFrameDepth)
    {
        CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
        if (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
        {
            pstInputPort = CAM_OS_CONTAINER_OF(pstOutputPort->stBindPeerInputPortList.pNext, MI_SYS_InputPort_t, stBindRelationShipList);
            if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
            {
                CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
                DBG_WRN(4462, "eBindType = %d, Don't Set This OutputPort User Depth.\n", pstInputPort->eBindType);
                return MI_ERR_SYS_NOT_SUPPORT;
            }
        }
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        pstOutputPort->u8OutputPortBufCntQuota = u8BufQueueDepth;
        pstOutputPort->u8UsrFifoCount = u8UserFrameDepth;
        while (u8UserFrameDepth < pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count)
        {
            pstBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stUsrGetFifoBufQueue);
            if (pstBufRef)
                MI_SYS_Buf_ReleaseBufref(pstBufRef);
        }
    }
    else
    {
        pstOutputPort->u8UsrFifoCount = u8UserFrameDepth;
        pstOutputPort->u8OutputPortBufCntQuota = u8BufQueueDepth;
        while ((pstBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stUsrGetFifoBufQueue)) != NULL)
            MI_SYS_Buf_ReleaseBufref(pstBufRef);
    }
    DBG_EXIT_OK(4491, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U8 *pu8UserFrameDepth, MI_U8 *pu8BufQueueDepth)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(4502, "");
    if (!pstChnPort || !pu8UserFrameDepth || !pu8BufQueueDepth)
    {
        DBG_EXIT_ERR(4507, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(4515, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    *pu8UserFrameDepth = pstOutputPort->u8UsrFifoCount;
    *pu8BufQueueDepth = pstOutputPort->u8OutputPortBufCntQuota;
    DBG_EXIT_OK(4523, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableChnOutputPortLowLatency(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bEnable, MI_U32 u32Param)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(4533, "");
    if (!pstChnPort)
    {
        DBG_EXIT_ERR(4538, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(4546, "\n");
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
    DBG_EXIT_OK(4563, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U8 u8ExtraFlags)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_InputPort_t *pstInputPort;
    MI_S32 ret;

    DBG_ENTER(4578, "");
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort)
    {
        DBG_ERR(4583, "not found [eModId %d,u8DevId %u, chnID=%u, outputPortId=%u]. check your param!!!\n", pstChnPort->eModId, pstChnPort->u32DevId,
                pstChnPort->u32ChnId, pstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(4589, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    if (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
    {
        pstInputPort = CAM_OS_CONTAINER_OF(pstOutputPort->stBindPeerInputPortList.pNext, MI_SYS_InputPort_t, stBindRelationShipList);
        if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
            DBG_WRN(4606, "eBindType = %d, Don't Get This OutputPort Buf\n", pstInputPort->eBindType);
            return MI_ERR_SYS_NOT_SUPPORT;
        }
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    pstBufRef = _MI_SYS_IMPL_UserGetOutputPortBuf(pstOutputPort);
    if (!pstBufRef)
        return MI_ERR_SYS_NOBUF;
    pstHandleData = CamOsMemCacheAlloc(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep);
    if (!pstHandleData)
    {
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
        DBG_EXIT_ERR(4624, "\n");
        return MI_ERR_SYS_NOMEM;
    }
    pstHandleData->eBufType = E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT;
    pstHandleData->pstBufRef = pstBufRef;
    pstHandleData->stChnPort = *pstChnPort;
    pstHandleData->v2BufInfo = 0;
    if (u8ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
    {
        ret = MI_SYS_Vma_MmapToUserVirAddr(pstBufRef, TRUE);
        if (ret)
        {
            CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, pstHandleData);
            MI_SYS_Buf_ReleaseBufref(pstBufRef);
            *BufHandle = MI_SYS_INVALID_BUF_HANDLE;
            DBG_EXIT_ERR(4640, "ret = %d\n", ret);
            return ret;
        }
    }
    *pstBufInfo = pstBufRef->bufinfo;
    DBG_EXIT_OK(4647, "");
    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    *BufHandle = CamOsIdrAlloc(&g_miSysBufHandleIdr, pstHandleData, 0x2000, 0x3fff);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    if ((MI_S32)*BufHandle < 0)
    {
        MI_SYS_Vma_UnMmapUserVirAddr(pstBufRef, FALSE);
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
        CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, pstHandleData);
        DBG_EXIT_ERR(4660, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstHandleData->BufHandle = *BufHandle;
    pstHandleData->s32Pid = MI_SYS_GetPid();
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_ADD(&pstHandleData->list, &g_miSysUserGetbufInfoList);
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
    pstHandleData->u8ExtraFlags = u8ExtraFlags;
    MI_SYS_BUG_ON(4678, !pstOutputPort->pstDevPass || pstOutputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_OutputPort_t *pstOutputPort;

    DBG_ENTER(4690, "");
    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&g_miSysBufHandleIdr, BufHandle);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(4696, "BufHandle error %d\n", BufHandle);
        CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
    {
        DBG_EXIT_ERR(4703, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsIdrRemove(&g_miSysBufHandleIdr, BufHandle);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    if (pstHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
        MI_SYS_Vma_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
    pstOutputPort = (MI_SYS_OutputPort_t *)pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(4716, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_Buf_ReleaseBufref(pstHandleData->pstBufRef);
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    if (!(pstHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_REMOVED))
        CAM_OS_LIST_DEL(&pstHandleData->list);
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
    CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, pstHandleData);
    DBG_EXIT_OK(4727, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_S32 s32TimeOutMS, MI_U8 u8ExtraFlags)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_S32 ret;

    DBG_ENTER(4742, "");
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort);
    if (!pstInputPort)
    {
        DBG_ERR(4746, "not found [eModId %d,u8DevId %u, chnID=%u, inputPortId=%u]. check your param!!!\n", pstChnPort->eModId, pstChnPort->u32DevId,
                pstChnPort->u32ChnId, pstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(4752, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstBufRef = _MI_SYS_IMPL_UserGetInputPortBuf(pstInputPort, pstBufConf, s32TimeOutMS);
    if (!pstBufRef)
    {
        *BufHandle = MI_SYS_INVALID_BUF_HANDLE;
        return MI_ERR_SYS_NOBUF;
    }
    pstHandleData = CamOsMemCacheAlloc(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep);
    if (!pstHandleData)
    {
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
        *BufHandle = MI_SYS_INVALID_BUF_HANDLE;
        DBG_EXIT_ERR(4766, "\n");
        return MI_ERR_SYS_NOMEM;
    }
    CamOsMemset(pstHandleData, 0, sizeof(MI_SYS_BufHandleIdrData_t));
    pstHandleData->eBufType = E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT;
    pstHandleData->pstBufRef = pstBufRef;
    pstHandleData->stChnPort = *pstChnPort;
    pstHandleData->v2BufInfo = 0;
    if (u8ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
    {
        ret = MI_SYS_Vma_MmapToUserVirAddr(pstBufRef, FALSE);
        if (ret)
        {
            CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, pstHandleData);
            MI_SYS_Buf_ReleaseBufref(pstBufRef);
            *BufHandle = MI_SYS_INVALID_BUF_HANDLE;
            DBG_EXIT_ERR(4784, "ret = %d\n", ret);
            return ret;
        }
    }
    *pstBufInfo = pstBufRef->bufinfo;
    MI_SYS_BUG_ON(4792, !pstInputPort->pstDevPass || pstInputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    DBG_EXIT_OK(4794, "");
    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    *BufHandle = CamOsIdrAlloc(&g_miSysBufHandleIdr, pstHandleData, 0x40, 0x1fff);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    if ((MI_S32)*BufHandle < 0)
    {
        MI_SYS_Vma_UnMmapUserVirAddr(pstHandleData->pstBufRef, FALSE);
        MI_SYS_Buf_ReleaseBufref(pstHandleData->pstBufRef);
        CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, pstHandleData);
        DBG_EXIT_ERR(4807, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstHandleData->BufHandle = *BufHandle;
    pstHandleData->s32Pid = MI_SYS_GetPid();
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_ADD(&pstHandleData->list, &g_miSysUserGetbufInfoList);
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
    pstHandleData->u8ExtraFlags = u8ExtraFlags;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_InputPort_t *pstInputPort;

    DBG_ENTER(4834, "");
    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&g_miSysBufHandleIdr, BufHandle);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(4841, "BufHandle error %d\n", BufHandle);
        CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
    {
        DBG_EXIT_ERR(4849, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstBufInfo && _MI_SYS_IMPL_CopyBufinfoFromUsr(&pstHandleData->pstBufRef->bufinfo, pstBufInfo))
    {
        DBG_ERR(4860, "User modified some bufinfo areas that are not allowed to be modified!\n");
        CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsIdrRemove(&g_miSysBufHandleIdr, BufHandle);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    if (bDropBuf)
    {
        if (pstHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
            MI_SYS_Vma_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
        MI_SYS_Buf_ReleaseBufref(pstHandleData->pstBufRef);
        CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
        if (!(pstHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_REMOVED))
            CAM_OS_LIST_DEL(&pstHandleData->list);
        CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
        CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, pstHandleData);
        DBG_EXIT_OK(4884, "");
        return MI_SUCCESS;
    }
    if (pstHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
        MI_SYS_Vma_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
    pstInputPort = (MI_SYS_InputPort_t *)pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(4895, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstHandleData->pstBufRef->bufinfo.u32SequenceNumber = -1;
    pstHandleData->pstBufRef->u32InferFrameNumber = -1;
    pstHandleData->pstBufRef->stChnPipeLatency.s64TaskBufContentTimeStampInNS = mi_sys_get_boot_time_in_ns();
    MI_SYS_Pass_EnqueueBufToInputPort(NULL, pstHandleData->pstBufRef, pstInputPort, NULL, TRUE);
    MI_SYS_Buf_ReleaseBufref(pstHandleData->pstBufRef);
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    if (!(pstHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_REMOVED))
        CAM_OS_LIST_DEL(&pstHandleData->list);
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
    CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, pstHandleData);
    DBG_EXIT_OK(4916, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_HwTimer(void *pUsrData)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData = (MI_SYS_BufHandleIdrData_t *)pUsrData;

    MI_SYS_BUG_ON(4926, !pstHandleData || pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT);
    CamOsAtomicSet(&pstHandleData->pstUserPictureWorkThreadInfo->bWakeUp, TRUE);
    CamOsConditionWakeUpAll(&pstHandleData->pstUserPictureWorkThreadInfo->user_picture_thread_waitqueue);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableUserPicture(MI_SYS_BUF_HANDLE BufHandle)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_InputPort_t *pstInputPort;
    MI_S32 ret;

    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&g_miSysBufHandleIdr, BufHandle);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(4946, "BufHandle error %d\n", BufHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
    {
        DBG_EXIT_ERR(4953, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!pstHandleData->pstUserPictureWorkThreadInfo)
    {
        DBG_EXIT_ERR(4960, "pstHandleData->pstUserPictureWorkThreadInfo error\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstInputPort = (MI_SYS_InputPort_t *)pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(4965, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (pstInputPort->bEnableUserPicture)
        return MI_SUCCESS;
    if (pstInputPort->pstBindPeerOutputPort)
    {
        DBG_EXIT_ERR(4976, "input port  [M:%d CH:%d IN:%d] already bind\n", pstInputPort->pstDevPass->pstModDev->eModuleId,
                     pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId);
        return MI_ERR_SYS_FAILED;
    }
    ret = MI_SYS_Timer_Register(gp_hSysDrv, MI_SYS_IMPL_HwTimer, pstHandleData,
                                1000 / pstHandleData->pstUserPictureWorkThreadInfo->stUserPictureInfo.u32SrcFrc,
                                &pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle);
    if (ret)
    {
        DBG_ERR(4993, "MI_SYS_Timer_Register failed %x", ret);
        return ret;
    }
    CamOsAtomicSet(&pstHandleData->pstUserPictureWorkThreadInfo->bEnable, TRUE);
    pstInputPort->bEnableUserPicture = TRUE;
    MI_SYS_Timer_Enable(gp_hSysDrv, pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle);
    return ret;
}

MI_S32 MI_SYS_IMPL_ChnInputPortSetUserPicture(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_UserPictureInfo_t *pstUserPictureInfo)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_InputPort_t *pstInputPort;
    CamOsThreadAttrb_t tAttr = {0};
    int i;

    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&g_miSysBufHandleIdr, BufHandle);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(5016, "BufHandle error %d\n", BufHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
    {
        DBG_EXIT_ERR(5023, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->pstUserPictureWorkThreadInfo)
    {
        DBG_WRN(5030, "pstHandleData is busy\n", pstHandleData);
        return MI_ERR_SYS_BUSY;
    }
    if (!pstUserPictureInfo->u32SrcFrc || pstUserPictureInfo->u32SrcFrc > 1000)
    {
        DBG_EXIT_ERR(5037, "u32SrcFrc Error %d\n", pstUserPictureInfo->u32SrcFrc);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstInputPort = (MI_SYS_InputPort_t *)pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(5042, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (pstHandleData->pstUserPictureWorkThreadInfo || pstInputPort->bEnableUserPicture)
    {
        DBG_EXIT_ERR(5046, "pstHandleData->pstUserPictureWorkThreadInfo(%px) error  %d\n", pstHandleData->pstUserPictureWorkThreadInfo,
                     pstInputPort->bEnableUserPicture);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstHandleData->pstUserPictureWorkThreadInfo = CamOsMemAlloc(sizeof(MI_SYS_UserPictureWotkThreadInfo_t));
    if (!pstHandleData->pstUserPictureWorkThreadInfo)
    {
        DBG_EXIT_ERR(5055, "alloc pstUserPictureWorkThreadInfo fail\n");
        return MI_ERR_SYS_NOMEM;
    }
    if (pstHandleData->pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        MI_SYS_Vma_FlushInvCache((void *)(MI_VIRT)pstHandleData->pstBufRef->bufinfo.stRawData.p64VirAddr,
                                 MI_SYS_ALIGN_CACHELINE(pstHandleData->pstBufRef->bufinfo.stRawData.u32BufSize));
    }
    else if (pstHandleData->pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
    }
    else if (pstHandleData->pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        for (i = 0; i < pstHandleData->pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            if (pstHandleData->pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize)
                MI_SYS_Vma_FlushInvCache((void *)(MI_VIRT)pstHandleData->pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[0],
                                         MI_SYS_ALIGN_CACHELINE(pstHandleData->pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize));
        }
    }
    else if (pstHandleData->pstBufRef->bufinfo.stFrameData.u32BufSize)
    {
        MI_SYS_Vma_FlushInvCache((void *)(MI_VIRT)pstHandleData->pstBufRef->bufinfo.stFrameData.p64VirAddr[0],
                                 MI_SYS_ALIGN_CACHELINE(pstHandleData->pstBufRef->bufinfo.stFrameData.u32BufSize));
    }
    pstHandleData->pstUserPictureWorkThreadInfo->stUserPictureInfo = *pstUserPictureInfo;
    CamOsConditionInit(&pstHandleData->pstUserPictureWorkThreadInfo->user_picture_thread_waitqueue);
    tAttr.nPriority = 95;
    tAttr.nStackSize = 0;
    tAttr.szName = "user_picture";
    if (CamOsThreadCreate(&pstHandleData->pstUserPictureWorkThreadInfo->user_picture_thread_handle, &tAttr, mi_sys_internal_user_picture_worker_thread,
                          pstHandleData))
    {
        CamOsMemRelease(pstHandleData->pstUserPictureWorkThreadInfo);
        pstHandleData->pstUserPictureWorkThreadInfo = NULL;
        DBG_EXIT_ERR(5101, "create user picture work thread fail\n");
        return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableUserPicture(MI_SYS_BUF_HANDLE BufHandle)
{
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_InputPort_t *pstInputPort;

    CamOsMutexLock(&g_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&g_miSysBufHandleIdr, BufHandle);
    CamOsMutexUnlock(&g_miSysBufHandleIdrMutex);
    if (!pstHandleData || !pstHandleData->pstUserPictureWorkThreadInfo)
    {
        DBG_EXIT_ERR(5124, "BufHandle error %d\n", BufHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
    {
        DBG_EXIT_ERR(5131, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstInputPort = (MI_SYS_InputPort_t *)pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(5136, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!pstInputPort->bEnableUserPicture)
        DBG_WRN(5140, "user picture work thread not enable\n");
    pstInputPort->bEnableUserPicture = FALSE;
    CamOsAtomicSet(&pstHandleData->pstUserPictureWorkThreadInfo->bEnable, FALSE);
    if (pstHandleData->pstUserPictureWorkThreadInfo->user_picture_thread_handle)
    {
        if (pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle)
            MI_SYS_Timer_Mod(gp_hSysDrv, pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle, 1, -1);
        _MI_SYS_IMPL_DestroyThread(pstHandleData->pstUserPictureWorkThreadInfo->user_picture_thread_handle);
    }
    if (pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle)
    {
        MI_SYS_Timer_Disable(gp_hSysDrv, pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle);
        MI_SYS_Timer_UnRegister(gp_hSysDrv, pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle);
    }
    if (pstHandleData->pstUserPictureWorkThreadInfo)
    {
        CamOsMemRelease(pstHandleData->pstUserPictureWorkThreadInfo);
        pstHandleData->pstUserPictureWorkThreadInfo = NULL;
    }
    MI_SYS_IMPL_ChnInputPortPutBuf(BufHandle, &pstHandleData->pstBufRef->bufinfo, TRUE);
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
            MI_SYS_BufFieldInfo_t *pstBufInfo = (MI_SYS_BufFieldInfo_t *)&pstHandleData->v2BufInfo;

            MI_SYS_BUG_ON(5197, pstBufInfo->mMagicNum != __MI_SYS_BUFINFO_MAGIC_NUM__);
            if (pstBufInfo->mModDev == (MI_VIRT)pstModDev)
            {
                pstHandleData->u8ExtraFlags |= MI_SYS_HANDLE_FLAG_REMOVED;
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
            CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, pstHandleData);
        }
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevChnPriMMAHeap, pstDevChnPriMMAHeapTmp, &g_miSysModulePriMmaHeapDevList[pstModDev->eModuleId], list_dev_chn_heap)
    {
        MI_SYS_BUG_ON(5222, !pstDevChnPriMMAHeap);
        if (pstDevChnPriMMAHeap->au8MmaName[0])
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &pstDevChnPriMMAHeap->list_of_alloc_buffinfo, list)
            {
                if (pstHandleData->stChnPort.u32DevId == pstModDev->u8DevId)
                {
                    CAM_OS_LIST_DEL(&pstHandleData->list);
                    MI_SYS_Mma_PrivateDevChnHeapFree(pstModDev, pstHandleData->phyAddr);
                    CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, pstHandleData);
                }
            }
            MI_SYS_Mma_ConfigDevChnPrivateHeap(pstModDev->eModuleId, -1, pstDevChnPriMMAHeap->s16ChnId, NULL, 0);
        }
    }
    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[E_MI_MODULE_ID_SYS]);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevChnPriMMAHeap, pstDevChnPriMMAHeapTmp, &g_miSysModulePriMmaHeapDevList[E_MI_MODULE_ID_SYS], list_dev_chn_heap)
    {
        if (pstDevChnPriMMAHeap->au8MmaName[0])
            MI_SYS_Chunk_ExchangeBufinfo(&pstDevChnPriMMAHeap->privheap_chunk_mgr, E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE, pstModDev);
    }
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[E_MI_MODULE_ID_SYS]);
    return MI_SUCCESS;
}

MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, void *pstModuleParam, CamProcEntry_t *proc_dir_entry)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_DevPass_t *pstDevPasses;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap;
    struct CamOsListHead_t *pos;
    MI_U32 s32InitChnCnt = 0, s32InitPassCnt = 0;
    MI_U32 i;

    DBG_ENTER(5272, "");
    MI_SYS_BUG_ON(5274, pstModuleInfo->u8DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
    MI_SYS_BUG_ON(5275, pstModuleInfo->u8DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
    MI_SYS_BUG_ON(5276, pstModuleInfo->u8DevPassNum > MI_SYS_MAX_PASS_CNT);
    MI_SYS_BUG_ON(5277, pstModuleInfo->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    if ((MI_U32)pstModuleInfo->eModuleId >= E_MI_MODULE_ID_MAX)
    {
        DBG_EXIT_ERR(5278, "ILLEGAL_PARAM: eModuleId %d\n", pstModuleInfo->eModuleId);
        return NULL;
    }
    if (_MI_SYS_IMPL_GetModDevInfoById(pstModuleInfo->eModuleId, pstModuleInfo->u8DevId))
    {
        DBG_EXIT_OK(5281, "");
        return NULL;
    }
    DBG_INFO(5287, "eModuleId:%d, u8DevPassNum:%d u16DevChnNum:%d, u8DevId:%d, u8InputPortNum:%d, u8OutputPortNum:%d, size:%d\n",
             pstModuleInfo->eModuleId, pstModuleInfo->u8DevPassNum, pstModuleInfo->u16DevChnNum, pstModuleInfo->u8DevId, pstModuleInfo->u8DevInputPortNum,
             pstModuleInfo->u8DevOutputPortNum, sizeof(MI_SYS_ModDev_t) + sizeof(MI_SYS_DevChn_t) * pstModuleInfo->u16DevChnNum);
    pstModDev = CamOsMemAlloc(sizeof(MI_SYS_ModDev_t) + sizeof(MI_SYS_DevChn_t) * pstModuleInfo->u16DevChnNum);
    if (!pstModDev)
    {
        DBG_EXIT_ERR(5297, "CamOsMemAlloc pstModDev Faild\n");
        return NULL;
    }
    pstModDev->u8DevInputPortNum = pstModuleInfo->u8DevInputPortNum;
    pstModDev->u8DevOutputPortNum = pstModuleInfo->u8DevOutputPortNum;
    pstModDev->u16DevChnNum = pstModuleInfo->u16DevChnNum;
    pstModDev->u8DevId = pstModuleInfo->u8DevId;
    pstModDev->eModuleId = pstModuleInfo->eModuleId;
    pstModDev->u8DevPassNum = pstModuleInfo->u8DevPassNum;
    pstModDev->bEnableChnIsrCheck = pstModuleInfo->bEnableChnIsrCheck;
    pstModDev->bCountDelayTask = pstModuleInfo->bCountDelayTask;
    pstModDev->bSchedFifo = pstModuleInfo->bSchedFifo;
    pstModDev->bUseRingHeapStride = pstModuleInfo->bUseRingHeapStride;
    pstModDev->u32SchedRuntime = pstModuleInfo->u32SchedRuntime;
    pstModDev->u32SchedDeadline = pstModuleInfo->u32SchedDeadline;
    pstModDev->u64DevAddrRange = pstModuleInfo->u64DevAddrRange;
    pstModDev->u8ThreadPriority = pstModuleInfo->u8ThreadPriority;
    pstModDev->u16CpuMaskAffinity = pstModuleInfo->u16CpuMaskAffinity;
    pstModDev->astModuleDevOps = pstModuleInfo->astModuleDevOps;
    pstModDev->u32MagicNumber = __MI_SYS_MAGIC_NUM__;
    pstModDev->pstDevPasses = NULL;
    pstModDev->stDevRamInfo.eRam = E_MI_SYS_NEND_DRAM;
    pstModDev->stDevRamInfo.phyRamAddr = INVALID_PHY_ADDR;
    pstModDev->stDevRamInfo.stUsePreDevRaminfo.phyRamAddr = INVALID_PHY_ADDR;
    _MI_SYS_IMPL_SuitHeapBaseAddrForDevice(pstModuleInfo->u64DevAddrRange, &pstModDev->phyDevBaseAddr);
    CamOsAtomicSet(&pstModDev->s32DevUsdCurrentBufSize, 0);
    CamOsAtomicSet(&pstModDev->s32DevUsdPeakBufSize, 0);
    if (pstModDev->u8DevPassNum)
    {
        pstDevPasses = CamOsMemAlloc(sizeof(MI_SYS_DevPass_t) * pstModDev->u8DevPassNum);
        if (!pstDevPasses)
        {
            DBG_EXIT_ERR(5332, "CamOsMemAlloc pstDevPasses Failed\n");
            goto fail;
        }
        pstModDev->pstDevPasses = pstDevPasses;
        for (s32InitPassCnt = 0; s32InitPassCnt < pstModDev->u8DevPassNum; s32InitPassCnt++)
        {
            if (_MI_SYS_IMPL_InitDevPass(&pstModDev->pstDevPasses[s32InitPassCnt], pstModDev, &pstModuleInfo->astDevPassOps[s32InitPassCnt]))
                goto fail;
        }
    }
    CamOsTsemInit(&pstModDev->stDevRamInfo.stDevRamSemlock, 1);
    pstModDev->pUsrData = pUsrData;
    for (s32InitChnCnt = 0; s32InitChnCnt < pstModDev->u16DevChnNum; s32InitChnCnt++)
    {
        pstModDev->astDevChn[s32InitChnCnt].u16ChannelId = s32InitChnCnt;
        if (_MI_SYS_IMPL_InitChannel(&pstModDev->astDevChn[s32InitChnCnt], pstModDev, pstModuleInfo))
            goto fail;
    }
    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[pstModDev->eModuleId]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[pstModDev->eModuleId])
    {
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
        if (pstDevChnPriMMAHeap->u8DevId == pstModDev->u8DevId && pstDevChnPriMMAHeap->ePrivatePoolType == E_MI_SYS_PER_DEV_PRIVATE_RING_POOL
            && pstDevChnPriMMAHeap->pstCustAlloc)
        {
            ((MI_SYS_Ringbuf_Heap_t *)MI_SYS_Adaptor_AllocatorGetPrivateData(pstDevChnPriMMAHeap->pstCustAlloc))->bUseRingHeapStride =
                pstModDev->bUseRingHeapStride;
            pstModDev->pstHWRingBufCusBufAllocator = pstDevChnPriMMAHeap->pstCustAlloc;
            break;
        }
    }
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[pstModDev->eModuleId]);
    MI_SYS_Proc_DevCommonReg(pstModDev, pstModuleParam, proc_dir_entry);
    CamOsRwsemDownWrite(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_ADD_TAIL(&pstModDev->listModDev, &g_stMiSysModRefDbgParam.g_miSysGlobalDevList);
    CamOsRwsemUpWrite(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    _MI_SYS_CreateDevPassThread(pstModDev);
    DBG_EXIT_OK(5387, "");
    return pstModDev;

fail:
    for (i = 0; i < s32InitChnCnt; i++)
        _MI_SYS_IMPL_DeinitChannel(&pstModDev->astDevChn[i]);
    for (i = 0; i < s32InitPassCnt; i++)
        _MI_SYS_IMPL_DeInitDevPass(&pstModDev->pstDevPasses[i], pstModDev);
    if (pstModDev->pstDevPasses)
        CamOsMemRelease(pstModDev->pstDevPasses);
    CamOsMemRelease(pstModDev);
    return NULL;
}

MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDevRel(mi_sys_ModuleDevInfoRel_t *pstModDevInfo, void *pUsrData, void *pstModuleParam, CamProcEntry_t *proc_dir_entry)
{
    MI_SYS_ModDev_t *pstModDev;

    DBG_ENTER(5422, "");
    MI_SYS_BUG_ON(5424, !pstModDevInfo);
    if (_MI_SYS_IMPL_GetModDevInfoById(pstModDevInfo->eModuleId, pstModDevInfo->u8DevId))
    {
        DBG_EXIT_OK(5428, "");
        return NULL;
    }
    DBG_INFO(5434, "eModuleId:%d, u8DevId:%d, size:%d\n", pstModDevInfo->eModuleId, pstModDevInfo->u8DevId,
             sizeof(MI_SYS_ModDev_t) + sizeof(MI_SYS_DevChn_t));
    pstModDev = CamOsMemAlloc(sizeof(MI_SYS_ModDev_t) + sizeof(MI_SYS_DevChn_t));
    if (!pstModDev)
    {
        DBG_EXIT_ERR(5440, "CamOsMemAlloc pstModDev Faild\n");
        return NULL;
    }
    pstModDev->u32MagicNumber = __MI_SYS_MAGIC_NUM__;
    pstModDev->eModuleId = pstModDevInfo->eModuleId;
    pstModDev->u8DevId = pstModDevInfo->u8DevId;
    pstModDev->stDevRamInfo.eRam = E_MI_SYS_NEND_DRAM;
    pstModDev->stDevRamInfo.phyRamAddr = INVALID_PHY_ADDR;
    pstModDev->stDevRamInfo.stUsePreDevRaminfo.phyRamAddr = INVALID_PHY_ADDR;
    _MI_SYS_IMPL_SuitHeapBaseAddrForDevice(pstModDevInfo->u64DevAddrRange, &pstModDev->phyDevBaseAddr);
    CamOsAtomicSet(&pstModDev->s32DevUsdCurrentBufSize, 0);
    CamOsAtomicSet(&pstModDev->s32DevUsdPeakBufSize, 0);
    pstModDev->pUsrData = pUsrData;
    MI_SYS_Proc_DevCommonReg(pstModDev, pstModuleParam, proc_dir_entry);
    CamOsRwsemDownWrite(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_ADD_TAIL(&pstModDev->listModDev, &g_stMiSysModRefDbgParam.g_miSysGlobalDevList);
    CamOsRwsemUpWrite(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    DBG_EXIT_OK(5466, "");
    return pstModDev;
}

MI_S32 MI_SYS_IMPL_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle)
{
    MI_U32 i;
    struct CamOsListHead_t *pos;
    int find = 0;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5478, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    DBG_KMSG(5480, "eModuleId:%d, u8DevPassNum:%d u16DevChnNum:%d, u8DevId:%d, u8InputPortNum:%d, u8OutputPortNum:%d\n", pstModDev->eModuleId,
             pstModDev->u8DevPassNum, pstModDev->u16DevChnNum, pstModDev->u8DevId, pstModDev->u8DevInputPortNum, pstModDev->u8DevOutputPortNum);
    CamOsRwsemDownWrite(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.g_miSysGlobalDevList)
    {
        if (pos == &pstModDev->listModDev)
        {
            find = 1;
            break;
        }
    }
    MI_SYS_BUG_ON(5493, !find);
    CamOsRwsemUpWrite(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    MI_SYS_Proc_DevCommonUnReg(pstModDev);
    _MI_SYS_IMPL_UnBindAllDevPasses(pstModDev);
    _MI_SYS_DestroyDevPassThread(pstModDev);
    CamOsRwsemDownWrite(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_DEL(&pstModDev->listModDev);
    CamOsRwsemUpWrite(&g_stMiSysModRefDbgParam.g_miSysGlobalDevListRwSemlock);
    MI_SYS_IMPL_FreeUsrProcessBufByModule(pstModDev);
    MI_SYS_Pass_ExchangeBufInfo(E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE, (MI_VIRT)pstModDev, 0);
    for (i = 0; i < pstModDev->u8DevPassNum; i++)
    {
        CamOsRwsemDownWrite(&g_miSysDevPassIdrRWLock);
        CamOsIdrRemove(&g_miSysDevPassIdr, pstModDev->pstDevPasses[i].s32DevPassIdr);
        CamOsRwsemUpWrite(&g_miSysDevPassIdrRWLock);
    }
    for (i = 0; i < pstModDev->u16DevChnNum; i++)
        _MI_SYS_IMPL_DeinitChannel(&pstModDev->astDevChn[i]);
    for (i = 0; i < pstModDev->u8DevPassNum; i++)
        _MI_SYS_IMPL_DeInitDevPass(&pstModDev->pstDevPasses[i], pstModDev);
    if (pstModDev->pstDevPasses)
        CamOsMemRelease(pstModDev->pstDevPasses);
    DBG_KMSG(5530, "end\n");
    MI_SYS_Sram_FreeBuf(pstModDev, TRUE);
    MI_SYS_Pass_ExchangeBufInfo(E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE, (MI_VIRT)pstModDev, 0);
    CamOsTsemDeinit(&pstModDev->stDevRamInfo.stDevRamSemlock);
    CamOsMemRelease(pstModDev);
    return MI_SUCCESS;
}

MI_BOOL MI_SYS_Mprotect_IsEnableMiuProtect(void)
{
    return gstMiSysModParam.g_bEnableMiuProtect;
}

void MI_SYS_IMPL_FlushInputPortTasks(MI_SYS_InputPort_t *pstNextInputPort, const char *caller)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_S64 s64BegTime = mi_sys_get_boot_time_in_ns();
    MI_S64 s64ResetTime = s64BegTime;
    MI_S64 s64CurTime;

    MI_SYS_BUG_ON(5550, !pstNextInputPort || pstNextInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstChnPass = pstNextInputPort->pstChnPass;
    MI_SYS_BUG_ON(5553, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevPass = pstChnPass->pstDevPass;
    MI_SYS_BUG_ON(5556, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5557, pstDevPass != pstNextInputPort->pstDevPass);
    MI_SYS_InferGraph_EnsureInputPortFifoEmpty(pstDevPass, pstNextInputPort, FALSE);
    while (CamOsAtomicRead(&pstNextInputPort->usrInputPortBufQueueInjectBufCnt) + CamOsAtomicRead(&pstNextInputPort->usrInputPortBufQueuePipeInBufCnt))
    {
        CamOsMsSleep(10);
        s64CurTime = mi_sys_get_boot_time_in_ns();
        if (s64CurTime - s64BegTime > 1000000000LL)
        {
            DBG_ERR(5573,
                    "[waiting channnel taskdone not finished in one seconds[caller:%s].\nmodule id[%u] dev id[%u] pass id[%u] channel id[%d] port id[%u]! "
                    "workingTask[%u] rewindTask[%u], usrInputPortBufQueuePipeInBufCnt[%u], usrInputPortBufQueueInjectBufCnt[%u]\n",
                    caller, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstChnPass->pstDevPass->u8PassId,
                    pstChnPass->pstDevChn->u16ChannelId, pstNextInputPort->u8PortId, MI_SYS_Pass_GetWorkingInputTaskCnt(pstNextInputPort),
                    MI_SYS_Pass_GetLazzyRewindInputTaskCnt(pstNextInputPort), CamOsAtomicRead(&pstNextInputPort->usrInputPortBufQueuePipeInBufCnt),
                    CamOsAtomicRead(&pstNextInputPort->usrInputPortBufQueueInjectBufCnt));
            s64BegTime = s64CurTime;
        }
        if (s64CurTime - s64ResetTime > 5000000000LL)
        {
            if (pstDevPass->pstLastCmdQ)
                MI_SYS_Cmdq_ResetIsrNotify(pstDevPass->pstLastCmdQ->s32CmdqId, pstDevPass);
            s64ResetTime = s64CurTime;
        }
    }
}

MI_S32 MI_SYS_IMPL_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_OutputPort_t *pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);

    pstOutputPort->bPortEnable = TRUE;
    pstOutputPort->u32UsrGetFifoBufQueueAddCnt = 0;
    pstOutputPort->u32UsrGetFifoBufQueueDiscardCnt = 0;
    DBG_INFO(5601, "eModuleId:%d, u8DevId:%d, u16ChnId:%d, u8PassId:%d u8PortId:%d pstOutputPort[0x%px]\n", pstModDev->eModuleId, pstModDev->u8DevId, u16ChnId,
             u8PassId, u8PortId, pstOutputPort);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_S32 s32TimeOutMs)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 s32Ret = MI_SUCCESS;

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    if (!pstOutputPort->bPortEnable)
        return MI_SUCCESS;
    CamOsTsemDown(&pstOutputPort->stPortSateSemlock);
    pstOutputPort->bPortEnable = FALSE;
    CamOsTsemUp(&pstOutputPort->stPortSateSemlock);
    if (s32TimeOutMs)
    {
        if (s32TimeOutMs < 0)
            s32TimeOutMs = 100;
        CamOsConditionTimedWait(&pstOutputPort->stTcondWaitBufClear, !CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt), s32TimeOutMs);
        if (CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt))
        {
            DBG_WRN(5631, "eModuleId:%d, u8DevId:%d, u8PortId:%d, usrOutputPortBufQueuePipeInBufCnt %d \n", pstOutputPort->pstDevPass->pstModDev->eModuleId,
                    pstOutputPort->pstDevPass->pstModDev->u8DevId, pstOutputPort->u8PortId,
                    CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt));
            pstOutputPort->bPortEnable = TRUE;
            s32Ret = MI_ERR_SYS_BUSY;
        }
    }
    while ((pstBufRef = MI_SYS_Buf_RemoveFromQueueTail(&pstOutputPort->stUsrGetFifoBufQueue)) != NULL)
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    pstOutputPort->u32UsrGetFifoBufQueueAddCnt = 0;
    pstOutputPort->u32UsrGetFifoBufQueueDiscardCnt = 0;
    while ((pstBufRef = MI_SYS_Buf_RemoveFromQueueTail(&pstOutputPort->stDrvBkRefFifoQueue)) != NULL)
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    MI_SYS_Frc_ResetOutputPort(pstOutputPort);
    return s32Ret;
}

MI_S32 MI_SYS_IMPL_SetMaxEnqueueTasks(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_U16 u16ChannelId, MI_U32 u32MaxTasksNum)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_ChnPass_t *pstChnPass;

    MI_SYS_BUG_ON(5670, !pstModDev);
    MI_SYS_BUG_ON(5671, u8PassId >= MI_SYS_MAX_PASS_CNT);
    MI_SYS_BUG_ON(5672, u16ChannelId >= pstModDev->u16DevChnNum);
    pstChnPass = &pstModDev->astDevChn[u16ChannelId].astChnPass[u8PassId];
    pstChnPass->u8MaxEnqueueTasks = u32MaxTasksNum;
    CamOsPrintf("found module id[%u] dev id[%u] pass id[%u] channel id[%d] u8MaxEnqueueTasks[%u]\n", pstChnPass->pstDevPass->pstModDev->eModuleId,
                pstChnPass->pstDevPass->pstModDev->u8DevId, pstChnPass->pstDevPass->u8PassId, pstChnPass->pstDevChn->u16ChannelId, pstChnPass->u8MaxEnqueueTasks);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5696, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5697, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5698, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5699, u8PortId >= pstModDev->u8DevOutputPortNum);
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5702, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    _mi_sys_InitBufExtraConf(&pstOutputPort->stOutputBufExtraRequirements);
    _MI_SYS_IMPL_MergeBufExtraRequirement(&pstOutputPort->stOutputBufExtraRequirements, pstBufExtraConf);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5718, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5719, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5720, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5721, u8PortId >= pstModDev->u8DevOutputPortNum);
    MI_SYS_BUG_ON(5722, !pstBufExtraConf);
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5725, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    stBufExtraConf = pstOutputPort->stOutputBufExtraRequirements;
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON(5733, pstCurInputPort->pstBindPeerOutputPort != pstOutputPort);
        _MI_SYS_IMPL_MergeBufExtraRequirement(&stBufExtraConf, &pstCurInputPort->stInputBufExtraConf);
    }
    *pstBufExtraConf = stBufExtraConf;
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_BOOL bClear)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5748, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5749, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5750, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5751, u8PassId >= pstModDev->u8DevPassNum);
    MI_SYS_BUG_ON(5752, u8PortId >= pstModDev->u8DevOutputPortNum);
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5755, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    pstOutputPort->bClearWholeBuf = bClear;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5767, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5768, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5769, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5770, u8PassId >= pstModDev->u8DevPassNum);
    MI_SYS_BUG_ON(5771, u8PortId >= pstModDev->u8DevInputPortNum);
    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5774, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    _mi_sys_InitBufExtraConf(&pstInputPort->stInputBufExtraConf);
    _MI_SYS_IMPL_MergeBufExtraRequirement(&pstInputPort->stInputBufExtraConf, pstBufExtraConf);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf = {0};
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5789, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5790, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5791, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5792, u8PassId >= pstModDev->u8DevPassNum);
    MI_SYS_BUG_ON(5793, u8PortId >= pstModDev->u8DevInputPortNum);
    MI_SYS_BUG_ON(5794, !pstBufExtraConf);
    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5797, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstOutputPort = pstInputPort->pstBindPeerOutputPort;
    if (pstOutputPort)
    {
        MI_SYS_BUG_ON(5802, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
        stBufExtraConf = pstOutputPort->stOutputBufExtraRequirements;
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
        {
            MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

            MI_SYS_BUG_ON(5810, pstOutputPort != pstCurInputPort->pstBindPeerOutputPort);
            _MI_SYS_IMPL_MergeBufExtraRequirement(&stBufExtraConf, &pstCurInputPort->stInputBufExtraConf);
        }
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    }
    *pstBufExtraConf = stBufExtraConf;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_BOOL bClear)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5825, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5826, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5827, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5828, u8PassId >= pstModDev->u8DevPassNum);
    MI_SYS_BUG_ON(5829, u8PortId >= pstModDev->u8DevInputPortNum);
    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5832, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstInputPort->bClearWholeBuf = bClear;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_InputPort_t *pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);

    pstInputPort->bPortPrepared = TRUE;
    pstInputPort->bPortEnable = TRUE;
    DBG_INFO(5850, "eModuleId:%d, u8DevId:%d, u16ChnId:%d, u8PassId:%d u8PortId:%d pstInputPort[0x%px]\n", pstModDev->eModuleId, pstModDev->u8DevId, u16ChnId,
             u8PassId, u8PortId, pstInputPort);
    DBG_EXIT_OK(5852, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U64 u64SidebandMsg)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5862, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5863, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5864, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5865, u8PortId >= pstModDev->u8DevInputPortNum);
    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5868, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstInputPort->u64SidebandMsg = u64SidebandMsg;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetOutputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U64 *pu64SidebandMsg, MI_BOOL bClearSidebandMsg)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_U64 u64SidebandMsg = 0;
    MI_BOOL bSideBandMsgSetted = FALSE;
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5883, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5884, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5885, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5886, u8PortId >= pstModDev->u8DevOutputPortNum);
    MI_SYS_BUG_ON(5887, !pu64SidebandMsg);
    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5890, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON(5897, pstCurInputPort->pstBindPeerOutputPort != pstOutputPort);
        if (pstCurInputPort->u64SidebandMsg)
        {
            if (bSideBandMsgSetted && u64SidebandMsg != pstCurInputPort->u64SidebandMsg)
            {
                DBG_WRN(5905, "pstCurInputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d\n", pstCurInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                        pstCurInputPort->pstChnPass->pstDevChn->pstModDev->u8DevId, pstCurInputPort->pstChnPass->u8PassId,
                        pstCurInputPort->pstChnPass->pstDevChn->u16ChannelId, pstCurInputPort->u8PortId);
                DBG_WRN(5910, "pstOutputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d\n", pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                        pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId, pstOutputPort->pstChnPass->u8PassId,
                        pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId);
                u64SidebandMsg = 0;
                DBG_WRN(5914, "The side msgs from input ports  are different, we will ingore it instead(%llx %llx).\n", u64SidebandMsg,
                        pstCurInputPort->u64SidebandMsg);
            }
            else
            {
                u64SidebandMsg = pstCurInputPort->u64SidebandMsg;
            }
            if (bClearSidebandMsg)
                pstCurInputPort->u64SidebandMsg = 0;
            bSideBandMsgSetted = TRUE;
        }
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    *pu64SidebandMsg = u64SidebandMsg;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_S32 s32TimeOutMs)
{
    MI_SYS_Buf_Ref_t *pstBufRef, *pstBufTmp;
    MI_SYS_InputPort_t *pstInputPort;

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    if (!pstInputPort->bPortPrepared && !pstInputPort->bPortEnable)
        return MI_SUCCESS;
    CamOsTsemDown(&pstInputPort->stPortSateSemlock);
    pstInputPort->bPortPrepared = FALSE;
    CamOsTsemUp(&pstInputPort->stPortSateSemlock);
    if (s32TimeOutMs)
    {
        MI_S32 s32WaitMs = 0;

        if (s32TimeOutMs < 0)
            s32TimeOutMs = 100;
        while (1)
        {
            MI_SYS_BindType_e eBindType = pstInputPort->eBindType;
            MI_SYS_OutputPort_t *pstOutputPort = _MI_SYS_IMPL_GetInputportPeer(pstInputPort);
            MI_S32 s32PipeBufCnt;

            if (eBindType != E_MI_SYS_BIND_TYPE_HW_RING || !pstOutputPort)
                break;
            CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
            s32PipeBufCnt = CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt);
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
            if (!s32PipeBufCnt)
                break;
            CamOsMsSleep(10);
            s32WaitMs += 10;
            if (s32WaitMs > s32TimeOutMs)
            {
                DBG_ERR(5990, "eModuleId:%d, u8DevId:%d, u8PortId:%d, wait hw_ring bind peer output port timeout, usrOutputPortBufQueuePipeBufCnt %d\n",
                        pstInputPort->pstDevPass->pstModDev->eModuleId, pstInputPort->pstDevPass->pstModDev->u8DevId, pstInputPort->u8PortId, s32PipeBufCnt);
                break;
            }
        }
    }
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
    while ((pstBufRef = MI_SYS_Buf_RemoveFromQueueTail(&pstInputPort->stDrvBkRefFifoQueue)) != NULL)
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    MI_SYS_Frc_ResetInputPort(pstInputPort);
    if (s32TimeOutMs)
    {
        CamOsConditionTimedWait(&pstInputPort->stTcondWaitBufClear,
                                CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt) + CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt) == 0,
                                s32TimeOutMs);
        if (CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt) + CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt))
        {
            DBG_WRN(6034, "eModuleId:%d, u8DevId:%d, u8PortId:%d, usrInputPortBufQueueInjectBufCnt %d, usrInputPortBufQueuePipeInBufCnt %d\n",
                    pstInputPort->pstDevPass->pstModDev->eModuleId, pstInputPort->pstDevPass->pstModDev->u8DevId, pstInputPort->u8PortId,
                    CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt), CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt));
            CamOsTsemDown(&pstInputPort->stPortSateSemlock);
            pstInputPort->bPortEnable = TRUE;
            CamOsTsemUp(&pstInputPort->stPortSateSemlock);
            return MI_ERR_SYS_BUSY;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId)
{
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    if (!miSysDrvHandle)
    {
        DBG_ERR(6054, "miSysDrvHandle:%px\n", miSysDrvHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDevChn = _MI_SYS_IMPL_GetChannelByIdInfo(miSysDrvHandle, u16ChnId);
    MI_SYS_BUG_ON(6060, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(6061, !pstModDev->u8DevPassNum);
    MI_SYS_BUG_ON(6063, MI_SYS_IMPL_BindAndEnableAllInnerPasses(pstModDev, u16ChnId));
    if (MI_DEVICE_IsMmExist())
        pstDevChn->s32Pid = MI_DEVICE_GetTgid();
    pstDevChn->u32VirtRunCount = 0;
    pstDevChn->bChnEnable = TRUE;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId)
{
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    if (!miSysDrvHandle)
    {
        DBG_ERR(6083, "miSysDrvHandle:%px\n", miSysDrvHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDevChn = _MI_SYS_IMPL_GetChannelByIdInfo(miSysDrvHandle, u16ChnId);
    MI_SYS_BUG_ON(6089, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(6090, !pstModDev->u8DevPassNum);
    if (!pstDevChn->bChnEnable)
        return MI_SUCCESS;
    pstDevChn->bChnEnable = FALSE;
    pstDevChn->u32VirtRunCount = 2;
    MI_SYS_IMPL_UnBindAndDisableAllInnerPasses(pstModDev, u16ChnId);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8InputportId, mi_sys_Allocator_t *pstUserAllocator)
{
    MI_SYS_InputPort_t *pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8InputportId);

    if (pstUserAllocator)
        pstUserAllocator->ops->OnRef(pstUserAllocator);
    if (pstInputPort->pstCusBufAllocator)
        pstInputPort->pstCusBufAllocator->ops->OnUnref(pstInputPort->pstCusBufAllocator);
    pstInputPort->pstCusBufAllocator = pstUserAllocator;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetPeerOutputPortCusAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8InputportId, mi_sys_Allocator_t *pstUserAllocator)
{
    MI_SYS_InputPort_t *pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8InputportId);
    MI_SYS_OutputPort_t *pstOutputPort = pstInputPort->pstBindPeerOutputPort;

    if (pstOutputPort)
    {
        MI_SYS_BUG_ON(6140, CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
        MI_SYS_BUG_ON(6142, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        _MI_SYS_IMPL_CheckInputOutputBindCoherence(pstInputPort, pstOutputPort);
        if (pstUserAllocator)
            pstUserAllocator->ops->OnRef(pstUserAllocator);
        CamOsTsemDown(&pstOutputPort->stCusBufAllocatorSemlock);
        if (pstOutputPort->pstCusBufAllocator)
            pstOutputPort->pstCusBufAllocator->ops->OnUnref(pstOutputPort->pstCusBufAllocator);
        pstOutputPort->pstCusBufAllocator = pstUserAllocator;
        CamOsTsemUp(&pstOutputPort->stCusBufAllocatorSemlock);
        return MI_SUCCESS;
    }
    MI_SYS_BUG_ON(6162, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_S32 MI_SYS_IMPL_ReadUuid(MI_U64 *u64Uuid)
{
    int ret = msys_read_uuid(u64Uuid);

    if (ret)
    {
        DBG_ERR(6173, "Fail!");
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

static void _MI_SYS_IMPL_ReleaseFd(MI_COMMON_PollFile_t *c)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON(6205, !c);
    pstOutputPort = c->private;
    if (pstOutputPort && pstOutputPort->pstPollFile)
        pstOutputPort->pstPollFile = NULL;
}

MI_S32 MI_SYS_IMPL_GetPollData(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate, MI_S32 s32Fd)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 s32Ret;

    MI_SYS_BUG_ON(6221, !pPrivate);
    MI_SYS_BUG_ON(6222, !pstChnPort);
    DBG_INFO(6224, "eModId:%d, u8DevId:%d, u16ChnId:%d, u8PortId:%d\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId, pstChnPort->u32PortId);
    pstOutputPort = MI_SYS_Mma_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    s32Ret = MI_COMMON_GetPoll(&pstOutputPort->pstPollFile, _MI_SYS_IMPL_PollFdState, _MI_SYS_IMPL_ReleaseFd, pstOutputPort, s32Fd);
    if (!s32Ret)
        *pPrivate = pstOutputPort->pstPollFile;
    DBG_INFO(6236, "pstPollFile:%px\n", pstOutputPort->pstPollFile);
    return s32Ret;
}

MI_S32 MI_SYS_IMPL_GetModuleMMaHeapName(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize)
{
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;
    struct CamOsListHead_t *pos, *q;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(6251, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);
    MI_SYS_BUG_ON(6252, !pu8MmaHeapName);
    CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(6257, !u32MmaHeapNameSize);
        MI_SYS_BUG_ON(6258, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        MI_SYS_BUG_ON(6259, CAM_OS_LIST_EMPTY(&pstMmaAllocator->list));
        if (pstModDev->eModuleId == E_MI_MODULE_ID_VDEC || pstModDev->eModuleId == E_MI_MODULE_ID_VENC)
        {
            if (!CamOsStrncmp(pstMmaAllocator->heap_name, "mma_heap_codec", CamOsStrlen("mma_heap_codec")))
            {
                CamOsStrncpy(pu8MmaHeapName, pstMmaAllocator->heap_name, u32MmaHeapNameSize);
                CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
                return MI_SUCCESS;
            }
        }
        else if (pstModDev->eModuleId == E_MI_MODULE_ID_IPU)
        {
            if (!CamOsStrncmp(pstMmaAllocator->heap_name, "mma_heap_ipu", CamOsStrlen("mma_heap_ipu")))
            {
                CamOsStrncpy(pu8MmaHeapName, pstMmaAllocator->heap_name, u32MmaHeapNameSize);
                CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
                return MI_SUCCESS;
            }
        }
        else if (pstModDev->eModuleId == E_MI_MODULE_ID_DSP)
        {
            if (!CamOsStrncmp(pstMmaAllocator->heap_name, "mma_heap_dsp", CamOsStrlen("mma_heap_dsp")))
            {
                CamOsStrncpy(pu8MmaHeapName, pstMmaAllocator->heap_name, u32MmaHeapNameSize);
                CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
                return MI_SUCCESS;
            }
        }
        else
        {
            CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
            return MI_ERR_SYS_NOT_SUPPORT;
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    return MI_SYS_Mma_AllocSubHeap(pstModDev, pu8MmaHeapName, u32MmaHeapNameSize, u32MmaSize);
}

MI_S32 MI_SYS_IMPL_GetDeviceBaseAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY *pphyAddr)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(6301, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);
    MI_SYS_BUG_ON(6302, !pphyAddr);
    *pphyAddr = pstModDev->phyDevBaseAddr;
    if (!pstModDev->phyDevBaseAddr)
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
        if (!CamOsStrncmp(mmap_reserved_config[i].name, pMMAPReserverAreaName, CamOsStrlen(pMMAPReserverAreaName)))
        {
            if (mmap_reserved_config[i].reserved_start)
            {
                MI_SYS_FreeReservedArea(mmap_reserved_config[i].reserved_start, mmap_reserved_config[i].reserved_start + mmap_reserved_config[i].size, 256,
                                        pMMAPReserverAreaName);
                mmap_reserved_config[i].reserved_start = 0;
            }
            return MI_SUCCESS;
        }
    }
    return MI_ERR_SYS_UNEXIST;
}

MI_S32 MI_SYS_IMPL_GetPeerInputPortsBufExtConf(mi_sys_BindChnPort_t *pstChnPort, MI_SYS_FrameBufExtraConfig_t *pstRetConf)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_InputPort_t *pstInputPort;
    struct CamOsListHead_t *pos;

    if (!pstChnPort || !pstRetConf)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    pstModDev = _MI_SYS_IMPL_GetModDevInfoById(pstChnPort->eModId, pstChnPort->u8DevId);
    if (!pstModDev)
        return MI_ERR_SYS_FAILED;
    pstOutputPort = &pstModDev->astDevChn[pstChnPort->u16ChnId].astChnPass[pstChnPort->u8PassId].pstOutputPorts[pstChnPort->u8PortId];
    if (!pstOutputPort || CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
        return MI_ERR_SYS_FAILED;
    *pstRetConf = pstOutputPort->stOutputBufExtraRequirements;
    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        pstInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);
        MI_SYS_BUG_ON(6368, !pstInputPort);
        MI_SYS_BUG_ON(6369, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        _MI_SYS_IMPL_MergeBufExtraRequirement(pstRetConf, &pstInputPort->stInputBufExtraConf);
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EarlyInitConfig(MI_BOOL bInit)
{
    return MI_SUCCESS;
}
