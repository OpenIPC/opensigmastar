// SPDX-License-Identifier: GPL-2.0
/*
 * mi_vpe.ko for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * 4.9.84 module. Builds against OpenIPC's sigmastar-infinity6 kernel with
 * infinity6-ssc009a.config.
 *
 * "Stock" in the comments means SigmaStar's binary. "Vendor bug" comments mark
 * its faults; docs/infinity6-vendor-bugs.md lists them.
 *
 * Struct and field names are inferred from use. Unused members are unknown.
 */
#include <linux/atomic.h>
#include <linux/bug.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/gfp.h>
#include <linux/hash.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/kmod.h>
#include <linux/ktime.h>
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/semaphore.h>
#include <linux/slab.h>
#include <linux/stddef.h>
#include <linux/string.h>
#include <linux/time64.h>
#include <linux/timekeeping.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

#include "mi_common.h"

struct mi_device;
struct proc_dir_entry;

#define MI_VPE_IMPL_C_FILE "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"
#define __MI_VPE_DEV_MAGIC__ 0x56504544
#define MI_VPE_DEV_MAGIC 0x56504544
/* The MI log gate: the global level above min, or a function or file match. */
#define SCL_ENQ_LOG_ON(min, fn)                                \
	(MI_DEVICE_GetDebugLevel() > (min) ||                  \
	 MI_DEVICE_IsDebugFuncMatch(fn) ||                     \
	 MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
/* The MI log gate: the global level above min, or a function or file match. */
#define VPE_LOG_ON(min, fn)                                    \
	(MI_DEVICE_GetDebugLevel() > (min) ||                  \
	 MI_DEVICE_IsDebugFuncMatch(fn) ||                     \
	 MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))

typedef int (*mi_vpe_dump_fn)(void *, void *, const char *, ...);

extern int MHalIspApiGet(u32 chn, u32 ctrl_id, u32 data_len, void *data);
extern int MHalIspApiSet(u32 chn, u32 ctrl_id, u32 data_len, void *data);
extern int MHalIspGetHdrFifoFull(void);
extern void MHalIspResetHdrFifoFull(void);
extern int MHalVpeCreateIspInstance(void *ops, void *attr, u32 *instance);
extern int MHalVpeCreateSclInstance(void *ops, void *attr, u32 *instance);
extern bool MHalVpeDeInit(void);
extern int MHalVpeDestroyIqInstance(u32 instance);
extern int MHalVpeDestroyIspInstance(u32 instance);
extern int MHalVpeDestroySclInstance(u32 instance);
extern void MHalVpeGetCaps(void *caps);
extern bool MHalVpeInit(void *alloc_ops, u32 arg2);
extern int MHalVpeIspAssignMetadataBuffer(u32 instance, void *buf);
extern bool MHalVpeIspDbgLevel(u8 *level);
extern int MHalVpeIspGetCaps(u32 instance, u32 *caps);
extern int MHalVpeIspInputConfig(u32 hMhal, void *cfg);
extern int MHalVpeIspProcess(u32 hMhal, void *cmdq, void *cmd);
extern int MHalVpeIspRotationConfig(u32 hMhal, void *cfg);
extern u32 MHalVpeSclCheckIrq(u32 handle);
extern void MHalVpeSclClearIrq(u32 handle);
extern int MHalVpeSclCropConfig(u32 hMhal, void *cfg);
extern bool MHalVpeSclDbgLevel(u8 *level);
extern int MHalVpeSclDmaPortConfig(u32 hMhal, void *cfg);
extern int MHalVpeSclEnableIrq(u32 mask);
extern bool MHalVpeSclGetIrqNum(u32 *irq, u32 arg2);
extern int MHalVpeSclInputConfig(u32 hMhal, void *cfg);
extern int MHalVpeSclPortMirrorFlipConfig(u32 hMhal, void *cfg);
extern int MHalVpeSclPortSizeConfig(u32 hMhal, void *cfg);
extern bool MHalVpeSclPreCropConfig(void *instance, void *cfg);
extern int MHalVpeSclProcess(u32 hMhal, void *cmdq, void *cmd);
extern int MHalVpeSclSetWaitDone(u32 hMhal, u32 arg2, u8 mode);
extern void MHal_VIF_GetInputMask(u32 handle, u8 *mask);
extern void MHal_VIF_InputMask(u32 handle, u32 mask);
extern int MI_COMMON_Print(const char *fmt, ...);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *dir);
extern int MI_SYSCFG_GetMmapInfo(const char *name, void **info);
extern void MI_SYS_LOG_IMPL_PrintLog(const char *fmt, ...);
extern int mi_rgn_NotifyFenceDone(u64 u64Fence);
extern int mi_rgn_VpeProcess(void *info, void *cmdq, u64 *fence);
extern int mi_sys_DisableChannel(void *hMiSys, u32 chn);
extern int mi_sys_DisableInputPort(void *hMiSys, u32 chn, u32 port, u32 arg4);
extern int mi_sys_DisableOutputPort(u32 hMiDev, u32 chn, u32 arg3, u32 port);
extern int mi_sys_EnableChannel(void *hMiSys, u32 chn);
extern int mi_sys_EnableInputPort(void *hMiSys, u32 chn, u32 port, u32 arg4);
extern int mi_sys_EnableOutputPort(void *hMiSys, u32 chn, u32 arg3, u32 port);
extern void mi_sys_GetCurPts(void *pts);
extern u32 mi_sys_GetCur_UserMapCtx(void);
extern void mi_sys_NotifyWakeupISREvent(u32 arg1, u32 arg2);
extern int mi_sys_PrivateDevChnHeapAlloc(u32, u32, u32, const char *, ...);
extern int mi_sys_PrivateDevChnHeapFree(u32, u32, u32, u32, ...);
extern int mi_sys_RegistCommand(const char *name, u32 arg1, void *handler, void *handle);
extern void *mi_sys_RegisterDev(void *dev_info, void *arg1, void *proc_ops, struct proc_dir_entry *dir);
extern int mi_sys_SetOutputPortBufClearConf(void *hMiSys, u32 chn, u32 port, u32 arg4);
extern u8 *mi_sys_SysmemAllocatorGet(void);
extern int mi_sys_UnRegisterDev(void *handle);
extern int mi_sys_UnVmap(void *pVirtAddr, u32 arg2, u32 arg3, ...);
extern int mi_sys_VFlushInvCache(void *pVirtAddr, u32 arg2, u32 arg3, ...);
extern void *mi_sys_Vmap(u64 phyAddr, u32 u32Size, u32 bCache);

int MI_VPE_CreateChannel(u32 arg1, const u32 *arg2);
int MI_VPE_DestroyChannel(u32 arg1);
int MI_VPE_GetChannelAttr(u32 arg1, u32 *arg2);
int MI_VPE_SetChannelAttr(u32 arg1, const u32 *arg2);
int MI_VPE_StartChannel(u32 arg1);
int MI_VPE_StopChannel(u32 chn);
int MI_VPE_SetChannelParam(u32 arg1, const u32 *arg2);
int MI_VPE_GetChannelParam(u32 arg1, u32 *arg2);
int MI_VPE_SetChannelCrop(u32 arg1, const u32 *arg2);
int MI_VPE_GetChannelCrop(u32 chn, u32 *crop);
int MI_VPE_GetChannelRegionLuma(u32 chn, u32 *req, void *out, u32 arg3);
int MI_VPE_SetChannelRotation(u32 arg1, u32 arg2);
int MI_VPE_GetChannelRotation(u32 arg1, u32 *arg2);
int MI_VPE_EnablePort(u32 arg1, u32 arg2);
int MI_VPE_DisablePort(u32 arg1, u32 arg2);
int MI_VPE_SetPortMode(u32 arg1, u32 arg2, const u32 *arg3);
int MI_VPE_GetPortMode(u32 arg1, u32 arg2, u32 *mode);
int MI_VPE_SetPortCrop(u32 arg1, u32 arg2, const u32 *crop);
int MI_VPE_GetPortCrop(u32 arg1, u32 arg2, u32 *crop);
int MI_VPE_SetPortShowPosition(u32 arg1, u32 arg2, const u32 *pos);
int MI_VPE_GetPortShowPosition(u32 arg1, u32 arg2, u32 *pos);
int MI_VPE_SetIspApiData(const u32 *isp_api_data, u32 arg2);
int MI_VPE_GetIspApiData(const u32 *isp_api_data, u32 arg2);
int MI_VPE_SkipFrame(u32 arg1, u32 arg2);
int MI_VPE_Alloc_IspDataBuf(u32 arg1, u32 *arg2);
int MI_VPE_Free_IspDataBuf(u32 arg1);
int MI_VPE_IOCTL_Alloc_IspDataBuf(void *ctx, u32 *payload);
int MI_VPE_IOCTL_GetIspApiData(void *ctx, void *payload);
int MI_VPE_IOCTL_SetIspApiData(void *ctx, void *payload);
void mi_vpe_process_exit(void *client);
void mi_vpe_process_init(void *client, u32 arg1, u32 arg2, u32 arg3);
u32 MI_DEVICE_WrapperFunction(u32 cmd);
u32 MI_DEVICE_GetDebugLevel(void);
bool MI_DEVICE_IsDebugFileMatch(const char *path);
bool MI_DEVICE_IsDebugFuncMatch(const char *func_name);
void MI_VPE_IOCTL_Free_IspDataBuf(u8 *arg0, u32 *arg1);
void MI_VPE_IOCTL_SkipFrame(void *ctx, u32 *payload);
int MI_VPE_IOCTL_GetPortPosition(void *ctx, u32 *payload);
void MI_VPE_IOCTL_SetPortPosition(void *ctx, u32 *payload);
void MI_VPE_IOCTL_GetPortCrop(void *ctx, u32 *payload);
void MI_VPE_IOCTL_SetPortCrop(void *ctx, u32 *payload);
void MI_VPE_IOCTL_GetPortMode(void *ctx, u32 *payload);
void MI_VPE_IOCTL_SetPortMode(void *ctx, u32 *payload);
void MI_VPE_IOCTL_DisablePort(void *ctx, u32 *payload);
void MI_VPE_IOCTL_EnablePort(void *ctx, u32 *payload);
u32 MI_VPE_IOCTL_GetChannelRotation(void *ctx, u32 *payload);
void MI_VPE_IOCTL_SetChannelRotation(void *ctx, u32 *payload);
u32 MI_VPE_IOCTL_GetChannelRegionLuma(void *ctx, u32 *payload);
u32 MI_VPE_IOCTL_GetChannelCrop(void *ctx, u32 *payload);
u32 MI_VPE_IOCTL_SetChannelCrop(void *ctx, u32 *payload);
u32 MI_VPE_IOCTL_GetChannelParam(void *ctx, u32 *payload);
u32 MI_VPE_IOCTL_SetChannelParam(void *ctx, u32 *payload);
int MI_VPE_IOCTL_StopChannel(void *ctx, u32 *payload);
int MI_VPE_IOCTL_StartChannel(void *ctx, u32 *payload);
u32 MI_VPE_IOCTL_SetChannelAttr(void *ctx, u32 *payload);
int MI_VPE_IOCTL_GetChannelAttr(void *ctx, u32 *payload);
int MI_VPE_IOCTL_DestroyChannel(void *ctx, u32 *payload);
u32 MI_VPE_IOCTL_CreateChannel(void *ctx, u32 *payload);
struct mi_device *MI_DEVICE_Instance(void);
struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
int _MI_ISP_BarrierInputTask(void);
int _MI_ISP_DequeueInputTask(void);
int _MI_ISP_DequeueOutputTask(void);
int _MI_ISP_OnBindInputPort(void);
int _MI_ISP_OnUnBindInputPort(void);
int _MI_ISP_OnBindOutputPort(void);
int _MI_ISP_OnUnBindOutputPort(void);
int _MI_LDC_EnqueueInputTask(void);
int _MI_LDC_BarrierInputTask(void);
int _MI_LDC_CheckInputTaskStatus(void);
int _MI_LDC_DequeueInputTask(void);
int _MI_LDC_CheckOutputTaskStatus(void);
int _MI_LDC_DequeueOutputTask(void);
int _MI_LDC_CheckPassSkipMode(void);
int _MI_LDC_OnBindInputPort(void);
int _MI_LDC_OnUnBindInputPort(void);
int _MI_LDC_OnBindOutputPort(void);
int _MI_LDC_OnUnBindOutputPort(void);
int _MI_SCL_DequeueInputTask(void);
int _MI_SCL_OnPrepareOutputTaskMetaInfo(u32 arg0, int *arg1, int arg2);
int _MI_SCL_OnBindInputPort(void);
int _MI_SCL_OnUnBindInputPort(void);
int _MI_VPE_OnDumpInputPortAttr(void);
int _MI_VPE_OnHelp(void);
u32 _MI_VPE_OnDumpDevAttr(mi_vpe_dump_fn print, void *arg2, u32 devId);
int _MI_SCL_OnGetOutputPortBindCapability(u32 arg1, u8 *arg2, int *arg3, u8 *pstPortBindCaps);
int _MI_SCL_OnBindOutputPort(u32 arg0, u8 *arg1, u32 *arg2, u8 *arg3);
int _MI_SCL_OnUnBindOutputPort(u32 arg0, u8 *arg1, u32 *arg2);
u32 _MI_VPE_SCL_CheckInputChanged(int *arg);
int _MI_VPE_DebugClearBuf(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc, char **argv, u32 *pstDevRes);
int _MI_VPE_DebugLv(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc, char **argv, u32 *pstDevInfo);
int _MI_VPE_DebugEnablePort(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc, char **argv, u32 *pstDevInfo);
int _MI_VPE_DebugSetPreCop(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc, char **argv, u32 *pstDevInfo);
int _MI_VPE_CheckFramePts(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc, char **argv, u32 *pstDevInfo);
int _MI_VPE_DumpTaskFile(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc, char **argv, u32 *pstDevInfo);
int _MI_VPE_DebugCheckBuf(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc, char **argv, u32 *pstDevInfo);
void *_MI_VPE_IMPL_MiSysMap(u64 phyAddr, u32 u32Size, u32 bCache);
int _MI_VPE_IMPL_MiSysFree(u32 arg1, u32 arg2, u32 arg3, u32 arg4);
void _MI_VPE_CallShell(void);
u32 _MI_SCL_BarrierInputTask(u32 arg1, u32 vpe_chn);
u32 _MI_ISP_OnPreProcessInputTask(void *arg1, u32 *pstInputTask, u8 *pstBufConfig);
u32 _MI_SCL_OnPreProcessInputTask(u32 arg1, u32 *task, u8 *buf);
u32 _MI_ISP_EnqueueInputTask(void *arg1, u32 *pstInputTask, u32 *arg3);
int _MI_LDC_OnGetInputPortBindCapability(u32 arg1, u32 arg2, u32 arg3, void *pstPortBindCaps);
int _MI_LDC_OnGetOutputPortBindCapability(u32 arg1, u32 arg2, u32 arg3, void *pstPortBindCaps);
int _MI_SCL_OnGetInputPortBindCapability(u32 arg1, void *arg2, int *arg3, void *pstPortBindCaps);
u32 _MI_LDC_OnPreProcessInputTask(void *arg1, u8 *pstInputTask, u8 *pstBufConfig);
int _MI_ISP_OnGetOutputPortBindCapability(u32 arg1, void *arg2, int *arg3, void *pstPortBindCaps);
int _MI_ISP_OnGetInputPortBindCapability(u32 arg0, u8 *arg1, int *arg2, u8 *pstPortBindCaps);
int _MI_VPE_SetInitAtom(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc, char **argv, u32 *pstDevRes);
irqreturn_t _MI_VPE_Isr(int irq, void *dev_id);
int _MI_VPE_IMPL_MiSysFlashCache(void *pVirtAddr, u32 arg2, u32 arg3);
int _MI_VPE_IMPL_MiSysUnMap(void *pVirtAddr, u32 arg2, u32 arg3);
int _MI_VPE_IMPL_MiSysAlloc(const char *name, u32 arg2, void *phyAddr, u32 arg4);
int _MI_VPE_CreateDevice(void);
u8 _MI_VPE_CoverCompressMode2Hal(int arg1);
void TRANS_PIXEL_TOSTRING(u32 ePixelFormat, char *buf);
int _MI_VPE_OnDumpOutPortAttr(mi_vpe_dump_fn print, void *arg2);
u32 _MI_VPE_OnDumpChannelAttr(mi_vpe_dump_fn print, void *arg2);
int _mi_vpe_time_diff(u32 arg1, u32 arg2);
int _MI_SCL_CheckOutputTaskStatus(int arg1, u32 *pstOutputTask, u32 arg3);
int _MI_SCL_CheckInputTaskStatus(int arg1, u32 *pstInputTask, u32 arg3);
int _MI_ISP_CheckOutputTaskStatus(int arg1, int *arg2);
u32 _MI_ISP_CheckInputTaskStatus(int arg1, u32 *task);
int _MI_VPE_CheckPortCropInfo(u8 *chn_res, void *port_res, u32 port, u16 *crop);
bool _MI_VPE_IsYuv422(int format);
void _MI_VPE_SCL_SetProcessHandShakeCfg(u8 *cfg, u8 *buf, u16 arg3);
u32 _MI_SCL_EnqueueInputTask(void *cmdq, u32 *pstInputTask, u32 *out_task);
u32 _MI_VPE_CalcAfInfo(u8 *arg1, u8 *arg2);
u32 _MI_SCL_DequeueOutputTask(u32 arg1, u32 *pstOutputTask);
u32 mi_Vpe_HalGetMode(u32 *hal_mode0, u32 *hal_mode1, u8 *res);
int MI_VPE_IMPL_Init(void);
u32 MI_VPE_IMPL_CreateChannel(u32 chn, const u16 *attr);
u32 MI_VPE_IMPL_DestroyChannel(u32 chn);
int MI_VPE_IMPL_GetChannelAttr(u32 chn, u32 *attr, u32 arg3, u32 arg4);
u32 MI_VPE_IMPL_SetChannelAttr(u32 chn, const u8 *attr);
u32 MI_VPE_IMPL_StartChannel(u32 chn);
u32 MI_VPE_IMPL_StopChannel(u32 chn);
int _MI_VPE_DebugStopChnl(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc, char **argv, u32 *pstDevInfo);
u32 MI_VPE_IMPL_SetChannelParam(u32 chn, const u32 *param);
u32 MI_VPE_IMPL_GetChannelParam(u32 chn, u32 *out, u32 arg3, u32 arg4);
u32 MI_VPE_IMPL_SetChannelCrop(u32 chn, const u16 *crop);
int MI_VPE_IMPL_GetChannelCrop(u32 chn, u32 *crop, u32 arg3, u32 arg4);
u32 MI_VPE_IMPL_GetChannelRegionLuma(void);
u32 MI_VPE_IMPL_SetChannelRotation(u32 chn, u32 etype);
u32 MI_VPE_IMPL_GetChannelRotation(u32 chn, u32 *out, u32 arg3, u32 arg4);
u32 MI_VPE_IMPL_EnablePort(u32 chn, u32 port);
u32 MI_VPE_IMPL_DisablePort(u32 chn, u32 port);
int MI_VPE_IMPL_DeInit(void);
u32 MI_VPE_IMPL_SetPortMode(u32 chn, u32 port, u32 *mode);
u32 MI_VPE_IMPL_GetPortMode(u32 chn, u32 port, u32 *out);
int _MI_VPE_DebugSetPortMirrorFlip(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc, char **argv, u32 *pstDevInfo);
u32 MI_VPE_IMPL_Alloc_IspDataBuf(u32 size, int *out_uservaddr);
int MI_VPE_IMPL_Free_IspDataBuf(u32 uservaddr);
u32 mi_vpe_Trans_IspUserBuf_ToKernel(u32 uservaddr);
u32 MI_VPE_IMPL_GetIspApiData(u32 isp_data, u32 user_data);
u32 MI_VPE_IMPL_SetIspApiData(u32 isp_data, u32 user_data);
int MI_VPE_IMPL_SetPortCrop(u32 chn, u32 port, u16 *crop);
u32 MI_VPE_IMPL_GetPortCrop(u32 chn, u32 port, u32 *crop);
u32 MI_VPE_IMPL_SetPortShowPosition(u32 chn, u32 port, u32 *pos);
u32 MI_VPE_IMPL_GetPortShowPosition(u32 chn, u32 port, u32 *out);
u32 MI_VPE_IMPL_SkipFrame(u32 chn, u32 skip_num);
int _MI_VPE_DebugSkipFrame(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc, char **argv, u32 *pstDevInfo);
int __init init_module(void);
void __exit cleanup_module(void);

static u8 mi_vpe_bss[0x27f4] __aligned(8);

/*
 * The initialised objects, one block so that it keeps the stock .data layout.
 * The three bind tables (ISP, LDC, SCL) are copied into the device description
 * that _MI_VPE_CreateDevice() registers, 100 bytes each. Their slots are the
 * hooks of one input or output task and of the port binding; only the slots
 * the stock module fills are set. The device records in .bss have not been
 * typed; the functions reach them at their stock offsets.
 */
struct mi_vpe_bind_ops {
	void *slot[25];
};

#define SLOT(n, fn) [n] = (void *)(fn)

/* Maps the compress modes 1 to 4 for _MI_VPE_CoverCompressMode2Hal(). */
static const u8 mi_vpe_rodata_08a8[4] = { 1, 2, 3, 4 };

static struct {
	struct mutex lock;			/* 0x00 */
	mi_ioctl_fn ioctls[26];			/* 0x24 */
	unsigned int debug_level;		/* 0x8c */
	struct mi_device dev;			/* 0x90 */
	bool scl_support_realJPEIMI;		/* 0xb8 */
	bool scl_support_HWRING;		/* 0xb9 */
	bool isp_support_realtime;		/* 0xba */
	u8 unused;				/* 0xbb */
	int thread_priority;			/* 0xbc */
	struct mi_vpe_bind_ops bind[3];		/* 0xc0: ISP, LDC, SCL */
	struct semaphore sem;			/* 0x1ec */
} mi_vpe_data = {
	.lock = __MUTEX_INITIALIZER(mi_vpe_data.lock),
	.ioctls = {
		(mi_ioctl_fn)MI_VPE_IOCTL_CreateChannel,
		(mi_ioctl_fn)MI_VPE_IOCTL_DestroyChannel,
		(mi_ioctl_fn)MI_VPE_IOCTL_GetChannelAttr,
		(mi_ioctl_fn)MI_VPE_IOCTL_SetChannelAttr,
		(mi_ioctl_fn)MI_VPE_IOCTL_StartChannel,
		(mi_ioctl_fn)MI_VPE_IOCTL_StopChannel,
		(mi_ioctl_fn)MI_VPE_IOCTL_SetChannelParam,
		(mi_ioctl_fn)MI_VPE_IOCTL_GetChannelParam,
		(mi_ioctl_fn)MI_VPE_IOCTL_SetChannelCrop,
		(mi_ioctl_fn)MI_VPE_IOCTL_GetChannelCrop,
		(mi_ioctl_fn)MI_VPE_IOCTL_GetChannelRegionLuma,
		(mi_ioctl_fn)MI_VPE_IOCTL_SetChannelRotation,
		(mi_ioctl_fn)MI_VPE_IOCTL_GetChannelRotation,
		(mi_ioctl_fn)MI_VPE_IOCTL_EnablePort,
		(mi_ioctl_fn)MI_VPE_IOCTL_DisablePort,
		(mi_ioctl_fn)MI_VPE_IOCTL_SetPortMode,
		(mi_ioctl_fn)MI_VPE_IOCTL_GetPortMode,
		(mi_ioctl_fn)MI_VPE_IOCTL_SetPortCrop,
		(mi_ioctl_fn)MI_VPE_IOCTL_GetPortCrop,
		(mi_ioctl_fn)MI_VPE_IOCTL_SetPortPosition,
		(mi_ioctl_fn)MI_VPE_IOCTL_GetPortPosition,
		(mi_ioctl_fn)MI_VPE_IOCTL_SetIspApiData,
		(mi_ioctl_fn)MI_VPE_IOCTL_GetIspApiData,
		(mi_ioctl_fn)MI_VPE_IOCTL_SkipFrame,
		(mi_ioctl_fn)MI_VPE_IOCTL_Alloc_IspDataBuf,
		(mi_ioctl_fn)MI_VPE_IOCTL_Free_IspDataBuf,
	},
	.debug_level = 2,
	.dev = {
		.name = "vpe",
		.ioctls = mi_vpe_data.ioctls,
		.nr_ioctls = 26,
		.open = (void (*)(void *))mi_vpe_process_init,
		.release = (void (*)(void *))mi_vpe_process_exit,
	},
	.scl_support_realJPEIMI = 1,
	.scl_support_HWRING = 1,
	.isp_support_realtime = 1,
	.thread_priority = 70,
	.bind = {
		[0] = {{
			SLOT(0, _MI_ISP_OnPreProcessInputTask),
			SLOT(2, _MI_ISP_EnqueueInputTask),
			SLOT(3, _MI_ISP_BarrierInputTask),
			SLOT(7, _MI_ISP_CheckInputTaskStatus),
			SLOT(8, _MI_ISP_DequeueInputTask),
			SLOT(9, _MI_ISP_CheckOutputTaskStatus),
			SLOT(10, _MI_ISP_DequeueOutputTask),
			SLOT(14, _MI_ISP_OnGetInputPortBindCapability),
			SLOT(15, _MI_ISP_OnGetOutputPortBindCapability),
			SLOT(16, _MI_ISP_OnBindInputPort),
			SLOT(17, _MI_ISP_OnUnBindInputPort),
			SLOT(18, _MI_ISP_OnBindOutputPort),
			SLOT(19, _MI_ISP_OnUnBindOutputPort),
		}},
		[1] = {{
			SLOT(0, _MI_LDC_OnPreProcessInputTask),
			SLOT(2, _MI_LDC_EnqueueInputTask),
			SLOT(3, _MI_LDC_BarrierInputTask),
			SLOT(7, _MI_LDC_CheckInputTaskStatus),
			SLOT(8, _MI_LDC_DequeueInputTask),
			SLOT(9, _MI_LDC_CheckOutputTaskStatus),
			SLOT(10, _MI_LDC_DequeueOutputTask),
			SLOT(13, _MI_LDC_CheckPassSkipMode),
			SLOT(14, _MI_LDC_OnGetInputPortBindCapability),
			SLOT(15, _MI_LDC_OnGetOutputPortBindCapability),
			SLOT(16, _MI_LDC_OnBindInputPort),
			SLOT(17, _MI_LDC_OnUnBindInputPort),
			SLOT(18, _MI_LDC_OnBindOutputPort),
			SLOT(19, _MI_LDC_OnUnBindOutputPort),
		}},
		[2] = {{
			SLOT(0, _MI_SCL_OnPreProcessInputTask),
			SLOT(1, _MI_SCL_OnPrepareOutputTaskMetaInfo),
			SLOT(2, _MI_SCL_EnqueueInputTask),
			SLOT(3, _MI_SCL_BarrierInputTask),
			SLOT(7, _MI_SCL_CheckInputTaskStatus),
			SLOT(8, _MI_SCL_DequeueInputTask),
			SLOT(9, _MI_SCL_CheckOutputTaskStatus),
			SLOT(10, _MI_SCL_DequeueOutputTask),
			SLOT(14, _MI_SCL_OnGetInputPortBindCapability),
			SLOT(15, _MI_SCL_OnGetOutputPortBindCapability),
			SLOT(16, _MI_SCL_OnBindInputPort),
			SLOT(17, _MI_SCL_OnUnBindInputPort),
			SLOT(18, _MI_SCL_OnBindOutputPort),
			SLOT(19, _MI_SCL_OnUnBindOutputPort),
		}},
	},
	.sem = __SEMAPHORE_INITIALIZER(mi_vpe_data.sem, 1),
};

_Static_assert(offsetof(typeof(mi_vpe_data), dev) == 0x90, "dev");
_Static_assert(offsetof(typeof(mi_vpe_data), bind) == 0xc0, "bind");
_Static_assert(offsetof(typeof(mi_vpe_data), sem) == 0x1ec, "sem");
_Static_assert(sizeof(mi_vpe_data) == 0x208, "data");

/*
 * In-kernel entry for command 0x40206900. The low byte selects the handler.
 * The payload is 0x20 bytes: word 0 is arg1, words 1..7 are copied from the
 * 28 bytes arg2 points to. The handler may leave the mutex it locked in
 * ctx[2]; it is unlocked here. The handler's r0 is the return value.
 */
int MI_VPE_CreateChannel(u32 arg1, const u32 *arg2)
{
	void *ctx[4];
	u32 payload[8];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	memcpy(&payload[1], arg2, 7 * sizeof(u32));
	payload[0] = arg1;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40206900);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_CreateChannel);

/*
 * In-kernel entry for command 0x40046901. The low byte selects the handler.
 * The payload is one u32 word, passed by address. The handler may leave the
 * mutex it locked in ctx[2]; it is unlocked here. The handler's r0 is the
 * return value.
 */
int MI_VPE_DestroyChannel(u32 arg1)
{
	void *ctx[4];
	u32 payload;
	int (*handler)(void *ctx, void *payload);
	int ret;

	payload = arg1;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40046901);
	ret = handler(ctx, &payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_DestroyChannel);

/*
 * In-kernel entry for command 0xc0206902. The low byte selects the handler.
 * The payload is 0x20 bytes: word 0 is arg1, words 1..7 are copied in from the
 * 28 bytes arg2 points to and, when the handler succeeds, copied back out to
 * arg2. The handler may leave the mutex it locked in ctx[2]; it is unlocked
 * here. The handler's r0 is the return value.
 */
int MI_VPE_GetChannelAttr(u32 arg1, u32 *arg2)
{
	void *ctx[4];
	u32 payload[8];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = arg1;
	memcpy(&payload[1], arg2, 7 * sizeof(u32));
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0xc0206902);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	if (ret == 0)
		memcpy(arg2, &payload[1], 7 * sizeof(u32));
	return ret;
}

EXPORT_SYMBOL(MI_VPE_GetChannelAttr);

/*
 * In-kernel entry for command 0x40206903. The low byte selects the handler.
 * The payload is 0x20 bytes: word 0 is arg1, words 1..7 are copied from the
 * 28 bytes arg2 points to. The handler may leave the mutex it locked in
 * ctx[2]; it is unlocked here. The handler's r0 is the return value.
 */
int MI_VPE_SetChannelAttr(u32 arg1, const u32 *arg2)
{
	void *ctx[4];
	u32 payload[8];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	memcpy(&payload[1], arg2, 7 * sizeof(u32));
	payload[0] = arg1;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40206903);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_SetChannelAttr);

/*
 * In-kernel entry for command 0x40046904. The low byte selects the handler.
 * The payload is one u32 word, passed by address. The handler may leave the
 * mutex it locked in ctx[2]; it is unlocked here. The handler's r0 is the
 * return value.
 */
int MI_VPE_StartChannel(u32 arg1)
{
	void *ctx[4];
	u32 payload;
	int (*handler)(void *ctx, void *payload);
	int ret;

	payload = arg1;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40046904);
	ret = handler(ctx, &payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_StartChannel);

/*
 * In-kernel entry for command 0x40046905. The low byte selects the handler.
 * The handler may leave the mutex it locked in ctx[2]; it is unlocked here.
 * The handler's r0 is the return value.
 */
int MI_VPE_StopChannel(u32 chn)
{
	void *ctx[4];
	u32 payload = chn;
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40046905);
	ret = handler(ctx, &payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_StopChannel);

/*
 * In-kernel entry for command 0x40206906. The low byte selects the handler.
 * The payload is 0x20 bytes: word 0 is arg1, words 1..7 are copied from the
 * 28 bytes arg2 points to. The handler may leave the mutex it locked in
 * ctx[2]; it is unlocked here. The handler's r0 is the return value.
 */
int MI_VPE_SetChannelParam(u32 arg1, const u32 *arg2)
{
	void *ctx[4];
	u32 payload[8];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	memcpy(&payload[1], arg2, 7 * sizeof(u32));
	payload[0] = arg1;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40206906);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_SetChannelParam);

/*
 * In-kernel entry for command 0xc0206907. The low byte selects the handler.
 * The payload is 0x20 bytes: word 0 is arg1, words 1..7 are copied from the
 * 28 bytes arg2 points to. The handler may leave the mutex it locked in
 * ctx[2]; it is unlocked here. On success the 28 bytes are copied back to
 * arg2. The handler's r0 is the return value.
 */
int MI_VPE_GetChannelParam(u32 arg1, u32 *arg2)
{
	void *ctx[4];
	u32 payload[8];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	memcpy(&payload[1], arg2, 7 * sizeof(u32));
	payload[0] = arg1;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0xc0206907);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	if (ret == 0)
		memcpy(arg2, &payload[1], 7 * sizeof(u32));
	return ret;
}

EXPORT_SYMBOL(MI_VPE_GetChannelParam);

/*
 * In-kernel entry for command 0x400c6908. The low byte selects the handler.
 * The payload is three u32 words: the first is arg1, the other two are copied
 * from the two-word object at arg2. The handler may leave the mutex it locked
 * in ctx[2]; it is unlocked here. The handler's r0 is the return value.
 */
int MI_VPE_SetChannelCrop(u32 arg1, const u32 *arg2)
{
	void *ctx[4];
	u32 payload[3];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[1] = arg2[0];
	payload[2] = arg2[1];
	payload[0] = arg1;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x400c6908);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_SetChannelCrop);

/*
 * In-kernel entry for command 0xc00c6909. The low byte selects the handler.
 * The 12-byte payload is chn followed by the two words of *crop. The crop is
 * copied back only when the handler returns 0. The handler may leave the mutex
 * it locked in ctx[2]; it is unlocked here. The handler's r0 is the return value.
 */
int MI_VPE_GetChannelCrop(u32 chn, u32 *crop)
{
	void *ctx[4];
	u32 payload[3];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = chn;
	payload[1] = crop[0];
	payload[2] = crop[1];
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0xc00c6909);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	if (!ret) {
		crop[0] = payload[1];
		crop[1] = payload[2];
	}
	return ret;
}

EXPORT_SYMBOL(MI_VPE_GetChannelCrop);

/*
 * Region luma query. Dispatches through MI_DEVICE_WrapperFunction(0xc054690a),
 * where only the low byte (0x0a) selects the handler. req is { u32 *in, u32
 * count }: count entries of 8 bytes are copied from in into the payload, and
 * count entries of 4 bytes are copied from the payload back to out, only when
 * the handler returns 0.
 *
 * Payload layout as the binary builds it (0x54 bytes):
 *   +0x00 chn      (first argument)
 *   +0x04 48 bytes input copied from in, count * 8 bytes
 *   +0x34 count
 *   +0x38 24 bytes output, count * 4 bytes copied to out
 *   +0x50 arg3     (fourth argument)
 *
 * The handler may leave the mutex it locked in ctx[+8]; it is unlocked here.
 *
 * Vendor bug, fixed: count * 8 bytes were copied into the 48-byte buffer with no
 * bound check, so a count above 6 overran the payload on the stack.
 */
int MI_VPE_GetChannelRegionLuma(u32 chn, u32 *req, void *out, u32 arg3)
{
	u32 payload[0x54 / sizeof(u32)];
	void *ctx[4];
	u32 count;
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	count = req[1];
	if (count > 6)
		return (int)0xa0078003;
	payload[0xd] = count;
	payload[0] = chn;
	payload[0x14] = arg3;
	memcpy(&payload[1], (void *)req[0], count << 3);
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0xc054690a);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	if (ret == 0)
		memcpy(out, &payload[0xe], count << 2);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_GetChannelRegionLuma);

/*
 * In-kernel entry for command 0x4008690b. The low byte selects the handler.
 * The payload is two u32 words, passed by address. The handler may leave the
 * mutex it locked in ctx[2]; it is unlocked here. The handler's r0 is the
 * return value.
 */
int MI_VPE_SetChannelRotation(u32 arg1, u32 arg2)
{
	void *ctx[4];
	u32 payload[2];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = arg1;
	payload[1] = arg2;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x4008690b);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_SetChannelRotation);

/*
 * In-kernel entry for command 0xc008690c. The low byte selects the handler.
 * The payload is two u32 words, passed by address. Word 0 is the input and
 * word 1 is written by the handler. The handler may leave the mutex it locked
 * in ctx[2]; it is unlocked here. Word 1 is copied out through arg2 only when
 * the handler returns 0. The handler's r0 is the return value.
 */
int MI_VPE_GetChannelRotation(u32 arg1, u32 *arg2)
{
	void *ctx[4];
	u32 payload[2];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = arg1;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0xc008690c);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	if (ret == 0)
		*arg2 = payload[1];
	return ret;
}

