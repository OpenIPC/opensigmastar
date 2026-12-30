#include "cam_os_wrapper.h"
#include "mi_sys_internal.h"
#include "mi_sys_impl.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_inferGraph.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_print.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "mi_sys_ringbuf_cust_heap.h"
#include "mi_sys_mprotect.h"
#include "hal_cmdq_reg.h"
#include "hal_cmdq_misc.h"
#include "mi_sys_proc.h"
#include "mi_sys_common_param.h"
#include "mi_sys_mma.h"
#include "mi_sys_pass.h"
#include "mi_sys_adaptor_heap.h"
#include "mi_sys_timer.h"
#include "mi_sys_vma.h"
#include "mi_common_internal.h"
#include "cam_fs_wrapper.h"
#include <linux/string.h>
#include "ms_platform.h"
#include "drv_miu.h"
#include "mi_device.h"
#include "mi_sys_pm.h"
#include "mi_sys_init.h"
#include "ms_msys.h"
#include "mi_sys_pass.h"
#include "mi_sys_ringpool.h"
#include "mi_sys_local.h"
#include "sys_macros.h"

#define MI_SYS_MAX_CHN_CNT             72
#define MI_SYS_HANDLE_FLAG_USER_MAPPED 0x8
#define MI_SYS_INVALID_BUF_HANDLE      ((MI_SYS_BUF_HANDLE)-1)
#define MI_SYS_VERSION_STRING          "Sgs Module version: OpenIPC ifliegen"
#define MI_SYS_HANDLE_FLAG_REMOVED     0x40

#define MI_SYS_MAX_PASS_CNT            4
#define INVALID_PHY_ADDR               0xFFFFFFFFUL
#define __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ 0x484d4d41
#define MI_SYS_ALIGN_CACHELINE(size) \
    (((size) - 1 + CamOsGetCacheLineSize()) / CamOsGetCacheLineSize() * CamOsGetCacheLineSize())

extern int                        g_kprotectEnabled;
extern CamOsMemCache_t            gp_miSysMmaAllocationCachep;
extern CamOsMemCache_t            gp_miSysChunkCachep;
extern CamOsMemCache_t            gp_miSysCustAllocationCachep;
extern CamOsMemCache_t            gp_miSysRingpoolRecordCachep;
extern struct CamOsListHead_t     g_mmaHeapList;
extern CamOsTsem_t                gp_miSysUserMapHashSemphore;
extern CamOsMutex_t               gp_miSysMmaHeapPhyHashMutexLock;
extern CamOsTsem_t                g_miSysGlobalSramInfo;
extern CamOsTsem_t                gp_miHwTimerTsem;
extern CamOsSpinlock_t            gp_miHwTimerSpinlock;
extern struct CamOsListHead_t     g_miSysDirectBufInfoList;
extern mi_sys_Allocator_t *       gp_miSysPstDirectBufAllocator;
extern struct MMA_BootArgs_Config mma_config[MAX_MMA_AREAS];
extern int                        sgs_driver_boot_mma_buffer_num;
extern struct MMA_BootArgs_Config mmap_reserved_config[MAX_MMA_AREAS];
extern int                        sgs_driver_boot_mmap_reserved_buffer_num;

void *MI_SYS_PASS_InternalMainWorkerThread(void *pstDevParam);
void *MI_SYS_PASS_InternalAsyncOutputWorkerThread(void *pstDevParam);
extern MI_SYS_DRV_HANDLE gp_hSysDrv;
char *parese_Cmdline(char *str);
MI_U32 MI_SYS_FreeReservedArea(ss_phys_addr_t start, ss_phys_addr_t end, int poison, const char *s);

struct CamOsListHead_t g_miSysModulePriMmaHeapDevList[E_MI_MODULE_ID_MAX];
CamOsRwsem_t           gp_miSysDevPassIdrRWLock;
CamOsMutex_t           gp_miSysModulePriMmaHeapDevListMute[E_MI_MODULE_ID_MAX];
int                    g_sysInitCount;
static CamOsTsem_t     gp_miSysGlobalSysInit;
static MI_U64          g_ptsBaseMonoUs;
static MI_U64          g_ptsBase;
CamOsMemCache_t        gp_miSysOutputtaskinfoCachep;
CamOsMemCache_t        gp_miSysBufAllocationCachep;
CamOsMemCache_t        gp_miSysBufrefCachep;
struct CamOsListHead_t g_miSysUserGetbufInfoList;
CamOsMutex_t           gp_miSysUserGetbufInfoListMute;
CamOsIdr_t             gp_miSysBufHandleIdr;
CamOsMutex_t           gp_miSysBufHandleIdrMutex;
CamOsIdr_t             gp_miSysDevPassIdr;
static unsigned short  g_miuProtectSetValue[16];
struct CamOsListHead_t g_miSysModuleOutputPriMmaHeapDevList[E_MI_MODULE_ID_MAX];
CamOsMutex_t           gp_miSysModuleOutputPriMmaHeapDevListMute[E_MI_MODULE_ID_MAX];
CamOsMemCache_t        gp_miSysInputtaskinfoCachep;
/*P*/
MI_BOOL MI_SYS_IMPL_IsInternalBusExchgmode(MI_SYS_BindType_e eBindType);
MI_BOOL MI_SYS_IMPL_IsLowLatencyKickOff(MI_SYS_BindType_e eBindType);
static MI_SYS_IMPL_DevChn_t *_MI_SYS_IMPL_GetChannelByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId);
static char *_MI_SYS_IMPL_Strndup(MI_U8 *pu8MMAHeapName, MI_U32 u32MaxLen);
static MI_SYS_BindType_e _MI_SYS_IMPL_FilterBindTypePossibilityMaskNoLock(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort, MI_SYS_BindType_e eBindTypeMask, MI_U16 u16SupportedParalleBindMode);
static void MI_SYS_PASS_FlushNReleaseBuf(MI_SYS_BUF_Ref_t *pstBufRef);
static MI_S32 _MI_SYS_PASS_InputPortFinishBuf(MI_SYS_BUF_Ref_t *pstBufRef);
static MI_S32 _MI_SYS_IMPL_CopyBufinfoFromUsr(MI_SYS_BufInfo_t *pstInternalBufInfo, MI_SYS_BufInfo_t *pstUsrBufInfo);
static MI_S32 _MI_SYS_IMPL_UnBindAllChnPasses(MI_SYS_IMPL_ModDev_t *pstModDev, MI_U16 u16ChnId);
static MI_S32 _MI_SYS_IMPL_UnBindAllDevPasses(MI_SYS_IMPL_ModDev_t *pstModDev);
MI_S32 MI_SYS_IMPL_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo);
MI_S32 MI_SYS_IMPL_GetChnBufInfo2(MI_ModuleId_e eModuleId, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo);
MI_S32 MI_SYS_IMPL_ChnGetBufHandleType(MI_SYS_BUF_HANDLE BufHandle, MI_S32 s32Pid, MI_SYS_IMPL_IdrBufType_e *pBufType);
MI_S32 MI_SYS_IMPL_ChnDupBufHandle(MI_SYS_BUF_HANDLE srcBufHandle, MI_SYS_BUF_HANDLE *pDupTargetBufHandle);
static void _MI_SYS_IMPL_UserPutInputPortBufRefCB(MI_SYS_BUF_Ref_t *pstBufRef, void *pCBData);
static void _MI_SYS_IMPL_OutputUsrBufOnBufRefRelFunc(MI_SYS_BUF_Ref_t *pstBufRef, void *pCBData);
MI_S32 MI_SYS_IMPL_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void **ppBufHandle, MI_BOOL bCache, MI_BOOL bFlushCache);
MI_S32 MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache);
static MI_S32 _MI_SYS_IMPL_CheckInputOutputBindCoherence(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort);
static void _MI_SYS_IMPL_InitBufExtraConf(MI_SYS_FrameBufExtraConfig_t *pstFrameBufExtConf);
static void _MI_SYS_IMPL_SetPortBufName(MI_SYS_IMPL_DevChn_t *pstDevChn, void *pstPort, MI_U8 type);
static void _MI_SYS_IMPL_InitUserPort(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort);
static MI_S32 _MI_SYS_IMPL_DeInitUserPort(MI_SYS_IMPL_InputPort_t *pstInputPort);
static void _MI_SYS_IMPL_InitInputPort(MI_SYS_IMPL_ChnPass_t *pstChnPass, MI_U8 u8PortIndex, MI_SYS_IMPL_InputPort_t *pstInputPort);
static void _MI_SYS_IMPL_FlushUsrLockedBufsByPort(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_IMPL_IdrBufType_e eBufHandleType);
static MI_S32 _MI_SYS_IMPL_DeInitInputPort(MI_SYS_IMPL_InputPort_t *pstInputPort);
static MI_S32 _MI_SYS_IMPL_DeInitOutputPort(struct MI_SYS_IMPL_OutputPort_s *pstOutputPort);
static MI_S32 _MI_SYS_IMPL_BindChannelPort(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort, MI_SYS_IMPL_BindParam_t *pstBindParam, MI_BOOL bInternalBind);
void MI_SYS_IMPL_FlushRealTimeOutputBuf(MI_SYS_IMPL_OutputPort_t *pstOutputPort, const char *caller);
static MI_S32 _MI_SYS_IMPL_UnBindChannelPort(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort);
static void _MI_SYS_IMPL_InitOutputPort(MI_SYS_IMPL_ChnPass_t *pstChnPass, MI_U8 u8PortIndex, MI_SYS_IMPL_OutputPort_t *pstOutputPort);
static MI_S32 _MI_SYS_IMPL_InitChnPass(MI_SYS_IMPL_DevChn_t *pstDevChn, MI_U8 u8PassId, mi_sys_ModuleDevInfo_t *pstModuleInfo);
static void _MI_SYS_IMPL_DeInitChnPass(MI_SYS_IMPL_ChnPass_t *pstChnPass, MI_SYS_IMPL_DevChn_t *pstDevChn);
static MI_S32 _MI_SYS_IMPL_CreateThread(CamOsThread *pstTaskHandle, void *(*pfnStartRoutine)(void *), void *pArg, char *szName);
static MI_S32 _MI_SYS_IMPL_CreateDevPassThread(MI_SYS_IMPL_ModDev_t *pstModDev);
static void _MI_SYS_IMPL_DestroyThread(CamOsThread *pstTaskHandle);
static MI_S32 _MI_SYS_IMPL_DestroyDevPassThread(MI_SYS_IMPL_ModDev_t *pstModDev);
static MI_S32 _MI_SYS_IMPL_InitDevPass(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_SYS_IMPL_ModDev_t *pstModDev, mi_sys_DevPassOpsInfo_t *pstDevPassOps);
static MI_S32 _MI_SYS_IMPL_DeInitDevPass(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_SYS_IMPL_ModDev_t *pstModDev);
static void _MI_SYS_IMPL_DeinitChannel(MI_SYS_IMPL_DevChn_t *pstDevChn);
static MI_S32 _MI_SYS_IMPL_InitChannel(MI_SYS_IMPL_DevChn_t *pstDevChn, MI_SYS_IMPL_ModDev_t *pstModDev, mi_sys_ModuleDevInfo_t *pstModuleInfo);
static MI_SYS_IMPL_InputPort_t *_MI_SYS_IMPL_GetInputPortInfo(MI_SYS_ChnPort_t *pstChnPort);
MI_SYS_IMPL_OutputPort_t *MI_SYS_IMPL_GetOutputPortInfo(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bNeedDefaultPrint);
MI_SYS_IMPL_ModDev_t *MI_SYS_IMPL_GetModDevInfoById(MI_ModuleId_e eModId, MI_U8 u8DevId);
MI_SYS_IMPL_DevChn_t *MI_SYS_IMPL_GetDevChnInfo(MI_VIRTx2 v2BufInfo);
static MI_SYS_BUF_Ref_t *_MI_SYS_IMPL_UserGetOutputPortBuf(MI_SYS_IMPL_OutputPort_t *pstOutputPort);
static MI_S32 _MI_SYS_IMPL_MemCacheCreate(void);
static MI_S32 _MI_SYS_IMPL_MemCacheDestroy(void);
static MI_S32 _MI_SYS_IMPL_MmaHeapInit(void);
static MI_S32 _MI_SYS_IMPL_SuitHeapBaseAddrForDevice(MI_U64 u64AddrRange, MI_PHY *pphyBaseAddr);
static MI_S32 _MI_SYS_IMPL_MmaHeapExit(void);
static MI_SYS_BUF_Ref_t *_MI_SYS_IMPL_UserGetInputPortBuf(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_BufConf_t *pstBufConfig, MI_S32 s32TimeOutMs);
static void *_MI_SYS_IMPL_UserPictureWorkerThread(void *pData);
static MI_S32 _MI_SYS_IMPL_ParseMiuprotectFile(void);
static void _MI_SYS_IMPL_CheckLXMEMLen(void);
MI_S32 MI_SYS_IMPL_Init(void);
MI_S32 MI_SYS_IMPL_Exit(void);
MI_S32 MI_SYS_IMPL_CheckExitReady(void);
MI_S32 MI_SYS_IMPL_BindChnPortWithParam(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_IMPL_BindParam_t *pstBindParam);
MI_S32 MI_SYS_IMPL_UserSetChnOutPortBufExtConf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_SetChnOutputPortUserFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);
MI_S32 MI_SYS_IMPL_GetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);
MI_S32 MI_SYS_IMPL_SetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);
MI_S32 MI_SYS_IMPL_QueryDevChnPortState(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bIsInputPort, MI_SYS_ChnPortState_t *pstState);
MI_S32 MI_SYS_IMPL_BindAndEnableAllInnerPasses(MI_SYS_IMPL_ModDev_t *pstModDev, MI_U16 u16ChnId);
MI_S32 MI_SYS_IMPL_UnBindAndDisableAllInnerPasses(MI_SYS_IMPL_ModDev_t *pstModDev, MI_U32 u16ChnId);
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
MI_SYS_IMPL_OutputPort_t *MI_SYS_IMPL_GetInputportPeer(MI_SYS_IMPL_InputPort_t *pstInputPort);
MI_S32 MI_SYS_IMPL_GetBindbyDest(MI_SYS_ChnPort_t *pstChnInputPort, MI_SYS_ChnPort_t *stChnOutputPort, MI_SYS_BindType_e *peBindType);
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
MI_S32 MI_SYS_IMPL_FreeUsrProcessBufByModule(MI_SYS_IMPL_ModDev_t *pstModDev);
MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, void *pstModuleParam, CamProcEntry_t *proc_dir_entry);
MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDevRel(mi_sys_ModuleDevInfoRel_t *pstModDevInfo, void *pUsrData, void *pstModuleParam, CamProcEntry_t *proc_dir_entry);
MI_S32 MI_SYS_IMPL_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle);
MI_BOOL MI_SYS_IMPL_MprotectIsEnableMiuProtect(void);
void MI_SYS_IMPL_FlushInputPortTasks(MI_SYS_IMPL_InputPort_t *pstNextInputPort, const char *caller);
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
MI_S32 MI_SYS_IMPL_SetPeerOutputPortCusAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8InputportId, mi_sys_Allocator_t *pstUserAllocator);
MI_S32 MI_SYS_IMPL_ReadUuid(MI_U64 *u64Uuid);
static mi_sys_PollFlag_e _MI_SYS_IMPL_PollFdState(mi_sys_PollFile_t *c);
static void _MI_SYS_IMPL_ReleaseFd(mi_sys_PollFile_t *c);
MI_S32 MI_SYS_IMPL_GetPollData(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate, MI_S32 s32Fd);
MI_S32 MI_SYS_IMPL_GetModuleMMaHeapName(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize);
MI_S32 MI_SYS_IMPL_GetDeviceBaseAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY *pphyAddr);
MI_S32 MI_SYS_IMPL_FreeMMAPReservedArea(MI_U8 *pMMAPReserverAreaName);
MI_S32 MI_SYS_IMPL_GetPeerInputPortsBufExtConf(mi_sys_BindChnPort_t *pstChnPort, MI_SYS_FrameBufExtraConfig_t *pstRetConf);

MI_BOOL MI_SYS_IMPL_IsInternalBusExchgmode(MI_SYS_BindType_e eBindType)
{
    return eBindType == E_MI_SYS_BIND_TYPE_REALTIME;
}

MI_BOOL MI_SYS_IMPL_IsLowLatencyKickOff(MI_SYS_BindType_e eBindType)
{
    return eBindType != E_MI_SYS_BIND_TYPE_FRAME_BASE;
}