EXPORT_SYMBOL(MI_VPE_GetChannelRotation);

/*
 * In-kernel entry for command 0x4008690d. The low byte selects the handler.
 * The payload is two u32 words, passed by address. The handler may leave the
 * mutex it locked in ctx[2]; it is unlocked here. The handler's r0 is the
 * return value.
 */
int MI_VPE_EnablePort(u32 arg1, u32 arg2)
{
	void *ctx[4];
	u32 payload[2];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = arg1;
	payload[1] = arg2;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x4008690d);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_EnablePort);

/*
 * In-kernel entry for command 0x4008690e. The low byte selects the handler.
 * The payload is two u32 words, passed by address. The handler may leave the
 * mutex it locked in ctx[2]; it is unlocked here. The handler's r0 is the
 * return value.
 */
int MI_VPE_DisablePort(u32 arg1, u32 arg2)
{
	void *ctx[4];
	u32 payload[2];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = arg1;
	payload[1] = arg2;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x4008690e);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_DisablePort);

/*
 * In-kernel entry for command 0x4018690f. The low byte selects the handler.
 * The payload is 0x18 bytes: words 0 and 1 are arg1 and arg2, words 2..5 are
 * copied from the 16 bytes arg3 points to. The handler may leave the mutex it
 * locked in ctx[2]; it is unlocked here. The handler's r0 is the return value.
 */
int MI_VPE_SetPortMode(u32 arg1, u32 arg2, const u32 *arg3)
{
	void *ctx[4];
	u32 payload[6];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	memcpy(&payload[2], arg3, 4 * sizeof(u32));
	payload[0] = arg1;
	payload[1] = arg2;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x4018690f);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_SetPortMode);

/*
 * In-kernel entry for command 0xc0186910. The low byte selects the handler.
 * The 24-byte payload is arg1, arg2, then four words the handler fills in;
 * those are copied to *mode when the handler returns 0. The handler may leave
 * the mutex it locked in ctx[2]; it is unlocked here. The handler's r0 is the
 * return value.
 */
int MI_VPE_GetPortMode(u32 arg1, u32 arg2, u32 *mode)
{
	void *ctx[4];
	u32 payload[6];
	int (*handler)(void *ctx, void *payload);
	int ret;
	int i;

	memset(payload, 0, sizeof(payload));
	payload[0] = arg1;
	payload[1] = arg2;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0xc0186910);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	if (ret == 0) {
		for (i = 0; i < 4; i++)
			mode[i] = payload[2 + i];
	}
	return ret;
}

EXPORT_SYMBOL(MI_VPE_GetPortMode);

/*
 * In-kernel entry for command 0x40106911. The low byte selects the handler.
 * The 16-byte payload is arg1, arg2, then the two words of the crop structure
 * copied from *crop. The handler may leave the mutex it locked in ctx[2]; it is
 * unlocked here. The handler's r0 is the return value.
 */
int MI_VPE_SetPortCrop(u32 arg1, u32 arg2, const u32 *crop)
{
	void *ctx[4];
	u32 payload[4];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = arg1;
	payload[1] = arg2;
	payload[2] = crop[0];
	payload[3] = crop[1];
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40106911);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_SetPortCrop);

/*
 * In-kernel entry for command 0xc0106912. The low byte selects the handler.
 * The 16-byte payload is arg1, arg2 and two output words. The output words
 * are copied to *crop only when the handler returns 0. The handler may leave
 * the mutex it locked in ctx[2]; it is unlocked here. The handler's r0 is the
 * return value.
 */
int MI_VPE_GetPortCrop(u32 arg1, u32 arg2, u32 *crop)
{
	void *ctx[4];
	u32 payload[4];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = arg1;
	payload[1] = arg2;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0xc0106912);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	if (!ret) {
		crop[0] = payload[2];
		crop[1] = payload[3];
	}
	return ret;
}

EXPORT_SYMBOL(MI_VPE_GetPortCrop);

/*
 * In-kernel entry for command 0x40106913. The low byte selects the handler.
 * The 16-byte payload is arg1, arg2, then the two words of the position
 * structure copied from *pos. The handler may leave the mutex it locked in
 * ctx[2]; it is unlocked here. The handler's r0 is the return value.
 */
int MI_VPE_SetPortShowPosition(u32 arg1, u32 arg2, const u32 *pos)
{
	void *ctx[4];
	u32 payload[4];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = arg1;
	payload[1] = arg2;
	payload[2] = pos[0];
	payload[3] = pos[1];
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40106913);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_SetPortShowPosition);

/*
 * In-kernel entry for command 0xc0106914. The low byte selects the handler.
 * The 16-byte payload is arg1, arg2 and two output words. The output words
 * are copied to *pos only when the handler returns 0. The handler may leave
 * the mutex it locked in ctx[2]; it is unlocked here. The handler's r0 is the
 * return value.
 */
int MI_VPE_GetPortShowPosition(u32 arg1, u32 arg2, u32 *pos)
{
	void *ctx[4];
	u32 payload[4];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = arg1;
	payload[1] = arg2;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0xc0106914);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	if (!ret) {
		pos[0] = payload[2];
		pos[1] = payload[3];
	}
	return ret;
}

EXPORT_SYMBOL(MI_VPE_GetPortShowPosition);

/*
 * In-kernel entry for command 0x40186915. The low byte selects the handler.
 * The 24-byte payload is the five words of isp_api_data followed by arg2. The
 * handler may leave the mutex it locked in ctx[2]; it is unlocked here. The
 * handler's r0 is the return value.
 */
int MI_VPE_SetIspApiData(const u32 *isp_api_data, u32 arg2)
{
	void *ctx[4];
	u32 payload[6];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = isp_api_data[0];
	payload[1] = isp_api_data[1];
	payload[2] = isp_api_data[2];
	payload[3] = isp_api_data[3];
	payload[4] = isp_api_data[4];
	payload[5] = arg2;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40186915);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_SetIspApiData);

/*
 * In-kernel entry for command 0x40186916. The low byte selects the handler.
 * The 24-byte payload is the five words of isp_api_data followed by arg2.
 * The handler may leave the mutex it locked in ctx[2]; it is unlocked here.
 * The handler's r0 is the return value.
 *
 * isp_api_data is only the request header. The values read go to the buffer at
 * arg2, so nothing has to be copied back.
 */
int MI_VPE_GetIspApiData(const u32 *isp_api_data, u32 arg2)
{
	void *ctx[4];
	u32 payload[6];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = isp_api_data[0];
	payload[1] = isp_api_data[1];
	payload[2] = isp_api_data[2];
	payload[3] = isp_api_data[3];
	payload[4] = isp_api_data[4];
	payload[5] = arg2;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40186916);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_GetIspApiData);

/*
 * In-kernel entry for command 0x40086917. The low byte selects the handler.
 * The payload is two u32 words, passed by address. The handler may leave the
 * mutex it locked in ctx[2]; it is unlocked here. The handler's r0 is the
 * return value.
 */
int MI_VPE_SkipFrame(u32 arg1, u32 arg2)
{
	void *ctx[4];
	u32 payload[2];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = arg1;
	payload[1] = arg2;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40086917);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_SkipFrame);

/*
 * In-kernel entry for command 0xc0086918. The low byte selects the handler.
 * The payload is two u32 words, passed by address. Word 0 is the input and
 * word 1 is written by the handler and copied out through arg2. The handler
 * may leave the mutex it locked in ctx[2]; it is unlocked here, before the
 * copy-out. The handler's r0 is the return value.
 */
int MI_VPE_Alloc_IspDataBuf(u32 arg1, u32 *arg2)
{
	void *ctx[4];
	u32 payload[2];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = arg1;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0xc0086918);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	*arg2 = payload[1];
	return ret;
}

EXPORT_SYMBOL(MI_VPE_Alloc_IspDataBuf);

/*
 * In-kernel entry for command 0x40016919. The low byte selects the handler.
 * The handler may leave the mutex it locked in ctx[2]; it is unlocked here.
 * The handler's r0 is the return value.
 */
int MI_VPE_Free_IspDataBuf(u32 arg1)
{
	void *ctx[4];
	u32 payload = arg1;
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40016919);
	ret = handler(ctx, &payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VPE_Free_IspDataBuf);

/*
 * The dispatcher's third argument is stored to a stack slot that is never
 * read, so it is not taken here.
 *
 * Vendor bug, fixed: 0 was returned whatever the impl did, so a failed
 * allocation looked like a success with a NULL address.
 */
int MI_VPE_IOCTL_Alloc_IspDataBuf(void *ctx, u32 *payload)
{
	u32 arg = payload[0];
	int out = 0;
	int ret;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	ret = MI_VPE_IMPL_Alloc_IspDataBuf(arg, &out);
	payload[1] = out;
	return ret;
}

/*
 * The binary returns the r0 of MI_VPE_IMPL_GetIspApiData unchanged, so the
 * result is passed through.
 */
int MI_VPE_IOCTL_GetIspApiData(void *ctx, void *payload)
{
	u32 arg = *(u32 *)((u8 *)payload + 0x14);

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));

	return MI_VPE_IMPL_GetIspApiData((u32)(unsigned long)payload, arg);
}

/*
 * The binary returns the r0 of MI_VPE_IMPL_SetIspApiData unchanged, so the
 * result is passed through.
 */
int MI_VPE_IOCTL_SetIspApiData(void *ctx, void *payload)
{
	u32 arg = *(u32 *)((u8 *)payload + 0x14);

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));

	return MI_VPE_IMPL_SetIspApiData((u32)(unsigned long)payload, arg);
}

/*
 * Release callback of a /dev/mi_vpe open file. client+0 is the mi_device
 * pointer, client+4 the tgid. The device name is at +0xc of the mi_device.
 * The pseudo-C's extra printf arguments are register noise: the stock call
 * passes three registers and the format consumes two. The return value of
 * MI_VPE_IMPL_DeInit() is dropped, since the release callback is void.
 */
void mi_vpe_process_exit(void *client)
{
	void *mdev = *(void **)client;

	MI_COMMON_Print("client [%d] disconnected, module:%s\n",
			*(u32 *)((u8 *)client + 4),
			*(const char **)((u8 *)mdev + 0xc));
	MI_VPE_IMPL_DeInit();
}

/*
 * Open callback of a /dev/mi_vpe open file. The file object is a mi_file:
 * the mi_device pointer at +0, the tgid at +4. The device name is at +0xc of
 * the mi_device. The remaining three arguments are not read here.
 */
void mi_vpe_process_init(void *client, u32 arg1, u32 arg2, u32 arg3)
{
	void *mdev = *(void **)client;

	MI_COMMON_Print("client [%d] connected, module:%s\n",
			*(u32 *)((u8 *)client + 4),
			*(const char **)((u8 *)mdev + 0xc));
	MI_VPE_IMPL_Init();
}

/*
 * The callers pass the whole ioctl command; the low byte is the table index.
 * Indices at or above 0x1a return 0 instead of reading the table.
 */
u32 MI_DEVICE_WrapperFunction(u32 cmd)
{
	u8 idx = cmd;

	if (idx < 0x1a)
		return ((u32 *)((char *)&mi_vpe_data + 0x24))[idx];

	return 0;
}

u32 MI_DEVICE_GetDebugLevel(void)
{
	return *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
}

bool MI_DEVICE_IsDebugFileMatch(const char *path)
{
	char *slash;

	if (((char *)((char *)mi_vpe_bss + 0x0))[0] == '\0')
		return false;

	slash = strrchr(path, '/');
	if (slash != NULL)
		path = slash + 1;

	return strstr(((char *)((char *)mi_vpe_bss + 0x0)), path) != NULL;
}

bool MI_DEVICE_IsDebugFuncMatch(const char *func_name)
{
	if (((char *)((char *)mi_vpe_bss + 0x0))[0x100] == '\0')
		return false;

	return strstr(((char *)((char *)mi_vpe_bss + 0x0)) + 0x100, func_name) != NULL;
}

/*
 * The .data+0 object is the mutex. The debug level is the u32 at .data+0x8c,
 * read inline here as MI_DEVICE_GetDebugLevel() does elsewhere.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
void MI_VPE_IOCTL_Free_IspDataBuf(u8 *arg0, u32 *arg1)
{
	static const char fn_name[] = "MI_VPE_IOCTL_Free_IspDataBuf";
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(u8 **)(arg0 + 0x8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c")) {
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s>\n\033[0m",
					 fn_name, 0x196, fn_name);
	}
	MI_VPE_IMPL_Free_IspDataBuf(*arg1);
}

/*
 * Skip-frame request. The payload is { chn, arg1 }; the binary passes both to
 * the impl and ignores its result, so this function returns nothing.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), not the first name advanced, so it is
 * kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
void MI_VPE_IOCTL_SkipFrame(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_SkipFrame";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_SkipFrame";
	u32 chn = payload[0];
	u32 arg1 = payload[1];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d.\n\033[0m",
					 fn_name, 0x17b, fn_name_copy, chn);
	MI_VPE_IMPL_SkipFrame(chn, arg1);
}

/*
 * Port position query. The payload is { chn, port, out[] }; the impl writes
 * the result at payload + 8. The return value is the impl's r0, passed
 * through.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata,
 * not the first name advanced, so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
int MI_VPE_IOCTL_GetPortPosition(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_GetPortPosition";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_GetPortPosition";
	u32 chn = payload[0];
	u32 port = payload[1];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d Port: %d.\n\033[0m",
					 fn_name, 0x16d, fn_name_copy, chn, port);
	return MI_VPE_IMPL_GetPortShowPosition(chn, port, &payload[2]);
}

/*
 * Set port show position. The payload is { chn, port, arg2[] }; the impl gets
 * a pointer to payload+8. The impl's result is not used, so this function
 * returns nothing.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
void MI_VPE_IOCTL_SetPortPosition(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_SetPortPosition";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_SetPortPosition";
	u32 chn = payload[0];
	u32 port = payload[1];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d Port: %d.\n\033[0m",
					 fn_name, 0x15e, fn_name_copy, chn, port);
	MI_VPE_IMPL_SetPortShowPosition(chn, port, &payload[2]);
}

/*
 * Get port crop. The payload is { chn, port, arg2[] }; the impl gets a pointer
 * to payload+8. The impl's result is not used, so this function returns
 * nothing.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
void MI_VPE_IOCTL_GetPortCrop(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_GetPortCrop";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_GetPortCrop";
	u32 chn = payload[0];
	u32 port = payload[1];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d Port: %d.\n\033[0m",
					 fn_name, 0x14f, fn_name_copy, chn, port);
	MI_VPE_IMPL_GetPortCrop(chn, port, &payload[2]);
}

/*
 * Set port crop. The payload is { chn, port, arg2[] }; the impl gets a pointer
 * to payload+8. The impl's result is not used, so this function returns
 * nothing.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
void MI_VPE_IOCTL_SetPortCrop(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_SetPortCrop";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_SetPortCrop";
	u32 chn = payload[0];
	u32 port = payload[1];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d Port: %d.\n\033[0m",
					 fn_name, 0x140, fn_name_copy, chn, port);
	MI_VPE_IMPL_SetPortCrop(chn, port, (u16 *)&payload[2]);
}

/*
 * Get port mode. The payload is { chn, port, arg2[] }; the impl gets a pointer
 * to payload+8. The impl's result is not used, so this function returns
 * nothing.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
void MI_VPE_IOCTL_GetPortMode(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_GetPortMode";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_GetPortMode";
	u32 chn = payload[0];
	u32 port = payload[1];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d Port: %d.\n\033[0m",
					 fn_name, 0x118, fn_name_copy, chn, port);
	MI_VPE_IMPL_GetPortMode(chn, port, &payload[2]);
}

/*
 * Set port mode. The payload is { chn, port, arg2[] }; the impl gets a pointer
 * to payload+8. The impl's result is not used, so this function returns
 * nothing.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
void MI_VPE_IOCTL_SetPortMode(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_SetPortMode";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_SetPortMode";
	u32 chn = payload[0];
	u32 port = payload[1];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d Port: %d.\n\033[0m",
					 fn_name, 0x109, fn_name_copy, chn, port);
	MI_VPE_IMPL_SetPortMode(chn, port, &payload[2]);
}

/*
 * Disable port. The payload is { chn, port }; the impl's result is not used,
 * so this function returns nothing. The dispatcher's third argument is not read
 * by the binary, so it is not taken here.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
void MI_VPE_IOCTL_DisablePort(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_DisablePort";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_DisablePort";
	u32 chn = payload[0];
	u32 port = payload[1];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d Port: %d.\n\033[0m",
					 fn_name, 0xfb, fn_name_copy, chn, port);
	MI_VPE_IMPL_DisablePort(chn, port);
}

/*
 * Enable port. The payload is { chn, port }; the impl's result is not used, so
 * this function returns nothing. The dispatcher's third argument is not read by
 * the binary, so it is not taken here.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
void MI_VPE_IOCTL_EnablePort(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_EnablePort";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_EnablePort";
	u32 chn = payload[0];
	u32 port = payload[1];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d Port: %d.\n\033[0m",
					 fn_name, 0xed, fn_name_copy, chn, port);
	MI_VPE_IMPL_EnablePort(chn, port);
}

/*
 * Get channel rotation. The 3rd and 4th IMPL arguments are never read there, so 0 is passed. The payload is { chn, data... }; the data after the first word is
 * handed to the impl. The impl's result is returned unchanged (r0 is left
 * alone by the epilogue). The dispatcher's third argument is not read by the
 * binary, so it is not taken here.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
u32 MI_VPE_IOCTL_GetChannelRotation(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_GetChannelRotation";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_GetChannelRotation";
	u32 chn = payload[0];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d.\n\033[0m",
					 fn_name, 0xe0, fn_name_copy, chn);
	return MI_VPE_IMPL_GetChannelRotation(chn, payload + 1, 0, 0);
}

/*
 * Set channel rotation. The payload is { chn, etype }; the impl's result is not
 * used, so this function returns nothing. The dispatcher's third argument is
 * not read by the binary, so it is not taken here.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
void MI_VPE_IOCTL_SetChannelRotation(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_SetChannelRotation";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_SetChannelRotation";
	u32 chn = payload[0];
	u32 etype = payload[1];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d eType: %d.\n\033[0m",
					 fn_name, 0xd2, fn_name_copy, chn, etype);
	MI_VPE_IMPL_SetChannelRotation(chn, etype);
}

/*
 * Get channel region luma. The payload (ioctl argument block, offsets in
 * words) is: [0] chn, [1..] data handed to the impl through a two-word
 * descriptor { &payload[1], payload[0xd] }, [0xe..] data handed to the impl
 * as its third argument, [0x14] the impl's fourth argument. The descriptor
 * is cleared first, as the binary does. The impl's result is returned
 * unchanged (r0 is left alone by the epilogue). The dispatcher's third and
 * fourth arguments are not read by the binary, so they are not taken here.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
u32 MI_VPE_IOCTL_GetChannelRegionLuma(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_GetChannelRegionLuma";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_GetChannelRegionLuma";
	struct {
		u32 *data;
		u32 field_34;
	} desc;
	u32 chn = payload[0];
	u32 arg4 = payload[0x14];
	u32 (*impl)(u32, void *, u32 *, u32);
	u32 level;

	memset(&desc, 0, sizeof(desc));
	desc.data = payload + 1;
	desc.field_34 = payload[0xd];

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d.\n\033[0m",
					 fn_name, 0xc4, fn_name_copy, chn);
	impl = (u32 (*)(u32, void *, u32 *, u32))MI_VPE_IMPL_GetChannelRegionLuma;
	return impl(chn, &desc, payload + 0xe, arg4);
}

/*
 * Get channel crop. The 3rd and 4th IMPL arguments are unused there, so 0 is passed. The payload is { chn, data... }; the data after the first word is
 * handed to the impl. The impl's result is returned unchanged (r0 is left
 * alone by the epilogue). The dispatcher's third argument is not read by the
 * binary, so it is not taken here.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
u32 MI_VPE_IOCTL_GetChannelCrop(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_GetChannelCrop";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_GetChannelCrop";
	u32 chn = payload[0];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d.\n\033[0m",
					 fn_name, 0xb2, fn_name_copy, chn);
	return MI_VPE_IMPL_GetChannelCrop(chn, payload + 1, 0, 0);
}

/*
 * Set channel crop; the impl reads four u16 values from the payload. The payload is { chn, data... }; the data after the first word is
 * handed to the impl. The impl's result is returned unchanged (r0 is left
 * alone by the epilogue). The dispatcher's third argument is not read by the
 * binary, so it is not taken here.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
u32 MI_VPE_IOCTL_SetChannelCrop(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_SetChannelCrop";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_SetChannelCrop";
	u32 chn = payload[0];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d.\n\033[0m",
					 fn_name, 0xa4, fn_name_copy, chn);
	return MI_VPE_IMPL_SetChannelCrop(chn, (const u16 *)(payload + 1));
}

/*
 * Get channel param. The 3rd and 4th IMPL arguments are unused there, so 0 is passed. The payload is { chn, data... }; the data after the first word is
 * handed to the impl. The impl's result is returned unchanged (r0 is left
 * alone by the epilogue). The dispatcher's third argument is not read by the
 * binary, so it is not taken here.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
u32 MI_VPE_IOCTL_GetChannelParam(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_GetChannelParam";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_GetChannelParam";
	u32 chn = payload[0];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d.\n\033[0m",
					 fn_name, 0x96, fn_name_copy, chn);
	return MI_VPE_IMPL_GetChannelParam(chn, payload + 1, 0, 0);
}

/*
 * Set channel param; the impl has no translated prototype, so the second argument is kept as a u32 pointer. The payload is { chn, data... }; the data after the first word is
 * handed to the impl. The impl's result is returned unchanged (r0 is left
 * alone by the epilogue). The dispatcher's third argument is not read by the
 * binary, so it is not taken here.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
u32 MI_VPE_IOCTL_SetChannelParam(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_SetChannelParam";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_SetChannelParam";
	u32 chn = payload[0];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d.\n\033[0m",
					 fn_name, 0x88, fn_name_copy, chn);
	return MI_VPE_IMPL_SetChannelParam(chn, payload + 1);
}

/*
 * Channel request. The payload is { chn }; the impl takes only the channel
 * (an earlier Ghidra view showed a second argument, but the binary never
 * sets r1) and its result is returned unchanged.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata,
 * not the first name advanced, so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
int MI_VPE_IOCTL_StopChannel(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_StopChannel";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_StopChannel";
	u32 chn = payload[0];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d.\n\033[0m",
					 fn_name, 0x7a, fn_name_copy, chn);
	return MI_VPE_IMPL_StopChannel(chn);
}

/*
 * Channel request. The payload is { chn }; the impl takes only the channel
 * (an earlier Ghidra view showed a second argument, but the binary never
 * sets r1) and its result is returned unchanged.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata,
 * not the first name advanced, so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
int MI_VPE_IOCTL_StartChannel(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_StartChannel";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_StartChannel";
	u32 chn = payload[0];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d.\n\033[0m",
					 fn_name, 0x6f, fn_name_copy, chn);
	return MI_VPE_IMPL_StartChannel(chn);
}

/*
 * Set channel attribute. The payload is { chn, attr... }; the data after the
 * first word is handed to the impl, which takes only two arguments. The impl's
 * result is returned unchanged (r0 is left alone by the epilogue). The
 * dispatcher's third argument is not read by the binary, so it is not taken.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
u32 MI_VPE_IOCTL_SetChannelAttr(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_SetChannelAttr";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_SetChannelAttr";
	u32 chn = payload[0];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d.\n\033[0m",
					 fn_name, 100, fn_name_copy, chn);
	return MI_VPE_IMPL_SetChannelAttr(chn, (const u8 *)(payload + 1));
}

/*
 * Get channel attribute. The payload is { chn, attr... }; the data after the
 * first word is handed to the impl. The impl's 3rd and 4th arguments are never
 * read there, so 0 is passed. The impl's result is returned unchanged (r0 is left alone by the epilogue). The
 * dispatcher's third argument is not read by the binary, so it is not taken.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
int MI_VPE_IOCTL_GetChannelAttr(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_GetChannelAttr";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_GetChannelAttr";
	u32 chn = payload[0];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d.\n\033[0m",
					 fn_name, 0x56, fn_name_copy, chn);
	return MI_VPE_IMPL_GetChannelAttr(chn, payload + 1, 0, 0);
}

/*
 * Channel request. The payload is { chn }; the impl takes only the channel
 * (an earlier Ghidra view showed a second argument, but the binary never
 * sets r1) and its result is returned unchanged.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata,
 * not the first name advanced, so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
int MI_VPE_IOCTL_DestroyChannel(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_DestroyChannel";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_DestroyChannel";
	u32 chn = payload[0];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d.\n\033[0m",
					 fn_name, 0x49, fn_name_copy, chn);
	return MI_VPE_IMPL_DestroyChannel(chn);
}

/*
 * Create channel. The payload is { chn, attr... }; the data after the first
 * word is handed to the impl (a ushort * in the impl). The impl's
 * result is returned unchanged (r0 is left alone by the epilogue). The
 * dispatcher's third argument is not read by the binary, so it is not taken.
 *
 * The "<%s>" log argument is a second copy of the function name in .rodata
 * (the literal is name + strlen + 1), so it is kept as its own array.
 *
 * The mutex stays locked on return: ctx+8 is ctx[2] of MI_DEVICE_Ioctl(),
 * which unlocks it.
 */
u32 MI_VPE_IOCTL_CreateChannel(void *ctx, u32 *payload)
{
	static const char fn_name[] = "MI_VPE_IOCTL_CreateChannel";
	static const char fn_name_copy[] = "MI_VPE_IOCTL_CreateChannel";
	u32 chn = payload[0];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vpe_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vpe_data + 0x0));
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/vpe_ioctl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: <%s> Ch: %d.\n\033[0m",
					 fn_name, 0x3e, fn_name_copy, chn);
	return MI_VPE_IMPL_CreateChannel(chn, (const u16 *)(payload + 1));
}

struct mi_device *MI_DEVICE_Instance(void)
{
	return (struct mi_device *)((char *)((char *)&mi_vpe_data + 0x90));
}

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
{
	return *(struct proc_dir_entry **)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x98);
}

/* Barrier hook for the input task. The binary reads no arguments and does
 * nothing, so the prototype is left empty. Its caller is not identified here. */
int _MI_ISP_BarrierInputTask(void)
{
	return 0;
}

/* Dequeue hook for the input task. The binary reads no arguments and returns
 * 1 unconditionally. Its caller is not identified here. */
int _MI_ISP_DequeueInputTask(void)
{
	return 1;
}

/* Dequeue hook for the output task. The binary reads no arguments and returns
 * 1 unconditionally. Its caller is not identified here. */
int _MI_ISP_DequeueOutputTask(void)
{
	return 1;
}

/* Input-port bind callback for the ISP channel. The binary does nothing here
 * and reports success. */
int _MI_ISP_OnBindInputPort(void)
{
	return 0;
}

/* Input-port unbind callback for the ISP channel. The binary does nothing here
 * and reports success. */
int _MI_ISP_OnUnBindInputPort(void)
{
	return 0;
}

/* Output-port bind callback for the ISP channel. The binary does nothing here
 * and reports success. */
int _MI_ISP_OnBindOutputPort(void)
{
	return 0;
}

/* Output-port unbind callback for the ISP channel. The binary does nothing here
 * and reports success. */
int _MI_ISP_OnUnBindOutputPort(void)
{
	return 0;
}

/* LDC input-task enqueue. The binary does nothing here and reports success. */
int _MI_LDC_EnqueueInputTask(void)
{
	return 0;
}

/* LDC input-task barrier. The binary does nothing here and reports success. */
int _MI_LDC_BarrierInputTask(void)
{
	return 0;
}

/* LDC input-task status check. The binary always answers 1. */
int _MI_LDC_CheckInputTaskStatus(void)
{
	return 1;
}

/* LDC input-task dequeue. The binary always answers 1. */
int _MI_LDC_DequeueInputTask(void)
{
	return 1;
}

/* LDC output-task status check. The binary always answers 1. */
int _MI_LDC_CheckOutputTaskStatus(void)
{
	return 1;
}

/* LDC output-task dequeue. The binary always answers 1. */
int _MI_LDC_DequeueOutputTask(void)
{
	return 1;
}

/* LDC pass-skip mode query. The binary always answers 2. Meaning of the value is not known from this function alone. */
int _MI_LDC_CheckPassSkipMode(void)
{
	return 2;
}

/* LDC input-port bind callback. The binary does nothing here and reports success. */
int _MI_LDC_OnBindInputPort(void)
{
	return 0;
}

/* LDC input-port unbind callback. The binary does nothing here and reports success. */
int _MI_LDC_OnUnBindInputPort(void)
{
	return 0;
}

/* LDC output-port bind callback. The binary does nothing here and reports success. */
int _MI_LDC_OnBindOutputPort(void)
{
	return 0;
}

/* Output-port unbind callback for the LDC channel. The binary does nothing here. */
int _MI_LDC_OnUnBindOutputPort(void)
{
	return 0;
}

/*
 * Sets the 32-bit word at g_bss_0210 + 0x12b0 to 0x93a and reports success.
 * The value is written unconditionally, and no dequeue happens here.
 */
int _MI_SCL_DequeueInputTask(void)
{
	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b0) = 0x93a;
	return 1;
}

/*
 * arg2 + 0xc is an array of pointers. Entries from +0x10 through +0x1c
 * inclusive are visited (the loop runs the increment before the test).
 */
int _MI_SCL_OnPrepareOutputTaskMetaInfo(u32 arg0, int *arg1, int arg2)
{
	int *slot = (int *)(arg2 + 0xc);
	u8 *ctx = ((u8 *)((char *)mi_vpe_bss + 0x210)) + *arg1 * 0x870;

	do {
		slot++;
		if (*slot != 0) {
			*(u32 *)((u8 *)*slot + 0x74) = 1;
			*(u32 *)((u8 *)*slot + 0x78) = *(u32 *)(ctx + 0x7cc);
		}
	} while (slot != (int *)(arg2 + 0x1c));

	return 0;
}

/* Input-port bind callback for the SCL channel. The binary does nothing here. */
int _MI_SCL_OnBindInputPort(void)
{
	return 0;
}

/* Input-port unbind callback for the SCL channel. The binary does nothing here. */
int _MI_SCL_OnUnBindInputPort(void)
{
	return 0;
}

/* Input-port attribute dump callback for the VPE channel. The binary does nothing here. */
int _MI_VPE_OnDumpInputPortAttr(void)
{
	return 0;
}

/* Help callback for the VPE channel. The binary does nothing here. */
int _MI_VPE_OnHelp(void)
{
	return 0;
}

/*
 * Proc dump of the VPE device attributes. The first two argument words are
 * passed back to the print callback. Only device 0 exists: any other id
 * returns 0xa0078008, and 0 on success.
 *
 * The "ROI_Status" column prints no field of the state object, and the
 * "UseCmdq" column prints the constant 1.
 */
u32 _MI_VPE_OnDumpDevAttr(mi_vpe_dump_fn print, void *arg2, u32 devId)
{
	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_OnDumpDevAttr", 0xac3,
		       "handle.OnPrintOut == NULL");
		BUG();
	}
	if (devId != 0)
		return 0xa0078008;

	print((void *)print, arg2,
	      "\r\n-------------------------- start dump DEV info --------------------------------\n");
	print((void *)print, arg2, "%7s%13s%12s%12s%9s%12s%13s%12s%13s%12s\n",
	      "DevID", "3DNR_Status", "ROI_Status", "SupportIRQ", "IRQ_num",
	      "IRQ_Enable", "DropStatus0", "DropFence0", "DropStatus1",
	      "DropFence1");
	print((void *)print, arg2, "%7d", devId);
	print((void *)print, arg2, "%3d(chnid %2d)",
	      *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1270), *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1274));
	print((void *)print, arg2, "%12d", *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x126c));
	print((void *)print, arg2, "%12d", *(u8 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x128d));
	print((void *)print, arg2, "%9d", *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1248));
	print((void *)print, arg2, "%12d", *(u8 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x128c));
	print((void *)print, arg2, "%13d", *(u8 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x125a));
	print((void *)print, arg2, "%12d", *(u16 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x125c));
	print((void *)print, arg2, "%13d", *(u8 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x125e));
	print((void *)print, arg2, "%12d\n", *(u16 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1260));
	print((void *)print, arg2, "%10s%12s%9s%10s%9s%11s%11s%7s\n",
	      "eRunMode", "EnIrqMode", "UseCmdq", "vsyncCnt", "WorkCnt",
	      "IsrthrCnt", "BotthrCnt", "Point");
	print((void *)print, arg2, "%10x", *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1264));
	print((void *)print, arg2, "%12x", *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1290));
	print((void *)print, arg2, "%9d", 1);
	print((void *)print, arg2, "%10d", *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12cc));
	print((void *)print, arg2, "%9d", *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b4));
	print((void *)print, arg2, "%11d", *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b8));
	print((void *)print, arg2, "%11d", *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12bc));
	print((void *)print, arg2, "%7d\n", *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b0));
	print((void *)print, arg2,
	      "-------------------------- End dump dev %d info --------------------------------\n",
	      devId);
	return devId;
}

/*
 * Output-port bind capability callback. It sets the bind capability word at
 * +0xc of pstPortBindCaps, from the port state in arg2 and the attributes in
 * arg3. The printk format takes four values. The binary also passes arg2, arg3
 * and the NULL pointer, which the format does not consume, so they are not
 * passed here.
 */
int _MI_SCL_OnGetOutputPortBindCapability(u32 arg1, u8 *arg2, int *arg3,
					  u8 *pstPortBindCaps)
{
	u8 *flags = ((u8 *)((char *)&mi_vpe_data + 0xb8));
	u32 level;

	if (pstPortBindCaps == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c",
		       "_MI_SCL_OnGetOutputPortBindCapability", 0xa53,
		       "pstPortBindCaps == NULL");
		BUG();
	}

	*(u32 *)(pstPortBindCaps + 0xc) = 1;
	if (flags[0] != 0 && (*(u32 *)(arg2 + 0x10) & ~2U) == 0 && *arg3 == 2)
		*(u32 *)(pstPortBindCaps + 0xc) = 5;
	if (flags[1] != 0 && *arg3 == 2 && arg3[4] == 0)
		*(u32 *)(pstPortBindCaps + 0xc) |= 0x10;

	level = MI_DEVICE_GetDebugLevel();
	if (level > 4 ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_SCL_OnGetOutputPortBindCapability") ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c")) {
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: @@##%d %d %d %08x.\n\033[0m",
					 "_MI_SCL_OnGetOutputPortBindCapability", 0xa69,
					 flags[0], *arg3, *arg3 == 2,
					 *(u32 *)(pstPortBindCaps + 0xc));
	}
	return 0;
}

/*
 * Logs an output port bind. Logged when the debug level is above 2, or when
 * this function or its source file is in the debug filter. arg1 and arg3 are
 * structs whose fields are read at the offsets shown; arg2 is a u32 array.
 */
int _MI_SCL_OnBindOutputPort(u32 arg0, u8 *arg1, u32 *arg2, u8 *arg3)
{
	if (MI_DEVICE_GetDebugLevel() > 2 ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_SCL_OnBindOutputPort") ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c")) {
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: chnl%u, port%u -->  mod:%d,  chnl%u, port%u.  bindMode:%u, lineCnt:%u\n\033[0m",
					 "_MI_SCL_OnBindOutputPort", 0xa7c,
					 *(u32 *)(arg1 + 0x8),
					 *(u32 *)(arg1 + 0x10),
					 arg2[0],
					 arg2[2],
					 arg2[4],
					 *(u32 *)(arg3 + 0xc),
					 *(u32 *)(arg3 + 0x10));
	}

	return 0;
}

/*
 * Logs an output port unbind and always returns 0. Logged when the debug level
 * is above 2, or when this function or its source file is in the debug filter.
 * Counterpart of _MI_SCL_OnBindOutputPort(), with the same argument layout:
 * arg1 is the local port (channel at +0x8, port at +0x10), arg2 the peer
 * port as a u32 array (module [0], channel [2], port [4]).
 *
 * Uncertain: arg0 is not used by the binary, and the struct types of arg1
 * and arg2 are not recovered, so the offsets are kept.
 */
int _MI_SCL_OnUnBindOutputPort(u32 arg0, u8 *arg1, u32 *arg2)
{
	if (MI_DEVICE_GetDebugLevel() > 2 ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_SCL_OnUnBindOutputPort") ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c")) {
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: chnl%u, port%u -->  mod:%d,  chnl%u, port%u \n\033[0m",
					 "_MI_SCL_OnUnBindOutputPort", 0xa82,
					 *(u32 *)(arg1 + 0x8),
					 *(u32 *)(arg1 + 0x10),
					 arg2[0],
					 arg2[2],
					 arg2[4]);
	}

	return 0;
}

/*
 * Compares the input frame of a channel with the one remembered for it.
 * arg[0] is the channel id and arg[3] points to the input frame; the frame
 * fields used are two u32 words at +0x24 and +0x28 and the u16 width and
 * height at +0x38 and +0x3a. The new values are always stored in the channel
 * record (+0x364..+0x36a). Returns 1 and refreshes the compared copy at
 * +0x4f0..+0x4fa when any of them differs from it, otherwise 0.
 */
u32 _MI_VPE_SCL_CheckInputChanged(int *arg)
{
	static const char fn_name[] = "_MI_VPE_SCL_CheckInputChanged";
	const char *const file_name = MI_VPE_IMPL_C_FILE;
	u32 chn = arg[0];
	u8 *chn_res = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
	u8 *frame;
	u32 word_24, word_28;
	u16 width, height;
	u32 cur[20];

	memset(cur, 0, sizeof(cur));
	frame = (u8 *)arg[3];
	width = *(u16 *)(frame + 0x38);
	height = *(u16 *)(frame + 0x3a);
	word_28 = *(u32 *)(frame + 0x28);
	word_24 = *(u32 *)(frame + 0x24);

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstChnRes->stSrcWin.u16Width %d X pstBuffFrame->u16Width: %d.\n\033[0m",
					 fn_name, 0x51e,
					 *(u16 *)(chn_res + 0x368), width);

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstChnRes->stSrcWin.u16Height %d X pstBuffFrame->u16Height: %d.\n\033[0m",
					 fn_name, 0x51f,
					 *(u16 *)(chn_res + 0x36a), height);

	*(u16 *)(chn_res + 0x368) = width;
	*(u16 *)(chn_res + 0x36a) = height;
	*(u32 *)(chn_res + 0x364) = word_28;

	if (*(u16 *)(chn_res + 0x4f8) == width &&
	    *(u16 *)(chn_res + 0x4fa) == height &&
	    *(u32 *)(chn_res + 0x4f4) == word_28 &&
	    *(u32 *)(chn_res + 0x4f0) == word_24)
		return 0;

	*(u16 *)(chn_res + 0x4fa) = height;
	*(u16 *)(chn_res + 0x4f8) = width;
	*(u32 *)(chn_res + 0x4f4) = word_28;
	*(u32 *)(chn_res + 0x4f0) = word_24;
	return 1;
}

/*
 * Handler of a VPE proc debug command (argv: command, first value, second
 * value). The first two argument words are passed back to the print callback;
 * arg3 is not used. The last argument is the device resource, whose first word
 * is the magic number. Returns 0, or 0xa0078008 when rejected.
 *
 * The first value is parsed and discarded, and only the second one sets the
 * flag, always that of channel 0. The "channelID[%d]" error always prints 0.
 * Both are vendor bugs, kept: this is a debug command.
 */
int _MI_VPE_DebugClearBuf(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc,
			  char **argv, u32 *pstDevRes)
{
	const char *fmt;

	if (*pstDevRes != __MI_VPE_DEV_MAGIC__) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugClearBuf", 0xe2e,
		       "pstDevRes->u32MagicNumber != __MI_VPE_DEV_MAGIC__");
		BUG();
	}
	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugClearBuf", 0xe2f,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	if (argc < 3) {
		fmt = "Unsupport command count: %d.\n";
	} else if (((u8 *)((char *)mi_vpe_bss + 0x210))[0x30c] == 1) {
		simple_strtoul(argv[1], NULL, 10);
		((u8 *)((char *)mi_vpe_bss + 0x210))[0x879] = (u8)simple_strtoul(argv[2], NULL, 10) != 0;
		return 0;
	} else {
		argc = 0;
		fmt = "channelID[%d] is not Supported or not Create.\n";
	}
	print((void *)print, arg2, fmt, argc);
	return 0xa0078008;
}

/*
 * Handler of the VPE "debug level" proc command (argv: command, device, port,
 * level). The first two argument words are passed back to the print callback;
 * arg3 is not used. The last argument is the device info, whose first word is
 * the magic number. Returns 0, or 0xa0078008 when rejected.
 *
 * Vendor slip, kept: the "not Supported or not Create" message prints the
 * device id, although its text says channel.
 */
int _MI_VPE_DebugLv(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc,
		    char **argv, u32 *pstDevInfo)
{
	u8 dev, port;
	u32 level;

	if (*pstDevInfo != __MI_VPE_DEV_MAGIC__) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugLv", 0xe53,
		       "pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__");
		BUG();
	}
	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugLv", 0xe54, "handle.OnPrintOut == NULL");
		BUG();
	}

	if (argc < 4) {
		print((void *)print, arg2, "Unsupport command count: %d.\n",
		      argc);
		print((void *)print, arg2,
		      "VPE set PortMirror flip, channel port bMirror bFlip\n");
		return 0xa0078008;
	}

	dev = simple_strtoul(argv[1], NULL, 10);
	port = simple_strtoul(argv[2], NULL, 10);
	level = simple_strtoul(argv[3], NULL, 10);

	if (dev < 2 && ((u8 *)((char *)mi_vpe_bss + 0x210))[dev * 0x870 + 0x30c] == 1 && port < 4) {
		*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + dev * 0x870 + port * 0xb8 + 0x90) = level;
		print((void *)print, arg2,
		      "ChanID %d port %d, set u32DbgLv %u \r\n", dev, port,
		      level);
		return 0;
	}

	print((void *)print, arg2, "channelID[%d] is not Supported or not Create.\n",
	      dev);
	return 0xa0078008;
}

/*
 * Handler of the "portenable" proc command (argv: channel, port, enable).
 * The first two argument words are passed back to the print callback; arg3 is
 * not used. Returns 0, or 0xa0078008 on any rejected input.
 *
 * Vendor slip, kept: the enable value is truncated to 16 bits before it is
 * tested, so a value that is a multiple of 0x10000 disables the port.
 */
int _MI_VPE_DebugEnablePort(mi_vpe_dump_fn print, void *arg2, u32 arg3,
			    u32 argc, char **argv, u32 *pstDevInfo)
{
	u8 chn;
	u8 port;
	short enable;

	if (*pstDevInfo != MI_VPE_DEV_MAGIC) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugEnablePort", 0xe7f,
		       "pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__");
		BUG();
	}

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugEnablePort", 0xe80,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	if (argc < 4) {
		print((void *)print, arg2, "Unsupport command count: %d.\n",
		      argc);
		print((void *)print, arg2,
		      "VPE set portenable, channel port bEnable\n");
		return 0xa0078008;
	}

	chn = simple_strtoul(argv[1], NULL, 10);
	port = simple_strtoul(argv[2], NULL, 10);
	enable = simple_strtoul(argv[3], NULL, 10);

	if (chn < 2 && ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] == 1 && port < 4) {
		((u8 *)((char *)mi_vpe_bss + 0x210))[port * 0xb8 + chn * 0x870 + 0x20] = enable != 0;
		print((void *)print, arg2, "ChanID %d port %d, enable %d \r\n",
		      chn, port, enable != 0);
		return 0;
	}

	print((void *)print, arg2,
	      "channelID[%d] is not Supported or not Create.\n", chn);
	return 0xa0078008;
}

/*
 * Handler of the "precrop" proc command (argv: channel, port, x, y, width,
 * height). The first two argument words are passed back to the print callback;
 * arg3 is not used. Returns 0, or 0xa0078008 on any rejected input.
 *
 * The pre-crop config passed to MHAL is 0x10 bytes: port (u32 at +0), enable
 * (u8 at +4, always 1) and x, y, width, height (u16 at +6, +8, +0xa, +0xc).
 *
 * Vendor slip, kept: a port that is not enabled is reported, but the
 * "precrop(...)" line is printed and 0 is returned all the same.
 */
int _MI_VPE_DebugSetPreCop(mi_vpe_dump_fn print, void *arg2, u32 arg3,
			   u32 argc, char **argv, u32 *pstDevInfo)
{
	u8 chn;
	u8 port;
	u16 x, y, width, height;
	u8 *state;
	struct {
		u32 port;
		u8 enable;
		u8 pad0;
		u16 x, y, width, height;
		u16 pad1;
	} cfg;

	if (*pstDevInfo != MI_VPE_DEV_MAGIC) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugSetPreCop", 0xcf5,
		       "pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__");
		BUG();
	}

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugSetPreCop", 0xcf6,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	if (argc < 7) {
		print((void *)print, arg2, "Unsupport command count: %d.\n",
		      argc);
		print((void *)print, arg2,
		      "VPE set precrop, channel port pre-crop(x,y.width,heighys)\n");
		return 0xa0078008;
	}

	chn = simple_strtoul(argv[1], NULL, 10);
	port = simple_strtoul(argv[2], NULL, 10);
	x = simple_strtoul(argv[3], NULL, 10);
	y = simple_strtoul(argv[4], NULL, 10);
	width = simple_strtoul(argv[5], NULL, 10);
	height = simple_strtoul(argv[6], NULL, 10);

	if (chn > 1 || ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] != 1 || port > 3) {
		print((void *)print, arg2,
		      "channelID[%d] is not Supported or not Create.\n", chn);
		return 0xa0078008;
	}

	state = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
	if (((u8 *)((char *)mi_vpe_bss + 0x210))[port * 0xb8 + chn * 0x870 + 0x20] == 1) {
		memset(&cfg, 0, sizeof(cfg));
		cfg.port = port;
		cfg.enable = 1;
		cfg.x = x;
		cfg.y = y;
		cfg.width = width;
		cfg.height = height;
		MHalVpeSclPreCropConfig(*(void **)(state + 0x318), &cfg);
	} else {
		print((void *)print, arg2, "ChanID %d port %d not enable\r\n",
		      chn, port);
	}

	print((void *)print, arg2,
	      "ChanID %d port %d, precrop(%d,%d,%d,%d) \r\n", chn, port, x, y,
	      width, height);
	return 0;
}

/*
 * Handler of the "checkframepts" proc command (argv: channel, ON or OFF). The
 * first two argument words are passed back to the print callback; arg3 is not
 * used. Returns 0, or 0xa0078008 on any rejected input.
 *
 * Vendor slip, kept: asking for the state the flag already has is reported
 * as an argv[2] error. The usage text says "CHECK FRAMEID".
 */
int _MI_VPE_CheckFramePts(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc,
			  char **argv, u32 *pstDevInfo)
{
	u8 chn;
	u8 *state;

	if (*pstDevInfo != MI_VPE_DEV_MAGIC) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_CheckFramePts", 0xd5d,
		       "pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__");
		BUG();
	}

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_CheckFramePts", 0xd5e,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	if (argc < 3) {
		print((void *)print, arg2, "Unsupport command count: %d.\n",
		      argc);
		print((void *)print, arg2,
		      "VPE CHECK FRAMEID CHANNEL ID; [ON, OFF];.\n");
		return 0xa0078008;
	}

	chn = simple_strtoul(argv[1], NULL, 10);
	if (chn > 1 || ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] != 1) {
		print((void *)print, arg2,
		      "channelID[%d] is not Supported or not Create.\n", chn);
		return 0xa0078008;
	}

	state = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
	if (!strcmp(argv[2], "ON") && state[0x840] == 0) {
		state[0x840] = 1;
	} else if (!strcmp(argv[2], "OFF") && state[0x840] == 1) {
		state[0x840] = 0;
	} else {
		print((void *)print, arg2, "argv[2] is error[ON, OFF].\n");
		return 0xa0078008;
	}

	print((void *)print, arg2, "ChanID %d bCheckFramePts %d \r\n", chn,
	      state[0x840]);
	return 0;
}

/*
 * Handler of the "dumptaskfile" proc command (argv: channel, count, file path,
 * optional only-dump-on-resolution-change flag, optional port). The first two
 * argument words are passed back to the print callback; arg3 is not used.
 * Returns 0, or 0xa0078008 on any rejected input.
 *
 * The count must be 1 to 65534.
 *
 * Vendor bugs, fixed: the path was copied with strcpy() into the 32 bytes the
 * record has for it, overwriting the fields after them, and the port was read
 * from argv[4], the same word as the resolution-change flag.
 */
int _MI_VPE_DumpTaskFile(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc,
			 char **argv, u32 *pstDevInfo)
{
	u8 chn;
	u16 num;
	u8 *state;
	char *path;

	if (*pstDevInfo != MI_VPE_DEV_MAGIC) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DumpTaskFile", 0xd90,
		       "pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__");
		BUG();
	}

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DumpTaskFile", 0xd91,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	if (argc < 4) {
		print((void *)print, arg2, "Unsupport command count: %d.\n",
		      argc);
		print((void *)print, arg2,
		      "VPE DumpTaskFile chnid  num filepath.\n");
		return 0xa0078008;
	}

	chn = simple_strtoul(argv[1], NULL, 10);
	if (chn > 1 || ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] != 1) {
		print((void *)print, arg2,
		      "channelID[%d] is not Supported or not Create.\n", chn);
		return 0xa0078008;
	}

	num = simple_strtoul(argv[2], NULL, 10);
	if ((u16)(num - 1) > 0xfffd) {
		print((void *)print, arg2,
		      "argv[2] is %d error[0~65535].\n", num);
		return 0xa0078008;
	}

	if (strlen(argv[3]) >= 0x20) {
		print((void *)print, arg2, "filepath is longer than %d.\n",
		      0x1f);
		return 0xa0078008;
	}
	state = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
	*(u16 *)(state + 0x842) = num;
	path = (char *)(state + 0x844);
	strcpy(path, argv[3]);

	if (argc != 4) {
		u16 only_on_change = simple_strtoul(argv[4], NULL, 10);

		state[0x87a] = only_on_change != 0;
		print((void *)print, arg2, "bOnlyDumpResChange = %d\n",
		      state[0x87a]);
		if (argc != 5) {
			short dump_port = simple_strtoul(argv[5], NULL, 10);

			*(s32 *)(state + 0x87c) = dump_port;
			print((void *)print, arg2, "bDumpPort = %d\n",
			      dump_port);
		}
	}

	print((void *)print, arg2,
	      "ChanID %d u16DumpTaskFileNum %d filepath %s \r\n", chn, num,
	      path);
	return 0;
}

/*
 * Handler of the "checkbuf" proc command (argv: channel, flag value, optional
 * shell script path). The first two argument words are passed back to the
 * print callback; arg3 is not used. Returns 0, or 0xa0078008 on any rejected
 * input.
 *
 * The usage text printed for a bad argument count is the one of the "portenable"
 * command (copied by the vendor).
 */
int _MI_VPE_DebugCheckBuf(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc,
			  char **argv, u32 *pstDevInfo)
{
	u8 chn;
	u8 value;
	u8 *state;

	if (*pstDevInfo != MI_VPE_DEV_MAGIC) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugCheckBuf", 0xed2,
		       "pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__");
		BUG();
	}

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugCheckBuf", 0xed3,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	if (argc < 3) {
		print((void *)print, arg2, "Unsupport command count: %d.\n",
		      argc);
		print((void *)print, arg2,
		      "VPE set portenable, channel port bEnable\n");
		return 0xa0078008;
	}

	chn = simple_strtoul(argv[1], NULL, 10);
	value = simple_strtoul(argv[2], NULL, 10);

	if (chn < 2 && ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] == 1) {
		state = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
		state[0x880] = value;
		*(u32 *)(state + 0x94) = 0;
		*(u32 *)(state + 0x14c) = 0;
		*(u32 *)(state + 0x204) = 0;
		*(u32 *)(state + 0x2bc) = 0;
		if (argc == 3)
			memset(((char *)((char *)mi_vpe_bss + 0x22f0)), 0, 0x80);
		else
			snprintf(((char *)((char *)mi_vpe_bss + 0x22f0)), 0x80, "%s", argv[3]);
		print((void *)print, arg2,
		      "ChanID %d bCheckBufMagic %d gShellScriptAbsolutePath %s\r\n",
		      chn, state[0x880], ((char *)((char *)mi_vpe_bss + 0x22f0)));
		return 0;
	}

	print((void *)print, arg2,
	      "channelID[%d] is not Supported or not Create.\n", chn);
	return 0xa0078008;
}

void *_MI_VPE_IMPL_MiSysMap(u64 phyAddr, u32 u32Size, u32 bCache)
{
	return mi_sys_Vmap(phyAddr, u32Size, bCache);
}

int _MI_VPE_IMPL_MiSysFree(u32 arg1, u32 arg2, u32 arg3, u32 arg4)
{
	return mi_sys_PrivateDevChnHeapFree(7, 0, 0, arg4, arg1, arg2, arg3);
}

/*
 * Runs the script path stored in g_bss_22f0 as "/bin/sh -c <path>" through
 * call_usermodehelper() and waits for the process (UMH_WAIT_PROC). Nothing is
 * run when the path is empty. The result is only logged (warning level, debug
 * level above 1), and nothing is returned.
 */
void _MI_VPE_CallShell(void)
{
	char *envp[] = {
		"HOME=/",
		"PATH=/sbin:/usr/sbin:/bin:/usr/bin",
		"LD_LIBRARY_PATH=/lib",
		NULL,
	};
	static const char fn_name[] = "_MI_VPE_CallShell";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c";
	char cmd[0x80];
	char *argv[4];
	int ret;

	memset(cmd, 0, sizeof(cmd));
	argv[0] = "/bin/sh";
	argv[1] = "-c";
	argv[2] = cmd;
	argv[3] = NULL;
	memcpy(cmd, ((char *)((char *)mi_vpe_bss + 0x22f0)), strlen(((char *)((char *)mi_vpe_bss + 0x22f0))) + 1);

	if (cmd[0] != '\0') {
		ret = call_usermodehelper(argv[0], argv, envp, UMH_WAIT_PROC);
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: call %s %d\n\033[0m",
						 fn_name, 0x2d8, cmd, ret);
	}
}

u32 _MI_SCL_BarrierInputTask(u32 arg1, u32 vpe_chn)
{
	u8 *rec;
	u8 mode;
	int ret;
	int i;
	struct timespec64 ts;
	s64 now;

	if (vpe_chn > 2) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_SCL_BarrierInputTask") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: VpeChn is invalid! VpeChn = %u.\n\033[0m",
						 "_MI_SCL_BarrierInputTask", 0x8d0, vpe_chn);
		return 0xa0078001;
	}

	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b0) = 0x8d3;
	rec = ((u8 *)((char *)mi_vpe_bss + 0x210)) + vpe_chn * 0x870;

	if (rec[0x4fc] == 1 || rec[0x4fd] == 1) {
		if (*(u16 *)(rec + 0x4fc) == 0x101)
			mode = 3;
		else if (rec[0x4fd] == 1)
			mode = 1;
		else if (rec[0x4fc] == 1)
			mode = 2;
		else
			mode = 0;

		ret = MHalVpeSclSetWaitDone(*(u32 *)(rec + 0x318), arg1, mode);
		if (ret == 1) {
			if (MI_DEVICE_GetDebugLevel() > 4 ||
			    MI_DEVICE_IsDebugFuncMatch("_MI_SCL_BarrierInputTask") ||
			    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: (%s %d)exec function pass\n\033[0m",
							 "_MI_SCL_BarrierInputTask", 0x8e5,
							 "_MI_SCL_BarrierInputTask", 0x8e5);
		} else {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch("_MI_SCL_BarrierInputTask") ||
			    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
							 "_MI_SCL_BarrierInputTask", 0x8e5,
							 "_MI_SCL_BarrierInputTask", 0x8e5);
		}
	} else if (MI_DEVICE_GetDebugLevel() != 0 ||
		   MI_DEVICE_IsDebugFuncMatch("_MI_SCL_BarrierInputTask") ||
		   MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c")) {
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: no port enabled\n\033[0m",
					 "_MI_SCL_BarrierInputTask", 0x8ec);
	}

	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b0) = 0x8ef;
	atomic_inc((atomic_t *)(rec + 0x4a4));
	for (i = 0; i < 4; i++) {
		if (rec[0x568 + i * 0x70] == 1)
			atomic_inc((atomic_t *)(rec + 0xcc + i * 0xb8));
	}

	memset(rec + 0x500, 0, 0x2a0);
	getrawmonotonic64(&ts);
	/* The binary multiplies only the low 32 bits of tv_sec. */
	now = (s64)1000000 * (s32)ts.tv_sec + (s32)ts.tv_nsec / 1000;
	*(s64 *)(rec + 0x7e0) = now;
	*(s64 *)(rec + 0x818) = now - *(s64 *)(rec + 0x7d8);
	return 0;
}

/*
 * VPE (ISP side) pre-process input task callback. arg1 is not used. The input
 * task (pstInputTask) starts with the channel id, which must be below 3 (the
 * binary logs it and returns 0xa0078001 otherwise). It must hold exactly one
 * buffer description (+4 == 1) whose pointer is at +0xc and whose field +0x10
 * is 1; otherwise the function returns 2. On success, with the channel's
 * semaphore held, it fills the buffer config (pstBufConfig) from it and
 * returns 0.
 *
 * The 8 bytes at desc+0 are copied as one u64 (ldrd/strd in the binary).
 * The bound lets channel 2 through, although only two channels exist. mi_sys
 * never passes it: _MI_VPE_CreateDevice() registers two.
 */
u32 _MI_ISP_OnPreProcessInputTask(void *arg1, u32 *pstInputTask, u8 *pstBufConfig)
{
	static const char fn_name[] = "_MI_ISP_OnPreProcessInputTask";
	const char *const file_name = MI_VPE_IMPL_C_FILE;
	struct semaphore *sem;
	u8 *desc;

	if (!pstBufConfig) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_ISP_OnPreProcessInputTask", 0x2e1, "!pstBufConfig");
		BUG();
	}
	if (!pstInputTask) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_ISP_OnPreProcessInputTask", 0x2e2, "!pstInputTask");
		BUG();
	}

	if (pstInputTask[0] > 2) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: VpeChn is invalid! VpeChn = %u.\n\033[0m",
						 fn_name, 0x2e3, pstInputTask[0]);
		return 0xa0078001;
	}

	desc = (u8 *)pstInputTask[3];
	if (pstInputTask[1] != 1 || !desc || *(u32 *)(desc + 0x10) != 1)
		return 2;

	sem = (struct semaphore *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + pstInputTask[0] * 0x870 + 0x478);
	down(sem);
	pstBufConfig[8] = 0;
	pstBufConfig[4] = 1;
	*(u32 *)(pstBufConfig + 0x10) = 1;
	*(u32 *)(pstBufConfig + 0x24) = 0;
	*(u64 *)(pstBufConfig + 0x18) = *(u64 *)(u8 *)pstInputTask[3];
	*(u32 *)(pstBufConfig + 0x28) = 0xb;
	*(u16 *)(pstBufConfig + 0x20) = *(u16 *)((u8 *)pstInputTask[3] + 0x38);
	*(u16 *)(pstBufConfig + 0x22) = *(u16 *)((u8 *)pstInputTask[3] + 0x3a);
	up(sem);
	return 0;
}

/*
 * Prepare one input task of the SCL stage. arg1 is not used, task is
 * { chn, type(1), ?, info } and buf is the buffer config that gets filled.
 * Returns 0 when the config was filled, 2 when the frame is skipped, and
 * 0xa0078001 for an invalid channel.
 *
 * info is a pointer at task+0xc: +0x10 must be 1 and +0x24 must be 0xb; the
 * u16 words at +0x38 and +0x3a are stored in the channel at +0x438/+0x43c.
 *
 * buf: bytes +4..+7 are the per-port "valid" flags, bytes +8..+0xb are
 * cleared, and per port i a record at buf + i * 0x28 is filled at offsets
 * +0x10 (u32), +0x18 (u64), +0x20 and +0x22 (u16), +0x24 and +0x28 (u32) and
 * +0x2e (u16).
 *
 * The channel bound check is "chn > 2" although only two channels exist.
 * mi_sys never passes 2: _MI_VPE_CreateDevice() registers two channels.
 */
u32 _MI_SCL_OnPreProcessInputTask(u32 arg1, u32 *task, u8 *buf)
{
	static const char fn_name[] = "_MI_SCL_OnPreProcessInputTask";
	static const char fn_name_bug[] = "_MI_SCL_OnPreProcessInputTask";
	const char *const file_name = MI_VPE_IMPL_C_FILE;
	u8 port_enable[4];
	u8 vif_mask = 0;
	u8 *entry, *info, *port;
	struct semaphore *sem;
	u32 chn;
	s32 task_id;
	u32 i;

	port_enable[0] = 0;
	port_enable[1] = 0;
	port_enable[2] = 0;
	port_enable[3] = 0;

	if (!buf) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       fn_name_bug, 0x6bd, "!pstBufConfig");
		BUG();
	}
	if (!task) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       fn_name_bug, 0x6be, "!pstInputTask");
		BUG();
	}

	chn = task[0];
	if (chn > 2) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: VpeChn is invalid! VpeChn = %u.\n\033[0m",
						 fn_name, 0x6bf, task[0]);
		return 0xa0078001;
	}

	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b0) = 0x6c1;
	entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
	info = (u8 *)task[3];

	if (task[1] != 1 || !info || *(u32 *)(info + 0x10) != 1 ||
	    *(u32 *)(info + 0x24) != 0xb || *(u32 *)(entry + 0x354) != 1)
		return 2;
	task_id = *(s32 *)(entry + 0x4a4);
	if (task_id > (s32)((u8 *)((char *)mi_vpe_bss + 0x210))[0x12c0] || task_id < 0)
		return 2;

	sem = (struct semaphore *)(entry + 0x478);
	down(sem);
	memcpy(entry + 0x3b0, entry + 0x3b8, 8);
	*(u32 *)(entry + 0x3c8) = *(u32 *)(entry + 0x3cc);
	memcpy(entry + 0x428, entry + 0x404, 0x24);
	*(u32 *)(entry + 0x438) = *(u16 *)(info + 0x38);
	*(u32 *)(entry + 0x43c) = *(u16 *)(info + 0x3a);
	for (i = 0; i < 4; i++) {
		port = entry + 0x20 + i * 0xb8;
		port_enable[i] = port[0];
		port[0x78] = port[0x79];
		memcpy(port + 0x14, port + 4, 0x10);
		*(u32 *)(port + 0x84) = *(u32 *)(port + 0x8c);
		*(u32 *)(port + 0x88) = *(u32 *)(port + 0x90);
	}
	up(sem);

	if (memcmp(entry + 0x428, entry + 0x44c, 0x24) == 0) {
		if (entry[0x470] == 0) {
			if (MHalIspGetHdrFifoFull() != 0) {
				MHal_VIF_InputMask(*(u32 *)(entry + 0x474), 1);
				MHalIspResetHdrFifoFull();
				msleep(0x1e);
				MHal_VIF_InputMask(*(u32 *)(entry + 0x474), 0);
			}
			MHal_VIF_GetInputMask(*(u32 *)(entry + 0x474), &vif_mask);
			if (vif_mask != 0)
				MHal_VIF_InputMask(*(u32 *)(entry + 0x474), 0);
		} else {
			if (MI_DEVICE_GetDebugLevel() > 4 ||
			    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
			    MI_DEVICE_IsDebugFileMatch(file_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: vifchn %d, unmask sleep10\n\033[0m",
							 fn_name, 0x6f0,
							 *(u32 *)(entry + 0x474));
			MHal_VIF_InputMask(*(u32 *)(entry + 0x474), 0);
			entry[0x470] = 0;
		}
	} else {
		MHal_VIF_GetInputMask(*(u32 *)(entry + 0x474), &vif_mask);
		if (vif_mask == 0) {
			if (MI_DEVICE_GetDebugLevel() > 4 ||
			    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
			    MI_DEVICE_IsDebugFileMatch(file_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: bVifMask %d, drop frame\n\033[0m",
							 fn_name, 0x6ea, vif_mask);
			return 2;
		}
	}

	if (*(u32 *)(entry + 0x7b0) > *(u32 *)(entry + 0x7ac) &&
	    entry[0x7b4] != 0) {
		*(u32 *)(entry + 0x7ac) = *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12cc);
		return 2;
	}

	for (i = 0; i < 4; i++) {
		u8 *rec = buf + i * 0x28;
		u8 *p = entry + i * 0xb8;

		*(u32 *)(rec + 0x10) = 1;
		*(u64 *)(rec + 0x18) = *(u64 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1250);
		*(u32 *)(rec + 0x28) = *(u32 *)(p + 0x3c);
		*(u32 *)(rec + 0x24) = *(u32 *)(info + 0x2c);
		*(u16 *)(rec + 0x20) = *(u16 *)(p + 0x34);
		*(u16 *)(rec + 0x2e) = 0x20;
		*(u16 *)(rec + 0x22) = *(u16 *)(p + 0x36);
		buf[8 + i] = 0;
		if (port_enable[i] == 1 && *(u16 *)(rec + 0x20) != 0 &&
		    *(u16 *)(rec + 0x22) != 0 && p[0x21] == 0) {
			buf[4 + i] = 1;
			if (i != 0 && entry[0x7b4] == 0)
				buf[4] = 0;
		} else {
			buf[4 + i] = 0;
		}
	}
	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b0) = 0x72a;
	return 0;
}

/*
 * arg1 is the MHAL command queue object; its function at +0xc is
 * CheckBufAvailable(cmdq, 0x1000). pstInputTask is { VpeChn, port count, a
 * word that is set here, buffer info pointer }; arg3 has the same shape. The
 * buffer info holds a type at +0x10, a u32 at +0x38 and the two u16 sizes at
 * +0x38 and +0x3a.
 *
 * Vendor bugs, fixed:
 * - The command block built at the end takes the plane addresses (+0x28) and
 *   strides (+0x40) of a frame description that is the constant NULL, so a
 *   frame buffer (as opposed to realtime input) crashed the kernel. MHAL sets
 *   up the read DMA with them, and they are at these offsets in the frame data
 *   of the input buffer info (+0x20), so that is what is used now.
 * - The first warning read the buffer type through a NULL pointer when there
 *   was no input buffer.
 */
u32 _MI_ISP_EnqueueInputTask(void *arg1, u32 *pstInputTask, u32 *arg3)
{
	u8 *rec;
	struct semaphore *sem;
	u32 *in_buf;
	u32 *out_buf;
	u32 chn;
	u32 unused[0x50 / sizeof(u32)];
	u64 cmd[13];
	u8 *frame;
	int ret;

	if (pstInputTask == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c",
		       "_MI_ISP_EnqueueInputTask", 0x2fe, "!pstInputTask");
		BUG();
	}

	chn = pstInputTask[0];
	if (chn > 2) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_ISP_EnqueueInputTask") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: VpeChn is invalid! VpeChn = %u.\n\033[0m",
						 "_MI_ISP_EnqueueInputTask", 0x2ff, pstInputTask[0]);
		return 0xa0078001;
	}

	in_buf = (u32 *)pstInputTask[3];
	if (pstInputTask[1] != 1 || in_buf == NULL || in_buf[4] != 1) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_ISP_EnqueueInputTask") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: u32MaxValidInputPortNum = %u, pastInputPortBufInfo[0] = %p,  eBufType = %d\n\033[0m",
						 "_MI_ISP_EnqueueInputTask", 0x304,
						 pstInputTask[1], (void *)pstInputTask[3],
						 in_buf ? in_buf[4] : 0);
		return 3;
	}

	if (arg3 == NULL) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_ISP_EnqueueInputTask") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: \n\033[0m",
						 "_MI_ISP_EnqueueInputTask", 0x309);
		return 3;
	}

	out_buf = (u32 *)arg3[4];
	if (arg3[1] != 1 || out_buf == NULL || out_buf[4] != 1) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_ISP_EnqueueInputTask") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: \n\033[0m",
						 "_MI_ISP_EnqueueInputTask", 0x30e);
		return 3;
	}

	if (out_buf[0xe] != in_buf[0xe]) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_ISP_EnqueueInputTask") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: in res: %u*%u,  out res: %u*%u\n\033[0m",
						 "_MI_ISP_EnqueueInputTask", 0x315,
						 *(u16 *)((u8 *)in_buf + 0x38),
						 *(u16 *)((u8 *)in_buf + 0x3a),
						 *(u16 *)((u8 *)out_buf + 0x38),
						 *(u16 *)((u8 *)out_buf + 0x3a));
		return 3;
	}

	/* The binary clears this block, which is never read afterwards. */
	memset(unused, 0, sizeof(unused));
	rec = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
	sem = (struct semaphore *)(rec + 0x478);
	*(u32 *)(rec + 0x4c4) = *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12cc);
	arg3[2] = *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12c4);
	pstInputTask[2] = *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12c4);
	*(unsigned long *)(rec + 0x4c8) = jiffies;
	down(sem);

	if (((u32 *)pstInputTask[3])[0xd] == 2) {
		int (*check_buf_available)(void *, u32);

		memset(cmd, 0, sizeof(cmd));
		check_buf_available = *(int (**)(void *, u32))((u8 *)arg1 + 0xc);
		if (check_buf_available(arg1, 0x1000) == 0 &&
		    (MI_DEVICE_GetDebugLevel() > 1 ||
		     MI_DEVICE_IsDebugFuncMatch("_MI_ISP_EnqueueInputTask") ||
		     MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c")))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: 0 == pstMHALCMDQ->MHAL_CMDQ_CheckBufAvailable(cmdinf, 0x1000)\n\033[0m",
						 "_MI_ISP_EnqueueInputTask", 0x342);

		frame = (u8 *)in_buf + 0x20;
		*(u32 *)((u8 *)cmd + 0x18) = *(u32 *)(frame + 0x40);
		*(u32 *)((u8 *)cmd + 0x1c) = *(u32 *)(frame + 0x44);
		*(u32 *)((u8 *)cmd + 0x20) = *(u32 *)(frame + 0x48);
		rec = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
		cmd[0] = *(u64 *)(frame + 0x28) + *(u64 *)(rec + 0x3e8);
		cmd[1] = *(u64 *)(frame + 0x30) + *(u64 *)(rec + 0x3f0);
		cmd[2] = *(u64 *)(frame + 0x38) + *(u64 *)(rec + 0x3f8);
		cmd[5] = 0;

		ret = MHalVpeIspProcess(*(u32 *)(rec + 0x310), arg1, cmd);
		if (ret == 1) {
			if (MI_DEVICE_GetDebugLevel() > 4 ||
			    MI_DEVICE_IsDebugFuncMatch("_MI_ISP_EnqueueInputTask") ||
			    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: (%s %d)exec function pass\n\033[0m",
							 "_MI_ISP_EnqueueInputTask", 0x352,
							 "_MI_ISP_EnqueueInputTask", 0x352);
		} else {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch("_MI_ISP_EnqueueInputTask") ||
			    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
							 "_MI_ISP_EnqueueInputTask", 0x352,
							 "_MI_ISP_EnqueueInputTask", 0x352);
		}
	}

	up(sem);
	return 1;
}

/*
 * Input-port bind capability callback for the LDC channel. The first three
 * arguments are not used by the binary. The caps object gets 1 at +0xc.
 */
int _MI_LDC_OnGetInputPortBindCapability(u32 arg1, u32 arg2, u32 arg3, void *pstPortBindCaps)
{
	if (pstPortBindCaps == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c",
		       "_MI_LDC_OnGetInputPortBindCapability", 0x417,
		       "pstPortBindCaps == NULL");
		BUG();
	}

	*(u32 *)((char *)pstPortBindCaps + 0xc) = 1;
	return 0;
}

/*
 * Output-port bind capability callback for the LDC channel. The first three
 * arguments are not used by the binary. The caps object gets 1 at +0xc.
 */
int _MI_LDC_OnGetOutputPortBindCapability(u32 arg1, u32 arg2, u32 arg3, void *pstPortBindCaps)
{
	if (pstPortBindCaps == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c",
		       "_MI_LDC_OnGetOutputPortBindCapability", 0x421,
		       "pstPortBindCaps == NULL");
		BUG();
	}

	*(u32 *)((char *)pstPortBindCaps + 0xc) = 1;
	return 0;
}

/*
 * Input-port bind capability callback for the SCL channel. The caps object
 * gets 1 at +0xc, or 5 when the port has field +0x10 == 0 and arg3 matches
 * the pattern checked below. arg1 is not used by the binary. arg2 and arg3 are
 * not named by anything, so their fields keep their offsets.
 */
int _MI_SCL_OnGetInputPortBindCapability(u32 arg1, void *arg2, int *arg3,
					 void *pstPortBindCaps)
{
	if (pstPortBindCaps == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c",
		       "_MI_SCL_OnGetInputPortBindCapability", 0xa44,
		       "pstPortBindCaps == NULL");
		BUG();
	}

	*(u32 *)((char *)pstPortBindCaps + 0xc) = 1;
	if (*(int *)((char *)arg2 + 0x10) == 0 && arg3[0] == 7 &&
	    arg3[4] == 0 && arg3[3] == 0)
		*(u32 *)((char *)pstPortBindCaps + 0xc) = 5;

	return 0;
}