static MI_SYS_IMPL_DevChn_t *_MI_SYS_IMPL_GetChannelByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId)
{
    MI_SYS_IMPL_DevChn_t *pstDevChn;
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(174, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(175, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(176, u16ChnId >= pstModDev->u16DevChnNum);
    DBG_INFO(178, "u16ChnId:%d\n", u16ChnId);
    pstDevChn = &pstModDev->astDevChn[u16ChnId];
    MI_SYS_BUG_ON(180, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    return pstDevChn;
}

static char *_MI_SYS_IMPL_Strndup(MI_U8 *pu8MMAHeapName, MI_U32 u32MaxLen)
{
    MI_U32 len;
    char *duplicatedName;

    len = CamOsStrlen((char *)pu8MMAHeapName);
    if (len >= u32MaxLen)
        len = u32MaxLen;
    duplicatedName = CamOsMemAlloc(len + 1);
    if (!duplicatedName)
    {
        DBG_ERR(195, " fail\n");
        return NULL;
    }
    CamOsMemcpy(duplicatedName, pu8MMAHeapName, len);
    duplicatedName[len] = '\0';
    return duplicatedName;
}

static MI_SYS_BindType_e _MI_SYS_IMPL_FilterBindTypePossibilityMaskNoLock(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort, MI_SYS_BindType_e eBindTypeMask, MI_U16 u16SupportedParalleBindMode)
{
    struct CamOsListHead_t *pos;
    struct MI_SYS_IMPL_InputPort_s *pstCurTmpInputPort;
    struct MI_SYS_IMPL_OutputPort_s *pstCurTmpOutputPort;
    MI_U16 u16ChnId;
    MI_U8 u8PassId;

    u8PassId = pstOutputPort->pstChnPass->u8PassId;
    for (u16ChnId = 0; u16ChnId < pstOutputPort->pstDevPass->pstModDev->u16DevChnNum; u16ChnId++)
    {
        pstCurTmpOutputPort = &pstOutputPort->pstDevPass->pstModDev->astDevChn[u16ChnId].pastChnPass[u8PassId].pstOutputPorts[pstOutputPort->u8PortId];
        CAM_OS_LIST_FOR_EACH(pos, &pstCurTmpOutputPort->stBindPeerInputPortList)
        {
            pstCurTmpInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);
            if ((!(pstCurTmpInputPort->eBindType & eBindTypeMask)
                 && !((pstCurTmpInputPort->eBindType & u16SupportedParalleBindMode) && (eBindTypeMask & u16SupportedParalleBindMode)))
                || ((pstCurTmpInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || pstCurTmpInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                    && pstOutputPort == pstCurTmpOutputPort && pstOutputPort->pstDevPass->pstModDev->eModuleId != E_MI_MODULE_ID_HVP)
                || (eBindTypeMask == E_MI_SYS_BIND_TYPE_REALTIME && pstCurTmpInputPort->pstDevPass != pstInputPort->pstDevPass
                    && pstOutputPort->pstDevPass->pstModDev->eModuleId != E_MI_MODULE_ID_HVP
                    && pstOutputPort->pstDevPass->pstModDev->eModuleId != E_MI_MODULE_ID_VENC))
            {
                DBG_ERR(236, "Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d already binded BindType:%d\n",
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
        pstCurTmpInputPort = &pstInputPort->pstDevPass->pstModDev->astDevChn[u16ChnId].pastChnPass[u8PassId].pstInputPorts[pstInputPort->u8PortId];
        if (CAM_OS_LIST_EMPTY(&pstCurTmpInputPort->stBindRelationShipList))
            continue;
        if (pstInputPort == pstCurTmpInputPort)
            return 0;
        if ((pstCurTmpInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || (eBindTypeMask & E_MI_SYS_BIND_TYPE_REALTIME))
            && !(pstCurTmpInputPort->eBindType & eBindTypeMask)
            && !((pstCurTmpInputPort->eBindType & u16SupportedParalleBindMode) && (eBindTypeMask & u16SupportedParalleBindMode)))
        {
            DBG_ERR(269,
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

static void MI_SYS_PASS_FlushNReleaseBuf(MI_SYS_BUF_Ref_t *pstBufRef)
{
    int i;

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (pstBufRef->bufinfo.stRawData.p64VirAddr && pstBufRef->bufinfo.stRawData.u32ContentSize)
            MI_SYS_VMA_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stRawData.p64VirAddr,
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
                MI_SYS_VMA_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[0],
                                         MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize));
        }
    }
    else
    {
        if (pstBufRef->bufinfo.stFrameData.ePhylayoutType != REALTIME_FRAME_DATA && pstBufRef->bufinfo.stFrameData.p64VirAddr[0]
            && pstBufRef->bufinfo.stFrameData.u32BufSize)
            MI_SYS_VMA_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stFrameData.p64VirAddr[0],
                                     MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stFrameData.u32BufSize));
    }
    MI_SYS_BUF_ReleaseBufref(pstBufRef);
}

static MI_S32 _MI_SYS_PASS_InputPortFinishBuf(MI_SYS_BUF_Ref_t *pstBufRef)
{
    MI_SYS_IMPL_InputPort_t *pstInputPort = (MI_SYS_IMPL_InputPort_t *)pstBufRef->pCBData;

    MI_SYS_BUG_ON(494, !pstInputPort);
    MI_SYS_BUG_ON(495, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    DBG_INFO(496, "pstBufAllocation:%px\n", pstBufRef->pstBufAllocation);
    CamOsTsemDown(&pstInputPort->pstDevPass->pstInputWorkingQueueSemlock);
    CAM_OS_LIST_DEL(&pstBufRef->stListInPort);
    CAM_OS_LIST_DEL(&pstBufRef->stListInPass);
    CamOsTsemUp(&pstInputPort->pstDevPass->pstInputWorkingQueueSemlock);
    MI_SYS_PASS_FlushNReleaseBuf(pstBufRef);
    pstInputPort->u32FinishCnt++;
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
            if (pstUsrBufInfo->stFrameData.phyAddr[0] == pstInternalBufInfo->stFrameData.phyAddr[0]
                && pstUsrBufInfo->stFrameData.u32BufSize > pstInternalBufInfo->stFrameData.u32BufSize)
                return MI_ERR_SYS_ILLEGAL_PARAM;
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
            MI_SYS_BUG(347);
            break;
    }
    if (CamOsMemcmp(pstInternalBufInfo, pstUsrBufInfo, sizeof(MI_SYS_BufInfo_t)))
        return MI_ERR_SYS_ILLEGAL_PARAM;
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_UnBindAllChnPasses(MI_SYS_IMPL_ModDev_t *pstModDev, MI_U16 u16ChnId)
{
    MI_SYS_IMPL_DevChn_t *pstDevChn;
    MI_S16 s16PassId;
    MI_U8 u8PortId;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    struct CamOsListHead_t *pos, *n;

    MI_SYS_BUG_ON(619, u16ChnId >= pstModDev->u16DevChnNum);
    pstDevChn = &pstModDev->astDevChn[u16ChnId];
    MI_SYS_BUG_ON(374, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    for (s16PassId = pstModDev->u8DevPassNum - 1; s16PassId >= 0; s16PassId--)
    {
        pstChnPass = &pstDevChn->pastChnPass[s16PassId];
        MI_SYS_BUG_ON(379, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        for (u8PortId = 0; u8PortId < pstChnPass->u8InputPortNum; u8PortId++)
        {
            pstInputPort = &pstChnPass->pstInputPorts[u8PortId];
            MI_SYS_BUG_ON(384, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
            MI_SYS_BUG_ON(385, pstInputPort->pstChnPass != pstChnPass);
            pstOutputPort = pstInputPort->pstBindPeerOutputPort;
            if (pstOutputPort)
            {
                MI_SYS_BUG_ON(391, CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
                _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
                MI_SYS_BUG_ON(393, pstInputPort->pstBindPeerOutputPort);
                MI_SYS_BUG_ON(394, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
            }
        }
        for (u8PortId = 0; u8PortId < pstChnPass->u8OutputPortNum; u8PortId++)
        {
            pstOutputPort = &pstChnPass->pstOutputPorts[u8PortId];
            MI_SYS_BUG_ON(401, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
            MI_SYS_BUG_ON(402, pstOutputPort->pstChnPass->pstDevChn != pstDevChn);
            CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstOutputPort->stBindPeerInputPortList)
            {
                pstInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);
                MI_SYS_BUG_ON(407, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
                _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
                MI_SYS_BUG_ON(409, pstInputPort->pstBindPeerOutputPort);
                MI_SYS_BUG_ON(410, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_UnBindAllDevPasses(MI_SYS_IMPL_ModDev_t *pstModDev)
{
    int i;

    MI_SYS_BUG_ON(421, !pstModDev);
    MI_SYS_BUG_ON(422, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    for (i = 0; (MI_U16)i < pstModDev->u16DevChnNum; i++)
        _MI_SYS_IMPL_UnBindAllChnPasses(pstModDev, i);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo)
{
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;
    MI_SYS_IMPL_DevChn_t *pstDevChn;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    int portId;

    MI_SYS_BUG_ON(440, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(441, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(443, !pstChnBufInfo);
    MI_SYS_BUG_ON(444, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(445, !pstModDev->u8DevPassNum);
    MI_SYS_BUG_ON(446, u8PassId >= pstModDev->u8DevPassNum);
    pstDevChn = &pstModDev->astDevChn[u16ChnId];
    MI_SYS_BUG_ON(448, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    CamOsMemset(pstChnBufInfo, 0, sizeof(mi_sys_ChnBufInfo_t));
    pstChnPass = &pstDevChn->pastChnPass[u8PassId];
    MI_SYS_BUG_ON(453, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    for (portId = 0; portId < pstChnPass->u8InputPortNum; portId++)
    {
        pstInputPort = &pstChnPass->pstInputPorts[portId];
        pstChnBufInfo->au16InputPortBufPendingCnt[portId] = CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueuePipeInBufCnt) + CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueueInjectBufCnt);
        pstChnBufInfo->au16InputPortBufMaxCnt[portId] = pstInputPort->u32InputPortBufMaxCnt;
    }
    pstChnBufInfo->u8InputPortNum = pstChnPass->u8InputPortNum;
    for (portId = 0; portId < pstChnPass->u8OutputPortNum; portId++)
    {
        pstOutputPort = &pstChnPass->pstOutputPorts[portId];
        pstChnBufInfo->au16OutputPortBufInUsrFIFONum[portId] = pstOutputPort->u8UsrFifoCount;
        pstChnBufInfo->au16OutputPortBufUsrLockedNum[portId] = CamOsAtomicRead(&pstOutputPort->stAtomUsrLockedBufCnt);
        pstChnBufInfo->au16OutputPortBufHoldbySelf[portId] = CamOsAtomicRead(&pstOutputPort->stAtomUsrOutputPortBufQueuePipeBufCnt);
        pstChnBufInfo->au16OutputPortBufTotalInUsedNum[portId] = CamOsAtomicRead(&pstOutputPort->stAtomTotalOutputPortInUsedBuf);
    }
    pstChnBufInfo->u8OutputPortNum = pstChnPass->u8OutputPortNum;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnGetBufHandleType(MI_SYS_BUF_HANDLE BufHandle, MI_S32 s32Pid, MI_SYS_IMPL_IdrBufType_e *pBufType)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData;

    CamOsMutexLock(&gp_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&gp_miSysBufHandleIdr, BufHandle);
    CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
    if (!pstHandleData)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    if (pstHandleData->s32Pid != s32Pid)
        return MI_ERR_SYS_UNEXIST;
    *pBufType = pstHandleData->eBufType;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnGetBufHandleInfo(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData;

    if (!pstBufInfo)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    CamOsMutexLock(&gp_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&gp_miSysBufHandleIdr, BufHandle);
    if (!pstHandleData)
    {
        CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsMemcpy(pstBufInfo, &pstHandleData->pstBufRef->bufinfo, sizeof(MI_SYS_BufInfo_t));
    CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnDupBufHandle(MI_SYS_BUF_HANDLE srcBufHandle, MI_SYS_BUF_HANDLE *pDupTargetBufHandle)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData, *pstDupHandleData;
    MI_S32 ret;

    DBG_ENTER(527, "");
    CamOsMutexLock(&gp_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&gp_miSysBufHandleIdr, srcBufHandle);
    if (!pstHandleData)
    {
        CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
        DBG_EXIT_ERR(534, "BufHandle error %llu\n", srcBufHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT && pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
    {
        CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
        DBG_EXIT_ERR(541, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDupHandleData = CamOsMemCacheAlloc(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep);
    if (!pstDupHandleData)
    {
        CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
        DBG_EXIT_ERR(549, "\n");
        return MI_ERR_SYS_NOMEM;
    }
    CamOsMemcpy(pstDupHandleData, pstHandleData, sizeof(MI_SYS_IMPL_BufHandleIdrData_t));
    pstDupHandleData->pstUserPictureWorkThreadInfo = NULL;
    pstDupHandleData->u8ExtraFlags &= ~MI_SYS_HANDLE_FLAG_REMOVED;
    pstDupHandleData->s32Pid = CamOsThreadGetPID();
    pstDupHandleData->pstBufRef = MI_SYS_BUF_DupBufref(pstHandleData->pstBufRef, pstHandleData->pstBufRef->onRelCB, pstHandleData->pstBufRef->pCBData,
                                                       pstHandleData->pstBufRef->u16ChannelId);
    if (!pstDupHandleData->pstBufRef)
    {
        CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
        CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstDupHandleData);
        *pDupTargetBufHandle = MI_SYS_INVALID_BUF_HANDLE;
        DBG_EXIT_ERR(563, "DupBufref fail\n");
        return MI_ERR_SYS_NOMEM;
    }
    if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
    {
        MI_SYS_IMPL_OutputPort_t *pstOutputPort = (MI_SYS_IMPL_OutputPort_t *)pstHandleData->pstBufRef->pCBData;

        CamOsAtomicIncReturn(&pstOutputPort->stAtomUsrLockedBufCnt);
    }
    if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
    {
        MI_SYS_IMPL_InputPort_t *pstInputPort = (MI_SYS_IMPL_InputPort_t *)pstHandleData->pstBufRef->pCBData;

        CamOsAtomicIncReturn(&pstInputPort->stAtomUsrLockedInjectBufCnt);
    }
    CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
    if (pstDupHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
    {
        ret = MI_SYS_VMA_MmapToUserVirAddr(pstDupHandleData->pstBufRef, TRUE);
        if (ret != MI_SUCCESS)
        {
            MI_SYS_BUF_ReleaseBufref(pstDupHandleData->pstBufRef);
            CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstDupHandleData);
            *pDupTargetBufHandle = MI_SYS_INVALID_BUF_HANDLE;
            DBG_EXIT_ERR(575, "ret = %d\n", ret);
            return ret;
        }
    }
    CamOsMutexLock(&gp_miSysBufHandleIdrMutex);
    if (pstDupHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
        *pDupTargetBufHandle = CamOsIdrAlloc(&gp_miSysBufHandleIdr, pstDupHandleData, 0x2000, 0x3fff);
    if (pstDupHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
        *pDupTargetBufHandle = CamOsIdrAlloc(&gp_miSysBufHandleIdr, pstDupHandleData, 0x40, 0x1fff);
    CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
    if ((MI_S32)*pDupTargetBufHandle < 0)
    {
        MI_SYS_VMA_UnMmapUserVirAddr(pstDupHandleData->pstBufRef, FALSE);
        MI_SYS_BUF_ReleaseBufref(pstDupHandleData->pstBufRef);
        CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstDupHandleData);
        DBG_EXIT_ERR(600, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDupHandleData->bufHandle = *pDupTargetBufHandle;
    CamOsMutexLock(&gp_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_ADD(&pstDupHandleData->stList, &g_miSysUserGetbufInfoList);
    CamOsMutexUnlock(&gp_miSysUserGetbufInfoListMute);
    return MI_SUCCESS;
}

static void _MI_SYS_IMPL_UserPutInputPortBufRefCB(MI_SYS_BUF_Ref_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_IMPL_InputPort_t *pstInputPort = (MI_SYS_IMPL_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(633, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    val = CamOsAtomicDecReturn(&pstInputPort->stAtomUsrLockedInjectBufCnt);
    MI_SYS_BUG_ON(637, val < 0);
    CamOsConditionWakeUpAll(&pstInputPort->pstInputBufCntWaitqueue);
}

static void _MI_SYS_IMPL_OutputUsrBufOnBufRefRelFunc(MI_SYS_BUF_Ref_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort = (MI_SYS_IMPL_OutputPort_t *)pCBData;

    MI_SYS_BUG_ON(646, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    val = CamOsAtomicDecReturn(&pstOutputPort->stAtomUsrLockedBufCnt);
    MI_SYS_BUG_ON(651, val < 0);
}

MI_S32 MI_SYS_IMPL_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void **ppBufHandle, MI_BOOL bCache, MI_BOOL bFlushCache)
{
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_IMPL_BufHandleIdrData_t *phBufIdrData;

    phBufIdrData = CamOsMemCacheAlloc(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep);
    if (!phBufIdrData)
    {
        DBG_ERR(663, "Malloc BufIdr Faild\n");
        return MI_ERR_SYS_NOMEM;
    }
    DBG_INFO(667, "pstBufInfo:%px\n", pstBufInfo);
    pstBufRef = CAM_OS_CONTAINER_OF(pstBufInfo, MI_SYS_BUF_Ref_t, bufinfo);
    CamOsMemset(phBufIdrData, 0, sizeof(MI_SYS_IMPL_BufHandleIdrData_t));
    phBufIdrData->eBufType = E_MI_SYS_IDR_BUF_TYPE_MMAP_TO_USER_SPACE;
    phBufIdrData->pstBufRef = pstBufRef;
    phBufIdrData->miSysDrvHandle = miSysDrvHandle;
    phBufIdrData->v2BufInfo = 0;
    if (MI_SYS_VMA_MmapBufToUser(pstBufRef, bCache, bFlushCache))
    {
        CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, phBufIdrData);
        DBG_ERR(680, "Mmap To User Vir Addr Faild\n");
        return MI_ERR_SYS_FAILED;
    }
    *ppBufHandle = phBufIdrData;
    DBG_INFO(685, "ppBufHandle:%px\n", *ppBufHandle);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstBufHandleData = (MI_SYS_IMPL_BufHandleIdrData_t *)pBufHandle;

    DBG_INFO(694, "pstBufHandleData:%px\n", pstBufHandleData);
    MI_SYS_BUG_ON(695, pstBufHandleData->miSysDrvHandle != miSysDrvHandle);
    MI_SYS_BUG_ON(696, pstBufHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_MMAP_TO_USER_SPACE);
    if (MI_SYS_VMA_MunmapBufToUser(pstBufHandleData->pstBufRef, bFlushCache))
    {
        DBG_ERR(700, "unmmap buf to user faild\n");
        return MI_ERR_SYS_FAILED;
    }
    *ppstBufInfo = &pstBufHandleData->pstBufRef->bufinfo;
    DBG_INFO(705, "bufinfo:0x%x\n", *ppstBufInfo);
    CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstBufHandleData);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetDevPassDoCmdqReset(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId)
{
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;
    MI_SYS_IMPL_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON(716, u8PassId >= pstModDev->u8DevPassNum);
    pstDevPass = &pstModDev->pstDevPasses[u8PassId];
    CamOsTsemDown(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
    if (!pstDevPass->pstLastCmdQ)
    {
        DBG_ERR(722, "Mod %d Dev %d Pass %d doesn't use CMDQ\n", pstModDev->eModuleId, pstModDev->u8DevId, u8PassId);
        CamOsTsemUp(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
        return MI_ERR_SYS_FAILED;
    }
    pstDevPass->pstLastCmdQ->bDelayReset = TRUE;
    CamOsTsemUp(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_CheckInputOutputBindCoherence(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    MI_S32 find = FALSE;
    struct CamOsListHead_t *pos;
    MI_SYS_IMPL_InputPort_t *pstInputportCur;

    CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        pstInputportCur = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);
        if (pstInputPort == pstInputportCur)
        {
            MI_SYS_BUG_ON(747, pstInputportCur->pstBindPeerOutputPort != pstOutputPort);
            find = TRUE;
            break;
        }
    }
    CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
    MI_SYS_BUG_ON(753, !find);
    return find;
}

static void _MI_SYS_IMPL_InitBufExtraConf(MI_SYS_FrameBufExtraConfig_t *pstFrameBufExtConf)
{
    pstFrameBufExtConf->u16BufHAlignment = 2;
    pstFrameBufExtConf->u16BufVAlignment = 1;
    pstFrameBufExtConf->bClearPadding = FALSE;
    pstFrameBufExtConf->u16BufChromaAlignment = 1;
    pstFrameBufExtConf->u16BufCompressAlignment = 1;
    pstFrameBufExtConf->u16BufExtraSize = 0;
}

static void _MI_SYS_IMPL_SetPortBufName(MI_SYS_IMPL_DevChn_t *pstDevChn, void *pstPort, MI_U8 type)
{
    MI_U8 *name;
    char modStr[20];

    MI_SYS_BUG_ON(776, !pstDevChn || !pstPort);
    CamOsMemset(modStr, 0, sizeof(modStr));
    MI_COMMON_ModuleIdToPrefixName(pstDevChn->pstModDev->eModuleId, modStr);
    if (type == 0)
    {
        name = ((MI_SYS_IMPL_InputPort_t *)pstPort)->u8PortBufName;
        CamOsSnprintf(name, 32, "%s%d-%s%d-%d", modStr + CamOsStrlen("mi_"), pstDevChn->pstModDev->u8DevId, "in", pstDevChn->u16ChannelId, ((MI_SYS_IMPL_InputPort_t *)pstPort)->u8PortId);
    }
    else
    {
        name = ((MI_SYS_IMPL_OutputPort_t *)pstPort)->u8PortBufName;
        CamOsSnprintf(name, 32, "%s%d-%s%d-%d", modStr + CamOsStrlen("mi_"), pstDevChn->pstModDev->u8DevId, "out", pstDevChn->u16ChannelId, ((MI_SYS_IMPL_OutputPort_t *)pstPort)->u8PortId);
    }
}

static void _MI_SYS_IMPL_InitUserPort(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    CamOsMemset(pstInputPort, 0, sizeof(MI_SYS_IMPL_InputPort_t));
    pstInputPort->u32MagicNumber = __MI_SYS_INPUTPORT_MAGIC_NUM__;
    pstInputPort->bVirtualUserPort = TRUE;
    pstInputPort->bPortPreEnable = TRUE;
    pstInputPort->bPortEnable = TRUE;
    pstInputPort->pstBindPeerOutputPort = pstOutputPort;
    MI_SYS_FRC_InitInputPort(pstInputPort);
}

static MI_S32 _MI_SYS_IMPL_DeInitUserPort(MI_SYS_IMPL_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(811, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    CamOsMemset(pstInputPort, 0, sizeof(MI_SYS_IMPL_InputPort_t));
    return MI_SUCCESS;
}

static void _MI_SYS_IMPL_InitInputPort(MI_SYS_IMPL_ChnPass_t *pstChnPass, MI_U8 u8PortIndex, MI_SYS_IMPL_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(820, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(821, u8PortIndex >= pstChnPass->u8InputPortNum);
    CamOsMemset(pstInputPort, 0, sizeof(MI_SYS_IMPL_InputPort_t));
    MI_SYS_BUF_InitBufQueue(&pstInputPort->stDrvBkRefFifoQueue, pstChnPass->pstDevChn->pstModDev->eModuleId, E_MI_SYS_QUEUE_ID_DRIVER_BACK_REF,
                            pstChnPass->pstDevChn->pstModDev->u8DevId, pstChnPass->pstDevChn->u16ChannelId, pstChnPass->u8PassId, u8PortIndex, 0);
    MI_SYS_BUF_InitBufQueue(&pstInputPort->stDumpBindInBufQueue, pstChnPass->pstDevChn->pstModDev->eModuleId, E_MI_SYS_QUEUE_ID_BIND_INPUT,
                            pstChnPass->pstDevChn->pstModDev->u8DevId, pstChnPass->pstDevChn->u16ChannelId, pstChnPass->u8PassId, u8PortIndex, 0);
    MI_SYS_BUF_InitBufQueue(&pstInputPort->stDumpInjectBufQueue, pstChnPass->pstDevChn->pstModDev->eModuleId, E_MI_SYS_QUEUE_ID_USR_INJECT,
                            pstChnPass->pstDevChn->pstModDev->u8DevId, pstChnPass->pstDevChn->u16ChannelId, pstChnPass->u8PassId, u8PortIndex, 0);
    pstInputPort->pstBindPeerOutputPort = NULL;
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->stBindRelationShipList);
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->stCurWorkingInputQueue);
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->stDirectInputQueue);
    pstInputPort->u32MagicNumber = __MI_SYS_INPUTPORT_MAGIC_NUM__;
    pstInputPort->bPortEnable = FALSE;
    pstInputPort->bPortPreEnable = FALSE;
    pstInputPort->u8PortId = u8PortIndex;
    pstInputPort->u64SidebandMsg = 0;
    pstInputPort->u64LastEnqueuePts = 0;
    pstInputPort->pstCusBufAllocator = NULL;
    pstInputPort->bEnableUserPicture = FALSE;
    pstInputPort->bVirtualUserPort = FALSE;
    pstInputPort->u8DrvBkRefFifoDepth = 0;
    CamOsAtomicSet(&pstInputPort->stAtomUsrLockedInjectBufCnt, 0);
    CamOsAtomicSet(&pstInputPort->stAtomUsrInputPortBufQueueInjectBufCnt, 0);
    CamOsAtomicSet(&pstInputPort->stAtomUsrInputPortBufQueuePipeInBufCnt, 0);
    pstInputPort->u32InputPortBufMaxCnt = 4;
    CamOsConditionInit(&pstInputPort->pstInputBufCntWaitqueue);
    CamOsConditionInit(&pstInputPort->pstCondWaitBufClear);
    CamOsTsemInit(&pstInputPort->pstPortSateSemlock, 1);
    pstInputPort->bBindValid = FALSE;
    pstInputPort->bBindPostValid = FALSE;
    _MI_SYS_IMPL_SetPortBufName(pstChnPass->pstDevChn, pstInputPort, 0);
    pstInputPort->pstChnPass = pstChnPass;
    pstInputPort->pstDevPass = pstChnPass->pstDevPass;
    _MI_SYS_IMPL_InitBufExtraConf(&pstInputPort->stInputBufExtraConf);
    MI_SYS_FRC_InitInputPort(pstInputPort);
    MI_SYS_INFERGRAPH_InitInputPortDAGInfo(pstInputPort);
}

static void _MI_SYS_IMPL_FlushUsrLockedBufsByPort(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_IMPL_IdrBufType_e eBufHandleType)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData, *pstHandleDataTmp;
    struct CamOsListHead_t removeList;

    CamOsMutexLock(&gp_miSysUserGetbufInfoListMute);
    CAM_OS_INIT_LIST_HEAD(&removeList);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &g_miSysUserGetbufInfoList, stList)
    {
        if (pstHandleData->stChnPort.eModId == eModuleId && pstHandleData->stChnPort.u32DevId == u32DevId && pstHandleData->stChnPort.u32ChnId == u32ChnId
            && pstHandleData->stChnPort.u32PortId == u32PortId && pstHandleData->eBufType == eBufHandleType)
        {
            pstHandleData->u8ExtraFlags |= MI_SYS_HANDLE_FLAG_REMOVED;
            CAM_OS_LIST_DEL(&pstHandleData->stList);
            CAM_OS_LIST_ADD(&pstHandleData->stList, &removeList);
        }
    }
    CamOsMutexUnlock(&gp_miSysUserGetbufInfoListMute);

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &removeList, stList)
    {
        MI_S32 s32Ret;

        CAM_OS_LIST_DEL(&pstHandleData->stList);
        if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
        {
            if (pstHandleData->pstUserPictureWorkThreadInfo)
                s32Ret = MI_SYS_IMPL_DisableUserPicture(pstHandleData->bufHandle);
            else
                s32Ret = MI_SYS_IMPL_ChnInputPortPutBuf(pstHandleData->bufHandle, NULL, TRUE);
            if (s32Ret)
                DBG_ERR(913, "user input buf not free moude[%d] dev[%d] ChnId[%d] portId[%d]\n", pstHandleData->stChnPort.eModId, pstHandleData->stChnPort.u32DevId,
                        pstHandleData->stChnPort.u32ChnId, pstHandleData->stChnPort.u32PortId);
        }
        else if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
        {
            s32Ret = MI_SYS_IMPL_ChnOutputPortPutBuf(pstHandleData->bufHandle);
            if (s32Ret)
                DBG_ERR(922, "user output buf not free moude[%d] dev[%d] ChnId[%d] portId[%d]\n", pstHandleData->stChnPort.eModId, pstHandleData->stChnPort.u32DevId,
                        pstHandleData->stChnPort.u32ChnId, pstHandleData->stChnPort.u32PortId);
        }
    }
}

static MI_S32 _MI_SYS_IMPL_DeInitInputPort(MI_SYS_IMPL_InputPort_t *pstInputPort)
{
    MI_SYS_BUF_Ref_t *pstBufRef, *pstBufTmp;
    MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask;
    struct CamOsListHead_t *pos, *q;

    MI_SYS_BUG_ON(935, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(936, !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(938, !pstInputPort->pstDevPass || pstInputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(940, !pstInputPort->pstChnPass->pstDevChn || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(942, !pstInputPort->pstChnPass->pstDevChn->pstModDev || pstInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(944, pstInputPort->u8PortId >= pstInputPort->pstChnPass->u8InputPortNum);
    MI_SYS_BUG_ON(945, pstInputPort->pstBindPeerOutputPort);
    pstInputPort->bPortEnable = FALSE;
    pstInputPort->bPortPreEnable = FALSE;

    CamOsTsemDown(&pstInputPort->pstDevPass->pstInputWorkingQueueSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->stCurWorkingInputQueue, stListInPort)
    {
        CAM_OS_LIST_DEL(&pstBufRef->stListInPort);
        CAM_OS_LIST_DEL(&pstBufRef->stListInPass);
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->stDirectInputQueue, stListInPort)
    {
        CAM_OS_LIST_DEL(&pstBufRef->stListInPort);
        CAM_OS_LIST_DEL(&pstBufRef->stListInPass);
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->pstInputWorkingQueueSemlock);

    while ((pstBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstInputPort->stDrvBkRefFifoQueue)) != NULL)
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    MI_SYS_BUF_DeinitBufQueue(&pstInputPort->stDrvBkRefFifoQueue);
    while ((pstBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstInputPort->stDumpBindInBufQueue)) != NULL)
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    MI_SYS_BUF_DeinitBufQueue(&pstInputPort->stDumpBindInBufQueue);
    while ((pstBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstInputPort->stDumpInjectBufQueue)) != NULL)
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    MI_SYS_BUF_DeinitBufQueue(&pstInputPort->stDumpInjectBufQueue);

    CamOsTsemDown(&pstInputPort->pstDevPass->pstInputTaskSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &pstInputPort->pstDevPass->stInputWorkingTasklist)
    {
        pstInputTask = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InternalChnInputTaskInfo_t, stListInWorkQueue);
        DBG_WRN(993, "Mod %d Dev %d Chn %d Input Port %d has unfinished tasks\n", pstInputTask->pstDevPass->pstModDev->eModuleId,
                pstInputTask->pstDevPass->pstModDev->u8DevId, pstInputTask->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId);
        CAM_OS_LIST_DEL(pos);
        MI_SYS_PASS_FinishAndReleaseInputTask(pstInputTask, E_MI_SYS_TASK_DROP);
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->pstInputTaskSemlock);
    CamOsTsemDown(&pstInputPort->pstDevPass->pstLazzyRewindInputtaskSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &pstInputPort->pstDevPass->stLazzyRewindInputtaskList)
    {
        pstInputTask = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InternalChnInputTaskInfo_t, stListInWorkQueue);
        DBG_WRN(1005, "Mod %d Dev %d Chn %d Input Port %d has unfinished lazzy rewind tasks\n", pstInputTask->pstDevPass->pstModDev->eModuleId,
                pstInputTask->pstDevPass->pstModDev->u8DevId, pstInputTask->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId);
        CAM_OS_LIST_DEL(pos);
        MI_SYS_PASS_FinishAndReleaseInputTask(pstInputTask, E_MI_SYS_TASK_DROP);
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->pstLazzyRewindInputtaskSemlock);

    if (CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueuePipeInBufCnt) > 0)
        DBG_WRN(1015, "stAtomUsrInputPortBufQueuePipeInBufCnt[%u] curWorkingQ_cnt[%u] workingTask_cnt[%u] lazzyRewindTask_cnt[%u]\n",
                CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueuePipeInBufCnt), MI_SYS_PASS_GetCurWorkingFifoInputQueueCnt(pstInputPort),
                MI_SYS_PASS_GetWorkingInputTaskCnt(pstInputPort), MI_SYS_PASS_GetLazzyRewindInputTaskCnt(pstInputPort));
    if (CamOsAtomicRead(&pstInputPort->stAtomUsrLockedInjectBufCnt))
    {
        _MI_SYS_IMPL_FlushUsrLockedBufsByPort(pstInputPort->pstDevPass->pstModDev->eModuleId, pstInputPort->pstDevPass->pstModDev->u8DevId,
                                              pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId, E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT);
        MI_SYS_BUG_ON(1030, CamOsAtomicRead(&pstInputPort->stAtomUsrLockedInjectBufCnt));
    }
    MI_SYS_BUG_ON(1033, CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueueInjectBufCnt));
    MI_SYS_BUG_ON(1034, CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueuePipeInBufCnt));
    if (pstInputPort->pstCusBufAllocator)
        pstInputPort->pstCusBufAllocator->pstOps->OnUnref(pstInputPort->pstCusBufAllocator);
    CamOsConditionDeinit(&pstInputPort->pstInputBufCntWaitqueue);
    CamOsConditionDeinit(&pstInputPort->pstCondWaitBufClear);
    CamOsTsemDeinit(&pstInputPort->pstPortSateSemlock);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_DeInitOutputPort(struct MI_SYS_IMPL_OutputPort_s *pstOutputPort)
{
    MI_SYS_BUF_Ref_t *pstBufRef;

    MI_SYS_BUG_ON(1053, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1054, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1056, !pstOutputPort->pstDevPass || pstOutputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1058, !pstOutputPort->pstChnPass->pstDevChn || pstOutputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(1060, !pstOutputPort->pstChnPass->pstDevChn->pstModDev || pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1062, pstOutputPort->u8PortId >= pstOutputPort->pstChnPass->u8OutputPortNum);

    while ((pstBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstOutputPort->stUsrGetFifoBufQueue)) != NULL)
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    MI_SYS_BUF_DeinitBufQueue(&pstOutputPort->stUsrGetFifoBufQueue);
    while ((pstBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstOutputPort->stDrvBkRefFifoQueue)) != NULL)
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    if (CamOsAtomicRead(&pstOutputPort->stAtomUsrLockedBufCnt))
    {
        DBG_WRN(1081, "Modid:%d, Devid:%d, ChnId:%d, Portid%d, stAtomUsrLockedBufCnt:%d no zero\n", pstOutputPort->pstDevPass->pstModDev->eModuleId,
                pstOutputPort->pstDevPass->pstModDev->u8DevId, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId,
                CamOsAtomicRead(&pstOutputPort->stAtomUsrLockedBufCnt));
        _MI_SYS_IMPL_FlushUsrLockedBufsByPort(pstOutputPort->pstDevPass->pstModDev->eModuleId, pstOutputPort->pstDevPass->pstModDev->u8DevId,
                                              pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId, E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT);
        MI_SYS_BUG_ON(1091, CamOsAtomicRead(&pstOutputPort->stAtomUsrLockedBufCnt));
    }
    MI_SYS_BUF_DeinitBufQueue(&pstOutputPort->stDrvBkRefFifoQueue);
    if (pstOutputPort->pstCusBufAllocator)
        pstOutputPort->pstCusBufAllocator->pstOps->OnUnref(pstOutputPort->pstCusBufAllocator);
    if (pstOutputPort->pstPollFile)
        MI_SYS_POLL_ReleasePollFd(&pstOutputPort->pstPollFile);
    if (pstOutputPort->pstUserPort)
    {
        _MI_SYS_IMPL_DeInitUserPort(pstOutputPort->pstUserPort);
        CamOsMemRelease(pstOutputPort->pstUserPort);
        pstOutputPort->pstUserPort = NULL;
        pstOutputPort->bEnableUserFrc = FALSE;
    }
    CamOsTsemDeinit(&pstOutputPort->pstCusBufAllocatorSemlock);
    CamOsTsemDeinit(&pstOutputPort->pstBindedInputListSemlock);
    CamOsTsemDeinit(&pstOutputPort->pstPollSemlock);
    CamOsTsemDeinit(&pstOutputPort->pstPortSateSemlock);
    CamOsConditionDeinit(&pstOutputPort->pstCondWaitBufClear);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_BindChannelPort(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort, MI_SYS_IMPL_BindParam_t *pstBindParam, MI_BOOL bInternalBind)
{
    MI_SYS_BindType_e eBindTypeTmp;
    mi_sys_BindChnPort_t stChnInputPort;
    mi_sys_BindChnPort_t stChnOutputPort;
    MI_SYS_IMPL_DevPass_t *pstOutputPortDevPass, *pstInputPortDevPass;
    mi_sys_PortBindCaps_t stOutputPortBindCaps, stInputPortBindCaps;
    mi_sys_BindSetting_t stBindSetting;
    MI_SYS_BindType_e eBindTypeMaskFiltered;
    MI_SYS_BindType_e eBindTypeMask;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SYS_BUG_ON(1145, !pstOutputPort || !pstInputPort || !pstBindParam);
    MI_SYS_BUG_ON(1146, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1147, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    eBindTypeMask = pstBindParam->eBindType;
    if (!bInternalBind && pstOutputPort->pstChnPass->pstDevChn == pstInputPort->pstChnPass->pstDevChn)
    {
        DBG_ERR(1152, "Same Channel\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstOutputPort->u8UsrFifoCount && eBindTypeMask != E_MI_SYS_BIND_TYPE_FRAME_BASE && eBindTypeMask != E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
    {
        pstOutputPort->u8UsrFifoCount = 0;
        DBG_WRN(1160, "Not frame mode, eBindTypeMask = %d, set user depth 0.\n", eBindTypeMask);
    }
    CamOsMemset(&stChnInputPort, 0, sizeof(stChnInputPort));
    CamOsMemset(&stChnOutputPort, 0, sizeof(stChnOutputPort));
    CamOsMemset(&stOutputPortBindCaps, 0, sizeof(stOutputPortBindCaps));
    CamOsMemset(&stInputPortBindCaps, 0, sizeof(stInputPortBindCaps));
    CamOsMemset(&stBindSetting, 0, sizeof(stBindSetting));

    CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
    if (!CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList))
    {
        DBG_INFO(1173, "Port %px\n", pstInputPort->pstBindPeerOutputPort);
        MI_SYS_BUG_ON(1174, !pstInputPort->pstBindPeerOutputPort);
        if (pstInputPort->pstBindPeerOutputPort == pstOutputPort)
        {
            if (pstInputPort->eBindType & eBindTypeMask)
            {
                CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
                return MI_SUCCESS;
            }
            DBG_ERR(1181, "Chn Already Bind in another eBindType!\n");
        }
        else
        {
            DBG_ERR(1187, "Chn Already Bind in another InputPort & OutputPort!\n");
        }
        DBG_ERR(1192, "InputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d & Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d, eBindType=%d\n",
                pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstInputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
                pstInputPort->pstChnPass->u8PassId, pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId,
                pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
                pstOutputPort->pstChnPass->u8PassId, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId,
                pstInputPort->eBindType);
        CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(1207, pstInputPort->pstBindPeerOutputPort);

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

    eBindTypeMaskFiltered = _MI_SYS_IMPL_FilterBindTypePossibilityMaskNoLock(pstInputPort, pstOutputPort, eBindTypeMask, stOutputPortBindCaps.u16ExtSupportedParallelBindMode);
    if (!eBindTypeMaskFiltered)
    {
        DBG_ERR(1234, "BindTypeMask not supported %08x\n", eBindTypeMask);
        CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
        return MI_ERR_SYS_BUSY;
    }

    stBindSetting.u16BindMode = stOutputPortBindCaps.u16ExtSupportedBindMode & stInputPortBindCaps.u16ExtSupportedBindMode;
    stBindSetting.u16HPixelAlignment = MI_SYS_IMPL_Lcm(stOutputPortBindCaps.u16HPixelAlignment, stInputPortBindCaps.u16HPixelAlignment);
    stBindSetting.u16VPixelAlignment = MI_SYS_IMPL_Lcm(stOutputPortBindCaps.u16VPixelAlignment, stInputPortBindCaps.u16VPixelAlignment);
    stBindSetting.u16PitchAlignment = MI_SYS_IMPL_Lcm(stOutputPortBindCaps.u16PitchAlignment, stInputPortBindCaps.u16PitchAlignment);
    stBindSetting.u16BindMode &= eBindTypeMaskFiltered;
    if (!stBindSetting.u16BindMode)
    {
        DBG_ERR(1253,
                "Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d supported bindmask%u[org output%08x, org input%08x],Orignal Proposed BindType%08x, "
                "Filtered BindType%08x\n",
                pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
                pstOutputPort->pstChnPass->u8PassId, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId,
                stBindSetting.u16BindMode, stOutputPortBindCaps.u16ExtSupportedBindMode, stInputPortBindCaps.u16ExtSupportedBindMode, eBindTypeMask,
                eBindTypeMaskFiltered);
        CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
        return MI_ERR_SYS_NOT_SUPPORT;
    }

    eBindTypeTmp = pstInputPort->eBindType;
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
        DBG_ERR(1289,
                "Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d supported bindmask%u[org output%08x, org input%08x],Orignal Proposed BindType%08x, "
                "Filtered BindType%08x\n",
                pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
                pstOutputPort->pstChnPass->u8PassId, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId,
                stBindSetting.u16BindMode, stOutputPortBindCaps.u16ExtSupportedBindMode, stInputPortBindCaps.u16ExtSupportedBindMode, eBindTypeMask,
                eBindTypeMaskFiltered);
        CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
        return MI_ERR_SYS_BUSY;
    }
    MI_SYS_FRC_StopReceivedFrame(pstInputPort);
    pstInputPort->pstDevPass->s64lastAsyncWakeupEventNs = _mi_sys_GetBootTimeInNs();
    CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);

    if ((eBindTypeTmp == E_MI_SYS_BIND_TYPE_FRAME_BASE || eBindTypeTmp == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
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
            DBG_ERR(1324, "OnBindInputPort fail,for eModuleId%d, DevId%d, PassId%d, ChnId%d, Port%d, s32Ret = 0x%x\n",
                    pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstInputPort->pstDevPass->pstModDev->u8DevId, pstInputPort->pstDevPass->u8PassId,
                    pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId, s32Ret);
            pstInputPort->eBindType = eBindTypeTmp;
            MI_SYS_FRC_StartReceivedFrame(pstInputPort);
            return s32Ret;
        }
    }
    if (pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPort)
    {
        s32Ret = pstOutputPortDevPass->stPassOpsInfo.OnBindOutputPort(pstOutputPort->pstChnPass->pstDevChn->pstModDev, &stChnOutputPort, &stChnInputPort,
                                                                      &stBindSetting, pstOutputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
        if (s32Ret)
        {
            DBG_ERR(1338, "OnBindOutputPort fail,for eModuleId%d, DevId%d, PassId%d, ChnId%d, Port%d, s32Ret = 0x%x\n",
                    pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstDevPass->pstModDev->u8DevId, pstOutputPort->pstDevPass->u8PassId,
                    pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId, s32Ret);
            if (pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPort)
                pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPort(pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnInputPort, &stChnOutputPort,
                                                                     pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
            pstInputPort->eBindType = eBindTypeTmp;
            MI_SYS_FRC_StartReceivedFrame(pstInputPort);
            return s32Ret;
        }
    }

    CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
    CAM_OS_LIST_ADD(&pstInputPort->stBindRelationShipList, &pstOutputPort->stBindPeerInputPortList);
    pstInputPort->pstBindPeerOutputPort = pstOutputPort;
    MI_SYS_INFERGRAPH_OnBind(pstInputPort, pstOutputPort);
    pstInputPort->bBindValid = TRUE;
    pstInputPort->bBindPostValid = TRUE;
    pstInputPort->stFrcAttr.eType = E_MI_SYS_FRC_TYPE_PIPELINE;
    MI_SYS_FRC_StartReceivedFrame(pstInputPort);
    DBG_KMSG(1356, "InputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d & Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d already binded as %d\n",
             pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstInputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
             pstInputPort->pstChnPass->u8PassId, pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId,
             pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
             pstOutputPort->pstChnPass->u8PassId, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId, pstInputPort->eBindType);
    CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);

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
        CamOsConditionWakeUpAll(&pstOutputPort->pstDevPass->pstOutputThreadWaitqueue);
    }
    DBG_EXIT_OK(1397, "");
    return MI_SUCCESS;
}

void MI_SYS_IMPL_FlushRealTimeOutputBuf(MI_SYS_IMPL_OutputPort_t *pstOutputPort, const char *caller)
{
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    MI_U32 u32WaitCnt = 0;

    MI_SYS_BUG_ON(1406, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    pstChnPass = pstOutputPort->pstChnPass;
    MI_SYS_BUG_ON(1409, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevPass = pstChnPass->pstDevPass;
    MI_SYS_BUG_ON(1412, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1413, pstDevPass != pstOutputPort->pstDevPass);
    while (1)
    {
        CamOsConditionTimedWait(&pstOutputPort->pstCondWaitBufClear, !CamOsAtomicRead(&pstOutputPort->stAtomUsrOutputPortBufQueuePipeBufCnt), 1000);
        if (!CamOsAtomicRead(&pstOutputPort->stAtomUsrOutputPortBufQueuePipeBufCnt))
            break;
        DBG_ERR(1422, "[waiting channnel taskdone not finished in one seconds[caller:%s], will keep waiting !\nmodule id[%u] dev id[%u] pass id[%u] channel id[%d] port id[%u]! workingTask[%u] FinishTask[%u]\n",
                caller, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstChnPass->pstDevPass->u8PassId,
                pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId, MI_SYS_PASS_GetWorkingOutputTaskCnt(pstOutputPort),
                MI_SYS_PASS_GetFinishedOutputTaskCnt(pstOutputPort));
        if (++u32WaitCnt % 5 == 0 && pstDevPass->pstLastCmdQ)
            MI_SYS_CMDQ_ResetIsrNotify(pstDevPass->pstLastCmdQ->s32CmdqId, pstDevPass);
    }
}

static MI_S32 _MI_SYS_IMPL_UnBindChannelPort(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    MI_U8 u8PortId;
    mi_sys_BindChnPort_t stChnInputPort;
    mi_sys_BindChnPort_t stChnOutputPort;
    MI_SYS_IMPL_InputPort_t *pstCur = NULL;
    struct CamOsListHead_t *pos;
    MI_SYS_IMPL_DevPass_t *pstOutputPortDevPass, *pstInputPortDevPass;
    MI_SYS_IMPL_OutputPort_t *pstOutputPorttmp;
    MI_SYS_BUF_Ref_t *pstBufRef, *pstBufTmp;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SYS_BUG_ON(1450, !pstOutputPort || !pstInputPort);
    DBG_KMSG(1452, "InputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d & Output port MOD%d, DEV%d, PASS%d, CHN%d, PORT%d unbind\n",
             pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstInputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
             pstInputPort->pstChnPass->u8PassId, pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId,
             pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
             pstOutputPort->pstChnPass->u8PassId, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId);
    MI_SYS_BUG_ON(1460, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(1461, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
    if (CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList))
    {
        MI_SYS_BUG_ON(1467, pstInputPort->pstBindPeerOutputPort);
        CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        pstCur = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);
        MI_SYS_BUG_ON(1476, pstCur->pstBindPeerOutputPort != pstOutputPort);
        if (pstCur == pstInputPort)
            break;
    }
    if (pstCur != pstInputPort)
    {
        CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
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
    CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
    DBG_KMSG(1505, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", stChnInputPort.eModId, stChnInputPort.u8DevId, stChnInputPort.u16ChnId,
             stChnInputPort.u8PortId, stChnOutputPort.eModId, stChnOutputPort.u8DevId, stChnOutputPort.u16ChnId, stChnOutputPort.u8PortId);

    if (pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPort)
    {
        s32Ret = pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPort(pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnInputPort, &stChnOutputPort,
                                                                      pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
        if (s32Ret)
        {
            pstInputPort->bBindValid = TRUE;
            DBG_ERR(1516, "OnUnBindInputPort fail,for eModuleId%d, DevId%d, PassId%d, ChnId%d, Port%d, s32Ret = 0x%x\n",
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
            DBG_ERR(1531, "OnUnBindOutputPort fail,for eModuleId%d, DevId%d, PassId%d, ChnId%d, Port%d, s32Ret = 0x%x\n",
                    pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstOutputPort->pstDevPass->pstModDev->u8DevId, pstOutputPort->pstDevPass->u8PassId,
                    pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId, s32Ret);
            return s32Ret;
        }
    }
    if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        MI_SYS_IMPL_FlushRealTimeOutputBuf(pstOutputPort, __FUNCTION__);

    CamOsTsemDown(&pstInputPort->pstDevPass->pstInputWorkingQueueSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->stCurWorkingInputQueue, stListInPort)
    {
        CAM_OS_LIST_DEL(&pstBufRef->stListInPort);
        CAM_OS_LIST_DEL(&pstBufRef->stListInPass);
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->stDirectInputQueue, stListInPort)
    {
        CAM_OS_LIST_DEL(&pstBufRef->stListInPort);
        CAM_OS_LIST_DEL(&pstBufRef->stListInPass);
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->pstInputWorkingQueueSemlock);

    if (pstInputPort->pstChnPass->pstDevChn != pstOutputPort->pstChnPass->pstDevChn
        && (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME))
    {
        MI_SYS_IMPL_FlushInputPortTasks(pstInputPort, __FUNCTION__);
        for (u8PortId = 0; u8PortId < pstInputPort->pstChnPass->u8OutputPortNum; u8PortId++)
        {
            pstOutputPorttmp = &pstInputPort->pstChnPass->pstOutputPorts[u8PortId];
            MI_SYS_IMPL_FlushRealTimeOutputBuf(pstOutputPorttmp, __FUNCTION__);
        }
    }

    CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
    pstInputPort->bBindPostValid = FALSE;
    pstInputPort->pstBindPeerOutputPort = NULL;
    CAM_OS_LIST_DEL(&pstInputPort->stBindRelationShipList);
    CAM_OS_INIT_LIST_HEAD(&pstInputPort->stBindRelationShipList);
    MI_SYS_INFERGRAPH_OnUnBind(pstInputPort, pstOutputPort);
    DBG_KMSG(1586, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", stChnInputPort.eModId, stChnInputPort.u8DevId, stChnInputPort.u16ChnId,
             stChnInputPort.u8PortId, stChnOutputPort.eModId, stChnOutputPort.u8DevId, stChnOutputPort.u16ChnId, stChnOutputPort.u8PortId);
    MI_SYS_FRC_ResetInputPort(pstInputPort);
    if (CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
        MI_SYS_FRC_ResetOutputPort(pstOutputPort);
    CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);

    if (pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPortPost)
        pstInputPortDevPass->stPassOpsInfo.OnUnBindInputPortPost(pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnInputPort, &stChnOutputPort,
                                                                 pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    if (pstOutputPortDevPass->stPassOpsInfo.OnUnBindOutputPortPost)
        pstOutputPortDevPass->stPassOpsInfo.OnUnBindOutputPortPost(pstOutputPort->pstChnPass->pstDevChn->pstModDev, &stChnOutputPort, &stChnInputPort,
                                                                   pstOutputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    pstOutputPortDevPass->bAsyncOutRealtime = FALSE;
    return MI_SUCCESS;
}

static void _MI_SYS_IMPL_InitOutputPort(MI_SYS_IMPL_ChnPass_t *pstChnPass, MI_U8 u8PortIndex, MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    struct CamOsListHead_t *pos;
    MI_ModuleId_e eModuleId;
    MI_U8 u8DevId;
    MI_U16 u16ChnId;
    MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_t *pstChnPortOutputPrivateMMAHeap;

    MI_SYS_BUG_ON(1629, !pstChnPass);
    MI_SYS_BUG_ON(1631, u8PortIndex >= pstChnPass->u8OutputPortNum);
    CamOsMemset(pstOutputPort, 0, sizeof(MI_SYS_IMPL_OutputPort_t));
    MI_SYS_BUF_InitBufQueue(&pstOutputPort->stUsrGetFifoBufQueue, pstChnPass->pstDevChn->pstModDev->eModuleId, E_MI_SYS_QUEUE_ID_USR_GET_FIFO,
                            pstChnPass->pstDevChn->pstModDev->u8DevId, pstChnPass->pstDevChn->u16ChannelId, pstChnPass->u8PassId, u8PortIndex, 1);
    MI_SYS_BUF_InitBufQueue(&pstOutputPort->stDrvBkRefFifoQueue, pstChnPass->pstDevChn->pstModDev->eModuleId, E_MI_SYS_QUEUE_ID_DRIVER_BACK_REF,
                            pstChnPass->pstDevChn->pstModDev->u8DevId, pstChnPass->pstDevChn->u16ChannelId, pstChnPass->u8PassId, u8PortIndex, 1);
    CamOsTsemInit(&pstOutputPort->pstCusBufAllocatorSemlock, 1);
    CamOsTsemInit(&pstOutputPort->pstBindedInputListSemlock, 1);
    CamOsTsemInit(&pstOutputPort->pstPollSemlock, 1);
    CamOsTsemInit(&pstOutputPort->pstPortSateSemlock, 1);
    CamOsConditionInit(&pstOutputPort->pstCondWaitBufClear);
    CamOsAtomicSet(&pstOutputPort->stAtomUsrOutputPortBufQueuePipeBufCnt, 0);
    CAM_OS_INIT_LIST_HEAD(&pstOutputPort->stBindPeerInputPortList);
    pstOutputPort->u32MagicNumber = __MI_SYS_OUTPORT_MAGIC_NUM__;
    CamOsAtomicSet(&pstOutputPort->stAtomUsrLockedBufCnt, 0);
    CamOsAtomicSet(&pstOutputPort->stAtomTotalOutputPortInUsedBuf, 0);
    CamOsAtomicSet(&pstOutputPort->stAtomInplaceCnt, 0);
    pstOutputPort->pstCusBufAllocator = NULL;
    pstOutputPort->u32UsrGetFifoBufQueueAddCnt = 0;
    pstOutputPort->u32UsrGetFifoBufQueueDiscardCnt = 0;
    pstOutputPort->bPortEnable = FALSE;
    pstOutputPort->u8OutputPortBufCntQuota = 4;
    pstOutputPort->u8UsrFifoCount = 0;
    pstOutputPort->u8DrvBkRefFifoDepth = 0;
    pstOutputPort->u8PortId = u8PortIndex;
    pstOutputPort->pstPollFile = NULL;
    pstOutputPort->bEnableLowLatency = FALSE;
    pstOutputPort->u32LowLatencyParam = 0;
    pstOutputPort->pstUserPort = NULL;
    pstOutputPort->bEnableUserFrc = FALSE;
    _MI_SYS_IMPL_SetPortBufName(pstChnPass->pstDevChn, pstOutputPort, 1);
    pstOutputPort->pstChnPass = pstChnPass;
    pstOutputPort->pstDevPass = pstChnPass->pstDevPass;
    _MI_SYS_IMPL_InitBufExtraConf(&pstOutputPort->stOutputBufExtraRequirements);
    _MI_SYS_IMPL_InitBufExtraConf(&pstOutputPort->stUserOutPutBufExtraRequirements);
    MI_SYS_FRC_InitOutputPort(pstOutputPort);

    eModuleId = pstChnPass->pstDevChn->pstModDev->eModuleId;
    u8DevId = pstChnPass->pstDevChn->pstModDev->u8DevId;
    u16ChnId = pstChnPass->pstDevChn->u16ChannelId;
    CamOsMutexLock(&gp_miSysModuleOutputPriMmaHeapDevListMute[eModuleId]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModuleOutputPriMmaHeapDevList[eModuleId])
    {
        pstChnPortOutputPrivateMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_t, stListDevChnPortBufHeap);
        if (pstChnPortOutputPrivateMMAHeap->u8DevId == u8DevId && pstChnPortOutputPrivateMMAHeap->u16ChnId == u16ChnId
            && pstChnPortOutputPrivateMMAHeap->u8Port == u8PortIndex)
        {
            if (pstChnPortOutputPrivateMMAHeap->pstChnPortBufBufMmaAllocator)
                pstOutputPort->pstOutputBufAllocator = &pstChnPortOutputPrivateMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator;
            break;
        }
    }
    CamOsMutexUnlock(&gp_miSysModuleOutputPriMmaHeapDevListMute[eModuleId]);
}

static MI_S32 _MI_SYS_IMPL_InitChnPass(MI_SYS_IMPL_DevChn_t *pstDevChn, MI_U8 u8PassId, mi_sys_ModuleDevInfo_t *pstModuleInfo)
{
    MI_U8 u8PortId;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    MI_U32 u32Size;

    MI_SYS_BUG_ON(1717, !pstDevChn || !pstModuleInfo);
    MI_SYS_BUG_ON(1718, u8PassId >= pstModuleInfo->u8DevPassNum);
    pstChnPass = &pstDevChn->pastChnPass[u8PassId];
    pstChnPass->pstDevPass = &pstDevChn->pstModDev->pstDevPasses[u8PassId];
    pstChnPass->u8InputPortNum = pstChnPass->pstDevPass->u8InputPortNum;
    pstChnPass->u8OutputPortNum = pstChnPass->pstDevPass->u8OutputPortNum;
    pstChnPass->u8MaxEnqueueTasks = 2;
    CamOsAtomicSet(&pstChnPass->stAtomDoDirectCnt, 0);
    CamOsAtomicSet(&pstChnPass->stAtomChnBufQueuePipeBufCnt, 0);
    CAM_OS_INIT_LIST_HEAD(&pstChnPass->stListheadInLaterBarrierList);
    MI_SYS_BUG_ON(1730, !pstChnPass->u8InputPortNum && !pstChnPass->u8OutputPortNum);

    u32Size = pstChnPass->u8InputPortNum * sizeof(MI_SYS_IMPL_InputPort_t) + pstChnPass->u8OutputPortNum * sizeof(MI_SYS_IMPL_OutputPort_t);
    pstChnPass->pstInputPorts = CamOsMemAlloc(u32Size);
    if (!pstChnPass->pstInputPorts)
    {
        DBG_ERR(1737, "pstInputPorts malloc failed!\n");
        return MI_ERR_SYS_FAILED;
    }
    pstChnPass->pstDevChn = pstDevChn;
    pstChnPass->u8PassId = u8PassId;
    pstChnPass->pstOutputPorts = (MI_SYS_IMPL_OutputPort_t *)(pstChnPass->pstInputPorts + pstChnPass->u8InputPortNum);
    pstChnPass->u32MagicNumber = __MI_SYS_CHNPASS_MAGIC_NUM__;
    for (u8PortId = 0; u8PortId < pstChnPass->u8InputPortNum; u8PortId++)
        _MI_SYS_IMPL_InitInputPort(pstChnPass, u8PortId, &pstChnPass->pstInputPorts[u8PortId]);
    for (u8PortId = 0; u8PortId < pstChnPass->u8OutputPortNum; u8PortId++)
        _MI_SYS_IMPL_InitOutputPort(pstChnPass, u8PortId, &pstChnPass->pstOutputPorts[u8PortId]);
    MI_SYS_INFERGRAPH_InitChnPassDAGInfo(pstChnPass);
    DBG_INFO(1760, "pstChnPass[%px] mod[%u] dev[%u] chn[%u] pass[%u] u8InputPortNum[%u] u8OutputPortNum[%u] chnPass create successfully\n", pstChnPass,
             pstChnPass->pstDevPass->pstModDev->eModuleId, pstChnPass->pstDevPass->pstModDev->u8DevId, pstChnPass->pstDevChn->u16ChannelId,
             pstChnPass->u8PassId, pstChnPass->u8InputPortNum, pstChnPass->u8OutputPortNum);
    DBG_EXIT_OK(1766, "");
    return MI_SUCCESS;
}

static void _MI_SYS_IMPL_DeInitChnPass(MI_SYS_IMPL_ChnPass_t *pstChnPass, MI_SYS_IMPL_DevChn_t *pstDevChn)
{
    MI_U8 u8PortId;
    MI_S32 ret;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON(1777, pstChnPass->pstDevChn != pstDevChn);
    MI_SYS_INFERGRAPH_DeInitChnPassDAGInfo(pstChnPass);
    for (u8PortId = 0; u8PortId < pstChnPass->u8InputPortNum; u8PortId++)
    {
        pstInputPort = &pstChnPass->pstInputPorts[u8PortId];
        MI_SYS_BUG_ON(1783, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(1784, pstInputPort->pstChnPass != pstChnPass);
        ret = _MI_SYS_IMPL_DeInitInputPort(pstInputPort);
        if (ret)
        {
            DBG_ERR(1789, "release Input Port(%ul of module%d:%d) fail %d\n", u8PortId, pstDevChn->pstModDev->u8DevId, pstDevChn->pstModDev->eModuleId, ret);
            MI_SYS_BUG(1791);
        }
    }
    for (u8PortId = 0; u8PortId < pstChnPass->u8OutputPortNum; u8PortId++)
    {
        pstOutputPort = &pstChnPass->pstOutputPorts[u8PortId];
        MI_SYS_BUG_ON(1797, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(1798, pstOutputPort->pstChnPass->pstDevChn != pstDevChn);
        ret = _MI_SYS_IMPL_DeInitOutputPort(pstOutputPort);
        if (ret)
        {
            DBG_ERR(1803, "release Output Port(%ul of module%d:%d) fail %d\n", u8PortId, pstDevChn->pstModDev->u8DevId, pstDevChn->pstModDev->eModuleId, ret);
            MI_SYS_BUG(1805);
        }
    }
    DBG_KMSG(1808, "mod%u dev%d pass%d chn%d\n", pstChnPass->pstDevChn->pstModDev->eModuleId, pstChnPass->pstDevChn->pstModDev->u8DevId, pstChnPass->u8PassId,
             pstChnPass->pstDevChn->u16ChannelId);
    CamOsMemRelease(pstChnPass->pstInputPorts);
    CamOsMemset(pstChnPass, 0x25, sizeof(MI_SYS_IMPL_ChnPass_t));
    DBG_KMSG(1812, "end\n");
    DBG_EXIT_OK(1813, "");
}

static MI_S32 _MI_SYS_IMPL_CreateThread(CamOsThread *pstTaskHandle, void *(*pfnStartRoutine)(void *), void *pArg, char *szName)
{
    CamOsRet_e eRet;
    MI_SYS_IMPL_DevPass_t *pstDevPass = (MI_SYS_IMPL_DevPass_t *)pArg;
    MI_SYS_IMPL_ModDev_t *pstModDev = pstDevPass->pstModDev;
    CamOsThreadAttrb_t tAttr = {
        .nPriority = pstModDev->u8ThreadPriority ? pstModDev->u8ThreadPriority : 50,
        .szName = szName,
    };

    if (pstModDev->bEnableSchedFifo)
    {
        tAttr.Sched.SchedFifoEn = TRUE;
    }
    eRet = CamOsThreadCreate(pstTaskHandle, &tAttr, pfnStartRoutine, pArg);
    if (eRet != CAM_OS_OK)
    {
        DBG_ERR(1841, "Fail to create thread [%s] Thread.\n", szName);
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

static MI_S32 _MI_SYS_IMPL_CreateDevPassThread(MI_SYS_IMPL_ModDev_t *pstModDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    char modulePrefixName[12];
    char threadName[32];
    MI_U8 u8PassId;
    MI_SYS_IMPL_DevPass_t *pstDevPass;

    CamOsMemset(modulePrefixName, 0, sizeof(modulePrefixName));
    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, modulePrefixName);
    MI_SYS_BUG_ON(1878, modulePrefixName[11] != 0);
    if (CamOsStrlen(modulePrefixName) > 3 && CamOsStrlen(modulePrefixName + 3) < 12)
        CamOsStrncpy(modulePrefixName, modulePrefixName + 3, CamOsStrlen(modulePrefixName));
    for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
    {
        pstDevPass = &pstModDev->pstDevPasses[u8PassId];
        CamOsMemset(threadName, 0, sizeof(threadName));
        CamOsSnprintf(threadName, sizeof(threadName), "%s%d_P%d_MAIN", modulePrefixName, pstModDev->u8DevId, u8PassId);
        MI_SYS_BUG_ON(1892, threadName[31] != 0);
        pstDevPass->pstMainWorkerThreadHandle = NULL;
        if (pstDevPass->u8InputPortNum || pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig)
        {
            s32Ret = _MI_SYS_IMPL_CreateThread(&pstDevPass->pstMainWorkerThreadHandle, MI_SYS_PASS_InternalMainWorkerThread, pstDevPass, threadName);
            if (s32Ret)
                pstDevPass->pstMainWorkerThreadHandle = NULL;
        }
        CamOsMemset(threadName, 0, sizeof(threadName));
        CamOsSnprintf(threadName, sizeof(threadName), "%s%d_P%d_ASYNC", modulePrefixName, pstModDev->u8DevId, u8PassId);
        MI_SYS_BUG_ON(1911, threadName[31] != 0);
        pstDevPass->pstAsyncOutputThreadHandle = NULL;
        if (pstDevPass->u8InputPortNum && pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig)
        {
            s32Ret = _MI_SYS_IMPL_CreateThread(&pstDevPass->pstAsyncOutputThreadHandle, MI_SYS_PASS_InternalAsyncOutputWorkerThread, pstDevPass, threadName);
            if (s32Ret)
                pstDevPass->pstAsyncOutputThreadHandle = NULL;
        }
    }
    return s32Ret;
}

static void _MI_SYS_IMPL_DestroyThread(CamOsThread *pstTaskHandle)
{
    CamOsThreadStop(*pstTaskHandle);
}

static MI_S32 _MI_SYS_IMPL_DestroyDevPassThread(MI_SYS_IMPL_ModDev_t *pstModDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S16 s16PassId;
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_U32 u32Count;

    for (s16PassId = pstModDev->u8DevPassNum - 1; s16PassId >= 0; s16PassId--)
    {
        pstDevPass = &pstModDev->pstDevPasses[s16PassId];
        u32Count = 10;
        while (pstDevPass->eThreadStatus != E_MI_SYS_THREAD_RUNNING
               && (pstDevPass->u8InputPortNum || pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig))
        {
            CamOsMsSleepInterruptible(10);
            if (!--u32Count)
                break;
        }
        if (!u32Count)
            DBG_WRN(1956, "mod%u dev%u pass%d doesn't schedule before being destroyed.", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
                    pstDevPass->u8PassId);
        pstDevPass->eThreadStatus = E_MI_SYS_THREAD_EXITING;
        pstDevPass->bNewEvent = TRUE;
        CamOsConditionWakeUpAll(&pstDevPass->pstInputThreadWaitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->pstOutputThreadWaitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->pstInputBufMonitorWaitqueue);
        if (pstDevPass->pstMainWorkerThreadHandle)
        {
            MI_SYS_PM_AllowToFreeze(pstDevPass, TRUE);
            _MI_SYS_IMPL_DestroyThread(&pstDevPass->pstMainWorkerThreadHandle);
        }
        if (pstDevPass->pstAsyncOutputThreadHandle)
        {
            MI_SYS_PM_AllowToFreeze(pstDevPass, FALSE);
            _MI_SYS_IMPL_DestroyThread(&pstDevPass->pstAsyncOutputThreadHandle);
        }
        pstDevPass->eThreadStatus = E_MI_SYS_THREAD_NONE;
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_IMPL_InitDevPass(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_SYS_IMPL_ModDev_t *pstModDev, mi_sys_DevPassOpsInfo_t *pstDevPassOps)
{
    MI_U8 u8PassId;

    MI_SYS_BUG_ON(1996, !pstDevPass || !pstModDev || !pstDevPassOps);
    u8PassId = pstDevPass - pstModDev->pstDevPasses;
    MI_SYS_BUG_ON(1999, u8PassId >= MI_SYS_MAX_PASS_CNT);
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
        MI_SYS_BUG_ON(2034, pstDevPass->u8InputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
    }
    if (pstDevPassOps->OnGetPassOutputPortNum)
    {
        pstDevPass->u8OutputPortNum = pstDevPassOps->OnGetPassOutputPortNum();
        MI_SYS_BUG_ON(2039, pstDevPass->u8OutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
    }
    pstDevPass->u32MagicNumber = __MI_SYS_DEVPASS_MAGIC_NUM__;
    pstDevPass->pstModDev = pstModDev;
    pstDevPass->u8PassId = u8PassId;
    pstDevPass->u64LastInputbufProcessTick = CamOsGetJiffies();
    pstDevPass->u32ISRCnt = 0;
    pstDevPass->u32CMDQISRCnt = 0;
    pstDevPass->u32DevISRCnt = 0;
    pstDevPass->bNewEvent = FALSE;
    pstDevPass->eThreadStatus = E_MI_SYS_THREAD_NONE;
    pstDevPass->s32DevPassIdr = CamOsIdrAllocCyclic(&gp_miSysDevPassIdr, pstDevPass, 1, 0x400);
    pstDevPass->u64DevPassTS = _mi_sys_GetBootTimeInNs();
    pstDevPass->ePmStatus = 1;
    pstDevPass->u16PmFlags = 0;
    pstDevPass->u16DelayCmdqResetMs = 0xffff;
    pstDevPass->u8NextPollingChnId = 0;
    pstDevPass->u8OutputWorkingTaskCnt = 0;
    if (pstDevPass->u8OutputPortNum)
    {
        pstDevPass->pu32OutputPortsSequenceNumber = CamOsMemAlloc(pstDevPass->u8OutputPortNum * sizeof(MI_U32));
        if (!pstDevPass->pu32OutputPortsSequenceNumber)
        {
            DBG_ERR(2064, "pu32OutputPortsSequenceNumber malloc failed!\n");
            CamOsRwsemDownWrite(&gp_miSysDevPassIdrRWLock);
            CamOsIdrRemove(&gp_miSysDevPassIdr, pstDevPass->s32DevPassIdr);
            CamOsRwsemUpWrite(&gp_miSysDevPassIdrRWLock);
            return MI_ERR_SYS_FAILED;
        }
    }
    CamOsMemcpy(&pstDevPass->stPassOpsInfo, pstDevPassOps, sizeof(mi_sys_DevPassOpsInfo_t));
    CamOsConditionInit(&pstDevPass->pstInputThreadWaitqueue);
    CamOsConditionInit(&pstDevPass->pstOutputThreadWaitqueue);
    CamOsConditionInit(&pstDevPass->pstInputBufMonitorWaitqueue);
    CamOsConditionInit(&pstDevPass->pstDirectbuftaskWaitqueue);
    CamOsConditionInit(&pstDevPass->pstDevConfigSyncWaitqueue);
    CamOsConditionInit(&pstDevPass->pstDevNotifyResetWaitqueue);
    CamOsTsemInit(&pstDevPass->pstInputTaskSemlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->stInputWorkingTasklist);
    CamOsTsemInit(&pstDevPass->pstLazzyRewindInputtaskSemlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->stLazzyRewindInputtaskList);
    CamOsTsemInit(&pstDevPass->pstOutputTaskSemlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->stOutputWorkingTasklist);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->stOutputFinishedTasklist);
    CamOsTsemInit(&pstDevPass->pstInputWorkingQueueSemlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->stCurWorkingInputQueue);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->stDirectInputQueue);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->stListAsyncOutputNotAllowFreeze);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->stListMainWorkerNotAllowFreeze);
    CamOsTsemInit(&pstDevPass->pstSyncDevSemlock, 1);
    CamOsTsemInit(&pstDevPass->pstPmStatusSemlock, 1);
    CamOsAtomicSet(&pstDevPass->stAtomPmIoctlWakeCnt, 0);
    pstDevPass->pstLastCmdQ = NULL;
    DBG_KMSG(2098, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%px]\n", __FUNCTION__, 2098, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
             pstDevPass->u8PassId, pstDevPass->pstLastCmdQ);
    MI_SYS_INFERGRAPH_InitDevPassDAGInfo(pstDevPass);
    DBG_KMSG(2112, "mod%u dev%u pass%u devPass create successfully\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
    DBG_EXIT_OK(2114, "");
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_DeInitDevPass(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_SYS_IMPL_ModDev_t *pstModDev)
{
    MI_U8 u8PassId;

    MI_SYS_BUG_ON(2122, !pstDevPass || !pstModDev);
    MI_SYS_BUG_ON(2123, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2124, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2125, pstDevPass->pstModDev != pstModDev);
    u8PassId = pstDevPass - pstModDev->pstDevPasses;
    MI_SYS_BUG_ON(2128, u8PassId >= MI_SYS_MAX_PASS_CNT);
    MI_SYS_BUG_ON(2129, pstDevPass->u8PassId != u8PassId);
    MI_SYS_INFERGRAPH_DeInitDevPassDAGInfo(pstDevPass);
    if (pstDevPass->u8OutputPortNum)
        CamOsMemRelease(pstDevPass->pu32OutputPortsSequenceNumber);
    MI_SYS_BUG_ON(2137, !CAM_OS_LIST_EMPTY(&pstDevPass->stLazzyRewindInputtaskList));
    MI_SYS_BUG_ON(2138, !CAM_OS_LIST_EMPTY(&pstDevPass->stInputWorkingTasklist));
    MI_SYS_BUG_ON(2139, !CAM_OS_LIST_EMPTY(&pstDevPass->stOutputWorkingTasklist));
    MI_SYS_BUG_ON(2140, !CAM_OS_LIST_EMPTY(&pstDevPass->stOutputFinishedTasklist));
    MI_SYS_BUG_ON(2141, !CAM_OS_LIST_EMPTY(&pstDevPass->stCurWorkingInputQueue));
    MI_SYS_BUG_ON(2142, !CAM_OS_LIST_EMPTY(&pstDevPass->stDirectInputQueue));
    CamOsConditionDeinit(&pstDevPass->pstDirectbuftaskWaitqueue);
    CamOsConditionDeinit(&pstDevPass->pstInputThreadWaitqueue);
    CamOsConditionDeinit(&pstDevPass->pstOutputThreadWaitqueue);
    CamOsConditionDeinit(&pstDevPass->pstInputBufMonitorWaitqueue);
    CamOsConditionDeinit(&pstDevPass->pstDevConfigSyncWaitqueue);
    CamOsConditionDeinit(&pstDevPass->pstDevNotifyResetWaitqueue);
    CamOsTsemDeinit(&pstDevPass->pstSyncDevSemlock);
    CamOsTsemDeinit(&pstDevPass->pstInputTaskSemlock);
    CamOsTsemDeinit(&pstDevPass->pstLazzyRewindInputtaskSemlock);
    CamOsTsemDeinit(&pstDevPass->pstOutputTaskSemlock);
    CamOsTsemDeinit(&pstDevPass->pstInputWorkingQueueSemlock);
    CamOsTsemDeinit(&pstDevPass->pstPmStatusSemlock);
    DBG_KMSG(2158, "mod%d dev%d pass%d dev pass destroy successfully\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
    CamOsMemset(pstDevPass, 0x27, sizeof(MI_SYS_IMPL_DevPass_t));
    DBG_KMSG(2161, "end\n");
    DBG_EXIT_OK(2172, "");
    return MI_SUCCESS;
}

static void _MI_SYS_IMPL_DeinitChannel(MI_SYS_IMPL_DevChn_t *pstDevChn)
{
    MI_S8 s8PassId;
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;

    MI_SYS_BUG_ON(2182, !pstDevChn);
    MI_SYS_BUG_ON(2183, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    pstModDev = pstDevChn->pstModDev;
    MI_SYS_BUG_ON(2186, !pstModDev);
    MI_SYS_BUG_ON(2187, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    for (s8PassId = pstModDev->u8DevPassNum - 1; s8PassId >= 0; s8PassId--)
    {
        pstChnPass = &pstDevChn->pastChnPass[s8PassId];
        MI_SYS_BUG_ON(2192, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        _MI_SYS_IMPL_DeInitChnPass(pstChnPass, pstDevChn);
    }
    if (pstDevChn->pastChnPass)
        CamOsMemRelease(pstDevChn->pastChnPass);
    if (pstDevChn->pu8MMAHeapName)
        CamOsMemRelease(pstDevChn->pu8MMAHeapName);
    DBG_KMSG(2206, "mod%u dev%d chn%d\n", pstModDev->eModuleId, pstModDev->u8DevId, pstDevChn->u16ChannelId);
    CamOsMemset(pstDevChn, 0x26, sizeof(MI_SYS_IMPL_DevChn_t));
    DBG_KMSG(2208, "end\n");
}

static MI_S32 _MI_SYS_IMPL_InitChannel(MI_SYS_IMPL_DevChn_t *pstDevChn, MI_SYS_IMPL_ModDev_t *pstModDev, mi_sys_ModuleDevInfo_t *pstModuleInfo)
{
    MI_U8 u8PassId;
    MI_S32 s32Ret;

    MI_SYS_BUG_ON(2216, !pstDevChn || !pstModDev || !pstModuleInfo);
    DBG_ENTER(2218, "");
    pstDevChn->pstModDev = pstModDev;
    pstDevChn->pastChnPass = CamOsMemAlloc(pstModDev->u8DevPassNum * sizeof(MI_SYS_IMPL_ChnPass_t));
    if (!pstDevChn->pastChnPass)
    {
        DBG_ERR(2222, "pastChnPass malloc failed!\n");
        return MI_ERR_SYS_NOMEM;
    }
    for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
    {
        s32Ret = _MI_SYS_IMPL_InitChnPass(pstDevChn, u8PassId, pstModuleInfo);
        if (s32Ret)
        {
            while (u8PassId--)
                _MI_SYS_IMPL_DeInitChnPass(&pstDevChn->pastChnPass[u8PassId], pstDevChn);
            CamOsMemRelease(pstDevChn->pastChnPass);
            return s32Ret;
        }
    }
    pstDevChn->pu8MMAHeapName = NULL;
    pstDevChn->u32MagicNumber = __MI_SYS_DEVCHN_MAGIC_NUM__;
    pstDevChn->s32Pid = -1;
    CamOsAtomicSet(&pstDevChn->stAtomChnIsrDone, 0);
    CamOsAtomicSet(&pstDevChn->stAtomChnUsdCurrentBufSize, 0);
    CamOsAtomicSet(&pstDevChn->stAtomChnUsdPeakBufSize, 0);
    pstDevChn->u32VirtRunCount = 2;
    pstDevChn->bChnEnable = FALSE;
    DBG_EXIT_OK(2239, "");
    return MI_SUCCESS;
}

static MI_SYS_IMPL_InputPort_t *_MI_SYS_IMPL_GetInputPortInfo(MI_SYS_ChnPort_t *pstChnPort)
{
    MI_SYS_IMPL_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_U8 u8PassId;
    MI_U8 u8PortId;

    MI_SYS_BUG_ON(2251, !pstChnPort);
    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_ModDev_t, stListModDev);
        MI_SYS_BUG_ON(2257, pstModDev->u8DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(2258, pstModDev->u8DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(2261, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
        MI_SYS_BUG_ON(2262, pstModDev->u8DevPassNum > MI_SYS_MAX_PASS_CNT);
        DBG_INFO(2263, " found pstModDev[%d,%u], want pstChnPort[%d,%u]\n", pstModDev->eModuleId, pstModDev->u8DevId, pstChnPort->eModId, pstChnPort->u32DevId);
        if (pstModDev->eModuleId == pstChnPort->eModId && pstModDev->u8DevId == pstChnPort->u32DevId)
        {
            if (pstChnPort->u32PortId >= pstModDev->u8DevInputPortNum || pstChnPort->u32ChnId >= pstModDev->u16DevChnNum)
                break;
            if (pstModDev->astModuleDevOps.onGetInterBindInputPortPassId)
            {
                if (pstModDev->astModuleDevOps.onGetInterBindInputPortPassId(pstModDev, pstChnPort, &u8PassId, &u8PortId, pstModDev->pUsrData))
                    break;
                MI_SYS_BUG_ON(2281, u8PassId >= pstModDev->u8DevPassNum);
                MI_SYS_BUG_ON(2282, u8PortId >= pstModDev->pstDevPasses[u8PassId].u8InputPortNum);
            }
            else
            {
                u8PassId = 0;
                u8PortId = pstChnPort->u32PortId;
            }
            pstInputPort = &pstModDev->astDevChn[pstChnPort->u32ChnId].pastChnPass[u8PassId].pstInputPorts[u8PortId];
            if (pstInputPort)
                goto exit;
            break;
        }
    }
    DBG_WRN(2302, "not found [eModId %d,u8DevId %u]\n", pstChnPort->eModId, pstChnPort->u32DevId);
    pstInputPort = NULL;

exit:
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    return pstInputPort;
}

MI_SYS_IMPL_OutputPort_t *MI_SYS_IMPL_GetOutputPortInfo(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bNeedDefaultPrint)
{
    MI_SYS_IMPL_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_U8 u8PassId;
    MI_U8 u8PortId;

    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_ModDev_t, stListModDev);
        MI_SYS_BUG_ON(2321, pstModDev->u8DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(2322, pstModDev->u8DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(2325, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
        MI_SYS_BUG_ON(2326, pstModDev->u8DevPassNum > MI_SYS_MAX_PASS_CNT);
        if (pstModDev->eModuleId == pstChnPort->eModId && pstModDev->u8DevId == pstChnPort->u32DevId)
        {
            if (pstChnPort->u32PortId >= pstModDev->u8DevOutputPortNum || pstChnPort->u32ChnId >= pstModDev->u16DevChnNum)
                break;
            if (pstModDev->astModuleDevOps.onGetInterBindOutputPortPassId)
            {
                if (pstModDev->astModuleDevOps.onGetInterBindOutputPortPassId(pstModDev, pstChnPort, &u8PassId, &u8PortId, pstModDev->pUsrData))
                    break;
                MI_SYS_BUG_ON(2344, u8PassId >= pstModDev->u8DevPassNum);
                MI_SYS_BUG_ON(2345, u8PortId >= pstModDev->u8DevOutputPortNum);
            }
            else
            {
                u8PassId = pstModDev->u8DevPassNum - 1;
                u8PortId = pstChnPort->u32PortId;
            }
            MI_SYS_BUG_ON(2358, u8PortId >= pstModDev->pstDevPasses[u8PassId].u8OutputPortNum);
            pstOutputPort = &pstModDev->astDevChn[pstChnPort->u32ChnId].pastChnPass[u8PassId].pstOutputPorts[u8PortId];
            if (pstOutputPort)
                goto exit;
            break;
        }
    }
    if (bNeedDefaultPrint)
        DBG_WRN(2365, "not found [eModId %d,u8DevId %u, chnID=%u, outputPortId=%u]\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                pstChnPort->u32PortId);
    pstOutputPort = NULL;

exit:
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    return pstOutputPort;
}

MI_SYS_IMPL_ModDev_t *MI_SYS_IMPL_GetModDevInfoById(MI_ModuleId_e eModId, MI_U8 u8DevId)
{
    struct CamOsListHead_t *pos;
    MI_SYS_IMPL_ModDev_t *pListCurDev;
    MI_SYS_IMPL_ModDev_t *pstModDev = NULL;

    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList)
    {
        pListCurDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_IMPL_ModDev_t, stListModDev);
        MI_SYS_BUG_ON(2383, pListCurDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        if (pListCurDev->eModuleId == eModId && pListCurDev->u8DevId == u8DevId)
        {
            pstModDev = pListCurDev;
            break;
        }
    }
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    return pstModDev;
}

void MI_SYS_IMPL_ResetChn(struct MI_SYS_IMPL_ChnPass_s *pstChnPass)
{
    MI_SYS_BUG_ON(2396, !pstChnPass);
    MI_SYS_BUG_ON(2397, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    CamOsMemset(pstChnPass->au32PreTaskCnt, 0, sizeof(pstChnPass->au32PreTaskCnt));
    CamOsMemset(pstChnPass->au32EnqTaskCnt, 0, sizeof(pstChnPass->au32EnqTaskCnt));
    CamOsMemset(pstChnPass->au32CheckInputTaskCnt, 0, sizeof(pstChnPass->au32CheckInputTaskCnt));
    CamOsMemset(pstChnPass->au32CheckOutputTaskCnt, 0, sizeof(pstChnPass->au32CheckOutputTaskCnt));
    CamOsMemset(pstChnPass->au32DeqInputTaskCnt, 0, sizeof(pstChnPass->au32DeqInputTaskCnt));
    CamOsMemset(pstChnPass->au32DeqOutputTaskCnt, 0, sizeof(pstChnPass->au32DeqOutputTaskCnt));
    pstChnPass->u32BarrierTaskCnt = 0;
}

MI_SYS_IMPL_DevChn_t *MI_SYS_IMPL_GetDevChnInfo(MI_VIRTx2 v2BufInfo)
{
    if (v2BufInfo)
    {
        MI_U8 u8ChnId;
        MI_SYS_IMPL_ModDev_t *pstModDev;

        if (!((MI_SYS_IMPL_BufFieldInfo_t *)&v2BufInfo)->bChnBuf)
            return NULL;
        MI_SYS_BUG_ON(2419, ((MI_SYS_IMPL_BufFieldInfo_t *)&v2BufInfo)->mMagicNum != __MI_SYS_BUFINFO_MAGIC_NUM__);
        u8ChnId = ((MI_SYS_IMPL_BufFieldInfo_t *)&v2BufInfo)->mChnId;
        pstModDev = (MI_SYS_IMPL_ModDev_t *)((MI_SYS_IMPL_BufFieldInfo_t *)&v2BufInfo)->mModDev;
        if (pstModDev && u8ChnId < pstModDev->u16DevChnNum)
            return &pstModDev->astDevChn[u8ChnId];
    }
    return NULL;
}

static MI_SYS_BUF_Ref_t *_MI_SYS_IMPL_UserGetOutputPortBuf(MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_BUF_Ref_t *pstRetBufRef;

    MI_SYS_BUG_ON(2437, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    if (!MI_SYS_PASS_IsOutputPortEnabled(pstOutputPort))
        return NULL;
    pstBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstOutputPort->stUsrGetFifoBufQueue);
    if (!pstBufRef)
        return NULL;
    pstRetBufRef = MI_SYS_BUF_DupBufref(pstBufRef, _MI_SYS_IMPL_OutputUsrBufOnBufRefRelFunc, pstOutputPort,
                                        pstOutputPort->pstChnPass->pstDevChn->u16ChannelId);
    if (pstRetBufRef)
        CamOsAtomicIncReturn(&pstOutputPort->stAtomUsrLockedBufCnt);
    MI_SYS_BUF_ReleaseBufref(pstBufRef);
    return pstRetBufRef;
}

static MI_S32 _MI_SYS_IMPL_MemCacheCreate(void)
{
    CamOsMemCacheCreate(&gp_miSysBufrefCachep, "gp_miSysBufrefCachep", sizeof(MI_SYS_BUF_Ref_t), TRUE);
    CamOsMemCacheCreate(&gp_miSysInputtaskinfoCachep, "mi_sys_internal_inputtaskinfo_cachep", sizeof(MI_SYS_IMPL_InternalChnInputTaskInfo_t), TRUE);
    CamOsMemCacheCreate(&gp_miSysBufAllocationCachep, "gp_miSysBufAllocationCachep", sizeof(mi_sys_BufferAllocation_t), TRUE);
    CamOsMemCacheCreate(&gp_miSysOutputtaskinfoCachep, "mi_sys_internal_outputtaskinfo_cachep", sizeof(MI_SYS_IMPL_InternalChnOutputTaskInfo_t), TRUE);
    CamOsMemCacheCreate(&gp_miSysMmaAllocationCachep, "gp_miSysMmaAllocationCachep", sizeof(MI_SYS_MMA_BufAllocation_t), TRUE);
    CamOsMemCacheCreate(&gp_miSysChunkCachep, "gp_miSysChunkCachep", sizeof(MI_SYS_CHUNK_Info_t), TRUE);
    CamOsMemCacheCreate(&gp_miSysCustAllocationCachep, "mi_sys_cust_allocation_cachep", sizeof(MI_SYS_ADAPTOR_BufAllocation_t), TRUE);
    CamOsMemCacheCreate(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, "mi_sys_bufhandle_cachep", sizeof(MI_SYS_IMPL_BufHandleIdrData_t), TRUE);
    CamOsMemCacheCreate(&gp_miSysRingpoolRecordCachep, "mi_sys_ringpool_record_cachep", sizeof(MI_SYS_RINGPOOL_Record_t), TRUE);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_MemCacheDestroy(void)
{
    CamOsMemCacheDestroy(&gp_miSysBufrefCachep);
    CamOsMemCacheDestroy(&gp_miSysBufAllocationCachep);
    CamOsMemCacheDestroy(&gp_miSysInputtaskinfoCachep);
    CamOsMemCacheDestroy(&gp_miSysOutputtaskinfoCachep);
    CamOsMemCacheDestroy(&gp_miSysMmaAllocationCachep);
    CamOsMemCacheDestroy(&gp_miSysChunkCachep);
    CamOsMemCacheDestroy(&gp_miSysCustAllocationCachep);
    CamOsMemCacheDestroy(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep);
    CamOsMemCacheDestroy(&gp_miSysRingpoolRecordCachep);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_MmaHeapInit(void)
{
    int j;
    MI_SYS_MMA_Allocator_t *pmmaAllocator;

    for (j = 0; j < sgs_driver_boot_mma_buffer_num; j++)
    {
        if (mma_config[j].size == 0)
            continue;
        CamOsPrintf("%s,miu=%d,sz=%lx,reserved_start=%lx\n", mma_config[j].name, mma_config[j].miu, mma_config[j].size, (unsigned long)mma_config[j].reserved_start);
        if (mma_config[j].reserved_start == INVALID_PHY_ADDR)
        {
            CamOsPrintf("fail,error,reserved size is not 0,but reserved_start is INVALID_PHY_ADDR,may memblock_find_in_range fail\n");
            return MI_ERR_SYS_FAILED;
        }
        MI_SYS_BUG_ON(2571, mma_config[j].reserved_start % 4096);
        pmmaAllocator = MI_SYS_MMA_AllocatorCreate(mma_config[j].name, mma_config[j].reserved_start, mma_config[j].size);
        if (!pmmaAllocator)
        {
            CamOsPrintf("mi_sys_mma_allocator_create fail \n");
            return MI_ERR_SYS_NOMEM;
        }
        CamOsTsemDown(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
        CAM_OS_LIST_ADD_TAIL(&pmmaAllocator->stList, &g_mmaHeapList);
        CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
        if (g_stMiSysModParam.bEnableMiuProtect)
            MI_SYS_BUG_ON(2598, MI_SYS_MPROTECT_DeleteKRange(pmmaAllocator->phyHeapBaseCpuBusAddr, pmmaAllocator->vLength));
        CamOsPrintf("mi_sys_mma_allocator_create success, heap_base_addr=%llx length=%lx \n", pmmaAllocator->phyHeapBaseCpuBusAddr, pmmaAllocator->vLength);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_SuitHeapBaseAddrForDevice(MI_U64 u64AddrRange, MI_PHY *pphyBaseAddr)
{
    MI_SYS_MMA_Allocator_t *pstMmaAllocator;
    MI_SYS_MMA_Allocator_t *pstBestSuitAllocator = NULL;
    struct CamOsListHead_t *pos, *q;

    if (!pphyBaseAddr)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    CamOsTsemDown(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_CONTAINER_OF(pos, MI_SYS_MMA_Allocator_t, stList);
        if (pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ || CAM_OS_LIST_EMPTY(&pstMmaAllocator->stList))
        {
            DBG_ERR(2637, "pstMmaAllocator Invalid \n");
            CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
            return MI_ERR_SYS_UNEXIST;
        }
        if (!CamOsStrncmp("imi_mma_heap", pstMmaAllocator->au8HeapName, CamOsStrlen(pstMmaAllocator->au8HeapName))
            || !CamOsStrncmp("mma_heap_codec", pstMmaAllocator->au8HeapName, CamOsStrlen(pstMmaAllocator->au8HeapName))
            || !CamOsStrncmp("mma_heap_ipu", pstMmaAllocator->au8HeapName, CamOsStrlen(pstMmaAllocator->au8HeapName))
            || !CamOsStrncmp("mma_heap_dsp", pstMmaAllocator->au8HeapName, CamOsStrlen(pstMmaAllocator->au8HeapName)))
            continue;
        if (!pstBestSuitAllocator)
        {
            pstBestSuitAllocator = pstMmaAllocator;
            continue;
        }
        if (pstMmaAllocator->vLength == u64AddrRange)
        {
            pstBestSuitAllocator = pstMmaAllocator;
            break;
        }
        if (u64AddrRange > pstBestSuitAllocator->vLength)
        {
            if (u64AddrRange > pstMmaAllocator->vLength)
            {
                if (pstMmaAllocator->vLength > pstBestSuitAllocator->vLength)
                    pstBestSuitAllocator = pstMmaAllocator;
            }
            else if (u64AddrRange < pstMmaAllocator->vLength)
            {
                pstBestSuitAllocator = pstMmaAllocator;
            }
        }
        else if (u64AddrRange < pstBestSuitAllocator->vLength && u64AddrRange < pstMmaAllocator->vLength
                 && pstMmaAllocator->vLength < pstBestSuitAllocator->vLength)
        {
            pstBestSuitAllocator = pstMmaAllocator;
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    if (!pstBestSuitAllocator)
    {
        DBG_ERR(2678, "can not find pstBestSuitAllocator!!! \n");
        return MI_ERR_SYS_UNEXIST;
    }
    *pphyBaseAddr = CamOsMemPhysToMiu(pstBestSuitAllocator->phyHeapBaseCpuBusAddr);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_MmaHeapExit(void)
{
    MI_SYS_MMA_Allocator_t *pst_mma_allocator;
    struct CamOsListHead_t *pos, *q;

    CamOsTsemDown(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pst_mma_allocator = CAM_OS_CONTAINER_OF(pos, MI_SYS_MMA_Allocator_t, stList);
        MI_SYS_BUG_ON(2698, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        MI_SYS_BUG_ON(2699, CAM_OS_LIST_EMPTY(&pst_mma_allocator->stList));
        if (CamOsStrncmp("imi_mma_heap", pst_mma_allocator->au8HeapName, CamOsStrlen(pst_mma_allocator->au8HeapName)))
            MI_SYS_BUG_ON(2705, MI_SYS_MPROTECT_AddKRange(pst_mma_allocator->phyHeapBaseCpuBusAddr, pst_mma_allocator->vLength));
        MI_SYS_BUG_ON(2708, MI_SYS_MMA_AllocatorDestory(pst_mma_allocator));
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    return MI_SUCCESS;
}

static MI_SYS_BUF_Ref_t *_MI_SYS_IMPL_UserGetInputPortBuf(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_BufConf_t *pstBufConfig, MI_S32 s32TimeOutMs)
{
    mi_sys_BufferAllocation_t *pBufAllocation;
    MI_SYS_BUF_Ref_t *pstBufRef = NULL;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtraConf = {0};

    DBG_ENTER(2723, "");
    MI_SYS_BUG_ON(2725, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!MI_SYS_PASS_IsInputPortEnabled(pstInputPort))
    {
        DBG_WRN(2728, "Input port(%d , %d , %d) is diabled\n", pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId);
        return NULL;
    }
    if (s32TimeOutMs < 0)
        s32TimeOutMs = 20;
    CamOsConditionTimedWait(&pstInputPort->pstInputBufCntWaitqueue,
                            CamOsAtomicRead(&pstInputPort->stAtomUsrLockedInjectBufCnt) + CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueueInjectBufCnt) < 4,
                            s32TimeOutMs);
    if (CamOsAtomicRead(&pstInputPort->stAtomUsrLockedInjectBufCnt) + CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueueInjectBufCnt) >= 4)
        return NULL;

    stFrameBufExtraConf.u16BufHAlignment = pstInputPort->stInputBufExtraConf.u16BufHAlignment;
    stFrameBufExtraConf.u16BufVAlignment = pstInputPort->stInputBufExtraConf.u16BufVAlignment;
    stFrameBufExtraConf.u16BufChromaAlignment = pstInputPort->stInputBufExtraConf.u16BufChromaAlignment;
    stFrameBufExtraConf.u16BufCompressAlignment = pstInputPort->stInputBufExtraConf.u16BufCompressAlignment;
    stFrameBufExtraConf.u16BufExtraSize = pstInputPort->stInputBufExtraConf.u16BufExtraSize;
    stFrameBufExtraConf.bClearPadding = pstInputPort->stInputBufExtraConf.bClearPadding;
    MI_SYS_PASS_SetBufClearFlag(&stFrameBufExtraConf, pstInputPort->bClearWholeBuf);

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META)
        return NULL;
    if (pstInputPort->pstCusBufAllocator)
    {
        pBufAllocation = pstInputPort->pstCusBufAllocator->pstOps->alloc(pstInputPort->pstCusBufAllocator, (char *)pstInputPort->u8PortBufName, pstBufConfig,
                                                                      &stFrameBufExtraConf, NULL);
        if (!pBufAllocation)
            return NULL;
        pstBufRef = MI_SYS_BUF_CreateBufref(pBufAllocation, pstBufConfig, _MI_SYS_IMPL_UserPutInputPortBufRefCB, pstInputPort,
                                            pstInputPort->pstChnPass->pstDevChn->u16ChannelId);
        if (!pstBufRef)
        {
            pBufAllocation->stOps.OnRelease(pBufAllocation);
            return NULL;
        }
    }
    else
    {
        pstBufRef = MI_SYS_PASS_AllocBufDefaultPolicy(pstInputPort->pstChnPass->pstDevChn, pstBufConfig, &stFrameBufExtraConf,
                                                      _MI_SYS_IMPL_UserPutInputPortBufRefCB, pstInputPort, pstInputPort->u8PortBufName);
        if (!pstBufRef)
            return NULL;
    }
    MI_SYS_BUG_ON(2820, pstBufRef->onRelCB != _MI_SYS_IMPL_UserPutInputPortBufRefCB);
    CamOsAtomicIncReturn(&pstInputPort->stAtomUsrLockedInjectBufCnt);
    return pstBufRef;
}

static void *_MI_SYS_IMPL_UserPictureWorkerThread(void *pData)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData = (MI_SYS_IMPL_BufHandleIdrData_t *)pData;
    MI_SYS_IMPL_InputPort_t *pstInputPort;

    MI_SYS_BUG_ON(2831, !pstHandleData || pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT);
    pstInputPort = (MI_SYS_IMPL_InputPort_t *)pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(2834, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_SetFreezable();
    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        if (CamOsAtomicRead(&pstHandleData->pstUserPictureWorkThreadInfo->stAtomEnable) && CamOsAtomicRead(&pstHandleData->pstUserPictureWorkThreadInfo->stAtomWakeUp))
        {
            if (g_bStrSuspendPreparing == TRUE && !MI_SYS_TryToFreeze())
            {
                DBG_INFO(2846, "try_to_freeze UserPictureWorkerThread fail, retry again!!!\n");
                CamOsThreadSchedule(TRUE, 10);
                continue;
            }
            CamOsAtomicSet(&pstHandleData->pstUserPictureWorkThreadInfo->stAtomWakeUp, FALSE);
            pstHandleData->pstBufRef->bufinfo.u32SequenceNumber = -1;
            pstHandleData->pstBufRef->bufinfo.u32SequenceNumber = -1;
            pstHandleData->pstBufRef->bufinfo.u32GlobalSequenceNumber = -1;
            pstHandleData->pstBufRef->u32InferFrameNumber = -1;
            MI_SYS_IMPL_GetCurPts(&pstHandleData->pstBufRef->bufinfo.u64Pts);
            pstHandleData->pstBufRef->stChnPipeLatency.s64TaskBufContentTimeStampInNS = _mi_sys_GetBootTimeInNs();
            if (pstInputPort->pstBindPeerOutputPort)
                DBG_ERR(2863, "input port already bind (%d %d %d)\n", pstInputPort->pstDevPass->pstModDev->eModuleId,
                        pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId);
            else
                MI_SYS_PASS_EnqueueBufToInputPort(NULL, pstHandleData->pstBufRef, pstInputPort, NULL, TRUE);
        }
        CamOsConditionTimedWait(&pstHandleData->pstUserPictureWorkThreadInfo->pstUserPictureThreadWaitqueue,
                                CamOsAtomicRead(&pstHandleData->pstUserPictureWorkThreadInfo->stAtomWakeUp), 100);
    }
    return NULL;
}

static MI_S32 _MI_SYS_IMPL_ParseMiuprotectFile(void)
{
    CamFsFd fd;
    MI_S32 ret;
    unsigned char uclength = 0;
    char *dString[16];
    char *ps8After = NULL;
    char *pMiuProtect = NULL;
    char *pBuf;
    char strPathDef[sizeof(g_stMiSysModParam.au8DefaultConfigPath) + sizeof("miuprotect.txt")] = "\0";

    pMiuProtect = CamOsMemAlloc(100);
    if (!pMiuProtect)
    {
        DBG_ERR(2916, "_MI_SYS_IMPL_ParseMiuprotectFile malloc failed!\n");
        return MI_ERR_SYS_FAILED;
    }
    pBuf = pMiuProtect;
    CamOsMemset(pMiuProtect, 0, 100);
    if (CamOsStrncmp(g_stMiSysModParam.au8DefaultConfigPath, "ABABABABABABABABABAB", sizeof("ABABABABABABABABABAB")))
        CamOsMemcpy(strPathDef, g_stMiSysModParam.au8DefaultConfigPath, CamOsStrlen(g_stMiSysModParam.au8DefaultConfigPath) + 1);
    else
        CamOsMemcpy(strPathDef, "/config/", 8);
    CamOsStrcat(strPathDef, "miuprotect.txt");
    ret = CamFsOpen(&fd, strPathDef, CAM_FS_O_RDONLY, 0644);
    if (ret)
    {
        DBG_INFO(2938, "read miuprotect.txt failed! The miu whitelist will use default values.\n");
        goto exit;
    }
    ret = CamFsRead(fd, pMiuProtect, 99);
    CamFsClose(fd);
    if (ret <= 0)
    {
        DBG_ERR(2947, "read miuprotect.txt failed!\n");
        goto exit;
    }
    while ((dString[uclength] = CamOsStrsep(&pMiuProtect, ",")) != NULL)
    {
        g_miuProtectSetValue[uclength] = CamOsStrtoul(dString[uclength], &ps8After, 0);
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
    CamOsDramInfo_t stDramInfo = {0};

    if (!lx_mem_size)
        DBG_ERR(2979, "LX MEM length is not set in cmdline...\n");
    if (CamOsDramInfo(&stDramInfo) == CAM_OS_OK)
    {
        if (lx_mem_size > stDramInfo.nBytes)
            DBG_ERR(2986, "LX setting(0x%llx) is larger than dram size(0x%llx).\n", lx_mem_size, stDramInfo.nBytes);
    }
    else
    {
        DBG_WRN(2991, "cannot get dram info.\n");
    }
}

MI_S32 MI_SYS_IMPL_Init(void)
{
    MI_S32 ret = MI_SUCCESS;
    int j;
    MI_SYS_Version_t miVersion;

    DBG_ENTER(3007, "");
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(3008, "MI_SYS_IMPL_Init");
    MI_SYS_MODPARAM_Init();
    if (g_stMiSysModParam.u32MemAllocAlignSize < 64)
        g_stMiSysModParam.u32MemAllocAlignSize = 64;
    if (!g_sysInitCount)
    {
        CamOsTsemInit(&gp_miSysGlobalSysInit, 1);
        CamOsTsemInit(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock, 1);
        CamOsTsemInit(&gp_miSysUserMapHashSemphore, 1);
        CamOsTsemInit(&g_stMiSysModRefDbgParam.pstMmaListSemlock, 1);
        CamOsMutexInit(&gp_miSysMmaHeapPhyHashMutexLock);
        CamOsRwsemInit(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
        CamOsMutexInit(&gp_miSysBufHandleIdrMutex);
        CamOsIdrInitEx(&gp_miSysBufHandleIdr, 0x4000);
        CamOsTsemInit(&gp_miHwTimerTsem, 1);
        CamOsRwsemInit(&gp_miSysDevPassIdrRWLock);
        CamOsIdrInitEx(&gp_miSysDevPassIdr, 0x400);
    }
    CamOsTsemDown(&gp_miSysGlobalSysInit);
    if (!g_sysInitCount)
    {
        CamOsSpinInit(&gp_miHwTimerSpinlock);
        CAM_OS_INIT_LIST_HEAD(&g_stMiSysModRefDbgParam.stMiSysGlobalDevList);
        for (j = 0; j < E_MI_MODULE_ID_MAX; j++)
        {
            CAM_OS_INIT_LIST_HEAD(&g_miSysModulePriMmaHeapDevList[j]);
            CamOsMutexInit(&gp_miSysModulePriMmaHeapDevListMute[j]);
            CAM_OS_INIT_LIST_HEAD(&g_miSysModuleOutputPriMmaHeapDevList[j]);
            CamOsMutexInit(&gp_miSysModuleOutputPriMmaHeapDevListMute[j]);
        }
        CAM_OS_INIT_LIST_HEAD(&g_miSysUserGetbufInfoList);
        CamOsMutexInit(&gp_miSysUserGetbufInfoListMute);
        MI_SYS_PM_Init();
        MI_SYS_PASS_Init();
        _MI_SYS_IMPL_MemCacheCreate();
        if (drv_miu_init())
        {
            DBG_EXIT_ERR(3061, "drv_miu_init FAIL \n");
            ret = MI_ERR_SYS_FAILED;
            goto exit;
        }
        if (_MI_SYS_IMPL_ParseMiuprotectFile())
        {
            gp_kernelProtectClientId = drv_miu_protect_default_kernel_whitelist();
            g_kprotectEnabled = 1;
        }
        else
        {
            g_kprotectEnabled = 0;
            gp_kernelProtectClientId = g_miuProtectSetValue;
        }
        if (g_stMiSysModParam.bEnableMiuProtect)
        {
            MI_SYS_MPROTECT_InitGlobMiuKranges();
            DBG_INFO(3081, "debgug:MI_SYS_MPROTECT_InitGlobMiuKranges done\n");
        }
        _MI_SYS_IMPL_CheckLXMEMLen();
        ret = _MI_SYS_IMPL_MmaHeapInit();
        if (ret)
        {
            DBG_EXIT_ERR(3093, "mma heap init fail\n");
            goto exit;
        }
        if (!g_stMiSysModRefDbgParam.bEnableMiuPanic)
            drv_miu_protect_set_panic(FALSE);
        MI_SYS_CMDQ_InitMmapInfo();
        MI_SYS_PROC_DebugRegister();
        MI_SYS_IMPL_InitPmNotify();
        MI_SYS_IMPL_GetVersion(&miVersion);
        CamOsPrintf(KERN_DEBUG "%s\n", miVersion.u8Version);
    }
    g_sysInitCount++;
    DBG_INFO(3131, "g_sysInitCount:%d\n", g_sysInitCount);
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(3132, "MI_SYS_IMPL_Init end");
    DBG_EXIT_OK(3134, "");

exit:
    CamOsTsemUp(&gp_miSysGlobalSysInit);
    return ret;
}

static void _MI_SYS_IMPL_StopRemainingDevs(void)
{
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_SYS_IMPL_ModDev_t *pstNext;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstModDev, pstNext, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList, stListModDev)
    {
        if (pstModDev->eModuleId == E_MI_MODULE_ID_SYS)
            continue;
        CamOsPrintf("mi_sys: mod%d dev%d is still busy, its threads are stopped and its memory is lost\n", pstModDev->eModuleId, pstModDev->u8DevId);
        MI_SYS_PROC_DevCommonUnReg(pstModDev);
        _MI_SYS_IMPL_DestroyDevPassThread(pstModDev);
        CamOsRwsemDownWrite(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
        CAM_OS_LIST_DEL(&pstModDev->stListModDev);
        CamOsRwsemUpWrite(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    }
}

MI_S32 MI_SYS_IMPL_Exit(void)
{
    MI_S32 ret = MI_SUCCESS;
    int j;

    DBG_ENTER(3144, "");
    CamOsTsemDown(&gp_miSysGlobalSysInit);
    if (g_sysInitCount == 1)
    {
        ret = MI_SYS_IMPL_CheckExitReady();
        if (ret)
        {
            DBG_ERR(3153, "MI_SYS_IMPL_CheckExitReady fail\n");
            _MI_SYS_IMPL_StopRemainingDevs();
        }
        MI_SYS_IMPL_DeInitPmNotify();
        MI_SYS_CMDQ_ExitMmapInfo();
        MI_SYS_PROC_DebugUnRegister();
        if (!ret)
            _MI_SYS_IMPL_MmaHeapExit();
        MI_SYS_MPROTECT_ExitGlobMiuKranges();
        if (!ret)
            _MI_SYS_IMPL_MemCacheDestroy();
        for (j = 0; j < E_MI_MODULE_ID_MAX; j++)
        {
            CamOsMutexDestroy(&gp_miSysModulePriMmaHeapDevListMute[j]);
            CamOsMutexDestroy(&gp_miSysModuleOutputPriMmaHeapDevListMute[j]);
        }
        MI_SYS_TIMER_Deinit();
        CamOsIdrDestroy(&gp_miSysBufHandleIdr);
        CamOsMutexDestroy(&gp_miSysBufHandleIdrMutex);
        CamOsTsemDeinit(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
        CamOsTsemDeinit(&gp_miSysUserMapHashSemphore);
        CamOsTsemDeinit(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
        CamOsMutexDestroy(&gp_miSysMmaHeapPhyHashMutexLock);
        CamOsRwsemDeinit(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
        CamOsMutexDestroy(&gp_miSysUserGetbufInfoListMute);
        MI_SYS_PASS_Exit();
        MI_SYS_PM_Exit();
        CamOsIdrDestroy(&gp_miSysDevPassIdr);
        CamOsRwsemDeinit(&gp_miSysDevPassIdrRWLock);
        if (gp_miSysPstDirectBufAllocator)
        {
            gp_miSysPstDirectBufAllocator->pstOps->OnUnref(gp_miSysPstDirectBufAllocator);
            gp_miSysPstDirectBufAllocator = NULL;
        }
    }
    if (g_sysInitCount > 0)
        g_sysInitCount--;
    ret = MI_SUCCESS;
    DBG_INFO(3220, "g_sysInitCount:%d\n", g_sysInitCount);
    DBG_EXIT_OK(3223, "");

    CamOsTsemUp(&gp_miSysGlobalSysInit);
    if (!g_sysInitCount)
        CamOsTsemDeinit(&gp_miSysGlobalSysInit);
    return ret;
}

MI_S32 MI_SYS_IMPL_CheckExitReady(void)
{
    struct CamOsListHead_t *pos;
    MI_SYS_IMPL_ModDev_t *pstModDev = NULL;
    int i;
    int miDevNum;

    for (i = 0; i < 100; i++)
    {
        if (CAM_OS_LIST_EMPTY(&g_stMiSysModRefDbgParam.stMiSysGlobalDevList))
            return MI_SUCCESS;
        miDevNum = 0;
        CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList)
        {
            pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_IMPL_ModDev_t, stListModDev);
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
    DBG_ERR(3269, "--------------FAIL:MI_SYS_IMPL_ExitSYS TimeOut!!!---------------\n");
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_IMPL_ModDev_t, stListModDev);
        DBG_ERR(3273, "pstModDev:%d not exit!\n", pstModDev->eModuleId);
    }
    return MI_ERR_SYS_BUSY;
}

MI_S32 MI_SYS_IMPL_BindChnPortWithParam(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_IMPL_BindParam_t *pstBindParam)
{
    MI_S32 ret;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;

    DBG_ENTER(3288, "");
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
    if (!pstInputPort || pstInputPort->bEnableUserPicture || !pstBindParam)
    {
        DBG_EXIT_ERR(3295, "InputPort(%d %d %d %d) userPicture (%d) pstBindParam(%p)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId,
                     pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId, pstInputPort ? pstInputPort->bEnableUserPicture : 0, pstBindParam);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_IMPL_GetOutputPortInfo(pstSrcChnPort, TRUE);
    DBG_INFO(3303, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId,
             pstDstChnPort->u32PortId, pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
    DBG_INFO(3306, "pstBindParam(%d)\n", pstBindParam->eBindType);
    if (!pstOutputPort)
    {
        DBG_EXIT_ERR(3311, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    ret = _MI_SYS_IMPL_BindChannelPort(pstInputPort, pstOutputPort, pstBindParam, FALSE);
    if (ret != MI_SUCCESS)
        DBG_EXIT_ERR(3319, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId,
                     pstDstChnPort->u32PortId, pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
    DBG_EXIT_OK(3323, "");
    return ret;
}

MI_S32 MI_SYS_IMPL_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_BindType_e eBindType, MI_U32 u32BindParam)
{
    MI_SYS_IMPL_BindParam_t stBindParam = {.eBindType = eBindType};

    return MI_SYS_IMPL_BindChnPortWithParam(pstSrcChnPort, pstDstChnPort, &stBindParam);
}

MI_S32 MI_SYS_IMPL_UserSetChnOutPortBufExtConf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_U16 u16BufHAlignment;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;

    DBG_ENTER(3344, "");
    if (!pstChnPort || !pstBufExtraConf)
    {
        DBG_EXIT_ERR(3348, "ILLEGAL_PARAM: pstBufExtraConf: %px\n", pstBufExtraConf);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(3356, "ILLEGAL_PARAM: unkown pstChnPort\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    u16BufHAlignment = pstBufExtraConf->u16BufHAlignment;
    if ((u16BufHAlignment & 0xf) || u16BufHAlignment > 256)
        DBG_WRN(3362, "user set u16BufHAlignment:%d need 16 alignment and be less than 256\n", u16BufHAlignment);
    _MI_SYS_IMPL_InitBufExtraConf(&pstOutputPort->stUserOutPutBufExtraRequirements);
    MI_SYS_IMPL_MergeBufExtraRequirement(&pstOutputPort->stUserOutPutBufExtraRequirements, pstBufExtraConf);
    DBG_EXIT_OK(3367, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetChnOutputPortUserFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_SYS_IMPL_InputPort_t *pstUserPort;

    DBG_ENTER(3377, "");
    if (!pstChnPort || !pstFrcAttr)
    {
        DBG_EXIT_ERR(3382, "ILLEGAL_PARAM: pstChnPort %px pstFrcAttr %px\n", pstChnPort, pstFrcAttr);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(3390, "ILLEGAL_PARAM: unkown pstChnPort(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                     pstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!pstOutputPort->pstUserPort)
    {
        pstUserPort = CamOsMemAlloc(sizeof(MI_SYS_IMPL_InputPort_t));
        if (!pstUserPort)
        {
            DBG_EXIT_ERR(3420, "alloc pstUserPort fail!! \n");
            return MI_ERR_SYS_SYS_NOTREADY;
        }
        _MI_SYS_IMPL_InitUserPort(pstUserPort, pstOutputPort);
        MI_SYS_FRC_ResetInputPort(pstUserPort);
        MI_SYS_FRC_SetFrcAttr(pstUserPort, pstFrcAttr);
        pstOutputPort->bEnableUserFrc = TRUE;
        CamOsSmpMemoryBarrier();
        pstOutputPort->pstUserPort = pstUserPort;
    }
    else
    {
        MI_SYS_FRC_ResetInputPort(pstOutputPort->pstUserPort);
        MI_SYS_FRC_SetFrcAttr(pstOutputPort->pstUserPort, pstFrcAttr);
    }
    DBG_EXIT_OK(3426, "InputPort(%d %d %d %d) pstFrcAttr(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                pstChnPort->u32PortId, pstFrcAttr->eStrategy, pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr)
{
    MI_S32 ret;
    MI_SYS_IMPL_InputPort_t *pstInputPort;

    DBG_ENTER(3439, "");
    if (!pstChnPort || !pstFrcAttr)
    {
        DBG_EXIT_ERR(3444, "ILLEGAL_PARAM: pstChnPort %px pstFrcAttr %px\n", pstChnPort, pstFrcAttr);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort);
    if (!pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(3453, "ILLEGAL_PARAM: unkown InputPort(%d %d %d %d) \n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                     pstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    ret = MI_SYS_FRC_GetFrcAttr(pstInputPort, pstFrcAttr);
    if (ret == MI_SUCCESS)
        DBG_EXIT_OK(3461, "InputPort(%d %d %d %d) pstFrcAttr(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                    pstChnPort->u32PortId, pstFrcAttr->eStrategy, pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    else
        DBG_EXIT_ERR(3467, "InputPort(%d %d %d %d) pstFrcAttr(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                     pstChnPort->u32PortId, pstFrcAttr->eStrategy, pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    return ret;
}

MI_S32 MI_SYS_IMPL_SetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr)
{
    MI_S32 ret;
    MI_SYS_IMPL_InputPort_t *pstInputPort;

    DBG_ENTER(3488, "");
    if (!pstChnPort)
    {
        DBG_EXIT_ERR(3493, "ILLEGAL_PARAM: pstChnPort %px pstFrcAttr %px\n", pstChnPort, pstFrcAttr);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort);
    if (!pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__ || !pstFrcAttr)
    {
        DBG_EXIT_ERR(3502, "InputPort(%d %d %d %d) \n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId, pstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstInputPort->pstBindPeerOutputPort && pstFrcAttr->eType == E_MI_SYS_FRC_TYPE_USERINJECT)
    {
        DBG_WRN(3509, "InputPort(%d %d %d %d) has bind relationship, please unbind first!\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                pstChnPort->u32PortId);
        DBG_EXIT_ERR(3512, "MI_ERR_SYS_NOT_SUPPORT: Operation Forbiden!\n");
        return MI_ERR_SYS_NOT_SUPPORT;
    }
    ret = MI_SYS_FRC_SetFrcAttr(pstInputPort, pstFrcAttr);
    if (ret == MI_SUCCESS)
        DBG_EXIT_OK(3519, "InputPort(%d %d %d %d) pstFrcAttr(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                    pstChnPort->u32PortId, pstFrcAttr->eStrategy, pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    else
        DBG_EXIT_ERR(3525, "InputPort(%d %d %d %d) pstFrcAttr(%d %d %d %d)\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId,
                     pstChnPort->u32PortId, pstFrcAttr->eStrategy, pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    return ret;
}

MI_S32 MI_SYS_IMPL_QueryDevChnPortState(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bIsInputPort, MI_SYS_ChnPortState_t *pstState)
{
    struct CamOsListHead_t *pos;
    MI_SYS_IMPL_ModDev_t *pListCurDev = NULL;
    int find = 0;

    DBG_ENTER(3542, "");
    if ((MI_U32)pstChnPort->eModId >= E_MI_MODULE_ID_MAX)
    {
        DBG_EXIT_ERR(3547, "ILLEGAL_PARAM: eModId %d\n", pstChnPort->eModId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList)
    {
        pListCurDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_ModDev_t, stListModDev);
        MI_SYS_BUG_ON(3555, pListCurDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        if (pListCurDev->eModuleId == pstChnPort->eModId && pListCurDev->u8DevId == pstChnPort->u32DevId)
        {
            find = 1;
            break;
        }
    }
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    if (!find)
    {
        DBG_EXIT_ERR(3567, "DEV_NOT_STARTED: eModId %d u32DevId %d\n", pstChnPort->eModId, pstChnPort->u32DevId);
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
        MI_SYS_IMPL_InputPort_t *pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort);

        if (!pstInputPort)
            return MI_ERR_SYS_FAILED;
        pstState->bEnable = pstInputPort->bPortEnable;
        if (!pstState->bEnable)
            return MI_ERR_SYS_FAILED;
    }
    else
    {
        MI_SYS_IMPL_OutputPort_t *pstOutputPort = MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);

        if (!pstOutputPort)
            return MI_ERR_SYS_FAILED;
        pstState->bEnable = pstOutputPort->bPortEnable;
        if (!pstState->bEnable)
            return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_BindAndEnableAllInnerPasses(MI_SYS_IMPL_ModDev_t *pstModDev, MI_U16 u16ChnId)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_SYS_IMPL_DevPass_t *pstDevPassNext, *pstDevPassPrev;
    MI_U8 u8PassIdxPrev, u8PassIdxNext;
    MI_U8 u8InnerBindInputPortId, u8InnerBindOutputPortId;
    MI_SYS_IMPL_BindParam_t stBindParam;
    MI_SYS_ChnPortFrcAttr_t stFrcAttr;

    memset(&stBindParam, 0, sizeof(stBindParam));
    memset(&stFrcAttr, 0, sizeof(stFrcAttr));
    MI_SYS_BUG_ON(3627, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(3628, !pstModDev->u8DevPassNum);

    for (u8PassIdxPrev = 0; u8PassIdxPrev < pstModDev->u8DevPassNum - 1; u8PassIdxPrev++)
    {
        pstDevPassPrev = &pstModDev->pstDevPasses[u8PassIdxPrev];
        MI_SYS_BUG_ON(3635, !pstDevPassPrev || pstDevPassPrev->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
        if (pstDevPassPrev->stPassOpsInfo.CheckPassSkipMode
            && pstDevPassPrev->stPassOpsInfo.CheckPassSkipMode(pstModDev, u16ChnId, pstModDev->pUsrData) != E_MI_SYS_PASS_SKIP_NONE)
            continue;

        for (u8PassIdxNext = u8PassIdxPrev + 1; u8PassIdxNext < pstModDev->u8DevPassNum; u8PassIdxNext++)
        {
            pstDevPassNext = &pstModDev->pstDevPasses[u8PassIdxNext];
            MI_SYS_BUG_ON(3649, !pstDevPassNext || pstDevPassNext->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
            if (pstDevPassNext->stPassOpsInfo.CheckPassSkipMode
                && pstDevPassNext->stPassOpsInfo.CheckPassSkipMode(pstModDev, u16ChnId, pstModDev->pUsrData) != E_MI_SYS_PASS_SKIP_NONE)
                continue;

            u8InnerBindInputPortId = 0;
            if (pstDevPassNext->stPassOpsInfo.OnGetCurPassInnerBindInputPortId)
            {
                u8InnerBindInputPortId = pstDevPassNext->stPassOpsInfo.OnGetCurPassInnerBindInputPortId(pstModDev, u16ChnId, u8PassIdxNext, u8PassIdxPrev,
                                                                                                        pstModDev->pUsrData);
                if (u8InnerBindInputPortId == 0xFF)
                    continue;
                MI_SYS_BUG_ON(3667, u8InnerBindInputPortId >= pstDevPassNext->u8InputPortNum);
            }

            if (pstDevPassPrev->stPassOpsInfo.OnGetCurPassInnerBindOutputPortId)
            {
                u8InnerBindOutputPortId = pstDevPassPrev->stPassOpsInfo.OnGetCurPassInnerBindOutputPortId(pstModDev, u16ChnId, u8PassIdxPrev, u8PassIdxNext,
                                                                                                          pstModDev->pUsrData);
                if (u8InnerBindOutputPortId == 0xFF)
                    continue;
                MI_SYS_BUG_ON(3682, u8InnerBindOutputPortId >= pstDevPassPrev->u8OutputPortNum);
            }
            else
            {
                u8InnerBindOutputPortId = pstDevPassPrev->u8OutputPortNum - 1;
            }

            pstInputPort = &pstModDev->astDevChn[u16ChnId].pastChnPass[u8PassIdxNext].pstInputPorts[u8InnerBindInputPortId];
            pstOutputPort = &pstModDev->astDevChn[u16ChnId].pastChnPass[u8PassIdxPrev].pstOutputPorts[u8InnerBindOutputPortId];
            stBindParam.eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
            stFrcAttr.eType = E_MI_SYS_FRC_TYPE_PIPELINE;
            stFrcAttr.eStrategy = E_MI_SYS_FRC_STRATEGY_BY_RATIO;
            stFrcAttr.u32SrcFrameRate = 1;
            stFrcAttr.u32DstFrameRate = 1;
            ret |= MI_SYS_FRC_SetFrcAttr(pstInputPort, &stFrcAttr);
            ret |= _MI_SYS_IMPL_BindChannelPort(pstInputPort, pstOutputPort, &stBindParam, TRUE);
            MI_SYS_IMPL_EnableOutputPort(pstModDev, u16ChnId, u8PassIdxPrev, u8InnerBindOutputPortId);
            MI_SYS_IMPL_EnableInputPort(pstModDev, u16ChnId, u8PassIdxNext, u8InnerBindInputPortId);
        }
    }
    return ret;
}

MI_S32 MI_SYS_IMPL_UnBindAndDisableAllInnerPasses(MI_SYS_IMPL_ModDev_t *pstModDev, MI_U32 u16ChnId)
{
    MI_S32 ret = MI_ERR_SYS_FAILED;
    MI_SYS_IMPL_DevChn_t *pstDevChn;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_U8 u8PassIdx, u8PassNext;
    MI_SYS_IMPL_ChnPass_t *pstPassNext;
    MI_SYS_IMPL_OutputPort_t *pstBindPeerOutputPort;
    MI_U8 u8BindInputPortId;

    MI_SYS_BUG_ON(3722, u16ChnId >= pstModDev->u16DevChnNum);
    pstDevChn = &pstModDev->astDevChn[u16ChnId];
    for (u8PassIdx = 0; u8PassIdx < pstModDev->u8DevPassNum - 1; u8PassIdx++)
    {
        for (u8PassNext = u8PassIdx + 1; u8PassNext < pstModDev->u8DevPassNum; u8PassNext++)
        {
            pstPassNext = &pstDevChn->pastChnPass[u8PassNext];
            u8BindInputPortId = 0;
            if (pstPassNext->pstDevPass->stPassOpsInfo.OnGetCurPassInnerBindInputPortId)
            {
                u8BindInputPortId = pstPassNext->pstDevPass->stPassOpsInfo.OnGetCurPassInnerBindInputPortId(pstModDev, u16ChnId, u8PassNext, u8PassIdx,
                                                                                                            pstModDev->pUsrData);
                if (u8BindInputPortId == 0xFF)
                    continue;
                MI_SYS_BUG_ON(3739, u8BindInputPortId >= pstPassNext->pstDevPass->u8InputPortNum);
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
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_S32 ret;

    DBG_ENTER(3768, "");
    if (!pstSrcChnPort && !pstDstChnPort)
    {
        DBG_WRN(3772, "PARAM pstSrcChnPort and pstDstChnPort are NULL!!!\n");
        return MI_SUCCESS;
    }
    if (!pstSrcChnPort)
    {
        pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
        if (!pstInputPort)
        {
            DBG_EXIT_ERR(3782, "InputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId);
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

        pstOutputPort = MI_SYS_IMPL_GetOutputPortInfo(pstSrcChnPort, TRUE);
        if (!pstOutputPort)
        {
            DBG_EXIT_ERR(3804, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        ret = MI_ERR_SYS_FAILED;
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstOutputPort->stBindPeerInputPortList)
        {
            pstInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);
            ret = _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
            if (ret != MI_SUCCESS)
            {
                DBG_EXIT_ERR(3818, "OutputPort(%d %d %d %d) , ret = %x\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId,
                             pstSrcChnPort->u32PortId, ret);
                return ret;
            }
        }
        return ret;
    }

    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstDstChnPort);
    if (!pstInputPort)
    {
        DBG_EXIT_ERR(3829, "InputPort(%d %d %d %d)\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId, pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_IMPL_GetOutputPortInfo(pstSrcChnPort, TRUE);
    if (!pstOutputPort)
    {
        DBG_EXIT_ERR(3837, "OutPort(%d %d %d %d)\n", pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId, pstSrcChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    ret = _MI_SYS_IMPL_UnBindChannelPort(pstInputPort, pstOutputPort);
    if (ret != MI_SUCCESS)
        DBG_EXIT_ERR(3845, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d) , ret = %x\n", pstDstChnPort->eModId, pstDstChnPort->u32DevId,
                     pstDstChnPort->u32ChnId, pstDstChnPort->u32PortId, pstSrcChnPort->eModId, pstSrcChnPort->u32DevId, pstSrcChnPort->u32ChnId,
                     pstSrcChnPort->u32PortId, ret);
    DBG_EXIT_OK(3849, "");
    return ret;
}

MI_S32 MI_SYS_IMPL_InjectBuf(MI_SYS_BUF_HANDLE handle, MI_SYS_ChnPort_t *pstChnInputPort)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_S32 ret;
    struct MI_SYS_IMPL_DevPass_s *pstDevPass;

    DBG_ENTER(3861, "");
    CamOsMutexLock(&gp_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&gp_miSysBufHandleIdr, handle);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(3867, "handle illegal %llu\n", handle);
        CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT && pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
    {
        DBG_EXIT_ERR(3875, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnInputPort);
    if (!pstInputPort)
    {
        DBG_EXIT_ERR(3885, "InputPort(%d %d %d %d)\n", pstChnInputPort->eModId, pstChnInputPort->u32DevId, pstChnInputPort->u32ChnId,
                     pstChnInputPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
        MI_SYS_VMA_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
    ret = MI_SYS_PASS_EnqueueBufToInputPort(NULL, pstHandleData->pstBufRef, pstInputPort, NULL, TRUE);
    CamOsMutexLock(&gp_miSysBufHandleIdrMutex);
    CamOsIdrRemove(&gp_miSysBufHandleIdr, handle);
    CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
    CamOsMutexLock(&gp_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_DEL(&pstHandleData->stList);
    CamOsMutexUnlock(&gp_miSysUserGetbufInfoListMute);
    MI_SYS_BUF_ReleaseBufref(pstHandleData->pstBufRef);
    CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstHandleData);
    if (ret)
        DBG_EXIT_ERR(3910, "AddBufrefIntoInputUsrInjectQueue Fail ret = %d\n", ret);
    pstDevPass = pstInputPort->pstDevPass;
    MI_SYS_BUG_ON(3914, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    DBG_EXIT_OK(3916, "");
    return ret;
}

MI_S32 MI_SYS_IMPL_GetVersion(MI_SYS_Version_t *pstVersion)
{
    MI_U32 len;

    DBG_ENTER(3924, "");
    CamOsMemset(pstVersion->u8Version, 0, sizeof(pstVersion->u8Version));
    len = CamOsStrlen(MI_SYS_VERSION_STRING);
    if (len >= sizeof(pstVersion->u8Version) - 1)
        len = sizeof(pstVersion->u8Version) - 1;
    CamOsMemcpy(pstVersion->u8Version, MI_SYS_VERSION_STRING, len);
    DBG_INFO(3929, "%s:%d\n", pstVersion->u8Version, CamOsStrlen((char *)pstVersion->u8Version));
    DBG_EXIT_OK(3930, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetCurPts(MI_U64 *pu64Pts)
{
    CamOsTimespec_t ts;
    MI_U64 u64CurMonoUs;

    DBG_ENTER(3939, "");
    CamOsGetMonotonicTime(&ts);
    u64CurMonoUs = (MI_U64)ts.nSec * 1000000 + ts.nNanoSec / 1000;
    if (u64CurMonoUs > g_ptsBaseMonoUs)
        *pu64Pts = g_ptsBase + (u64CurMonoUs - g_ptsBaseMonoUs);
    else
        *pu64Pts = g_ptsBase;
    DBG_EXIT_OK(3958, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_InitPtsBase(MI_U64 u64PtsBase)
{
    CamOsTimespec_t ts;

    DBG_ENTER(3966, "");
    g_ptsBase = u64PtsBase;
    CamOsGetMonotonicTime(&ts);
    g_ptsBaseMonoUs = (MI_U64)ts.nSec * 1000000 + ts.nNanoSec / 1000;
    DBG_EXIT_OK(3971, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SyncPts(MI_U64 u64Pts)
{
    CamOsTimespec_t ts;

    DBG_ENTER(3979, "");
    g_ptsBase = u64Pts;
    CamOsGetMonotonicTime(&ts);
    g_ptsBaseMonoUs = (MI_U64)ts.nSec * 1000000 + ts.nNanoSec / 1000;
    DBG_EXIT_OK(3983, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetReg(MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask)
{
    MI_PHY phyAddr;
    MI_U32 u32Size;
    MI_U32 u32RegAddrAlign;

    DBG_ENTER(3994, "");
    phyAddr = Chip_Get_RIU_Phys();
    u32Size = Chip_Get_RIU_Size();
    if (u32RegAddr >= phyAddr && u32RegAddr < phyAddr + u32Size)
    {
        u32RegAddrAlign = u32RegAddr & ~0x3;
        OUTREGMSK16(u32RegAddrAlign, u16Value, u16Mask);
    }
    else
    {
        DBG_ERR(4004, "RegAddr %lx is overstep, should between %llx and %llx\n", u32RegAddr, phyAddr, phyAddr + u32Size);
        return MI_ERR_SYS_FAILED;
    }
    DBG_EXIT_OK(4007, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetReg(MI_U32 u32RegAddr, MI_U16 *pu16Value)
{
    MI_PHY phyAddr;
    MI_U32 u32Size;
    MI_U32 u32RegAddrAlign;

    DBG_ENTER(4023, "");
    phyAddr = Chip_Get_RIU_Phys();
    u32Size = Chip_Get_RIU_Size();
    if (u32RegAddr >= phyAddr && u32RegAddr < phyAddr + u32Size)
    {
        u32RegAddrAlign = u32RegAddr & ~0x3;
        *pu16Value = INREG16(u32RegAddrAlign);
    }
    else
    {
        DBG_ERR(4034, "RegAddr %lx is overstep, should between %llx and %llx\n", u32RegAddr, phyAddr, phyAddr + u32Size);
        return MI_ERR_SYS_FAILED;
    }
    DBG_EXIT_OK(4037, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetChnMMAConf(MI_ModuleId_e eModId, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 *pu8MMAHeapName)
{
    struct CamOsListHead_t *pos;
    MI_SYS_IMPL_ModDev_t *pstModDev;
    char *duplicatedName;

    DBG_ENTER(4052, "");
    duplicatedName = _MI_SYS_IMPL_Strndup(pu8MMAHeapName, 64);
    if (!duplicatedName)
    {
        DBG_EXIT_ERR(4058, "\n");
        return MI_ERR_SYS_NOMEM;
    }
    CamOsRwsemDownWrite(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_ModDev_t, stListModDev);
        MI_SYS_BUG_ON(4066, pstModDev->u8DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(4067, pstModDev->u8DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(4070, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
        if (pstModDev->eModuleId == eModId && pstModDev->u8DevId == u8DevId)
        {
            if (u16ChnId >= pstModDev->u16DevChnNum)
            {
                DBG_EXIT_ERR(4076, "ModuleId:%d ChnId:%d, DevChnNum:%d", eModId, u16ChnId, pstModDev->u16DevChnNum);
                CamOsRwsemUpWrite(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
                CamOsMemRelease(duplicatedName);
                return MI_ERR_SYS_ILLEGAL_PARAM;
            }
            if (pstModDev->astDevChn[u16ChnId].pu8MMAHeapName)
                CamOsMemRelease(pstModDev->astDevChn[u16ChnId].pu8MMAHeapName);
            pstModDev->astDevChn[u16ChnId].pu8MMAHeapName = duplicatedName;
            DBG_EXIT_OK(4087, "");
            CamOsRwsemUpWrite(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
            return MI_SUCCESS;
        }
    }
    CamOsRwsemUpWrite(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    DBG_EXIT_ERR(4095, "ModuleId:%d DevId:%d ChnId:%d", eModId, u8DevId, u16ChnId);
    CamOsMemRelease(duplicatedName);
    return MI_ERR_SYS_FAILED;
}

MI_S32 MI_SYS_IMPL_GetChnMMAConf(MI_ModuleId_e eModId, MI_U8 u8DevId, MI_U16 u16ChnId, void *data, MI_U32 u32Length)
{
    struct CamOsListHead_t *pos;
    MI_SYS_IMPL_ModDev_t *pstModDev;

    DBG_ENTER(4111, "");
    if (!u32Length)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    CamOsRwsemDownRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_ModDev_t, stListModDev);
        MI_SYS_BUG_ON(4119, pstModDev->u8DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
        MI_SYS_BUG_ON(4120, pstModDev->u8DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
        MI_SYS_BUG_ON(4123, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
        if (pstModDev->eModuleId == eModId && pstModDev->u8DevId == u8DevId)
        {
            if (u16ChnId >= pstModDev->u16DevChnNum)
            {
                DBG_EXIT_ERR(4130, "ModuleId:%d ChnId:%d, DevChnNum:%d", eModId, u16ChnId, pstModDev->u16DevChnNum);
                CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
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
            DBG_EXIT_OK(4143, "");
            CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
            return MI_SUCCESS;
        }
    }
    DBG_EXIT_ERR(4149, "ModuleId:%d DevId:%d ChnId:%d", eModId, u8DevId, u16ChnId);
    CamOsRwsemUpRead(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    return MI_ERR_SYS_FAILED;
}

MI_SYS_IMPL_OutputPort_t *MI_SYS_IMPL_GetInputportPeer(MI_SYS_IMPL_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(4159, !pstInputPort);
    if (CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList))
    {
        MI_SYS_BUG_ON(4163, pstInputPort->pstBindPeerOutputPort);
        return NULL;
    }
    MI_SYS_BUG_ON(4167, !pstInputPort->pstBindPeerOutputPort);
    _MI_SYS_IMPL_CheckInputOutputBindCoherence(pstInputPort, pstInputPort->pstBindPeerOutputPort);
    return pstInputPort->pstBindPeerOutputPort;
}

MI_S32 MI_SYS_IMPL_GetBindbyDest(MI_SYS_ChnPort_t *pstChnInputPort, MI_SYS_ChnPort_t *stChnOutputPort, MI_SYS_BindType_e *peBindType)
{
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;

    DBG_ENTER(4179, "");
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnInputPort);
    if (!pstInputPort)
    {
        DBG_INFO(4184, "check pstInputPort:0x%x\n", pstInputPort);
        return MI_ERR_SYS_UNEXIST;
    }
    pstOutputPort = MI_SYS_IMPL_GetInputportPeer(pstInputPort);
    if (!pstOutputPort)
    {
        DBG_INFO(4192, "check pstOutputPort:0x%x\n", pstOutputPort);
        return MI_ERR_SYS_UNEXIST;
    }
    stChnOutputPort->eModId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
    stChnOutputPort->u32DevId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId;
    stChnOutputPort->u32ChnId = pstOutputPort->pstChnPass->pstDevChn->u16ChannelId;
    stChnOutputPort->u32PortId = pstOutputPort->u8PortId;
    *peBindType = pstInputPort->eBindType;
    DBG_EXIT_OK(4202, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U8 u8UserFrameDepth, MI_U8 u8BufQueueDepth)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_IMPL_InputPort_t *pstInputPort;

    DBG_ENTER(4212, "");
    if (!pstChnPort || !u8BufQueueDepth || u8UserFrameDepth > u8BufQueueDepth)
    {
        DBG_EXIT_ERR(4217, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(4225, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (u8UserFrameDepth)
    {
        CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
        if (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
        {
            pstInputPort = CAM_OS_CONTAINER_OF(pstOutputPort->stBindPeerInputPortList.pNext, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);
            if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
            {
                CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
                DBG_WRN(4247, "eBindType = %d, Don't Set This OutputPort User Depth.\n", pstInputPort->eBindType);
                return MI_ERR_SYS_NOT_SUPPORT;
            }
        }
        CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
        pstOutputPort->u8OutputPortBufCntQuota = u8BufQueueDepth;
        pstOutputPort->u8UsrFifoCount = u8UserFrameDepth;
        while (u8UserFrameDepth < pstOutputPort->stUsrGetFifoBufQueue.s32QueueBufCount)
        {
            pstBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstOutputPort->stUsrGetFifoBufQueue);
            if (pstBufRef)
                MI_SYS_BUF_ReleaseBufref(pstBufRef);
        }
    }
    else
    {
        pstOutputPort->u8UsrFifoCount = u8UserFrameDepth;
        pstOutputPort->u8OutputPortBufCntQuota = u8BufQueueDepth;
        while ((pstBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstOutputPort->stUsrGetFifoBufQueue)) != NULL)
            MI_SYS_BUF_ReleaseBufref(pstBufRef);
    }
    DBG_EXIT_OK(4278, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U8 *pu8UserFrameDepth, MI_U8 *pu8BufQueueDepth)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;

    DBG_ENTER(4289, "");
    if (!pstChnPort || !pu8UserFrameDepth || !pu8BufQueueDepth)
    {
        DBG_EXIT_ERR(4294, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(4302, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    *pu8UserFrameDepth = pstOutputPort->u8UsrFifoCount;
    *pu8BufQueueDepth = pstOutputPort->u8OutputPortBufCntQuota;
    DBG_EXIT_OK(4310, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableChnOutputPortLowLatency(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bEnable, MI_U32 u32Param)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;

    DBG_ENTER(4320, "");
    if (!pstChnPort)
    {
        DBG_EXIT_ERR(4325, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutputPort = MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_EXIT_ERR(4333, "\n");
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
    DBG_EXIT_OK(4350, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U8 u8ExtraFlags)
{
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_S32 ret;

    DBG_ENTER(4364, "");
    pstOutputPort = MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort)
    {
        DBG_ERR(4369, "not found [eModId %d,u8DevId %u, chnID=%u, outputPortId=%u]. check your param!!!\n", pstChnPort->eModId, pstChnPort->u32DevId,
                pstChnPort->u32ChnId, pstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(4375, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
    if (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
    {
        pstInputPort = CAM_OS_CONTAINER_OF(pstOutputPort->stBindPeerInputPortList.pNext, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);
        if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
            DBG_WRN(4392, "eBindType = %d, Don't Get This OutputPort Buf\n", pstInputPort->eBindType);
            return MI_ERR_SYS_NOT_SUPPORT;
        }
    }
    CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
    pstBufRef = _MI_SYS_IMPL_UserGetOutputPortBuf(pstOutputPort);
    if (!pstBufRef)
        return MI_ERR_SYS_NOBUF;
    pstHandleData = CamOsMemCacheAlloc(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep);
    if (!pstHandleData)
    {
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
        DBG_EXIT_ERR(4410, "\n");
        return MI_ERR_SYS_NOMEM;
    }
    CamOsMemset(pstHandleData, 0, sizeof(MI_SYS_IMPL_BufHandleIdrData_t));
    pstHandleData->eBufType = E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT;
    pstHandleData->pstBufRef = pstBufRef;
    pstHandleData->stChnPort = *pstChnPort;
    pstHandleData->v2BufInfo = 0;
    if (u8ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
    {
        ret = MI_SYS_VMA_MmapToUserVirAddr(pstBufRef, TRUE);
        if (ret)
        {
            CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstHandleData);
            MI_SYS_BUF_ReleaseBufref(pstBufRef);
            *BufHandle = MI_SYS_INVALID_BUF_HANDLE;
            DBG_EXIT_ERR(4427, "ret = %d\n", ret);
            return ret;
        }
    }
    *pstBufInfo = pstBufRef->bufinfo;
    DBG_EXIT_OK(4434, "");
    CamOsMutexLock(&gp_miSysBufHandleIdrMutex);
    *BufHandle = CamOsIdrAlloc(&gp_miSysBufHandleIdr, pstHandleData, 0x2000, 0x3fff);
    CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
    if ((MI_S32)*BufHandle < 0)
    {
        MI_SYS_VMA_UnMmapUserVirAddr(pstBufRef, FALSE);
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
        CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstHandleData);
        DBG_EXIT_ERR(4447, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstHandleData->bufHandle = *BufHandle;
    pstHandleData->s32Pid = CamOsThreadGetPID();
    CamOsMutexLock(&gp_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_ADD(&pstHandleData->stList, &g_miSysUserGetbufInfoList);
    CamOsMutexUnlock(&gp_miSysUserGetbufInfoListMute);
    pstHandleData->u8ExtraFlags = u8ExtraFlags;
    MI_SYS_BUG_ON(4465, !pstOutputPort->pstDevPass || pstOutputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;

    DBG_ENTER(4477, "");
    CamOsMutexLock(&gp_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&gp_miSysBufHandleIdr, BufHandle);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(4483, "BufHandle error %llu\n", BufHandle);
        CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT)
    {
        DBG_EXIT_ERR(4490, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsIdrRemove(&gp_miSysBufHandleIdr, BufHandle);
    CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
    if (pstHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
        MI_SYS_VMA_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
    pstOutputPort = (MI_SYS_IMPL_OutputPort_t *)pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(4503, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUF_ReleaseBufref(pstHandleData->pstBufRef);
    CamOsMutexLock(&gp_miSysUserGetbufInfoListMute);
    if (!(pstHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_REMOVED))
        CAM_OS_LIST_DEL(&pstHandleData->stList);
    CamOsMutexUnlock(&gp_miSysUserGetbufInfoListMute);
    CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstHandleData);
    DBG_EXIT_OK(4514, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_S32 s32TimeOutMS, MI_U8 u8ExtraFlags)
{
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData;
    MI_S32 ret;

    DBG_ENTER(4529, "");
    pstInputPort = _MI_SYS_IMPL_GetInputPortInfo(pstChnPort);
    if (!pstInputPort)
    {
        DBG_ERR(4533, "not found [eModId %d,u8DevId %u, chnID=%u, inputPortId=%u]. check your param!!!\n", pstChnPort->eModId, pstChnPort->u32DevId,
                pstChnPort->u32ChnId, pstChnPort->u32PortId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(4539, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstBufRef = _MI_SYS_IMPL_UserGetInputPortBuf(pstInputPort, pstBufConf, s32TimeOutMS);
    if (!pstBufRef)
    {
        *BufHandle = MI_SYS_INVALID_BUF_HANDLE;
        return MI_ERR_SYS_NOBUF;
    }
    pstHandleData = CamOsMemCacheAlloc(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep);
    if (!pstHandleData)
    {
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
        *BufHandle = MI_SYS_INVALID_BUF_HANDLE;
        DBG_EXIT_ERR(4553, "\n");
        return MI_ERR_SYS_NOMEM;
    }
    CamOsMemset(pstHandleData, 0, sizeof(MI_SYS_IMPL_BufHandleIdrData_t));
    pstHandleData->eBufType = E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT;
    pstHandleData->pstBufRef = pstBufRef;
    pstHandleData->stChnPort = *pstChnPort;
    pstHandleData->v2BufInfo = 0;
    if (u8ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
    {
        ret = MI_SYS_VMA_MmapToUserVirAddr(pstBufRef, FALSE);
        if (ret)
        {
            CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstHandleData);
            MI_SYS_BUF_ReleaseBufref(pstBufRef);
            *BufHandle = MI_SYS_INVALID_BUF_HANDLE;
            DBG_EXIT_ERR(4571, "ret = %d\n", ret);
            return ret;
        }
    }
    *pstBufInfo = pstBufRef->bufinfo;
    MI_SYS_BUG_ON(4579, !pstInputPort->pstDevPass || pstInputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    DBG_EXIT_OK(4581, "");
    CamOsMutexLock(&gp_miSysBufHandleIdrMutex);
    *BufHandle = CamOsIdrAlloc(&gp_miSysBufHandleIdr, pstHandleData, 0x40, 0x1fff);
    CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
    if ((MI_S32)*BufHandle < 0)
    {
        MI_SYS_VMA_UnMmapUserVirAddr(pstHandleData->pstBufRef, FALSE);
        MI_SYS_BUF_ReleaseBufref(pstHandleData->pstBufRef);
        CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstHandleData);
        DBG_EXIT_ERR(4594, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstHandleData->bufHandle = *BufHandle;
    pstHandleData->s32Pid = CamOsThreadGetPID();
    CamOsMutexLock(&gp_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_ADD(&pstHandleData->stList, &g_miSysUserGetbufInfoList);
    CamOsMutexUnlock(&gp_miSysUserGetbufInfoListMute);
    pstHandleData->u8ExtraFlags = u8ExtraFlags;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData;
    MI_SYS_IMPL_InputPort_t *pstInputPort;

    DBG_ENTER(4620, "");
    CamOsMutexLock(&gp_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&gp_miSysBufHandleIdr, BufHandle);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(4627, "BufHandle error %llu\n", BufHandle);
        CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
    {
        DBG_EXIT_ERR(4635, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstBufInfo && _MI_SYS_IMPL_CopyBufinfoFromUsr(&pstHandleData->pstBufRef->bufinfo, pstBufInfo))
    {
        DBG_ERR(4646, "User modified some bufinfo areas that are not allowed to be modified!\n");
        CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsIdrRemove(&gp_miSysBufHandleIdr, BufHandle);
    CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
    if (bDropBuf)
    {
        if (pstHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
            MI_SYS_VMA_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
        MI_SYS_BUF_ReleaseBufref(pstHandleData->pstBufRef);
        CamOsMutexLock(&gp_miSysUserGetbufInfoListMute);
        if (!(pstHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_REMOVED))
            CAM_OS_LIST_DEL(&pstHandleData->stList);
        CamOsMutexUnlock(&gp_miSysUserGetbufInfoListMute);
        CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstHandleData);
        DBG_EXIT_OK(4670, "");
        return MI_SUCCESS;
    }
    if (pstHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_USER_MAPPED)
        MI_SYS_VMA_UnMmapUserVirAddr(pstHandleData->pstBufRef, TRUE);
    pstInputPort = (MI_SYS_IMPL_InputPort_t *)pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(4681, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstHandleData->pstBufRef->bufinfo.u32SequenceNumber = -1;
    pstHandleData->pstBufRef->bufinfo.u32GlobalSequenceNumber = -1;
    pstHandleData->pstBufRef->u32InferFrameNumber = -1;
    pstHandleData->pstBufRef->stChnPipeLatency.s64TaskBufContentTimeStampInNS = _mi_sys_GetBootTimeInNs();
    MI_SYS_PASS_EnqueueBufToInputPort(NULL, pstHandleData->pstBufRef, pstInputPort, NULL, TRUE);
    MI_SYS_BUF_ReleaseBufref(pstHandleData->pstBufRef);
    CamOsMutexLock(&gp_miSysUserGetbufInfoListMute);
    if (!(pstHandleData->u8ExtraFlags & MI_SYS_HANDLE_FLAG_REMOVED))
        CAM_OS_LIST_DEL(&pstHandleData->stList);
    CamOsMutexUnlock(&gp_miSysUserGetbufInfoListMute);
    CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstHandleData);
    DBG_EXIT_OK(4703, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_HwTimer(void *pUsrData)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData = (MI_SYS_IMPL_BufHandleIdrData_t *)pUsrData;

    MI_SYS_BUG_ON(4713, !pstHandleData || pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT);
    CamOsAtomicSet(&pstHandleData->pstUserPictureWorkThreadInfo->stAtomWakeUp, TRUE);
    CamOsConditionWakeUpAll(&pstHandleData->pstUserPictureWorkThreadInfo->pstUserPictureThreadWaitqueue);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableUserPicture(MI_SYS_BUF_HANDLE BufHandle)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_S32 ret;

    CamOsMutexLock(&gp_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&gp_miSysBufHandleIdr, BufHandle);
    CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(4733, "BufHandle error %llu\n", BufHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
    {
        DBG_EXIT_ERR(4740, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!pstHandleData->pstUserPictureWorkThreadInfo)
    {
        DBG_EXIT_ERR(4747, "pstHandleData->pstUserPictureWorkThreadInfo error\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstInputPort = (MI_SYS_IMPL_InputPort_t *)pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(4752, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (pstInputPort->bEnableUserPicture)
        return MI_SUCCESS;
    if (pstInputPort->pstBindPeerOutputPort)
    {
        DBG_EXIT_ERR(4763, "input port  [M:%d CH:%d IN:%d] already bind\n", pstInputPort->pstDevPass->pstModDev->eModuleId,
                     pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId);
        return MI_ERR_SYS_FAILED;
    }
    ret = MI_SYS_TIMER_Register(gp_hSysDrv, MI_SYS_IMPL_HwTimer, pstHandleData,
                                1000 / pstHandleData->pstUserPictureWorkThreadInfo->stUserPictureInfo.u32SrcFrc,
                                &pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle);
    if (ret)
    {
        DBG_ERR(4780, "MI_SYS_TIMER_Register failed %x", ret);
        return ret;
    }
    CamOsAtomicSet(&pstHandleData->pstUserPictureWorkThreadInfo->stAtomEnable, TRUE);
    pstInputPort->bEnableUserPicture = TRUE;
    MI_SYS_TIMER_Enable(gp_hSysDrv, pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle);
    return ret;
}

MI_S32 MI_SYS_IMPL_ChnInputPortSetUserPicture(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_UserPictureInfo_t *pstUserPictureInfo)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    CamOsThreadAttrb_t tAttr = {0};
    int i;

    CamOsMutexLock(&gp_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&gp_miSysBufHandleIdr, BufHandle);
    CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
    if (!pstHandleData)
    {
        DBG_EXIT_ERR(4803, "BufHandle error %llu\n", BufHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
    {
        DBG_EXIT_ERR(4810, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->pstUserPictureWorkThreadInfo)
    {
        DBG_WRN(4817, "pstHandleData(%px) is busy\n", pstHandleData);
        return MI_ERR_SYS_BUSY;
    }
    if (!pstUserPictureInfo->u32SrcFrc || pstUserPictureInfo->u32SrcFrc > 1000)
    {
        DBG_EXIT_ERR(4824, "u32SrcFrc Error %d\n", pstUserPictureInfo->u32SrcFrc);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstInputPort = (MI_SYS_IMPL_InputPort_t *)pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(4829, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (pstHandleData->pstUserPictureWorkThreadInfo || pstInputPort->bEnableUserPicture)
    {
        DBG_EXIT_ERR(4833, "pstHandleData->pstUserPictureWorkThreadInfo(%px) error  %d\n", pstHandleData->pstUserPictureWorkThreadInfo,
                     pstInputPort->bEnableUserPicture);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstHandleData->pstUserPictureWorkThreadInfo = CamOsMemAlloc(sizeof(MI_SYS_IMPL_UserPictureWotkThreadInfo_t));
    if (!pstHandleData->pstUserPictureWorkThreadInfo)
    {
        DBG_EXIT_ERR(4842, "alloc pstUserPictureWorkThreadInfo fail\n");
        return MI_ERR_SYS_NOMEM;
    }
    if (pstHandleData->pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        MI_SYS_VMA_FlushInvCache((void *)(MI_VIRT)pstHandleData->pstBufRef->bufinfo.stRawData.p64VirAddr,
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
                MI_SYS_VMA_FlushInvCache((void *)(MI_VIRT)pstHandleData->pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[0],
                                         MI_SYS_ALIGN_CACHELINE(pstHandleData->pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize));
        }
    }
    else if (pstHandleData->pstBufRef->bufinfo.stFrameData.u32BufSize)
    {
        MI_SYS_VMA_FlushInvCache((void *)(MI_VIRT)pstHandleData->pstBufRef->bufinfo.stFrameData.p64VirAddr[0],
                                 MI_SYS_ALIGN_CACHELINE(pstHandleData->pstBufRef->bufinfo.stFrameData.u32BufSize));
    }
    pstHandleData->pstUserPictureWorkThreadInfo->stUserPictureInfo = *pstUserPictureInfo;
    CamOsConditionInit(&pstHandleData->pstUserPictureWorkThreadInfo->pstUserPictureThreadWaitqueue);
    tAttr.nPriority = 95;
    tAttr.nStackSize = 0;
    tAttr.szName = "user_picture";
    if (CamOsThreadCreate(&pstHandleData->pstUserPictureWorkThreadInfo->pstUserPictureThreadHandle, &tAttr, _MI_SYS_IMPL_UserPictureWorkerThread,
                          pstHandleData))
    {
        CamOsMemRelease(pstHandleData->pstUserPictureWorkThreadInfo);
        pstHandleData->pstUserPictureWorkThreadInfo = NULL;
        DBG_EXIT_ERR(4895, "create user picture work thread fail\n");
        return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableUserPicture(MI_SYS_BUF_HANDLE BufHandle)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData;
    MI_SYS_IMPL_InputPort_t *pstInputPort;

    CamOsMutexLock(&gp_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&gp_miSysBufHandleIdr, BufHandle);
    CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
    if (!pstHandleData || !pstHandleData->pstUserPictureWorkThreadInfo)
    {
        DBG_EXIT_ERR(4918, "BufHandle error %llu\n", BufHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstHandleData->eBufType != E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT)
    {
        DBG_EXIT_ERR(4925, "pstHandleData->eBufType(%d) error\n", pstHandleData->eBufType);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstInputPort = (MI_SYS_IMPL_InputPort_t *)pstHandleData->pstBufRef->pCBData;
    MI_SYS_BUG_ON(4930, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!pstInputPort->bEnableUserPicture)
        DBG_WRN(4934, "user picture work thread not enable\n");
    pstInputPort->bEnableUserPicture = FALSE;
    CamOsAtomicSet(&pstHandleData->pstUserPictureWorkThreadInfo->stAtomEnable, FALSE);
    if (pstHandleData->pstUserPictureWorkThreadInfo->pstUserPictureThreadHandle)
    {
        if (pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle)
            MI_SYS_TIMER_Mod(gp_hSysDrv, pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle, 1, -1);
        _MI_SYS_IMPL_DestroyThread(&pstHandleData->pstUserPictureWorkThreadInfo->pstUserPictureThreadHandle);
    }
    if (pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle)
    {
        MI_SYS_TIMER_Disable(gp_hSysDrv, pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle);
        MI_SYS_TIMER_UnRegister(gp_hSysDrv, pstHandleData->pstUserPictureWorkThreadInfo->pHwTimerHandle);
    }
    CamOsMemRelease(pstHandleData->pstUserPictureWorkThreadInfo);
    pstHandleData->pstUserPictureWorkThreadInfo = NULL;
    MI_SYS_IMPL_ChnInputPortPutBuf(BufHandle, &pstHandleData->pstBufRef->bufinfo, TRUE);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_FreeUsrProcessBufByModule(MI_SYS_IMPL_ModDev_t *pstModDev)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData, *pstHandleDataTmp;
    MI_SYS_IMPL_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap, *pstDevChnPriMMAHeapTmp;
    MI_SYS_MMA_Allocator_t *pstMmaAllocator, *pstMmaChildrenAlloctor;
    struct CamOsListHead_t removeList;

    Chip_Flush_CacheAllOnAllCPUS();
    CamOsMutexLock(&gp_miSysUserGetbufInfoListMute);
    CAM_OS_INIT_LIST_HEAD(&removeList);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &g_miSysUserGetbufInfoList, stList)
    {
        if (pstHandleData->v2BufInfo)
        {
            MI_SYS_IMPL_BufFieldInfo_t *pstBufInfo = (MI_SYS_IMPL_BufFieldInfo_t *)&pstHandleData->v2BufInfo;

            MI_SYS_BUG_ON(4990, pstBufInfo->mMagicNum != __MI_SYS_BUFINFO_MAGIC_NUM__);
            if (pstBufInfo->mModDev == (MI_VIRT)pstModDev)
            {
                pstHandleData->u8ExtraFlags |= MI_SYS_HANDLE_FLAG_REMOVED;
                CAM_OS_LIST_DEL(&pstHandleData->stList);
                CAM_OS_LIST_ADD(&pstHandleData->stList, &removeList);
            }
        }
    }
    CamOsMutexUnlock(&gp_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &removeList, stList)
    {
        CAM_OS_LIST_DEL(&pstHandleData->stList);
        if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_MMA_ALLOC)
        {
            MI_SYS_Mma_Free(pstHandleData->phyAddr);
            CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstHandleData);
        }
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevChnPriMMAHeap, pstDevChnPriMMAHeapTmp, &g_miSysModulePriMmaHeapDevList[pstModDev->eModuleId], stListDevChnHeap)
    {
        if (pstDevChnPriMMAHeap->au8MmaName[0])
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &pstDevChnPriMMAHeap->stListOfAllocBuffinfo, stList)
            {
                if (pstHandleData->stChnPort.u32DevId == pstModDev->u8DevId)
                {
                    CAM_OS_LIST_DEL(&pstHandleData->stList);
                    MI_SYS_MMA_PrivateDevChnHeapFree(pstModDev, pstHandleData->phyAddr);
                    CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstHandleData);
                }
            }
        }
    }
    CamOsMutexLock(&gp_miSysModulePriMmaHeapDevListMute[E_MI_MODULE_ID_SYS]);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstDevChnPriMMAHeap, &g_miSysModulePriMmaHeapDevList[E_MI_MODULE_ID_SYS], stListDevChnHeap)
    {
        if (pstDevChnPriMMAHeap->au8MmaName[0])
            MI_SYS_CHUNK_ExchangeBufinfo(&pstDevChnPriMMAHeap->stPrivHeapChunkMgr, pstModDev);
    }
    CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[E_MI_MODULE_ID_SYS]);
    CamOsTsemDown(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstMmaAllocator, &g_mmaHeapList, stList)
    {
        MI_SYS_BUG_ON(5045, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        MI_SYS_CHUNK_ExchangeBufinfo(&pstMmaAllocator->stChunkMgr, pstModDev);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstMmaChildrenAlloctor, &pstMmaAllocator->stChildrenList, stList)
        {
            MI_SYS_BUG_ON(5050, pstMmaChildrenAlloctor->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
            MI_SYS_CHUNK_ExchangeBufinfo(&pstMmaChildrenAlloctor->stChunkMgr, pstModDev);
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    return MI_SUCCESS;
}

MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, void *pstModuleParam, CamProcEntry_t *proc_dir_entry)
{
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_SYS_IMPL_DevPass_t *pstDevPasses;
    MI_SYS_IMPL_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap;
    struct CamOsListHead_t *pos;
    MI_U32 s32InitChnCnt = 0, s32InitPassCnt = 0;
    MI_U32 i;

    DBG_ENTER(5074, "");
    MI_SYS_BUG_ON(5076, pstModuleInfo->u8DevInputPortNum > MI_SYS_MAX_INPUT_PORT_CNT);
    MI_SYS_BUG_ON(5077, pstModuleInfo->u8DevOutputPortNum > MI_SYS_MAX_OUTPUT_PORT_CNT);
    MI_SYS_BUG_ON(5078, pstModuleInfo->u8DevPassNum > MI_SYS_MAX_PASS_CNT);
    MI_SYS_BUG_ON(5079, pstModuleInfo->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    if ((MI_U32)pstModuleInfo->eModuleId >= E_MI_MODULE_ID_MAX)
    {
        DBG_EXIT_ERR(5083, "invalid ModuleId:%d\n", pstModuleInfo->eModuleId);
        return NULL;
    }
    if (MI_SYS_IMPL_GetModDevInfoById(pstModuleInfo->eModuleId, pstModuleInfo->u8DevId))
    {
        DBG_EXIT_OK(5089, "");
        return NULL;
    }
    DBG_INFO(5095, "eModuleId:%d, u8DevPassNum:%d u16DevChnNum:%d, u8DevId:%d, u8InputPortNum:%d, u8OutputPortNum:%d, size:%d\n",
             pstModuleInfo->eModuleId, pstModuleInfo->u8DevPassNum, pstModuleInfo->u16DevChnNum, pstModuleInfo->u8DevId, pstModuleInfo->u8DevInputPortNum,
             pstModuleInfo->u8DevOutputPortNum, sizeof(MI_SYS_IMPL_ModDev_t) + sizeof(MI_SYS_IMPL_DevChn_t) * pstModuleInfo->u16DevChnNum);
    pstModDev = CamOsMemAlloc(sizeof(MI_SYS_IMPL_ModDev_t) + sizeof(MI_SYS_IMPL_DevChn_t) * pstModuleInfo->u16DevChnNum);
    if (!pstModDev)
    {
        DBG_EXIT_ERR(5105, "CamOsMemAlloc pstModDev Faild\n");
        return NULL;
    }
    pstModDev->pstDevPasses = NULL;
    pstModDev->u8DevInputPortNum = pstModuleInfo->u8DevInputPortNum;
    pstModDev->u8DevOutputPortNum = pstModuleInfo->u8DevOutputPortNum;
    pstModDev->u16DevChnNum = pstModuleInfo->u16DevChnNum;
    pstModDev->u8DevId = pstModuleInfo->u8DevId;
    pstModDev->eModuleId = pstModuleInfo->eModuleId;
    pstModDev->u8DevPassNum = pstModuleInfo->u8DevPassNum;
    pstModDev->bEnableChnIsrCheck = pstModuleInfo->bEnableChnIsrCheck;
    pstModDev->bDisableQueueTaskWhenRetry = pstModuleInfo->bDisableQueueTaskWhenRetry;
    pstModDev->bEnableSchedFifo = pstModuleInfo->bEnableSchedFifo;
    pstModDev->bUseRingHeapStride = pstModuleInfo->bUseRingHeapStride;
    pstModDev->u64DevAddrRange = pstModuleInfo->u64DevAddrRange;
    pstModDev->u8ThreadPriority = pstModuleInfo->u8ThreadPriority;
    pstModDev->u16CpuMaskAffinity = pstModuleInfo->u16CpuMaskAffinity;
    pstModDev->astModuleDevOps = pstModuleInfo->astModuleDevOps;
    pstModDev->u32MagicNumber = __MI_SYS_MAGIC_NUM__;
    _MI_SYS_IMPL_SuitHeapBaseAddrForDevice(pstModuleInfo->u64DevAddrRange, &pstModDev->phyDevBaseAddr);
    CamOsAtomicSet(&pstModDev->stAtomDevUsdCurrentBufSize, 0);
    CamOsAtomicSet(&pstModDev->stAtomDevUsdPeakBufSize, 0);
    if (pstModDev->u8DevPassNum)
    {
        pstDevPasses = CamOsMemAlloc(sizeof(MI_SYS_IMPL_DevPass_t) * pstModDev->u8DevPassNum);
        if (!pstDevPasses)
        {
            DBG_EXIT_ERR(5135, "CamOsMemAlloc pstDevPasses Failed\n");
            goto fail;
        }
        pstModDev->pstDevPasses = pstDevPasses;
        for (s32InitPassCnt = 0; s32InitPassCnt < pstModDev->u8DevPassNum; s32InitPassCnt++)
        {
            if (_MI_SYS_IMPL_InitDevPass(&pstModDev->pstDevPasses[s32InitPassCnt], pstModDev, &pstModuleInfo->astDevPassOps[s32InitPassCnt]))
                goto fail;
        }
    }
    pstModDev->pUsrData = pUsrData;
    for (s32InitChnCnt = 0; s32InitChnCnt < pstModDev->u16DevChnNum; s32InitChnCnt++)
    {
        pstModDev->astDevChn[s32InitChnCnt].u16ChannelId = s32InitChnCnt;
        if (_MI_SYS_IMPL_InitChannel(&pstModDev->astDevChn[s32InitChnCnt], pstModDev, pstModuleInfo))
            goto fail;
    }
    CamOsMutexLock(&gp_miSysModulePriMmaHeapDevListMute[pstModDev->eModuleId]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[pstModDev->eModuleId])
    {
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_DevChnPrivateMMAHeap_t, stListDevChnHeap);
        if (pstDevChnPriMMAHeap->u8DevId == pstModDev->u8DevId && pstDevChnPriMMAHeap->ePrivatePoolType == E_MI_SYS_PER_DEV_PRIVATE_RING_POOL
            && pstDevChnPriMMAHeap->pstCustAlloc)
        {
            ((MI_SYS_RINGBUF_Heap_t *)MI_SYS_ADAPTOR_AllocatorGetPrivateData(pstDevChnPriMMAHeap->pstCustAlloc))->bUseRingHeapStride =
                pstModDev->bUseRingHeapStride;
            pstModDev->pstHWRingBufCusBufAllocator = pstDevChnPriMMAHeap->pstCustAlloc;
            break;
        }
    }
    CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[pstModDev->eModuleId]);
    MI_SYS_PROC_DevCommonReg(pstModDev, pstModuleParam, proc_dir_entry);
    CamOsRwsemDownWrite(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_ADD_TAIL(&pstModDev->stListModDev, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList);
    CamOsRwsemUpWrite(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    _MI_SYS_IMPL_CreateDevPassThread(pstModDev);
    DBG_EXIT_OK(5191, "");
    return pstModDev;

fail:
    for (i = 0; i < s32InitChnCnt; i++)
        _MI_SYS_IMPL_DeinitChannel(&pstModDev->astDevChn[i]);
    for (i = 0; i < s32InitPassCnt; i++)
    {
        CamOsRwsemDownWrite(&gp_miSysDevPassIdrRWLock);
        CamOsIdrRemove(&gp_miSysDevPassIdr, pstModDev->pstDevPasses[i].s32DevPassIdr);
        CamOsRwsemUpWrite(&gp_miSysDevPassIdrRWLock);
    }
    for (i = 0; i < s32InitPassCnt; i++)
        _MI_SYS_IMPL_DeInitDevPass(&pstModDev->pstDevPasses[i], pstModDev);
    if (pstModDev->pstDevPasses)
        CamOsMemRelease(pstModDev->pstDevPasses);
    CamOsMemRelease(pstModDev);
    return NULL;
}

MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDevRel(mi_sys_ModuleDevInfoRel_t *pstModDevInfo, void *pUsrData, void *pstModuleParam, CamProcEntry_t *proc_dir_entry)
{
    MI_SYS_IMPL_ModDev_t *pstModDev;

    DBG_ENTER(5225, "");
    MI_SYS_BUG_ON(5227, !pstModDevInfo);
    if (MI_SYS_IMPL_GetModDevInfoById(pstModDevInfo->eModuleId, pstModDevInfo->u8DevId))
    {
        DBG_EXIT_OK(5231, "");
        return NULL;
    }
    DBG_INFO(5237, "eModuleId:%d, u8DevId:%d, size:%d\n", pstModDevInfo->eModuleId, pstModDevInfo->u8DevId,
             sizeof(MI_SYS_IMPL_ModDev_t) + sizeof(MI_SYS_IMPL_DevChn_t));
    pstModDev = CamOsMemAlloc(sizeof(MI_SYS_IMPL_ModDev_t) + sizeof(MI_SYS_IMPL_DevChn_t));
    if (!pstModDev)
    {
        DBG_EXIT_ERR(5243, "CamOsMemAlloc pstModDev Faild\n");
        return NULL;
    }
    pstModDev->u32MagicNumber = __MI_SYS_MAGIC_NUM__;
    pstModDev->eModuleId = pstModDevInfo->eModuleId;
    pstModDev->u8DevId = pstModDevInfo->u8DevId;
    _MI_SYS_IMPL_SuitHeapBaseAddrForDevice(pstModDevInfo->u64DevAddrRange, &pstModDev->phyDevBaseAddr);
    CamOsAtomicSet(&pstModDev->stAtomDevUsdCurrentBufSize, 0);
    CamOsAtomicSet(&pstModDev->stAtomDevUsdPeakBufSize, 0);
    pstModDev->pUsrData = pUsrData;
    MI_SYS_PROC_DevCommonReg(pstModDev, pstModuleParam, proc_dir_entry);
    CamOsRwsemDownWrite(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_ADD_TAIL(&pstModDev->stListModDev, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList);
    CamOsRwsemUpWrite(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    DBG_EXIT_OK(5266, "");
    return pstModDev;
}

MI_S32 MI_SYS_IMPL_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle)
{
    MI_U32 i;
    struct CamOsListHead_t *pos;
    int find = 0;
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5278, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    DBG_KMSG(5280, "eModuleId:%d, u8DevPassNum:%d u16DevChnNum:%d, u8DevId:%d, u8InputPortNum:%d, u8OutputPortNum:%d\n", pstModDev->eModuleId,
             pstModDev->u8DevPassNum, pstModDev->u16DevChnNum, pstModDev->u8DevId, pstModDev->u8DevInputPortNum, pstModDev->u8DevOutputPortNum);
    CamOsRwsemDownWrite(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_stMiSysModRefDbgParam.stMiSysGlobalDevList)
    {
        if (pos == &pstModDev->stListModDev)
        {
            find = 1;
            break;
        }
    }
    MI_SYS_BUG_ON(5293, !find);
    CamOsRwsemUpWrite(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    MI_SYS_PROC_DevCommonUnReg(pstModDev);
    _MI_SYS_IMPL_UnBindAllDevPasses(pstModDev);
    _MI_SYS_IMPL_DestroyDevPassThread(pstModDev);
    CamOsRwsemDownWrite(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_DEL(&pstModDev->stListModDev);
    CamOsRwsemUpWrite(&g_stMiSysModRefDbgParam.pstMiSysGlobalDevListRwSemlock);
    MI_SYS_IMPL_FreeUsrProcessBufByModule(pstModDev);
    for (i = 0; i < pstModDev->u8DevPassNum; i++)
    {
        CamOsRwsemDownWrite(&gp_miSysDevPassIdrRWLock);
        CamOsIdrRemove(&gp_miSysDevPassIdr, pstModDev->pstDevPasses[i].s32DevPassIdr);
        CamOsRwsemUpWrite(&gp_miSysDevPassIdrRWLock);
    }
    for (i = 0; i < pstModDev->u16DevChnNum; i++)
        _MI_SYS_IMPL_DeinitChannel(&pstModDev->astDevChn[i]);
    for (i = 0; i < pstModDev->u8DevPassNum; i++)
        _MI_SYS_IMPL_DeInitDevPass(&pstModDev->pstDevPasses[i], pstModDev);
    if (pstModDev->pstDevPasses)
        CamOsMemRelease(pstModDev->pstDevPasses);
    DBG_KMSG(5330, "end\n");
    CamOsMemRelease(pstModDev);
    return MI_SUCCESS;
}

MI_BOOL MI_SYS_IMPL_MprotectIsEnableMiuProtect(void)
{
    return g_stMiSysModParam.bEnableMiuProtect;
}

void MI_SYS_IMPL_FlushInputPortTasks(MI_SYS_IMPL_InputPort_t *pstNextInputPort, const char *caller)
{
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    MI_S64 s64BegTime = _mi_sys_GetBootTimeInNs();
    MI_S64 s64ResetTime = s64BegTime;
    MI_S64 s64CurTime;

    MI_SYS_BUG_ON(5347, !pstNextInputPort || pstNextInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstChnPass = pstNextInputPort->pstChnPass;
    MI_SYS_BUG_ON(5350, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevPass = pstChnPass->pstDevPass;
    MI_SYS_BUG_ON(5353, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5354, pstDevPass != pstNextInputPort->pstDevPass);
    MI_SYS_INFERGRAPH_EnsureInputPortFifoEmpty(pstDevPass, pstNextInputPort, FALSE);
    while (CamOsAtomicRead(&pstNextInputPort->stAtomUsrInputPortBufQueueInjectBufCnt) + CamOsAtomicRead(&pstNextInputPort->stAtomUsrInputPortBufQueuePipeInBufCnt))
    {
        CamOsMsSleep(10);
        s64CurTime = _mi_sys_GetBootTimeInNs();
        if (s64CurTime - s64BegTime > 1000000000LL)
        {
            DBG_ERR(5372,
                    "[waiting channnel taskdone not finished in one seconds[caller:%s].\nmodule id[%u] dev id[%u] pass id[%u] channel id[%d] port id[%u]! "
                    "workingTask[%u] rewindTask[%u], stAtomUsrInputPortBufQueuePipeInBufCnt[%u], stAtomUsrInputPortBufQueueInjectBufCnt[%u]\n",
                    caller, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstChnPass->pstDevPass->u8PassId,
                    pstChnPass->pstDevChn->u16ChannelId, pstNextInputPort->u8PortId, MI_SYS_PASS_GetWorkingInputTaskCnt(pstNextInputPort),
                    MI_SYS_PASS_GetLazzyRewindInputTaskCnt(pstNextInputPort), CamOsAtomicRead(&pstNextInputPort->stAtomUsrInputPortBufQueuePipeInBufCnt),
                    CamOsAtomicRead(&pstNextInputPort->stAtomUsrInputPortBufQueueInjectBufCnt));
            s64BegTime = s64CurTime;
        }
        if (s64CurTime - s64ResetTime > 5000000000LL)
        {
            if (pstDevPass->pstLastCmdQ)
                MI_SYS_CMDQ_ResetIsrNotify(pstDevPass->pstLastCmdQ->s32CmdqId, pstDevPass);
            s64ResetTime = s64CurTime;
        }
    }
}

MI_S32 MI_SYS_IMPL_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId)
{
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort = MI_SYS_PASS_GetOutputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);

    pstOutputPort->bPortEnable = TRUE;
    pstOutputPort->u32UsrGetFifoBufQueueAddCnt = 0;
    pstOutputPort->u32UsrGetFifoBufQueueDiscardCnt = 0;
    DBG_INFO(5400, "eModuleId:%d, u8DevId:%d, u16ChnId:%d, u8PassId:%d u8PortId:%d pstOutputPort[0x%px]\n", pstModDev->eModuleId, pstModDev->u8DevId, u16ChnId,
             u8PassId, u8PortId, pstOutputPort);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_S32 s32TimeOutMs)
{
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_S32 s32Ret = MI_SUCCESS;

    pstOutputPort = MI_SYS_PASS_GetOutputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    if (!pstOutputPort->bPortEnable)
        return MI_SUCCESS;
    CamOsTsemDown(&pstOutputPort->pstPortSateSemlock);
    pstOutputPort->bPortEnable = FALSE;
    CamOsTsemUp(&pstOutputPort->pstPortSateSemlock);
    if (s32TimeOutMs)
    {
        if (s32TimeOutMs < 0)
            s32TimeOutMs = 100;
        if (CamOsConditionTimedWait(&pstOutputPort->pstCondWaitBufClear, !CamOsAtomicRead(&pstOutputPort->stAtomUsrOutputPortBufQueuePipeBufCnt), s32TimeOutMs))
        {
            DBG_WRN(5433, "eModuleId:%d, u8DevId:%d, u8PortId:%d, usrOutputPortBufQueuePipeInBufCnt %d \n", pstOutputPort->pstDevPass->pstModDev->eModuleId,
                    pstOutputPort->pstDevPass->pstModDev->u8DevId, pstOutputPort->u8PortId,
                    CamOsAtomicRead(&pstOutputPort->stAtomUsrOutputPortBufQueuePipeBufCnt));
            pstOutputPort->bPortEnable = TRUE;
            s32Ret = MI_ERR_SYS_BUSY;
        }
    }
    while ((pstBufRef = MI_SYS_BUF_RemoveFromQueueTail(&pstOutputPort->stUsrGetFifoBufQueue)) != NULL)
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    pstOutputPort->u32UsrGetFifoBufQueueAddCnt = 0;
    pstOutputPort->u32UsrGetFifoBufQueueDiscardCnt = 0;
    while ((pstBufRef = MI_SYS_BUF_RemoveFromQueueTail(&pstOutputPort->stDrvBkRefFifoQueue)) != NULL)
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    MI_SYS_FRC_ResetOutputPort(pstOutputPort);
    return s32Ret;
}

MI_S32 MI_SYS_IMPL_SetMaxEnqueueTasks(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_U16 u16ChannelId, MI_U32 u32MaxTasksNum)
{
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;

    MI_SYS_BUG_ON(5471, !pstModDev);
    if (u8PassId >= pstModDev->u8DevPassNum || u16ChannelId >= pstModDev->u16DevChnNum)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    pstChnPass = &pstModDev->astDevChn[u16ChannelId].pastChnPass[u8PassId];
    pstChnPass->u8MaxEnqueueTasks = u32MaxTasksNum;
    CamOsPrintf("found module id[%u] dev id[%u] pass id[%u] channel id[%d] u8MaxEnqueueTasks[%u]\n", pstChnPass->pstDevPass->pstModDev->eModuleId,
                pstChnPass->pstDevPass->pstModDev->u8DevId, pstChnPass->pstDevPass->u8PassId, pstChnPass->pstDevChn->u16ChannelId, pstChnPass->u8MaxEnqueueTasks);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5496, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5497, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5498, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5499, u8PortId >= pstModDev->u8DevOutputPortNum);
    pstOutputPort = MI_SYS_PASS_GetOutputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5502, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    _MI_SYS_IMPL_InitBufExtraConf(&pstOutputPort->stOutputBufExtraRequirements);
    MI_SYS_IMPL_MergeBufExtraRequirement(&pstOutputPort->stOutputBufExtraRequirements, pstBufExtraConf);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    struct CamOsListHead_t *pos;
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5518, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5519, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5520, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5521, u8PortId >= pstModDev->u8DevOutputPortNum);
    MI_SYS_BUG_ON(5522, !pstBufExtraConf);
    pstOutputPort = MI_SYS_PASS_GetOutputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5525, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
    stBufExtraConf = pstOutputPort->stOutputBufExtraRequirements;
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_IMPL_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON(5533, pstCurInputPort->pstBindPeerOutputPort != pstOutputPort);
        MI_SYS_IMPL_MergeBufExtraRequirement(&stBufExtraConf, &pstCurInputPort->stInputBufExtraConf);
    }
    *pstBufExtraConf = stBufExtraConf;
    CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_BOOL bClear)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5548, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5549, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5550, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5551, u8PassId >= pstModDev->u8DevPassNum);
    MI_SYS_BUG_ON(5552, u8PortId >= pstModDev->u8DevOutputPortNum);
    pstOutputPort = MI_SYS_PASS_GetOutputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5555, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    pstOutputPort->bClearWholeBuf = bClear;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5567, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5568, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5569, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5570, u8PassId >= pstModDev->u8DevPassNum);
    MI_SYS_BUG_ON(5571, u8PortId >= pstModDev->u8DevInputPortNum);
    pstInputPort = MI_SYS_PASS_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5574, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    _MI_SYS_IMPL_InitBufExtraConf(&pstInputPort->stInputBufExtraConf);
    MI_SYS_IMPL_MergeBufExtraRequirement(&pstInputPort->stInputBufExtraConf, pstBufExtraConf);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf = {0};
    struct CamOsListHead_t *pos;
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5589, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5590, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5591, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5592, u8PassId >= pstModDev->u8DevPassNum);
    MI_SYS_BUG_ON(5593, u8PortId >= pstModDev->u8DevInputPortNum);
    MI_SYS_BUG_ON(5594, !pstBufExtraConf);
    pstInputPort = MI_SYS_PASS_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5597, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstOutputPort = pstInputPort->pstBindPeerOutputPort;
    if (pstOutputPort)
    {
        MI_SYS_BUG_ON(5602, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
        stBufExtraConf = pstOutputPort->stOutputBufExtraRequirements;
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
        {
            MI_SYS_IMPL_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);

            MI_SYS_BUG_ON(5610, pstOutputPort != pstCurInputPort->pstBindPeerOutputPort);
            MI_SYS_IMPL_MergeBufExtraRequirement(&stBufExtraConf, &pstCurInputPort->stInputBufExtraConf);
        }
        CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
    }
    *pstBufExtraConf = stBufExtraConf;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_BOOL bClear)
{
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5625, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5626, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5627, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5628, u8PassId >= pstModDev->u8DevPassNum);
    MI_SYS_BUG_ON(5629, u8PortId >= pstModDev->u8DevInputPortNum);
    pstInputPort = MI_SYS_PASS_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5632, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstInputPort->bClearWholeBuf = bClear;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId)
{
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;
    MI_SYS_IMPL_InputPort_t *pstInputPort = MI_SYS_PASS_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);

    pstInputPort->bPortPreEnable = TRUE;
    pstInputPort->bPortEnable = TRUE;
    DBG_INFO(5649, "eModuleId:%d, u8DevId:%d, u16ChnId:%d, u8PassId:%d u8PortId:%d pstInputPort[0x%px]\n", pstModDev->eModuleId, pstModDev->u8DevId, u16ChnId,
             u8PassId, u8PortId, pstInputPort);
    DBG_EXIT_OK(5651, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U64 u64SidebandMsg)
{
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5661, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5662, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5663, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5664, u8PortId >= pstModDev->u8DevInputPortNum);
    pstInputPort = MI_SYS_PASS_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5667, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstInputPort->u64SidebandMsg = u64SidebandMsg;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetOutputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U64 *pu64SidebandMsg, MI_BOOL bClearSidebandMsg)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_U64 u64SidebandMsg = 0;
    MI_BOOL bSideBandMsgSetted = FALSE;
    struct CamOsListHead_t *pos;
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(5682, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5683, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(5684, u16ChnId >= pstModDev->u16DevChnNum);
    MI_SYS_BUG_ON(5685, u8PortId >= pstModDev->u8DevOutputPortNum);
    MI_SYS_BUG_ON(5686, !pu64SidebandMsg);
    pstOutputPort = MI_SYS_PASS_GetOutputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    MI_SYS_BUG_ON(5689, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_IMPL_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON(5696, pstCurInputPort->pstBindPeerOutputPort != pstOutputPort);
        if (pstCurInputPort->u64SidebandMsg)
        {
            if (bSideBandMsgSetted && u64SidebandMsg != pstCurInputPort->u64SidebandMsg)
            {
                DBG_WRN(5704, "pstCurInputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d\n", pstCurInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                        pstCurInputPort->pstChnPass->pstDevChn->pstModDev->u8DevId, pstCurInputPort->pstChnPass->u8PassId,
                        pstCurInputPort->pstChnPass->pstDevChn->u16ChannelId, pstCurInputPort->u8PortId);
                DBG_WRN(5709, "pstOutputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d\n", pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                        pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId, pstOutputPort->pstChnPass->u8PassId,
                        pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->u8PortId);
                u64SidebandMsg = 0;
                DBG_WRN(5713, "The side msgs from input ports  are different, we will ingore it instead(%llx %llx).\n", u64SidebandMsg,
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
    CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
    *pu64SidebandMsg = u64SidebandMsg;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_S32 s32TimeOutMs)
{
    MI_SYS_BUF_Ref_t *pstBufRef, *pstBufTmp;
    MI_SYS_IMPL_InputPort_t *pstInputPort;

    pstInputPort = MI_SYS_PASS_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);
    if (!pstInputPort->bPortPreEnable && !pstInputPort->bPortEnable)
        return MI_SUCCESS;
    CamOsTsemDown(&pstInputPort->pstPortSateSemlock);
    pstInputPort->bPortPreEnable = FALSE;
    CamOsTsemUp(&pstInputPort->pstPortSateSemlock);
    if (s32TimeOutMs)
    {
        MI_S32 s32WaitMs = 0;

        if (s32TimeOutMs < 0)
            s32TimeOutMs = 100;
        while (1)
        {
            MI_SYS_BindType_e eBindType = pstInputPort->eBindType;
            MI_SYS_IMPL_OutputPort_t *pstOutputPort = MI_SYS_IMPL_GetInputportPeer(pstInputPort);
            MI_S32 s32PipeBufCnt;

            if ((eBindType != E_MI_SYS_BIND_TYPE_HW_RING && eBindType != E_MI_SYS_BIND_TYPE_REALTIME) || !pstOutputPort)
                break;
            CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
            s32PipeBufCnt = CamOsAtomicRead(&pstOutputPort->stAtomUsrOutputPortBufQueuePipeBufCnt);
            CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
            if (!s32PipeBufCnt)
                break;
            CamOsMsSleep(10);
            s32WaitMs += 10;
            if (s32WaitMs > s32TimeOutMs)
            {
                DBG_ERR(5792, "eModuleId:%d, u8DevId:%d, u8PortId:%d, wait hw_ring bind peer output port timeout, stAtomUsrOutputPortBufQueuePipeBufCnt %d\n",
                        pstInputPort->pstDevPass->pstModDev->eModuleId, pstInputPort->pstDevPass->pstModDev->u8DevId, pstInputPort->u8PortId, s32PipeBufCnt);
                break;
            }
        }
    }
    CamOsTsemDown(&pstInputPort->pstPortSateSemlock);
    pstInputPort->bPortEnable = FALSE;
    CamOsTsemUp(&pstInputPort->pstPortSateSemlock);
    CamOsTsemDown(&pstInputPort->pstDevPass->pstInputWorkingQueueSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->stCurWorkingInputQueue, stListInPort)
    {
        CAM_OS_LIST_DEL(&pstBufRef->stListInPort);
        CAM_OS_LIST_DEL(&pstBufRef->stListInPass);
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->stDirectInputQueue, stListInPort)
    {
        CAM_OS_LIST_DEL(&pstBufRef->stListInPort);
        CAM_OS_LIST_DEL(&pstBufRef->stListInPass);
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->pstInputWorkingQueueSemlock);
    while ((pstBufRef = MI_SYS_BUF_RemoveFromQueueTail(&pstInputPort->stDrvBkRefFifoQueue)) != NULL)
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    MI_SYS_FRC_ResetInputPort(pstInputPort);
    if (s32TimeOutMs)
    {
        CamOsConditionTimedWait(&pstInputPort->pstCondWaitBufClear,
                                CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueueInjectBufCnt) + CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueuePipeInBufCnt) == 0,
                                s32TimeOutMs);
        if (CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueueInjectBufCnt) + CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueuePipeInBufCnt))
        {
            DBG_WRN(5844, "eModuleId:%d, u8DevId:%d, u8PortId:%d, stAtomUsrInputPortBufQueueInjectBufCnt %d, stAtomUsrInputPortBufQueuePipeInBufCnt %d\n",
                    pstInputPort->pstDevPass->pstModDev->eModuleId, pstInputPort->pstDevPass->pstModDev->u8DevId, pstInputPort->u8PortId,
                    CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueueInjectBufCnt), CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueuePipeInBufCnt));
            CamOsTsemDown(&pstInputPort->pstPortSateSemlock);
            pstInputPort->bPortPreEnable = TRUE;
            pstInputPort->bPortEnable = TRUE;
            CamOsTsemUp(&pstInputPort->pstPortSateSemlock);
            return MI_ERR_SYS_BUSY;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId)
{
    MI_SYS_IMPL_DevChn_t *pstDevChn;
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    if (!miSysDrvHandle)
    {
        DBG_ERR(5869, "miSysDrvHandle:%px\n", miSysDrvHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDevChn = _MI_SYS_IMPL_GetChannelByIdInfo(miSysDrvHandle, u16ChnId);
    MI_SYS_BUG_ON(5875, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5876, !pstModDev->u8DevPassNum);
    MI_SYS_BUG_ON(5878, MI_SYS_IMPL_BindAndEnableAllInnerPasses(pstModDev, u16ChnId));
    if (MI_DEVICE_IsMmExist())
        pstDevChn->s32Pid = MI_DEVICE_GetTgid();
    pstDevChn->u32VirtRunCount = 0;
    pstDevChn->bChnEnable = TRUE;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId)
{
    MI_SYS_IMPL_DevChn_t *pstDevChn;
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    if (!miSysDrvHandle)
    {
        DBG_ERR(5900, "miSysDrvHandle:%px\n", miSysDrvHandle);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDevChn = _MI_SYS_IMPL_GetChannelByIdInfo(miSysDrvHandle, u16ChnId);
    MI_SYS_BUG_ON(5906, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5907, !pstModDev->u8DevPassNum);
    if (!pstDevChn->bChnEnable)
        return MI_SUCCESS;
    pstDevChn->bChnEnable = FALSE;
    pstDevChn->u32VirtRunCount = 2;
    MI_SYS_IMPL_UnBindAndDisableAllInnerPasses(pstModDev, u16ChnId);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetPeerOutputPortCusAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8InputportId, mi_sys_Allocator_t *pstUserAllocator)
{
    MI_SYS_IMPL_InputPort_t *pstInputPort = MI_SYS_PASS_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8InputportId);
    MI_SYS_IMPL_OutputPort_t *pstOutputPort = pstInputPort->pstBindPeerOutputPort;

    if (pstOutputPort)
    {
        MI_SYS_BUG_ON(5934, CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
        MI_SYS_BUG_ON(5936, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        _MI_SYS_IMPL_CheckInputOutputBindCoherence(pstInputPort, pstOutputPort);
        if (pstUserAllocator)
            pstUserAllocator->pstOps->OnRef(pstUserAllocator);
        CamOsTsemDown(&pstOutputPort->pstCusBufAllocatorSemlock);
        if (pstOutputPort->pstCusBufAllocator)
            pstOutputPort->pstCusBufAllocator->pstOps->OnUnref(pstOutputPort->pstCusBufAllocator);
        pstOutputPort->pstCusBufAllocator = pstUserAllocator;
        CamOsTsemUp(&pstOutputPort->pstCusBufAllocatorSemlock);
        return MI_SUCCESS;
    }
    MI_SYS_BUG_ON(5956, !CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList));
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_S32 MI_SYS_IMPL_ReadUuid(MI_U64 *u64Uuid)
{
    int ret = msys_read_uuid(u64Uuid);

    if (ret)
    {
        DBG_ERR(5967, "Fail!");
        return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

static mi_sys_PollFlag_e _MI_SYS_IMPL_PollFdState(mi_sys_PollFile_t *c)
{
    mi_sys_PollFlag_e ePollFlag = E_MI_COMMON_POLL_NOT_READY;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;

    if (c)
    {
        pstOutputPort = c->private;
        if (pstOutputPort && pstOutputPort->pstPollFile && pstOutputPort->stUsrGetFifoBufQueue.s32QueueBufCount)
            ePollFlag = E_MI_COMMON_FRAME_READY_FOR_READ;
    }
    return ePollFlag;
}

static void _MI_SYS_IMPL_ReleaseFd(mi_sys_PollFile_t *c)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON(5999, !c);
    pstOutputPort = c->private;
    if (pstOutputPort && pstOutputPort->pstPollFile)
        pstOutputPort->pstPollFile = NULL;
}

MI_S32 MI_SYS_IMPL_GetPollData(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate, MI_S32 s32Fd)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_S32 s32Ret;

    MI_SYS_BUG_ON(6016, !pPrivate);
    MI_SYS_BUG_ON(6017, !pstChnPort);
    DBG_INFO(6019, "eModId:%d, u8DevId:%d, u16ChnId:%d, u8PortId:%d\n", pstChnPort->eModId, pstChnPort->u32DevId, pstChnPort->u32ChnId, pstChnPort->u32PortId);
    pstOutputPort = MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    s32Ret = MI_SYS_POLL_GetPoll(&pstOutputPort->pstPollFile, _MI_SYS_IMPL_PollFdState, _MI_SYS_IMPL_ReleaseFd, pstOutputPort, s32Fd);
    if (!s32Ret)
        *pPrivate = pstOutputPort->pstPollFile;
    DBG_INFO(6031, "pstPollFile:%px\n", pstOutputPort->pstPollFile);
    return s32Ret;
}

MI_S32 MI_SYS_IMPL_GetModuleMMaHeapName(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize)
{
    MI_SYS_MMA_Allocator_t *pstMmaAllocator;
    struct CamOsListHead_t *pos, *q;
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(6046, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);
    MI_SYS_BUG_ON(6047, !pu8MmaHeapName);
    CamOsTsemDown(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_MMA_Allocator_t, stList);
        MI_SYS_BUG_ON(6052, !u32MmaHeapNameSize);
        MI_SYS_BUG_ON(6053, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        if (pstModDev->eModuleId == E_MI_MODULE_ID_VDEC || pstModDev->eModuleId == E_MI_MODULE_ID_VENC)
        {
            if (!CamOsStrncmp(pstMmaAllocator->au8HeapName, pu8MmaHeapName, u32MmaHeapNameSize))
            {
                CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
                return MI_SUCCESS;
            }
            if (!CamOsStrncmp(pstMmaAllocator->au8HeapName, "mma_heap_codec", CamOsStrlen("mma_heap_codec")))
            {
                CamOsStrncpy(pu8MmaHeapName, pstMmaAllocator->au8HeapName, u32MmaHeapNameSize);
                CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
                return MI_SUCCESS;
            }
        }
        else if (pstModDev->eModuleId == E_MI_MODULE_ID_IPU)
        {
            if (!CamOsStrncmp(pstMmaAllocator->au8HeapName, "mma_heap_ipu", CamOsStrlen("mma_heap_ipu")))
            {
                CamOsStrncpy(pu8MmaHeapName, pstMmaAllocator->au8HeapName, u32MmaHeapNameSize);
                CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
                return MI_SUCCESS;
            }
        }
        else if (pstModDev->eModuleId == E_MI_MODULE_ID_DSP)
        {
            if (!CamOsStrncmp(pstMmaAllocator->au8HeapName, "mma_heap_dsp", CamOsStrlen("mma_heap_dsp")))
            {
                CamOsStrncpy(pu8MmaHeapName, pstMmaAllocator->au8HeapName, u32MmaHeapNameSize);
                CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
                return MI_SUCCESS;
            }
        }
        else
        {
            CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
            return MI_ERR_SYS_NOT_SUPPORT;
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    return MI_SYS_MMA_AllocSubHeap(pstModDev, pu8MmaHeapName, u32MmaHeapNameSize, u32MmaSize);
}

MI_S32 MI_SYS_IMPL_GetDeviceBaseAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY *pphyAddr)
{
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(6103, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);
    MI_SYS_BUG_ON(6104, !pphyAddr);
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
    for (i = 0; i < sgs_driver_boot_mmap_reserved_buffer_num; i++)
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
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    struct CamOsListHead_t *pos;

    if (!pstChnPort || !pstRetConf)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    pstModDev = MI_SYS_IMPL_GetModDevInfoById(pstChnPort->eModId, pstChnPort->u8DevId);
    if (!pstModDev)
        return MI_ERR_SYS_FAILED;
    pstOutputPort = &pstModDev->astDevChn[pstChnPort->u16ChnId].pastChnPass[pstChnPort->u8PassId].pstOutputPorts[pstChnPort->u8PortId];
    if (!pstOutputPort || CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList))
        return MI_ERR_SYS_FAILED;
    *pstRetConf = pstOutputPort->stOutputBufExtraRequirements;
    CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        pstInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);
        
        MI_SYS_BUG_ON(6177, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        MI_SYS_IMPL_MergeBufExtraRequirement(pstRetConf, &pstInputPort->stInputBufExtraConf);
    }
    CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetSidebandData(MI_SYS_BUF_HANDLE handle, MI_U32 u32DataType, MI_SYS_SidebandData_t *pstSidebandData)
{
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData;
    mi_sys_ModParaInfoArray_t stModParainfoArray;
    MI_U32 u32TargetSize;
    void *targetAddr;

    CamOsMutexLock(&gp_miSysBufHandleIdrMutex);
    pstHandleData = CamOsIdrFind(&gp_miSysBufHandleIdr, handle);
    if (!pstHandleData)
    {
        DBG_ERR(6242, "BufHandle error %llu\n", handle);
        CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsMemset(&stModParainfoArray, 0, sizeof(stModParainfoArray));
    if (g_miSysInternalApis.mi_sys_GetModParaInfoArray(&pstHandleData->pstBufRef->bufinfo, &stModParainfoArray) != MI_SUCCESS)
    {
        CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
        DBG_ERR(6251, "Get ModParainfo error\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsMutexUnlock(&gp_miSysBufHandleIdrMutex);
    switch (u32DataType)
    {
        case 1:
            targetAddr = &stModParainfoArray.u32FrameId;
            u32TargetSize = sizeof(stModParainfoArray.u32FrameId);
            break;
        case 2:
            targetAddr = stModParainfoArray.stAeInfo;
            u32TargetSize = sizeof(stModParainfoArray.stAeInfo[0]);
            break;
        case 3:
            targetAddr = &stModParainfoArray.u64FrameStartPts;
            u32TargetSize = sizeof(stModParainfoArray.u64FrameStartPts);
            break;
        default:
            DBG_ERR(6270, "datatype %d error", u32DataType);
            return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstSidebandData->u32Size < u32TargetSize)
    {
        DBG_ERR(6276, "SidebandData Size %d < target size %d", pstSidebandData->u32Size, u32TargetSize);
        return MI_ERR_SYS_FAILED;
    }
    pstSidebandData->u32Size = u32TargetSize - CamOsCopyToUpperLayer(pstSidebandData->pVirAddr, targetAddr, u32TargetSize);
    return MI_SUCCESS;
}

MI_U16 MI_SYS_IMPL_Lcm(MI_U16 value1, MI_U16 value2)
{
    MI_U32 num1;
    MI_U32 num2;
    MI_U32 r;

    if (value1 == value2 || value1 == 0)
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
    do
    {
        r = num1 % num2;
        num1 = num2;
        num2 = r;
    } while (num2 != 0);
    return CamOsMathDivU64((MI_U64)value1 * value2, num1, NULL);
}

void MI_SYS_IMPL_MergeBufExtraRequirement(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_SYS_FrameBufExtraConfig_t *pstSrcConf)
{
    MI_SYS_BUG_ON(6326, !pstDstConf || !pstSrcConf);
    pstDstConf->u16BufHAlignment = MI_SYS_IMPL_Lcm(pstDstConf->u16BufHAlignment, pstSrcConf->u16BufHAlignment);
    pstDstConf->u16BufVAlignment = MI_SYS_IMPL_Lcm(pstDstConf->u16BufVAlignment, pstSrcConf->u16BufVAlignment);
    pstDstConf->u16BufChromaAlignment = MI_SYS_IMPL_Lcm(pstDstConf->u16BufChromaAlignment, pstSrcConf->u16BufChromaAlignment);
    pstDstConf->u16BufCompressAlignment = MI_SYS_IMPL_Lcm(pstDstConf->u16BufCompressAlignment, pstSrcConf->u16BufCompressAlignment);
    pstDstConf->u16BufExtraSize = pstDstConf->u16BufExtraSize > pstSrcConf->u16BufExtraSize ? pstDstConf->u16BufExtraSize : pstSrcConf->u16BufExtraSize;
    if (pstSrcConf->bClearPadding)
        pstDstConf->bClearPadding |= 1;
}