/*
 * LDC pre-process input task callback. arg1 is not used. The input task (arg2)
 * must hold exactly one buffer description (+4 == 1) whose pointer is at +0xc,
 * and that description must have fields +0x10 == 1, +0x24 == 0xb and
 * +0x2c == 0; otherwise the function returns 2. On success it fills the buffer
 * config (arg3) from it and returns 0.
 *
 * The 8 bytes at desc+0 are copied as one u64 (ldrd/strd in the binary).
 */
u32 _MI_LDC_OnPreProcessInputTask(void *arg1, u8 *pstInputTask, u8 *pstBufConfig)
{
	u8 *desc;

	if (!pstBufConfig) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_LDC_OnPreProcessInputTask", 0x3e0, "!pstBufConfig");
		BUG();
	}
	if (!pstInputTask) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_LDC_OnPreProcessInputTask", 0x3e1, "!pstInputTask");
		BUG();
	}

	desc = *(u8 **)(pstInputTask + 0xc);
	if (*(u32 *)(pstInputTask + 4) != 1 || !desc ||
	    *(u32 *)(desc + 0x10) != 1 || *(u32 *)(desc + 0x24) != 0xb ||
	    *(u32 *)(desc + 0x2c) != 0)
		return 2;

	pstBufConfig[8] = 0;
	pstBufConfig[4] = 1;
	*(u32 *)(pstBufConfig + 0x10) = 1;
	*(u32 *)(pstBufConfig + 0x28) = 0xb;
	*(u32 *)(pstBufConfig + 0x24) = 0;
	*(u64 *)(pstBufConfig + 0x18) = *(u64 *)desc;
	*(u16 *)(pstBufConfig + 0x20) =
		*(u16 *)(*(u8 **)(pstInputTask + 0xc) + 0x38);
	*(u16 *)(pstBufConfig + 0x22) =
		*(u16 *)(*(u8 **)(pstInputTask + 0xc) + 0x3a);
	return 0;
}

/*
 * Output-port bind capability callback for the ISP channel. The caps object
 * gets 1 at +0xc, or 5 when the port has field +0x10 == 0 and arg3 matches the
 * pattern checked below. arg1 is not used by the binary. arg2 and arg3 are not
 * named by anything, so their fields keep their offsets.
 */
int _MI_ISP_OnGetOutputPortBindCapability(u32 arg1, void *arg2, int *arg3,
					  void *pstPortBindCaps)
{
	if (pstPortBindCaps == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c",
		       "_MI_ISP_OnGetOutputPortBindCapability", 0x3bb,
		       "pstPortBindCaps == NULL");
		BUG();
	}

	*(u32 *)((char *)pstPortBindCaps + 0xc) = 1;
	if (*(int *)((char *)arg2 + 0x10) == 0 && arg3[0] == 7 &&
	    arg3[4] == 0 && arg3[3] == 2)
		*(u32 *)((char *)pstPortBindCaps + 0xc) = 5;

	return 0;
}

/*
 * Ghidra shows two more printk arguments after the four the format reads
 * (arg1-side and arg2-side pointers). The format never consumes them, so they
 * are not passed here.
 */
int _MI_ISP_OnGetInputPortBindCapability(u32 arg0, u8 *arg1, int *arg2,
					 u8 *pstPortBindCaps)
{
	if (pstPortBindCaps == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c",
		       "_MI_ISP_OnGetInputPortBindCapability",
		       0x3a9,
		       "pstPortBindCaps == NULL");
		BUG();
	}

	*(u32 *)(pstPortBindCaps + 0xc) = 1;
	if (((char *)((char *)&mi_vpe_data + 0xba))[0] != '\0' &&
	    *(int *)(arg1 + 0x4) == 0 &&
	    *(int *)(arg1 + 0x8) == 0 &&
	    *(int *)(arg1 + 0x10) == 0 &&
	    arg2[0] == 6 &&
	    arg2[1] == 0 &&
	    arg2[2] == 0 &&
	    arg2[4] == 0) {
		*(u32 *)(pstPortBindCaps + 0xc) = 5;
	}

	return 0;
}

/*
 * Handler of a VPE proc command (argv: command, value). The first two argument
 * words are passed back to the print callback; arg3 is not used. The last
 * argument is the device resource, whose first word is the magic number and
 * whose byte at +0x12b8 receives the parsed value (stored truncated to a byte).
 * Returns 0, or 0xa0078008 when fewer than two words were given.
 */
int _MI_VPE_SetInitAtom(mi_vpe_dump_fn print, void *arg2, u32 arg3, u32 argc,
			char **argv, u32 *pstDevRes)
{
	if (*pstDevRes != __MI_VPE_DEV_MAGIC__) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_SetInitAtom", 0xdda,
		       "pstDevRes->u32MagicNumber != __MI_VPE_DEV_MAGIC__");
		BUG();
	}
	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_SetInitAtom", 0xddb,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	if (argc < 2) {
		print((void *)print, arg2, "Unsupport command count: %d.\n", argc);
		return 0xa0078008;
	}
	*((u8 *)pstDevRes + 0x12b8) = (u8)simple_strtoul(argv[1], NULL, 10);
	return 0;
}

/*
 * VPE scaler interrupt handler. dev is the device context: +0x8 is passed to
 * the wake-up call, +0x125c bit 3 enables the first counter, +0x1288 is the
 * handle for the scaler IRQ calls, +0x1248 receives the current pts,
 * +0x12bc and +0x12c4 are counters and +0x128c keeps the last status.
 * Status bit 0 counts at +0x12c4 (only with +0x125c bit 3 set), bit 1
 * stamps the pts, counts at +0x12bc and stores the status at +0x128c.
 * Always returns 1, even when the scaler raised nothing.
 */
irqreturn_t _MI_VPE_Isr(int irq, void *dev_id)
{
	u8 *dev = dev_id;
	u32 status;

	memset(&status, 0, 4);
	status = MHalVpeSclCheckIrq(*(u32 *)(dev + 0x1288));
	if (status != 0) {
		MHalVpeSclClearIrq(*(u32 *)(dev + 0x1288));
		if ((*(u32 *)(dev + 0x125c) & 8) != 0) {
			if (status & 1)
				*(u32 *)(dev + 0x12c4) += 1;
		}
		if (status & 2) {
			mi_sys_GetCurPts(dev + 0x1248);
			*(u32 *)(dev + 0x12bc) += 1;
			*(u32 *)(dev + 0x128c) = status;
		}
		mi_sys_NotifyWakeupISREvent(*(u32 *)(dev + 0x8), 0);
	}
	return IRQ_HANDLED;
}

int _MI_VPE_IMPL_MiSysFlashCache(void *pVirtAddr, u32 arg2, u32 arg3)
{
	if (pVirtAddr == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c",
		       "_MI_VPE_IMPL_MiSysFlashCache", 0x23c, "NULL == pVirtAddr");
		BUG();
	}

	return mi_sys_VFlushInvCache(pVirtAddr, arg2, arg3);
}

int _MI_VPE_IMPL_MiSysUnMap(void *pVirtAddr, u32 arg2, u32 arg3)
{
	if (pVirtAddr == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c",
		       "_MI_VPE_IMPL_MiSysUnMap", 0x248, "NULL == pVirtAddr");
		BUG();
	}

	return mi_sys_UnVmap(pVirtAddr, arg2, arg3);
}

/*
 * Allocation callback handed to MHalVpeInit() by _MI_VPE_CreateDevice().
 * Allocates from the private device/channel heap of module id 7 (VPE),
 * device 0, channel 0, under the buffer name the HAL passes, or "vpe-mhal"
 * when it passes none. The callee's r0 is returned unchanged.
 *
 * Uncertain: phyAddr is where the callee stores the physical address (the
 * assert names it and compares it with NULL); its pointee type is not
 * established. The meaning of arg2 (passed as the 5th argument, probably the
 * size) and arg4 (passed as the 8th) is not established either. The callee's
 * parameter list is not recovered, so it is declared variadic as in mi_vif
 * and mi_divp.
 */
int _MI_VPE_IMPL_MiSysAlloc(const char *name, u32 arg2, void *phyAddr,
			    u32 arg4)
{
	if (phyAddr == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       __func__, 0x22d, "NULL == phyAddr");
		BUG();
	}

	if (name == NULL)
		name = "vpe-mhal";

	return mi_sys_PrivateDevChnHeapAlloc(7, 0, 0, name, arg2, phyAddr, 0,
					     arg4);
}

/*
 * One-time setup of the VPE device, called by MI_VPE_IMPL_Init(). The stock
 * module has no symbol for this function (.text+0x2cec); the name is the
 * function name string it passes to the log.
 *
 * Returns 0 on the normal path, also when already initialised. Returns 1 when
 * a HAL debug-level call or MHalVpeDeInit() fails.
 *
 * Vendor bug, fixed: when request_irq() failed, free_irq() was called for it,
 * and again by MI_VPE_IMPL_DeInit().
 *
 * Oddities, kept:
 * - ret is 0xa0078006 when mi_sys_RegisterDev() succeeded and 0xa0078010 when
 *   it failed, and is only returned on the two error paths below.
 * - the paths for a failed MHalVpeInit() are never taken: it returns 1.
 * - when mi_sys_RegisterDev() fails, mi_sys_RegistCommand() hits its BUG().
 * - the word at +0x1268 is set to 1 above, so the irq id is always 0xa7.
 * - the irq flag written before MHalVpeSclGetIrqNum() is always overwritten.
 *
 * Uncertain: the meaning of the registration info words (written as found)
 * and of the second MHalVpeInit()/MHalVpeSclGetIrqNum() arguments.
 */
int _MI_VPE_CreateDevice(void)
{
	u32 dev_info[0x1ac / 4];
	void *proc_ops[5];
	void *alloc_ops[5];
	u8 level;
	void *handle;
	int ret;
	int i;

	if (((u8 *)((char *)mi_vpe_bss + 0x210))[0xc]++ != 0) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(__func__) ||
		    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Already Initialized\n\033[0m",
						 __func__, 0xfa6);
		return 0;
	}

	((u8 *)((char *)mi_vpe_bss + 0x210))[0xd] = 0;
	MHalVpeGetCaps(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x124e);
	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1268) = 1;

	memset(dev_info, 0, sizeof(dev_info));
	dev_info[0] = 7;
	dev_info[3] = 4;
	dev_info[4] = 2;
	dev_info[5] = 3;
	dev_info[1] = 0;
	dev_info[2] = 1;
	dev_info[6] = *(u32 *)(((u8 *)((char *)&mi_vpe_data + 0xb8)) + 4);
	for (i = 0; i < 3; i++) {
		memcpy(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10fc + i * 0x6c, ((u8 *)((char *)&mi_vpe_data + 0xb8)) + 8 + i * 100, 100);
		memcpy((u8 *)dev_info + 0x1c + i * 100, ((u8 *)((char *)&mi_vpe_data + 0xb8)) + 8 + i * 100, 100);
	}

	memset(proc_ops, 0, sizeof(proc_ops));
	proc_ops[0] = _MI_VPE_OnDumpDevAttr;
	proc_ops[1] = _MI_VPE_OnDumpChannelAttr;
	proc_ops[2] = _MI_VPE_OnDumpInputPortAttr;
	proc_ops[3] = _MI_VPE_OnDumpOutPortAttr;
	proc_ops[4] = _MI_VPE_OnHelp;

	handle = mi_sys_RegisterDev(dev_info, ((u8 *)((char *)mi_vpe_bss + 0x210)) + 8, proc_ops,
				    MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
	*(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10) = handle;
	if (handle == NULL) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(__func__) ||
		    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Failed to register dev[%d].\033[0m",
						 __func__, 0xfe3, 0);
		ret = 0xa0078010;
	} else {
		ret = 0xa0078006;
	}

	((u8 *)((char *)mi_vpe_bss + 0x210))[0x12c0] = 1;
	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x14) = 2;
	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 8) = 0x56504544;

	mi_sys_RegistCommand("setprecrop", 6, _MI_VPE_DebugSetPreCop,
			     *(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10));
	mi_sys_RegistCommand("stopchnl", 2, _MI_VPE_DebugStopChnl,
			     *(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10));
	mi_sys_RegistCommand("checkframepts", 2, _MI_VPE_CheckFramePts,
			     *(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10));
	mi_sys_RegistCommand("dumptaskfile", 5, _MI_VPE_DumpTaskFile,
			     *(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10));
	mi_sys_RegistCommand("setatom", 1, _MI_VPE_SetInitAtom,
			     *(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10));
	mi_sys_RegistCommand("setmirrorflip", 4, _MI_VPE_DebugSetPortMirrorFlip,
			     *(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10));
	mi_sys_RegistCommand("clearbuf", 2, _MI_VPE_DebugClearBuf,
			     *(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10));
	mi_sys_RegistCommand("debuglv", 3, _MI_VPE_DebugLv,
			     *(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10));
	mi_sys_RegistCommand("enableport", 3, _MI_VPE_DebugEnablePort,
			     *(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10));
	mi_sys_RegistCommand("skipframe", 2, _MI_VPE_DebugSkipFrame,
			     *(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10));
	mi_sys_RegistCommand("checkbuf", 3, _MI_VPE_DebugCheckBuf,
			     *(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10));

	if (MI_DEVICE_GetDebugLevel() == 1) {
		level = 0xff;
		if (MHalVpeIspDbgLevel(&level) != 1) {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch(__func__) ||
			    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
							 __func__, 0x100e, __func__, 0x100e);
			return 1;
		}
		if (MI_DEVICE_GetDebugLevel() > 3 ||
		    MI_DEVICE_IsDebugFuncMatch(__func__) ||
		    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n(%s %d)exec function pass\n\033[0m",
						 __func__, 0x100e, __func__, 0x100e);

		if (MHalVpeSclDbgLevel(&level) != 1) {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch(__func__) ||
			    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
							 __func__, 0x100f, __func__, 0x100f);
			return 1;
		}
		if (MI_DEVICE_GetDebugLevel() > 3 ||
		    MI_DEVICE_IsDebugFuncMatch(__func__) ||
		    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n(%s %d)exec function pass\n\033[0m",
						 __func__, 0x100f, __func__, 0x100f);
	}

	memset(alloc_ops, 0, sizeof(alloc_ops));
	alloc_ops[0] = _MI_VPE_IMPL_MiSysAlloc;
	alloc_ops[1] = _MI_VPE_IMPL_MiSysFree;
	alloc_ops[2] = _MI_VPE_IMPL_MiSysMap;
	alloc_ops[3] = _MI_VPE_IMPL_MiSysUnMap;
	alloc_ops[4] = _MI_VPE_IMPL_MiSysFlashCache;

	if (!MHalVpeInit(alloc_ops, *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1240)))
		goto init_failed;

	for (i = 0; i < 64; i++) {
		sema_init((struct semaphore *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12d4 + i * 0x1c), 1);
		sema_init((struct semaphore *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x19d4 + i * 0x1c), 1);
	}

	((u8 *)((char *)mi_vpe_bss + 0x210))[0x128c] = 0;
	if (*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1268) == 1)
		*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1290) = 0xa7;
	else if (*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1268) == 2)
		*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1290) = 0x5f;

	if (((u8 *)((char *)mi_vpe_bss + 0x210))[0x20d4] == 1)
		((u8 *)((char *)mi_vpe_bss + 0x210))[0x128d] = 0;

	if (!MHalVpeSclGetIrqNum((u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1248),
				 *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1290))) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(__func__) ||
		    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Failed to get irq.\n\033[0m",
						 __func__, 0x103e);
		((u8 *)((char *)mi_vpe_bss + 0x210))[0x128d] = 0;
	} else {
		((u8 *)((char *)mi_vpe_bss + 0x210))[0x128d] = 1;
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(__func__) ||
		    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: get irq: %d.\n\033[0m",
						 __func__, 0x1045,
						 *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1248));
	}

	if (((u8 *)((char *)mi_vpe_bss + 0x210))[0x128d] == 1) {
		if (request_irq(*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1248), _MI_VPE_Isr,
				IRQF_SHARED | IRQF_ONESHOT, "VPE-IRQ",
				((u8 *)((char *)mi_vpe_bss + 0x210)) + 8) < 0) {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch(__func__) ||
			    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Failed to request_irq: %d.\n\033[0m",
							 __func__, 0x104d,
							 *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1248));
			goto free_irq;
		}
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(__func__) ||
		    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: success to request_irq: %d.\n\033[0m",
						 __func__, 0x1050,
						 *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1248));
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(__func__) ||
	    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", __func__, 0x1054);
	return 0;

init_failed:
	if (MHalVpeDeInit() != 1) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(__func__) ||
		    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
						 __func__, 0x1058, __func__, 0x1058);
		return 1;
	}
	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(__func__) ||
	    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n(%s %d)exec function pass\n\033[0m",
					 __func__, 0x1058, __func__, 0x1058);
free_irq:
	((u8 *)((char *)mi_vpe_bss + 0x210))[0x128d] = 0;
	return ret;
}

/* Modes 1 to 4 map through the table; any other mode returns 0. */
u8 _MI_VPE_CoverCompressMode2Hal(int arg1)
{
	if ((u32)arg1 - 1U < 4)
		return mi_vpe_rodata_08a8[(u32)arg1 - 1U];

	return 0;
}

/*
 * Writes the name of a pixel format (MI_SYS pixel format enum) into buf.
 * Values 0..12 and 0x4c are plain formats. Every other value is treated as a
 * raw Bayer format: (fmt - 0x10) % 12 picks the Bayer pattern and the 12-wide
 * band starting at 0x10 picks the bit depth, printed as "<pattern>_<depth>".
 *
 * Uncertain: the parameter's enum type is not named in the binary. The
 * function ends in bl/pop after strcpy and sprintf; neither caller uses r0,
 * so it is taken as void. Pattern index 10 gives "G3" and index 11 gives "I1",
 * the odd order is the binary's. Values 13..15 and above 0x57 still take the
 * Bayer path (depth "ERROR"); values 0x4d..0x57 get depth "MAX".
 */
void TRANS_PIXEL_TOSTRING(u32 ePixelFormat, char *buf)
{
	const char *name;
	const char *depth;
	u32 bayer;

	switch (ePixelFormat) {
	case 0:
		name = "YUV422YUYV";
		break;
	case 1:
		name = "ARGB8888";
		break;
	case 2:
		name = "ABGR8888";
		break;
	case 3:
		name = "BGRA8888";
		break;
	case 4:
		name = "RGB565";
		break;
	case 5:
		name = "ARGB1555";
		break;
	case 6:
		name = "ARGB4444";
		break;
	case 7:
		name = "I2";
		break;
	case 8:
		name = "I4";
		break;
	case 9:
		name = "I8";
		break;
	case 10:
		name = "YUV422SP";
		break;
	case 11:
		name = "YUV420SP";
		break;
	case 12:
		name = "MST420";
		break;
	case 0x4c:
		name = "MAX";
		break;
	default:
		bayer = ePixelFormat - 0x10;
		switch (bayer % 12) {
		case 0:
			name = "RG";
			break;
		case 1:
			name = "GR";
			break;
		case 2:
			name = "BG";
			break;
		case 3:
			name = "GB";
			break;
		case 4:
			name = "R0";
			break;
		case 5:
			name = "G0";
			break;
		case 6:
			name = "B0";
			break;
		case 7:
			name = "G1";
			break;
		case 8:
			name = "G2";
			break;
		case 9:
			name = "I0";
			break;
		case 10:
			name = "G3";
			break;
		default:
			name = "I1";
			break;
		}

		if (bayer < 12)
			depth = "8BPP";
		else if (ePixelFormat - 0x1c < 12)
			depth = "10BPP";
		else if (ePixelFormat - 0x28 < 12)
			depth = "12BPP";
		else if (ePixelFormat - 0x34 < 12)
			depth = "14BPP";
		else if (ePixelFormat - 0x40 < 12)
			depth = "16BPP";
		else if (ePixelFormat - 0x4c < 12)
			depth = "MAX";
		else
			depth = "ERROR";

		sprintf(buf, "%s_%s", name, depth);
		return;
	}

	strcpy(buf, name);
}

/*
 * Proc dump of the VPE output ports: one row for each of the 4 ports of each
 * created channel (2 channels). The first two argument words are passed back
 * to the print callback. Returns 0.
 *
 * Uncertain: the meaning of the port fields beyond their column titles. The
 * "magic" column prints "magicErr" when the word at port+0x94 is non-zero and
 * "magicOk" when it is zero, then the word itself. The channel-created flag is
 * re-read for every port, as in the binary.
 */
int _MI_VPE_OnDumpOutPortAttr(mi_vpe_dump_fn print, void *arg2)
{
	char pixel[20];
	u32 chn;
	u32 port;
	u8 *ch;
	u8 *p;
	u32 magic;

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_OnDumpOutPortAttr", 0xb49,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	print((void *)print, arg2,
	      "\r\n-------------------------- start dump OUTPUT PORT info -----------------------\n");
	print((void *)print, arg2,
	      "%7s%8s%8s%11s%12s%19s%9s%9s%8s%10s%8s%9s%11s%5s%20s\n",
	      "ChnId", "PortId", "Enable", "Pixel", "bMirr/flip", "PortCrop",
	      "OutputW", "OutputH", "Stride", "Compress", "GetCnt", "FailCnt",
	      "FinishCnt", "fps", "magic");

	for (chn = 0; chn < 2; chn++) {
		ch = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
		for (port = 0; port < 4; port++) {
			p = ch + port * 0xb8;
			if (ch[0x30c] != 1)
				continue;

			memset(pixel, 0, sizeof(pixel));
			print((void *)print, arg2, "%7d", chn);
			print((void *)print, arg2, "%8d", port);
			print((void *)print, arg2, "%8d", p[0x20]);
			TRANS_PIXEL_TOSTRING(*(u32 *)(p + 0x9c), pixel);
			print((void *)print, arg2, "%11s", pixel);
			print((void *)print, arg2, "(%4d,%5d)", p[0xc8], p[0xc9]);
			print((void *)print, arg2, "%4d,%4d,%4d,%4d",
			      *(u16 *)(p + 0xb4), *(u16 *)(p + 0xb6),
			      *(u16 *)(p + 0xb8), *(u16 *)(p + 0xba));
			print((void *)print, arg2, "%9d", *(u16 *)(p + 0xa0));
			print((void *)print, arg2, "%9d", *(u16 *)(p + 0xa2));
			print((void *)print, arg2, "%8d", *(u32 *)(p + 0x54));
			print((void *)print, arg2, "%10d", *(u32 *)(p + 0x30));
			print((void *)print, arg2, "%8llu", *(u64 *)(p + 0x58));
			print((void *)print, arg2, "%9llu", *(u64 *)(p + 0x60));
			print((void *)print, arg2, "%11llu", *(u64 *)(p + 0x68));
			print((void *)print, arg2, "%5d.%02d", p[0x88], p[0x89]);
			magic = *(u32 *)(p + 0x94);
			print((void *)print, arg2, "%10s %10u\n",
			      magic ? "magicErr" : "magicOk", magic);
		}
	}

	print((void *)print, arg2,
	      "-------------------------- End dump OUTPUT PORT info -------------------------\n");
	return 0;
}

/*
 * Proc dump of the VPE channel attributes: three tables (attributes, input
 * counters, timing) with one row per created channel. The first two
 * argument words are the debug handle, passed back to the print callback.
 * Always returns 0.
 *
 * Uncertain: the callback table may pass a third argument (device id, as for
 * _MI_VPE_OnDumpDevAttr); this function never reads r2, so it is left out.
 * The "DropInCnt" column reads the u64 at record +0x870, which is the first
 * word of the following record (for channel 1, past both records); the binary
 * does this, it is kept as is.
 */
u32 _MI_VPE_OnDumpChannelAttr(mi_vpe_dump_fn print, void *arg2)
{
	char pixel[20];
	u8 *rec;
	u32 chn;

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_OnDumpChannelAttr", 0xaec,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	print((void *)print, arg2,
	      "\r\n-------------------------- start dump CHN info --------------------------------\n");

	print((void *)print, arg2, "%7s%8s%10s%10s%11s%21s%9s%21s%6s%6s%9s\n",
	      "ChnId", "status", "InWH", "MaxWH", "InPix", "Crop", "IspIn",
	      "HwCrop", "bRot", "eRot", "RunMode");
	for (chn = 0; chn < 2; chn++) {
		rec = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
		if (rec[0x30c] != 1)
			continue;
		memset(pixel, 0, sizeof(pixel));
		print((void *)print, arg2, "%7d", chn);
		print((void *)print, arg2, "%8d", *(u32 *)(rec + 0x354));
		print((void *)print, arg2, "%6dx%4d", *(u16 *)(rec + 0x368),
		      *(u16 *)(rec + 0x36a));
		print((void *)print, arg2, "%6dx%4d", *(u16 *)(rec + 0x31c),
		      *(u16 *)(rec + 0x31e));
		TRANS_PIXEL_TOSTRING(*(u32 *)(rec + 0x320), pixel);
		print((void *)print, arg2, "%11s", pixel);
		print((void *)print, arg2, "(%4d,%4d,%4d,%4d)",
		      *(u16 *)(rec + 0x3b8), *(u16 *)(rec + 0x3ba),
		      *(u16 *)(rec + 0x3bc), *(u16 *)(rec + 0x3be));
		print((void *)print, arg2, "%4dx%4d", *(u16 *)(rec + 0x4a8),
		      *(u16 *)(rec + 0x4aa));
		print((void *)print, arg2, "(%4d,%4d,%4d,%4d)",
		      *(u16 *)(rec + 0x4b4), *(u16 *)(rec + 0x4b6),
		      *(u16 *)(rec + 0x4b8), *(u16 *)(rec + 0x4ba));
		print((void *)print, arg2, "%6d", *(u8 *)(rec + 0x331));
		print((void *)print, arg2, "%6d", *(u32 *)(rec + 0x3d0));
		print((void *)print, arg2, "%9x\n", *(u32 *)(rec + 0x334));
	}

	print((void *)print, arg2, "%7s%7s%11s%11s%10s%6s%11s%12s%5s%11s%10s\n",
	      "ChnId", "InCnt", "InTodoCnt", "DropInCnt", "InStride", "Atom",
	      "sclInMode", "sclOutMode", "HDR", "3DnrLevel", "SensorId");
	for (chn = 0; chn < 2; chn++) {
		rec = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
		if (rec[0x30c] != 1)
			continue;
		print((void *)print, arg2, "%7d", chn);
		print((void *)print, arg2, "%7llu", *(u64 *)(rec + 0x830));
		print((void *)print, arg2, "%11llu", *(u64 *)(rec + 0x838));
		print((void *)print, arg2, "%11llu", *(u64 *)(rec + 0x870));
		print((void *)print, arg2, "%10d", *(u32 *)(rec + 0x3a0));
		print((void *)print, arg2, "%6d", *(u32 *)(rec + 0x4a4));
		print((void *)print, arg2, "%11x", *(u32 *)(rec + 0x868));
		print((void *)print, arg2, "%12x", *(u32 *)(rec + 0x864));
		print((void *)print, arg2, "%5d", *(u32 *)(rec + 0x348));
		print((void *)print, arg2, "%11d", *(u32 *)(rec + 0x34c));
		print((void *)print, arg2, "%10d\n", *(u32 *)(rec + 0x328));
	}

	print((void *)print, arg2, "%7s%8s%8s%8s%14s%14s%14s%14s\n", "ChnId",
	      "GetTPo", "PoToKo", "KoToRe", "SwaitDonePre", "EwaitdonePre",
	      "SwaitDoneCur", "EwaitdoneCur");
	for (chn = 0; chn < 2; chn++) {
		rec = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
		if (rec[0x30c] != 1)
			continue;
		print((void *)print, arg2, "%7d", chn);
		print((void *)print, arg2, "%8llu", *(u64 *)(rec + 0x810));
		print((void *)print, arg2, "%8llu", *(u64 *)(rec + 0x818));
		print((void *)print, arg2, "%8llu", *(u64 *)(rec + 0x820));
		print((void *)print, arg2, "%14llu", *(u64 *)(rec + 0x7f0));
		print((void *)print, arg2, "%14llu", *(u64 *)(rec + 0x800));
		print((void *)print, arg2, "%14llu", *(u64 *)(rec + 0x7f8));
		print((void *)print, arg2, "%14llu\n", *(u64 *)(rec + 0x808));
	}

	print((void *)print, arg2,
	      "-------------------------- End dump CHN info -------------------------------\n");
	return 0;
}

/*
 * Unsigned difference of two 32-bit counters, arg2 - arg1. When arg2 is below
 * arg1 (the counter has wrapped), the binary adds 0x40000000 and subtracts 2,
 * which is the same as adding 0x3ffffffe. The compare is unsigned (carry
 * flag). Argument names are neutral because nothing names them.
 */
int _mi_vpe_time_diff(u32 arg1, u32 arg2)
{
	u32 diff;

	diff = arg2 - arg1;
	if (arg2 < arg1)
		diff += 0x3ffffffe;

	return (int)diff;
}

/*
 * task[0] is the VPE channel id and task[2] a sequence value. Returns 0 while
 * the channel's last ISR is recent, 3 when it has been silent for 0x65 or more
 * units and the task must be dropped, 1 when no port is in use, arg1 is not 0
 * or the sequence does not match, and 0xa0078001 for an invalid channel.
 * arg3 is not read by the binary.
 */
int _MI_SCL_CheckOutputTaskStatus(int arg1, u32 *pstOutputTask, u32 arg3)
{
	u32 diff;
	int off;

	if (pstOutputTask == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c",
		       "_MI_SCL_CheckOutputTaskStatus", 0x944,
		       "!pstOutputTask");
		BUG();
	}

	if (pstOutputTask[0] > 2) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_SCL_CheckOutputTaskStatus") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: VpeChn is invalid! VpeChn = %u.\n\033[0m",
						 "_MI_SCL_CheckOutputTaskStatus", 0x945,
						 pstOutputTask[0]);
		return (int)0xa0078001;
	}

	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b0) = 0x946;

	for (off = 0; off != 0x2e0; off += 0xb8) {
		if (((u8 *)((char *)mi_vpe_bss + 0x210))[pstOutputTask[0] * 0x870 + off + 0x20] != 1)
			continue;

		if (arg1 != 0 || pstOutputTask[2] != (*(int *)((char *)mi_vpe_bss + 0x14d4)))
			break;

		diff = (u32)_mi_vpe_time_diff(jiffies,
			*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + pstOutputTask[0] * 0x870 + 0x4c8));
		if (diff < 0x65)
			return 0;

		if (MI_DEVICE_GetDebugLevel() > 2 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_SCL_CheckOutputTaskStatus") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: MI_ISP non-cmdq mode NO ISR for more than 1 second!!!, force drop input task\n\033[0m",
						 "_MI_SCL_CheckOutputTaskStatus", 0x96d);
		return 3;
	}

	return 1;
}

/*
 * task[0] is the VPE channel id and task[2] a sequence value. Returns 0 while
 * the channel's last ISR is recent, 3 when it has been silent for 0x65 or more
 * units and the task must be dropped, 1 when no port is in use, arg1 is not 0
 * or the sequence does not match, and 0xa0078001 for an invalid channel.
 * arg3 is not read by the binary.
 */
int _MI_SCL_CheckInputTaskStatus(int arg1, u32 *pstInputTask, u32 arg3)
{
	u32 diff;
	int off;

	if (pstInputTask == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c",
		       "_MI_SCL_CheckInputTaskStatus", 0x907,
		       "!pstInputTask");
		BUG();
	}

	if (pstInputTask[0] > 2) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_SCL_CheckInputTaskStatus") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: VpeChn is invalid! VpeChn = %u.\n\033[0m",
						 "_MI_SCL_CheckInputTaskStatus", 0x908,
						 pstInputTask[0]);
		return (int)0xa0078001;
	}

	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b0) = 0x909;

	for (off = 0; off != 0x2e0; off += 0xb8) {
		if (((u8 *)((char *)mi_vpe_bss + 0x210))[pstInputTask[0] * 0x870 + off + 0x20] != 1)
			continue;

		if (arg1 != 0 || pstInputTask[2] != (*(int *)((char *)mi_vpe_bss + 0x14d4)))
			break;

		diff = (u32)_mi_vpe_time_diff(jiffies,
			*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + pstInputTask[0] * 0x870 + 0x4c8));
		if (diff < 0x65)
			return 0;

		if (MI_DEVICE_GetDebugLevel() > 2 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_SCL_CheckInputTaskStatus") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: MI_ISP non-cmdq mode NO ISR for more than 1 second!!!, force drop input task\n\033[0m",
						 "_MI_SCL_CheckInputTaskStatus", 0x930);
		return 3;
	}

	return 1;
}

/*
 * Returns 0 while the channel's last ISR is recent, 3 when the output task has
 * waited for 0x65 or more units and must be dropped, and 1 when the channel
 * does not match the expected state (or arg1 is not 0).
 */
int _MI_ISP_CheckOutputTaskStatus(int arg1, int *arg2)
{
	u32 diff;

	if (arg1 == 0) {
		if (arg2[2] == (*(int *)((char *)mi_vpe_bss + 0x14d4))) {
			diff = (u32)_mi_vpe_time_diff(jiffies,
				*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + *arg2 * 0x870 + 0x4c8));
			if (diff < 0x65)
				return 0;

			if (MI_DEVICE_GetDebugLevel() > 1 ||
			    MI_DEVICE_IsDebugFuncMatch("_MI_ISP_CheckOutputTaskStatus") ||
			    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c")) {
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: MI_ISP non-cmdq mode NO ISR for more than 1 second!!!, force drop output task\n\033[0m",
							 "_MI_ISP_CheckOutputTaskStatus", 0x399);
			}
			return 3;
		}
	}
	return 1;
}

/*
 * Returns 0 while the channel's last ISR is recent, 3 when the input task has
 * waited for 0x65 or more units and must be dropped, 1 when the task does not
 * match the expected state (or arg1 is not 0), and 0xa0078001 for a channel id
 * above 2. task[0] is the channel, task[1] a state word, task[3] a pointer to
 * a record whose word at +0x10 is checked.
 */
u32 _MI_ISP_CheckInputTaskStatus(int arg1, u32 *task)
{
	u32 diff;

	if (!task) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_ISP_CheckInputTaskStatus", 0x36d, "!pstInputTask");
		BUG();
	}
	if (task[0] > 2) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_ISP_CheckInputTaskStatus") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: VpeChn is invalid! VpeChn = %u.\n\033[0m",
						 "_MI_ISP_CheckInputTaskStatus", 0x36e, task[0]);
		return 0xa0078001;
	}
	if (task[1] == 1) {
		if (task[3] == 0)
			return 1;
		if (*(int *)(task[3] + 0x10) != 1)
			return 1;
		if (arg1 == 0 && task[2] == (*(int *)((char *)mi_vpe_bss + 0x14d4))) {
			diff = (u32)_mi_vpe_time_diff(jiffies,
				*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + task[0] * 0x870 + 0x4c8));
			if (diff < 0x65)
				return 0;

			if (MI_DEVICE_GetDebugLevel() > 1 ||
			    MI_DEVICE_IsDebugFuncMatch("_MI_ISP_CheckInputTaskStatus") ||
			    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: MI_ISP non-cmdq mode NO ISR for more than 1 second!!!, force drop input task\n\033[0m",
							 "_MI_ISP_CheckInputTaskStatus", 0x37d);
			return 3;
		}
	}
	return 1;
}

/*
 * Clip a port crop window { u16 x, y, w, h } to the size of its source.
 * The only caller (_MI_SCL_EnqueueInputTask) passes the channel record
 * (.bss+0x210 + chn * 0x870 + 0x18), the port record, the port id and the
 * crop. Port 2 takes its source size from the u16 pair at +0xd4/+0xd6; ports
 * 0 and 1 take the channel width/height at +0x304/+0x306, swapped unless the
 * word at +0x3b8 is 0 or 2 (presumably the rotation: 0 and 180 degrees keep
 * the orientation). Any other port id leaves the size at 0. Always returns 0.
 *
 * Uncertain: what the size at +0xd4 is and what +0x3b8 holds; neither is
 * named by a string. port_res is passed by the caller but not read.
 *
 * Vendor bugs, fixed: the height was clipped against the source width instead
 * of its height, and a window that starts outside the source got a size that
 * wrapped around. It is 0 now, which the caller takes as no crop.
 */
int _MI_VPE_CheckPortCropInfo(u8 *chn_res, void *port_res, u32 port, u16 *crop)
{
	u16 size[2];	/* width, height */

	memset(size, 0, sizeof(size));
	if (port == 2) {
		size[0] = *(u16 *)(chn_res + 0xd4);
		size[1] = *(u16 *)(chn_res + 0xd6);
	} else if (port <= 1) {
		if ((*(u32 *)(chn_res + 0x3b8) & ~2u) == 0) {
			size[0] = *(u16 *)(chn_res + 0x304);
			size[1] = *(u16 *)(chn_res + 0x306);
		} else {
			size[0] = *(u16 *)(chn_res + 0x306);
			size[1] = *(u16 *)(chn_res + 0x304);
		}
	}

	if (crop[0] + crop[2] > size[0])
		crop[2] = crop[0] < size[0] ? size[0] - crop[0] : 0;
	if (crop[1] + crop[3] > size[1])
		crop[3] = crop[1] < size[1] ? size[1] - crop[1] : 0;
	return 0;
}

/*
 * Returns true unless the value is 11 or 12. The comparison is unsigned, so
 * values below 11 also return true. The name says YUV422, but the test is the
 * inverse of a 11..12 range check. Nothing calls it, so it was left alone.
 */
bool _MI_VPE_IsYuv422(int format)
{
	return 1 < (u32)format - 0xbU;
}

/*
 * Fill the handshake config (cfg) of an SCL process from a buffer description
 * (buf). Names of the fields are not known; the offsets are kept.
 *
 * buf: +4 (u32, pixel format; 0xb and 0xc take the two-plane path), +0x1a
 * (u16, width), +0x28 (u64, base address), +0x30 (u64, second plane address),
 * +0x40 (u32, stride), +0x50 (u16, height).
 *
 * The products stride * width and stride * height are u32 and are widened
 * afterwards, as in the binary.
 */
void _MI_VPE_SCL_SetProcessHandShakeCfg(u8 *cfg, u8 *buf, u16 arg3)
{
	u16 width = *(u16 *)(buf + 0x1a);
	u16 height = *(u16 *)(buf + 0x50);
	u32 stride = *(u32 *)(buf + 0x40);
	u64 base = *(u64 *)(buf + 0x28);
	u64 second;
	bool two_plane = *(u32 *)(buf + 4) - 0xb < 2;

	*(u16 *)(cfg + 0x62) = arg3;
	*(u16 *)(cfg + 0x60) = width;
	*(u16 *)(cfg + 0x64) = height;
	*(u64 *)(cfg + 0x48) = base;
	*(u64 *)(cfg + 0x30) = base - 1 + (u32)(stride * width);

	if (two_plane)
		second = *(u64 *)(buf + 0x30);
	else
		second = base + (u32)(stride * height);
	*(u64 *)(cfg + 0x50) = second;

	if (two_plane)
		*(u64 *)(cfg + 0x38) = second + ((u32)(stride * width) >> 1) - 1;
	else
		*(u64 *)(cfg + 0x38) = base + (u32)(stride * width);
}

/*
 * Queue one input frame to the SCL stage of a VPE channel.
 *
 * cmdq is the MHAL command queue object; its function at +0x3c is called
 * once, the first time a channel is processed. pstInputTask is { VpeChn,
 * valid input port count, a word set here, input buffer info }; out_task has
 * the chn id in word 0, a word set here in word 2 and the four output port
 * buffer infos ("pstOutputPortBufInfo" in the BUG string) in words 4..7.
 * Buffer info fields used: +0x8 u64 sideband message, +0x10 buffer type,
 * +0x18 frame index, +0x24 pixel format, +0x34 a buffer mode (0 means a
 * ring buffer filled through the EMI path), u16 +0x38/+0x3a width/height,
 * u64 +0x48/+0x50/+0x58 plane addresses, +0x60..+0x68 strides, +0x6c size,
 * u16 +0x72 an alternative height.
 *
 * The binary inlines _MI_VPE_CheckRotationChanged, _MI_VPE_SetInputCfg,
 * _MI_VPE_ProcessTaskSideBandMsg, _MI_VPE_SCL_CheckCropChanged and
 * _MI_VPE_SclAttrConfig; their names survive only in the log and BUG
 * strings, and the sections below are marked with them.
 *
 * Returns 0 when the task was queued, 3 when it is dropped (bad input, no
 * output buffer) or when this was the first task of the channel, and
 * 0xa0078001 for a bad channel.
 *
 * Uncertain: the meaning of most record fields (only offsets are kept), the
 * real prototypes of the MHAL, mi_rgn and MI_SYSCFG calls (none is declared
 * by a finished file of this module except MHalVpeSclPreCropConfig).
 * mi_sys_UnVmap is called as the other files of the module call it; the
 * binary leaves whatever r1/r2 hold.
 *
 * Kept as found:
 * - the width clip of the input crop does not set the "clipped" flag, only
 *   the height clip does;
 * - the sideband check tests h + x == 0 where h == 0 is probably meant;
 * - _MI_SCL_BarrierInputTask() only counts tasks of ports 0..3, not of the
 *   handshake slot 5 that rotation uses.
 *
 * Vendor bugs, fixed:
 * - when MI_SYSCFG_GetMmapInfo finds no EMI region the error was logged but
 *   the info pointer (NULL) was still dereferenced for the second plane;
 * - the zoom sizes were tested with a bitwise AND, so a zoom was dropped when
 *   they had no bit in common, for example the full width and half the height;
 * - a failed mi_sys_Vmap() was not noticed in the debug buffer clearing.
 */
u32 _MI_SCL_EnqueueInputTask(void *cmdq, u32 *pstInputTask, u32 *out_task)
{
	static const char fn[] = "_MI_SCL_EnqueueInputTask";
	static const char fn_rot[] = "_MI_VPE_CheckRotationChanged";
	static const char fn_in[] = "_MI_VPE_SetInputCfg";
	static const char fn_sb[] = "_MI_VPE_ProcessTaskSideBandMsg";
	static const char fn_attr[] = "_MI_VPE_SclAttrConfig";
	u64 rgn_info_w[9] __aligned(8);
	u8 *const rgn_info = (u8 *)rgn_info_w;
	u32 in_cfg_w[3];
	u8 *const in_cfg = (u8 *)in_cfg_w;
	u16 crop_cfg_w[5] __aligned(4);
	u8 *const crop_cfg = (u8 *)crop_cfg_w;
	u32 mf_cfg_w[2];
	u8 *const mf_cfg = (u8 *)mf_cfg_w;
	u32 dma_cfg_w[4];
	u8 *const dma_cfg = (u8 *)dma_cfg_w;
	u32 size_cfg_w[2];
	u8 *const size_cfg = (u8 *)size_cfg_w;
	u32 pc_cfg_w[4];
	u8 *const pc_cfg = (u8 *)pc_cfg_w;
	u32 crop[2];
	u32 rot_cfg;
	struct timespec64 ts;
	s64 now;
	u64 sideband, sb_new;
	u8 *rec, *rec2, *out_rec, *port, *port2, *hs, *hs_i, *buf, *sb_buf;
	u8 *in_buf, *rgn_port, *va;
	void *emi;
	u32 chn, i, k, seq, mode;
	u32 x, y, w, h, fmt, bufw, bufh;
	u32 cw, ch, stride, size, tail, off;
	u32 in_stride0, in_stride1, off_x, off_y, width, height, attr_port;
	u16 cx, cy, frame_idx;
	u8 hs_port, mirror, flip;
	int sb_port;
	bool found, any_output, rot_changed, sb_changed, clipped, crop_changed;

	memset(rgn_info, 0, sizeof(rgn_info_w));
	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b0) = 0x73e;
	if (pstInputTask == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_SCL_EnqueueInputTask", 0x73f, "!pstInputTask");
		BUG();
	}

	chn = pstInputTask[0];
	if (chn > 2) {
		if (SCL_ENQ_LOG_ON(0, fn))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: VpeChn is invalid! VpeChn = %u.\n\033[0m",
						 fn, 0x740, pstInputTask[0]);
		return 0xa0078001;
	}

	in_buf = (u8 *)pstInputTask[3];
	if (pstInputTask[1] != 1 || in_buf == NULL ||
	    *(u32 *)(in_buf + 0x10) != 1 || out_task == NULL)
		return 3;

	rec = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
	rec[0x4fc] = 0;
	rec[0x4fd] = 0;
	(*(u64 *)(rec + 0x830))++;

	/* Count the tasks per port; a port without an output buffer is a drop. */
	any_output = false;
	for (i = 0; i < 4; i++) {
		port = rec + i * 0xb8;
		if (out_task[4 + i] != 0) {
			*(u32 *)(rec + 0x3a0) = 0;
			any_output = true;
			(*(u64 *)(port + 0x58))++;
		} else if (port[0x20] == 1) {
			(*(u64 *)(port + 0x60))++;
		}
	}
	if (!any_output) {
		(*(u64 *)(rec + 0x870))++;
		return 3;
	}

	/* _MI_VPE_CheckRotationChanged */
	rec2 = ((u8 *)((char *)mi_vpe_bss + 0x210)) + pstInputTask[0] * 0x870;
	if (*(u32 *)(rec2 + 0x3d0) != *(u32 *)(rec2 + 0x3c8)) {
		*(u32 *)(rec2 + 0x3d0) = *(u32 *)(rec2 + 0x3c8);
		if (SCL_ENQ_LOG_ON(4, fn_rot))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: eRealRotationType: %d, eRotationType: %d.\n\033[0m",
						 fn_rot, 0x446,
						 *(u32 *)(rec2 + 0x3d0),
						 *(u32 *)(rec2 + 0x3c8));
		rot_changed = true;
	} else {
		rot_changed = false;
	}

	/* _MI_VPE_SetInputCfg */
	if (memcmp(rec + 0x428, rec + 0x44c, 0x24) != 0 || rot_changed) {
		for (k = 0; k < 9; k++)
			((u32 *)(rec + 0x44c))[k] = ((u32 *)(rec + 0x428))[k];

		memset(&rot_cfg, 0, sizeof(rot_cfg));
		rot_cfg = *(u32 *)(rec + 0x3c8);
		if (SCL_ENQ_LOG_ON(2, fn_in))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: MHalVpeIspRotationConfig rotate:%d\n\033[0m",
						 fn_in, 0x696, rot_cfg);
		MHalVpeIspRotationConfig(*(u32 *)(rec + 0x310), &rot_cfg);

		if (SCL_ENQ_LOG_ON(2, fn_in))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: MHalVpeIspInputConfig  res:%u * %u, ePixFmt:%d\n\033[0m",
						 fn_in, 0x699,
						 *(u32 *)(rec + 0x45c),
						 *(u32 *)(rec + 0x460),
						 *(u32 *)(rec + 0x450));
		if (SCL_ENQ_LOG_ON(2, fn_in))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: MHalVpeIspInputConfig: eInput: %d, eHDRMode: %d, u323DNRLevel: %u\n\033[0m",
						 fn_in, 0x69a,
						 *(u32 *)(rec + 0x464),
						 *(u32 *)(rec + 0x468),
						 *(u32 *)(rec + 0x46c));

		if (MHalVpeIspInputConfig(*(u32 *)(rec + 0x310), rec + 0x44c) == 1) {
			if (SCL_ENQ_LOG_ON(3, fn_in))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n(%s %d)exec function pass\n\033[0m",
							 fn_in, 0x69b, fn_in, 0x69b);
		} else if (SCL_ENQ_LOG_ON(0, fn_in)) {
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
						 fn_in, 0x69b, fn_in, 0x69b);
		}
		rec[0x470] = 1;
	}

	/* Timestamps in microseconds; only the low 32 bits of tv_sec are used. */
	getrawmonotonic64(&ts);
	now = (s64)1000000 * (s32)ts.tv_sec + (s32)ts.tv_nsec / 1000;
	*(s64 *)(rec + 0x7d8) = now;
	*(s64 *)(rec + 0x810) = now - *(s64 *)(rec + 0x7d0);
	getrawmonotonic64(&ts);
	*(s64 *)(rec + 0x7d0) = (s64)1000000 * (s32)ts.tv_sec +
				(s32)ts.tv_nsec / 1000;
	(*(u64 *)(rec + 0x838))++;

	seq = *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12c4);
	*(u32 *)(rec + 0x4c0) = seq;
	out_task[2] = seq;
	pstInputTask[2] = *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12c4);
	*(u32 *)(rec + 0x4c8) = jiffies;

	/* A rotation change also sets the channel mirror/flip. */
	if ((*(u32 *)(rec + 0x334) & 0x1e) && rot_changed && (*(u8 *)((char *)mi_vpe_bss + 0x2370))) {
		switch (*(u32 *)(rec + 0x3d0)) {
		case 0:
			rec[0x7a8] = 0;
			rec[0x7a9] = 0;
			break;
		case 1:
			rec[0x7a8] = 1;
			rec[0x7a9] = 0;
			break;
		case 2:
			rec[0x7a8] = 1;
			rec[0x7a9] = 1;
			break;
		case 3:
			rec[0x7a8] = 0;
			rec[0x7a9] = 1;
			break;
		}
	}

	/*
	 * _MI_VPE_ProcessTaskSideBandMsg. The sideband word is taken from the
	 * only enabled port with an output buffer; with two such ports it is 0.
	 * Bits 0-12 x, 13-24 y, 25-37 width, 38-49 height, 50-57 pixel format,
	 * 61-63 the message type.
	 */
	out_rec = ((u8 *)((char *)mi_vpe_bss + 0x210)) + out_task[0] * 0x870;
	sideband = 0;
	sb_buf = NULL;
	sb_port = -1;
	found = false;
	for (i = 0; i < 4; i++) {
		if (out_rec[i * 0xb8 + 0x20] != 1 || out_task[4 + i] == 0)
			continue;
		if (found) {
			if (SCL_ENQ_LOG_ON(4, fn_sb))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch: %d port %d SideBandMsg: 0x%llx.\n\033[0m",
							 fn_sb, 0x465, i, i, 0ULL);
			sideband = 0;
			break;
		}
		sideband = *(u64 *)((u8 *)out_task[4 + i] + 0x8);
		if (SCL_ENQ_LOG_ON(4, fn_sb))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch: %d port %d SideBandMsg: 0x%llx.\n\033[0m",
						 fn_sb, 0x46b, i, i, sideband);
		sb_buf = (u8 *)out_task[4 + i];
		found = true;
		sb_port = i;
	}

	sb_changed = false;
	switch (sideband >> 61) {
	case 0:
		/* No message: every buffer takes its port's pixel format. */
		for (i = 0; i < 4; i++) {
			buf = (u8 *)out_task[4 + i];
			port = out_rec + i * 0xb8;
			if (buf == NULL)
				continue;
			if (*(u32 *)(port + 0x2c) != *(u32 *)(buf + 0x24))
				*(u32 *)(buf + 0x24) = *(u32 *)(port + 0x2c);
			if (*(u64 *)(port + 0xc0) != sideband) {
				*(u64 *)(port + 0xc0) = sideband;
				if (SCL_ENQ_LOG_ON(4, fn_sb))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: SideBand Changed CustomerAllocator: PixelFormat %d SideBand Pixel: %d { %d, %d, %d, %d }.\n\033[0m",
								 fn_sb, 0x4bd,
								 *(u32 *)(buf + 0x24), 0,
								 *(u32 *)(out_rec + 0x494),
								 *(u32 *)(out_rec + 0x498),
								 *(u32 *)(out_rec + 0x49c),
								 *(u32 *)(out_rec + 0x4a0));
				sb_changed = true;
			} else if (SCL_ENQ_LOG_ON(4, fn_sb)) {
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: CustomerAllocator: PixelFormat %d SideBand Pixel: %d.\n\033[0m",
							 fn_sb, 0x4c1,
							 *(u32 *)(buf + 0x24), 0);
			}
		}
		*(u32 *)(out_rec + 0x4a0) = 0;
		*(u32 *)(out_rec + 0x49c) = 0;
		break;

	case 1:
		/* Crop and pixel format message. */
		x = sideband & 0x1fff;
		y = (sideband >> 13) & 0xfff;
		w = (sideband >> 25) & 0x1fff;
		h = (sideband >> 38) & 0xfff;
		fmt = (sideband >> 50) & 0xff;
		*(u32 *)(out_rec + 0x494) = x;
		*(u32 *)(out_rec + 0x498) = y;
		*(u32 *)(out_rec + 0x4a0) = h;
		*(u32 *)(out_rec + 0x49c) = w;
		bufw = *(u16 *)(sb_buf + 0x38);
		bufh = *(u16 *)(sb_buf + 0x3a);

		if (w + x > bufw || h + y > bufh || w == 0 || h + x == 0 ||
		    (fmt == 0 ? *(u32 *)(sb_buf + 0x24) != 0 : fmt != 12)) {
			if (SCL_ENQ_LOG_ON(0, fn_sb))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid vpe sideband Msg{crop:x%u.y%u.w%u.h%u,fmt:%u} from chn%u port%d, output buf{size:w%u.h%u, fmt:%u}\n\033[0m",
							 fn_sb, 0x48b,
							 *(u32 *)(out_rec + 0x494),
							 *(u32 *)(out_rec + 0x498),
							 *(u32 *)(out_rec + 0x49c),
							 *(u32 *)(out_rec + 0x4a0),
							 fmt, out_task[0], sb_port,
							 *(u16 *)(sb_buf + 0x38),
							 *(u16 *)(sb_buf + 0x3a),
							 *(u32 *)(sb_buf + 0x24));
			*(u32 *)(out_rec + 0x4a0) = 0;
			*(u32 *)(out_rec + 0x49c) = 0;
			break;
		}

		if (*(u32 *)(sb_buf + 0x10) != 1 || bufw == 0 || bufh == 0) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
			       "_MI_VPE_ProcessTaskSideBandMsg", 0x492,
			       "pstOutputPortBufInfo->eBufType !=E_MI_SYS_BUFDATA_FRAME || pstOutputPortBufInfo->stFrameData.u16Width==0 || pstOutputPortBufInfo->stFrameData.u16Height == 0");
			BUG();
		}

		/* The crop as ratios of the buffer size, in 1/0x80000. */
		*(u32 *)(out_rec + 0x494) = (x << 19) / bufw;
		*(u32 *)(out_rec + 0x498) = (y << 19) / *(u16 *)(sb_buf + 0x3a);
		*(u32 *)(out_rec + 0x49c) = (w << 19) / *(u16 *)(sb_buf + 0x38);
		*(u32 *)(out_rec + 0x4a0) = (h << 19) / *(u16 *)(sb_buf + 0x3a);
		if (SCL_ENQ_LOG_ON(4, fn_sb))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: CustomerAllocator: %d SideBand: %d.\n\033[0m",
						 fn_sb, 0x49b,
						 *(u32 *)(sb_buf + 0x24), fmt);

		sb_new = *(u64 *)(sb_buf + 0x8) | (1ULL << 60);
		*(u32 *)(sb_buf + 0x24) = fmt;
		*(u64 *)(sb_buf + 0x8) = sb_new;
		port = out_rec + sb_port * 0xb8;
		if (*(u64 *)(port + 0xc0) != sb_new) {
			*(u64 *)(port + 0xc0) = sb_new;
			if (SCL_ENQ_LOG_ON(4, fn_sb))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: SideBand Changed CustomerAllocator: PixelFormat %d SideBand Pixel: %d { %d, %d, %d, %d }.\n\033[0m",
							 fn_sb, 0x4a5,
							 *(u32 *)(sb_buf + 0x24), fmt,
							 *(u32 *)(out_rec + 0x494),
							 *(u32 *)(out_rec + 0x498),
							 *(u32 *)(out_rec + 0x49c),
							 *(u32 *)(out_rec + 0x4a0));
			sb_changed = true;
		} else if (SCL_ENQ_LOG_ON(4, fn_sb)) {
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: CustomerAllocator: PixelFormat %d SideBand Pixel: %d.\n\033[0m",
						 fn_sb, 0x4a9,
						 *(u32 *)(sb_buf + 0x24), fmt);
		}
		break;

	default:
		*(u32 *)(out_rec + 0x4a0) = 0;
		*(u32 *)(out_rec + 0x49c) = 0;
		break;
	}

	/* SCL input size; width and height swap for 90 and 270 degrees. */
	if (_MI_VPE_SCL_CheckInputChanged((int *)pstInputTask) == 1 ||
	    rot_changed || sb_changed) {
		memset(in_cfg, 0, sizeof(in_cfg_w));
		if ((*(u32 *)(rec + 0x3d0) & ~2u) == 1) {
			*(u16 *)(in_cfg + 0xa) = *(u16 *)(rec + 0x4f8);
			*(u16 *)(in_cfg + 0x8) = *(u16 *)(rec + 0x4fa);
		} else {
			*(u16 *)(in_cfg + 0xa) = *(u16 *)(rec + 0x4fa);
			*(u16 *)(in_cfg + 0x8) = *(u16 *)(rec + 0x4f8);
		}
		*(u32 *)(in_cfg + 0x4) = *(u32 *)(rec + 0x4f4);
		*(u32 *)(in_cfg + 0x0) = *(u32 *)(rec + 0x4f0);
		if (SCL_ENQ_LOG_ON(2, fn))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: MHalVpeSclInputConfig: %d x %d.\n\033[0m",
						 fn, 0x7c9,
						 *(u16 *)(in_cfg + 0x8),
						 *(u16 *)(in_cfg + 0xa));
		if (MHalVpeSclInputConfig(*(u32 *)(rec + 0x318), in_cfg) == 1) {
			if (SCL_ENQ_LOG_ON(4, fn))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: (%s %d)exec function pass\n\033[0m",
							 fn, 0x7cc, fn, 0x7cc);
		} else if (SCL_ENQ_LOG_ON(0, fn)) {
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
						 fn, 0x7cc, fn, 0x7cc);
		}
	}

	/* _MI_VPE_SCL_CheckCropChanged */
	rec2 = ((u8 *)((char *)mi_vpe_bss + 0x210)) + pstInputTask[0] * 0x870;
	cx = *(u16 *)(rec2 + 0x3b0);
	cw = *(u16 *)(rec2 + 0x3b4);
	if (cx + cw > *(u16 *)(rec2 + 0x4f8)) {
		cx = 0;
		cw = *(u16 *)(rec2 + 0x4f8);
	}
	cy = *(u16 *)(rec2 + 0x3b2);
	ch = *(u16 *)(rec2 + 0x3b6);
	if (cy + ch > *(u16 *)(rec2 + 0x4fa)) {
		cy = 0;
		ch = *(u16 *)(rec2 + 0x4fa);
		clipped = true;
	} else {
		clipped = false;
	}

	if (*(u32 *)(rec2 + 0x4a0) && *(u32 *)(rec2 + 0x49c)) {
		if (*(u32 *)(rec2 + 0x494) + *(u32 *)(rec2 + 0x49c) > 0x80000) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
			       "_MI_VPE_SCL_CheckCropChanged", 0x4f3,
			       "pstChnRes->x_zoom_in_ratio+pstChnRes->w_zoom_in_ratio > VPE_ZOOM_RATION_DEN");
			BUG();
		}
		if (*(u32 *)(rec2 + 0x498) + *(u32 *)(rec2 + 0x4a0) > 0x80000) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
			       "_MI_VPE_SCL_CheckCropChanged", 0x4f4,
			       "pstChnRes->y_zoom_in_ratio+pstChnRes->h_zoom_in_ratio > VPE_ZOOM_RATION_DEN");
			BUG();
		}
		cx = cx + ((*(u32 *)(rec2 + 0x494) * cw) >> 19);
		cy = cy + ((*(u32 *)(rec2 + 0x498) * ch) >> 19);
		cw = (*(u32 *)(rec2 + 0x49c) * cw) >> 19;
		ch = (*(u32 *)(rec2 + 0x4a0) * ch) >> 19;
	}

	crop_changed = *(u16 *)(rec2 + 0x3c0) != cx ||
		       *(u16 *)(rec2 + 0x3c4) != cw ||
		       *(u16 *)(rec2 + 0x3c2) != cy ||
		       *(u16 *)(rec2 + 0x3c6) != ch;
	if (crop_changed) {
		*(u16 *)(rec2 + 0x3c0) = cx;
		*(u16 *)(rec2 + 0x3c4) = cw;
		*(u16 *)(rec2 + 0x3c2) = cy;
		*(u16 *)(rec2 + 0x3c6) = ch;
	}
	if (crop_changed || clipped || rot_changed) {
		/* { u8 enable; u16 x, y, width, height at +2.. }, even values. */
		memset(crop_cfg, 0, sizeof(crop_cfg_w));
		crop_cfg[0] = 1;
		*(u16 *)(crop_cfg + 2) = *(u16 *)(rec + 0x3c0) & ~1;
		*(u16 *)(crop_cfg + 4) = *(u16 *)(rec + 0x3c2) & ~1;
		*(u16 *)(crop_cfg + 6) = *(u16 *)(rec + 0x3c4) & ~1;
		*(u16 *)(crop_cfg + 8) = *(u16 *)(rec + 0x3c6) & ~1;
		*(u16 *)(rec + 0x4b4) = *(u16 *)(crop_cfg + 2);
		*(u16 *)(rec + 0x4b6) = *(u16 *)(crop_cfg + 4);
		*(u16 *)(rec + 0x4b8) = *(u16 *)(crop_cfg + 6);
		*(u16 *)(rec + 0x4ba) = *(u16 *)(crop_cfg + 8);
		if (SCL_ENQ_LOG_ON(4, fn))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: MHalVpeSclCropConfig: %d x %d.\n\033[0m",
						 fn, 0x7d9,
						 *(u16 *)(crop_cfg + 6),
						 *(u16 *)(crop_cfg + 8));
		if (*(u16 *)(crop_cfg + 6) != 0 && *(u16 *)(crop_cfg + 8) != 0)
			MHalVpeSclCropConfig(*(u32 *)(rec + 0x318), crop_cfg);
	}

	/* Per output port: mirror/flip, port attributes and the handshake. */
	for (i = 0; i < 4; i++) {
		port = rec + i * 0xb8;
		hs_i = rec + i * 0x70;
		rgn_port = rgn_info + i * 0x10;
		hs_port = i;
		buf = (u8 *)out_task[4 + i];

		if (port[0x20] != 1 || buf == NULL) {
			hs_i[0x568] = 0;
			rgn_port[8] = 0;
			goto next_port;
		}

		if (SCL_ENQ_LOG_ON(4, fn))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch: %d Port: %d eRealOutputPixelFormat: %d out buffer PixelFormat: %d.\n\033[0m",
						 fn, 0x7ed, out_task[0], i,
						 *(u32 *)(port + 0x9c),
						 *(u32 *)(buf + 0x24));

		off_x = *(u16 *)(port + 0xd0);
		off_y = *(u16 *)(port + 0xd2);
		in_stride0 = *(u32 *)((u8 *)pstInputTask[3] + 0x60);
		in_stride1 = *(u32 *)((u8 *)pstInputTask[3] + 0x64);

		rec2 = ((u8 *)((char *)mi_vpe_bss + 0x210)) + pstInputTask[0] * 0x870;
		port2 = rec2 + i * 0xb8;
		mirror = rec2[0x7a8] != port2[0x38];
		flip = rec2[0x7a9] != port2[0x39];
		if (port2[0xc8] != mirror || port2[0xc9] != flip) {
			port2[0xc8] = mirror;
			port2[0xc9] = flip;
			/* { u32 port; u8 mirror; u8 flip; } */
			memset(mf_cfg, 0, sizeof(mf_cfg_w));
			*(u32 *)(mf_cfg + 0) =
				(*(u32 *)(rec + 0x334) | 10) == 10 ? 5 : i;
			mf_cfg[4] = port[0xc8];
			mf_cfg[5] = port[0xc9];
			if (SCL_ENQ_LOG_ON(2, fn))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]:  MHalVpeSclPortMirrorFlipConfig enOutPort:%d, bMirror:%d, bFlip:%d\n\033[0m",
							 fn, 0x802,
							 *(u32 *)(mf_cfg + 0),
							 mf_cfg[4], mf_cfg[5]);
			if (MHalVpeSclPortMirrorFlipConfig(*(u32 *)(rec + 0x318),
							   mf_cfg) == 1) {
				if (SCL_ENQ_LOG_ON(4, fn))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: (%s %d)exec function pass\n\033[0m",
								 fn, 0x803, fn, 0x803);
			} else if (SCL_ENQ_LOG_ON(0, fn)) {
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
							 fn, 0x803, fn, 0x803);
			}
		}

		/* _MI_VPE_SclAttrConfig */
		mode = *(u32 *)(rec + 0x334);
		if (mode & 0x1f) {
			attr_port = (rec[0x331] == 1 && (mode & 10)) ? 5 : i;
			height = *(u16 *)(port + 0xd6);
			if (*(u32 *)(buf + 0x34) == 1)
				height = *(u16 *)(buf + 0x72);
			width = *(u16 *)(port + 0xd4);

			if (*(u32 *)(port + 0x9c) != *(u32 *)(buf + 0x24) ||
			    *(u32 *)(port + 0xbc) != *(u32 *)(buf + 0x34)) {
				/* { u32 port; u32 format; u32 compress; u32 +0xc; } */
				memset(dma_cfg, 0, sizeof(dma_cfg_w));
				*(u32 *)(dma_cfg + 0x0) = attr_port;
				*(u32 *)(dma_cfg + 0x8) = *(u32 *)(port + 0x40);
				*(u32 *)(dma_cfg + 0x4) = *(u32 *)(buf + 0x24);
				if (*(u32 *)(buf + 0x34) == 0) {
					if (*(u32 *)(buf + 0x24) == 11)
						*(u32 *)(dma_cfg + 0xc) =
							width <= 0x740 ? 3 : 4;
					else
						*(u32 *)(dma_cfg + 0xc) = 3;
				} else if (*(u32 *)(buf + 0x34) == 1) {
					*(u32 *)(dma_cfg + 0xc) = 2;
				} else {
					*(u32 *)(dma_cfg + 0xc) = 0;
				}
				if (SCL_ENQ_LOG_ON(2, fn_attr))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: show  MHalVpeSclDmaPortConfig: enPort: %d, enCompress: %d, enFormat: %d\n\033[0m",
								 fn_attr, 0x5ca,
								 *(u32 *)(dma_cfg + 0x0),
								 *(u32 *)(dma_cfg + 0x8),
								 *(u32 *)(dma_cfg + 0x4));
				if (MHalVpeSclDmaPortConfig(*(u32 *)(rec + 0x318),
							    dma_cfg) == 1) {
					*(u32 *)(port + 0x9c) = *(u32 *)(dma_cfg + 0x4);
					*(u32 *)(port + 0xbc) = *(u32 *)(buf + 0x34);
				} else if (SCL_ENQ_LOG_ON(0, fn_attr)) {
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Ch: %d port %d set SclDmaPortConfig fail.\n\033[0m",
								 fn_attr, 0x5d2,
								 *(u32 *)(rec + 0x400), i);
				}
			}

			if (width != *(u16 *)(port + 0xa0) ||
			    height != *(u16 *)(port + 0xa2)) {
				*(u16 *)(port + 0xa0) = width;
				*(u16 *)(port + 0xa2) = height;
				/* { u32 port; u16 width; u16 height; } */
				memset(size_cfg, 0, sizeof(size_cfg_w));
				*(u32 *)(size_cfg + 0) = attr_port;
				*(u16 *)(size_cfg + 4) = *(u16 *)(port + 0xa0);
				*(u16 *)(size_cfg + 6) = *(u16 *)(port + 0xa2);
				if (SCL_ENQ_LOG_ON(2, fn_attr))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: show  MHalVpeSclPortSizeConfig: enOutPort: %d, u16Width: %u, u16Height: %d\n\033[0m",
								 fn_attr, 0x5e5,
								 *(u32 *)(size_cfg + 0),
								 *(u16 *)(size_cfg + 4),
								 *(u16 *)(size_cfg + 6));
				if (MHalVpeSclPortSizeConfig(*(u32 *)(rec + 0x318),
							     size_cfg) == 1) {
					if (SCL_ENQ_LOG_ON(4, fn_attr))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: (%s %d)exec function pass\n\033[0m",
									 fn_attr, 0x5e6, fn_attr, 0x5e6);
				} else if (SCL_ENQ_LOG_ON(0, fn_attr)) {
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
								 fn_attr, 0x5e6, fn_attr, 0x5e6);
				}
			}

			if (port[0x98] != 0 &&
			    (*(u32 *)(port + 0xa4) != *(u32 *)(port + 0xb4) ||
			     *(u32 *)(port + 0xa8) != *(u32 *)(port + 0xb8))) {
				/* { u32 port; u8 enable; u16 x, y, width, height at +6.. } */
				memset(pc_cfg, 0, sizeof(pc_cfg_w));
				crop[0] = *(u32 *)(port + 0xa4);
				crop[1] = *(u32 *)(port + 0xa8);
				_MI_VPE_CheckPortCropInfo(rec + 0x18, buf + 0x20,
							  hs_port, (u16 *)crop);
				if (((u16 *)crop)[0] != *(u16 *)(port + 0xb4) ||
				    ((u16 *)crop)[1] != *(u16 *)(port + 0xb6) ||
				    ((u16 *)crop)[2] != *(u16 *)(port + 0xb8) ||
				    ((u16 *)crop)[3] != *(u16 *)(port + 0xba)) {
					*(u32 *)(port + 0xb4) = crop[0];
					*(u32 *)(port + 0xb8) = crop[1];
					*(u32 *)(pc_cfg + 0) = i;
					if (*(u16 *)(port + 0xb8) == 0 ||
					    *(u16 *)(port + 0xba) == 0) {
						pc_cfg[4] = 0;
						*(u16 *)(pc_cfg + 0xa) = *(u16 *)(port + 0xa0);
						*(u16 *)(pc_cfg + 0xc) = *(u16 *)(port + 0xa2);
					} else {
						pc_cfg[4] = 1;
						*(u16 *)(pc_cfg + 0x6) = *(u16 *)(port + 0xb4);
						*(u16 *)(pc_cfg + 0x8) = *(u16 *)(port + 0xb6);
						*(u16 *)(pc_cfg + 0xa) = *(u16 *)(port + 0xb8);
						*(u16 *)(pc_cfg + 0xc) = *(u16 *)(port + 0xba);
					}
					if (MHalVpeSclPreCropConfig(*(void **)(rec + 0x318),
								    pc_cfg) == 1) {
						if (SCL_ENQ_LOG_ON(4, fn_attr))
							MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: (%s %d)exec function pass\n\033[0m",
										 fn_attr, 0x60f, fn_attr, 0x60f);
					} else if (SCL_ENQ_LOG_ON(0, fn_attr)) {
						MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
									 fn_attr, 0x60f, fn_attr, 0x60f);
					}
					if (SCL_ENQ_LOG_ON(2, fn_attr))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: MHalVpeSclPreCropConfig 2 port%d realcrop enable %d (%d,%d,%d,%d)\n\033[0m",
									 fn_attr, 0x612, i,
									 pc_cfg[4],
									 *(u16 *)(pc_cfg + 0x6),
									 *(u16 *)(pc_cfg + 0x8),
									 *(u16 *)(pc_cfg + 0xa),
									 *(u16 *)(pc_cfg + 0xc));
				}
			}
		}

		/* Region overlay description: chn, then per port enable/size. */
		*(u32 *)(rgn_info + 0) = out_task[0];
		rgn_port[8] = 1;
		*(u32 *)(rgn_port + 0xc) = *(u16 *)(port + 0xa0);
		*(u32 *)(rgn_port + 0x10) = *(u16 *)(port + 0xa2);
		rec[0x4fd] = 1;

		frame_idx = (*(u32 *)(buf + 0x18) & 3) + 1;
		if (*(u32 *)(buf + 0x34) == 0) {
			emi = NULL;
			stride = *(u16 *)(buf + 0x38);
			if (*(u32 *)(buf + 0x24) - 11 > 1)
				stride <<= 1;
			*(u32 *)(hs_i + 0x518) = stride;
			stride = *(u16 *)(buf + 0x38);
			if (*(u32 *)(buf + 0x24) - 11 > 1)
				stride <<= 1;
			*(u32 *)(hs_i + 0x51c) = stride;
			*(u32 *)(hs_i + 0x520) = 0;
			*(u32 *)(hs_i + 0x510) = 0;
			*(u16 *)(hs_i + 0x562) = frame_idx;
			*(u32 *)(hs_i + 0x514) = 0;
			hs_i[0x568] = 1;
			if (*(u32 *)(buf + 0x24) == 11 && *(u16 *)(buf + 0x38) > 0x740) {
				MI_SYSCFG_GetMmapInfo("E_MMAP_ID_EMI", &emi);
				if (emi != NULL) {
					*(u64 *)(hs_i + 0x500) = *(u32 *)((u8 *)emi + 4);
				} else {
					if (SCL_ENQ_LOG_ON(0, fn))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: get emi mem error\n\033[0m",
									 fn, 0x827);
					hs_i[0x568] = 0;
				}
				if (emi != NULL)
				*(u32 *)(hs_i + 0x508) =
					((*(u32 *)(hs_i + 0x518) * 0x20 + 0xff) & ~0xffu) +
					*(u32 *)((u8 *)emi + 4);
			} else {
				*(u64 *)(hs_i + 0x500) = 0;
				*(u32 *)(hs_i + 0x508) = 0;
			}
			*(u32 *)(hs_i + 0x50c) = 0;
			if (SCL_ENQ_LOG_ON(4, fn))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: u64PhyAddr[0]:[0x%llx] u64PhyAddr[1]:[0x%llx] u32Stride[0]:[%u]\n\033[0m",
							 fn, 0x837,
							 *(u64 *)(hs_i + 0x500),
							 *(u64 *)(hs_i + 0x508),
							 *(u32 *)(hs_i + 0x518));
		} else {
			if (rec[0x331] == 1) {
				mode = *(u32 *)(rec + 0x334);
				if ((mode | 10) == 10) {
					hs_port = 5;
				} else if ((mode | 0x14) == 0x14) {
					in_buf = (u8 *)pstInputTask[3];
					*(u32 *)(rec + 0x6d8) = *(u32 *)(in_buf + 0x60);
					*(u32 *)(rec + 0x6dc) = *(u32 *)(in_buf + 0x64);
					*(u32 *)(rec + 0x6e0) = *(u32 *)(in_buf + 0x68);
					*(u64 *)(rec + 0x6c0) = *(u64 *)(in_buf + 0x48);
					*(u64 *)(rec + 0x6c8) = *(u64 *)(in_buf + 0x50);
					rec[0x728] = 1;
					*(u64 *)(rec + 0x6d0) = *(u64 *)(in_buf + 0x58);
				} else if (SCL_ENQ_LOG_ON(0, fn)) {
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: channel %d, bRotation %d, runmode %d, only top/bottom support rotation\n\033[0m",
								 fn, 0x84e, out_task[0],
								 rec[0x331],
								 *(u32 *)(rec + 0x334));
				}
			}

			/* Optional buffer clearing and an end-of-buffer magic. */
			if (buf != NULL && *(u64 *)(buf + 0x48) != 0 &&
			    (rec[0x879] || rec[0x880])) {
				va = mi_sys_Vmap(*(u64 *)(buf + 0x48),
						 *(u32 *)(buf + 0x6c), 0);
				if (va == NULL)
					goto no_debug_map;
				if (rec[0x879])
					memset(va, 0, *(u32 *)(buf + 0x6c));
				if (rec[0x880] && *(u32 *)(buf + 0x34) == 2) {
					size = *(u32 *)(buf + 0x6c);
					tail = *(u16 *)(buf + 0x3a) * 0x20;
					off = tail <= size ? size - tail : 0;
					*(u32 *)(va + off) = 0x3d504157;
					*(u32 *)(va + off + 4) = 0x3d504157;
				}
				mi_sys_UnVmap(va, 0, 0);
			}
no_debug_map:

			hs = rec + hs_port * 0x70;
			*(u32 *)(hs + 0x518) = *(u32 *)(buf + 0x60);
			*(u32 *)(hs + 0x51c) = *(u32 *)(buf + 0x64);
			*(u32 *)(hs + 0x520) = *(u32 *)(buf + 0x68);
			*(u64 *)(hs + 0x500) = *(u64 *)(buf + 0x48) +
					       (u32)(in_stride0 * off_y + off_x);
			*(u64 *)(hs + 0x508) = *(u64 *)(buf + 0x50) +
					       (u32)(in_stride1 * off_y + off_x);
			*(u64 *)(hs + 0x510) = *(u64 *)(buf + 0x58);
			hs[0x568] = 1;
			_MI_VPE_SCL_SetProcessHandShakeCfg(hs + 0x500, buf + 0x20,
							   frame_idx);
		}

		if (rec[0x7b4] == 0)
			rec[hs_port * 0x70 + 0x568] = 0;

		if (*(u32 *)(port + 0x90) & 2) {
			if (SCL_ENQ_LOG_ON(2, fn))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: [%u] address(0x%llx,0x%llx,0x%llx),  strid(%u, %u, %u), bEn %d\n\033[0m",
							 fn, 0x87e, i,
							 *(u64 *)(hs_i + 0x500),
							 *(u64 *)(hs_i + 0x508),
							 *(u64 *)(hs_i + 0x510),
							 *(u32 *)(hs_i + 0x518),
							 *(u32 *)(hs_i + 0x51c),
							 *(u32 *)(hs_i + 0x520),
							 hs_i[0x568]);
			if (SCL_ENQ_LOG_ON(2, fn))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: [%u] u16FrmIdxFromSys:%u, u16FrameIdx: %u, ringbuf(%u, %u, 0x%llx, 0x%llx,0x%llx,0x%llx)\n\033[0m",
							 fn, 0x883, i,
							 *(u32 *)(buf + 0x18),
							 *(u16 *)(hs_i + 0x562),
							 *(u16 *)(hs_i + 0x560),
							 *(u16 *)(hs_i + 0x564),
							 *(u64 *)(hs_i + 0x530),
							 *(u64 *)(hs_i + 0x538),
							 *(u64 *)(hs_i + 0x548),
							 *(u64 *)(hs_i + 0x550));
		}
		if (*(u32 *)(port + 0x90) & 1) {
			getrawmonotonic64(&ts);
			now = (s64)1000000 * (s32)ts.tv_sec + (s32)ts.tv_nsec / 1000;
			if (SCL_ENQ_LOG_ON(2, fn))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: [%u] sysIdex %u, indx %u @%llu\n\033[0m",
							 fn, 0x889, i,
							 *(u32 *)(buf + 0x18),
							 *(u16 *)(hs_i + 0x562), now);
		}

next_port:
		*(u32 *)(port + 0x54) = *(u32 *)(rec + hs_port * 0x70 + 0x518);
	}

	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b0) = 0x899;
	if ((*(u32 *)(rec + 0x334) & 0x15) && rec[0x7b4]) {
		rgn_info[4] = 1;
		if (mi_rgn_VpeProcess(rgn_info, cmdq, (u64 *)(rec + 0x7a0)) != 0 &&
		    SCL_ENQ_LOG_ON(0, fn))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: mi_rgn_VpeProcess failed.\n\033[0m",
						 fn, 0x8a6);
	}

	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b0) = 0x8ba;
	if (MHalVpeSclProcess(*(u32 *)(rec + 0x318), cmdq, rec + 0x500) == 1) {
		if (SCL_ENQ_LOG_ON(4, fn))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: (%s %d)exec function pass\n\033[0m",
						 fn, 0x8bb, fn, 0x8bb);
	} else if (SCL_ENQ_LOG_ON(0, fn)) {
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
					 fn, 0x8bb, fn, 0x8bb);
	}

	if (rec[0x7b4] == 0) {
		int (*kick)(void *) = *(int (**)(void *))((u8 *)cmdq + 0x3c);

		rec[0x7b4] = 1;
		kick(cmdq);
		return 3;
	}
	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b0) = 0x8c5;
	return 0;
}

/*
 * arg1 is a per-channel record: +0x3e8 channel id, +0x7b0 and +0x7b4 the
 * results. arg2 is the ISP meta info; offsets used:
 *   +0x00 u16 metadata type        +0x04 u32 window layout (1 is matrix)
 *   +0x08 u16 blocks in X          +0x0a u16 blocks in Y
 *   +0x0c windows, 0x10 bytes each: u32 x0, y0, x1, y1
 *   +0x10c rows of AF statistics, 5 bytes per column: the H sums start at
 *          +0x130 and the V sums at +0xe0 inside a row (4 little-endian bytes
 *          of count, then a byte whose low 3 bits are the high part).
 *
 * Vendor bugs, fixed: the row base was advanced by 0x1b0 * row in place, so from
 * the third row on it pointed at the wrong row and then past the buffer; the
 * low 32 bits of a sum were sign extended; and an empty window divided by zero.
 */
u32 _MI_VPE_CalcAfInfo(u8 *arg1, u8 *arg2)
{
	u64 grad_h = 0;
	u64 grad_v = 0;
	u32 win_cnt = 0;

	if (arg2 == NULL) {
		*(u32 *)(arg1 + 0x7b0) = 0;
		*(u32 *)(arg1 + 0x7b4) = 0;
	} else {
		u8 *row_base;
		u8 *row_win;
		int row;

		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_VPE_CalcAfInfo") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstIspMetaInfo[0x%p] WinLayout[%u] MetadataType[%u] u16WinBlockNumX[%u] u16WinBlockNumY[%u]\n\033[0m",
						 "_MI_VPE_CalcAfInfo", 0x985, arg2,
						 *(u32 *)(arg2 + 4), *(u16 *)(arg2 + 0),
						 *(u16 *)(arg2 + 8), *(u16 *)(arg2 + 10));

		if (*(u16 *)(arg2 + 10) > 1 && *(u32 *)(arg2 + 4) != 1) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n",
			       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c",
			       "_MI_VPE_CalcAfInfo", 0x987,
			       "pstIspMetaInfo->u16WinBlockNumY>1 && (pstIspMetaInfo->eWinLayout!=E_MHAL_AF_ROI_MODE_MATRIX)");
			BUG();
		}

		win_cnt = *(u16 *)(arg2 + 8) * *(u16 *)(arg2 + 10);
		if (win_cnt != 0) {
			row_base = arg2 + 0x10c;
			row_win = arg2;
			for (row = 0; row < *(u16 *)(arg2 + 10); row++) {
				u8 *stat;
				u8 *win;
				int col;

				row_base = arg2 + 0x10c + 0x1b0 * row;
				if (MI_DEVICE_GetDebugLevel() > 4 ||
				    MI_DEVICE_IsDebugFuncMatch("_MI_VPE_CalcAfInfo") ||
				    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: row[%u] pstAfStatOneRow[0x%p]\n\033[0m",
								 "_MI_VPE_CalcAfInfo", 0x98f, row, row_base);

				stat = row_base;
				win = arg2;
				for (col = 0; col < *(u16 *)(arg2 + 8); col++) {
					int width, height, area;
					u32 sum;
					u8 top;

					if (*(u32 *)(arg2 + 4) == 0) {
						if (*(u16 *)(arg2 + 10) != 1) {
							printk("[%s][%s][%d]Case %s BUG ON!!!\n",
							       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c",
							       "_MI_VPE_CalcAfInfo", 0x994,
							       "pstIspMetaInfo->u16WinBlockNumY != 1");
							BUG();
						}
						width = *(int *)(win + 0x14) - *(int *)(win + 0xc);
						height = *(int *)(win + 0x18) - *(int *)(win + 0x10);
					} else {
						width = *(int *)(win + 0x14) - *(int *)(win + 0xc);
						height = *(int *)(row_win + 0x18) - *(int *)(row_win + 0x10);
					}
					area = width * height;

					if (MI_DEVICE_GetDebugLevel() > 4 ||
					    MI_DEVICE_IsDebugFuncMatch("_MI_VPE_CalcAfInfo") ||
					    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: row[%u] col[%u] w[%u] h[%u] size[%u]\n\033[0m",
									 "_MI_VPE_CalcAfInfo", 0x99f,
									 row, col, width, height, area);

					top = stat[0x134];
					sum = stat[0x130] + (stat[0x131] << 8) + (stat[0x132] << 16) + ((u32)stat[0x133] << 24);
					if (area)
						grad_h += (((u64)(top & 7) << 32) + sum) / (u64)(u32)area;
					if (MI_DEVICE_GetDebugLevel() > 4 ||
					    MI_DEVICE_IsDebugFuncMatch("_MI_VPE_CalcAfInfo") ||
					    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: H:byte0[%x] byte1[%x] byte2[%x] byte3[%x] byte4[%x] byte4_0..2[%llu] TotalGardientH[%llu]\n\033[0m",
									 "_MI_VPE_CalcAfInfo", 0x9a5,
									 stat[0x130], stat[0x131], stat[0x132],
									 stat[0x133], stat[0x134], (u64)top, grad_h);

					top = stat[0xe4];
					sum = stat[0xe0] + (stat[0xe1] << 8) + (stat[0xe2] << 16) + ((u32)stat[0xe3] << 24);
					if (area)
						grad_v += (((u64)(top & 7) << 32) + sum) / (u64)(u32)area;
					if (MI_DEVICE_GetDebugLevel() > 4 ||
					    MI_DEVICE_IsDebugFuncMatch("_MI_VPE_CalcAfInfo") ||
					    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: V:byte0[%x] byte1[%x] byte2[%x] byte3[%x] byte4[%x] byte4_0..2[%llu] TotalGardientV[%llu]\n\033[0m",
									 "_MI_VPE_CalcAfInfo", 0x9ab,
									 stat[0xe0], stat[0xe1], stat[0xe2],
									 stat[0xe3], stat[0xe4], (u64)top, grad_v);

					stat += 5;
					win += 0x10;
				}
				row_win += 0x10;
			}
			*(u32 *)(arg1 + 0x7b0) = (u32)((grad_h + grad_v) / (u64)(s64)(int)win_cnt);
			*(u32 *)(arg1 + 0x7b4) = *(u32 *)(arg1 + 0x7b0);
		}
	}

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_VPE_CalcAfInfo") ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: chn[%d] GardientH[%llu] GardientV[%llu],win_cnt[%d] Gradient [%d], LastGardient [%d]\n\033[0m",
					 "_MI_VPE_CalcAfInfo", 0x9ba, *(u32 *)(arg1 + 0x3e8),
					 grad_h, grad_v, win_cnt,
					 *(u32 *)(arg1 + 0x7b0), *(u32 *)(arg1 + 0x7b4));
	return 0;
}

/*
 * Complete the output task of the SCL stage. arg1 is not used. pstOutputTask
 * is { VpeChn, ?, ?, ?, four output buffer info pointers (words 4..7) }. A
 * buffer info holds: u64 PTS at +0, u32 at +0x24 (printed as "pixel"), u32
 * buffer type at +0x34, u16 width/height at +0x38/+0x3a, u64 physical
 * address at +0x48, u32 at +0x60 (printed as the first "%dx%d" value,
 * probably the stride), u32 size at +0x6c, u16 at +0x72 (the height used
 * instead of +0x3a when the type is 1), and two u32 words written here at
 * +0x74 and +0x78.
 *
 * Returns 1 when the task is completed, 3 when it is dropped because no input
 * task is outstanding, 0xa0078001 for an invalid channel.
 *
 * _mi_vpe_DebugWriteFile is inlined (its name and line numbers remain in the
 * log calls). The 0x3d504157 magic ("WAP=" in memory) is looked for in the
 * last 32 * height bytes of the buffer; the first hit runs the configured
 * shell script.
 *
 * Uncertain: the meaning of the words at task+4..+0xc, of rec+0x7c8 and of
 * the bytes added to the ISP caps size; the prototypes of the MHal
 * calls. mi_sys_UnVmap is called with r0 only (r1/r2 are left over from
 * earlier code), passed here as 0. The binary multiplies only the low 32 bits
 * of tv_sec. The channel check accepts VpeChn 2, which mi_sys never passes:
 * _MI_VPE_CreateDevice() registers two channels.
 *
 * Vendor bugs, fixed: a failed mi_sys_Vmap() was not noticed in the two debug
 * paths that map a buffer, and the metadata buffer was one byte short: MHAL
 * writes 0x10c bytes of header and then the statistics.
 */
u32 _MI_SCL_DequeueOutputTask(u32 arg1, u32 *pstOutputTask)
{
	u32 caps;
	u8 *rec;
	u8 *port;
	u8 *buf;
	u8 *va;
	struct timespec64 ts;
	s64 now;
	s64 pts;
	u64 diff;
	bool dumped;
	bool printed;
	u32 chn;
	int i;

	memset(&caps, 0, sizeof(caps));

	if (pstOutputTask == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_SCL_DequeueOutputTask", 0x9c8, "!pstOutputTask");
		BUG();
	}

	chn = pstOutputTask[0];
	if (chn > 2) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_SCL_DequeueOutputTask") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: VpeChn is invalid! VpeChn = %u.\n\033[0m",
						 "_MI_SCL_DequeueOutputTask", 0x9c9,
						 pstOutputTask[0]);
		return 0xa0078001;
	}

	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b0) = 0x9ca;
	rec = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;

	if (atomic_read((atomic_t *)(rec + 0x4a4)) == 0) {
		if (MI_DEVICE_GetDebugLevel() > 2 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_SCL_DequeueOutputTask") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: %s drop task\n\033[0m",
						 "_MI_SCL_DequeueOutputTask", 0x9d0,
						 "_MI_SCL_DequeueOutputTask");
		return 3;
	}

	if ((*(u32 *)(rec + 0x334) & 0x15) != 0 &&
	    mi_rgn_NotifyFenceDone(*(u64 *)(rec + 0x7a0)) != 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_SCL_DequeueOutputTask") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]:  mi_rgn_NotifyFenceDone failed.\n\033[0m",
						 "_MI_SCL_DequeueOutputTask", 0x9da);
	}

	MHalVpeIspGetCaps(*(u32 *)(rec + 0x310), &caps);
	caps += 0x10c;
	if (caps != *(u32 *)(rec + 0x7c4)) {
		if (*(void **)(rec + 0x7c0) != NULL)
			kfree(*(void **)(rec + 0x7c0));
		*(u32 *)(rec + 0x7c4) = caps;
		*(void **)(rec + 0x7c0) = kzalloc(caps, GFP_KERNEL);
	}
	MHalVpeIspAssignMetadataBuffer(*(u32 *)(rec + 0x310),
				       *(void **)(rec + 0x7c0));
	_MI_VPE_CalcAfInfo(rec + 0x18, *(u8 **)(rec + 0x7c0));

	for (i = 0; i < 4; i++) {
		buf = (u8 *)pstOutputTask[4 + i];
		if (buf != NULL) {
			*(u32 *)(buf + 0x74) = 1;
			*(u32 *)(buf + 0x78) = *(u32 *)(rec + 0x7c8);
		}
	}

	getrawmonotonic64(&ts);
	now = (s64)1000000 * (s32)ts.tv_sec + (s32)ts.tv_nsec / 1000;
	*(s64 *)(rec + 0x7e8) = now;
	*(s64 *)(rec + 0x820) = now - *(s64 *)(rec + 0x7e0);

	/* Per port frame counters and the frame rate over every 30 frames. */
	for (i = 0; i < 4; i++) {
		port = rec + i * 0xb8;
		if (pstOutputTask[4 + i] == 0)
			continue;
		*(u64 *)(port + 0x68) += 1;
		*(u32 *)(port + 0x70) += 1;
		getrawmonotonic64(&ts);
		now = (s64)1000000 * (s32)ts.tv_sec + (s32)ts.tv_nsec / 1000;
		*(s64 *)(port + 0x80) = now;
		if (*(u32 *)(port + 0x70) == 30) {
			diff = now - *(s64 *)(port + 0x78);
			*(s64 *)(port + 0x78) = now;
			*(u32 *)(port + 0x70) = 0;
			port[0x88] = 30000000ULL / diff;
			port[0x89] = ((30000000ULL - (u64)port[0x88] * diff) *
				      100) / diff;
		}
	}

	/* Dump the output buffers to files while the dump count is not 0. */
	if (*(u16 *)(rec + 0x842) != 0) {
		getrawmonotonic64(&ts);
		pts = (s64)1000000 * (s32)ts.tv_sec + (s32)ts.tv_nsec / 1000;
		dumped = false;
		for (i = 0; i < 4; i++) {
			u32 len, stride, pixel;
			u16 width, height, dump_height;
			struct file *fp;
			mm_segment_t old_fs;
			ssize_t ret;

			port = rec + i * 0xb8;
			buf = (u8 *)pstOutputTask[4 + i];
			if (buf == NULL || *(u64 *)(buf + 0x48) == 0 ||
			    *(u32 *)(buf + 0x34) == 0)
				continue;

			len = *(u32 *)(buf + 0x6c);
			height = *(u16 *)(buf + 0x3a);
			stride = *(u32 *)(buf + 0x60);
			if (*(u32 *)(buf + 0x34) == 1)
				dump_height = *(u16 *)(buf + 0x72);
			else
				dump_height = height;
			pixel = *(u32 *)(buf + 0x24);
			width = *(u16 *)(buf + 0x38);

			if (rec[0x87a] != 0 &&
			    *(u16 *)(port + 0x8a) == width &&
			    *(u16 *)(port + 0x8c) == dump_height)
				continue;

			*(u16 *)(port + 0x8a) = width;
			*(u16 *)(port + 0x8c) = dump_height;
			va = mi_sys_Vmap(*(u64 *)(buf + 0x48), len, 0);
			if (va == NULL)
				continue;
			sprintf(((char *)((char *)mi_vpe_bss + 0x2371)), "%s/vpe_port%d_%dx%d_pixel_%d_%llu.yuv",
				(char *)(rec + 0x844), i, stride, height, pixel,
				pts);

			/* _mi_vpe_DebugWriteFile(((char *)((char *)mi_vpe_bss + 0x2371)), va, len) */
			fp = filp_open(((char *)((char *)mi_vpe_bss + 0x2371)), O_RDWR | O_CREAT, 0777);
			if (IS_ERR(fp)) {
				if (MI_DEVICE_GetDebugLevel() != 0 ||
				    MI_DEVICE_IsDebugFuncMatch("_mi_vpe_DebugWriteFile") ||
				    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Open %s Failed  PTR_ERR_fp=%ld\n\033[0m",
								 "_mi_vpe_DebugWriteFile", 0x64c,
								 ((char *)((char *)mi_vpe_bss + 0x2371)), PTR_ERR(fp));
			} else {
				old_fs = get_fs();
				set_fs(KERNEL_DS);
				fp->f_op->llseek(fp, 0, SEEK_SET);
				ret = vfs_write(fp, (const char __user *)va, len,
						&fp->f_pos);
				if (ret != len) {
					if (MI_DEVICE_GetDebugLevel() != 0 ||
					    MI_DEVICE_IsDebugFuncMatch("_mi_vpe_DebugWriteFile") ||
					    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: fwrite %s failed\n\033[0m",
									 "_mi_vpe_DebugWriteFile", 0x656,
									 ((char *)((char *)mi_vpe_bss + 0x2371)));
				} else {
					if (MI_DEVICE_GetDebugLevel() > 1 ||
					    MI_DEVICE_IsDebugFuncMatch("_mi_vpe_DebugWriteFile") ||
					    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: dump file(%s) v1 ok ..............[len:%d]\n\033[0m",
									 "_mi_vpe_DebugWriteFile", 0x65a,
									 ((char *)((char *)mi_vpe_bss + 0x2371)), ret);
				}
				set_fs(old_fs);
				filp_close(fp, NULL);
			}
			mi_sys_UnVmap(va, 0, 0);
			dumped = true;
		}
		if (dumped)
			*(u16 *)(rec + 0x842) -= 1;
	}

	atomic_dec((atomic_t *)(rec + 0x4a4));

	printed = false;
	for (i = 0; i < 4; i++) {
		u32 hits, size, tail, off;

		port = rec + i * 0xb8;
		buf = (u8 *)pstOutputTask[4 + i];
		if (buf == NULL)
			continue;

		atomic_dec((atomic_t *)(port + 0xcc));

		if (!printed && rec[0x840] == 1) {
			if (MI_DEVICE_GetDebugLevel() > 2 ||
			    MI_DEVICE_IsDebugFuncMatch("_MI_SCL_DequeueOutputTask") ||
			    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: ChnID %d, PTS = %llu\n\033[0m",
							 "_MI_SCL_DequeueOutputTask", 0xa0e,
							 rec[0x19], *(u64 *)buf);
			printed = true;
		}

		if (*(u64 *)(buf + 0x48) == 0 || rec[0x880] == 0 ||
		    *(u32 *)(buf + 0x34) != 2)
			continue;

		hits = *(u32 *)(port + 0x94);
		va = mi_sys_Vmap(*(u64 *)(buf + 0x48), *(u32 *)(buf + 0x6c), 0);
		if (va == NULL)
			continue;
		size = *(u32 *)(buf + 0x6c);
		tail = *(u16 *)(buf + 0x3a) * 0x20;
		off = tail <= size ? size - tail : 0;
		if (*(u32 *)(va + off) == 0x3d504157 &&
		    *(u32 *)(va + off + 4) == 0x3d504157) {
			*(u32 *)(port + 0x94) = hits + 1;
			if (hits + 1 == 1)
				_MI_VPE_CallShell();
		}
		mi_sys_UnVmap(va, 0, 0);
	}

	*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12b0) = 0xa2c;
	return 1;
}

/*
 * Map the running mode word at +0x31c of the record in arg to two HAL values.
 * Modes 1, 6/0x10 and 8/0x18 give *hal_mode1 = 1, 2 and 3 and set *hal_mode0
 * to 0x5b/0x5f, 0x6b/0x6f and 0xa7/0xaf for variant 1/2 (variant word at
 * .bss+0x210+0x1268). Any other mode logs an error and sets neither. A
 * non-zero byte at +0x319 then forces *hal_mode0 to 0xaf. Always returns 0.
 * Ghidra shows a fourth argument that is only a log value (not read here).
 */
u32 mi_Vpe_HalGetMode(u32 *hal_mode0, u32 *hal_mode1, u8 *res)
{
	static const char fn_name[] = "mi_Vpe_HalGetMode";
	const char *const file_name = MI_VPE_IMPL_C_FILE;
	u32 mode = *(u32 *)(res + 0x31c);
	u32 variant = *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1268);

	switch (mode) {
	case 8:
	case 0x18:
		if (variant == 1)
			*hal_mode0 = 0xa7;
		else if (variant == 2)
			*hal_mode0 = 0xaf;
		*hal_mode1 = 3;
		break;
	case 6:
	case 0x10:
		if (variant == 1)
			*hal_mode0 = 0x6b;
		else if (variant == 2)
			*hal_mode0 = 0x6f;
		*hal_mode1 = 2;
		break;
	case 1:
		if (variant == 1)
			*hal_mode0 = 0x5b;
		else if (variant == 2)
			*hal_mode0 = 0x5f;
		*hal_mode1 = 1;
		break;
	default:
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: running mode %d err\n\033[0m",
						 fn_name, 0xf36,
						 *(u32 *)(res + 0x31c));
		break;
	}

	if (*(u8 *)(res + 0x319) != 0)
		*hal_mode0 = 0xaf;
	return 0;
}

/*
 * The stock code calls _MI_VPE_CreateDevice() (FUN_00012d14) and discards its
 * result: the disassembly is bl, movs r0, #0, pop. Init therefore reports
 * success even when device creation fails; kept as in the binary.
 */
int MI_VPE_IMPL_Init(void)
{
	_MI_VPE_CreateDevice();
	return 0;
}

/*
 * Create a VPE channel from the attribute block attr. Layout, named from the
 * entry log: u16 width at +0, u16 height at +2, u32 pixel format at +4, u32
 * HDR type at +8, u32 sensor bind id at +0xc, five PQ-enable bytes at
 * +0x10..+0x14, the "ROT" byte at +0x15, u32 running mode at +0x18.
 *
 * Returns 0 on success, 0xa0078001 for a bad channel, 0xa0078004 when the
 * channel exists, 0xa0078008 for an unsupported mode or pixel format,
 * 0xa0078003 for a bad sensor id or a failed MHal create, and 1 when a MHal
 * call wrapped in the "exec function" check fails. Only the success path and
 * the channel-2 rejection print the exit log.
 *
 * _MI_VPE_TransPixelFormatToBayerId and _MI_VPE_TransMIPixelFrmotToMhal are
 * inlined (their own log lines and names remain). A raw bayer format
 * 0x10 + 12 * bitmode + bayer becomes MHal format 0x24 + bayer (the binary's
 * switch maps each of the twelve bayer ids that way) with the precision equal
 * to bitmode 0..4; formats 0 and 0xb pass through with precision 4.
 *
 * Uncertain: the field names of the stack blocks given to MHal (ops is the
 * allocator table {alloc, free, map, unmap, flush}; scl_attr and isp_attr are
 * unnamed); the meaning of the global bytes and of the values 0x607/0x10f,
 * 0x4c and 0xff; the prototypes of _MI_VPE_IMPL_MiSysAlloc
 * and of the MHal functions, taken from their use here and from the mhal
 * decompilation. The kzalloc() result is not checked by the binary.
 *
 * chn is accepted up to 2 by the first check and rejected as 2 later. On an ISP
 * create failure the IQ instance at +0x314, which this function never created,
 * is destroyed; that MHAL call does nothing. The three zeroed locals below are
 * never read.
 *
 * Vendor bugs, fixed: the SCL instance leaked when the pixel format or the
 * sensor id was rejected after it had been made, or the ISP create failed; and
 * the metadata buffer was one byte short (see _MI_SCL_DequeueOutputTask()).
 */
u32 MI_VPE_IMPL_CreateChannel(u32 chn, const u16 *attr)
{
	static const char fn_name[] = "MI_VPE_IMPL_CreateChannel";
	static const char bayer_fn[] = "_MI_VPE_TransPixelFormatToBayerId";
	static const char mhal_fn[] = "_MI_VPE_TransMIPixelFrmotToMhal";
	const u8 *a = (const u8 *)attr;
	u32 caps;
	u8 zeroed_a[4], zeroed_b[5];
	u32 zeroed_c[9];
	u32 hal_mode0, hal_mode1;
	u16 max_size[2];
	void *ops[5];
	u32 scl_attr[5];
	u32 isp_attr[2];
	u8 *entry;
	u32 mode, pixel, mhal_pixel, precision, bayer, sensor, flags, line, ret;
	int port;
	u8 bound;

	memset(&caps, 0, sizeof(caps));
	if (attr == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       __func__, 0x10c5, "!pstVpeChAttr");
		BUG();
	}

	if (chn > 2) {
		if (VPE_LOG_ON(0, fn_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: VpeChn is invalid! VpeChn = %u.\n\033[0m",
						 fn_name, 0x10c6, chn);
		return 0xa0078001;
	}

	if (VPE_LOG_ON(3, fn_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl%d, Max(%dx%d), RunMode %d, PqEn(%d, %d, %d, %d,%d), ROT %d, HdrType %d, pixel %d, sensorid %d\n\033[0m",
					 fn_name, 0x10cc, chn, attr[0], attr[1],
					 *(const u32 *)(a + 0x18), a[0x10], a[0x11],
					 a[0x12], a[0x13], a[0x14], a[0x15],
					 *(const u32 *)(a + 8), *(const u32 *)(a + 4),
					 *(const u32 *)(a + 0xc));

	if (chn == 2) {
		if (VPE_LOG_ON(0, fn_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
						 fn_name, 0x11e1, chn);
		ret = 0xa0078001;
		goto out;
	}

	hal_mode1 = 0;
	hal_mode0 = 0;
	memset(ops, 0, sizeof(ops));
	memset(max_size, 0, sizeof(max_size));
	memset(zeroed_b, 0, sizeof(zeroed_b));
	memset(zeroed_a, 0, sizeof(zeroed_a));
	memset(zeroed_c, 0, sizeof(zeroed_c));

	entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
	if (entry[0x30c] == 1) {
		if (VPE_LOG_ON(1, fn_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Channel id: %d already created.\n\033[0m",
						 fn_name, 0x10ea, chn);
		return 0xa0078004;
	}

	mode = *(const u32 *)(a + 0x18);
	switch (mode) {
	case 1:
		if (!(((u8 *)((char *)mi_vpe_bss + 0x210))[0x124e] & 1)) {
			line = 0x10f4;
			goto mode_unsupported;
		}
		if (*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1264) == 0)
			*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1264) = mode;
		break;
	case 6:
		if (!(((u8 *)((char *)mi_vpe_bss + 0x210))[0x124e] & 2)) {
			line = 0x10fa;
			goto mode_unsupported;
		}
		if (*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1264) == 0)
			*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1264) = mode;
		break;
	case 0x10:
		break;
	case 8:
	case 0x18:
		if (!(((u8 *)((char *)mi_vpe_bss + 0x210))[0x124e] & 4)) {
			line = 0x1101;
			goto mode_unsupported;
		}
		if (*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1264) == 0)
			*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1264) = mode;
		if (((u8 *)((char *)mi_vpe_bss + 0x210))[0x124c] != 0) {
			if (VPE_LOG_ON(0, fn_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Real Time Only Support %d ChannelNum.\n\033[0m",
							 fn_name, 0x1106, 1);
			return 0xa0078008;
		}
		break;
	default:
		if (VPE_LOG_ON(0, fn_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Running mode %d not supported.\n\033[0m",
						 fn_name, 0x1112,
						 *(const u32 *)(a + 0x18));
		return 0xa0078008;
	}

	for (port = 0; port < 4; port++)
		*(u32 *)(entry + 0x20 + port * 0xb8 + 0xac) = 0;
	*(u32 *)(entry + 0x4a4) = 0;

	ops[0] = (void *)_MI_VPE_IMPL_MiSysAlloc;
	ops[1] = (void *)_MI_VPE_IMPL_MiSysFree;
	ops[2] = (void *)_MI_VPE_IMPL_MiSysMap;
	ops[3] = (void *)_MI_VPE_IMPL_MiSysUnMap;
	ops[4] = (void *)_MI_VPE_IMPL_MiSysFlashCache;

	max_size[0] = attr[0];
	*(u16 *)(entry + 0x31c) = attr[0];
	*(u32 *)(entry + 0x400) = chn;
	*(u16 *)(entry + 0x31e) = attr[1];
	max_size[1] = attr[1];
	*(u32 *)(entry + 0x324) = *(const u32 *)(a + 8);
	*(u32 *)(entry + 0x334) = *(const u32 *)(a + 0x18);
	entry[0x331] = a[0x15];
	mi_Vpe_HalGetMode(&hal_mode0, &hal_mode1, entry + 0x18);

	if (*(u32 *)(entry + 0x334) & 0x1f) {
		memset(scl_attr, 0, sizeof(scl_attr));
		scl_attr[0] = 0;
		scl_attr[3] = 0;
		scl_attr[2] = hal_mode1;
		if (*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1268) == 1)
			scl_attr[4] = 0x607;
		else if (*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1268) == 2)
			scl_attr[4] = 0x10f;
		else if (VPE_LOG_ON(0, fn_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: SCL output port mode %d err\n\033[0m",
						 fn_name, 0x113c,
						 *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1268));
		/* The u16 width/height pair, read back as one word. */
		scl_attr[1] = max_size[0] | (u32)max_size[1] << 16;
		*(u32 *)(entry + 0x868) = scl_attr[3];
		*(u32 *)(entry + 0x864) = scl_attr[4];
		if (!MHalVpeCreateSclInstance(ops, scl_attr, (u32 *)(entry + 0x318))) {
			if (VPE_LOG_ON(0, fn_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Channel id: %d MHalVpeCreateSclInstance Fail.\n\033[0m",
							 fn_name, 0x1147, chn);
			goto illegal;
		}
	}

	if (*(u32 *)(entry + 0x334) & 0xb) {
		pixel = *(const u32 *)(a + 4);
		if (pixel == 0xb || pixel == 0) {
			mhal_pixel = pixel;
			precision = 4;
		} else if (pixel < 0x10) {
			if (VPE_LOG_ON(0, bayer_fn))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: sys Pixel %d err\n\033[0m",
							 bayer_fn, 0xf44, pixel);
			if (VPE_LOG_ON(0, fn_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Trans pixelformat %d To BayerId Fail\n\033[0m",
							 fn_name, 0x115d,
							 *(const u32 *)(a + 4));
			MHalVpeDestroySclInstance(*(u32 *)(entry + 0x318));
			*(u32 *)(entry + 0x318) = 0;
			return 0xa0078008;
		} else {
			precision = (pixel - 0x10) / 12;
			bayer = (pixel - 0x10) % 12;
			mhal_pixel = 0x24 + bayer;
			if (precision > 4) {
				if (VPE_LOG_ON(0, mhal_fn))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: sys eBitMode %d err\n\033[0m",
								 mhal_fn, 0xf8f, precision);
				if (VPE_LOG_ON(0, fn_name))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Trans bayerid %d, bitmode %d To mhal Fail\n\033[0m",
								 fn_name, 0x1164, bayer,
								 precision);
				MHalVpeDestroySclInstance(*(u32 *)(entry + 0x318));
				*(u32 *)(entry + 0x318) = 0;
				return 0xa0078008;
			}
		}

		isp_attr[0] = *(u32 *)(entry + 0x400);
		sensor = *(const u32 *)(a + 0xc);
		if (sensor > 4) {
			if (VPE_LOG_ON(0, fn_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: SensorBindid %d err\n\033[0m",
							 fn_name, 0x1172,
							 *(const u32 *)(a + 0xc));
			MHalVpeDestroySclInstance(*(u32 *)(entry + 0x318));
			*(u32 *)(entry + 0x318) = 0;
			return 0xa0078003;
		}
		*(u32 *)(entry + 0x328) = sensor;
		isp_attr[1] = sensor;
		if (VPE_LOG_ON(2, fn_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: MHalVpeCreateIspInstance: eIspCh: %d, eSensorBind: %d\n\033[0m",
						 fn_name, 0x1175, isp_attr[0],
						 isp_attr[1]);

		if (!MHalVpeCreateIspInstance(ops, isp_attr, (u32 *)(entry + 0x310))) {
			if (VPE_LOG_ON(0, fn_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Channel id: %d MHalVpeCreateIspInstance Fail.\n\033[0m",
							 fn_name, 0x1178, chn);
			MHalVpeDestroySclInstance(*(u32 *)(entry + 0x318));
			*(u32 *)(entry + 0x318) = 0;
			if (MHalVpeDestroyIqInstance(*(u32 *)(entry + 0x314)) != 1) {
				line = 0x11e9;
				goto failed;
			}
			if (VPE_LOG_ON(3, fn_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n(%s %d)exec function pass\n\033[0m",
							 fn_name, 0x11e9, fn_name, 0x11e9);
			goto illegal;
		}

		bound = entry[0x878];
		if (bound == 0)
			*(u32 *)(entry + 0x34c) = 2;
		*(u16 *)(entry + 0x4a8) = attr[0];
		*(u16 *)(entry + 0x4aa) = attr[1];
		*(u32 *)(entry + 0x408) = mhal_pixel;
		*(u32 *)(entry + 0x40c) = precision;
		*(u32 *)(entry + 0x320) = *(const u32 *)(a + 4);
		*(u32 *)(entry + 0x414) = attr[0];
		*(u32 *)(entry + 0x41c) = hal_mode1;
		*(u32 *)(entry + 0x418) = attr[1];
		*(u32 *)(entry + 0x420) = bound == 1 ? *(u32 *)(entry + 0x348) : 0;
		if (bound == 0)
			*(u32 *)(entry + 0x424) = 2;
		*(u32 *)(entry + 0x474) = 0;
		*(u16 *)(entry + 0x4a8) = attr[0];
		*(u16 *)(entry + 0x4aa) = attr[1];
		MHalVpeIspGetCaps(*(u32 *)(entry + 0x310), &caps);
		*(u32 *)(entry + 0x7c4) = caps + 0x10c;
		*(void **)(entry + 0x7c0) = kzalloc(caps + 0x10c, GFP_KERNEL);
	}

	flags = *(u32 *)(entry + 0x334);
	if (flags & 0xa)
		((u8 *)((char *)mi_vpe_bss + 0x210))[0x124c]++;
	else if ((flags | 0x14) == 0x14)
		((u8 *)((char *)mi_vpe_bss + 0x210))[0x124d]++;

	entry[0x30c] = 1;
	*(u32 *)(entry + 0x400) = chn;
	sema_init((struct semaphore *)(entry + 0x478), 1);
	*(s64 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1280) += (s32)(attr[0] * attr[1]);
	for (port = 0; port < 4; port++)
		*(u32 *)(entry + 0x20 + port * 0xb8 + 0x7c) = 0x4c;

	if (((u8 *)((char *)mi_vpe_bss + 0x210))[0x124c] == 1 && ((u8 *)((char *)mi_vpe_bss + 0x210))[0x128d] == 1) {
		if (!MHalVpeSclEnableIrq(hal_mode0)) {
			line = 0x11d4;
			goto failed;
		}
		if (VPE_LOG_ON(3, fn_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n(%s %d)exec function pass\n\033[0m",
						 fn_name, 0x11d4, fn_name, 0x11d4);
		((u8 *)((char *)mi_vpe_bss + 0x210))[0x128c] = 1;
		*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1290) = hal_mode0;
	}

	*(u32 *)(entry + 0x87c) = 0xff;
	ret = 0;
out:
	if (VPE_LOG_ON(3, fn_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 fn_name, 0x11e4);
	return ret;

mode_unsupported:
	if (VPE_LOG_ON(0, fn_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev not Support Run mode.\n\033[0m",
					 fn_name, line);
	return 0xa0078008;

illegal:
	if (VPE_LOG_ON(0, fn_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Channel id: %d illegal parameter.\n\033[0m",
					 fn_name, 0x11ec, chn);
	return 0xa0078003;

failed:
	if (VPE_LOG_ON(0, fn_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
					 fn_name, line, fn_name, line);
	return 1;
}

/*
 * Destroy a channel. Returns 0 on success, 0xa0078001 for an invalid or
 * closed channel and 1 when a MHal destroy or the IRQ re-arm fails. Ghidra
 * shows a second argument, but the binary never reads r1.
 *
 * The final clear is right: a channel record is the 0x870 bytes from +0x18.
 *
 * Vendor bugs, fixed:
 * - A channel destroyed while it was started, or with a port enabled, stayed
 *   enabled in mi_sys, whose worker then took the cleared semaphore of the
 *   record and crashed. It is stopped first now, as MI_VPE_IMPL_DeInit() does.
 * - The metadata buffer was freed again by the next call when the SCL
 *   instance could not be destroyed.
 */
u32 MI_VPE_IMPL_DestroyChannel(u32 chn)
{
	static const char fn_name[] = "MI_VPE_IMPL_DestroyChannel";
	const char *const file_name = MI_VPE_IMPL_C_FILE;
	u8 *entry;
	u32 port, flags, irq_mask, line, size;
	u8 tries;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl%d\033[0m",
					 fn_name, 0x11f5, chn);

	if (chn > 1 || ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] != 1) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
						 fn_name, 0x1254, chn);
		return 0xa0078001;
	}

	entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;

	for (port = 0; port < 4; port++) {
		if (entry[port * 0xb8 + 0x20] == 1 &&
		    (MI_DEVICE_GetDebugLevel() > 1 ||
		     MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		     MI_DEVICE_IsDebugFileMatch(file_name)))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: ChnId %d, PortId %d, not disable \n\033[0m",
						 fn_name, 0x1200, chn, port);
	}
	for (port = 0; port < 4; port++) {
		if (entry[port * 0xb8 + 0x20] == 1)
			MI_VPE_IMPL_DisablePort(chn, port);
	}
	if (*(u32 *)(entry + 0x354) == 1)
		MI_VPE_IMPL_StopChannel(chn);

	tries = 0x33;
	while (*(u32 *)(entry + 0x4a4) != 0) {
		if (--tries == 0) {
			if (MI_DEVICE_GetDebugLevel() > 1 ||
			    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
			    MI_DEVICE_IsDebugFileMatch(file_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: try 50, mhal not return buffer\n\033[0m",
							 fn_name, 0x120c);
			break;
		}
		msleep(1);
	}

	if (MI_DEVICE_GetDebugLevel() > 2 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: ATOMtask %d\n\033[0m",
					 fn_name, 0x1213, *(u32 *)(entry + 0x4a4));

	MHal_VIF_InputMask(*(u32 *)(entry + 0x474), 1);

	if ((*(u32 *)(entry + 0x334) & 0x1f) != 0) {
		if (*(void **)(entry + 0x7c0) != NULL)
			kzfree(*(void **)(entry + 0x7c0));
		*(void **)(entry + 0x7c0) = NULL;
		if (MHalVpeDestroySclInstance(*(u32 *)(entry + 0x318)) != 1) {
			line = 0x1222;
			goto failed;
		}
		if (MI_DEVICE_GetDebugLevel() > 3 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n(%s %d)exec function pass\n\033[0m",
						 fn_name, 0x1222, fn_name, 0x1222);
	}

	if ((*(u32 *)(entry + 0x334) & 0xb) != 0) {
		if (MHalVpeDestroyIspInstance(*(u32 *)(entry + 0x310)) != 1) {
			line = 0x1228;
			goto failed;
		}
		if (MI_DEVICE_GetDebugLevel() > 3 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n(%s %d)exec function pass\n\033[0m",
						 fn_name, 0x1228, fn_name, 0x1228);
	}

	flags = *(u32 *)(entry + 0x334);
	if ((flags & 0xa) != 0)
		((u8 *)((char *)mi_vpe_bss + 0x210))[0x124c]--;
	else if ((flags | 0x14) == 0x14)
		((u8 *)((char *)mi_vpe_bss + 0x210))[0x124d]--;

	size = *(u16 *)(entry + 0x31e) * *(u16 *)(entry + 0x31c);
	*(u64 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1280) -= (s64)(s32)size;
	entry[0x30c] = 0;
	*(u32 *)(entry + 0x354) = 3;

	if (((u8 *)((char *)mi_vpe_bss + 0x210))[0x124c] == 0 && ((u8 *)((char *)mi_vpe_bss + 0x210))[0x128d] == 1) {
		if (*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1268) == 1)
			irq_mask = 0x1000;
		else if (*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1268) == 2)
			irq_mask = 0;
		else if (*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1290) == 0xc00)
			irq_mask = 0x2000;
		else
			irq_mask = 0;

		if (MHalVpeSclEnableIrq(irq_mask) == 0) {
			line = 0x1240;
			goto failed;
		}
		if (MI_DEVICE_GetDebugLevel() > 3 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n(%s %d)exec function pass\n\033[0m",
						 fn_name, 0x1240, fn_name, 0x1240);
		((u8 *)((char *)mi_vpe_bss + 0x210))[0x128c] = 0;
	}

	if (*(void **)(entry + 0x7bc) != NULL)
		kfree(*(void **)(entry + 0x7bc));
	if (*(void **)(entry + 0x7b8) != NULL)
		kfree(*(void **)(entry + 0x7b8));
	memset(entry + 0x18, 0, 0x870);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 fn_name, 0x124f);
	return 0;

failed:
	if (MI_DEVICE_GetDebugLevel() != 0 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
					 fn_name, line, fn_name, line);
	return 1;
}

/*
 * Copies the 28-byte channel attribute stored at +0x31c of channel chn's
 * record to *attr. Only channels 0 and 1 that are marked valid (+0x30c == 1)
 * have one; any other id is logged as invalid and the binary returns
 * 0xa0078001. arg3 is not read by the binary and arg4 is not passed to the log
 * call, so neither is used here.
 */
int MI_VPE_IMPL_GetChannelAttr(u32 chn, u32 *attr, u32 arg3, u32 arg4)
{
	static const char fn_name[] = "MI_VPE_IMPL_GetChannelAttr";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c";
	u32 *src;
	int i;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl%d\n\033[0m",
					 fn_name, 0x125d, chn);

	if (chn < 2 && *(u8 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870 + 0x30c) == 1) {
		src = (u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870 + 0x31c);
		for (i = 0; i < 7; i++)
			attr[i] = src[i];

		if (MI_DEVICE_GetDebugLevel() < 4 &&
		    !MI_DEVICE_IsDebugFuncMatch(fn_name) &&
		    !MI_DEVICE_IsDebugFileMatch(file_name))
			return 0;
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", fn_name, 0x1264);
		return 0;
	}

	if (MI_DEVICE_GetDebugLevel() != 0 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
					 fn_name, 0x1269, chn);

	return (int)0xa0078001;
}

/*
 * Update the PQ enable bytes of an open channel from attr. The first word of
 * attr (MaxW, MaxH) is a static parameter: if it differs from the stored
 * value nothing is changed and 0xa0078003 is returned. An invalid or closed
 * channel returns 0xa0078001. Layout of attr as the binary reads it: MaxW u16
 * at +0, MaxH u16 at +2, PQ enable bytes at +0x10..+0x14, RunMode u32 at
 * +0x18.
 */
u32 MI_VPE_IMPL_SetChannelAttr(u32 chn, const u8 *attr)
{
	static const char fn_name[] = "MI_VPE_IMPL_SetChannelAttr";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c";
	u8 *entry;
	struct semaphore *sem;
	u32 ret;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl%d, Max(%dx%d), RunMode %d, PqEn(%d, %d, %d, %d,%d)\n\033[0m",
					 fn_name, 0x1274, chn,
					 *(s16 *)(attr + 0), *(u16 *)(attr + 2),
					 *(u32 *)(attr + 0x18), attr[0x10],
					 attr[0x11], attr[0x12], attr[0x13],
					 attr[0x14]);

	if (chn < 2 && ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] == 1) {
		entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
		sem = (struct semaphore *)(entry + 0x478);
		down(sem);
		if (*(u32 *)(entry + 0x31c) == *(const u32 *)attr) {
			entry[0x32f] = attr[0x13];
			entry[0x32d] = attr[0x11];
			entry[0x32e] = attr[0x12];
			entry[0x32c] = attr[0x10];
			entry[0x330] = attr[0x14];
			ret = 0;
			if (MI_DEVICE_GetDebugLevel() > 3 ||
			    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
			    MI_DEVICE_IsDebugFileMatch(file_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
							 fn_name, 0x1287);
		} else {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
			    MI_DEVICE_IsDebugFileMatch(file_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Channel id: %d illegal params. Try to change static params(MaxW/MaxH).\n\033[0m",
							 fn_name, 0x127c, chn);
			ret = 0xa0078003;
		}
		up(sem);
		return ret;
	}

	if (MI_DEVICE_GetDebugLevel() != 0 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
					 fn_name, 0x128e, chn);
	return 0xa0078001;
}

/*
 * Start an open channel: mark it started, re-seed the two words at +0x7ac and
 * +0x7b0 when they are equal, then enable input port 0xffffffff and the
 * channel in the MI system. A channel that is already started returns
 * 0xa0078012. Ghidra shows a second argument, but the binary never reads r1.
 *
 * Vendor bug, fixed: an invalid or closed channel was logged as an error, but 0
 * was returned.
 */
u32 MI_VPE_IMPL_StartChannel(u32 chn)
{
	static const char fn_name[] = "MI_VPE_IMPL_StartChannel";
	const char *const file_name = MI_VPE_IMPL_C_FILE;
	u8 *entry;
	struct semaphore *sem;
	u32 seed;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl%d\n\033[0m",
					 fn_name, 0x129a, chn);

	if (chn < 2 && ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] == 1) {
		entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
		sem = (struct semaphore *)(entry + 0x478);
		down(sem);
		if (*(u32 *)(entry + 0x354) == 1) {
			up(sem);
			return 0xa0078012;
		}
		*(u8 *)(entry + 0x7b4) = 0;
		*(u32 *)(entry + 0x354) = 1;
		if (*(u32 *)(entry + 0x7b0) == *(u32 *)(entry + 0x7ac)) {
			seed = *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12cc);
			*(u32 *)(entry + 0x7b0) = seed + 0x1e;
			*(u32 *)(entry + 0x7ac) = seed;
		}
		up(sem);

		if (mi_sys_EnableInputPort(*(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10), chn, 0xffffffff, 0) != 0) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
			       "MI_VPE_IMPL_StartChannel", 0x12b1,
			       "s32Ret != MI_SUCCESS");
			BUG();
		}
		if (mi_sys_EnableChannel(*(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10), chn) != 0) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
			       "MI_VPE_IMPL_StartChannel", 0x12b3,
			       "s32Ret != MI_SUCCESS");
			BUG();
		}

		if (MI_DEVICE_GetDebugLevel() > 3 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
						 fn_name, 0x12b6);
		return 0;
	}

	if (MI_DEVICE_GetDebugLevel() != 0 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
					 fn_name, 0x12bb, chn);
	return 0xa0078001;
}

/*
 * Stop a started channel: mark it stopped (2), wait up to 50 times 20 ms for
 * the word at +0x4a4 to clear (a warning is logged when it never does), then
 * disable the channel and input port 0xffffffff in the MI system. A channel
 * that is not started returns 0xa0078012. Ghidra shows a second argument, but
 * the binary never reads r1. An invalid or closed channel returns 0 without
 * logging (kept as is).
 */
u32 MI_VPE_IMPL_StopChannel(u32 chn)
{
	static const char fn_name[] = "MI_VPE_IMPL_StopChannel";
	const char *const file_name = MI_VPE_IMPL_C_FILE;
	u8 *entry;
	struct semaphore *sem;
	int tries;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl%d\n\033[0m",
					 fn_name, 0x12c7, chn);

	if (chn > 1 || ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] != 1)
		return 0;

	entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
	sem = (struct semaphore *)(entry + 0x478);
	down(sem);
	if (*(u32 *)(entry + 0x354) != 1) {
		up(sem);
		return 0xa0078012;
	}
	*(u32 *)(entry + 0x354) = 2;
	up(sem);

	tries = 0x33;
	while (*(u32 *)(entry + 0x4a4) != 0) {
		if (--tries == 0) {
			if (MI_DEVICE_GetDebugLevel() > 1 ||
			    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
			    MI_DEVICE_IsDebugFileMatch(file_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: try 50, mhal not return buffer\n\033[0m",
							 fn_name, 0x12e0);
			break;
		}
		msleep(0x14);
	}

	if (mi_sys_DisableChannel(*(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10), chn) != 0) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "MI_VPE_IMPL_StopChannel", 0x12e9,
		       "s32Ret != MI_SUCCESS");
		BUG();
	}
	if (mi_sys_DisableInputPort(*(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10), chn, 0xffffffff, 0) != 0) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "MI_VPE_IMPL_StopChannel", 0x12eb,
		       "s32Ret != MI_SUCCESS");
		BUG();
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 fn_name, 0x12ed);
	return 0;
}

/*
 * Handler of the "stopchnl" proc command (argv: channel, ON or OFF). ON stops
 * the channel, OFF starts it again, any other word does nothing but is still
 * reported as success. The first two argument words are passed back to the
 * print callback; arg3 is not used. Returns 0, or 0xa0078008 on any rejected
 * input.
 */
int _MI_VPE_DebugStopChnl(mi_vpe_dump_fn print, void *arg2, u32 arg3,
			  u32 argc, char **argv, u32 *pstDevInfo)
{
	u8 chn;

	if (*pstDevInfo != MI_VPE_DEV_MAGIC) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugStopChnl", 0xd31,
		       "pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__");
		BUG();
	}

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugStopChnl", 0xd32,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	if (argc < 3) {
		print((void *)print, arg2, "Unsupport command count: %d.\n",
		      argc);
		print((void *)print, arg2, "VPE stop chn ON/OFF \n");
		return 0xa0078008;
	}

	chn = simple_strtoul(argv[1], NULL, 10);
	if (chn < 2 && ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] == 1) {
		if (!strcmp(argv[2], "ON"))
			MI_VPE_IMPL_StopChannel(chn);
		else if (!strcmp(argv[2], "OFF"))
			MI_VPE_IMPL_StartChannel(chn);
		print((void *)print, arg2, "Chn %d set stop %s \r\n", chn,
		      argv[2]);
		return 0;
	}

	print((void *)print, arg2, "chn %d, not created \n", chn);
	return 0xa0078008;
}

/*
 * Store the channel parameters: param holds the HDR type at +0x10 (accepted
 * when below 5) and the 3DNR level at +0x14 (accepted when below 3). Each
 * accepted value is stored twice in the channel record and flags it as
 * changed; a rejected one only logs a warning and the call still returns 0.
 * Returns 0xa0078001 for an invalid channel id. The entry log passes the HDR
 * type for both %d (a vendor slip, only in the log).
 */
u32 MI_VPE_IMPL_SetChannelParam(u32 chn, const u32 *param)
{
	static const char fn_name[] = "MI_VPE_IMPL_SetChannelParam";
	const char *const file_name = MI_VPE_IMPL_C_FILE;
	u8 *entry;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl%d e3DNRLevel = %d, eHDRType = %d\n\033[0m",
					 fn_name, 0x12f7, chn, param[4], param[4]);

	if (chn > 1) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
						 fn_name, 0x1325, chn);
		return 0xa0078001;
	}

	entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;

	if (param[5] < 3) {
		entry[0x878] = 1;
		*(u32 *)(entry + 0x34c) = param[5];
		*(u32 *)(entry + 0x424) = param[5];
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: VpeCh stChnnPara 3dnr level %d\n\033[0m",
						 fn_name, 0x1307,
						 *(u32 *)(entry + 0x34c));
	} else {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Channel id: %d illegal params, 3dnr level %d.\n\033[0m",
						 fn_name, 0x130b, chn, param[5]);
	}

	if (param[4] < 5) {
		entry[0x878] = 1;
		*(u32 *)(entry + 0x348) = param[4];
		*(u32 *)(entry + 0x420) = param[4];
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: eHDRType stChnnPara %d\n\033[0m",
						 fn_name, 0x1313,
						 *(u32 *)(entry + 0x348));
	} else {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Channel id: %d illegal params, hdr  %d.\n\033[0m",
						 fn_name, 0x1317, chn, param[4]);
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 fn_name, 0x131a);
	return 0;
}

/*
 * Copy the parameter block of channel 0 or 1 into out. Six words are copied
 * from +0x338 to +0x34c in pairs, then the word at +0x350 is copied to out[6].
 * The binary returns 0 for a valid id. Any other id is logged as invalid and
 * the binary returns 0xa0078001 without touching out. arg3 is not read by the
 * binary, so it is not used here.
 */
u32 MI_VPE_IMPL_GetChannelParam(u32 chn, u32 *out, u32 arg3, u32 arg4)
{
	static const char fn_name[] = "MI_VPE_IMPL_GetChannelParam";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c";
	u8 *entry;
	u32 *src;
	u32 *dst;
	u32 *end;
	u32 v0, v1;

	if (chn < 2) {
		entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
		src = (u32 *)(entry + 0x338);
		end = (u32 *)(entry + 0x350);
		dst = out;
		do {
			v0 = src[0];
			v1 = src[1];
			src += 2;
			dst[0] = v0;
			dst[1] = v1;
			dst += 2;
		} while (src != end);
		*dst = *src;
		return 0;
	}

	if (MI_DEVICE_GetDebugLevel() != 0 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
					 fn_name, 0x133b, chn, arg4);

	return 0xa0078001;
}

/*
 * Store the crop rectangle of an open channel. The four u16 values are only
 * written when they differ from the stored ones; an unchanged crop just logs
 * the exit line. An invalid or closed channel returns 0xa0078001. Ghidra shows
 * four arguments, but the binary reads only r0 and r1; the other two are the
 * log call's own argument registers.
 */
u32 MI_VPE_IMPL_SetChannelCrop(u32 chn, const u16 *crop)
{
	static const char fn_name[] = "MI_VPE_IMPL_SetChannelCrop";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c";
	u8 *entry;
	u16 *cur;
	struct semaphore *sem;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl%d, crop(%d, %d, %d, %d)\n\033[0m",
					 fn_name, 0x1345, chn, crop[0], crop[1],
					 crop[2], crop[3]);

	if (chn < 2 && ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] == 1) {
		entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
		cur = (u16 *)(entry + 0x3b8);
		sem = (struct semaphore *)(entry + 0x478);
		down(sem);
		if (cur[0] == crop[0] && cur[1] == crop[1] &&
		    cur[2] == crop[2] && cur[3] == crop[3]) {
			if (MI_DEVICE_GetDebugLevel() > 3 ||
			    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
			    MI_DEVICE_IsDebugFileMatch(file_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
							 fn_name, 0x135e);
		} else {
			cur[0] = crop[0];
			cur[1] = crop[1];
			cur[2] = crop[2];
			cur[3] = crop[3];
		}
		up(sem);
		return 0;
	}

	if (MI_DEVICE_GetDebugLevel() != 0 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
					 fn_name, 0x1366, chn);
	return 0xa0078001;
}

/*
 * Returns the cached crop of channel chn when it is valid, otherwise logs and
 * returns the error code 0xa0078001. arg3 is unused. arg4 is passed to the log
 * call in the binary, but the format string does not consume it, so it is not
 * passed here.
 */
int MI_VPE_IMPL_GetChannelCrop(u32 chn, u32 *crop, u32 arg3, u32 arg4)
{
	u32 *cached;

	if (chn < 2) {
		if (*(u8 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870 + 0x30c) == 1) {
			cached = (u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870 + 0x3b8);
			crop[0] = cached[0];
			crop[1] = cached[1];
			return 0;
		}
	}

	if (MI_DEVICE_GetDebugLevel() != 0 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VPE_IMPL_GetChannelCrop") ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c")) {
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
					 "MI_VPE_IMPL_GetChannelCrop", 0x137d, chn);
	}
	return (int)0xa0078001;
}

/*
 * Debug-trace entry and exit for MI_VPE_IMPL_GetChannelRegionLuma. Each line
 * is printed only when the debug level is above 3, or the function or file
 * is matched by the debug filters. The function does no work of its own and
 * always returns 0.
 */
u32 MI_VPE_IMPL_GetChannelRegionLuma(void)
{
	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VPE_IMPL_GetChannelRegionLuma") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m",
					 "MI_VPE_IMPL_GetChannelRegionLuma", 0x138d);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VPE_IMPL_GetChannelRegionLuma") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VPE_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 "MI_VPE_IMPL_GetChannelRegionLuma", 0x138f);

	return 0;
}

/*
 * Set the rotation of a channel. Only channels 0 and 1 have a rotation word;
 * any other id is logged as invalid and the binary returns 0xa0078001 for it.
 */
u32 MI_VPE_IMPL_SetChannelRotation(u32 chn, u32 etype)
{
	static const char fn_name[] = "MI_VPE_IMPL_SetChannelRotation";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c";

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl%d, RotType %d\n\033[0m",
					 fn_name, 0x1399, chn, etype);

	if (chn < 2) {
		if (MI_DEVICE_GetDebugLevel() > 2 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]:  chn: %u, rotate:%d\n\033[0m",
						 fn_name, 0x13a9, chn, etype);
		*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870 + 0x3cc) = etype;
		return 0;
	}

	if (MI_DEVICE_GetDebugLevel() != 0 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
					 fn_name, 0x13af, chn);

	return 0xa0078001;
}

/*
 * Rotation of a channel. Only channels 0 and 1 have a rotation word; any other
 * id is logged as invalid and the binary returns 0xa0078001 for it. The
 * rotation is written to *out only for a valid id. arg3 is not read by the
 * binary, so it is not used here.
 */
u32 MI_VPE_IMPL_GetChannelRotation(u32 chn, u32 *out, u32 arg3, u32 arg4)
{
	static const char fn_name[] = "MI_VPE_IMPL_GetChannelRotation";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c";

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl %d\n\033[0m",
					 fn_name, 0x13b8, chn, arg4);

	if (chn < 2) {
		*out = *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870 + 0x3cc);
		if (MI_DEVICE_GetDebugLevel() < 4 &&
		    !MI_DEVICE_IsDebugFuncMatch(fn_name) &&
		    !MI_DEVICE_IsDebugFileMatch(file_name))
			return 0;
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", fn_name, 0x13c0);
		return 0;
	}

	if (MI_DEVICE_GetDebugLevel() != 0 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
					 fn_name, 0x13c5, chn);

	return 0xa0078001;
}

/*
 * Enable an output port of an open channel in the MI system, unless it is
 * already enabled (then only a warning is logged and 0 is returned).
 * Ghidra shows a third argument that is only passed on to the entry log
 * (which does not print it); the binary never reads it. Returns 0xa0078001
 * for an invalid or closed channel and 0xa0078002 for an invalid port.
 */
u32 MI_VPE_IMPL_EnablePort(u32 chn, u32 port)
{
	static const char fn_name[] = "MI_VPE_IMPL_EnablePort";
	const char *const file_name = MI_VPE_IMPL_C_FILE;
	u8 *entry;
	u8 *port_rec;
	struct semaphore *sem;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl %d, port %d\n\033[0m",
					 fn_name, 0x13d0, chn, port);

	if (chn > 1 || ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] != 1) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
						 fn_name, 0x13ef, chn);
		return 0xa0078001;
	}

	if (port > 3) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid port id: %d.\n\033[0m",
						 fn_name, 0x13e9, port);
		return 0xa0078002;
	}

	entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
	sem = (struct semaphore *)(entry + 0x478);
	down(sem);
	port_rec = entry + port * 0xb8;
	if (*(u8 *)(port_rec + 0x20) == 0) {
		if (mi_sys_EnableOutputPort(*(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10), chn, 0xffffffff, port) != 0) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
			       "MI_VPE_IMPL_EnablePort", 0x13da,
			       "MI_SUCCESS != mi_sys_EnableOutputPort(pstDevRes->hMiDev, VpeCh, -1, VpePort)");
			BUG();
		}
		*(u32 *)(port_rec + 0x94) = 0;
		*(u8 *)(port_rec + 0x20) = 1;
	} else {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: the port has been enabled\n\033[0m",
						 fn_name, 0x13e0);
	}
	up(sem);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 fn_name, 0x13e4);
	return 0;
}

/*
 * The binary also passes a third argument to the entry log, which the format
 * does not consume, so it is not taken here.
 */
u32 MI_VPE_IMPL_DisablePort(u32 chn, u32 port)
{
	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VPE_IMPL_DisablePort") ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl %d, port %d\n\033[0m",
					 "MI_VPE_IMPL_DisablePort", 0x13fa, chn, port);

	if (chn < 2 && ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] == 1) {
		u8 *chn_rec;
		u8 *port_rec;

		if (port >= 4) {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch("MI_VPE_IMPL_DisablePort") ||
			    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid port id: %d.\n\033[0m",
							 "MI_VPE_IMPL_DisablePort", 0x1427, port);
			return 0;
		}

		chn_rec = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
		port_rec = ((u8 *)((char *)mi_vpe_bss + 0x210)) + port * 0xb8 + chn * 0x870;

		if (port_rec[0x20] == 1) {
			int tries = 0x33;

			port_rec[0x21] = 1;
			while (*(u32 *)(port_rec + 0xcc) != 0) {
				if (--tries == 0) {
					if (MI_DEVICE_GetDebugLevel() > 1 ||
					    MI_DEVICE_IsDebugFuncMatch("MI_VPE_IMPL_DisablePort") ||
					    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: try 50, mhal not return buffer\n\033[0m",
									 "MI_VPE_IMPL_DisablePort", 0x140d);
					break;
				}
				msleep(0x14);
			}

			if (MI_DEVICE_GetDebugLevel() > 2 ||
			    MI_DEVICE_IsDebugFuncMatch("MI_VPE_IMPL_DisablePort") ||
			    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: ATOMtask %d\n\033[0m",
							 "MI_VPE_IMPL_DisablePort", 0x1414,
							 *(u32 *)(port_rec + 0xcc));

			down((struct semaphore *)(chn_rec + 0x478));
			port_rec[0x20] = 0;
			if (mi_sys_DisableOutputPort(*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10), chn, 0xffffffff, port) != 0) {
				printk("[%s][%s][%d]Case %s BUG ON!!!\n",
				       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c",
				       "MI_VPE_IMPL_DisablePort", 0x1418,
				       "MI_SUCCESS != mi_sys_DisableOutputPort(pstDevRes->hMiDev, VpeCh, -1, VpePort)");
				BUG();
			}
			up((struct semaphore *)(chn_rec + 0x478));
			port_rec[0x21] = 0;
		} else if (MI_DEVICE_GetDebugLevel() > 2 ||
			   MI_DEVICE_IsDebugFuncMatch("MI_VPE_IMPL_DisablePort") ||
			   MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c")) {
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: the port has not been enabled\n\033[0m",
						 "MI_VPE_IMPL_DisablePort", 0x141e);
		}

		if (MI_DEVICE_GetDebugLevel() > 3 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VPE_IMPL_DisablePort") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
						 "MI_VPE_IMPL_DisablePort", 0x1422);
		return 0;
	}

	if (MI_DEVICE_GetDebugLevel() != 0 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VPE_IMPL_DisablePort") ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
					 "MI_VPE_IMPL_DisablePort", 0x142d, chn);
	return 0;
}

/*
 * Drop one init reference and, on the last one, tear the module down: disable
 * every enabled port, stop and destroy every open channel, release the mapped
 * buffer entries, free the irq, de-init the HAL and unregister the MI device.
 * Always returns 0; an unregister failure is only logged.
 *
 * Vendor bugs, fixed:
 * - Of the 256 buckets of the ISP buffer table only the first was emptied, so
 *   the buffers of a process that did not free them were kept.
 * - The walk read the next pointer of an entry after overwriting it with 0x10ac
 *   (the source line number) and freeing it.
 * - A channel in run mode 1 is in neither of the two channel counts, and was
 *   left running when no other channel existed.
 */
int MI_VPE_IMPL_DeInit(void)
{
	static const char fn_name[] = "MI_VPE_IMPL_DeInit";
	static const char destroy_name[] = "_MI_VPE_DestroyDevice";
	const char *const file_name = MI_VPE_IMPL_C_FILE;
	u8 *entry;
	u32 *node;
	u32 i, port;
	int ret;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m",
					 fn_name, 0x1082);

	((u8 *)((char *)mi_vpe_bss + 0x210))[0xc]--;
	if (((u8 *)((char *)mi_vpe_bss + 0x210))[0xc] != 0) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: have another bin connect vpe not Deinit\n\033[0m",
						 fn_name, 0x1086);
		return 0;
	}

	entry = ((u8 *)((char *)mi_vpe_bss + 0x210));
	for (i = 0; i != 2; i++) {
		if (entry[0x30c] != 0) {
			for (port = 0; port != 4; port++) {
				if (entry[port * 0xb8 + 0x20] != 0)
					MI_VPE_IMPL_DisablePort(i, port);
			}
			if (*(u32 *)(entry + 0x354) == 1)
				MI_VPE_IMPL_StopChannel(i);
			MI_VPE_IMPL_DestroyChannel(i);
		}
		entry += 0x870;
	}

	down(&(*(struct semaphore *)((char *)&mi_vpe_data + 0x1ec)));
	for (i = 0; i != 256; i++) {
		while ((node = (u32 *)((struct hlist_head *)((char *)mi_vpe_bss + 0x23f4))[i].first) != NULL) {
			hlist_del_init((struct hlist_node *)node);
			/* node[4]: sysmem buffer object, three callbacks. */
			(*(void (**)(void *))(node[4] + 0x20))((void *)node[4]);
			(*(void (**)(void *))(node[4] + 0x18))((void *)node[4]);
			(*(void (**)(void *))(node[4] + 0x10))((void *)node[4]);
			kfree(node);
		}
	}
	up(&(*(struct semaphore *)((char *)&mi_vpe_data + 0x1ec)));

	if (((u8 *)((char *)mi_vpe_bss + 0x210))[0x128d] == 1) {
		free_irq(*(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x1248), ((u8 *)((char *)mi_vpe_bss + 0x210)) + 8);
		((u8 *)((char *)mi_vpe_bss + 0x210))[0x128c] = 0;
	}
	MHalVpeDeInit();

	ret = mi_sys_UnRegisterDev(*(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10));
	if (ret != 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(destroy_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: mi_sys_UnRegisterDev :d%d %X\n\033[0m",
						 destroy_name, 0x1078, 0, ret);
	}
	return 0;
}

/*
 * Store the output mode of a port: mode is a 16-byte block holding u16 width
 * and height at +0, two bytes at +4/+5, the pixel format word at +8 and the
 * compress word at +0xc. Nothing is stored (but 0 is returned) when the low
 * five bits of the channel word at +0x334 are all clear. Returns 0xa0078001
 * for an invalid or closed channel and 0xa0078002 for an invalid port.
 *
 * Vendor bug, fixed: the pixel format was not checked. mi_sys hits a BUG() for
 * one above 0x4b when it allocates the output buffer.
 */
u32 MI_VPE_IMPL_SetPortMode(u32 chn, u32 port, u32 *mode)
{
	static const char fn_name[] = "MI_VPE_IMPL_SetPortMode";
	const char *const file_name = MI_VPE_IMPL_C_FILE;
	u8 *src = (u8 *)mode;
	u8 *base;
	u8 *entry;
	u8 *port_rec;
	u8 *shadow;
	struct semaphore *sem;
	u32 i;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl %d, port %d, size(%dx%d), pixel %d, compress %d\n\033[0m",
					 fn_name, 0x1438, chn, port,
					 *(u16 *)(src + 0), *(u16 *)(src + 2),
					 *(u32 *)(src + 8), *(u32 *)(src + 0xc));

	if (chn > 1 || ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] != 1) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
						 fn_name, 0x1472, chn);
		return 0xa0078001;
	}

	if (port > 3) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid port id: %d.\n\033[0m",
						 fn_name, 0x146c, port);
		return 0xa0078002;
	}
	if (*(u32 *)(src + 8) > 0x4b)
		return 0xa0078003;

	base = ((u8 *)((char *)mi_vpe_bss + 0x210));
	entry = base + chn * 0x870;
	sem = (struct semaphore *)(entry + 0x478);
	down(sem);
	if ((*(u32 *)(entry + 0x334) & 0x1f) != 0) {
		port_rec = entry + port * 0xb8;
		*(u16 *)(port_rec + 0x24) = *(u16 *)(src + 0);
		*(u16 *)(port_rec + 0x26) = *(u16 *)(src + 2);
		*(u8 *)(port_rec + 0x28) = src[4];
		*(u8 *)(port_rec + 0x29) = src[5];
		if (port == 0) {
			*(u16 *)(entry + 0xb0) = *(u16 *)(src + 0) & 0xfff8;
			*(u8 *)(entry + 0x99) = 1;
			*(u16 *)(entry + 0xb2) = *(u16 *)(src + 2) & 0xfff8;
		}

		/* the record that follows this port's one */
		shadow = base + chn * 0x870 + port * 0xb8 + 0xb8;
		*(u16 *)(shadow + 0x18) = 0;
		*(u16 *)(shadow + 0x1a) = 0;
		*(u16 *)(shadow + 0x1c) = *(u16 *)(src + 0);
		*(u16 *)(shadow + 0x1e) = *(u16 *)(src + 2);
		*(u32 *)(port_rec + 0x2c) = *(u32 *)(src + 8);
		*(u32 *)(port_rec + 0x30) = *(u32 *)(src + 0xc);

		if (MI_DEVICE_GetDebugLevel() > 3 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
						 fn_name, 0x1463);

		for (i = 0; i < 4; i++)
			*(u32 *)(port_rec + 0x24 + i * 4) = *(u32 *)(src + i * 4);
	}
	up(sem);
	return 0;
}

/*
 * Copies the 16-byte mode block of port `port` of channel `chn` (port entry
 * +0x24..+0x33) to out[0..3]. An unknown or uncreated channel returns
 * 0xa0078001, a port above 3 returns 0xa0078002, and 0 is returned on success.
 */
u32 MI_VPE_IMPL_GetPortMode(u32 chn, u32 port, u32 *out)
{
	static const char fn_name[] = "MI_VPE_IMPL_GetPortMode";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c";
	u8 *port_entry;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl%d, port%d\n\033[0m",
					 fn_name, 0x147b, chn, port);

	if (chn > 1 || ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] != 1) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
						 fn_name, 0x1490, chn);
		return 0xa0078001;
	}

	if (port > 3) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid port id: %d.\n\033[0m",
						 fn_name, 0x148a, port);
		return 0xa0078002;
	}

	port_entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870 + port * 0xb8;
	memcpy(out, port_entry + 0x24, 4 * sizeof(u32));

	if (MI_DEVICE_GetDebugLevel() < 4 &&
	    !MI_DEVICE_IsDebugFuncMatch(fn_name) &&
	    !MI_DEVICE_IsDebugFileMatch(file_name))
		return 0;
	MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", fn_name, 0x1485);
	return 0;
}

/*
 * Handler of the "portmirrorflip" proc command (argv: channel, port, mirror,
 * flip). It reads the 16-byte port mode, overwrites the bytes at +4 (mirror)
 * and +5 (flip) and writes it back. The first two argument words are passed
 * back to the print callback; arg3 is not used. Returns 0, or 0xa0078008 on
 * any rejected input.
 *
 * Vendor slip, kept: a port that is not enabled is reported, but the
 * "set Mirror" line is printed as well.
 */
int _MI_VPE_DebugSetPortMirrorFlip(mi_vpe_dump_fn print, void *arg2, u32 arg3,
				   u32 argc, char **argv, u32 *pstDevInfo)
{
	u8 chn;
	u8 port;
	u8 mirror;
	u8 flip;
	u32 mode[4];

	if (*pstDevInfo != MI_VPE_DEV_MAGIC) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugSetPortMirrorFlip", 0xdf5,
		       "pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__");
		BUG();
	}

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugSetPortMirrorFlip", 0xdf6,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	if (argc < 5) {
		print((void *)print, arg2, "Unsupport command count: %d.\n",
		      argc);
		print((void *)print, arg2,
		      "VPE set PortMirror flip, channel port bMirror bFlip\n");
		return 0xa0078008;
	}

	chn = simple_strtoul(argv[1], NULL, 10);
	port = simple_strtoul(argv[2], NULL, 10);
	mirror = simple_strtoul(argv[3], NULL, 10);
	flip = simple_strtoul(argv[4], NULL, 10);

	if (chn < 2 && ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] == 1 && port < 4) {
		if (((u8 *)((char *)mi_vpe_bss + 0x210))[port * 0xb8 + chn * 0x870 + 0x20] == 1) {
			memset(mode, 0, sizeof(mode));
			MI_VPE_IMPL_GetPortMode(chn, port, mode);
			((u8 *)mode)[4] = mirror;
			((u8 *)mode)[5] = flip;
			MI_VPE_IMPL_SetPortMode(chn, port, mode);
		} else {
			print((void *)print, arg2,
			      "ChanID %d port %d not enable\r\n", chn, port);
		}
		print((void *)print, arg2,
		      "ChanID %d port %d, set Mirror %d, flip %d \r\n", chn,
		      port, mirror, flip);
		return 0;
	}

	print((void *)print, arg2,
	      "channelID[%d] is not Supported or not Create.\n", chn);
	return 0xa0078008;
}

/*
 * Entry layout, offsets only: +0x0 hlist_node, +0x8 user vaddr, +0xc kernel
 * vaddr, +0x10 sysmem buffer object, +0x14 user map context.
 *
 * Sysmem allocator: its ops table is at +0x10, with the allocate call at ops
 * +0xc taking (allocator, name, request). The request is 0x28 bytes, zeroed,
 * with the requested size at +0x10. The buffer object returned carries: +0x10
 * release, +0x14 map to user, +0x18 unmap user, +0x1c map to kernel, +0x20
 * unmap kernel, which only checks: the release drops what is still mapped.
 *
 * The result is the user vaddr, stored through out_uservaddr. A failure leaves
 * *out_uservaddr alone.
 *
 * Vendor bugs, fixed:
 * - Every failure returned 0, and all but the last one leaked the entry.
 * - mi_sys hits a BUG() for a size of 0 or above 1 MiB, its largest buffer.
 * - A process that unmapped its buffer without freeing it could get the same
 *   address for the next one, which was a BUG() here. The old entry has lost
 *   its user mapping in that case, so it is released.
 * The entry got a word at +0x18 for the mapped size, which
 * mi_vpe_IspUserBuf_Size() reads.
 */
u32 MI_VPE_IMPL_Alloc_IspDataBuf(u32 size, int *out_uservaddr)
{
	u8 *allocator;
	u8 *entry;
	u8 *buf;
	u32 request[10];
	u32 uservaddr;
	u32 kernvaddr;

	if (size == 0 || size > 0x100000)
		return 0xa0078003;
	allocator = mi_sys_SysmemAllocatorGet();
	entry = kmalloc(0x1c, GFP_KERNEL);
	memset(request, 0, sizeof(request));
	request[0] = 0;
	request[4] = size;

	if (allocator == NULL) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VPE_IMPL_Alloc_IspDataBuf") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: mi_sys_SysmemAllocatorGet  GET FAIL \n\033[0m",
						 "MI_VPE_IMPL_Alloc_IspDataBuf", 0x14a6);
		kfree(entry);
		return 0xa007800c;
	}

	buf = (*(u8 *(**)(u8 *, const char *, u32 *))(*(u8 **)(allocator + 0x10) + 0xc))(allocator, "isp_param", request);
	if (buf == NULL) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VPE_IMPL_Alloc_IspDataBuf") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: ALLOC fail, size %d \n\033[0m",
						 "MI_VPE_IMPL_Alloc_IspDataBuf", 0x14ad, request[4]);
		kfree(entry);
		return 0xa007800c;
	}

	uservaddr = (*(u32 (**)(u8 *))(buf + 0x14))(buf);
	if (uservaddr == 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VPE_IMPL_Alloc_IspDataBuf") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: map user fail \n\033[0m",
						 "MI_VPE_IMPL_Alloc_IspDataBuf", 0x14b4);
	} else {
		kernvaddr = (*(u32 (**)(u8 *))(buf + 0x1c))(buf);
		if (kernvaddr == 0) {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch("MI_VPE_IMPL_Alloc_IspDataBuf") ||
			    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: unvmap p_kern fail \n\033[0m",
							 "MI_VPE_IMPL_Alloc_IspDataBuf", 0x14bc);
			(*(void (**)(u8 *))(buf + 0x20))(buf);
		} else {
			if (entry != NULL) {
				struct hlist_node *node;
				struct hlist_head *bucket;

				*(u8 **)(entry + 0x10) = buf;
				*(u32 *)(entry + 0x8) = uservaddr;
				*(u32 *)(entry + 0xc) = kernvaddr;
				*(u32 *)(entry + 0x14) = mi_sys_GetCur_UserMapCtx();
				*(u32 *)(entry + 0x18) = (size + 0xfff) & ~0xfffU;

				down(&(*(struct semaphore *)((char *)&mi_vpe_data + 0x1ec)));
				for (node = ((struct hlist_head *)((char *)mi_vpe_bss + 0x23f4))[hash_32(uservaddr, 8)].first; node != NULL;
				     node = node->next) {
					u8 *other = (u8 *)node;

					if (*(u32 *)(other + 0x8) == uservaddr &&
					    *(u32 *)(other + 0x14) == *(u32 *)(entry + 0x14)) {
						hlist_del_init(node);
						(*(void (**)(u8 *))(*(u8 **)(other + 0x10) + 0x10))(*(u8 **)(other + 0x10));
						kfree(other);
						break;
					}
				}
				bucket = &((struct hlist_head *)((char *)mi_vpe_bss + 0x23f4))[hash_32(*(u32 *)(entry + 0x8), 8)];
				hlist_add_head((struct hlist_node *)entry, bucket);
				*out_uservaddr = (int)uservaddr;
				up(&(*(struct semaphore *)((char *)&mi_vpe_data + 0x1ec)));
				return 0;
			}
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch("MI_VPE_IMPL_Alloc_IspDataBuf") ||
			    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: HASH entry is null \n\033[0m",
							 "MI_VPE_IMPL_Alloc_IspDataBuf", 0x14c5);
			(*(void (**)(u8 *))(buf + 0x20))(buf);
			(*(void (**)(u8 *))(buf + 0x18))(buf);
		}
	}
	(*(void (**)(u8 *))(buf + 0x10))(buf);
	kfree(entry);
	return 0xa007800c;
}

/*
 * Entry layout, offsets only: +0x0 hlist_node, +0x8 user vaddr, +0xc kernel
 * vaddr, +0x10 sysmem buffer object, +0x14 user map context.
 *
 * Vendor bug, fixed: after a match the entry was unlinked, poisoned and freed,
 * and the loop then read its next pointer from the freed (poisoned) node
 * instead of ending.
 */
int MI_VPE_IMPL_Free_IspDataBuf(u32 uservaddr)
{
	struct hlist_node *node;

	down(&(*(struct semaphore *)((char *)&mi_vpe_data + 0x1ec)));
	for (node = ((struct hlist_head *)((char *)mi_vpe_bss + 0x23f4))[hash_32(uservaddr, 8)].first; node != NULL;
	     node = node->next) {
		u8 *entry = (u8 *)node;

		if (uservaddr == *(u32 *)(entry + 0x8) &&
		    *(u32 *)(entry + 0x14) == mi_sys_GetCur_UserMapCtx()) {
			u8 *obj;
			u32 *word;

			hlist_del_init(node);
			obj = *(u8 **)(entry + 0x10);
			(*(void (**)(u8 *))(obj + 0x20))(obj);
			obj = *(u8 **)(entry + 0x10);
			(*(void (**)(u8 *))(obj + 0x18))(obj);
			obj = *(u8 **)(entry + 0x10);
			(*(void (**)(u8 *))(obj + 0x10))(obj);
			for (word = (u32 *)entry; word != (u32 *)(entry + 0x18); word++)
				*word = 0x14f2;
			kfree(entry);
			break;
		}
	}
	up(&(*(struct semaphore *)((char *)&mi_vpe_data + 0x1ec)));
	return 0;
}

/*
 * Entry layout, offsets only: +0x0 hlist_node, +0x8 user vaddr, +0xc kernel
 * vaddr, +0x10 sysmem buffer object, +0x14 user map context.
 * Returns the kernel vaddr for the user vaddr in the current user map context,
 * or 0 if there is no such entry.
 */
u32 mi_vpe_Trans_IspUserBuf_ToKernel(u32 uservaddr)
{
	struct hlist_node *node;

	down(&(*(struct semaphore *)((char *)&mi_vpe_data + 0x1ec)));
	for (node = ((struct hlist_head *)((char *)mi_vpe_bss + 0x23f4))[hash_32(uservaddr, 8)].first; node != NULL;
	     node = node->next) {
		u8 *entry = (u8 *)node;

		if (uservaddr == *(u32 *)(entry + 0x8) &&
		    *(u32 *)(entry + 0x14) == mi_sys_GetCur_UserMapCtx()) {
			up(&(*(struct semaphore *)((char *)&mi_vpe_data + 0x1ec)));
			return *(u32 *)(entry + 0xc);
		}
	}
	up(&(*(struct semaphore *)((char *)&mi_vpe_data + 0x1ec)));
	return 0;
}

/*
 * Mapped size of the buffer that mi_vpe_Trans_IspUserBuf_ToKernel() finds for
 * uservaddr, or 0. Not in the stock module.
 */
static u32 mi_vpe_IspUserBuf_Size(u32 uservaddr)
{
	struct hlist_node *node;
	u32 size = 0;

	down(&(*(struct semaphore *)((char *)&mi_vpe_data + 0x1ec)));
	for (node = ((struct hlist_head *)((char *)mi_vpe_bss + 0x23f4))[hash_32(uservaddr, 8)].first; node != NULL;
	     node = node->next) {
		u8 *entry = (u8 *)node;

		if (uservaddr == *(u32 *)(entry + 0x8) &&
		    *(u32 *)(entry + 0x14) == mi_sys_GetCur_UserMapCtx()) {
			size = *(u32 *)(entry + 0x18);
			break;
		}
	}
	up(&(*(struct semaphore *)((char *)&mi_vpe_data + 0x1ec)));
	return size;
}

/*
 * Reads one ISP API value from MHAL. isp_data is the kernel copy of the
 * request header: +0x4 data length, +0x8 passed to MHalIspApiGet as its
 * second argument, +0xc stHeader.u32Channel (named by the log). user_data is
 * the user address of the request data.
 *
 * If user_data is a buffer from MI_VPE_IMPL_Alloc_IspDataBuf, its kernel
 * mapping is handed to MHAL directly and nothing is copied. Otherwise the
 * channel's bounce buffer is used: for the ids 0x2803, 0x2e0e, 0x2e13 and
 * 0x2e14 the user data is first copied in (these ids presumably carry input
 * parameters), and after the call the result is copied back to user space.
 *
 * Vendor bugs, fixed: the caller's length was not bounded by the 0x14000 bytes
 * of the bounce buffer, nor by the size of a mapped buffer; the bounce buffer
 * was not zeroed, so a failed read gave kernel heap to user space, and
 * MI_ISP_IQ_GetParaInitStatus, where mhal writes one byte of four, never
 * read as 1; and neither copy was checked.
 *
 * Returns MHalIspApiGet's result, 0xa007800c when the bounce buffer cannot be
 * allocated, 0xa0078004 for a NULL header or a channel above 1, or 0xa0078003
 * for a length the buffer cannot hold or a failed copy.
 *
 * Uncertain: the name of the header word at +0x8 (likely the control id),
 * what the four ids that need input data are, and MHalIspApiGet's real
 * prototype, which no file of this module declares (modelled on
 * MHalIspApiSet in MI_VPE_IMPL_SetIspApiData).
 */
u32 MI_VPE_IMPL_GetIspApiData(u32 isp_data, u32 user_data)
{
	static const char fn_name[] = "MI_VPE_IMPL_GetIspApiData";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c";
	u8 *hdr = (u8 *)(unsigned long)isp_data;
	void __user *ubuf = (void __user *)(unsigned long)user_data;
	u8 *rec;
	void *kdata;
	u32 ctrl;
	u32 ret;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nGet ispdata %p data viraddr %p\n\033[0m",
					 fn_name, 0x151e, hdr,
					 (void *)(unsigned long)user_data);

	if (hdr == NULL) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: pstIspData null \n\033[0m",
						 fn_name, 0x154d);
		return 0xa0078004;
	}

	if (*(u32 *)(hdr + 0xc) > 1) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n\033[0m",
						 fn_name, 0x1548,
						 *(u32 *)(hdr + 0xc), 2);
		return 0xa0078004;
	}

	down((struct semaphore *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x19d4 +
				  *(u32 *)(hdr + 0xc) * 0x1c));
	rec = ((u8 *)((char *)mi_vpe_bss + 0x210)) + *(u32 *)(hdr + 0xc) * 0x870;

	kdata = (void *)(unsigned long)mi_vpe_Trans_IspUserBuf_ToKernel(user_data);
	if (*(u32 *)(hdr + 0x4) > (kdata ? mi_vpe_IspUserBuf_Size(user_data) : 0x14000)) {
		up((struct semaphore *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x19d4 +
					*(u32 *)(hdr + 0xc) * 0x1c));
		return 0xa0078003;
	}
	if (kdata == NULL) {
		if (*(void **)(rec + 0x7bc) == NULL) {
			*(void **)(rec + 0x7bc) = kzalloc(0x14000, GFP_KERNEL);
			if (*(void **)(rec + 0x7bc) == NULL) {
				if (MI_DEVICE_GetDebugLevel() != 0 ||
				    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
				    MI_DEVICE_IsDebugFileMatch(file_name))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: kmalloc %d fail \n\033[0m",
								 fn_name, 0x152e, 0x14000);
				up((struct semaphore *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x19d4 +
							*(u32 *)(hdr + 0xc) * 0x1c));
				return 0xa007800c;
			}
		}
		ctrl = *(u32 *)(hdr + 0x8);
		if (ctrl == 0x2803 || ctrl == 0x2e0e ||
		    ctrl == 0x2e13 || ctrl == 0x2e14) {
			if (copy_from_user(*(void **)(rec + 0x7bc), ubuf,
					   *(u32 *)(hdr + 0x4))) {
				up((struct semaphore *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x19d4 +
							*(u32 *)(hdr + 0xc) * 0x1c));
				return 0xa0078003;
			}
		} else {
			memset(*(void **)(rec + 0x7bc), 0, *(u32 *)(hdr + 0x4));
		}
		kdata = *(void **)(rec + 0x7bc);
	}

	ret = MHalIspApiGet(*(u32 *)(hdr + 0xc), *(u32 *)(hdr + 0x8),
			    *(u32 *)(hdr + 0x4), kdata);

	if (kdata == *(void **)(rec + 0x7bc)) {
		if (copy_to_user(ubuf, kdata, *(u32 *)(hdr + 0x4))) {
			if (ret == 0)
				ret = 0xa0078003;
		}
	}

	up((struct semaphore *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x19d4 +
				*(u32 *)(hdr + 0xc) * 0x1c));
	return ret;
}

/*
 * Passes one ISP API request to MHAL. isp_data is the kernel copy of the
 * request header (the five words the ioctl payload starts with): +0x4 data
 * length (bytes copied), +0x8 passed to MHalIspApiSet as its second argument,
 * +0xc stHeader.u32Channel (named by the log). user_data is the user address
 * of the request data.
 *
 * If user_data is a buffer from MI_VPE_IMPL_Alloc_IspDataBuf, its kernel
 * mapping is handed to MHAL directly. Otherwise the data is copied from user
 * space into the channel's bounce buffer.
 *
 * Vendor bugs, fixed: the caller's length was not bounded by the 0x14000 bytes
 * of the bounce buffer, nor by the size of a mapped buffer, and the copy was
 * not checked.
 *
 * Returns MHalIspApiSet's result, 0xa007800c when the bounce buffer cannot be
 * allocated, 0xa0078004 for a NULL header or a channel above 1, or 0xa0078003
 * for a length the buffer cannot hold or a failed copy.
 *
 * Uncertain: the name of the header word at +0x8 (likely the control id) and
 * MHalIspApiSet's real prototype, which no file of this module declares. The
 * prototype is u32/u32 to match the ioctl caller's declaration.
 */
u32 MI_VPE_IMPL_SetIspApiData(u32 isp_data, u32 user_data)
{
	static const char fn_name[] = "MI_VPE_IMPL_SetIspApiData";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c";
	u8 *hdr = (u8 *)(unsigned long)isp_data;
	struct semaphore *sem;
	u8 *rec;
	void *kdata;
	u32 len;
	u32 ret;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nSet ispdata %p data viraddr %p\n\033[0m",
					 fn_name, 0x155b, hdr,
					 (void *)(unsigned long)user_data);

	if (hdr == NULL) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: pstIspData null \n\033[0m",
						 fn_name, 0x157f);
		return 0xa0078004;
	}

	if (*(u32 *)(hdr + 0xc) > 1) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n\033[0m",
						 fn_name, 0x157a,
						 *(u32 *)(hdr + 0xc), 2);
		return 0xa0078004;
	}

	sem = (struct semaphore *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12d4 +
				   *(u32 *)(hdr + 0xc) * 0x1c);
	down(sem);
	rec = ((u8 *)((char *)mi_vpe_bss + 0x210)) + *(u32 *)(hdr + 0xc) * 0x870;

	kdata = (void *)(unsigned long)mi_vpe_Trans_IspUserBuf_ToKernel(user_data);
	if (*(u32 *)(hdr + 0x4) > (kdata ? mi_vpe_IspUserBuf_Size(user_data) : 0x14000)) {
		up((struct semaphore *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12d4 +
					*(u32 *)(hdr + 0xc) * 0x1c));
		return 0xa0078003;
	}
	if (kdata == NULL) {
		if (*(void **)(rec + 0x7b8) == NULL) {
			*(void **)(rec + 0x7b8) = kmalloc(0x14000, GFP_KERNEL);
			if (*(void **)(rec + 0x7b8) == NULL) {
				if (MI_DEVICE_GetDebugLevel() != 0 ||
				    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
				    MI_DEVICE_IsDebugFileMatch(file_name))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: kmalloc %d fail \n\033[0m",
								 fn_name, 0x156b, 0x14000);
				up((struct semaphore *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12d4 +
							*(u32 *)(hdr + 0xc) * 0x1c));
				return 0xa007800c;
			}
		}
		len = *(u32 *)(hdr + 0x4);
		if (copy_from_user(*(void **)(rec + 0x7b8),
				   (const void __user *)(unsigned long)user_data,
				   len)) {
			up((struct semaphore *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12d4 +
						*(u32 *)(hdr + 0xc) * 0x1c));
			return 0xa0078003;
		}
		kdata = *(void **)(rec + 0x7b8);
	}

	ret = MHalIspApiSet(*(u32 *)(hdr + 0xc), *(u32 *)(hdr + 0x8),
			    *(u32 *)(hdr + 0x4), kdata);
	up((struct semaphore *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12d4 +
				*(u32 *)(hdr + 0xc) * 0x1c));
	return ret;
}

/*
 * Stores the crop of port `port` of channel `chn`. crop[] holds four u16
 * values (the log prints them as the four crop numbers). The first two are
 * rounded up to even and stored at port+0xac/+0xae; the last two are masked
 * down to a multiple of 8 and stored at port+0xb0/+0xb2, only for ports other
 * than 0. Byte +0x99 of the port entry is then set to 1.
 */
int MI_VPE_IMPL_SetPortCrop(u32 chn, u32 port, u16 *crop)
{
	static const char fn_name[] = "MI_VPE_IMPL_SetPortCrop";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c";
	u8 *port_entry;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl%d, port%d, crop(%u,%u,%u,%u)\n\033[0m",
					 fn_name, 0x1589, chn, port,
					 crop[0], crop[1], crop[2], crop[3]);

	if (chn > 1 || ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] != 1) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn%d, not supported\n\033[0m",
						 fn_name, 0x15a6, chn);
		return (int)0xa0078001;
	}

	if (port > 3) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: port%d, not supported\n\033[0m",
						 fn_name, 0x15a0, port);
		return (int)0xa0078002;
	}

	port_entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870 + port * 0xb8;
	*(u16 *)(port_entry + 0xac) = (crop[0] + 1U) & 0xfffe;
	*(u16 *)(port_entry + 0xae) = (crop[1] + 1U) & 0xfffe;
	if (port != 0) {
		*(u16 *)(port_entry + 0xb0) = crop[2] & 0xfff8;
		*(u16 *)(port_entry + 0xb2) = crop[3] & 0xfff8;
	}
	port_entry[0x99] = 1;

	if (MI_DEVICE_GetDebugLevel() < 4 &&
	    !MI_DEVICE_IsDebugFuncMatch(fn_name) &&
	    !MI_DEVICE_IsDebugFileMatch(file_name))
		return 0;
	MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", fn_name, 0x159b);
	return 0;
}

/*
 * Get the crop of a port. The two words are copied to crop before the exit
 * log, which prints them as four u16 values.
 */
u32 MI_VPE_IMPL_GetPortCrop(u32 chn, u32 port, u32 *crop)
{
	static const char fn_name[] = "MI_VPE_IMPL_GetPortCrop";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c";
	u8 *entry;
	u32 *src;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl%d, port%d\n\033[0m",
					 fn_name, 0x15af, chn, port);

	if (chn > 1 || *(u8 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870 + 0x30c) != 1) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
						 fn_name, 0x15c5, chn);
		return 0xa0078001;
	}

	if (port > 3) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid port id: %d.\n\033[0m",
						 fn_name, 0x15bf, port);
		return 0xa0078002;
	}

	entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870 + port * 0xb8;
	src = (u32 *)(entry + 0xb4);
	crop[0] = src[0];
	crop[1] = src[1];

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \nchannel %d, port%d, getportcrop(%d,%d,%d,%d)\n\033[0m",
					 fn_name, 0x15ba, chn, port,
					 ((u16 *)crop)[0], ((u16 *)crop)[1],
					 ((u16 *)crop)[2], ((u16 *)crop)[3]);
	return 0;
}

/*
 * Set the show position of an output port from pos (x, y, w, h as u16). x and
 * y are rounded up to even, w and h are rounded down to a multiple of 8. The
 * result of mi_sys_SetOutputPortBufClearConf is returned. An invalid or
 * closed channel returns 0xa0078001, a port above 3 returns 0xa0078002.
 */
u32 MI_VPE_IMPL_SetPortShowPosition(u32 chn, u32 port, u32 *pos)
{
	static const char fn_name[] = "MI_VPE_IMPL_SetPortShowPosition";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c";
	const u16 *src = (const u16 *)pos;
	u8 *entry, *rec;
	struct semaphore *sem;
	int ret;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl%d, port%d, PositionInfo(%u,%u,%u,%u)\n\033[0m",
					 fn_name, 0x15d0, chn, port, (s16)src[0],
					 (s16)src[1], (s16)src[2], (s16)src[3]);

	if (chn > 1 || ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] != 1) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn%d, not supported\n\033[0m",
						 fn_name, 0x15ed, chn);
		return 0xa0078001;
	}

	if (port > 3) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: port%d, not supported\n\033[0m",
						 fn_name, 0x15e7, port);
		return 0xa0078002;
	}

	entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
	sem = (struct semaphore *)(entry + 0x478);
	down(sem);
	rec = entry + 0xb8 + port * 0xb8;
	*(u16 *)(rec + 0x18) = (src[0] + 1) & 0xfffe;
	*(u16 *)(rec + 0x1a) = (src[1] + 1) & 0xfffe;
	*(u16 *)(rec + 0x1c) = src[2] & 0xfff8;
	*(u16 *)(rec + 0x1e) = src[3] & 0xfff8;
	ret = mi_sys_SetOutputPortBufClearConf(*(void **)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x10), chn, port, 1);
	up(sem);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", fn_name, 0x15e2);

	return ret;
}

/*
 * Copy the show position (four u16: x, y, w, h, as the log shows them) of a
 * port into out. The channel id is checked first (0xa0078001), then the port
 * id (0xa0078002); the copy is made under the channel semaphore.
 */
u32 MI_VPE_IMPL_GetPortShowPosition(u32 chn, u32 port, u32 *out)
{
	static const char fn_name[] = "MI_VPE_IMPL_GetPortShowPosition";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c";
	u8 *entry;
	struct semaphore *sem;
	u32 *src;
	u16 *pos;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl%d, port%d\n\033[0m",
					 fn_name, 0x15f7, chn, port);

	if (chn > 1 || ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] != 1) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid channel id: %d.\n\033[0m",
						 fn_name, 0x1610, chn);
		return 0xa0078001;
	}

	if (port > 3) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid port id: %d.\n\033[0m",
						 fn_name, 0x160a, port);
		return 0xa0078002;
	}

	entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
	sem = (struct semaphore *)(entry + 0x478);
	down(sem);
	src = (u32 *)(entry + port * 0xb8 + 0xd0);
	out[0] = src[0];
	out[1] = src[1];
	up(sem);

	pos = (u16 *)out;
	if (MI_DEVICE_GetDebugLevel() < 4 &&
	    !MI_DEVICE_IsDebugFuncMatch(fn_name) &&
	    !MI_DEVICE_IsDebugFileMatch(file_name))
		return 0;
	MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \nchannel %d, port%d, getportcrop(%d,%d,%d,%d)\n\033[0m",
				 fn_name, 0x1605, chn, port, pos[0], pos[1], pos[2], pos[3]);
	return 0;
}

/*
 * Skip frames on an open channel. Under the channel semaphore, the start of
 * the skip range (entry+0x7ac) takes the running value at block+0x12cc and
 * the end (entry+0x7b0) is that value plus skip_num. An invalid or closed
 * channel returns 0xa0078001.
 */
u32 MI_VPE_IMPL_SkipFrame(u32 chn, u32 skip_num)
{
	static const char fn_name[] = "MI_VPE_IMPL_SkipFrame";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vpe/../../../impl/vpe/mi_vpe_impl.c";
	u8 *entry;
	struct semaphore *sem;
	u32 base;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchnl%d, SkipFrameNum %d \n\033[0m",
					 fn_name, 0x161b, chn, skip_num);

	if (chn < 2) {
		entry = ((u8 *)((char *)mi_vpe_bss + 0x210)) + chn * 0x870;
		if (*(u8 *)(entry + 0x30c) == 1) {
			sem = (struct semaphore *)(entry + 0x478);
			down(sem);
			base = *(u32 *)(((u8 *)((char *)mi_vpe_bss + 0x210)) + 0x12cc);
			*(u32 *)(entry + 0x7b0) = skip_num + base;
			*(u32 *)(entry + 0x7ac) = base;
			up(sem);

			if (MI_DEVICE_GetDebugLevel() > 3 ||
			    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
			    MI_DEVICE_IsDebugFileMatch(file_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
							 fn_name, 0x1627);
			return 0;
		}
	}

	if (MI_DEVICE_GetDebugLevel() != 0 ||
	    MI_DEVICE_IsDebugFuncMatch(fn_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn%d, not supported\n\033[0m",
					 fn_name, 0x162c, chn);
	return 0xa0078001;
}

/*
 * Handler of the "skipframe" proc command (argv: channel, frame count). The
 * first two argument words are passed back to the print callback; arg3 is
 * only printed as the argument count on a usage error. Returns 0, or
 * 0xa0078008 on any rejected input.
 *
 * Vendor slip, kept: the usage text is copied from the portenable command.
 */
int _MI_VPE_DebugSkipFrame(mi_vpe_dump_fn print, void *arg2, u32 arg3,
			   u32 argc, char **argv, u32 *pstDevInfo)
{
	u8 chn;
	u8 skip;

	if (*pstDevInfo != MI_VPE_DEV_MAGIC) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugSkipFrame", 0xeaa,
		       "pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__");
		BUG();
	}

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VPE_IMPL_C_FILE,
		       "_MI_VPE_DebugSkipFrame", 0xeab,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	if (argc < 3) {
		print((void *)print, arg2, "Unsupport command count: %d.\n",
		      argc);
		print((void *)print, arg2,
		      "VPE set portenable, channel port bEnable\n");
		return 0xa0078008;
	}

	chn = simple_strtoul(argv[1], NULL, 10);
	skip = simple_strtoul(argv[2], NULL, 10);

	if (chn < 2 && ((u8 *)((char *)mi_vpe_bss + 0x210))[chn * 0x870 + 0x30c] == 1) {
		MI_VPE_IMPL_SkipFrame(chn, skip);
		print((void *)print, arg2, "ChanID %d skip Frame %d \r\n", chn,
		      skip);
		return 0;
	}

	print((void *)print, arg2,
	      "channelID[%d] is not Supported or not Create.\n", chn);
	return 0xa0078008;
}

/* No result of proc_mkdir() or proc_create_data() is checked. */
int __init init_module(void)
{
	struct proc_dir_entry **dir =
		(struct proc_dir_entry **)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x98);

	INIT_LIST_HEAD((struct list_head *)((char *)((char *)&mi_vpe_data + 0x90)));

	*dir = proc_mkdir("mi_vpe",
			  (struct proc_dir_entry *)MI_DEVICE_GetProcModuleDir());
	(*(struct proc_dir_entry * *)((char *)mi_vpe_bss + 0x200)) = proc_create_data("debug_level", 0640, *dir,
				      &mi_device_number_ops,
				      ((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x8c);
	(*(struct proc_dir_entry * *)((char *)mi_vpe_bss + 0x204)) = proc_create_data("debug_file", 0640, *dir,
				      &mi_device_debug_file_ops, ((char *)((char *)mi_vpe_bss + 0x0)));
	(*(struct proc_dir_entry * *)((char *)mi_vpe_bss + 0x208)) = proc_create_data("debug_func", 0640, *dir,
				      &mi_device_debug_func_ops, ((char *)((char *)mi_vpe_bss + 0x100)));
	(*(struct proc_dir_entry * *)((char *)mi_vpe_bss + 0x20c)) = proc_create_data("module_version_file", 0640, *dir,
				      &mi_device_version_ops,
				      "Sigmastar Module version: project_commit.e95b2e40 sdk_commit.7b7bb9706 build_time.20200730093944");

	MI_COMMON_Print("module [%s] init\n", "vpe");

	return MI_DEVICE_Register((struct mi_device *)((char *)((char *)&mi_vpe_data + 0x90)));
}

void __exit cleanup_module(void)
{
	proc_remove((*(struct proc_dir_entry * *)((char *)mi_vpe_bss + 0x200)));
	proc_remove((*(struct proc_dir_entry * *)((char *)mi_vpe_bss + 0x204)));
	proc_remove((*(struct proc_dir_entry * *)((char *)mi_vpe_bss + 0x208)));
	proc_remove((*(struct proc_dir_entry * *)((char *)mi_vpe_bss + 0x20c)));
	proc_remove(*(struct proc_dir_entry **)(((u8 *)((char *)&mi_vpe_data + 0x0)) + 0x98));
	MI_DEVICE_Unregister((struct mi_device *)((char *)((char *)&mi_vpe_data + 0x90)));
}

module_param_string(debug_func, (char *)mi_vpe_bss + 0x100, 256, 0644);
module_param_string(debug_file, (char *)mi_vpe_bss, 256, 0644);
module_param_named(debug_level, mi_vpe_data.debug_level, uint, 0644);
module_param_named(scl_rotate_mirror_flip, *(bool *)(mi_vpe_bss + 0x2370), bool, 0644);
MODULE_PARM_DESC(scl_rotate_mirror_flip, "0 (sensor flip/mirror when rotate), 1 (scl port flip/mirror when rotate)");
module_param_named(scl_support_HWRING, mi_vpe_data.scl_support_HWRING, bool, 0644);
MODULE_PARM_DESC(scl_support_HWRING, "1 (scl does not support VENC HWRING), 1 (scl supports VENC HWRING)");
module_param_named(scl_support_realJPEIMI, mi_vpe_data.scl_support_realJPEIMI, bool, 0644);
MODULE_PARM_DESC(scl_support_realJPEIMI, "1 (scl does not support JPE IMI), 1 (scl supports JPE IMI)");
module_param_named(isp_support_realtime, mi_vpe_data.isp_support_realtime, bool, 0644);
MODULE_PARM_DESC(isp_support_realtime, "1 (isp does not support realtime), 1 (isp supports realtime)");
module_param_named(thread_priority, mi_vpe_data.thread_priority, int, 0644);
MODULE_PARM_DESC(thread_priority, "set vpe work thread priority");

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Sigmastar");
