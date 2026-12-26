// SPDX-License-Identifier: GPL-2.0
/*
 * mi_venc.ko for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * 4.9.84 module. Builds against OpenIPC's sigmastar-infinity6 kernel with
 * infinity6-ssc009a.config.
 *
 * "Stock" in the comments means SigmaStar's binary. "Vendor bug" comments mark
 * its faults; docs/infinity6-vendor-bugs.md lists them.
 *
 * Struct and field names are inferred from use. Unused members are unknown.
 */
#include <asm/unaligned.h>
#include <linux/atomic.h>
#include <linux/bug.h>
#include <linux/compiler.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/file.h>
#include <linux/fs.h>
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
#include <linux/random.h>
#include <linux/semaphore.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/timekeeping.h>
#include <linux/timer.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

#include "mi_common.h"

struct mi_device;

typedef void (*mi_venc_proc_printf_t)(void *, void *, const char *, ...);

extern const char *Chip_Get_Platform_Name(void);
extern u32 MI_COMMON_PollRelease(int *handle);
extern int MI_COMMON_Print(const char *fmt, ...);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *dir);
extern int MI_COMMON_WakeUpClient(void *arg1);
extern int MI_SYSCFG_GetMmapInfo(const char *name, void **info);
extern void MI_SYS_LOG_IMPL_PrintLog(const char *fmt, ...);
extern void cipher_sha_final(void *context);
extern void cipher_sha_init(void *context);
extern void cipher_sha_update(void *context);
extern u32 _MI_VENC_OnDumpDevAttr(int (*emit)(void *, ...), void *context, u32 device);
extern int MI_COMMON_GetPollNamedFd(u8 **ppoll, unsigned int (*get_flags)(void *), u32 arg3, const char *name, int *fd_out);
extern int mi_sys_DisableChannel(void *hMiSys, u32 chn);
extern u32 mi_sys_DisableInputPort(int *arg1, u32 arg2, u32 arg3, u32 arg4);
extern u32 mi_sys_EnableChannel(void *arg0, u32 arg1);
extern u32 mi_sys_EnableInputPort(int *arg1, u32 arg2, u32 arg3, u32 arg4);
extern int mi_sys_GetChnBufInfo(u8 *pstModDev, u32 u32ChnId, u8 *pstChnBufInfo);
extern u32 mi_sys_GetChnMMAConf(u32 arg0, u32 arg1, u32 arg2, u8 *buf, size_t len);
extern int mi_sys_GetCurPts(u64 *pts);
extern void mi_sys_NotifyWakeupISREvent(int *device, u32 pass, int arg3, int arg4);
extern int mi_sys_PrivateDevChnHeapAlloc(u32 module, u32 dev, u32 chn, const char *name, u32 size, u64 *phyAddr, u8 flag);
extern u32 mi_sys_PrivateDevChnHeapFree(int arg0, int arg1, int arg2, u32 arg3, u32 arg4, u32 arg5);
extern int mi_sys_RegistCommand(const char *name, u32 arg1, void *handler, void *handle);
extern void *mi_sys_RegisterDev(void *dev_info, void *arg1, void *proc_ops, struct proc_dir_entry *dir);
extern int mi_sys_RingPool_AppendTailContentTailRecord(void *pool, u32 arg2, u32 arg3, void *record);
extern u32 mi_sys_RingPool_CancelUnFinishedTailRecord(int *arg1, int arg2, u32 arg3);
extern int mi_sys_RingPool_Create(u32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 *arg5, u32 *arg6);
extern u32 mi_sys_RingPool_Destroy(u32 arg0, u32 arg1, u32 arg2, u32 *pool);
extern u32 mi_sys_RingPool_EnsureTailSpaceInISR(int *pool, u8 *out, u32 arg3);
extern int mi_sys_RingPool_EnsureTailSpaceTimeout(int *arg1, int arg2, u32 arg3, u32 arg4);
extern int mi_sys_RingPool_GetHeadRecordTimeout(int *arg1, int arg2, u32 arg3, int arg4);
extern u32 mi_sys_RingPool_GetRingPoolTotalSpace(int *pool, u8 *out, u32 arg3);
extern u32 mi_sys_RingPool_ReleaseHeadRecord(void *arg1, int arg2);
extern u32 mi_sys_RingPool_ReleaseTailRecord(int *pool, int from_isr, u32 arg3);
extern u32 mi_sys_Ringpool_GetRecordTotalNum(int *pool, int from_isr, int *count);
extern u32 mi_sys_Ringpool_GetRecordUnreadNum(void *pool, int from_isr, u32 *count);
extern u32 mi_sys_SetInputPortBufExtConf(int *handle, u32 channel, u32 port, u16 *config);
extern int mi_sys_UnRegisterDev(void *handle);
extern int mi_sys_UnVmap(void *pVirtAddr);
extern int mi_sys_VFlushInvCache(u32 arg0, u32 arg1);
extern void *mi_sys_Vmap(u64 phyAddr, u32 u32Size, u32 bCache);
extern int msys_read_uuid(u64 *udid);

int MI_VENC_GetChnDevid(u32 channel, u32 *devid);
u32 MI_VENC_SetModParam(u32 *param);
u32 MI_VENC_GetModParam(void);
u32 MI_VENC_CreateChn(u32 channel, const void *attr);
u32 MI_VENC_DestroyChn(u32 channel);
u32 MI_VENC_ResetChn(u32 channel);
u32 MI_VENC_StartRecvPic(u32 channel);
u32 MI_VENC_StartRecvPicEx(u32 channel, const u32 *params);
u32 MI_VENC_StopRecvPic(u32 channel);
u32 MI_VENC_Query(u32 channel, void *status);
u32 MI_VENC_SetChnAttr(u32 channel, const void *attr);
u32 MI_VENC_GetChnAttr(u32 channel, void *attr);
u32 MI_VENC_ReleaseStream(u32 channel, void *stream);
u32 MI_VENC_InsertUserData(u32 channel, u32 data, u32 length);
u32 MI_VENC_SetMaxStreamCnt(u32 channel, u32 count);
u32 MI_VENC_GetMaxStreamCnt(u32 channel, u32 *count);
u32 MI_VENC_RequestIdr(u32 channel, u8 enable);
u32 MI_VENC_EnableIdr(u32 channel, u8 enable);
u32 MI_VENC_SetH264IdrPicId(u32 channel, const u32 *in);
int MI_VENC_GetH264IdrPicId(u32 channel, u32 *out);
u32 MI_VENC_GetFd(u32 channel);
int MI_VENC_CloseFd(u32 fd);
u32 MI_VENC_SetRoiCfg(u32 channel, u32 *input);
u32 MI_VENC_GetRoiCfg(u32 channel, u32 index, u32 *output);
u32 MI_VENC_SetRoiBgFrameRate(u32 channel, const u32 *in);
int MI_VENC_GetRoiBgFrameRate(u32 chn, u32 *out);
u32 MI_VENC_SetH264SliceSplit(u32 channel, const u32 *in);
int MI_VENC_GetH264SliceSplit(u32 chn, u32 *out);
u32 MI_VENC_SetH264InterPred(u32 chn, const u32 *attr);
u32 MI_VENC_GetH264InterPred(u32 channel, u32 *arg2);
u32 MI_VENC_SetH264IntraPred(u32 chn, const u32 *attr);
u32 MI_VENC_GetH264IntraPred(u32 channel, u32 *output);
u32 MI_VENC_SetH264Trans(u32 channel, u32 *input);
int MI_VENC_GetH264Trans(u32 chn, u32 *out);
u32 MI_VENC_SetH264Entropy(u32 channel, const u32 *in);
int MI_VENC_GetH264Entropy(u32 chn, u32 *out);
u32 MI_VENC_SetH264Dblk(u32 chn, const u32 *attr);
int MI_VENC_GetH264Dblk(u32 channel, u32 *output);
u32 MI_VENC_SetH264Vui(u32 channel, u32 *input);
u32 MI_VENC_GetH264Vui(u32 channel, u32 *output);
u32 MI_VENC_SetH265SliceSplit(u32 channel, const u32 *in);
int MI_VENC_GetH265SliceSplit(u32 chn, u32 *out);
u32 MI_VENC_SetH265InterPred(u32 channel, u32 *input);
u32 MI_VENC_GetH265InterPred(u32 channel, u32 *arg2);
u32 MI_VENC_SetH265IntraPred(u32 channel, u32 *input);
u32 MI_VENC_GetH265IntraPred(u32 channel, u32 *output);
u32 MI_VENC_SetH265Trans(u32 channel, u32 *input);
int MI_VENC_GetH265Trans(u32 channel, u32 *output);
u32 MI_VENC_SetH265Dblk(u32 chn, const u32 *attr);
u32 MI_VENC_GetH265Dblk(u32 channel, u32 *output);
u32 MI_VENC_SetH265Vui(u32 channel, const void *param);
u32 MI_VENC_GetH265Vui(u32 channel, u32 *output);
u32 MI_VENC_SetJpegParam(u32 channel, const void *param);
u32 MI_VENC_GetJpegParam(u32 channel, void *param);
u32 MI_VENC_SetRcParam(u32 channel, const void *param);
u32 MI_VENC_GetRcParam(u32 channel, u32 *output);
u32 MI_VENC_SetRefParam(u32 chn, const u32 *attr);
u32 MI_VENC_GetRefParam(u32 channel, u32 *output);
u32 MI_VENC_SetCrop(u32 channel, u32 *input);
u32 MI_VENC_GetCrop(u32 channel, u32 *output);
u32 MI_VENC_SetFrameLostStrategy(u32 channel, u32 *input);
u32 MI_VENC_GetFrameLostStrategy(u32 channel, u32 *output);
u32 MI_VENC_SetSuperFrameCfg(u32 channel, u32 *input);
u32 MI_VENC_GetSuperFrameCfg(u32 channel, u32 *output);
u32 MI_VENC_SetRcPriority(u32 channel, const u32 *priority);
int MI_VENC_GetRcPriority(u32 channel, u32 *out);
u32 _MI_VENC_ParseNalu(u32 *stream, const u8 *data);
u32 mi_venc_get_stream_0001187c(u32 channel, u32 *stream);
int MI_VENC_GetStream(u32 channel, u32 *stream, int timeout_ms);
u32 MI_VENC_IOCTL_RingPool_GetFreeSpace(void);
u32 MI_VENC_IOCTL_RingPool_AppendTailRecord(void);
u32 MI_VENC_IOCTL_RingPool_UnFinishTailRecord(void);
u32 MI_VENC_IOCTL_RingPool_ReleaseHeadRecord(u8 *ctx, void **pool);
int MI_VENC_IOCTL_RingPool_GetHeadRecord(u8 *ctx, u32 *info);
u32 MI_VENC_IOCTL_RingPool_GetRingPoolInfo(u8 *ctx, u32 *ring_pool_info);
u32 MI_VENC_IOCTL_GetModParam(u8 *ctx, void *param);
u32 MI_VENC_IOCTL_SetModParam(u8 *ctx, void *param);
void mi_venc_process_exit(int *ctx);
void mi_venc_process_init(int *ctx);
u32 MI_DEVICE_WrapperFunction(u32 cmd);
u32 MI_DEVICE_GetDebugLevel(void);
bool MI_DEVICE_IsDebugFileMatch(const char *path);
bool MI_DEVICE_IsDebugFuncMatch(const char *name);
int MI_VENC_IOCTL_GetRingPoolHandle(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_GetChnDevid(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_GetRcPriority(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetRcPriority(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_GetSuperFrameCfg(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetSuperFrameCfg(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_GetFrameLostStrategy(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_SetFrameLostStrategy(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetCrop(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetCrop(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_GetRefParam(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_SetRefParam(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetRcParam(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_SetRcParam(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetJpegParam(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetJpegParam(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetH265Vui(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetH265Vui(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetH265Dblk(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetH265Dblk(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetH265Trans(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetH265Trans(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetH265IntraPred(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetH265IntraPred(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetH265InterPred(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetH265InterPred(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_GetH265SliceSplit(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetH265SliceSplit(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetH264Vui(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetH264Vui(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetH264Dblk(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetH264Dblk(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetH264Entropy(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetH264Entropy(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetH264Trans(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetH264Trans(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetH264IntraPred(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetH264IntraPred(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetH264InterPred(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetH264InterPred(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetH264SliceSplit(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetH264SliceSplit(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_GetRoiBgFrameRate(u32 *context, u32 *args);
int MI_VENC_IOCTL_SetRoiBgFrameRate(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetRoiCfg(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_SetRoiCfg(u32 *context, u32 *args);
int MI_VENC_IOCTL_CloseFd(u32 *context, u32 *args);
int MI_VENC_IOCTL_GetFd(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_GetH264IdrPicId(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_SetH264IdrPicId(u32 *context, u32 *args);
int MI_VENC_IOCTL_EnableIdr(u32 *context, u32 *args, u32 reserved);
int MI_VENC_IOCTL_RequestIdr(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_GetMaxStreamCnt(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_SetMaxStreamCnt(u32 *context, u32 *args);
int MI_VENC_IOCTL_InsertUserData(u32 *context, u32 *args);
int MI_VENC_IOCTL_ReleaseStream(u32 *context, u32 *args, u32 reserved);
int MI_VENC_IOCTL_GetStream(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_GetChnAttr(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_SetChnAttr(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_Query(u32 *context, u32 *args);
int MI_VENC_IOCTL_StopRecvPic(u32 *context, u32 *args);
int MI_VENC_IOCTL_StartRecvPicEx(u32 *context, u32 *args);
int MI_VENC_IOCTL_StartRecvPic(u32 *context, u32 *args);
u32 MI_VENC_IOCTL_ResetChn(u32 *context, u32 *args);
int MI_VENC_IOCTL_DestroyChn(u32 *context, u32 *args);
int MI_VENC_IOCTL_CreateChn(u32 *context, u32 *args);
u32 MI_DEVICE_Instance(void);
u32 MI_DEVICE_GetSelfDir(void);
int MI_VENC_RequestIrq(unsigned int irq, irq_handler_t handler, const char *name, void *dev);
int MI_VENC_FreeIrq(unsigned int irq, void *dev_id);
int MHAL_VENC_DummyCreateDevice(void *arg1, u32 *arg2);
int MHAL_VENC_DummyDestroyDevice(int arg1);
u32 MHAL_VENC_DummyCreateInstance(u32 *instances, u32 **instance_out);
int MHAL_VENC_DummyDestroyInstance(void *arg1);
int MHAL_VENC_DummyQueryBufSize(void *arg1, void *arg2);
u32 MHAL_VENC_DummySetParam(int handle, u32 command, u32 *param);
int MHAL_VENC_DummyCheckEncodeArgs(void *instance, void *args);
int MHAL_VENC_DummyEncodeDone(u32 *arg1, void *arg2);
u32 MHAL_VENC_DummyIsrProc(void *device);
int MHAL_VENC_DummyMapBuffers(void *buffer, void **first, void **second);
u32 MHAL_VENC_DummyGetDevConfig(int arg1, u32 command, u32 *config);
u32 MHAL_VENC_DummyGetParam(int handle, u32 command, u32 *param);
int MHAL_VENC_DummyEncodeOneFrame(void *instance, void *args);
int MHAL_VENC_DummyMfeEncodeOneFrame(void *instance, void *args);
int MHAL_VENC_DummyMheEncodeOneFrame(void *instance, void *args);
int MHAL_VENC_DummyJpegEncodeOneFrame(void *instance, void *args);
u32 MHAL_VENC_DummyWaitCmdQ(void);
void InitKernelEnv(void);
struct file *OpenFile(const char *path, int flags, u16 mode);
ssize_t ReadFile(struct file *file, char __user *buffer, size_t count);
ssize_t WriteFile(struct file *file, const char __user *buffer, size_t count);
int CloseFile(struct file *file);
u32 GetFileAttr(struct file *file, u32 *size);
void mi_venc_InitSw(u32 *state, u32 arg2, u32 arg3, u32 arg4, u32 arg5);
void mi_venc_ResetSw(void *state);
void mi_venc_RecSwStart(u8 *state, u32 channel);
u8 mi_venc_RecSwEnd(u8 *state, u32 channel, u32 amount);
void mi_venc_PrintHex(const char *label, const u8 *buf, int len);
void MI_VENC_VAT_CheckSum(u32 *checksum, u32 arg2, u32 arg3, u32 arg4, u32 arg5);
int MI_VENC_VAT_RBSPtoEBSP(int output, u8 *input, int length);
u32 MI_VENC_VAT_SetCustomID(u32 value_low, u32 value_high);
int MI_VENC_VAT_GetCFDOffset(u8 *data, u32 length);
int MI_VENC_VAT_GetAntiTamperBytes(u64 phys, u32 size, u8 *out);
void _MI_VENC_ReportDevFps(const u8 *stats, u8 *report);
void _MI_VENC_ReportChnFps(const u8 *stats, int channel);
void _MI_VENC_ReportDevUtil(const u8 *stats, u8 *report);
u32 _MI_VENC_OnBindOutputPort(void);
int _MI_VENC_OnUnBindOutputPort(void);
u32 _MI_VENC_OnDumpDevAttr(int (*emit)(void *, ...), void *context, u32 device);
u32 _MI_VENC_OnDumpChannelAttr(int (*emit)(void *, ...), void *context, int device);
u32 _MI_VENC_OnHelp(int (*emit)(void *, ...), void *context, u32 device, u32 arg4);
u32 _MI_VENC_OnDumpInputPortAttr(int (*emit)(void *, ...), void *context, int device);
u32 _MI_VENC_DequeueOutputTask(void);
u32 _MI_VENC_CheckOutputTaskStatus(void);
void mi_venc_worker_thread_timeout_monitor(unsigned long data);
int _MI_VENC_OnBindInputPort(void *arg1, u32 *input, u32 *output, void *arg4);
int _MI_VENC_OnUnBindInputPort(void *context, u32 *input, u32 *output);
u32 _MI_VENC_OnGetInputPortBindCapability(u32 arg1, void *port, u32 *peer, void *caps);
u32 _MI_VENC_OnPreProcessInputTask(void *arg1, u32 *task, u8 *buf);
unsigned int _MI_VENC_IMPL_PollFdState(void *poll);
void mi_venc_wake_up_client(void *channel);
u32 _MI_VENC_FreeChnMemory(void *context);
u32 _MI_VENC_NeedIndividualWorkThread(void *arg1, u32 *arg2, void *arg3);
u32 _MI_VENC_MappingModType(u32 type);
u32 _MI_VENC_ValidateResolution(u32 *attr, u8 *device);
int _MI_VENC_GetDevIdByCodecType(int codec_type, u32 *dev_id);
int _MI_VENC_OnGetOutputPortBindCapability(void *arg1, void *arg2, void *arg3, u32 *caps);
void _MI_VENC_IMPL_ReleaseFd(void *poll);
bool mi_venc_ProcIsHelp(char *arg);
int mi_venc_ProcCmd(mi_venc_proc_printf_t print, void *arg2, u32 dev, u32 argc, char **argv, const void *command, int *value, int min, int max, const char *usage);
int _MI_VENC_ProcFrameCnt(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv);
int _MI_VENC_ProcShowAll(mi_venc_proc_printf_t print, void *arg2, u32 dev, u32 argc, char **argv);
int _MI_VENC_ProcEnCmdq(mi_venc_proc_printf_t print, void *seq, u32 device, u32 argc, char **argv);
int _MI_VENC_ProcEnIrq(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv, void *dev_info);
int _MI_VENC_ProcDbgLevel(mi_venc_proc_printf_t print, void *arg2, u32 dev, u32 argc, char **argv);
int _MI_VENC_ProcDmsg(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv);
int _MI_VENC_ProcEnableRunSh(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv);
int _MI_VENC_ProcDumpOut(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv);
int _MI_VENC_ProcDumpInBig(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv);
int _MI_VENC_ProcDumpIn(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv);
int _MI_VENC_ProcDropStream(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv);
int _MI_VENC_ProcEnRecordTime(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv);
int _MI_VENC_ProcEnableRecover(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv);
int _MI_VENC_MapMemToFile(const char *path, const char __user *address, u32 size);
int _MI_VENC_ProcDumpDram(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv);
void _MI_VENC_ProcessTaskDone(int channel, u32 *input, u8 *result);
u32 MHAL_VENC_CreateDevice(void *device, u32 type, u32 arg3, void *arg4, void *arg5, void *arg6);
u32 MHAL_VENC_DestroyDevice(void *device, u32 type);
u32 MHAL_VENC_GetDevConfig(void *device, u32 type, u32 arg3, void *arg4);
int _MI_VENC_CreateDevice(u32 dev_id, int codec_type);
u32 MHAL_VENC_CreateInstance(void *ops, void *arg, void **instance);
u32 MHAL_VENC_DestroyInstance(void *channel);
u32 MHAL_VENC_QueryBufSize(void *channel, void *buf_info);
int _MI_VENC_AllocBuf(void *channel);
u32 MHAL_VENC_SetParam(void *channel, u32 param, void *value);
u32 _MI_VENC_InsertAntiTamperData(void *channel);
u32 _MI_VENC_SetMaxResolution(void *channel, u32 *attr);
u32 _MI_VENC_SetRoiCfg(void *channel, u32 index);
u32 MHAL_VENC_GetParam(void *channel, u32 param, void *value);
u32 _MI_VENC_OnDumpOutPortAttr(int (*emit)(void *, ...), void *context, int device);
int _MI_VENC_AbortFrame(void *channel, void *frame, int jpeg, u8 *reencode);
u32 _MI_VENC_ConvertRc(u8 *channel, u32 *input, u32 *output);
u32 _MI_VENC_ConfigInstance(u8 *channel, u32 *attr);
u32 _MI_VENC_GetRoiCfg(void *channel, u32 *config);
u32 MHAL_VENC_GetEngStatus(void *device, u32 type, void *status);
u32 MHAL_VENC_CheckInstanceStatus(void *channel, void *status);
u32 _MI_VENC_CheckInputTaskStatus(void *arg1, u32 *task, u32 MillsecAfterTaskEnqueued);
u32 MHAL_VENC_EncodeCancel(void *channel);
u32 MHAL_VENC_EncodeOneFrame(void *channel, void *frame);
u32 MHAL_VENC_EncodeAddOutBuff(void *device, u32 type, void *buffer);
u32 MHAL_VENC_WaitCmdQ(void *device, void *arg2);
u32 _MI_VENC_BarrierInputTask(void *arg, int channel);
u32 MHAL_VENC_IsrProc(void *device, u32 type);
irqreturn_t VENC_IP_ISR(int irq, void *cookie);
int MHAL_VENC_EncDone(u8 *channel, u8 *info);
u32 _MI_VENC_DequeueInputTask(void *arg1, u32 *task);
int MI_VENC_IMPL_CreateChn(u32 channel, u32 *attr);
u32 MI_VENC_IMPL_ResetChn(u32 channel);
int MI_VENC_IMPL_StartRecvPicEx(int channel, u32 *params);
int MI_VENC_IMPL_StartRecvPic(int channel);
int MI_VENC_IMPL_StopRecvPic(u32 channel);
int MI_VENC_IMPL_DestroyChn(u32 channel);
u32 _MI_VENC_EnqueueInputTask(void *arg1, u32 *task);
u32 MI_VENC_IMPL_Query(int channel, u32 *query);
u32 MI_VENC_IMPL_SetChnAttr(int channel, u32 *attr);
u32 MI_VENC_IMPL_GetChnAttr(int channel, void *attr);
int MI_VENC_IMPL_GetStream(u32 channel, u32 *stream, u32 timeout);
int MI_VENC_IMPL_ReleaseStream(u32 channel, u32 *stream);
int MI_VENC_IMPL_InsertUserData(u32 channel, u32 data, u32 length);
u32 MI_VENC_IMPL_SetMaxStreamCnt(int channel, u32 max_stream_count);
u32 MI_VENC_IMPL_GetMaxStreamCnt(int channel, u32 *count);
int MI_VENC_IMPL_RequestIdr(u32 channel, u8 enable);
int MI_VENC_IMPL_EnableIdr(int channel, u8 enable);
u32 MI_VENC_IMPL_SetH264IdrPicId(u32 channel, void *id);
u32 MI_VENC_IMPL_GetH264IdrPicId(u32 channel, void *id);
int MI_VENC_IMPL_GetFd(u32 channel);
int MI_VENC_IMPL_CloseFd(u32 channel);
int _MI_VENC_DestroyDevice(u32 dev_id);
void MI_VENC_IMPL_Init(void);
void MI_VENC_IMPL_DeInit(void);
int MI_VENC_IMPL_GetRingPoolHandle(int channel, int *handle);
u32 MI_VENC_IMPL_SetRoiCfg(int channel, u32 *config);
int MI_VENC_IMPL_GetRoiCfg(u32 channel, u32 index, u32 *args);
int MI_VENC_IMPL_SetRoiBgFrameRate(u32 channel, u32 *args);
u32 MI_VENC_IMPL_GetRoiBgFrameRate(int channel, u32 *rate);
int MI_VENC_IMPL_SetH264SliceSplit(u32 channel, u32 *args);
u32 MI_VENC_IMPL_GetH264SliceSplit(int channel, u8 *split);
u32 MI_VENC_IMPL_SetH264InterPred(int channel, u32 *input);
u32 MI_VENC_IMPL_GetH264InterPred(int channel, u8 *pred);
u32 MI_VENC_IMPL_SetH264IntraPred(int channel, u8 *pred);
int MI_VENC_IMPL_GetH264IntraPred(u32 channel, u32 *pred);
int MI_VENC_IMPL_SetH264Trans(u32 channel, u32 *input);
int MI_VENC_IMPL_GetH264Trans(u32 channel, u32 *trans);
int MI_VENC_IMPL_SetH264Entropy(u32 channel, u32 *entropy);
int MI_VENC_IMPL_GetH264Entropy(u32 channel, u32 *args);
int MI_VENC_IMPL_SetH264Dblk(u32 channel, u32 *args);
int MI_VENC_IMPL_GetH264Dblk(u32 channel, u32 *args);
int MI_VENC_IMPL_SetH264Vui(u32 channel, u32 *vui);
int MI_VENC_IMPL_GetH264Vui(u32 channel, u32 *vui);
int MI_VENC_IMPL_SetH265SliceSplit(u32 channel, u32 *args);
u32 MI_VENC_IMPL_GetH265SliceSplit(int channel, u8 *split);
int MI_VENC_IMPL_SetH265InterPred(u32 channel, u32 *pred);
int MI_VENC_IMPL_GetH265InterPred(u32 channel, u32 *pred);
int MI_VENC_IMPL_SetH265IntraPred(u32 channel, u32 *pred);
int MI_VENC_IMPL_GetH265IntraPred(u32 channel, u32 *pred);
int MI_VENC_IMPL_SetH265Trans(u32 channel, u32 *trans);
int MI_VENC_IMPL_GetH265Trans(u32 channel, u32 *trans);
int MI_VENC_IMPL_SetH265Dblk(u32 channel, u32 *dblk);
int MI_VENC_IMPL_GetH265Dblk(u32 channel, u32 *args);
int MI_VENC_IMPL_SetH265Vui(u32 channel, u32 *vui);
int MI_VENC_IMPL_GetH265Vui(u32 channel, u32 *vui);
int MI_VENC_IMPL_SetJpegParam(u32 channel, u32 *param);
int MI_VENC_IMPL_GetJpegParam(u32 channel, u32 *param);
u32 MI_VENC_IMPL_SetRcParam(int channel, u32 *param);
int MI_VENC_IMPL_GetRcParam(u32 channel, u32 *param);
u32 MI_VENC_IMPL_SetModParam(void);
u32 MI_VENC_IMPL_GetModParam(void);
u32 MI_VENC_IMPL_SetRefParam(int channel, u32 *param);
u32 MI_VENC_IMPL_GetRefParam(int channel, u32 *param);
int MI_VENC_IMPL_SetCrop(u32 channel, void *crop);
int MI_VENC_IMPL_GetCrop(u32 channel, void *crop);
u32 MI_VENC_IMPL_SetFrameLostStrategy(int channel, u32 *input);
u32 MI_VENC_IMPL_GetFrameLostStrategy(int channel, u32 *strategy);
int MI_VENC_IMPL_SetSuperFrameCfg(u32 channel, u32 *config);
u32 MI_VENC_IMPL_GetSuperFrameCfg(int channel, u32 *config);
int MI_VENC_IMPL_SetRcPriority(u32 channel, u32 *priority);
u32 MI_VENC_IMPL_GetRcPriority(int channel, u32 *priority);
u32 MI_VENC_IMPL_GetChnDevid(int channel, u32 *device_id);
int __init init_module(void);
void cleanup_module(void);
u32 _MI_VENC_SetRcParam(u8 *state, u32 *input);

static u8 mi_venc_bss[0xb4e0] __aligned(8);

/*
 * The initialised objects, one block so that it keeps the stock .data layout.
 * Members named after their offset had no symbol. The records in .bss have not
 * been typed; the functions reach them at their stock offsets.
 */
/* The core drivers in mhal.ko; this module only stores their addresses. */
#define MHAL_VENC_CORE(core) extern void \
	MHAL_##core##_CreateDevice(void), MHAL_##core##_DestroyDevice(void), \
	MHAL_##core##_GetDevConfig(void), MHAL_##core##_IsrProc(void), \
	MHAL_##core##_CreateInstance(void), MHAL_##core##_DestroyInstance(void), \
	MHAL_##core##_SetParam(void), MHAL_##core##_GetParam(void), \
	MHAL_##core##_EncodeOneFrame(void), MHAL_##core##_EncodeFrameDone(void), \
	MHAL_##core##_EncodeCancel(void), MHAL_##core##_EncodeAddOutBuff(void), \
	MHAL_##core##_QueryBufSize(void), MHAL_##core##_GetEngStatus(void), \
	MHAL_##core##_CheckInstanceStatus(void)
MHAL_VENC_CORE(JPE);
MHAL_VENC_CORE(MFE);
MHAL_VENC_CORE(MHE);

/* One command of the module's proc file; the handlers are elsewhere in this file. */
struct mi_venc_proc_cmd {
	const char *name;
	u32 argc;
	void *handler;
	void *entry;
};

static struct {
	struct mutex lock;                                /* 0x000 */
	mi_ioctl_fn ioctls[74];                           /* 0x024 */
	unsigned int debug_level;                         /* 0x14c */
	struct mi_device dev;                             /* 0x150 */
	int use_ring_ref;                                 /* 0x178 */
	int frm_lost_win;                                 /* 0x17c */
	int discard_max_cnt;                              /* 0x180 */
	int discard_dqp;                                  /* 0x184 */
	int discard_dqf;                                  /* 0x188 */
	int reencode_max_cnt;                             /* 0x18c */
	int reencode_dqp;                                 /* 0x190 */
	int reencode_dqf;                                 /* 0x194 */
	void *stDrvJpe[15];                               /* 0x198 */
	void *stDrvMfe[15];                               /* 0x1d4 */
	void *stDrvMhe[15];                               /* 0x210 */
	void *stDrvDummy[15];                             /* 0x24c */
	u8 custom_id[8];                                  /* 0x288 */
	u32 unknown_290;                                  /* 0x290 */
	u32 unknown_294;                                  /* 0x294 */
	u32 words_298[81];                                /* 0x298 */
	struct mi_venc_proc_cmd proc_cmds[14];            /* 0x3dc */
	bool VENC_support_HWRING;                         /* 0x4bc */
	bool VENC_support_JPEIMI;                         /* 0x4bd */
	int thread_priority;                              /* 0x4c0 */
} mi_venc_data = {
	.lock = __MUTEX_INITIALIZER(mi_venc_data.lock),
	.ioctls = {
		(mi_ioctl_fn)MI_VENC_IOCTL_SetModParam,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetModParam,
		(mi_ioctl_fn)MI_VENC_IOCTL_CreateChn,
		(mi_ioctl_fn)MI_VENC_IOCTL_DestroyChn,
		(mi_ioctl_fn)MI_VENC_IOCTL_ResetChn,
		(mi_ioctl_fn)MI_VENC_IOCTL_StartRecvPic,
		(mi_ioctl_fn)MI_VENC_IOCTL_StartRecvPicEx,
		(mi_ioctl_fn)MI_VENC_IOCTL_StopRecvPic,
		(mi_ioctl_fn)MI_VENC_IOCTL_Query,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetChnAttr,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetChnAttr,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetStream,
		(mi_ioctl_fn)MI_VENC_IOCTL_ReleaseStream,
		(mi_ioctl_fn)MI_VENC_IOCTL_InsertUserData,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetMaxStreamCnt,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetMaxStreamCnt,
		(mi_ioctl_fn)MI_VENC_IOCTL_RequestIdr,
		(mi_ioctl_fn)MI_VENC_IOCTL_EnableIdr,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetH264IdrPicId,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetH264IdrPicId,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetFd,
		(mi_ioctl_fn)MI_VENC_IOCTL_CloseFd,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetRoiCfg,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetRoiCfg,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetRoiBgFrameRate,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetRoiBgFrameRate,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetH264SliceSplit,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetH264SliceSplit,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetH264InterPred,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetH264InterPred,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetH264IntraPred,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetH264IntraPred,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetH264Trans,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetH264Trans,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetH264Entropy,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetH264Entropy,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetH264Dblk,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetH264Dblk,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetH264Vui,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetH264Vui,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetH265SliceSplit,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetH265SliceSplit,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetH265InterPred,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetH265InterPred,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetH265IntraPred,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetH265IntraPred,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetH265Trans,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetH265Trans,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetH265Dblk,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetH265Dblk,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetH265Vui,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetH265Vui,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetJpegParam,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetJpegParam,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetRcParam,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetRcParam,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetRefParam,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetRefParam,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetCrop,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetCrop,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetFrameLostStrategy,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetFrameLostStrategy,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetSuperFrameCfg,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetSuperFrameCfg,
		(mi_ioctl_fn)MI_VENC_IOCTL_SetRcPriority,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetRcPriority,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetChnDevid,
		(mi_ioctl_fn)MI_VENC_IOCTL_GetRingPoolHandle,
		(mi_ioctl_fn)MI_VENC_IOCTL_RingPool_GetRingPoolInfo,
		(mi_ioctl_fn)MI_VENC_IOCTL_RingPool_GetFreeSpace,
		(mi_ioctl_fn)MI_VENC_IOCTL_RingPool_GetHeadRecord,
		(mi_ioctl_fn)MI_VENC_IOCTL_RingPool_AppendTailRecord,
		(mi_ioctl_fn)MI_VENC_IOCTL_RingPool_UnFinishTailRecord,
		(mi_ioctl_fn)MI_VENC_IOCTL_RingPool_ReleaseHeadRecord,
	},
	.debug_level = 2,
	.dev = {
		.name = "venc",
		.ioctls = mi_venc_data.ioctls,
		.nr_ioctls = 74,
		.open = (void (*)(void *))mi_venc_process_init,
		.release = (void (*)(void *))mi_venc_process_exit,
	},
	.use_ring_ref = 0x1,
	.frm_lost_win = 0x6,
	.discard_max_cnt = 0x4,
	.discard_dqp = 0x4,
	.discard_dqf = 0x4,
	.reencode_max_cnt = 0x4,
	.reencode_dqp = 0x4,
	.reencode_dqf = 0x4,
	.stDrvJpe = {
		(void *)MHAL_JPE_CreateDevice,
		(void *)MHAL_JPE_DestroyDevice,
		(void *)MHAL_JPE_GetDevConfig,
		(void *)MHAL_JPE_IsrProc,
		(void *)MHAL_JPE_CreateInstance,
		(void *)MHAL_JPE_DestroyInstance,
		(void *)MHAL_JPE_SetParam,
		(void *)MHAL_JPE_GetParam,
		(void *)MHAL_JPE_EncodeOneFrame,
		(void *)MHAL_JPE_EncodeFrameDone,
		(void *)MHAL_JPE_EncodeCancel,
		(void *)MHAL_JPE_EncodeAddOutBuff,
		(void *)MHAL_JPE_QueryBufSize,
		(void *)MHAL_JPE_GetEngStatus,
		(void *)MHAL_JPE_CheckInstanceStatus,
	},
	.stDrvMfe = {
		(void *)MHAL_MFE_CreateDevice,
		(void *)MHAL_MFE_DestroyDevice,
		(void *)MHAL_MFE_GetDevConfig,
		(void *)MHAL_MFE_IsrProc,
		(void *)MHAL_MFE_CreateInstance,
		(void *)MHAL_MFE_DestroyInstance,
		(void *)MHAL_MFE_SetParam,
		(void *)MHAL_MFE_GetParam,
		(void *)MHAL_MFE_EncodeOneFrame,
		(void *)MHAL_MFE_EncodeFrameDone,
		(void *)MHAL_MFE_EncodeCancel,
		(void *)MHAL_MFE_EncodeAddOutBuff,
		(void *)MHAL_MFE_QueryBufSize,
		(void *)MHAL_MFE_GetEngStatus,
		(void *)MHAL_MFE_CheckInstanceStatus,
	},
	.stDrvMhe = {
		(void *)MHAL_MHE_CreateDevice,
		(void *)MHAL_MHE_DestroyDevice,
		(void *)MHAL_MHE_GetDevConfig,
		(void *)MHAL_MHE_IsrProc,
		(void *)MHAL_MHE_CreateInstance,
		(void *)MHAL_MHE_DestroyInstance,
		(void *)MHAL_MHE_SetParam,
		(void *)MHAL_MHE_GetParam,
		(void *)MHAL_MHE_EncodeOneFrame,
		(void *)MHAL_MHE_EncodeFrameDone,
		(void *)MHAL_MHE_EncodeCancel,
		(void *)MHAL_MHE_EncodeAddOutBuff,
		(void *)MHAL_MHE_QueryBufSize,
		(void *)MHAL_MHE_GetEngStatus,
		(void *)MHAL_MHE_CheckInstanceStatus,
	},
	.stDrvDummy = {
		(void *)MHAL_VENC_DummyCreateDevice,
		(void *)MHAL_VENC_DummyDestroyDevice,
		(void *)MHAL_VENC_DummyGetDevConfig,
		(void *)MHAL_VENC_DummyIsrProc,
		(void *)MHAL_VENC_DummyCreateInstance,
		(void *)MHAL_VENC_DummyDestroyInstance,
		(void *)MHAL_VENC_DummySetParam,
		(void *)MHAL_VENC_DummyGetParam,
		(void *)MHAL_VENC_DummyEncodeOneFrame,
		(void *)MHAL_VENC_DummyEncodeDone,
		NULL,
		NULL,
		(void *)MHAL_VENC_DummyQueryBufSize,
		NULL,
		NULL,
	},
	.custom_id = { 0xff, 0xff, 0xff, 0xff, 0xff },
	.unknown_290 = 0x1,
	.unknown_294 = 0x5,
	.words_298 = { [1] = 0x1, [38] = 0x1, [79] = 0x1 },
	.proc_cmds = {
		{ "dbg_level", 1, (void *)_MI_VENC_ProcDbgLevel,
		  mi_venc_bss + 0x9af4 /* pstProcDbgLevel */ },
		{ "en_irq", 1, (void *)_MI_VENC_ProcEnIrq,
		  mi_venc_bss + 0x9af0 /* pstProcEnIrq */ },
		{ "en_cmdq", 1, (void *)_MI_VENC_ProcEnCmdq,
		  mi_venc_bss + 0x9aec /* pstProcEnCmdq */ },
		{ "dump_in", 3, (void *)_MI_VENC_ProcDumpIn,
		  mi_venc_bss + 0xb4c4 /* pstProcDumpIn */ },
		{ "dump_in_big", 3, (void *)_MI_VENC_ProcDumpInBig,
		  mi_venc_bss + 0xb4c0 /* pstProcDumpInBig */ },
		{ "dump_out", 3, (void *)_MI_VENC_ProcDumpOut,
		  mi_venc_bss + 0x9afc /* pstProcDumpOut */ },
		{ "show_all", 1, (void *)_MI_VENC_ProcShowAll,
		  mi_venc_bss + 0x9ae8 /* pstProcShowAll */ },
		{ "dmsg", 2, (void *)_MI_VENC_ProcDmsg,
		  mi_venc_bss + 0x9af8 /* pstProcDmsg */ },
		{ "frame_cnt", 1, (void *)_MI_VENC_ProcFrameCnt,
		  mi_venc_bss + 0x9ae4 /* pstProcFrameCnt */ },
		{ "drop_stream", 2, (void *)_MI_VENC_ProcDropStream,
		  mi_venc_bss + 0xb4c8 /* pstProcDropStream */ },
		{ "dump_dram", 2, (void *)_MI_VENC_ProcDumpDram,
		  mi_venc_bss + 0xb4cc /* pstProcDumpDram */ },
		{ "run_sh", 2, (void *)_MI_VENC_ProcEnableRunSh,
		  mi_venc_bss + 0xb4dc /* pstProcEnableRunShellScirpt */ },
		{ "en_recover", 2, (void *)_MI_VENC_ProcEnableRecover,
		  mi_venc_bss + 0xb4d8 /* pstProcEnableRecover */ },
		{ "record_time", 2, (void *)_MI_VENC_ProcEnRecordTime,
		  mi_venc_bss + 0xb4d4 /* pstProcEnableRecordTime */ },
	},
	.VENC_support_HWRING = 1,
	.VENC_support_JPEIMI = 1,
	.thread_priority = 0x46,
};

_Static_assert(offsetof(typeof(mi_venc_data), lock) == 0x0, "lock");
_Static_assert(offsetof(typeof(mi_venc_data), ioctls) == 0x24, "ioctls");
_Static_assert(offsetof(typeof(mi_venc_data), debug_level) == 0x14c, "debug_level");
_Static_assert(offsetof(typeof(mi_venc_data), dev) == 0x150, "dev");
_Static_assert(offsetof(typeof(mi_venc_data), use_ring_ref) == 0x178, "use_ring_ref");
_Static_assert(offsetof(typeof(mi_venc_data), frm_lost_win) == 0x17c, "frm_lost_win");
_Static_assert(offsetof(typeof(mi_venc_data), discard_max_cnt) == 0x180, "discard_max_cnt");
_Static_assert(offsetof(typeof(mi_venc_data), discard_dqp) == 0x184, "discard_dqp");
_Static_assert(offsetof(typeof(mi_venc_data), discard_dqf) == 0x188, "discard_dqf");
_Static_assert(offsetof(typeof(mi_venc_data), reencode_max_cnt) == 0x18c, "reencode_max_cnt");
_Static_assert(offsetof(typeof(mi_venc_data), reencode_dqp) == 0x190, "reencode_dqp");
_Static_assert(offsetof(typeof(mi_venc_data), reencode_dqf) == 0x194, "reencode_dqf");
_Static_assert(offsetof(typeof(mi_venc_data), stDrvJpe) == 0x198, "stDrvJpe");
_Static_assert(offsetof(typeof(mi_venc_data), stDrvMfe) == 0x1d4, "stDrvMfe");
_Static_assert(offsetof(typeof(mi_venc_data), stDrvMhe) == 0x210, "stDrvMhe");
_Static_assert(offsetof(typeof(mi_venc_data), stDrvDummy) == 0x24c, "stDrvDummy");
_Static_assert(offsetof(typeof(mi_venc_data), custom_id) == 0x288, "custom_id");
_Static_assert(offsetof(typeof(mi_venc_data), unknown_290) == 0x290, "unknown_290");
_Static_assert(offsetof(typeof(mi_venc_data), unknown_294) == 0x294, "unknown_294");
_Static_assert(offsetof(typeof(mi_venc_data), words_298) == 0x298, "words_298");
_Static_assert(offsetof(typeof(mi_venc_data), proc_cmds) == 0x3dc, "proc_cmds");
_Static_assert(offsetof(typeof(mi_venc_data), VENC_support_HWRING) == 0x4bc, "VENC_support_HWRING");
_Static_assert(offsetof(typeof(mi_venc_data), VENC_support_JPEIMI) == 0x4bd, "VENC_support_JPEIMI");
_Static_assert(offsetof(typeof(mi_venc_data), thread_priority) == 0x4c0, "thread_priority");
_Static_assert(sizeof(mi_venc_data) == 0x4c4, "data");

/* The encoder cores: MFE (H.264), MHE (H.265) and JPE. */
static const struct mi_venc_dev_config {
	u32 mode;
	void *isr;
	u32 unknown;
	void **ops;
	const char *name;
	u32 clock;
} astMHalDevConfig[3] = {
	{ 3, (void *)VENC_IP_ISR, 0, mi_venc_data.stDrvMfe, "mfe0", 0xa21fe },
	{ 3, (void *)VENC_IP_ISR, 0, mi_venc_data.stDrvMhe, "mhe0", 0x839b6 },
	{ 3, (void *)VENC_IP_ISR, 0, mi_venc_data.stDrvJpe, "jpeg", 0x77880 },
};
/* The table is read as words. */
#define mi_venc_rodata_0878 ((const u32 *)astMHalDevConfig)

/* Per chip: which core takes each codec (2 H.264, 3 H.265, 4 JPEG). */
static const struct {
	const char *name;
	struct {
		u32 codec;
		u32 dev;
	} core[3];
} mi_venc_rodata_0a70[3] = {
	{ "I2m", { { 2, 1 }, { 3, 0 }, { 0, 0 } } },
	{ "I5", { { 0, 0 }, { 1, 0 }, { 2, 1 } } },
	{ "I6", { { 0, 0 }, { 1, 0 }, { 2, 1 } } },
};

/* Rate control parameter ids, indexed by codec type - 2. */
static const struct venc_codec {
	const char *name;
	u32 unknown;
	u32 rc_param;
} venc_codecs[3] = {
	{ "H264", 0x10, 0x80000001 },
	{ "H265", 0x10, 0x80010001 },
	{ "JPGE", 0x10, 0x80020002 },
};
#define mi_venc_rodata_1644 ((const u32 *)venc_codecs)

int MI_VENC_GetChnDevid(u32 channel, u32 *devid)
{
	u32 args[2] = { channel, 0 };
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	int result;

	if (!devid)
		return 0xa0022006;

	*devid = 0xffffffff;
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc0086942);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result)
		*devid = args[1];
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetChnDevid);

u32 MI_VENC_SetModParam(u32 *param)
{
	u32 args[3] = { 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	args[0] = param[0];
	args[1] = param[1];
	args[2] = param[2];
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40046900);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetModParam);

u32 MI_VENC_GetModParam(void)
{
    u32 context[4] = { 0 };
    u32 input[3] = { 0 };
    struct mutex *lock;
    u32 (*callback)(u32 *, u32 *);
    u32 result;

    callback = (void *)MI_DEVICE_WrapperFunction(0xc0046901);
    result = callback(context, input);
    lock = (struct mutex *)context[2];
    if (lock)
        mutex_unlock(lock);
    return result;
}

EXPORT_SYMBOL(MI_VENC_GetModParam);

u32 MI_VENC_CreateChn(u32 channel, const void *attr)
{
 u32 args[20];
 u32 context[4];
 u32 (*callback)(u32 *, u32 *);
 u32 result;
 u8 *state;

 if (!attr)
  return 0xa0022006;
 memset(args, 0, sizeof(args));
 args[0] = channel;
 memcpy(&args[1], attr, 0x4c);
 memset(context, 0, sizeof(context));
 callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40506902);
 result = callback(context, args);
 if (context[2])
  mutex_unlock((struct mutex *)context[2]);
 if (!result) {
  memset(((u8 *)((char *)mi_venc_bss + 0x0)) + channel * 4, 0, 4);
  state = ((u8 *)((char *)mi_venc_bss + 0x0)) + channel * 0x18;
  *(u32 *)(state + 0x40) = 0;
  *(u32 *)(state + 0x48) = 0;
  *(u32 *)(state + 0x4c) = 0;
  *(u32 *)(state + 0x54) = 0;
  *(u32 *)(state + 0x50) = 0;
 } else if (result == 0xa0022004) {
  result = 0;
 }
 return result;
}

EXPORT_SYMBOL(MI_VENC_CreateChn);

u32 MI_VENC_DestroyChn(u32 channel)
{
	u32 args[1] = { channel };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *context, u32 *args);
	u32 result;

	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40046903);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_DestroyChn);

u32 MI_VENC_ResetChn(u32 channel)
{
	u32 args[1] = { channel };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40046904);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_ResetChn);

u32 MI_VENC_StartRecvPic(u32 channel)
{
	u32 args[1] = { channel };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40046905);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_StartRecvPic);

u32 MI_VENC_StartRecvPicEx(u32 channel, const u32 *params)
{
	u32 args[2];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!params)
		return 0xa0022006;

	args[0] = channel;
	args[1] = *params;
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40086906);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_StartRecvPicEx);

u32 MI_VENC_StopRecvPic(u32 channel)
{
	u32 args[1] = { 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	args[0] = channel;
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40046907);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	/* The binary spins here while the callee reports 0xa0022012 (busy).
	 * It has no delay or yield, so a stuck callee hangs the caller. Kept as is. */
	do {
	} while (result == 0xa0022012);
	return result;
}

EXPORT_SYMBOL(MI_VENC_StopRecvPic);

u32 MI_VENC_Query(u32 channel, void *status)
{
	u32 args[11];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!status)
		return 0xa0022006;
	memset(args, 0, sizeof(args));
	args[0] = channel;
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc02c6908);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result)
		memcpy(status, &args[1], 40);
	return result;
}

EXPORT_SYMBOL(MI_VENC_Query);

u32 MI_VENC_SetChnAttr(u32 channel, const void *attr)
{
	u32 args[20];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!attr)
		return 0xa0022006;

	memset(args, 0, sizeof(args));
	args[0] = channel;
	memcpy(&args[1], attr, sizeof(args) - sizeof(args[0]));
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40506909);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetChnAttr);

u32 MI_VENC_GetChnAttr(u32 channel, void *attr)
{
	u32 args[20] = { 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!attr)
		return 0xa0022006;
	args[0] = channel;
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc050690a);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (result == 0)
		memcpy(attr, &args[1], 0x4c);
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetChnAttr);

u32 MI_VENC_ReleaseStream(u32 channel, void *stream)
{
	u32 args[19] = { channel };
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (channel >= 16)
		return 0xa0022002;

	/* The binary loads stream+0xc before it tests stream for NULL, so a
	 * NULL stream faults on that load. Kept in the same order. */
	if (!*(u32 *)((u8 *)stream + 0xc) || !stream)
		return 0xa0022006;

	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x404c690c);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_ReleaseStream);

u32 MI_VENC_InsertUserData(u32 channel, u32 data, u32 length)
{
	u32 args[3] = { 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!data)
		return 0xa0022006;
	args[0] = channel;
	args[1] = data;
	args[2] = length;
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x400c690d);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_InsertUserData);

u32 MI_VENC_SetMaxStreamCnt(u32 channel, u32 count)
{
	u32 args[2];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (count < 2)
		return 0xa0022003;

	args[0] = channel;
	args[1] = count;
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x4008690e);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetMaxStreamCnt);

u32 MI_VENC_GetMaxStreamCnt(u32 channel, u32 *count)
{
	u32 args[2] = { 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!count)
		return 0xa0022006;
	args[0] = channel;
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc008690f);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (result == 0)
		*count = args[1];
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetMaxStreamCnt);

u32 MI_VENC_RequestIdr(u32 channel, u8 enable)
{
	u32 args[2] = { channel, enable };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	callback = (void *)MI_DEVICE_WrapperFunction(0x40086910);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_RequestIdr);

u32 MI_VENC_EnableIdr(u32 channel, u8 enable)
{
	u32 args[2] = { channel, enable };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	callback = (void *)MI_DEVICE_WrapperFunction(0x40086911);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_EnableIdr);

u32 MI_VENC_SetH264IdrPicId(u32 channel, const u32 *in)
{
	u32 args[3];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!in)
		return 0xa0022006;

	args[0] = channel;
	args[1] = in[0];
	args[2] = in[1];
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x400c6912);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetH264IdrPicId);

int MI_VENC_GetH264IdrPicId(u32 channel, u32 *out)
{
	u32 args[3] = { channel };
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	int result;

	if (!out)
		return 0xa0022006;

	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc00c6913);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		out[0] = args[1];
		out[1] = args[2];
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetH264IdrPicId);

u32 MI_VENC_GetFd(u32 channel)
{
	u32 args[1] = { channel };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	callback = (void *)MI_DEVICE_WrapperFunction(0xc0086914);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (result)
		return 0xffffffff;
	return args[1];
}

EXPORT_SYMBOL(MI_VENC_GetFd);

int MI_VENC_CloseFd(u32 fd)
{
	/* args[1] is never written by the binary; the kernel copies 8 bytes
	 * from this buffer, so the second word is whatever is on the stack. */
	u32 args[2];
	u32 fd_word;
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	int result;

	fd_word = fd;
	args[0] = fd;
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc0086914);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);

	if (!result) {
		memset(context, 0, sizeof(context));
		callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40046915);
		result = callback(context, &fd_word);
		if (context[2])
			mutex_unlock((struct mutex *)context[2]);
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_CloseFd);

u32 MI_VENC_SetRoiCfg(u32 channel, u32 *input)
{
 u32 args[8] = { 0 };
 u32 context[4] = { 0 };
 u32 (*callback)(u32 *, u32 *);
 u32 result;

 if (!input)
  return 0xa0022006;
 args[0] = channel;
 memcpy(&args[1], input, 7 * sizeof(u32));
 callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40206916);
 result = callback(context, args);
 if (context[2])
  mutex_unlock((struct mutex *)context[2]);
 return result;
}

EXPORT_SYMBOL(MI_VENC_SetRoiCfg);

u32 MI_VENC_GetRoiCfg(u32 channel, u32 index, u32 *output)
{
	u32 args[9] = { 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!output)
		return 0xa0022006;
	args[0] = channel;
	args[1] = index;
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc0246917);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result)
		memcpy(output, &args[2], 7 * sizeof(u32));
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetRoiCfg);

u32 MI_VENC_SetRoiBgFrameRate(u32 channel, const u32 *in)
{
	u32 args[3];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!in)
		return 0xa0022006;

	args[0] = channel;
	args[1] = in[0];
	args[2] = in[1];
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x400c6918);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetRoiBgFrameRate);

int MI_VENC_GetRoiBgFrameRate(u32 chn, u32 *out)
{
	u32 args[3];
	u32 context[4];
	int (*callback)(u32 *, u32 *);
	int result;

	if (!out)
		return (int)0xa0022006;
	memset(args, 0, sizeof(args));
	args[0] = chn;
	memset(context, 0, sizeof(context));
	callback = (int (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc00c6919);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		out[0] = args[1];
		out[1] = args[2];
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetRoiBgFrameRate);

u32 MI_VENC_SetH264SliceSplit(u32 channel, const u32 *in)
{
	u32 args[3];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!in)
		return 0xa0022006;

	args[0] = channel;
	args[1] = in[0];
	args[2] = in[1];
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x400c691a);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetH264SliceSplit);

int MI_VENC_GetH264SliceSplit(u32 chn, u32 *out)
{
	u32 args[3];
	u32 context[4];
	int (*callback)(u32 *, u32 *);
	int result;

	if (!out)
		return (int)0xa0022006;
	memset(args, 0, sizeof(args));
	args[0] = chn;
	memset(context, 0, sizeof(context));
	callback = (int (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc00c691b);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		out[0] = args[1];
		out[1] = args[2];
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetH264SliceSplit);

u32 MI_VENC_SetH264InterPred(u32 chn, const u32 *attr)
{
	u32 args[5];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!attr)
		return 0xa0022006;
	memset(args, 0, sizeof(args));
	args[0] = chn;
	args[1] = attr[0];
	args[2] = attr[1];
	args[3] = attr[2];
	args[4] = attr[3];
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x4014691c);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetH264InterPred);

u32 MI_VENC_GetH264InterPred(u32 channel, u32 *arg2)
{
	u32 args[5] = { 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!arg2)
		return 0xa0022006;
	args[0] = channel;
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc014691d);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	/* Vendor bug, fixed: the result was never copied back to the caller. */
	if (!result)
		memcpy(arg2, &args[1], 0x10);
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetH264InterPred);

u32 MI_VENC_SetH264IntraPred(u32 chn, const u32 *attr)
{
	u32 args[5];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!attr)
		return 0xa0022006;
	memset(args, 0, sizeof(args));
	args[0] = chn;
	args[1] = attr[0];
	args[2] = attr[1];
	args[3] = attr[2];
	args[4] = attr[3];
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x4014691e);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetH264IntraPred);

u32 MI_VENC_GetH264IntraPred(u32 channel, u32 *output)
{
	u32 args[5] = { channel, 0, 0, 0, 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!output)
		return 0xa0022006;
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc014691f);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		output[0] = args[1];
		output[1] = args[2];
		output[2] = args[3];
		output[3] = args[4];
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetH264IntraPred);

u32 MI_VENC_SetH264Trans(u32 channel, u32 *input)
{
	u32 args[4] = { 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!input)
		return 0xa0022006;
	if (input[1] || input[0])
		return 0xa0022003;
	args[0] = channel;
	args[1] = input[0];
	args[2] = input[1];
	args[3] = input[2];
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40106920);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetH264Trans);

int MI_VENC_GetH264Trans(u32 chn, u32 *out)
{
	u32 args[4];
	u32 context[4];
	int (*callback)(u32 *, u32 *);
	int result;

	if (!out)
		return (int)0xa0022006;
	memset(args, 0, sizeof(args));
	args[0] = chn;
	memset(context, 0, sizeof(context));
	callback = (int (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc0106921);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		out[0] = args[1];
		out[1] = args[2];
		out[2] = args[3];
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetH264Trans);

u32 MI_VENC_SetH264Entropy(u32 channel, const u32 *in)
{
	u32 args[3];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!in)
		return 0xa0022006;

	args[0] = channel;
	args[1] = in[0];
	args[2] = in[1];
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x400c6922);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetH264Entropy);

int MI_VENC_GetH264Entropy(u32 chn, u32 *out)
{
	u32 args[3];
	u32 context[4];
	int (*callback)(u32 *, u32 *);
	int result;

	if (!out)
		return (int)0xa0022006;
	memset(args, 0, sizeof(args));
	args[0] = chn;
	memset(context, 0, sizeof(context));
	callback = (int (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc00c6923);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		out[0] = args[1];
		out[1] = args[2];
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetH264Entropy);

u32 MI_VENC_SetH264Dblk(u32 chn, const u32 *attr)
{
	u32 args[4];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!attr)
		return 0xa0022006;
	memset(args, 0, sizeof(args));
	args[0] = chn;
	args[1] = attr[0];
	args[2] = attr[1];
	args[3] = attr[2];
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40106924);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetH264Dblk);

int MI_VENC_GetH264Dblk(u32 channel, u32 *output)
{
	u32 args[4] = { channel, 0, 0, 0 };
	u32 context[4] = { 0 };
	int (*callback)(u32 *, u32 *);
	int result;

	if (!output)
		return (int)0xa0022006;
	callback = (int (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc0106925);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		output[0] = args[1];
		output[1] = args[2];
		output[2] = args[3];
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetH264Dblk);

u32 MI_VENC_SetH264Vui(u32 channel, u32 *input)
{
 u32 args[8] = { 0 };
 u32 context[4] = { 0 };
 u32 (*callback)(u32 *, u32 *);
 u32 result;

 if (!input)
  return 0xa0022006;
 args[0] = channel;
 memcpy(&args[1], input, 7 * sizeof(u32));
 callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40206926);
 result = callback(context, args);
 if (context[2])
  mutex_unlock((struct mutex *)context[2]);
 return result;
}

EXPORT_SYMBOL(MI_VENC_SetH264Vui);

u32 MI_VENC_GetH264Vui(u32 channel, u32 *output)
{
 u32 args[8];
 u32 context[4];
 u32 (*callback)(u32 *, u32 *);
 u32 result;

 if (!output)
  return 0xa0022006;
 memset(args, 0, sizeof(args));
 args[0] = channel;
 memset(context, 0, sizeof(context));
 callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc0206927);
 result = callback(context, args);
 if (context[2])
  mutex_unlock((struct mutex *)context[2]);
 if (!result) {
  output[0] = args[1];
  output[1] = args[2];
  output[2] = args[3];
  output[3] = args[4];
  output[4] = args[5];
  output[5] = args[6];
  output[6] = args[7];
 }
 return result;
}

EXPORT_SYMBOL(MI_VENC_GetH264Vui);

u32 MI_VENC_SetH265SliceSplit(u32 channel, const u32 *in)
{
	u32 args[3];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!in)
		return 0xa0022006;

	args[0] = channel;
	args[1] = in[0];
	args[2] = in[1];
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x400c6928);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetH265SliceSplit);

int MI_VENC_GetH265SliceSplit(u32 chn, u32 *out)
{
	u32 args[3];
	u32 context[4];
	int (*callback)(u32 *, u32 *);
	int result;

	if (!out)
		return (int)0xa0022006;
	memset(args, 0, sizeof(args));
	args[0] = chn;
	memset(context, 0, sizeof(context));
	callback = (int (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc00c6929);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		out[0] = args[1];
		out[1] = args[2];
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetH265SliceSplit);

u32 MI_VENC_SetH265InterPred(u32 channel, u32 *input)
{
	u32 args[9] = { 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!input)
		return 0xa0022006;
	args[0] = channel;
	memcpy(&args[1], input, 8 * sizeof(u32));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x4024692a);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetH265InterPred);

u32 MI_VENC_GetH265InterPred(u32 channel, u32 *arg2)
{
	u32 args[9] = { 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!arg2)
		return 0xa0022006;
	args[0] = channel;
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc024692b);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	/* Vendor bug, fixed: the result was never copied back to the caller. */
	if (!result)
		memcpy(arg2, &args[1], 0x20);
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetH265InterPred);

u32 MI_VENC_SetH265IntraPred(u32 channel, u32 *input)
{
	u32 args[5];
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!input)
		return 0xa0022006;
	args[0] = channel;
	args[1] = input[0];
	args[2] = input[1];
	args[3] = input[2];
	args[4] = input[3];
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x4014692c);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetH265IntraPred);

u32 MI_VENC_GetH265IntraPred(u32 channel, u32 *output)
{
	u32 args[5] = { channel, 0, 0, 0, 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!output)
		return 0xa0022006;
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc014692d);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		output[0] = args[1];
		output[1] = args[2];
		output[2] = args[3];
		output[3] = args[4];
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetH265IntraPred);

u32 MI_VENC_SetH265Trans(u32 channel, u32 *input)
{
	u32 args[4] = { 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!input)
		return 0xa0022006;
	if (input[1] || input[0])
		return 0xa0022003;
	args[0] = channel;
	args[1] = input[0];
	args[2] = input[1];
	args[3] = input[2];
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x4010692e);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetH265Trans);

int MI_VENC_GetH265Trans(u32 channel, u32 *output)
{
	u32 args[4] = { channel, 0, 0, 0 };
	u32 context[4] = { 0 };
	int (*callback)(u32 *, u32 *);
	int result;

	if (!output)
		return (int)0xa0022006;
	callback = (int (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc010692f);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		output[0] = args[1];
		output[1] = args[2];
		output[2] = args[3];
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetH265Trans);

u32 MI_VENC_SetH265Dblk(u32 chn, const u32 *attr)
{
	u32 args[4];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!attr)
		return 0xa0022006;
	memset(args, 0, sizeof(args));
	args[0] = chn;
	args[1] = attr[0];
	args[2] = attr[1];
	args[3] = attr[2];
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40106930);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetH265Dblk);

u32 MI_VENC_GetH265Dblk(u32 channel, u32 *output)
{
	u32 args[4] = { channel, 0, 0, 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!output)
		return 0xa0022006;
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc0106931);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		output[0] = args[1];
		output[1] = args[2];
		output[2] = args[3];
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetH265Dblk);

u32 MI_VENC_SetH265Vui(u32 channel, const void *param)
{
	u32 args[8];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!param)
		return 0xa0022006;
	memset(args, 0, sizeof(args));
	args[0] = channel;
	memcpy(&args[1], param, 0x1c);
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40206932);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetH265Vui);

u32 MI_VENC_GetH265Vui(u32 channel, u32 *output)
{
	u32 args[8] = { 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!output)
		return 0xa0022006;
	args[0] = channel;
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc0206933);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result)
		memcpy(output, &args[1], 7 * sizeof(u32));
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetH265Vui);

u32 MI_VENC_SetJpegParam(u32 channel, const void *param)
{
	struct {
		u32 channel;
		u8 param[0x88];	/* Q factor, two 64-byte tables, MCUs per ECS */
	} args;
	u32 context[4];
	u32 (*callback)(u32 *, void *);
	u32 result;

	if (!param)
		return 0xa0022006;
	memset(&args, 0, sizeof(args));
	args.channel = channel;
	memcpy(args.param, param, 0x88);
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, void *))MI_DEVICE_WrapperFunction(0x408c6934);
	result = callback(context, &args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetJpegParam);

u32 MI_VENC_GetJpegParam(u32 channel, void *param)
{
	struct {
		u32 channel;
		u8 param[0x88];	/* Q factor, two 64-byte tables, MCUs per ECS */
	} args;
	u32 context[4];
	u32 (*callback)(u32 *, void *);
	u32 result;

	if (!param)
		return 0xa0022006;
	memset(&args, 0, sizeof(args));
	args.channel = channel;
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, void *))MI_DEVICE_WrapperFunction(0xc08c6935);
	result = callback(context, &args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result)
		memcpy(param, args.param, 0x88);
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetJpegParam);

u32 MI_VENC_SetRcParam(u32 channel, const void *param)
{
	u32 args[11];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!param)
		return 0xa0022006;
	memset(args, 0, sizeof(args));
	args[0] = channel;
	memcpy(&args[1], param, 0x28);
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x402c6936);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetRcParam);

u32 MI_VENC_GetRcParam(u32 channel, u32 *output)
{
	u32 args[11];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!output)
		return 0xa0022006;
	memset(args, 0, sizeof(args));
	args[0] = channel;
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc02c6937);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result)
		memcpy(output, &args[1], 0x28);
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetRcParam);

u32 MI_VENC_SetRefParam(u32 chn, const u32 *attr)
{
	u32 args[4];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!attr)
		return 0xa0022006;
	memset(args, 0, sizeof(args));
	args[0] = chn;
	args[1] = attr[0];
	args[2] = attr[1];
	args[3] = attr[2];
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40106938);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetRefParam);

u32 MI_VENC_GetRefParam(u32 channel, u32 *output)
{
	u32 args[4] = { channel, 0, 0, 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!output)
		return 0xa0022006;
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc0106939);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		output[0] = args[1];
		output[1] = args[2];
		output[2] = args[3];
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetRefParam);

u32 MI_VENC_SetCrop(u32 channel, u32 *input)
{
	u32 args[6] = { channel, 0, 0, 0, 0, 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!input)
		return 0xa0022006;
	args[1] = input[0];
	args[2] = input[1];
	args[3] = input[2];
	args[4] = input[3];
	args[5] = input[4];
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x4018693b);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetCrop);

u32 MI_VENC_GetCrop(u32 channel, u32 *output)
{
	u32 args[6] = { channel, 0, 0, 0, 0, 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!output)
		return 0xa0022006;
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc018693a);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		output[0] = args[1];
		output[1] = args[2];
		output[2] = args[3];
		output[3] = args[4];
		output[4] = args[5];
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetCrop);

u32 MI_VENC_SetFrameLostStrategy(u32 channel, u32 *input)
{
	u32 args[5] = { channel, 0, 0, 0, 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!input)
		return 0xa0022006;
	args[1] = input[0];
	args[2] = input[1];
	args[3] = input[2];
	args[4] = input[3];
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x4014693c);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetFrameLostStrategy);

u32 MI_VENC_GetFrameLostStrategy(u32 channel, u32 *output)
{
	u32 args[5] = { channel, 0, 0, 0, 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!output)
		return 0xa0022006;
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc014693d);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		output[0] = args[1];
		output[1] = args[2];
		output[2] = args[3];
		output[3] = args[4];
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetFrameLostStrategy);

u32 MI_VENC_SetSuperFrameCfg(u32 channel, u32 *input)
{
	u32 args[5] = { channel, 0, 0, 0, 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!input)
		return 0xa0022006;
	args[1] = input[0];
	args[2] = input[1];
	args[3] = input[2];
	args[4] = input[3];
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x4014693e);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetSuperFrameCfg);

u32 MI_VENC_GetSuperFrameCfg(u32 channel, u32 *output)
{
	u32 args[5] = { channel, 0, 0, 0, 0 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!output)
		return 0xa0022006;
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc014693f);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		output[0] = args[1];
		output[1] = args[2];
		output[2] = args[3];
		output[3] = args[4];
	}
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetSuperFrameCfg);

u32 MI_VENC_SetRcPriority(u32 channel, const u32 *priority)
{
	u32 args[2];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	if (!priority)
		return 0xa0022006;

	args[0] = channel;
	args[1] = *priority;
	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x40086940);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_VENC_SetRcPriority);

int MI_VENC_GetRcPriority(u32 channel, u32 *out)
{
	u32 args[2] = { channel, 0 };
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	int result;

	if (!out)
		return 0xa0022006;

	memset(context, 0, sizeof(context));
	callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc0086941);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result)
		*out = args[1];
	return result;
}

EXPORT_SYMBOL(MI_VENC_GetRcPriority);

/*
 * Lists the NAL units at the head of a frame in its first pack.
 *
 * stream: [0] address of the first pack, [2] sequence number, [14] codec of
 * the frame, cleared here. The NAL types tested below show that codec 2 is
 * H.264 and 3 is H.265. data is the mapped start of the pack.
 *
 * pack: +0x0c length, +0x1c type of the slice that ends the list, +0x24 entry
 * count, +0x28 array of 8 entries {type, offset, length}.
 *
 * Only the first 1500 bytes are searched. Parameter sets, SEI and AUD are
 * listed and the search goes on; the first slice takes the rest of the pack
 * and ends it. An unexpected type is listed the same way, but the function
 * returns 0xa002201f.
 *
 * Behaviour kept from the stock code:
 * - If the search ends without a slice (range exhausted, or 8 entries used),
 *   pack +0x1c is not written.
 * - An H.265 slice of type 2 is reported as type 1.
 * - A pack shorter than 4 bytes sets only pack +0x1c, to 15 or 40.
 *
 * Uncertain: the vendor's names for the fields and for 0xa002201f, and what 15
 * and 40 stand for.
 */
u32 _MI_VENC_ParseNalu(u32 *stream, const u8 *data)
{
	const char *const func = "_MI_VENC_ParseNalu";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_api.c";
	const u8 *next;
	u32 *entry;
	u32 codec, len, code, type;
	u32 pos = 0;
	u32 count = 0;
	u32 ret = 0;
	bool done = false;
	bool last;
	u8 *pack;

	if (!stream || !data)
		return 0xa0022006;

	codec = stream[14];
	stream[14] = 0;
	pack = (u8 *)stream[0];
	len = *(u32 *)(pack + 0xc);
	if (len > 1500)
		len = 1500;

	if (codec != 2 && codec != 3)
		return 0;
	if (len < 4) {
		*(u32 *)(pack + 0x1c) = codec == 2 ? 15 : 40;
		return 0;
	}

	code = data[0] << 16 | data[1] << 8 | data[2];
	next = data + 3;

	/* The stock code has one copy of this loop for each codec. */
	for (; pos < len - 4 && !done; pos++) {
		code = (code << 8) + *next++;
		if (code == 1)				/* 00 00 00 01 */
			type = *next;
		else if ((code & 0xffffff00) == 0x100)	/* 00 00 01 xx */
			type = code;
		else
			continue;

		last = true;
		if (codec == 2) {
			type &= 0x1f;
			switch (type) {
			case 1:		/* non-IDR slice */
			case 5:		/* IDR slice */
				break;
			case 6:		/* SEI */
			case 7:		/* SPS */
			case 8:		/* PPS */
			case 14:	/* prefix NAL unit */
				last = false;
				break;
			default:
				ret = 0xa002201f;
				break;
			}
		} else {
			type = (type >> 1) & 0x3f;
			switch (type) {
			case 1:		/* TRAIL_R */
			case 2:		/* TSA_N */
				type = 1;
				break;
			case 19:	/* IDR_W_RADL */
				break;
			case 32:	/* VPS */
			case 33:	/* SPS */
			case 34:	/* PPS */
			case 39:	/* prefix SEI */
				last = false;
				break;
			default:
				ret = 0xa002201f;
				break;
			}
		}

		entry = (u32 *)(pack + 0x28 + count * 0xc);
		if (last) {
			*(u32 *)(pack + 0x1c) = type;
			entry[2] = *(u32 *)(pack + 0xc) - pos;
			done = true;
		}
		entry[0] = type;
		entry[1] = pos;
		if (count)
			entry[-1] = entry[1] - entry[-2];

		count++;
		if (count > 7) {
			if (MI_DEVICE_GetDebugLevel() ||
			    MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: seq:%d, too much NALU in one frame\n\033[0m",
							 func, codec == 2 ? 0x1e3 : 0x234,
							 stream[2]);
			break;
		}
		code = 0xffffffff;
	}

	/*
	 * Vendor bug, fixed: the last entry's length was only set for a slice, so
	 * it stayed undefined when no slice starts in the bytes searched or after
	 * eight NAL units. The last entry runs to the end of the pack.
	 */
	if (!done && count) {
		entry = (u32 *)(pack + 0x28 + (count - 1) * 0xc);
		entry[2] = *(u32 *)(pack + 0xc) - entry[1];
	}
	*(u32 *)(pack + 0x24) = count;
	return ret;
}

/*
 * Second half of MI_VENC_GetStream(), its only caller. The function has no
 * symbol and no strings, so the name is ours. libmi_venc.so has the same code
 * inlined in MI_VENC_GetStream() and confirms both buffer layouts.
 *
 * stream: [0] pack array, [1] pack count, [2] sequence number, [3] address of
 * the last pack, [4..17] the stream info from the GetStream handler. Packs are
 * 0x88 bytes each.
 *
 * Vendor bug, only made harmless: the ring pool request goes out with record[0]
 * (ring pool handle) and record[13] (timeout) never written. The handler reads
 * both, and libmi_venc.so sets both. Nothing in the module fills in the mapping
 * at state + 0x48 and + 0x50 either, so getting a stream from inside the kernel
 * cannot work, and no module tries. With the request cleared the handler refuses
 * it instead of following a stray pointer.
 *
 * Uncertain: what a record type of 2 and a nonzero record[8]/record[9] mean.
 * They become bits 0 and 1 of the pack byte at +0x18, which ends the loop.
 */
u32 mi_venc_get_stream_0001187c(u32 channel, u32 *stream)
{
	u32 args[20];		/* channel, then a copy of the stream struct */
	u32 release_args[19];	/* ReleaseStream request, built but never sent */
	u32 record[14];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	const u8 *state;
	u8 *pack;
	u32 result;
	u32 addr;
	u32 i = 0;

	memset(args, 0, sizeof(args));
	args[0] = channel;
	if (!stream)
		return 0xa0022006;

	memset(release_args, 0, sizeof(release_args));
	release_args[0] = channel;
	state = ((u8 *)((char *)mi_venc_bss + 0x0)) + channel * 0x18;
	memset(record, 0, sizeof(record));

	do {
		/* MI_VENC_IOCTL_RingPool_GetHeadRecord */
		memset(context, 0, sizeof(context));
		callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc0386946);
		result = callback(context, record);
		if (context[2])
			mutex_unlock((struct mutex *)context[2]);
		if (result)
			return result;

		/* Physical to mapped address, on the low 32 bits only. */
		addr = *(const u32 *)(state + 0x50) +
		       (record[10] - *(const u32 *)(state + 0x48));
		stream[3] = addr;
		stream[2] = record[6];

		pack = (u8 *)stream[0] + i * 0x88;
		pack[0x18] = record[2] == 2;
		*(u32 *)pack = record[10];
		*(u32 *)(pack + 4) = record[11];
		*(u32 *)(pack + 8) = addr;
		*(u32 *)(pack + 0x20) = 0;
		*(u32 *)(pack + 0xc) = record[12];
		*(u32 *)(pack + 0x10) = record[4];
		*(u32 *)(pack + 0x14) = record[5];
		*(u32 *)(pack + 0x24) = 0;
		if (record[8] | record[9])
			pack[0x18] |= 2;

		args[1] = stream[0];
		if (i == 0) {
			/* MI_VENC_IOCTL_GetStream */
			memset(context, 0, sizeof(context));
			callback = (u32 (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc050690b);
			result = callback(context, args);
			if (context[2])
				mutex_unlock((struct mutex *)context[2]);
			if (result)
				return result;

			/* Stock then copies the first 0x30 bytes a second time. */
			memcpy(&stream[4], &args[5], 0x38);
			result = _MI_VENC_ParseNalu(stream, (const u8 *)addr);
			if (result)
				return result;
		}

		if (pack[0x18])
			return 0;
		i++;
	} while (i < stream[1]);

	return 0;
}

/*
 * stream: [0] pack array, [1] pack count, [2] sequence number; see
 * mi_venc_get_stream_0001187c() for the rest.
 *
 * Vendor bug, kept: timeout_ms is range checked and then dropped. The helper
 * never receives it, but cannot work anyway (see there).
 */
int MI_VENC_GetStream(u32 channel, u32 *stream, int timeout_ms)
{
	u32 devid;	/* queried, but only the status is used */
	int result;

	if (!stream)
		return 0xa0022006;
	if (timeout_ms < -1)
		return 0xa0022003;

	result = MI_VENC_GetChnDevid(channel, &devid);
	if (result)
		return result;

	if (!stream[0] || !stream[1]) {
		/* No room for packs. Stock stores 0x25a in the sequence field. */
		stream[2] = 0x25a;
		return 0xa0022003;
	}

	return mi_venc_get_stream_0001187c(channel, stream);
}

EXPORT_SYMBOL(MI_VENC_GetStream);

u32 MI_VENC_IOCTL_RingPool_GetFreeSpace(void)
{
    return 0x1f;
}

u32 MI_VENC_IOCTL_RingPool_AppendTailRecord(void)
{
    return 0x1f;
}

u32 MI_VENC_IOCTL_RingPool_UnFinishTailRecord(void)
{
    return 0x1f;
}

/*
 * Vendor bug, fixed: the ring pool handles below are kernel pointers that come
 * back from the caller, and mi_sys follows them after no more than a magic test
 * that ends in BUG(). Only the pool of a channel is accepted.
 */
static bool mi_venc_is_ring_pool(const void *pool)
{
	int i;

	for (i = 0; pool && i < 16; i++)
		if (*(void **)((char *)mi_venc_bss + 0x458 + i * 0x908 + 0xc0) == pool)
			return true;
	return false;
}

u32 MI_VENC_IOCTL_RingPool_ReleaseHeadRecord(u8 *ctx, void **pool)
{
	struct mutex *lock = (struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0));

	mutex_lock(lock);
	*(struct mutex **)(ctx + 8) = lock;
	if (!mi_venc_is_ring_pool(*pool))
		return 0xa0022003;
	return mi_sys_RingPool_ReleaseHeadRecord(*pool, 0);
}

int MI_VENC_IOCTL_RingPool_GetHeadRecord(u8 *ctx, u32 *info)
{
	struct mutex *lock = (struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	u32 record[12];
	int status;
	int i;

	mutex_lock(lock);
	*(struct mutex **)(ctx + 8) = lock;
	if (!mi_venc_is_ring_pool((void *)info[0]))
		return 0xa0022003;
	memset(record, 0, sizeof(record));
	status = mi_sys_RingPool_GetHeadRecordTimeout((int *)info[0], (int)record, 1, info[13]);
	for (i = 0; i < 10; i++)
		info[i + 2] = record[i];
	info[12] = record[11];
	return status;
}

u32 MI_VENC_IOCTL_RingPool_GetRingPoolInfo(u8 *ctx, u32 *ring_pool_info)
{
	struct mutex *lock = (struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	u32 result[12];
	u32 status;

	mutex_lock(lock);
	*(struct mutex **)(ctx + 8) = lock;
	if (!mi_venc_is_ring_pool((void *)ring_pool_info[0]))
		return 0xa0022003;
	status = mi_sys_RingPool_GetRingPoolTotalSpace((int *)ring_pool_info[0],
						     (u8 *)result, 0);
	if (!status) {
		ring_pool_info[2] = result[8];
		ring_pool_info[3] = result[9];
		ring_pool_info[4] = result[11];
	}
	return status;
}

u32 MI_VENC_IOCTL_GetModParam(u8 *ctx, void *param)
{
	struct mutex *lock = (struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0));

	mutex_lock(lock);
	*(struct mutex **)(ctx + 8) = lock;
	return MI_VENC_IMPL_GetModParam();
}

u32 MI_VENC_IOCTL_SetModParam(u8 *ctx, void *param)
{
	struct mutex *lock = (struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0));

	mutex_lock(lock);
	*(struct mutex **)(ctx + 8) = lock;
	return MI_VENC_IMPL_SetModParam();
}

void mi_venc_process_exit(int *ctx)
{
	u32 *owner = (u32 *)ctx[0];

	MI_COMMON_Print("client [%d] disconnected, module:%s\n", ctx[1], (const char *)owner[3]);
	MI_VENC_IMPL_DeInit();
}

void mi_venc_process_init(int *ctx)
{
	u32 *owner = (u32 *)ctx[0];

	MI_COMMON_Print("client [%d] connected, module:%s\n", ctx[1], (const char *)owner[3]);
	MI_VENC_IMPL_Init();
}

u32 MI_DEVICE_WrapperFunction(u32 cmd)
{
    u8 index = cmd;

    return index < 0x4a ? ((u32 *)((char *)&mi_venc_data + 0x24))[index] : 0;
}

u32 MI_DEVICE_GetDebugLevel(void)
{
    return *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
}

bool MI_DEVICE_IsDebugFileMatch(const char *path)
{
	const char *debug_files = ((char *)((char *)mi_venc_bss + 0x1c0));
	const char *base;

	if (!debug_files[0])
		return false;
	base = strrchr(path, '/');
	if (base)
		path = base + 1;
	return strstr(debug_files, path) != NULL;
}

bool MI_DEVICE_IsDebugFuncMatch(const char *name)
{
	const char *debug_names = ((char *)((char *)mi_venc_bss + 0x1c0)) + 0x100;

	if (!debug_names[0])
		return false;
	return strstr(debug_names, name) != NULL;
}

int MI_VENC_IOCTL_GetRingPoolHandle(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetRingPoolHandle";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x3e9, channel);
	return MI_VENC_IMPL_GetRingPoolHandle((int)channel, (int *)(args + 1));
}

u32 MI_VENC_IOCTL_GetChnDevid(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetChnDevid";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x3dc, channel);
	return MI_VENC_IMPL_GetChnDevid(channel, args + 1);
}

u32 MI_VENC_IOCTL_GetRcPriority(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetRcPriority";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x3ce, channel);
	return MI_VENC_IMPL_GetRcPriority(channel, args + 1);
}

int MI_VENC_IOCTL_SetRcPriority(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetRcPriority";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x3c0, channel);
	return MI_VENC_IMPL_SetRcPriority(channel, args + 1);
}

u32 MI_VENC_IOCTL_GetSuperFrameCfg(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetSuperFrameCfg";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x3b2, channel);
	return MI_VENC_IMPL_GetSuperFrameCfg(channel, args + 1);
}

int MI_VENC_IOCTL_SetSuperFrameCfg(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetSuperFrameCfg";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x3a4, channel);
	return MI_VENC_IMPL_SetSuperFrameCfg(channel, args + 1);
}

u32 MI_VENC_IOCTL_GetFrameLostStrategy(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetFrameLostStrategy";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x396, channel);
	return MI_VENC_IMPL_GetFrameLostStrategy(channel, args + 1);
}

u32 MI_VENC_IOCTL_SetFrameLostStrategy(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_SetFrameLostStrategy";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x388, channel);
	return MI_VENC_IMPL_SetFrameLostStrategy((int)channel, &args[1]);
}

int MI_VENC_IOCTL_SetCrop(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_SetCrop";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x36c, channel);
	return MI_VENC_IMPL_SetCrop(channel, &args[1]);
}

int MI_VENC_IOCTL_GetCrop(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_GetCrop";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x37a, channel);
	return MI_VENC_IMPL_GetCrop(channel, &args[1]);
}

u32 MI_VENC_IOCTL_GetRefParam(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetRefParam";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x35e, channel);
	return MI_VENC_IMPL_GetRefParam(channel, args + 1);
}

u32 MI_VENC_IOCTL_SetRefParam(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetRefParam";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x350, channel);
	return MI_VENC_IMPL_SetRefParam(channel, args + 1);
}

int MI_VENC_IOCTL_GetRcParam(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_GetRcParam";
	const char *const path = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(path))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x342, channel);
	return MI_VENC_IMPL_GetRcParam(channel, args + 1);
}

u32 MI_VENC_IOCTL_SetRcParam(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetRcParam";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x334, channel);
	return MI_VENC_IMPL_SetRcParam(channel, args + 1);
}

int MI_VENC_IOCTL_GetJpegParam(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetJpegParam";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x326, channel);
	return MI_VENC_IMPL_GetJpegParam(channel, args + 1);
}

int MI_VENC_IOCTL_SetJpegParam(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetJpegParam";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x318, channel);
	return MI_VENC_IMPL_SetJpegParam(channel, args + 1);
}

int MI_VENC_IOCTL_GetH265Vui(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_GetH265Vui";
	const char *const path = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(path))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x30b, channel);
	return MI_VENC_IMPL_GetH265Vui(channel, args + 1);
}

int MI_VENC_IOCTL_SetH265Vui(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetH265Vui";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x2fd, channel);
	return MI_VENC_IMPL_SetH265Vui(channel, args + 1);
}

int MI_VENC_IOCTL_GetH265Dblk(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetH265Dblk";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x2ef, channel);
	return MI_VENC_IMPL_GetH265Dblk(channel, args + 1);
}

int MI_VENC_IOCTL_SetH265Dblk(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_SetH265Dblk";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x2e1, channel);
	return MI_VENC_IMPL_SetH265Dblk(channel, &args[1]);
}

int MI_VENC_IOCTL_GetH265Trans(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_GetH265Trans";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x2d3, channel);
	return MI_VENC_IMPL_GetH265Trans(channel, &args[1]);
}

int MI_VENC_IOCTL_SetH265Trans(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_SetH265Trans";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x2c5, channel);
	return MI_VENC_IMPL_SetH265Trans(channel, &args[1]);
}

int MI_VENC_IOCTL_GetH265IntraPred(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_GetH265IntraPred";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x2b7, channel);
	return MI_VENC_IMPL_GetH265IntraPred(channel, &args[1]);
}

int MI_VENC_IOCTL_SetH265IntraPred(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetH265IntraPred";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x2a9, channel);
	return MI_VENC_IMPL_SetH265IntraPred(channel, args + 1);
}

int MI_VENC_IOCTL_GetH265InterPred(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_GetH265InterPred";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x29b, channel);
	return MI_VENC_IMPL_GetH265InterPred(channel, &args[1]);
}

int MI_VENC_IOCTL_SetH265InterPred(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_SetH265InterPred";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x28d, channel);
	return MI_VENC_IMPL_SetH265InterPred(channel, &args[1]);
}

u32 MI_VENC_IOCTL_GetH265SliceSplit(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_GetH265SliceSplit";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x27f, channel);
	return MI_VENC_IMPL_GetH265SliceSplit((int)channel, (u8 *)&args[1]);
}

int MI_VENC_IOCTL_SetH265SliceSplit(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetH265SliceSplit";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x271, channel);
	return MI_VENC_IMPL_SetH265SliceSplit(channel, args + 1);
}

int MI_VENC_IOCTL_GetH264Vui(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_GetH264Vui";
	const char *const path = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(path))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x264, channel);
	return MI_VENC_IMPL_GetH264Vui(channel, args + 1);
}

int MI_VENC_IOCTL_SetH264Vui(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetH264Vui";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x256, channel);
	return MI_VENC_IMPL_SetH264Vui(channel, args + 1);
}

int MI_VENC_IOCTL_GetH264Dblk(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetH264Dblk";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x248, channel);
	return MI_VENC_IMPL_GetH264Dblk(channel, args + 1);
}

int MI_VENC_IOCTL_SetH264Dblk(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetH264Dblk";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x23a, channel);
	return MI_VENC_IMPL_SetH264Dblk(channel, args + 1);
}

int MI_VENC_IOCTL_GetH264Entropy(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetH264Entropy";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x22c, channel);
	return MI_VENC_IMPL_GetH264Entropy(channel, args + 1);
}

int MI_VENC_IOCTL_SetH264Entropy(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetH264Entropy";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m",
					 func_name, 0x21e, channel);
	return MI_VENC_IMPL_SetH264Entropy(channel, args + 1);
}

int MI_VENC_IOCTL_GetH264Trans(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetH264Trans";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m",
					 func_name, 0x210, channel);
	return MI_VENC_IMPL_GetH264Trans(channel, args + 1);
}

int MI_VENC_IOCTL_SetH264Trans(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetH264Trans";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m",
					 func_name, 0x202, channel);
	return MI_VENC_IMPL_SetH264Trans(channel, args + 1);
}

int MI_VENC_IOCTL_GetH264IntraPred(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetH264IntraPred";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m",
					 func_name, 500, channel);
	return MI_VENC_IMPL_GetH264IntraPred(channel, args + 1);
}

int MI_VENC_IOCTL_SetH264IntraPred(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetH264IntraPred";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m",
					 func_name, 0x1e6, channel);
	return MI_VENC_IMPL_SetH264IntraPred(channel, (u8 *)(args + 1));
}

int MI_VENC_IOCTL_GetH264InterPred(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetH264InterPred";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m",
					 func_name, 0x1d8, channel);
	return MI_VENC_IMPL_GetH264InterPred(channel, (u8 *)(args + 1));
}

int MI_VENC_IOCTL_SetH264InterPred(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetH264InterPred";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m",
					 func_name, 0x1ca, channel);
	return MI_VENC_IMPL_SetH264InterPred(channel, args + 1);
}

int MI_VENC_IOCTL_GetH264SliceSplit(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetH264SliceSplit";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m",
					 func_name, 0x1bc, channel);
	return MI_VENC_IMPL_GetH264SliceSplit(channel, (u8 *)(args + 1));
}

int MI_VENC_IOCTL_SetH264SliceSplit(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_SetH264SliceSplit";
	const char *const path = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(path))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x1ae, channel);
	return MI_VENC_IMPL_SetH264SliceSplit(channel, args + 1);
}

u32 MI_VENC_IOCTL_GetRoiBgFrameRate(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_GetRoiBgFrameRate";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x1a0, channel);
	return MI_VENC_IMPL_GetRoiBgFrameRate((int)channel, &args[1]);
}

int MI_VENC_IOCTL_SetRoiBgFrameRate(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_SetRoiBgFrameRate";
	const char *const path = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(path))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x192, channel);
	return MI_VENC_IMPL_SetRoiBgFrameRate(channel, args + 1);
}

int MI_VENC_IOCTL_GetRoiCfg(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_GetRoiCfg";
	const char *const path = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 index = args[1];
	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(path))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x184, channel);
	return MI_VENC_IMPL_GetRoiCfg(channel, index, args + 2);
}

u32 MI_VENC_IOCTL_SetRoiCfg(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetRoiCfg";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x175, channel);
	return MI_VENC_IMPL_SetRoiCfg(channel, args + 1);
}

int MI_VENC_IOCTL_CloseFd(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_CloseFd";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x167, channel);
	return MI_VENC_IMPL_CloseFd(channel);
}

int MI_VENC_IOCTL_GetFd(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_GetFd";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;
	int fd;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x158, channel, args[1]);
	fd = MI_VENC_IMPL_GetFd(channel);
	args[1] = fd;
	return fd > 0 ? 0 : 0xa002201f;
}

u32 MI_VENC_IOCTL_GetH264IdrPicId(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetH264IdrPicId";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x14b, channel);
	return MI_VENC_IMPL_GetH264IdrPicId(channel, args + 1);
}

u32 MI_VENC_IOCTL_SetH264IdrPicId(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetH264IdrPicId";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x13d, channel);
	return MI_VENC_IMPL_SetH264IdrPicId(channel, args + 1);
}

int MI_VENC_IOCTL_EnableIdr(u32 *context, u32 *args, u32 reserved)
{
	const char *const name = "MI_VENC_IOCTL_EnableIdr";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u8 enable = ((u8 *)args)[4];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x12f, channel, reserved);
	return MI_VENC_IMPL_EnableIdr(channel, enable);
}

int MI_VENC_IOCTL_RequestIdr(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_RequestIdr";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u8 enable = ((u8 *)args)[4];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0x121, channel);
	return MI_VENC_IMPL_RequestIdr(channel, enable);
}

u32 MI_VENC_IOCTL_GetMaxStreamCnt(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetMaxStreamCnt";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	int channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x113, channel);
	return MI_VENC_IMPL_GetMaxStreamCnt(channel, args + 1);
}

u32 MI_VENC_IOCTL_SetMaxStreamCnt(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetMaxStreamCnt";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	int channel = args[0];
	u32 max_stream_count = args[1];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x105, channel);
	return MI_VENC_IMPL_SetMaxStreamCnt(channel, max_stream_count);
}

int MI_VENC_IOCTL_InsertUserData(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_InsertUserData";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 data = args[1];
	u32 length = args[2];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0xf7, channel);
	return MI_VENC_IMPL_InsertUserData(channel, data, length);
}

int MI_VENC_IOCTL_ReleaseStream(u32 *context, u32 *args, u32 reserved)
{
	const char *const name = "MI_VENC_IOCTL_ReleaseStream";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0xe8, channel, reserved);
	return MI_VENC_IMPL_ReleaseStream(channel, args + 1);
}

int MI_VENC_IOCTL_GetStream(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_GetStream";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 timeout = args[0x13];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0xda, channel);
	return MI_VENC_IMPL_GetStream(channel, args + 1, timeout);
}

u32 MI_VENC_IOCTL_GetChnAttr(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_GetChnAttr";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0xcb, channel);
	return MI_VENC_IMPL_GetChnAttr(channel, args + 1);
}

u32 MI_VENC_IOCTL_SetChnAttr(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_SetChnAttr";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0xbd, channel);
	return MI_VENC_IMPL_SetChnAttr(channel, args + 1);
}

u32 MI_VENC_IOCTL_Query(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_Query";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0xaf, channel);
	return MI_VENC_IMPL_Query(channel, args + 1);
}

int MI_VENC_IOCTL_StopRecvPic(u32 *context, u32 *args)
{
	const char *const name = "MI_VENC_IOCTL_StopRecvPic";
	const char *const path = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(path))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", name, 0xa1, channel);
	return MI_VENC_IMPL_StopRecvPic(channel);
}

int MI_VENC_IOCTL_StartRecvPicEx(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_StartRecvPicEx";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c) > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x95, channel);
	return MI_VENC_IMPL_StartRecvPicEx(channel, args + 1);
}

int MI_VENC_IOCTL_StartRecvPic(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_StartRecvPic";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x87, channel);
	return MI_VENC_IMPL_StartRecvPic(channel);
}

u32 MI_VENC_IOCTL_ResetChn(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_ResetChn";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x7b, channel);
	return MI_VENC_IMPL_ResetChn(channel);
}

int MI_VENC_IOCTL_DestroyChn(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_DestroyChn";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x6f, channel);
	return MI_VENC_IMPL_DestroyChn(channel);
}

int MI_VENC_IOCTL_CreateChn(u32 *context, u32 *args)
{
	const char *const func_name = "MI_VENC_IOCTL_CreateChn";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/venc_ioctl.c";
	u32 channel = args[0];
	u32 level;

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_venc_data + 0x0)));
	level = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x14c);
	context[2] = (u32)&(*(u32 *)((char *)&mi_venc_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch %d.\n\033[0m", func_name, 0x61, channel);
	return MI_VENC_IMPL_CreateChn(channel, args + 1);
}

u32 MI_DEVICE_Instance(void)
{
    return (u32)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x150);
}

u32 MI_DEVICE_GetSelfDir(void)
{
    return *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0)) + 0x158);
}

int MI_VENC_RequestIrq(unsigned int irq, irq_handler_t handler,
                       const char *name, void *dev)
{
    int ret = request_threaded_irq(irq, handler, NULL, 0x80, name, dev);

    return -(ret != 0);
}

int MI_VENC_FreeIrq(unsigned int irq, void *dev_id)
{
    free_irq(irq, dev_id);
    return 0;
}

int MHAL_VENC_DummyCreateDevice(void *arg1, u32 *arg2)
{
    if (!arg2)
        return -1;
    *arg2 = 0;
    return 0;
}

int MHAL_VENC_DummyDestroyDevice(int arg1)
{
    return -(int)(arg1 == 0);
}

u32 MHAL_VENC_DummyCreateInstance(u32 *instances, u32 **instance_out)
{
	u32 i;

	if (!instances || !instance_out)
		return 0xffffffff;
	for (i = 0; i != 16; i++) {
		u32 *instance = (u32 *)((u8 *)instances + i * 0xc);

		if (*(u8 *)&instance[2] == 0) {
			*instance_out = instance;
			instance[1] = 0;
			instance[0] = 0;
			*(u8 *)&instance[2] = 1;
			return 0;
		}
	}
	return 0xfffffffd;
}

int MHAL_VENC_DummyDestroyInstance(void *arg1)
{
    if (!arg1)
        return -1;
    *((u8 *)arg1 + 8) = 0;
    return 0;
}

int MHAL_VENC_DummyQueryBufSize(void *arg1, void *arg2)
{
    if (arg1 == NULL || arg2 == NULL)
        return -1;

    *(u32 *)((u8 *)arg2 + 0x18) = 100;
    *(u32 *)((u8 *)arg2 + 0x28) = 200;
    return 0;
}

u32 MHAL_VENC_DummySetParam(int handle, u32 command, u32 *param)
{
 if (!handle)
  return 0xffffffff;
 switch (command) {
 case 0x80000000:
 case 0x8000000c:
 case 0x80010000:
 case 0x8001000a:
 case 0x80020001:
 case 0x80030005:
  return 0;
 case 0x80030004:
  return param[0] == 0xd8 && param[1] == 1 ? 0 : 0xfffffffe;
 default:
  return 0xfffffffd;
 }
}

int MHAL_VENC_DummyCheckEncodeArgs(void *instance, void *args)
{
	if (!instance || !args)
		return -1;
	return *(u32 *)((u8 *)args + 0x10) ? -3 : 0;
}

int MHAL_VENC_DummyEncodeDone(u32 *arg1, void *arg2)
{
    if (arg1 == NULL || arg2 == NULL)
        return -1;

    *(u32 *)((u8 *)arg2 + 0x18) = *arg1;
    arg1[1]++;
    return 0;
}

/*
 * ISR entry (+0xc) of the dummy encoder's ops table at .data + 0x24c.
 *
 * Uncertain: the body ignores its arguments. The signature comes from
 * MHAL_VENC_IsrProc, which calls this slot with the device handle in r0 and
 * tests the returned status. The status may be signed in the vendor source.
 */
u32 MHAL_VENC_DummyIsrProc(void *device)
{
	return 0;
}

int MHAL_VENC_DummyMapBuffers(void *buffer, void **first, void **second)
{
	u8 *p = buffer;

	if (!p)
		return -14;
	*first = *(void **)(p + 0x40);
	*second = *(void **)(p + 0x58);
	if (*first && *second)
		return 0;
	*first = mi_sys_Vmap(*(u64 *)(p + 0x28), 0x80, 0);
	if (!*first)
		return -4;
	*second = mi_sys_Vmap(*(u64 *)(p + 0x68), 0x80, 0);
	if (!*second) {
		mi_sys_UnVmap(*first);
		return -6;
	}
	return 1;
}

u32 MHAL_VENC_DummyGetDevConfig(int arg1, u32 command, u32 *config)
{
    if (!arg1)
        return 0xffffffff;
    if (command == 0x80030002) {
        if (config[0] != 0xc || config[1] != 1)
            return 0xfffffffe;
        config[2] = 0;
        return 0;
    }
    if (command != 0x80030003 && command != 0x80030001)
        return 0xfffffffd;
    if (command == 0x80030001) {
        if (config[0] != 0xc || config[1] != 1)
            return 0xfffffffe;
        config[2] = 10000;
    }
    return 0;
}

u32 MHAL_VENC_DummyGetParam(int handle, u32 command, u32 *param)
{
    if (!handle)
        return 0xffffffff;
    if (command == 0x8000000b) {
        if (param[0] == 0x28 && param[1] == 2) {
            *((u8 *)param + 16) = 0;
            return 0;
        }
        return 0xfffffffe;
    }
    return command == 0x80030005 ? 0 : 0xfffffffd;
}

/*
 * Fake encode: writes "dumyNN" to the second buffer, where NN is the word at
 * instance + 4 modulo 100, and stores 7 in the first instance word.
 *
 * Returns -101 once the frame is written, whether or not the buffers were
 * mapped here. The Mfe and Mhe variants return 0 at the same point. The exit
 * log is only reached when the buffers were mapped here. Both are kept as in
 * the binary.
 *
 * Uncertain: the meaning of the instance words, of the value 7 and of -101.
 * The r2 pushed on entry is taken as stack padding, as it is never read.
 */
int MHAL_VENC_DummyEncodeOneFrame(void *instance, void *args)
{
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/src/mhal_venc_dummy.c";
	u32 *words = instance;
	void *first;
	void *second;
	char *text;
	int ret;
	int mapped;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(__func__) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", __func__, 0x148);

	ret = MHAL_VENC_DummyCheckEncodeArgs(instance, args);
	if (ret)
		return ret;

	/* Negative on failure, 1 if the buffers were mapped here, 0 if already mapped. */
	mapped = MHAL_VENC_DummyMapBuffers(args, &first, &second);
	if (mapped < 0)
		return mapped;

	strcpy(second, "dumy");
	text = second;
	text[4] = words[1] % 100 / 10 + '0';
	text[5] = words[1] % 10 + '0';
	text[6] = '\0';
	words[0] = 7;

	if (mapped == 1) {
		mi_sys_UnVmap(first);
		mi_sys_UnVmap(second);
		if (MI_DEVICE_GetDebugLevel() > 3 ||
		    MI_DEVICE_IsDebugFuncMatch(__func__) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", __func__, 0x15e);
	}
	return -101;
}

/*
 * Fake H.264 encode: writes "h264NN" to the second buffer, where NN is the
 * word at instance + 4 modulo 100, and stores 7 in the first instance word.
 *
 * Uncertain: nothing in the module refers to this function, so the parameters
 * come from the two helpers it calls. The meaning of the instance words and of
 * the value 7 is unknown. The r2 pushed on entry is taken as stack padding, as
 * it is never read.
 */
int MHAL_VENC_DummyMfeEncodeOneFrame(void *instance, void *args)
{
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/src/mhal_venc_dummy.c";
	u32 *words = instance;
	void *first;
	void *second;
	char *text;
	int ret;
	int mapped;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(__func__) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", __func__, 0x170);

	ret = MHAL_VENC_DummyCheckEncodeArgs(instance, args);
	if (ret)
		return ret;

	/* Negative on failure, 1 if the buffers were mapped here, 0 if already mapped. */
	mapped = MHAL_VENC_DummyMapBuffers(args, &first, &second);
	if (mapped < 0)
		return mapped;

	strcpy(second, "h264");
	text = second;
	text[4] = words[1] % 100 / 10 + '0';
	text[5] = words[1] % 10 + '0';
	text[6] = '\0';
	words[0] = 7;

	if (mapped == 1) {
		mi_sys_UnVmap(first);
		mi_sys_UnVmap(second);
	}
	return 0;
}

/*
 * Fake H.265 encode: writes "h265NN" to the second buffer, where NN is the
 * word at instance + 4 modulo 100, and stores 7 in the first instance word.
 *
 * Uncertain: nothing in the module refers to this function, so the parameters
 * come from the two helpers it calls. The meaning of the instance words and of
 * the value 7 is unknown. The r2 pushed on entry is taken as stack padding, as
 * it is never read.
 */
int MHAL_VENC_DummyMheEncodeOneFrame(void *instance, void *args)
{
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/src/mhal_venc_dummy.c";
	u32 *words = instance;
	void *first;
	void *second;
	char *text;
	int ret;
	int mapped;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(__func__) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", __func__, 0x197);

	ret = MHAL_VENC_DummyCheckEncodeArgs(instance, args);
	if (ret)
		return ret;

	/* Negative on failure, 1 if the buffers were mapped here, 0 if already mapped. */
	mapped = MHAL_VENC_DummyMapBuffers(args, &first, &second);
	if (mapped < 0)
		return mapped;

	strcpy(second, "h265");
	text = second;
	text[4] = words[1] % 100 / 10 + '0';
	text[5] = words[1] % 10 + '0';
	text[6] = '\0';
	words[0] = 7;

	if (mapped == 1) {
		mi_sys_UnVmap(first);
		mi_sys_UnVmap(second);
	}
	return 0;
}

/*
 * Fake JPEG encode: writes "jpegNN" to the second buffer, where NN is the
 * word at instance + 4 modulo 100, and stores 7 in the first instance word.
 *
 * Uncertain: nothing in the module refers to this function, so the parameters
 * come from the two helpers it calls. The meaning of the instance words and of
 * the value 7 is unknown. The r2 pushed on entry is taken as stack padding, as
 * it is never read.
 */
int MHAL_VENC_DummyJpegEncodeOneFrame(void *instance, void *args)
{
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/src/mhal_venc_dummy.c";
	u32 *words = instance;
	void *first;
	void *second;
	char *text;
	int ret;
	int mapped;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(__func__) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", __func__, 0x1be);

	ret = MHAL_VENC_DummyCheckEncodeArgs(instance, args);
	if (ret)
		return ret;

	/* Negative on failure, 1 if the buffers were mapped here, 0 if already mapped. */
	mapped = MHAL_VENC_DummyMapBuffers(args, &first, &second);
	if (mapped < 0)
		return mapped;

	strcpy(second, "jpeg");
	text = second;
	text[4] = words[1] % 100 / 10 + '0';
	text[5] = words[1] % 10 + '0';
	text[6] = '\0';
	words[0] = 7;

	if (mapped == 1) {
		mi_sys_UnVmap(first);
		mi_sys_UnVmap(second);
	}
	return 0;
}

u32 MHAL_VENC_DummyWaitCmdQ(void)
{
    return 0;
}

void InitKernelEnv(void)
{
	(*(mm_segment_t *)((char *)mi_venc_bss + 0x450)) = get_fs();
	/* Stock changes the saved limit without updating the ARM domain. */
	current_thread_info()->addr_limit = KERNEL_DS;
}

struct file *OpenFile(const char *path, int flags, u16 mode)
{
	InitKernelEnv();
	return filp_open(path, flags, mode);
}

ssize_t ReadFile(struct file *file, char __user *buffer, size_t count)
{
    if (!file->f_op || !file->f_op->read)
        return -1;
    return file->f_op->read(file, buffer, count, &file->f_pos);
}

ssize_t WriteFile(struct file *file, const char __user *buffer, size_t count)
{
    return vfs_write(file, buffer, count, &file->f_pos);
}

int CloseFile(struct file *file)
{
	filp_close(file, NULL);
	current_thread_info()->addr_limit = (*(mm_segment_t *)((char *)mi_venc_bss + 0x450));
	return 0;
}

u32 GetFileAttr(struct file *file, u32 *size)
{
	if (!size || !file || !file->f_inode)
		return (u32)-1;

	*size = (u32)file->f_inode->i_size;
	return 0;
}

void mi_venc_InitSw(u32 *state, u32 arg2, u32 arg3, u32 arg4, u32 arg5)
{
	if (!state)
		return;
	memset(state, 0, 0xb0);
	state[0] = arg2;
	state[1] = arg3;
	state[2] = arg4;
	state[3] = arg5;
	*((u8 *)state + 0xac) = 1;
}

void mi_venc_ResetSw(void *state)
{
    if (!state)
        return;

    memset((u8 *)state + 0x10, 0, 0xa0);
    *(u32 *)((u8 *)state + 0x60) = 0xffffffff;
    *(u32 *)((u8 *)state + 0x64) = 0xffffffff;
    *(u32 *)((u8 *)state + 0x68) = 0xffffffff;
    *(u32 *)((u8 *)state + 0x6c) = 0xffffffff;
    *(u32 *)((u8 *)state + 0x70) = 0xffffffff;
    *(u32 *)((u8 *)state + 0x74) = 0xffffffff;
    *((u8 *)state + 0xac) = 1;
}

void mi_venc_RecSwStart(u8 *state, u32 channel)
{
	if (!state || channel >= 3)
		return;

	if (state[0xac]) {
		mi_venc_ResetSw(state);
		state[0xac] = 0;
		do_gettimeofday((struct timeval *)(state + 0x10));
	}
	do_gettimeofday((struct timeval *)(state + (channel + 3) * 8));
	state[channel + 0x90] = 1;
}

u8 mi_venc_RecSwEnd(u8 *state, u32 channel, u32 amount)
{
 u32 *p = (u32 *)state, *q, elapsed, high, old;
 u8 active;
 void (*callback)(u8 *, u32);
 if (!state || channel > 2) return 0;
 active = state[0x90 + channel];
 if (!active) return 0;
 q = p + channel * 2;
 do_gettimeofday((struct timeval *)(q + 0x12));
 p[0x28] = 1000000U * (q[0x12] - p[4]) + q[0x13] - p[5];
 old = p[0x29];
 p[0x29] += amount;
 if (p[0x29] < old) printk("Stop watch value overflows\n");
 if (!channel) p[0x2a]++;
 elapsed = 1000000U * (q[0x12] - q[6]) + q[0x13] - q[7];
 high = (s32)elapsed >> 31;
 old = q[0xc];
 q[0xc] += elapsed;
 q[0xd] += high + (q[0xc] < old);
 if (high < q[0x19] || (high == q[0x19] && elapsed < q[0x18])) {
  q[0x18] = elapsed; q[0x19] = high;
 }
 if (high > q[0x1f] || (high == q[0x1f] && elapsed > q[0x1e])) {
  q[0x1e] = elapsed; q[0x1f] = high;
 }
 if (channel == 2 || !(q[0xe] | q[0xf])) {
  if (p[1] && p[0x28] >= p[1]) {
   p[0x29] -= amount;
   p[0x2a]--;
  } else if (!p[0] || p[0x2a] < p[0]) goto out;
  elapsed = 1000000U * (q[0x12] - p[4]) + q[0x13] - p[5];
  p[0x26] = elapsed; p[0x27] = (s32)elapsed >> 31;
  callback = (void (*)(u8 *, u32))p[2];
  if (callback) callback(state, p[3]);
  state[0xac] = 1;
 }
out:
 state[0x90 + channel] = 0;
 return active;
}

void mi_venc_PrintHex(const char *label, const u8 *buf, int len)
{
    int i;

    printk("%s\nOffset(h) \n00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F\n----------------------------------------------------------", label);
    for (i = 0; i < len; i++) {
        if ((i & 0xf) == 0xf)
            printk("\n");
        printk("%02X ", buf[i]);
    }
    printk("\n");
}

void MI_VENC_VAT_CheckSum(u32 *checksum, u32 arg2, u32 arg3, u32 arg4,
			  u32 arg5)
{
	u32 context[20];
	const u8 *context_bytes = (const u8 *)context;

	memset(checksum, 0, 6);
	memset(context, 0, sizeof(context));
	context[19] = 2;
	cipher_sha_init(context);
	context[8] = arg3;
	context[9] = arg5;
	cipher_sha_update(context);
	cipher_sha_final(context);
	checksum[0] = get_unaligned((const u32 *)(context_bytes + 14));
	*(u16 *)(checksum + 1) = get_unaligned((const u16 *)(context_bytes + 18));
}

int MI_VENC_VAT_RBSPtoEBSP(int output, u8 *input, int length)
{
    u32 zero_count = 0;
    int output_length = 0;
    u8 *cursor = input;

    while ((int)(cursor - input) < length) {
        if (zero_count == 2) {
            u8 value = *cursor;

            if ((value & 0xfc) == 0) {
                *(u8 *)(output + output_length) = 3;
                output_length++;
                zero_count = value & 0xfc;
            }
        }
        *(u8 *)(output + output_length) = *cursor;
        if (*cursor == 0)
            zero_count++;
        else
            zero_count = 0;
        output_length++;
        cursor++;
    }
    return output_length;
}

u32 MI_VENC_VAT_SetCustomID(u32 value_low, u32 value_high)
{
    u32 value[2] = { value_low, value_high };
    u8 *bytes = (u8 *)value;
    int i;

    for (i = 0; i < 5; i++)
        ((u8 *)((char *)&mi_venc_data + 0x288))[i] = bytes[i];
    return 0;
}

int MI_VENC_VAT_GetCFDOffset(u8 *data, u32 length)
{
 u32 window, limit, offset = 0;
 if (length < 4 || !data)
  return 0;
 limit = length < 300 ? length - 4 : 300;
 window = ((u32)data[0] << 16) | ((u32)data[1] << 8) | data[2];
 while (offset != limit) {
  u32 header, type;
  window = (window << 8) + data[offset + 3];
  if (window == 1) {
   header = data[offset + 4];
   type = (header & 0x7f) >> 1;
   if ((header & 0x1b) == 1 || type - 1 < 2 || type == 0x13)
    return offset;
  }
  offset++;
 }
 return (int)0xa0022005;
}

/*
 * Fills a 44-byte record about the size bytes at the physical address phys:
 *
 *   0x00      random offset (0..31), at most size / 16
 *   0x01      24-bit size, masked with the custom ID, big endian
 *   0x04      time slot, then call count in that slot, both big endian u16
 *   0x08      four 6-byte checksums, or random bytes
 *   0x20      low 6 bytes of the chip UUID, big endian
 *   0x26      custom ID
 *   0x2b      0x73
 *
 * MI_VENC_VAT_CheckSum takes the 64-bit address in r2:r3. r1 is only the
 * alignment gap before that pair: the binary never sets it and the callee never
 * reads it. The finished definition exposes the gap as arg2, so 0 is passed.
 *
 * Vendor bug, kept: the slot is kept in 16 bits but compared with the whole
 * quotient. Once the boot time is past 65535 * 900 s (late 1971) they never
 * match, and the call count stays 0. The bytes go into the stream for a checker
 * that is not known, so they are left as they are.
 *
 * Uncertain: the purpose of the 0x0045c409 mask and of the final 0x73. The
 * field descriptions above come from the code, not from vendor names.
 */
int MI_VENC_VAT_GetAntiTamperBytes(u64 phys, u32 size, u8 *out)
{
	struct timespec64 boot;
	u32 sum[2];
	u64 uuid;
	u64 addr;
	u8 rnd = 0;
	int offset;
	int coded_size;
	int slot;
	int i;
	u32 quarter;
	u32 half;
	u32 len;

	if (!phys || !out || !size)
		return 0;

	quarter = size >> 2;
	get_random_bytes(&rnd, 1);
	offset = rnd & 0x1f;
	while (offset > (int)quarter >> 2)
		offset >>= 1;
	out[0] = offset;

	if (size < 0x1000000)
		coded_size = (((((u8 *)((char *)&mi_venc_data + 0x288))[3] << 8) | (((u8 *)((char *)&mi_venc_data + 0x288))[2] << 16) |
			       ((u8 *)((char *)&mi_venc_data + 0x288))[4]) & 0x0045c409) ^ size;
	else
		coded_size = 0xffffff;
	out[3] = coded_size;
	out[1] = coded_size >> 16;
	out[2] = coded_size >> 8;

	getboottime64(&boot);
	slot = (int)boot.tv_sec / 900;
	if (((u16 *)((char *)mi_venc_bss + 0x454))[0] == slot) {
		((u16 *)((char *)mi_venc_bss + 0x454))[1]++;
	} else {
		((u16 *)((char *)mi_venc_bss + 0x454))[0] = slot;
		((u16 *)((char *)mi_venc_bss + 0x454))[1] = 0;
	}
	out[5] = ((u16 *)((char *)mi_venc_bss + 0x454))[0];
	out[4] = ((u16 *)((char *)mi_venc_bss + 0x454))[0] >> 8;
	out[7] = ((u16 *)((char *)mi_venc_bss + 0x454))[1];
	out[6] = ((u16 *)((char *)mi_venc_bss + 0x454))[1] >> 8;

	if (coded_size <= 0x1f || coded_size == 0xffffff) {
		get_random_bytes(out + 8, 24);
	} else {
		half = size >> 1;
		len = quarter + offset;

		/* The second and fourth results are stored out of order. */
		MI_VENC_VAT_CheckSum(sum, 0, lower_32_bits(phys),
				     upper_32_bits(phys), len);
		memcpy(out + 0x08, sum, 6);

		addr = phys + quarter + offset;
		MI_VENC_VAT_CheckSum(sum, 0, lower_32_bits(addr),
				     upper_32_bits(addr), half - len);
		memcpy(out + 0x14, sum, 6);

		addr = phys + half;
		MI_VENC_VAT_CheckSum(sum, 0, lower_32_bits(addr),
				     upper_32_bits(addr), len);
		memcpy(out + 0x1a, sum, 6);

		addr = phys + half + quarter + offset;
		MI_VENC_VAT_CheckSum(sum, 0, lower_32_bits(addr),
				     upper_32_bits(addr), size - half - len);
		memcpy(out + 0x0e, sum, 6);
	}

	uuid = 0;
	msys_read_uuid(&uuid);
	for (i = 0; i < 6; i++)
		out[0x20 + i] = uuid >> ((5 - i) * 8);
	for (i = 0; i < 5; i++)
		out[0x26 + i] = ((u8 *)((char *)&mi_venc_data + 0x288))[i];
	out[0x2b] = 0x73;
	return 0;
}

/*
 * Callback that _MI_VENC_CreateDevice passes to mi_venc_InitSw. stats is the
 * 0xb0-byte state mi_venc_InitSw sets up; report is the device context.
 * 0x2c0 receives the rate, 0x2c2 its two decimals.
 * Uncertain: the names. stats + 0xa0 is taken as elapsed microseconds and
 * stats + 0xa8 as a frame count from the arithmetic and the function name only.
 */
void _MI_VENC_ReportDevFps(const u8 *stats, u8 *report)
{
	u32 elapsed;
	u32 frames;
	u32 scaled_frames;

	if (!report)
		return;
	elapsed = *(const u32 *)(stats + 0xa0);
	if (!elapsed)
		return;

	frames = *(const u32 *)(stats + 0xa8) - 1;
	*(u16 *)(report + 0x2c0) = (u64)frames * 1000000 / elapsed;

	/* The stock calculation wraps the scaled frame count at 32 bits. */
	frames = *(const u32 *)(stats + 0xa8) - 1;
	scaled_frames = frames * 100000000U;
	*(u16 *)(report + 0x2c2) = (scaled_frames / elapsed) % 100;
}

/*
 * Callback that MI_VENC_IMPL_CreateChn passes to mi_venc_InitSw for its two
 * per-channel stopwatches; mi_venc_RecSwEnd calls it with the 0xb0-byte
 * stopwatch state and the channel number. stats + 4 is the period limit in
 * microseconds: the stopwatch set up with 9995000 reports to the channel
 * state at 0x718, any other to 0x710.
 * In the report, +0 is the bit rate, +4 the frame rate and +6 its two decimals;
 * _MI_VENC_OnDumpChannelAttr prints them as "kbps", "Fps_1s" and "Fps10s".
 * Uncertain: the parameter and local names. stats + 0x98 (64-bit elapsed
 * microseconds), + 0xa4 (byte sum) and + 0xa8 (count) follow mi_venc_RecSwEnd
 * and those column labels.
 */
void _MI_VENC_ReportChnFps(const u8 *stats, int channel)
{
	u64 elapsed;
	u8 *report;

	/* The stock check is signed and does not reject negative channels. */
	if (channel >= 16)
		return;

	elapsed = *(const u64 *)(stats + 0x98);
	report = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	if (*(const u32 *)(stats + 4) == 9995000)
		report += 0x718;
	else
		report += 0x710;
	if (!elapsed)
		return;

	*(u16 *)(report + 4) = (u64)*(const u32 *)(stats + 0xa8) * 1000000 / elapsed;
	/* The quotient is cut to 32 bits before the remainder is taken. */
	*(u16 *)(report + 6) =
		(u32)((u64)*(const u32 *)(stats + 0xa8) * 100000000 / elapsed) % 100;
	*(u32 *)report = (u64)*(const u32 *)(stats + 0xa4) * 8000 / elapsed;
}

void _MI_VENC_ReportDevUtil(const u8 *stats, u8 *report)
{
	const u64 *sample;
	u16 *value;
	u64 total;

	if (!report)
		return;
	total = *(const u64 *)(stats + 0x98);
	sample = (const u64 *)(stats + 0x30);
	value = (u16 *)(report + 0x2c4);
	while (value != (u16 *)(report + 0x2ca)) {
		if (total)
			*value = (*sample * 100) / total;
		if (value[3] < value[0])
			value[3] = value[0];
		sample++;
		value++;
	}
}

u32 _MI_VENC_OnBindOutputPort(void)
{
    return 0;
}

int _MI_VENC_OnUnBindOutputPort(void)
{
	return 0;
}

u32 _MI_VENC_OnDumpDevAttr(int (*emit)(void *, ...), void *context, u32 device)
{
 u16 flags = 0;
 u8 *present = (u8 *)&flags;
 u32 first, last, i;
 u8 *s, *d;
 /* The stock path only marks devices in all-device mode. */
 if ((*(u32 *)((char *)&mi_venc_data + 0x290))) {
  for (i = 0, s = ((u8 *)((char *)mi_venc_bss + 0x458)); i < 16; i++, s += 0x908) {
   u32 owner = *(u32 *)(s + 0x2c);
   if (s[8] && owner)
    present[*(u32 *)(owner + 4)] = 1;
  }
  emit(emit, context, "\n------------------------------ All VENC Dev info ------------------------------", device);
 }
 first = (*(u32 *)((char *)&mi_venc_data + 0x290)) ? 0 : device;
 last = (*(u32 *)((char *)&mi_venc_data + 0x290)) ? 1 : device;
 emit(emit, context, "\n------------------------------- VENC%2d Dev info -------------------------------\n", device);
 emit(emit, context, "%7s%8s%10s%9s%8s%12s%15s%15s%15s%12s\n", "DevId", "CmdqId", "CmdqSize", "CmdqCnt", "IrqNum", "IsrTotalCnt", "IsrFrmDoneCnt", "IsrBufFullCnt", "IsrRingFullCnt", "IsrOtherCnt");
 for (i = first; i <= last; i++) {
  int cmdq;
  s = ((u8 *)((char *)mi_venc_bss + 0x458)) + 0x908c + i * 0x300;
  d = (u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x290)) + 4 + i * 0xa4;
  if (!present[i]) continue;
  cmdq = *(u32 *)(d + 8) ? *(u32 *)(s + 0xc0) : -1;
  if (cmdq == 3) cmdq = -1;
  emit(emit, context, "%7d%8d%10d%9d", *(u32 *)s, cmdq, *(u32 *)(s + 0xc4), *(u32 *)(s + 0xc8));
  if (!i)
   emit(emit, context, "%4d/%d", *(u32 *)(((u8 *)((char *)mi_venc_bss + 0x458)) + 0x915c), *(u32 *)(((u8 *)((char *)mi_venc_bss + 0x458)) + 0x9158));
  else
   emit(emit, context, "%8d", *(u32 *)(s + 0xd4));
  emit(emit, context, "%12d", *(u32 *)(s + 0x2cc));
  emit(emit, context, "%15d", *(u32 *)(s + 0x2d0));
  emit(emit, context, "%15d", *(u32 *)(s + 0x2d4));
  emit(emit, context, "%15d", *(u32 *)(s + 0x2d8));
  emit(emit, context, "%12d\n", *(u32 *)(s + 0x2dc));
 }
 emit(emit, context, "%7s%8s%8s%8s%8s%8s%8s%12s%4s\n", "DevId", "Status", "UtilHw", "UtilMi", "PeakHw", "PeakMi", "FPS", "MbRate", " %");
 for (i = first; i <= last; i++) {
  u32 rate;
  s = ((u8 *)((char *)mi_venc_bss + 0x458)) + 0x908c + i * 0x300;
  if (!present[i]) continue;
  rate = *(u32 *)(s + 20);
  emit(emit, context, "%7d%8d%8d%8d%8d%8d%5d.%02d%12d%4d\n", *(u32 *)s, *(u32 *)(s + 0xac), *(u16 *)(s + 0x2c0), *(u16 *)(s + 0x2c2), *(u16 *)(s + 0x2c6), *(u16 *)(s + 0x2c8), *(u16 *)(s + 0x2bc), *(u16 *)(s + 0x2be), rate, rate * 100 / mi_venc_rodata_0878[i * 6 + 5]);
 }
 return 0;
}

u32 _MI_VENC_OnDumpChannelAttr(int (*emit)(void *, ...), void *context, int device)
{
 int i;
 u8 *s;
 u32 owner = (u32)(((u8 *)((char *)mi_venc_bss + 0x458)) + device * 0x300 + 37000);
 emit(emit, context, "\n------------------------------- VENC%2d CHN info -------------------------------\n", device);
 emit(emit, context, "%5s%7s%8s%10s%12s%9s%9s%11s\n", "ChnId", "DevId", "bStart", "RefMemPA", "RefMemSize", "AlMemPA", "AlMemVA", "AlMemSize");
 for (i = 0, s = ((u8 *)((char *)mi_venc_bss + 0x458)); i < 16; i++, s += 0x908) {
  u32 dev = *(u32 *)(s + 0x2c);
  if (s[8] && dev && ((*(u32 *)((char *)&mi_venc_data + 0x290)) || dev == owner))
   emit(emit, context, "%5d%7d%8d%10llX%12d%9llX%9p%11d\n", i, *(u32 *)(dev + 4), s[9], *(u64 *)(s + 0x30), *(u32 *)(s + 0x3c), *(u64 *)(s + 0x40), *(void **)(s + 0x48), *(u32 *)(s + 0x4c));
 }
 emit(emit, context, "%5s%7s%8s%6s%9s%13s%10s%10s%8s%8s%8s%8s\n", "ChnId", "State", "EnPred", "base", "enhance", "MaxStreamCnt", "FrameIdx", "Gardient", "Fps_1s", "kbps", "Fps10s", "kbps");
 for (i = 0, s = ((u8 *)((char *)mi_venc_bss + 0x458)); i < 16; i++, s += 0x908) {
  u32 dev = *(u32 *)(s + 0x2c);
  if (s[8] && dev && ((*(u32 *)((char *)&mi_venc_data + 0x290)) || dev == owner))
   emit(emit, context, "%5d%7d%8d%6d%9d%13d%10d%10d%5d.%02d%8d%5d.%02d%8d\n", i, *(u32 *)(s + 0x88c), s[0x1a8], *(u32 *)(s + 0x1a0), *(u32 *)(s + 0x1a4), *(u32 *)(s + 0x108), *(u16 *)(s + 0x8a4), *(u32 *)(s + 0x8f0), *(u16 *)(s + 0x714), *(u16 *)(s + 0x716), *(u32 *)(s + 0x710), *(u16 *)(s + 0x71c), *(u16 *)(s + 0x71e), *(u32 *)(s + 0x718));
 }
 emit(emit, context, "%5s%18s%15s%20s%20s%20s\n", "ChnId", "RingBufStartLine", "RingBufHeight", "EnqueTime", "CheckTime", "DequeTime");
 for (i = 0, s = ((u8 *)((char *)mi_venc_bss + 0x458)); i < 16; i++, s += 0x908) {
  u32 dev = *(u32 *)(s + 0x2c);
  if (s[8] && dev && ((*(u32 *)((char *)&mi_venc_data + 0x290)) || dev == owner))
   emit(emit, context, "%5d%18d%15d%20llu%20llu%20llu\n", i, *(u16 *)(s + 0x8a6), *(u16 *)(s + 0x8a8), *(u64 *)(s + 0x8f8), *(u64 *)(s + 0x900), *(u64 *)(s + 0x908));
 }
 return 0;
}

u32 _MI_VENC_OnHelp(int (*emit)(void *, ...), void *context,
		    u32 device, u32 arg4)
{
	u32 offset;
	char *args[2];

	emit(emit, context, "\n====================== MI_VENC Help =====================\n");
	args[1] = "-h";
	for (offset = 0; offset != 0xe0; offset += 0x10) {
		u8 *entry = ((u8 *)((char *)&mi_venc_data + 0x3dc)) + offset;
		int (*handler)(int (*)(void *, ...), void *, u32, u32,
			       char **, u32);

		handler = *(typeof(handler) *)(entry + 8);
		if (handler) {
			args[0] = *(char **)entry;
			emit(emit, context, "\n\033[1;33m%s\033[0m usage: ", args[0]);
			handler(emit, context, device, 2, args, arg4);
		}
	}
	return 0;
}

u32 _MI_VENC_OnDumpInputPortAttr(int (*emit)(void *, ...), void *context,
                                 int device)
{
    int index = 0;
    int first = 1;
    u8 *state = ((u8 *)((char *)mi_venc_bss + 0x458));
    const char *const banner = "----------------------------- InputPort of dev:%2d -----------------------------\n";
    const char *const header = "%5s%7s%8s%12s%6s%6s%10s%9s%10s\n";
    const char *const row = "%5d%7d%8d%6d/%-5d%6d%6d%10d%9d%10d\n";

    emit(emit, context, banner, device);
    do {
        if (state[8] && *(u32 *)(state + 0x2c) &&
            ((*(u32 *)((char *)&mi_venc_data + 0x290)) || *(u32 *)(state + 0x2c) ==
             (u32)(((u8 *)((char *)mi_venc_bss + 0x458)) + device * 0x300 + 37000))) {
            if (first)
                emit(emit, context, header, "ChnId", "Width", "Height",
                     "SrcFrmRate", "MaxW", "MaxH", "FrameCnt", "DropCnt", "BlockCnt");
            emit(emit, context, row, index,
                 **(u32 **)(state + 0x6d0), **(u32 **)(state + 0x6d4),
                 *(u32 *)(state + 0x6c8), *(u32 *)(state + 0x6cc),
                 **(u32 **)(state + 0x6d8), **(u32 **)(state + 0x6dc),
                 *(u32 *)(state + 0x6f0), *(u32 *)(state + 0x6f4),
                 *(u32 *)(state + 0x6f8));
            first = 0;
        }
        index++;
        state += 0x908;
    } while (index != 16);
    return 0;
}

u32 _MI_VENC_DequeueOutputTask(void)
{
	const char *const func = "_MI_VENC_DequeueOutputTask";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";

	if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", func, 0xe1d);
	if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", func, 0xe1e);
	return 1;
}

u32 _MI_VENC_CheckOutputTaskStatus(void)
{
	const char *const func_name = "_MI_VENC_CheckOutputTaskStatus";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";

	if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", func_name, 0xe16);
	if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", func_name, 0xe17);
	return 1;
}

void mi_venc_worker_thread_timeout_monitor(unsigned long data)
{
	int *device = *(int **)((u8 *)data + 8);

	mi_sys_NotifyWakeupISREvent(device, 0, 0, 0);
}

/*
 * mi_sys callback, installed at device + 0x64 by _MI_VENC_CreateDevice().
 * input and output are port ids: [0] module, [1] device, [2] channel,
 * [3] pass, [4] port.
 * arg4 is the bind info block mi_sys negotiated; word 3 is the bind type.
 *
 * Bind type 4 is E_MI_SYS_BIND_TYPE_REALTIME. It records the channel in the
 * device state (+0x2e4), which _MI_VENC_NeedIndividualWorkThread() reads.
 *
 *
 * Module id 7 is mi_vpe. The peer port kept at +0x884 for it is read
 * back by _MI_VENC_EnqueueInputTask().
 *
 * Uncertain: what state[8] is called ("created" is the likely reading), and
 * the meaning of the bare 0x1f error. arg1 is never read, and stock does not
 * look at the pass ids in input[3] and output[3].
 */
int _MI_VENC_OnBindInputPort(void *arg1, u32 *input, u32 *output, void *arg4)
{
	const char *const func = "_MI_VENC_OnBindInputPort";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	int channel = input[2];
	struct semaphore *sem;
	u32 bind_type;
	u8 *state;

	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0x1f;

	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	if (!state[8]) {
		up(sem);
		return 0x1f;
	}

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n\033[0m",
					 func, 0xf19, input[0], input[1],
					 input[2], input[4], output[0],
					 output[1], output[2], output[4]);

	if (output[0] == 7)
		*(u16 *)(state + 0x884) = output[4];

	bind_type = *(u32 *)((u8 *)arg4 + 0xc);
	*(u32 *)(state + 0x8a0) = bind_type;
	if (bind_type == 4)
		*(u32 *)(*(u8 **)(state + 0x2c) + 0x2e4) = *(u32 *)(state + 0xc);
	state[0x89c] = 1;

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: chnId[%u] bBind[%u] eBindType[%u]\n\033[0m",
					 func, 0xf26, *(u32 *)(state + 0xc),
					 state[0x89c], *(u32 *)(state + 0x8a0));

	up(sem);
	return 0;
}

int _MI_VENC_OnUnBindInputPort(void *context, u32 *input, u32 *output)
{
	const char *const name = "_MI_VENC_OnUnBindInputPort";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	int channel = input[2];
	u8 *state;
	struct semaphore *sem;

	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0x1f;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	if (!state[8]) {
		up(sem);
		return 0x1f;
	}
	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n\033[0m",
			name, 0xf3b, input[0], input[1], input[2], input[4],
			output[0], output[1], output[2], output[4]);
	state[0x89c] = 0;
	if (*(u32 *)(state + 0x8a0) == 4)
		*(u32 *)(*(u8 **)(state + 0x2c) + 0x2e4) = 0xffffffff;
	up(sem);
	return 0;
}

u32 _MI_VENC_OnGetInputPortBindCapability(u32 arg1, void *port, u32 *peer, void *caps)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	const char *const func = "_MI_VENC_OnGetInputPortBindCapability";
	u8 *config = (u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x290));
	u32 *flags;
	s32 channel;
	u8 *state;
	struct semaphore *sem;

	if (!caps) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xedd, "pstPortBindCaps == NULL");
		BUG();
	}
	flags = (u32 *)((u8 *)caps + 0xc);
	*flags = 1;
	channel = *(s32 *)((u8 *)port + 8);
	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0x1f;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + (u32)channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	if (!state[8]) {
		up(sem);
		return 0x1f;
	}
	if (config[0x22c] && *(u32 *)(state + 0x12c) - 2U < 2 && peer[0] == 7)
		*flags |= 0x10;
	if (config[0x22d] && *(u32 *)(state + 0x12c) == 4 && peer[0] == 7)
		*flags |= 4;
	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: @@%d %d %d %d %08x.\n\033[0m", func, 0xefb, config[0x22d], *(u32 *)(state + 0x12c), peer[0], peer[4], *flags);
	up(sem);
	return 0;
}

u32 _MI_VENC_OnPreProcessInputTask(void *arg1, u32 *task, u8 *buf)
{
 const char *const fn = "_MI_VENC_OnPreProcessInputTask";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 const char *const getfn = "_MI_VENC_GetResolution";
 u8 *state, *device, *info, *align;
 struct semaphore *sem;
 int channel;
 u32 type, width, height, aw, ah, index;
#define DEBUG(level, name) (MI_DEVICE_GetDebugLevel() > (level) || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
#define ASSERT_FAIL(name, line, cond) do { printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, cond); BUG(); } while (0)
 if (DEBUG(3, fn)) MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", fn, 0xab0);
 if (!buf) ASSERT_FAIL(fn, 0xab1, "!pstBufConfig");
 if (!task) ASSERT_FAIL(fn, 0xab2, "!pstInputTask");
 channel = (int)task[0];
 if (channel > 15) ASSERT_FAIL(fn, 0xab6, "1");
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (state[9] != 1) {
  if (DEBUG(1, fn)) MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: chn[%u] Stopped\n\033[0m", fn, 0xabc, channel);
  goto drop;
 }
 device = *(u8 **)(state + 0x2c);
 info = (u8 *)task[3];
 if (!info) ASSERT_FAIL(fn, 0xac2, "!pstInputPortBufInfo");
 if (*(u32 *)(device + 0xb0)) {
  if (DEBUG(4, fn)) MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: chn[%u] u32StateMachineMask[%u]\n\033[0m", fn, 0xac6, channel, *(u32 *)(device + 0xb0));
  if (*(u32 *)(info + 0x34)) {
   ++*(u32 *)(state + 0x6f8);
   up(sem);
   return 1;
  }
  goto drop;
 }
 if (*(u32 *)(info + 0x10) != 1 || (*(u32 *)(info + 0x24) != 11 && *(u32 *)(info + 0x24) != 0)) {
  if (DEBUG(2, fn)) MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: chn[%u] Unsupported in Buf Type %d or Pix Type %d, please check!!!\n\033[0m", fn, 0xad2, channel, *(u32 *)(info + 0x10), *(u32 *)(info + 0x24));
  goto drop;
 }
 index = *(u32 *)(state + 0x128);
 if ((u32)state == (u32)-300) ASSERT_FAIL(getfn, 0x718, "pstAttr==NULL || pu32PicWidth==NULL || pu32PicHeight==NULL");
 type = *(u32 *)(state + 300);
 if (type == 2 || type == 3) { width = *(u32 *)(state + 0x144); height = *(u32 *)(state + 0x148); }
 else if (type == 4) { width = *(u32 *)(state + 0x140); height = *(u32 *)(state + 0x144); }
 else {
  if (DEBUG(1, getfn)) MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Unsupported encode type[%u]\n\033[0m", getfn, 0x729, *(u32 *)(state + 300));
  width = height = 0;
 }
 align = device + index * 0x28;
 aw = *(u32 *)(align + 0x108);
 if (aw * ((*(u16 *)(info + 0x38) + aw - 1) / aw) == aw * ((width + aw - 1) / aw) &&
     (*(u32 *)(info + 0x34) == 1 || ((ah = *(u32 *)(align + 0x10c)), ah * ((*(u16 *)(info + 0x3a) + ah - 1) / ah) == ah * ((height + ah - 1) / ah)))) {
  task[1] = 1;
  buf[4] = 0;
  up(sem);
  if (DEBUG(3, fn)) MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", fn, 0xaeb);
  return 0;
 }
 if (DEBUG(2, fn)) MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: chn[%u] expected:width[%u] height[%u] but input buffer:width[%u] height[%u] stride[%u] Align:w[%u] h[%u]\n\033[0m", fn, 0xadf, channel, width, height, *(u16 *)(info + 0x38), *(u16 *)(info + 0x3a), *(u32 *)(info + 0x60), *(u32 *)(align + 0x108), *(u32 *)(align + 0x10c));
drop:
 ++*(u32 *)(state + 0x6f4);
 up(sem);
 return 2;
#undef ASSERT_FAIL
#undef DEBUG
}

/*
 * Poll callback that MI_VENC_IMPL_GetFd registers for "venc_poll". The first
 * word of poll is the channel state + 8, so offsets here are 8 lower than in
 * functions that index the channel array.
 * Uncertain: the meaning of channel + 0x8c4, which is only tested against zero
 * here (MI_VENC_IMPL_GetFd uses the same word as its poll object pointer).
 */
unsigned int _MI_VENC_IMPL_PollFdState(void *poll)
{
	struct semaphore *lock;
	u8 *channel;
	void *pool;
	u32 *unread;
	unsigned int ready = 0;

	/* Preserve the stock load before the NULL check. */
	channel = READ_ONCE(*(u8 **)poll);
	if (!poll || !channel || !*(void **)(channel + 0x8c4))
		return 0;

	lock = (struct semaphore *)(channel + 0x8a8);
	down(lock);
	if (*(void **)(channel + 0x8c4)) {
		pool = *(void **)(channel + 0xb8);
		if (pool) {
			unread = (u32 *)(channel + 0xfc);
			mi_sys_Ringpool_GetRecordUnreadNum(pool, 0, unread);
			ready = *unread != 0;
		}
	}
	up(lock);

	return ready;
}

void mi_venc_wake_up_client(void *channel)
{
	struct semaphore *lock;
	void *client;

	if (!channel || !*(void **)((u8 *)channel + 0x8c4))
		return;
	lock = (struct semaphore *)((u8 *)channel + 0x8a8);
	down(lock);
	client = *(void **)((u8 *)channel + 0x8c4);
	if (client)
		MI_COMMON_WakeUpClient(client);
	up(lock);
}

u32 _MI_VENC_FreeChnMemory(void *context)
{
 u8 *p = context;
 u32 i;
 u32 *entry;
 const char *const name = "_MI_VENC_FreeChnMemory";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 if (!p)
  return 0xa0022006;
 if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: [%s][%d] channel[%u] AlMemInfo:phyAddr[0x%llx] pVirAddr[%p] RefMemInfo:phyAddr[0x%llx]\n\033[0m", name, 0x4f8, name, 0x4f8, *(u32 *)(p + 4), *(u64 *)(p + 0x38), *(void **)(p + 0x40), *(u64 *)(p + 0x28));
 if (*(void **)(p + 0x40)) {
  mi_sys_UnVmap(*(void **)(p + 0x40));
  *(void **)(p + 0x40) = NULL;
 }
#define FREE_ENTRY(e) do { \
 u32 *words = (u32 *)(e); \
 if (words[0] || words[1]) { \
  mi_sys_PrivateDevChnHeapFree(2, *(u32 *)(*(u8 **)(p + 0x24) + 4), *(u32 *)(p + 4), words[1], words[0], words[1]); \
  words[0] = 0; words[1] = 0; \
 } \
} while (0)
 FREE_ENTRY(p + 0x38);
 FREE_ENTRY(p + 0x28);
 FREE_ENTRY(p + 0xa8);
 entry = (u32 *)(p + 0x48);
 for (i = 0; i < *(u32 *)(p + 0x1b0); i++, entry += 4)
  FREE_ENTRY(entry);
#undef FREE_ENTRY
 return 0;
}

/*
 * mi_sys callback, installed at device + 0x54 by _MI_VENC_CreateDevice(). arg3
 * is the 0x300-byte device state: +0x4 is the device id, +0x2e4 the channel
 * bound with bind type 4, or -1 when there is none.
 *
 * Vendor bug, fixed: the channel was compared as signed and only against the
 * upper bound, so -1 (nothing bound) passed and the state was read 0x908 bytes
 * before the first channel.
 *
 * Uncertain: arg1 is never read, and arg2 is only cleared. The channel field
 * names come from the log format string.
 */
u32 _MI_VENC_NeedIndividualWorkThread(void *arg1, u32 *arg2, void *arg3)
{
	const char *const func = "_MI_VENC_NeedIndividualWorkThread";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *device = arg3;
	u8 *state;
	int channel;

	*arg2 = 0;
	if (*(u32 *)(device + 4) != 1)
		return 1;
	channel = *(int *)(device + 0x2e4);
	if ((u32)channel >= 16)
		return 1;

	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	if (MI_DEVICE_GetDebugLevel() > 2 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: chn[%u] bCreate[%u] bStart[%u] bBind[%u] eBindType[%u]\n\033[0m",
					 func, 0xe30, *(u32 *)(state + 0xc),
					 state[8], state[9], state[0x89c],
					 *(u32 *)(state + 0x8a0));

	if (!state[8])
		return 0;
	if (!state[0x89c])
		return 1;
	return *(u32 *)(state + 0x8a0) != 4;
}

u32 _MI_VENC_MappingModType(u32 type)
{
	const char *const func = "_MI_VENC_MappingModType";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";

	if (type == 3)
		return 1;
	if (type == 4)
		return 2;
	if (type == 2)
		return 0;
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: venc type[%u] is not supported!!!\n\033[0m", func, 0x143c, type);
	return 3;
}

u32 _MI_VENC_ValidateResolution(u32 *attr, u8 *device)
{
	const char *const func = "_MI_VENC_ValidateResolution";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u32 width, height, type, align_width, align_height;

	type = attr[0];
	if (type == 2 || type == 3) {
		width = attr[6];
		height = attr[7];
	} else if (type == 4) {
		width = attr[5];
		height = attr[6];
	} else {
		return 0;
	}
	if (width > attr[1] || height > attr[2]) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Resolution requested(%dx%d) exceeds max resolution\n\033[0m", func, 0x852, width, height);
		return 0xa0022003;
	}
	type = _MI_VENC_MappingModType(type);
	if (type == 3) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m", func, 0x859);
		return 0xa0022003;
	}
	if (!device) {
		if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: NULL device\n\033[0m", func, 0x85f);
		return 0;
	}
	align_width = *(u32 *)(device + type * 0x28 + 0xf0);
	align_height = *(u32 *)(device + type * 0x28 + 0xf4);
	if ((width & (align_width - 1)) || (height & (align_height - 1))) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid Resolution %dx%d, which should align with %dx%d\n\033[0m", func, 0x869, width, height, align_width, align_height);
		return 0xa0022003;
	}
	return 0;
}

int _MI_VENC_GetDevIdByCodecType(int codec_type, u32 *dev_id)
{
	const char *const name = "_MI_VENC_GetDevIdByCodecType";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	const u8 *table = (const u8 *)mi_venc_rodata_0a70 + (*(u32 *)((char *)mi_venc_bss + 0x9ae0)) * 0x1c + 4;
	int index;

	if (!dev_id) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x1447, "!pu32DevId");
		BUG();
	}
	if (codec_type == *(const int *)table)
		index = 0;
	else if (codec_type == *(const int *)(table + 8))
		index = 1;
	else if (codec_type == *(const int *)(table + 16))
		index = 2;
	else {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DevID not found, %d\n\033[0m", name, 0x1451, codec_type);
		return 0xa0022005;
	}
	*dev_id = *(const u32 *)(table + index * 8 + 4);
	return 0;
}

int _MI_VENC_OnGetOutputPortBindCapability(void *arg1, void *arg2,
						   void *arg3, u32 *caps)
{
	if (caps == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c",
		       "_MI_VENC_OnGetOutputPortBindCapability", 0xf03,
		       "pstPortBindCaps == NULL");
		BUG();
	}
	caps[3] = 1;
	return 0;
}

/*
 * Release callback that MI_VENC_IMPL_GetFd passes to MI_COMMON_GetPollNamedFd.
 * The first word of the poll object points 8 bytes into the channel state, so
 * +0x8a4 is the fd, +0x8a8 the poll semaphore and +0x8c4 the poll object that
 * GetFd reaches at +0x8ac, +0x8b0 and +0x8cc.
 *
 * Uncertain: the argument type is taken from how GetFd fills the object;
 * MI_COMMON_GetPollNamedFd's own definition was not read. MI_VENC_IMPL_GetFd declares
 * this function as void (void); the binary reads r0 here, so that declaration
 * should take the void * argument.
 */
void _MI_VENC_IMPL_ReleaseFd(void *poll)
{
	u8 *channel;
	struct semaphore *lock;

	if (!poll) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c",
		       __func__, 0x24c, "!c");
		BUG();
	}

	channel = *(u8 **)poll;
	if (!channel)
		return;

	lock = (struct semaphore *)(channel + 0x8a8);
	down(lock);
	if (*(void **)(channel + 0x8c4)) {
		*(s32 *)(channel + 0x8a4) = -1;
		*(void **)(channel + 0x8c4) = NULL;
	}
	up(lock);
}

bool mi_venc_ProcIsHelp(char *arg)
{
	return arg && (!strcmp("-h", arg) || !strcmp("help", arg));
}

int mi_venc_ProcCmd(mi_venc_proc_printf_t print, void *arg2, u32 dev,
		    u32 argc, char **argv, const void *command,
		    int *value, int min, int max, const char *usage)
{
	const char *name;
	char *arg;
	int parsed;

	if (!value || !command)
		return 0xa0022006;
	name = *(const char * const *)command;
	if (*((const u8 *)command + 4) >= argc ||
	    mi_venc_ProcIsHelp(arg = argv[1])) {
		print(print, arg2, "\n%s %s", name, usage);
		return 0xa002201f;
	}
	if (!strcmp("-g", arg) || !strcmp("get", arg)) {
		print(print, arg2, "dev:%d %s=%d\n", dev, name, *value);
		return 0;
	}
	if (sscanf(arg, "%d", &parsed) != 1) {
		print(print, arg2, "[ERROR] dev:%d argc:%d, argument error\n", dev, argc);
		return 0;
	}
	if (parsed < min)
		parsed = min;
	if (parsed > max)
		parsed = max;
	*value = parsed;
	print(print, arg2, "dev:%d set %s to %d\n", dev, name, parsed);
	return 0;
}

int _MI_VENC_ProcFrameCnt(mi_venc_proc_printf_t print, void *seq, u32 dev,
			 u32 argc, char **argv)
{
	int channel = 0;
	int result;

	result = mi_venc_ProcCmd(print, seq, dev, argc, argv, (*(const void * *)((char *)mi_venc_bss + 0x9ae4)),
				&channel, 0, 63,
				" [0-63]: The channel frame count need to be show.\n");
	/* Vendor bug, fixed: up to 63 is accepted, but there are 16 channels. */
	if (channel > 15)
		return result;
	printk("%d\n", *(int *)(((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908 + 0x6fc));
	return result;
}

int _MI_VENC_ProcShowAll(mi_venc_proc_printf_t print, void *arg2, u32 dev,
			u32 argc, char **argv)
{
	return mi_venc_ProcCmd(print, arg2, dev, argc, argv, (*(const void * *)((char *)mi_venc_bss + 0x9ae8)),
			      (int *)&(*(u32 *)((char *)&mi_venc_data + 0x290)), 0, 1, " [0-1]\n"
			      "\t 0:Show only requested device info.\n"
			      "\t 1:Show all used device info. (with created channels)\n");
}

int _MI_VENC_ProcEnCmdq(mi_venc_proc_printf_t print, void *seq, u32 device,
		       u32 argc, char **argv)
{
	int *enable_cmdq = (int *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x290)) + device * 0xa4 + 0xc);
	int result;

	result = mi_venc_ProcCmd(print, seq, device, argc, argv, (*(const void * *)((char *)mi_venc_bss + 0x9aec)),
				enable_cmdq, -1, 1, " [-1, 1]\n"
				"\t-1:Not set. Use module default value\n"
				"\t 0:Disable CmdQ.\n\t 1:Enable CmdQ.\n");
	if (*enable_cmdq == 1 && mi_venc_rodata_0878[device * 6] == 3) {
		print(print, seq, "But this device does not support CMDQ.\n", device);
		*enable_cmdq = 0;
		return 0;
	}
	return result;
}

int _MI_VENC_ProcEnIrq(mi_venc_proc_printf_t print, void *seq, u32 dev,
		       u32 argc, char **argv, void *dev_info)
{
	/* The first device's IRQ override is at .data + 0x294 + 4. */
	int *enable_irq = (int *)(((u8 *)((char *)&mi_venc_data + 0x298)) + dev * 0xa4);

	return mi_venc_ProcCmd(print, seq, dev, argc, argv, (*(const void * *)((char *)mi_venc_bss + 0x9af0)),
			       enable_irq, -1, 1, " [-1, 1]\n"
			       "\t-1:Not set. Use module default value\n"
			       "\t 0:Disable IRQ.\n"
			       "\t 1:Enable IRQ.\n");
}

int _MI_VENC_ProcDbgLevel(mi_venc_proc_printf_t print, void *arg2, u32 dev,
			 u32 argc, char **argv)
{
	int *stored_level = (int *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x290)) + dev * 0xa4 + 4);
	int level = *stored_level;
	int ret;

	ret = mi_venc_ProcCmd(print, arg2, dev, argc, argv, (*(const void * *)((char *)mi_venc_bss + 0x9af4)),
			      &level, 0, 8,
			      " [0-3]\n"
			      "\t  0:None\n"
			      "\t  1:Error\n"
			      "\t  2:Level 1 + warnings\n"
			      "\t  3:Level 2 + information\n");
	if (!ret)
		*stored_level = level;

	return ret;
}

int _MI_VENC_ProcDmsg(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv)
{
 const char *const func = "_MI_VENC_ProcDmsg";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 const void *command = (*(const void * *)((char *)mi_venc_bss + 0x9af8));
 int *cmdq = (int *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x290)) + dev * 0xa4 + 0x14);
 int *irq = cmdq + 1;
 int ret;
 if (argc <= (command ? *((const u8 *)command + 4) : 1) || mi_venc_ProcIsHelp(argv[1])) {
  print(print, seq, "\ndmsg [0~1]\n\t  0:None\n");
  return 0;
 }
 if (!strcmp("cmdq", argv[1])) {
  ret = mi_venc_ProcCmd(print, seq, dev, argc, argv + 1, command, cmdq, 0, 1, " [0-1]\n\t 0:...\n\t 1:...\n");
  if (!ret && *cmdq > 0 && mi_venc_rodata_0878[dev * 6] == 3) {
   if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Device[%d] does not support CMDQ\n\033[0m", func, 0x13f0, dev);
   *cmdq = 0;
  }
  if (MI_DEVICE_GetDebugLevel() >= 5 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: s32Cmdq = %d\n\033[0m", func, 0x13f4, *cmdq);
  return ret;
 }
 if (strcmp("irq", argv[1])) return 0;
 ret = mi_venc_ProcCmd(print, seq, dev, argc, argv + 1, command, irq, 0, 1, " [0-1]\n\t 0:...\n\t 1:...\n");
 if (MI_DEVICE_GetDebugLevel() >= 5 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: s32Isr = %d\n\033[0m", func, 0x13fe, *irq);
 return ret;
}

int _MI_VENC_ProcEnableRunSh(mi_venc_proc_printf_t print, void *seq, u32 dev,
			    u32 argc, char **argv)
{
	const char *const name = "_MI_VENC_ProcEnableRunSh";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	int *enable = (int *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x290)) + dev * 0xa4 + 0x1c);
	char *path = (char *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x290)) + dev * 0xa4 + 0x20);

	if (mi_venc_ProcIsHelp(argv[1])) {
		print(print, seq, "\nEnable to run shell scripts when hang, such as:\nenable:run_sh 1 /tmp/dump_mhal_venc_status_hook.sh\ndisable:run_sh 0\n");
		return 0;
	}
	sscanf(argv[1], "%d", enable);
	if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: s32EnableRunShellScriptWhenHang[%u]\n\033[0m", name, 0x1386, (u32)*enable);
	if (*enable) {
		snprintf(path, 0x80, "%s", argv[2]);
		if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: shell script absolute path[%s]\n\033[0m", name, 0x138a, path);
	}
	return 0;
}

int _MI_VENC_ProcDumpOut(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv)
{
 const char *const name = "_MI_VENC_ProcDumpOut";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 void *cmd = (*(void * *)((char *)mi_venc_bss + 0x9afc));
 int channel, result;
 int *count;
 char *path;
 if (argc <= (cmd ? *((u8 *)cmd + 4) : 1) || mi_venc_ProcIsHelp(argv[1])) {
  print(print, seq, "\ndump_out channel_num frame_num dump_path\n");
  return 0;
 }
 if (sscanf(argv[1], "%d", &channel) == 1) {
  if (channel > 15)
   print(print, seq, "[ERROR] s32ChnId:%d error\n", channel);
 } else {
  print(print, seq, "[ERROR] dev:%d s32ChnId:%d argc:%d, argument error\n", dev, channel, argc);
 }
 /*
  * Vendor bugs, fixed: the code went on after invalid input, including a failed
  * parse, and a negative channel was not noticed. The path was copied without a
  * length limit.
  */
 if (sscanf(argv[1], "%d", &channel) != 1 || channel < 0 || channel > 15)
  return 0;
 count = (int *)(&(*(u8 *)((char *)mi_venc_bss + 0x9b00)) + channel * 0x19c + 0x88);
 path = (char *)count + 8;
 memset(path, 0, 0x80);
 strlcpy(path, argv[3], 0x80);
 if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: dump channel[%d] output path[%s]\n\033[0m", name, 0x1278, channel, path);
 result = mi_venc_ProcCmd(print, seq, dev, argc, argv + 1, (*(void * *)((char *)mi_venc_bss + 0x9afc)), count, 0, 1000, "[0-63]\t channel id [0-100]\n\t 0:None\n\t 1-1000:dump output buffer for first few frames.\ndump path");
 if (*count > 0 && (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: dump channel[%d] %d output frames\n\033[0m", name, 0x1285, channel, *count);
 return result;
}

int _MI_VENC_ProcDumpInBig(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv)
{
 const char *const name = "_MI_VENC_ProcDumpInBig";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 void *cmd = (*(void * *)((char *)mi_venc_bss + 0xb4c0));
 int channel, result;
 int *count;
 char *path;
 if (argc <= (cmd ? *((u8 *)cmd + 4) : 1) || mi_venc_ProcIsHelp(argv[1])) {
  print(print, seq, "\ndump_in_big channel_num frame_num dump_path\n");
  return 0;
 }
 if (sscanf(argv[1], "%d", &channel) == 1) {
  if (channel > 15)
   print(print, seq, "[ERROR] s32ChnId:%d error\n", channel);
 } else {
  print(print, seq, "[ERROR] dev:%d s32ChnId:%d argc:%d, argument error\n", dev, channel, argc);
 }
 /*
  * Vendor bugs, fixed: the code went on after invalid input, including a failed
  * parse, and a negative channel was not noticed. The path was copied without a
  * length limit.
  */
 if (sscanf(argv[1], "%d", &channel) != 1 || channel < 0 || channel > 15)
  return 0;
 count = (int *)(&(*(u8 *)((char *)mi_venc_bss + 0x9c10)) + channel * 0x19c);
 result = mi_venc_ProcCmd(print, seq, dev, argc, argv + 1, (*(void * *)((char *)mi_venc_bss + 0xb4c0)), count, 0, 1, "[0-63]\t channel id [0-1]\n\t 0:None\n\t 1:Dump first N frames while big output bitstream in detected\ndump path");
 if (*count > 0 && (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: dump channel[%d] %d big input frames\n\033[0m", name, 0x12b3, channel, *count);
 path = (char *)count + 8;
 memset(path, 0, 0x80);
 strlcpy(path, argv[3], 0x80);
 if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: dump channel[%d] output path[%s]\n\033[0m", name, 0x12b8, channel, path);
 return result;
}

int _MI_VENC_ProcDumpIn(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv)
{
 const char *const name = "_MI_VENC_ProcDumpIn";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 void *cmd = (*(void * *)((char *)mi_venc_bss + 0xb4c4));
 int channel, result;
 int *count;
 char *path;
 if (argc <= (cmd ? *((u8 *)cmd + 4) : 1) || mi_venc_ProcIsHelp(argv[1])) {
  print(print, seq, "\ndump_in channel_num frame_num dump_path\n");
  return 0;
 }
 if (sscanf(argv[1], "%d", &channel) == 1) {
  if (channel > 15)
   print(print, seq, "[ERROR] s32ChnId:%d error\n", channel);
 } else {
  print(print, seq, "[ERROR] dev:%d s32ChnId:%d argc:%d, argument error\n", dev, channel, argc);
 }
 /*
  * Vendor bugs, fixed: the code went on after invalid input, including a failed
  * parse, and a negative channel was not noticed. The path was copied without a
  * length limit.
  */
 if (sscanf(argv[1], "%d", &channel) != 1 || channel < 0 || channel > 15)
  return 0;
 count = (int *)(&(*(u8 *)((char *)mi_venc_bss + 0x9b00)) + channel * 0x19c);
 path = (char *)count + 8;
 memset(path, 0, 0x80);
 strlcpy(path, argv[3], 0x80);
 if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: dump channel[%d] output path[%s]\n\033[0m", name, 0x1247, channel, path);
 result = mi_venc_ProcCmd(print, seq, dev, argc, argv + 1, (*(void * *)((char *)mi_venc_bss + 0xb4c4)), count, 0, 100, "[0-63]\t channel id [0-100]\n\t 0:None\n\t 1-10:dump input buffer for first few frames.\ndump path");
 if (*count > 0 && (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: dump channel[%d] %d input frames\n\033[0m", name, 0x1254, channel, *count);
 return result;
}

int _MI_VENC_ProcDropStream(mi_venc_proc_printf_t print, void *seq, u32 dev, u32 argc, char **argv)
{
	const char *const func = "_MI_VENC_ProcDropStream";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	void *cmd = (*(void * *)((char *)mi_venc_bss + 0xb4c8));
	int channel, result, i;
	bool drop;

	if (argc <= (cmd ? *((u8 *)cmd + 4) : 1) || mi_venc_ProcIsHelp(argv[1])) {
		print(print, seq, "\ndrop the corresponding channel output task: drop_stream channel_num d\nrelease the corresponding channel output task: drop_stream channel_num r\ndrop the whole channel output task: drop_stream all d\nrelease the whole channel output task: drop_stream all r\n");
		return 0;
	}
	drop = argv[2][0] == 'd';
	if (!strncmp("all", argv[1], 3)) {
		for (i = 0; i < 16; i++)
			*(&(*(u8 *)((char *)mi_venc_bss + 0x9c98)) + i * 0x19c) = drop;
		if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: All channel stream %s \n\033[0m", func, 0x1362, drop ? "dropped" : "released");
		return 0;
	}
	channel = -1;
	result = mi_venc_ProcCmd(print, seq, dev, argc, argv, cmd, &channel, 0, 0x10, "[0, 63]|all d|r\n\t [0, 63]: The channel stream\n\t all: All channel stream.\n\t d: droped.\n\t r: released.\n");
	if ((u32)result == 0xa002201f)
		return 0;
	/*
	 * Vendor bug, fixed: the helper can return without setting channel, and it
	 * lets 16 through, which is one too many.
	 */
	if (channel < 0 || channel > 15)
		return result;
	*(&(*(u8 *)((char *)mi_venc_bss + 0x9c98)) + channel * 0x19c) = drop;
	if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: channel %d stream %s \n\033[0m", func, 0x1372, channel, drop ? "dropped" : "released");
	return result;
}

int _MI_VENC_ProcEnRecordTime(mi_venc_proc_printf_t print, void *seq, u32 dev,
			     u32 argc, char **argv)
{
	const char *const name = "_MI_VENC_ProcEnRecordTime";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	int *enable_record_time = (int *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x290)) + dev * 0xa4 + 0xa4);
	char *arg = argv[1];

	if (mi_venc_ProcIsHelp(arg)) {
		print(print, seq, "\nEnable to record time, such as:\n"
		      "enable:record_time 1\ndisable:record_time 0\n");
		return 0;
	}
	sscanf(arg, "%d", enable_record_time);
	if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: s32EnableRecordTime[%u]\n\033[0m",
					name, 0x13b2, (u32)*enable_record_time);
	return 0;
}

/*
 * Handler for the "en_recover" proc command.
 * Uncertain: argc (r3) is never read here; its name comes from the sibling
 * handlers, which share this prototype. The sscanf result is ignored, so an
 * argument that is not a number leaves the setting unchanged.
 */
int _MI_VENC_ProcEnableRecover(mi_venc_proc_printf_t print, void *seq, u32 dev,
			       u32 argc, char **argv)
{
	const char *const name = "_MI_VENC_ProcEnableRecover";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	int *enable_recover = (int *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x290)) + dev * 0xa4 + 0xa0);
	char *arg = argv[1];

	if (mi_venc_ProcIsHelp(arg)) {
		print(print, seq, "\nEnable to recover when hang, such as:\n"
		      "enable:en_recover 1\ndisable:en_recover 0\n");
		return 0;
	}
	sscanf(arg, "%d", enable_recover);
	if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: s32EnableRecover[%u]\n\033[0m",
					name, 0x139e, (u32)*enable_recover);
	return 0;
}

int _MI_VENC_MapMemToFile(const char *path, const char __user *address, u32 size)
{
 const char *const func = "_MI_VENC_MapMemToFile";
 const char *const source = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 struct file *file;
 u32 written;
 if (!address || !size) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(source))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: phyAddr[%p] size[%u]\n\033[0m", func, 0x291, address, size);
  return 0x1f;
 }
 file = OpenFile(path, 0x101441, 0x1a4);
 if (IS_ERR(file)) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(source))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: file open %p!\033[0m", func, 0x298, file);
  return -1;
 }
 if (!file) return 0;
 if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(source))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: dump sz:%d\n\033[0m", func, 0x29d, size);
 written = 0;
 do {
  written += WriteFile(file, address + written, size - written);
 } while (written < size);
 CloseFile(file);
 return 0;
}

/*
 * Handler for the "dump_dram" proc command: "dump_dram chn path". Writes the
 * channel's reference, "al" and "mfc" buffers and the current input frame to
 * files under path.
 *
 * Buffers without a kernel mapping are mapped for the dump and unmapped after.
 *
 * Vendor bugs, fixed:
 * - A bad channel number was only reported. The code went on and indexed the
 *   channel array with it, and with an uninitialised value if sscanf() failed.
 *   A negative number was not even reported.
 * - path was copied with strcpy() into 128 bytes, and the file name was built
 *   from it with sprintf() into another 128 bytes.
 *
 * The mi_sys_Vmap() results are not checked, which is harmless: mi_venc's file
 * writer rejects a NULL address and mi_sys_UnVmap() ignores it.
 *
 * Uncertain: what "al" and "mfc" stand for. The word at +0x88c is only known
 * to be zero when the channel "is not working". The word at device +0x4 is
 * printed as the device number.
 */
int _MI_VENC_ProcDumpDram(mi_venc_proc_printf_t print, void *seq, u32 dev,
			  u32 argc, char **argv)
{
	const char *const func = "_MI_VENC_ProcDumpDram";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	void *cmd = (*(void * *)((char *)mi_venc_bss + 0xb4cc));
	const u8 *device = ((u8 *)((char *)mi_venc_bss + 0x458)) + 0x9088 + dev * 0x300;
	struct semaphore *sem;
	char path[128];
	char name[256];
	u64 pts = 0;
	u64 phys;
	void *virt;
	u8 *state;
	u8 *ref;
	int channel;
	u32 size;
	u32 i;

	memset(path, 0, sizeof(path));
	memset(name, 0, sizeof(name));

	if (argc <= (cmd ? *((u8 *)cmd + 4) : 1) || mi_venc_ProcIsHelp(argv[1])) {
		print(print, seq, "\ndump_dram chn path\n");
		return 0;
	}

	if (sscanf(argv[1], "%d", &channel) == 1) {
		if (channel > 15)
			print(print, seq, "[ERROR] u32ChnId:%d error\n", channel);
	} else {
		print(print, seq, "[ERROR] dev:%d u32ChnId:%d argc:%d, argument error\n",
		      dev, channel, argc);
	}

	if (sscanf(argv[1], "%d", &channel) != 1 || channel < 0 || channel > 15)
		return 0;
	strlcpy(path, argv[2], sizeof(path));
	if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: dump chn[%u] path[%s]\n\033[0m",
					 func, 0x12e2, channel, path);
	mi_sys_GetCurPts(&pts);

	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);

	/* Reference buffers: {u64 phys, virt, size, ...}, 0x18 bytes each. */
	ref = state + 0x1f8;
	for (i = 0; i < *(u32 *)(state + 0x1f4); i++, ref += 0x18) {
		phys = *(u64 *)ref;
		size = *(u32 *)(ref + 0xc);
		sprintf(name, "%s/ref_dram_splict%d_dev%dchn%02d_seq%03d_pts%x.bin",
			path, i, *(u32 *)(device + 4), *(u32 *)(state + 0xc),
			*(u32 *)(state + 0x6e8), (u32)pts);
		virt = *(void **)(ref + 8);
		if (!virt)
			virt = mi_sys_Vmap(phys, size, 0);
		if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: dump ref dram split%d phy[0x%llx] virt[0x%p] size[0x%x]\n\033[0m",
						 func, 0x12f8, i, phys, virt, size);
		_MI_VENC_MapMemToFile(name, (const char __force __user *)virt, size);
		if (!*(void **)(ref + 8))
			mi_sys_UnVmap(virt);
	}

	phys = *(u64 *)(state + 0x1d8);
	size = *(u32 *)(state + 0x1e0);
	sprintf(name, "%s/al_dram_dev%dchn%02d_seq%03d_pts%x.bin",
		path, *(u32 *)(device + 4), *(u32 *)(state + 0xc),
		*(u32 *)(state + 0x6e8), (u32)pts);
	virt = *(void **)(state + 0x1d0);
	if (!virt)
		virt = mi_sys_Vmap(phys, size, 0);
	if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: dump al dram phy[0x%llx] virt[0x%p] size[0x%x]\n\033[0m",
					 func, 0x130e, phys, virt, size);
	_MI_VENC_MapMemToFile(name, (const char __force __user *)virt, size);
	if (!*(void **)(state + 0x1d0))
		mi_sys_UnVmap(virt);

	phys = *(u64 *)(state + 0x288);
	size = *(u32 *)(state + 0x294);
	sprintf(name, "%s/mfc_dram_dev%dchn%02d_seq%03d_pts%x.bin",
		path, *(u32 *)(device + 4), *(u32 *)(state + 0xc),
		*(u32 *)(state + 0x6e8), (u32)pts);
	virt = *(void **)(state + 0x290);
	if (!virt)
		virt = mi_sys_Vmap(phys, size, 0);
	if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: dump mfc dram phy[0x%llx] virt[0x%p] size[0x%x]\n\033[0m",
					 func, 0x1323, phys, virt, size);
	_MI_VENC_MapMemToFile(name, (const char __force __user *)virt, size);
	if (!*(void **)(state + 0x290))
		mi_sys_UnVmap(virt);

	/* Input frame of the task in progress. */
	phys = *(u64 *)(state + 0x890);
	size = *(u32 *)(state + 0x898);
	if (!*(u32 *)(state + 0x88c)) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: dump fail because chn[%u] is not working\n\033[0m",
						 func, 0x1330, *(u32 *)(state + 0xc));
	} else {
		sprintf(name, "%s/input_dev%dchn%02d_seq%03d_pts%x.yuv",
			path, *(u32 *)(device + 4), *(u32 *)(state + 0xc),
			*(u32 *)(state + 0x6e8), (u32)pts);
		virt = mi_sys_Vmap(phys, size, 0);
		if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: dump input yuv phy[0x%llx] virt[0x%p] size[0x%x]\n\033[0m",
						 func, 0x1339, phys, virt, size);
		_MI_VENC_MapMemToFile(name, (const char __force __user *)virt, size);
		mi_sys_UnVmap(virt);
	}

	up(sem);
	return 0;
}

void _MI_VENC_ProcessTaskDone(int channel, u32 *input, u8 *result)
{
 const char *const source = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 const char *const func = "_MI_VENC_ProcessTaskDone";
 u8 *state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 u8 *device = *(u8 **)(state + 0x2c), *dump;
 u32 size, index, chn, old;
 char path[128];
 if (!input || !result) {
  printk("[%s][%s][%d]Case %s BUG ON!!!\n", source, func, 0x737, "!pstInBuf || !pstEncResult");
  BUG();
 }
 if (*(u32 *)(state + 0xf4) != *(u32 *)(state + 0xf8) && !*(u32 *)(state + 0xfc) &&
     (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(source)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: ring size has changed, u32Length:%d, u32SpaceLength:%d\n\033[0m", func, 0x73b, *(u32 *)(state + 0xf4), *(u32 *)(state + 0xf8));
 if (*(u32 *)(result + 0x18) < *(u32 *)(state + 0xfc)) {
  printk("[%s][%s][%d]Case %s BUG ON!!!\n", source, func, 0x73e, "pstEncResult->u32OutputBufUsed < pstChnRes->u32HasEncodeSize");
  BUG();
 }
 size = *(u32 *)(result + 0x18) - *(u32 *)(state + 0xfc);
 if (!size || size > *(u32 *)(state + 0xf4)) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(source))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: u32OutputBufUsed[0x%x] u32HasEncodeSize[0x%x] u32CurEncodeSize[0x%x] u32BufSize[0x%x]\n\033[0m", func, 0x743, *(u32 *)(result + 0x18), *(u32 *)(state + 0xfc), size, *(u32 *)(state + 0xf4));
  state[0x110] = 1;
  return;
 }
 index = *(u32 *)(state + 0x5f4);
 if (((index + 1) & 7) == *(u32 *)(state + 0x5f0)) {
  if (MI_DEVICE_GetDebugLevel() > 2 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(source))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: lost frame info in pts:0x%llx, seq:%llu, getIndx:%u, setIndx:%u\n\033[0m", func, 0x752, index, *(u64 *)input, *(u64 *)(state + 0x6e8), *(u32 *)(state + 0x5f0), *(u32 *)(state + 0x5f4));
 } else {
  u8 *entry = state + 0x570 + index * 0x10;
  memset(entry, 0, 0x10);
  *(u32 *)entry = input[0];
  *(u32 *)(entry + 4) = input[1];
  *(u32 *)(entry + 8) = *(u32 *)(result + 0x4c);
  *(u32 *)(state + 0x5f4) = (index + 1) & 7;
 }
 *(u32 *)(state + 0xf4) = size;
 *(u32 *)(state + 0xc8) |= 2;
 *(u32 *)(state + 0xd0) = input[0];
 *(u32 *)(state + 0xd4) = input[1];
 *(u32 *)(state + 0xd8) = *(u32 *)(state + 0x6e8);
 *(u32 *)(state + 0xdc) = *(u32 *)(state + 0x6ec);
 *(u32 *)(state + 0xe0) = *((u8 *)input + 0x14);
 *(u32 *)(state + 0xe4) = 0;
 chn = *(u32 *)(state + 0xc);
 dump = ((u8 *)((char *)mi_venc_bss + 0x8c18)) + chn * 0x19c;
 if (*(int *)(dump + 0xf70) > 0) {
  u32 dev = *(u32 *)(device + 4);
  memset(path, 0, sizeof(path));
  /* Vendor bug, fixed: a long dump path overran the buffer. */
  if (dev == 1)
   snprintf(path, sizeof(path), "%s/output_dev%dchn%02d_seq%u_circle%d.jpeg", dump + 0xf78, 1, chn, *(u32 *)(state + 0x6fc), *(u32 *)(dump + 0xf74));
  else
   snprintf(path, sizeof(path), "%s/output_dev%dchn%02d_circle%d.es", dump + 0xf78, dev, chn, *(u32 *)(dump + 0xf74));
  _MI_VENC_MapMemToFile(path, *(const char __user **)(state + 0xf0), size);
  dump = ((u8 *)((char *)mi_venc_bss + 0x8c18)) + *(u32 *)(state + 0xc) * 0x19c;
  if (--*(int *)(dump + 0xf70) == 0) ++*(u32 *)(dump + 0xf74);
 }
 chn = *(u32 *)(state + 0xc);
 dump = ((u8 *)((char *)mi_venc_bss + 0x8c18)) + chn * 0x19c;
 if (!dump[0x1080]) {
  if (mi_sys_RingPool_AppendTailContentTailRecord(*(void **)(state + 0xc0), 0, 1, state + 0xc8)) {
   printk("[%s][%s][%d]Case %s BUG ON!!!\n", source, func, 0x777, "1");
   BUG();
  }
  mi_venc_wake_up_client(state + 8);
 } else if (MI_DEVICE_GetDebugLevel() > 2 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(source)) {
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: dev[%u] chn[%u] bDropTask[%u] drop output task directly\n\033[0m", func, 0x77f, *(u32 *)(device + 4), chn, dump[0x1080]);
 }
 *(u32 *)(state + 0xfc) = 0;
 old = *(u32 *)(state + 0x6e8);
 *(u32 *)(state + 0x6e8) = old + 1;
 *(u32 *)(state + 0x6ec) += old == 0xffffffff;
 *(u32 *)(state + 0x1bc) += *(u32 *)(result + 0x18);
}

u32 MHAL_VENC_CreateDevice(void *device, u32 type, u32 arg3, void *arg4, void *arg5, void *arg6)
{
 const char *const func = "MHAL_VENC_CreateDevice";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 const u8 *entry;
 u32 *ops;
 u32 (*create)(u8, void *);

 if (!device) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Input Null Ptr\n\033[0m", func, 0x15f4);
  return 0xa0022006;
 }
 if (type >= 3) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unsupported device type:%d\n\033[0m", func, 0x15fa, type);
  return 0xa0022008;
 }
 entry = (const u8 *)mi_venc_rodata_0878 + type * 0x18;
 *(u32 *)((u8 *)device + type * 4 + 0xc) = type;
 ops = *(u32 **)(entry + 0xc);
 *(u32 **)((u8 *)device + type * 4 + 0xdc) = ops;
 create = (u32 (*)(u8, void *))ops[0];
 if (!create)
  return 0xa002201f;
 return create(entry[8], arg6);
}

u32 MHAL_VENC_DestroyDevice(void *device, u32 type)
{
	const char *const func = "MHAL_VENC_DestroyDevice";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *entry;
	u32 *ops;
	u32 (*destroy)(void *);
	u32 result;

	if (type > 2) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m", func, 0x160d);
		return 0xa0022003;
	}
	entry = (u8 *)device + type * 4;
	if (!device || !(ops = *(u32 **)(entry + 0xdc))) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Input Null Ptr\n\033[0m", func, 0x1612);
		return 0xa0022006;
	}
	destroy = (u32 (*)(void *))ops[1];
	result = destroy ? destroy(*(void **)(entry + 0xb4)) : 0xa002201f;
	*(u32 *)(entry + 0xc) = 3;
	*(u32 *)(entry + 0xb4) = 0;
	*(u32 *)(entry + 0xdc) = 0;
	return result;
}

/*
 * device + 0xb4 holds the MHAL handle of each codec type and device + 0xdc its
 * operations table. The third table entry is the config getter, and its result
 * is returned unchanged.
 *
 * Uncertain: the getter's prototype is taken from the registers set at the
 * indirect call. arg3 is a query code: _MI_VENC_CreateDevice() passes
 * 0x80030001 for the irq and 0x80030003 for the alignment. arg4 is the buffer
 * for the answer.
 */
u32 MHAL_VENC_GetDevConfig(void *device, u32 type, u32 arg3, void *arg4)
{
	const char *const func = "MHAL_VENC_GetDevConfig";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *entry;
	u32 *ops;
	u32 (*get_config)(void *, u32, void *);

	if (type > 2) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m",
						 func, 0x1626);
		return 0xa0022003;
	}

	entry = (u8 *)device + type * 4;
	if (!device || !(ops = *(u32 **)(entry + 0xdc)) || !arg4) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Input Null Ptr\n\033[0m",
						 func, 0x162b);
		return 0xa0022006;
	}

	get_config = (u32 (*)(void *, u32, void *))ops[2];
	if (!get_config)
		return 0xa002201f;
	return get_config(*(void **)(entry + 0xb4), arg3, arg4);
}

/*
 * No symbol in the module. The name is the one it passes to the log.
 *
 * Device state is 0x300 bytes per device. Per codec type it holds the MHAL
 * handle (+0xb4), the irq number (+0xd0) and 0x28 bytes of alignment config
 * (+0xe8). Codec types that share a device id share the state, so everything
 * after the alignment query runs once per device.
 *
 * MHAL_VENC_CreateDevice() gets six arguments here: sp+0x10 in r3, sp+0x14 at
 * [sp] and the handle at [sp, #4]. The callee uses the sixth, which it loads
 * from [sp, #12] after pushing two registers.
 *
 * Vendor bugs, fixed: errors before mi_sys_RegisterDev() returned without
 * destroying the MHAL device or freeing the irq. If mi_sys_RegisterDev() failed,
 * the NULL handle was still unregistered, which is a BUG(), device[0] stayed 1
 * and the irq stayed requested.
 *
 * Uncertain: the meaning of the dev_info words and of the unnamed device
 * fields. Five of the callbacks are declared from
 * their register use. Only their addresses are taken here.
 */
int _MI_VENC_CreateDevice(u32 dev_id, int codec_type)
{
	const char *const func = "_MI_VENC_CreateDevice";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *device = ((u8 *)((char *)mi_venc_bss + 0x458)) + 0x9088 + dev_id * 0x300;
	void **codec_devices = (void **)(device + 0xb4);
	u32 *irqs = (u32 *)(device + 0xd0);
	u32 *align_config;
	struct timer_list *timer;
	u32 unused4, unused5;
	void *handle = NULL;
	u32 irq_config[3];
	void *proc_ops[5];
	u32 dev_info[0x1ac / sizeof(u32)];
	struct proc_dir_entry *dir;
	u32 result;
	int ret;

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: u32DevId[%u]\n\033[0m",
					 func, 0x1467, dev_id);

	if (!device[0]) {
		memset(device, 0, 0x300);
		*(u32 *)(device + 4) = dev_id;
	}

	result = MHAL_VENC_CreateDevice(device, codec_type, 0, &unused4,
					&unused5, &handle);
	if (result) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid DEVID %d. Unable to Create Device :%X\n\033[0m",
						 func, 0x1472, codec_type, result);
		return 0xa0022001;
	}
	codec_devices[codec_type] = handle;

	memset(irq_config, 0, sizeof(irq_config));
	irq_config[0] = sizeof(irq_config);
	irq_config[1] = 1;
	result = MHAL_VENC_GetDevConfig(device, codec_type, 0x80030001, irq_config);
	if (result) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to config IRQ :%X\n\033[0m",
						 func, 0x147d, result);
		MHAL_VENC_DestroyDevice(device, codec_type);
		return 0xa0022007;
	}

	/* 10000 means no irq, as in _MI_VENC_DestroyDevice(). */
	irqs[codec_type] = irq_config[2];
	if (irq_config[2] != 10000) {
		ret = MI_VENC_RequestIrq(irq_config[2],
					 *(const irq_handler_t *)((const u8 *)mi_venc_rodata_0878 +
								  codec_type * 0x18 + 4),
					 "VENC-ISR", device + 0xc + codec_type * 4);
		if (ret) {
			if (MI_DEVICE_GetDebugLevel() ||
			    MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: irq:%d ret %d\n\033[0m",
							 func, 0x1488, irqs[codec_type], ret);
			irqs[codec_type] = 10000;
			MHAL_VENC_DestroyDevice(device, codec_type);
			return 0xa0022007;
		}
	}

	align_config = (u32 *)(device + 0xe8 + codec_type * 0x28);
	memset(align_config, 0, 0x28);
	align_config[1] = 1;
	align_config[0] = 0x28;
	if (MHAL_VENC_GetDevConfig(device, codec_type, 0x80030003, align_config)) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to config alignment.\n\033[0m",
						 func, 0x1491);
		if (irqs[codec_type] != 10000)
			MI_VENC_FreeIrq(irqs[codec_type], device + 0xc + codec_type * 4);
		irqs[codec_type] = 10000;
		MHAL_VENC_DestroyDevice(device, codec_type);
		return 0xa0022007;
	}

	if (device[0]) {
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: DevPassRes Already Initialized\n\033[0m",
						 func, 0x1497);
		return 0;
	}

	device[0] = 1;
	device[0x20] = 0;
	*(void **)(device + 0x24) = _MI_VENC_OnPreProcessInputTask;
	*(void **)(device + 0x2c) = _MI_VENC_EnqueueInputTask;
	*(void **)(device + 0x30) = _MI_VENC_BarrierInputTask;
	*(void **)(device + 0x40) = _MI_VENC_CheckInputTaskStatus;
	*(void **)(device + 0x44) = _MI_VENC_DequeueInputTask;
	*(void **)(device + 0x48) = _MI_VENC_CheckOutputTaskStatus;
	*(void **)(device + 0x4c) = _MI_VENC_DequeueOutputTask;
	*(void **)(device + 0x5c) = _MI_VENC_OnGetInputPortBindCapability;
	*(void **)(device + 0x60) = _MI_VENC_OnGetOutputPortBindCapability;
	*(void **)(device + 0x54) = _MI_VENC_NeedIndividualWorkThread;
	*(void **)(device + 0x64) = _MI_VENC_OnBindInputPort;
	*(void **)(device + 0x68) = _MI_VENC_OnUnBindInputPort;
	*(void **)(device + 0x6c) = _MI_VENC_OnBindOutputPort;
	*(void **)(device + 0x70) = _MI_VENC_OnUnBindOutputPort;
	*(u32 *)(device + 0x80) = 1;
	*(u16 *)(device + 0x84) = dev_id == 1 ? 2000 : 120;
	*(void **)(device + 0x88) = device;

	memset(dev_info, 0, sizeof(dev_info));
	dev_info[0] = 2;
	dev_info[1] = dev_id;
	dev_info[2] = 1;
	dev_info[3] = 0;
	dev_info[4] = 0x10;
	dev_info[5] = 1;
	dev_info[6] = *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x290)) + 0x230);
	memcpy(&dev_info[7], device + 0x24, 0x64);

	memset(proc_ops, 0, sizeof(proc_ops));
	proc_ops[0] = _MI_VENC_OnDumpDevAttr;
	proc_ops[1] = _MI_VENC_OnDumpChannelAttr;
	proc_ops[2] = _MI_VENC_OnDumpInputPortAttr;
	proc_ops[3] = _MI_VENC_OnDumpOutPortAttr;
	proc_ops[4] = _MI_VENC_OnHelp;

	dir = MI_COMMON_RealGetSelfDir((struct proc_dir_entry *)MI_DEVICE_GetSelfDir());
	*(void **)(device + 8) = mi_sys_RegisterDev(dev_info, device, proc_ops, dir);
	if (!*(void **)(device + 8)) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Failed to register dev[%d].\033[0m",
						 func, 0x14d7, dev_id);
		goto error;
	}

	*(u32 *)(device + 0x1c) = 8;
	*(u32 *)(device + 0xb0) = 0;
	*(u32 *)(device + 0x2e4) = 0xffffffff;
	mi_venc_InitSw((u32 *)(device + 0x210), 30, 0,
		       (u32)_MI_VENC_ReportDevFps, (u32)device);
	mi_venc_InitSw((u32 *)(device + 0x160), 50, 0,
		       (u32)_MI_VENC_ReportDevUtil, (u32)device);

	timer = (struct timer_list *)(device + 0x2e8);
	init_timer(timer);
	timer->expires = 0;
	timer->function = mi_venc_worker_thread_timeout_monitor;
	timer->data = (unsigned long)device;
	add_timer(timer);

	if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", func, 0x14e9);
	return 0;

error:
	if (irqs[codec_type] != 10000)
		MI_VENC_FreeIrq(irqs[codec_type], device + 0xc + codec_type * 4);
	irqs[codec_type] = 10000;
	device[0] = 0;
	*(void **)(device + 8) = NULL;
	if (codec_devices[codec_type]) {
		/* Stock logs its own return code, not the destroy result. */
		if (MHAL_VENC_DestroyDevice(device, codec_type) &&
		    (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		     MI_DEVICE_IsDebugFileMatch(file)))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to destroy device type:%d %X\n\033[0m",
						 func, 0x14f6, codec_type, 0xa0022007);
		codec_devices[codec_type] = NULL;
	}
	return 0xa0022007;
}

u32 MHAL_VENC_CreateInstance(void *ops, void *arg, void **instance)
{
	const char *const func = "MHAL_VENC_CreateInstance";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u32 (*create)(void *, void **);

	if (!ops || !arg || !instance) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Input Null Ptr\n\033[0m", func, 0x163d);
		return 0xa0022006;
	}
	if (*instance) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: MHAL driver channel has already initialized.\n\033[0m", func, 0x1642);
		return 0xa0022002;
	}
	create = (u32 (*)(void *, void **))((u32 *)ops)[4];
	if (!create)
		return 0xa002201f;
	create(arg, instance);
	if (*instance)
		return 0;
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: No Instance Ptr\n\033[0m", func, 0x164b);
	return 0xa0022006;
}

u32 MHAL_VENC_DestroyInstance(void *channel)
{
	const char *const func = "MHAL_VENC_DestroyInstance";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *ch = channel;
	u8 *device;
	u32 type, line, result;
	u32 *ops;
	void *instance;
	u32 (*destroy)(void *);

	if (!ch || !(device = *(u8 **)(ch + 0x24))) {
		line = 0x165d;
	} else {
		type = *(u32 *)(ch + 0x120);
		if (type > 2) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m", func, 0x1663);
			return 0xa0022003;
		}
		ops = *(u32 **)(device + 0xdc + type * 4);
		if (ops) {
			*ch = 0;
			instance = *(void **)(ch + 0x1bc);
			if (!instance)
				return 0;
			destroy = (u32 (*)(void *))ops[5];
			if (!destroy)
				return 0xa002201f;
			result = destroy(instance);
			*(void **)(ch + 0x1bc) = NULL;
			return result;
		}
		line = 0x1669;
	}
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Input Null Ptr\n\033[0m", func, line);
	return 0xa0022006;
}

/*
 * Forwards to the driver callback at ops + 0x30, selected by the device type at
 * channel + 0x120. buf_info is still in r1 at the indirect call, which Ghidra
 * drops; MHAL_VENC_DummyQueryBufSize, the dummy driver's entry in that slot,
 * takes and checks both arguments.
 *
 * Uncertain: the layout of the block behind buf_info, which is only passed on
 * here, and the names of the channel, device and ops fields, which are left as
 * offsets.
 */
u32 MHAL_VENC_QueryBufSize(void *channel, void *buf_info)
{
	const char *const func = "MHAL_VENC_QueryBufSize";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *ch = channel;
	u8 *device;
	u32 type, line;
	u32 *ops;
	u32 (*query)(void *, void *);

	if (!ch || !(device = *(u8 **)(ch + 0x24)) || !buf_info) {
		line = 0x1683;
	} else {
		type = *(u32 *)(ch + 0x120);
		if (type > 2) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m", func, 0x168a);
			return 0xa0022003;
		}
		ops = *(u32 **)(device + 0xdc + type * 4);
		if (ops) {
			query = (u32 (*)(void *, void *))ops[12];
			if (!query)
				return 0xa002201f;
			return query(*(void **)(ch + 0x1bc), buf_info);
		}
		line = 0x1690;
	}
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Null Pointer.\n\033[0m", func, line);
	return 0xa0022006;
}

/*
 * channel is the per-channel resource (the one _MI_VENC_FreeChnMemory takes):
 * +0x04 channel id, +0x24 device resource (device id at its +4), +0x38 algo
 * buffer (u64 physical, mapping, size), +0x48 reference buffers (16 bytes
 * each), +0xa8 mfc buffer, +0x1b0 reference count.
 * +0x1c0 is the 0xd8-byte block MHAL_VENC_QueryBufSize fills in; the allocated
 * addresses are written back into it.
 *
 * Uncertain:
 * - The meaning of the first two words of that block. The first equals its
 *   size and the second is always 1.
 * - The rest of its layout. A codec callback fills it in, so its fields are
 *   known only from their use here. The word at block + 0x28 is taken as the
 *   total reference size: it goes to +0x34, the size slot of the RefMemInfo
 *   that _MI_VENC_FreeChnMemory logs at +0x28, and is otherwise only tested.
 * - The last argument of mi_sys_PrivateDevChnHeapAlloc (always 0) and the
 *   fourth of mi_sys_PrivateDevChnHeapFree. The latter is r3, which still holds
 *   the high address word and is probably only padding before a u64.
 */
int _MI_VENC_AllocBuf(void *channel)
{
	const char *const func = "_MI_VENC_AllocBuf";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *chn = channel;
	u8 *info = chn + 0x1c0;
	u64 *algo_phys = (u64 *)(chn + 0x38);
	u64 *mfc_phys = (u64 *)(chn + 0xa8);
	char name[32] = { 0 };
	u8 i;

	memset(info, 0, 0xd8);
	*(u32 *)info = 0xd8;
	*(u32 *)(info + 4) = 1;

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: query size\n\033[0m",
					 func, 0x559);

	if (MHAL_VENC_QueryBufSize(chn, info)) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: QueryBufSize\n\033[0m",
						 func, 0x55d);
		return 0xa0022010;
	}

	*(u32 *)(chn + 0x44) = *(u32 *)(info + 0x18);
	*(u32 *)(chn + 0x34) = *(u32 *)(info + 0x28);

	if (*(u32 *)(info + 0x18) && !*algo_phys && !*(void **)(chn + 0x40)) {
		sprintf(name, "venc-algo-mem%d", *(u32 *)(chn + 4));
		if (mi_sys_PrivateDevChnHeapAlloc(2, *(u32 *)(*(u8 **)(chn + 0x24) + 4),
						  *(u32 *)(chn + 4), name,
						  *(u32 *)(info + 0x18), algo_phys, 0)) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: mi_sys_MMA_Alloc_Timeout %s\n\033[0m",
							 func, 0x56e, name);
			return 0xa0022010;
		}

		*(void **)(chn + 0x40) = mi_sys_Vmap(*algo_phys, *(u32 *)(chn + 0x44), 1);
		if (!*(void **)(chn + 0x40)) {
			mi_sys_PrivateDevChnHeapFree(2, *(u32 *)(*(u8 **)(chn + 0x24) + 4),
						     *(u32 *)(chn + 4),
						     *(u32 *)(chn + 0x3c),
						     *(u32 *)(chn + 0x38),
						     *(u32 *)(chn + 0x3c));
			*algo_phys = 0;
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: null stAlMemInfo.pVirAddr\n\033[0m",
							 func, 0x579);
			return 0xa0022010;
		}

		if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: [%s][%d] AlMemInfo:phyAddr[0x%llx] pVirAddr[%p] size[0x%x]\n\033[0m",
						 func, 0x57d, func, 0x57d, *algo_phys,
						 *(void **)(chn + 0x40), *(u32 *)(chn + 0x44));
	}

	if (*(u32 *)(info + 0x28)) {
		/* This error leaves the algo buffer allocated, unlike the two below. */
		if (!*(u32 *)(info + 0x2c)) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Split u32RefBufNum must > 0 \n\033[0m",
							 func, 0x586, *(u32 *)(info + 0x2c));
			return 0xa0022010;
		}
		*(u32 *)(chn + 0x1b0) = *(u32 *)(info + 0x2c);

		if (!*mfc_phys) {
			sprintf(name, "venc-mfc-mem%d", *(u32 *)(chn + 4));
			if (mi_sys_PrivateDevChnHeapAlloc(2, *(u32 *)(*(u8 **)(chn + 0x24) + 4),
							  *(u32 *)(chn + 4), name,
							  *(u32 *)(info + 0xcc), mfc_phys, 0)) {
				_MI_VENC_FreeChnMemory(chn);
				if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
				    MI_DEVICE_IsDebugFileMatch(file))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: mi_sys_MMA_Alloc_Timeout %s\n\033[0m",
								 func, 0x591, name);
				return 0xa0022010;
			}
			*(u64 *)(info + 0xc0) = *mfc_phys;
		}

		/*
		 * Stock compares an 8-bit index and has no upper bound on the count.
		 * Unlike the buffers above, an existing reference buffer is not
		 * checked for, so a second call allocates over it.
		 */
		for (i = 0; i < *(u32 *)(info + 0x2c); i++) {
			u8 *ref = info + 0x30 + i * 0x18;
			u64 *ref_phys = (u64 *)(chn + 0x48 + i * 0x10);

			sprintf(name, "venc-ref-mem%d-%d", *(u32 *)(chn + 4), i);
			if (mi_sys_PrivateDevChnHeapAlloc(2, *(u32 *)(*(u8 **)(chn + 0x24) + 4),
							  *(u32 *)(chn + 4), name,
							  *(u32 *)(ref + 0xc), ref_phys, 0)) {
				_MI_VENC_FreeChnMemory(chn);
				if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
				    MI_DEVICE_IsDebugFileMatch(file))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: mi_sys_MMA_Alloc_Timeout %s\n\033[0m",
								 func, 0x59d, name);
				return 0xa0022010;
			}
			*(u64 *)ref = *ref_phys;
		}
	}

	*(u64 *)(info + 0x10) = *algo_phys;
	*(void **)(info + 8) = *(void **)(chn + 0x40);
	return 0;
}

u32 MHAL_VENC_SetParam(void *channel, u32 param, void *value)
{
	const char *const func = "MHAL_VENC_SetParam";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *ch = channel;
	u8 *device;
	u32 type;
	u32 *ops;
	u32 (*set_param)(void *, u32, void *);

	if (!ch || !(device = *(u8 **)(ch + 0x24)) || !value) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Null Pointer.\n\033[0m", func, 0x16a4);
		return 0xa0022006;
	}
	type = *(u32 *)(ch + 0x120);
	if (type > 2) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m", func, 0x16ab);
		return 0xa0022003;
	}
	ops = *(u32 **)(device + 0xdc + type * 4);
	if (!ops) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Uninitialized drivers.\n\033[0m", func, 0x16b1);
		return 0xa0022006;
	}
	set_param = (u32 (*)(void *, u32, void *))ops[6];
	if (!set_param)
		return 0xa002201f;
	return set_param(*(void **)(ch + 0x1bc), param, value);
}

/*
 * `channel` is the channel state + 8, as the only caller,
 * _MI_VENC_EnqueueInputTask, passes it. +0x124 is the codec type, +0x114 the
 * buffer that MI_VENC_VAT_GetAntiTamperBytes fills and +0x118 its length.
 *
 * Uncertain: the names of these fields and of the parameter ids; only their
 * offsets and values are known.
 *
 * The length is cleared before the parameter is set, so the data is dropped
 * when MHAL_VENC_SetParam fails. The 0x8003000a case cannot be reached after
 * the type check, but the binary has it.
 */
u32 _MI_VENC_InsertAntiTamperData(void *channel)
{
	const char *const func = "_MI_VENC_InsertAntiTamperData";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *ch = channel;
	u32 value[4], type, param, result;

	if (*(u32 *)(ch + 0x124) - 2 > 1)
		return 0;
	if (!*(u32 *)(ch + 0x118))
		return 0;
	memset(value, 0, sizeof(value));
	value[0] = 0x10;
	value[1] = 1;
	value[2] = *(u32 *)(ch + 0x114);
	value[3] = *(u32 *)(ch + 0x118);
	type = *(u32 *)(ch + 0x124);
	*(u32 *)(ch + 0x118) = 0;
	if (type == 2)
		param = 0x8000000e;
	else if (type == 3)
		param = 0x8001000c;
	else
		param = 0x8003000a;
	result = MHAL_VENC_SetParam(channel, param, value);
	if (!result)
		return 0;
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x352, result);
	return 0xa002201f;
}

u32 _MI_VENC_SetMaxResolution(void *channel, u32 *attr)
{
 u32 value[5];
 u32 param;

 memset(value, 0, sizeof(value));
 value[0] = 0x14;
 value[1] = 1;
 value[4] = 0;
 switch (attr[0]) {
 case 2: param = 0x80000000; break;
 case 3: param = 0x80010000; break;
 case 4: param = 0x80020001; break;
 case 5: return 0;
 default: return 0xa0022008;
 }
 value[2] = attr[1];
 value[3] = attr[2];
 return MHAL_VENC_SetParam(channel, param, value) ? 0xa0022003 : 0;
}

u32 _MI_VENC_SetRoiCfg(void *channel, u32 index)
{
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 const char *const func = "_MI_VENC_SetRoiCfg";
 u8 *ch = channel;
 u8 *roi;
 u32 param, result;
 if (!ch || index >= 8) {
  printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0x6b1, "pstChnRes == NULL || u32Index >= MAX_ROI_AREA");
  BUG();
 }
 roi = ch + 0x298 + index * 0x28;
 if (*(u32 *)roi != 0x28) return 0;
 if (*(u32 *)(ch + 0x124) == 2) param = 0x8000000b;
 else if (*(u32 *)(ch + 0x124) == 3) param = 0x80010009;
 else param = 0x80030009;
 result = MHAL_VENC_SetParam(channel, param, roi);
 if (!result) return 0;
 if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x6c0, result);
 return 0xa002201f;
}

u32 MHAL_VENC_GetParam(void *channel, u32 param, void *value)
{
	const char *const func = "MHAL_VENC_GetParam";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *ch = channel;
	u8 *device;
	u32 type;
	u32 *ops;
	u32 (*get_param)(void *, u32, void *);

	if (!ch || !(device = *(u8 **)(ch + 0x24)) || !value) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Null Pointer.\n\033[0m", func, 0x16c4);
		return 0xa0022006;
	}
	type = *(u32 *)(ch + 0x120);
	if (type > 2) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m", func, 0x16cb);
		return 0xa0022003;
	}
	ops = *(u32 **)(device + 0xdc + type * 4);
	if (!ops) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Uninitialized drivers.\n\033[0m", func, 0x16d1);
		return 0xa0022006;
	}
	if (!ops[6])
		return 0xa002201f;
	get_param = (u32 (*)(void *, u32, void *))ops[7];
	return get_param(*(void **)(ch + 0x1bc), param, value);
}

/*
 * Proc dump of the output ports: one table for all channels of the device,
 * then one table per rate control group. "state" is a channel entry of the
 * 0x908-byte array and "chn" is state + 8, the pointer the MHAL calls take.
 *
 * rc_group is a byte table in .rodata + 0xd58, most likely what the compiler
 * made of a switch. It maps the rate control mode (chn + 0x14c, 1 to 9) to the
 * pass that prints it. 100 matches no pass, so modes 3 and 5 are never shown
 * and the last branch below cannot run in the stock module either.
 *
 * Stock dispatches on the mode twice. The second jump table repeats the CBR,
 * VBR and FixQP cases with zeroed values, but only modes 3, 5 and 6 get that
 * far, so those copies are dead and are left out.
 *
 * Uncertain: the field meanings. They are named after the column headings.
 * Q factor is a signed halfword here, while _MI_VENC_AbortFrame uses the whole
 * word at the same offset.
 */
u32 _MI_VENC_OnDumpOutPortAttr(int (*emit)(void *, ...), void *context,
			       int device)
{
	static const u8 rc_group[] = { 1, 2, 100, 0, 100, 3, 1, 2, 0 };
	const char *const func = "_MI_VENC_OnDumpOutPortAttr";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u32 owner = (u32)(((u8 *)((char *)mi_venc_bss + 0x458)) + device * 0x300 + 37000);
	bool first = true;
	u8 *state = ((u8 *)((char *)mi_venc_bss + 0x458));
	int group;
	int i;

	emit(emit, context,
	     "---------------------------- OutputPort of dev:%2d -----------------------------\n",
	     device);

	for (i = 0; i < 16; i++, state += 0x908) {
		const char *codec;
		u32 profile, ref_num, buf_size;
		u8 by_frame;

		if (!state[8] || !*(u32 *)(state + 0x2c) ||
		    (!(*(u32 *)((char *)&mi_venc_data + 0x290)) && *(u32 *)(state + 0x2c) != owner))
			continue;

		switch (*(u32 *)(state + 0x12c)) {
		case 2:
			codec = "H264";
			profile = *(u32 *)(state + 0x13c);
			ref_num = *(u32 *)(state + 0x150);
			break;
		case 3:
			codec = "H265";
			profile = *(u32 *)(state + 0x13c);
			ref_num = *(u32 *)(state + 0x150);
			break;
		case 4:
			codec = "JPGE";
			profile = 0;
			ref_num = 0;
			break;
		default:
			codec = "????";
			profile = 0;
			ref_num = 0;
			break;
		}
		buf_size = *(u32 *)(state + 0x1b4);
		by_frame = state[0x6bc];

		if (*(void **)(state + 0xc0)) {
			mi_sys_Ringpool_GetRecordUnreadNum(*(void **)(state + 0xc0), 0,
							   (u32 *)(state + 0x104));
			mi_sys_Ringpool_GetRecordTotalNum(*(int **)(state + 0xc0), 0,
							  (int *)(state + 0x100));
		}

		if (first)
			emit(emit, context,
			     "%5s%7s%9s %9s%8s%10s%10s%9s%10s%10s%15s%14s%15s\n",
			     "ChnId", "CODEC", "Profile", "BufSize", "RefNum",
			     "bByFrame", "FrameCnt", "DropCnt", "DropLine",
			     "ReEncCnt", "RingUnreadCnt", "RingTotalCnt",
			     "UsrLockedCnt");
		emit(emit, context,
		     "%5d%7s%9d %9d%8d%10d%10d%9d%10d%10d%15d%14d%15d\n",
		     i, codec, profile, buf_size, ref_num, by_frame,
		     *(u32 *)(state + 0x6fc), *(u32 *)(state + 0x700),
		     *(u32 *)(state + 0x704), *(u32 *)(state + 0x708),
		     *(u32 *)(state + 0x104), *(u32 *)(state + 0x100),
		     *(u32 *)(state + 0x10c));
		first = false;
	}

	for (group = 0; group < 4; group++) {
		u8 *chn = ((u8 *)((char *)mi_venc_bss + 0x458)) + 8;

		first = true;
		for (i = 0; i < 16; i++, chn += 0x908) {
			const char *codec;
			/* Rate control block with two 64-byte JPEG tables: the byte view
			 * gives the stack guard. */
			union {
				u32 words[0xb0 / sizeof(u32)];
				u8 bytes[0xb0];
			} rc;
			u32 *param = rc.words;
			u32 mode;
			u32 err;

			if (!chn[0] || !*(u32 *)(chn + 0x24) ||
			    (!(*(u32 *)((char *)&mi_venc_data + 0x290)) && *(u32 *)(chn + 0x24) != owner))
				continue;

			mode = *(u32 *)(chn + 0x14c);
			if (mode - 1 >= ARRAY_SIZE(rc_group) ||
			    rc_group[mode - 1] != group)
				continue;

			switch (mode) {
			case 1:
			case 2:
			case 4:
				codec = "H264";
				break;
			case 6:
				codec = "MJPG";
				break;
			case 7:
			case 8:
			case 9:
				codec = "H265";
				break;
			default:
				codec = "????";
				break;
			}

			switch (mode) {
			case 1:
			case 7:
				if (first)
					emit(emit, context,
					     "%5s%8s%5s%11s%11s%7s%7s%8s%8s\n",
					     "ChnId", "RateCtl", "GOP", "MaxBitrate",
					     "IPQPDelta", "MaxQp", "MinQp", "MaxIQp",
					     "MinIQp");
				emit(emit, context,
				     "%5d%8s%5d%11d%11d%7d%7d%8d%8d\n", i, "CBR",
				     *(u32 *)(chn + 0x150), *(u32 *)(chn + 0x160),
				     *(u32 *)(chn + 0x184), *(u32 *)(chn + 0x17c),
				     *(u32 *)(chn + 0x180), *(u32 *)(chn + 0x188),
				     *(u32 *)(chn + 0x18c));
				break;
			case 2:
			case 8:
				if (first)
					emit(emit, context,
					     "%5s%8s%5s%11s%11s%7s%7s%8s%8s%11s\n",
					     "ChnId", "RateCtl", "GOP", "MaxBitrate",
					     "IPQPDelta", "MaxQp", "MinQp", "MaxIQp",
					     "MinIQp", "ChangePos");
				emit(emit, context,
				     "%5d%8s%5d%11d%11d%7d%7d%8d%8d%11d\n", i, "VBR",
				     *(u32 *)(chn + 0x150), *(u32 *)(chn + 0x160),
				     *(u32 *)(chn + 0x17c), *(u32 *)(chn + 0x164),
				     *(u32 *)(chn + 0x168), *(u32 *)(chn + 0x184),
				     *(u32 *)(chn + 0x188), *(u32 *)(chn + 0x180));
				break;
			case 4:
			case 9:
				if (first)
					emit(emit, context, "%5s%8s%5s%6s%6s\n",
					     "ChnId", "RateCtl", "GOP", "QP.I",
					     "QP.P");
				emit(emit, context, "%5d%8s%5d%6d%6d\n", i, "FixQP",
				     *(u32 *)(chn + 0x150), *(u32 *)(chn + 0x15c),
				     *(u32 *)(chn + 0x160));
				break;
			case 6:
				memset(&rc, 0, sizeof(rc));
				param[0] = sizeof(rc);
				param[1] = 1;
				err = MHAL_VENC_GetParam(chn, 0x80020003, param);
				if (err) {
					if (MI_DEVICE_GetDebugLevel() ||
					    MI_DEVICE_IsDebugFuncMatch(func) ||
					    MI_DEVICE_IsDebugFileMatch(file))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m",
									 func, 0x119a, err);
					return 0xa002201f;
				}
				if (first)
					emit(emit, context, "%5s%9s%9s\n", "ChnId",
					     "RateCtl", "Qfactor");
				emit(emit, context, "%5d%9s%9d\n", i, "FixQP",
				     *(s16 *)&param[3]);
				break;
			default:
				if (first)
					emit(emit, context, "%5s%7s%12s\n", "ChnId",
					     "CODEC", "BufSize");
				emit(emit, context, "%5d%7s%12d\n", i, codec, -1);
				break;
			}
			first = false;
		}
	}

	return 0;
}

int _MI_VENC_AbortFrame(void *channel, void *frame, int jpeg, u8 *reencode)
{
 const char *const func = "_MI_VENC_AbortFrame";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state = channel;
 u32 cfg[5], result = 0, err, delta;
 /* Rate control block with two 64-byte JPEG tables: a byte view gives the stack guard. */
 union {
  u32 words[44];
  u8 bytes[44 * 4];
 } value_buf;
 u32 *value = value_buf.words;
 if (!jpeg) {
  memset(cfg, 0, 12); cfg[0] = 12; cfg[1] = 1;
  err = MHAL_VENC_SetParam(channel, 0x8003000b, cfg);
  if (err && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to restore at CH%2d err:%X\n\033[0m", func, 0x970, *(u32 *)(state+4), err);
 }
 if (!state[0x628] || (*(u32 *)((u8 *)frame+8) & 1))
  state[0x628] = *reencode ? (*(u32 *)(char *)((char *)&mi_venc_data + 0x18c)) : (*(u32 *)(char *)((char *)&mi_venc_data + 0x180));
 else if (state[0x628] == 1) {
  state[0x628] = 0;
  if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Failed to re-encode/discard, generate next GOP\n\033[0m", func, 0x97e);
  state[0x108] = 1; *reencode = 0;
 } else state[0x628]--;
 if (!*reencode) return 0;
 if (!jpeg) {
  memset(cfg, 0, sizeof(cfg)); cfg[0] = 20; cfg[1] = 1;
  ((u8 *)cfg)[8] = ((*reencode ? (*(u32 *)(char *)((char *)&mi_venc_data + 0x18c)) : (*(u32 *)(char *)((char *)&mi_venc_data + 0x180))) + 1 - state[0x628]) * (*reencode ? (*(u32 *)(char *)((char *)&mi_venc_data + 0x190)) : (*(u32 *)(char *)((char *)&mi_venc_data + 0x184)));
  err = MHAL_VENC_SetParam(channel, 0x8003000c, cfg);
  if (err && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to set frame cfg at CH%2d err:%X\n\033[0m", func, 0x9b5, *(u32 *)(state+4), err);
  return 0;
 }
 memset(value, 0, sizeof(value_buf)); value[0] = 0xb0; value[1] = 1;
 err = MHAL_VENC_GetParam(channel, 0x80020003, value);
 if (err) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x994, err);
  result = 0xa002201f;
 }
 delta = *reencode ? (*(u32 *)(char *)((char *)&mi_venc_data + 0x194)) : (*(u32 *)(char *)((char *)&mi_venc_data + 0x188));
 if (value[3] > 100 || value[3] < delta) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid Q factor:%d\n\033[0m", func, 0x99b, value[3]);
  return 0xa0022007;
 }
 value[3] -= delta;
 if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Set new Q factor:%d\n\033[0m", func, 0x9a1, value[3]);
 err = MHAL_VENC_SetParam(channel, 0x80020003, value);
 if (err) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x9a5, err);
  result = 0xa002201f;
 }
 return result;
}

u32 _MI_VENC_ConvertRc(u8 *channel, u32 *input, u32 *output)
{
 const char *const func = "_MI_VENC_ConvertRc";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u32 result, i, mode;
 /* Rate control block with two 64-byte JPEG tables: a byte view gives the stack guard. */
 union {
  u32 words[44];
  u8 bytes[44 * 4];
 } previous_buf;
 u32 *previous = previous_buf.words;
 if (!channel || !input || !output)
  return 0xa0022006;
 memset(output, 0, 0xb0);
 output[0] = 0xb0;
 output[1] = 1;
 mode = input[0];
 switch (mode) {
 case 1: case 7:
  output[2] = mode == 1 ? 1 : 4;
  output[4] = input[2];
  output[3] = input[1]; output[5] = input[3]; output[6] = input[4];
  output[7] = input[5]; output[8] = input[6];
  break;
 case 2: case 8:
  output[2] = mode == 2 ? 2 : 5;
  output[3] = input[1]; output[5] = input[3]; output[6] = input[4];
  output[7] = input[5]; output[8] = input[6]; output[9] = input[7];
  break;
 case 4: case 9:
  output[2] = mode == 4 ? 3 : 6;
  output[3] = input[1]; output[4] = input[2]; output[5] = input[3];
  output[6] = input[4]; output[7] = input[5];
  *(u32 *)(channel + 0x6b8) = input[1];
  *(u32 *)(channel + 0x6bc) = 0;
  *(u32 *)(channel + 0x6c0) = input[2];
  *(u32 *)(channel + 0x6c4) = input[3];
  return 0;
 case 5: case 6:
  memset(previous, 0, sizeof(previous_buf));
  previous[0] = 0xb0; previous[1] = 1;
  result = MHAL_VENC_GetParam(channel, 0x80020003, previous);
  if (result) {
   if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, mode == 5 ? 0x3ff : 0x3e5, result);
   return 0xa002201f;
  }
  for (i = 0; i < 128; i++)
   ((u8 *)output)[16 + i] = ((u8 *)previous)[16 + i];
  *(u32 *)(channel + 0x6b8) = 0;
  if (mode == 5) {
   output[2] = 8; output[3] = input[1];
   output[0x26] = 0x5a; output[0x27] = 0x14;
   output[0x24] = input[2]; output[0x25] = input[3];
   *(u32 *)(channel + 0x6bc) = input[1];
   *(u32 *)(channel + 0x6c0) = input[2];
   *(u32 *)(channel + 0x6c4) = input[3];
  } else {
   output[2] = 7; output[3] = input[3];
   *(u32 *)(channel + 0x6bc) = 0;
   *(u32 *)(channel + 0x6c0) = input[1];
   *(u32 *)(channel + 0x6c4) = input[2];
  }
  return 0;
 default:
  if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Unsupported RC mode %d\n\033[0m", func, 0x415, mode);
  return 0xa0022003;
 }
 *(u32 *)(channel + 0x6b8) = input[1];
 *(u32 *)(channel + 0x6bc) = input[5];
 *(u32 *)(channel + 0x6c0) = input[3];
 *(u32 *)(channel + 0x6c4) = input[4];
 return 0;
}

u32 _MI_VENC_ConfigInstance(u8 *channel, u32 *attr)
{
 const char *func = "_MI_VENC_ConfigInstance";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u32 resolution[5] = {0}, profile[3] = {0};
 u8 rc_bytes[0xb0] = {0};
 u32 *rc = (u32 *)rc_bytes;
 u32 expected, resolution_cmd, rc_cmd, result, mode;
 if (!channel || !attr) return 0xa0022006;
 resolution[0] = 0x14; resolution[1] = 1;
 rc[0] = 0xb0; rc[1] = 1;
 profile[0] = 0xc; profile[1] = 1;
 if (*(u32 *)(channel + 0x11c) == 0xb) resolution[4] = 0;
 else if (attr[0] == 4 && *(u32 *)(channel + 0x11c) == 0) resolution[4] = 2;
 else if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: YUV Format not supported, use NV12 by default\n\033[0m", func, 0x477);
 if (attr[0] == 2 || attr[0] == 3) {
  resolution[2] = attr[6]; resolution[3] = attr[7];
  *(u8 **)(channel + 0x6c8) = channel + 0x13c;
  *(u8 **)(channel + 0x6cc) = channel + 0x140;
  expected = attr[0] == 2 ? 0x8000000c : 0x8001000a;
  resolution_cmd = attr[0] == 2 ? 0x80000000 : 0x80010000;
 } else if (attr[0] == 4) {
  resolution[2] = attr[5]; resolution[3] = attr[6];
  *(u8 **)(channel + 0x6c8) = channel + 0x138;
  *(u8 **)(channel + 0x6cc) = channel + 0x13c;
  expected = 0x80020003; resolution_cmd = 0x80020001;
 } else return 0xa0022008;
 *(u8 **)(channel + 0x6d0) = channel + 0x128;
 *(u8 **)(channel + 0x6d4) = channel + 0x12c;
 result = _MI_VENC_ConvertRc(channel, attr + 10, rc);
 if (result) return result;
 mode = attr[10];
 if (mode >= 1 && mode <= 4) rc_cmd = 0x8000000c;
 else if (mode == 5 || mode == 6) rc_cmd = 0x80020003;
 else if (mode >= 7 && mode <= 9) rc_cmd = 0x8001000a;
 else {
  if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch("_MI_VENC_GetRcIdx") || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Unsupported RC mode %d\n\033[0m", "_MI_VENC_GetRcIdx", 0x435, attr[10]);
  return 0xa0022003;
 }
 if (rc_cmd != expected) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Input RC attr type:%d does not match with expected type:%d\n\033[0m", func, 0x4a7, rc_cmd, expected);
  return 0xa0022003;
 }
 if (MHAL_VENC_SetParam(channel, resolution_cmd, resolution)) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to set resolution\n\033[0m", func, 0x4ad);
  return 0xa0022003;
 }
 if (MHAL_VENC_SetParam(channel, rc_cmd, rc)) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to set RC\n\033[0m", func, 0x4b4);
  return 0xa0022003;
 }
 if (attr[0] == 2) {
  profile[2] = attr[4] == 0 ? 0x42 : 0x4d;
  if (attr[4] != 0 && attr[4] != 1 && (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: profile:%d is not supported, set main profile as default\n\033[0m", func, 0x4c1, attr[4]);
  if (MHAL_VENC_SetParam(channel, 0x8000000a, profile)) {
   if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to set profile\n\033[0m", func, 0x4c6);
   return 0xa0022003;
  }
 }
 return 0;
}

u32 _MI_VENC_GetRoiCfg(void *channel, u32 *config)
{
	const char *const func = "_MI_VENC_GetRoiCfg";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *ch = channel;
	u32 type, param, result;

	if (!config || !ch)
		return 0xa0022006;
	if (!*ch)
		return 0xa0022005;
	memset(config, 0, 0x28);
	config[0] = 0x28;
	config[1] = 2;
	type = *(u32 *)(ch + 0x124);
	param = type == 2 ? 0x8000000b : type == 3 ? 0x80010009 : 0x80030009;
	config[2] = 2;
	result = MHAL_VENC_GetParam(channel, param, config);
	if (!result)
		return 0;
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x8a0, result);
	return 0xa002201f;
}

u32 MHAL_VENC_GetEngStatus(void *device, u32 type, void *status)
{
	const char *const func = "MHAL_VENC_GetEngStatus";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u32 *ops;
	u32 (*get_status)(void *, void *);

	if (!device || !status) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Null Pointer.\n\033[0m", func, 0x16e3);
		return 0xa0022006;
	}
	if (type > 2) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m", func, 0x16e8);
		return 0xa0022003;
	}
	ops = *(u32 **)((u8 *)device + 0xdc + type * 4);
	if (!ops) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Uninitialized drivers.\n\033[0m", func, 0x16ed);
		return 0xa0022006;
	}
	get_status = (u32 (*)(void *, void *))ops[13];
	return get_status ? get_status(*(void **)((u8 *)device + 0xb4 + type * 4), status) : 0xa002201f;
}

u32 MHAL_VENC_CheckInstanceStatus(void *channel, void *status)
{
 const char *const func = "MHAL_VENC_CheckInstanceStatus";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *ch = channel, *device;
 u32 type, *ops, result;
 u32 (*check)(void *, void *);
 if (!ch || !(device = *(u8 **)(ch + 0x24)) || !status) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Null Pointer.\n\033[0m", func, 0x1700);
  return 0xa0022006;
 }
 type = *(u32 *)(ch + 0x120);
 if (type > 2) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m", func, 0x1707);
  return 0xa0022003;
 }
 ops = *(u32 **)(device + 0xdc + type * 4);
 if (!ops) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Null Pointer.\n\033[0m", func, 0x170c);
  return 0xa0022006;
 }
 check = (u32 (*)(void *, void *))ops[14];
 if (!check) return 0xa002201f;
 result = check(*(void **)(ch + 0x1bc), status);
 if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Returns :%d\n\033[0m", func, 0x1716, result);
 return result;
}

/*
 * Polls the MHAL instance of the channel in task[0] for the input task that
 * was enqueued MillsecAfterTaskEnqueued ms ago. Returns
 *   0  still pending; the device timer at +0x2e8 is rearmed 55 jiffies ahead
 *   1  finished (channel word +0x88c set to 3)
 *   3  dropped; the unfinished ring pool record is cancelled
 * Every other exit is a BUG().
 *
 * Instance status: 0 idle, 1 still processing and 3 timed out come from the log
 * strings; 2 done is inferred from its return path. Channel word +0x88c: 4
 * makes a done or idle task count as dropped, 5 is set when a timeout is
 * recovered.
 *
 * g_data_0290 is a config table with 0xa4 bytes per device. The proc handlers
 * name the words used here: +0x1c enables running a shell script, +0x20 is the
 * script's command line, +0xa0 enables recovery, +0xa4 enables time recording.
 *
 * Vendor behaviour kept: the MHAL timeout log (line 0xcc6) passes the elapsed
 * time without a conversion for it, and the command line is copied into a
 * 128-byte buffer with no length check.
 *
 * Uncertain: the meaning of word +0x34 (compared with 2) in the buffer info at
 * task[3], and the names of the states. arg1 is not used. The binary sets only
 * two arguments for mi_sys_RingPool_CancelUnFinishedTailRecord(); the function
 * declares a third that it does not read, so 0 is passed here.
 */
u32 _MI_VENC_CheckInputTaskStatus(void *arg1, u32 *task, u32 MillsecAfterTaskEnqueued)
{
	const char *const func = "_MI_VENC_CheckInputTaskStatus";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *config = (u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x290));
	u8 *state, *device, *buf_info;
	struct semaphore *sem;
	int channel;
	u32 timeout, status, result;

#define DEBUG(level) \
	(MI_DEVICE_GetDebugLevel() > (level) || MI_DEVICE_IsDebugFuncMatch(func) || \
	 MI_DEVICE_IsDebugFileMatch(file))

	if (DEBUG(3))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", func, 0xc7e);

	channel = (int)task[0];
	if (channel > 15) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xc83, "1");
		BUG();
	}

	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	device = *(u8 **)(state + 0x2c);

	if (state[9] != 1) {
		if (DEBUG(2))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: chn[%u] Stopped\n\033[0m",
						 func, 0xc8a, channel);
		goto drop_set_state;
	}

	buf_info = (u8 *)task[3];
	timeout = *(u32 *)(device + 4) == 1 ? 2000 : 120;
	if (*(u32 *)(config + *(u32 *)(device + 4) * 0xa4 + 0xa4))
		*(ktime_t *)(state + 0x900) = ktime_get_boottime();

	result = MHAL_VENC_CheckInstanceStatus(state + 8, &status);
	if (result) {
		if (DEBUG(0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn[%u] MHAL_VENC_CheckInstanceStatus s32Ret[%d] err\n\033[0m",
						 func, 0xce4, channel, result);
		goto drop_set_state;
	}

	switch (status) {
	case 2:
		if (*(u32 *)(state + 0x88c) != 4) {
			*(u32 *)(state + 0x88c) = 3;
			up(sem);
			return 1;
		}
		if (DEBUG(2))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: chn[%u] drop frame\n\033[0m",
						 func, 0xca5, channel);
		goto drop;
	case 1:
		if (MillsecAfterTaskEnqueued < timeout || *(u32 *)(buf_info + 0x34) != 2) {
			if (DEBUG(2))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: chn[%u] wait process done MillsecAfterTaskEnqueued[%u]\n\033[0m",
							 func, 0xcbf, channel, MillsecAfterTaskEnqueued);
			goto pending;
		}
		if (DEBUG(1))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: chn[%u] process exceed timeout MillsecAfterTaskEnqueued[%u]\n\033[0m",
						 func, 0xcb3, channel, MillsecAfterTaskEnqueued);
		break;
	case 3:
		if (DEBUG(1))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: chn[%u] process exceed timeout MillsecAfterTaskEnqueued\n\033[0m",
						 func, 0xcc6, channel, MillsecAfterTaskEnqueued);
		break;
	case 0:
		if (*(u32 *)(state + 0x88c) == 4) {
			if (DEBUG(2))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: chn[%u] drop frame\n\033[0m",
							 func, 0xcce, channel);
			goto drop;
		}
		if (DEBUG(2))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: chn[%u] check input task status is idle\n\033[0m",
						 func, 0xcd4, channel);
		goto pending;
	default:
		if (DEBUG(0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn[%u] MHAL_VENC_CheckInstanceStatus eInstanceStatus[%u] err\n\033[0m",
						 func, 0xcdb, channel, status);
		goto drop_set_state;
	}

	/* Timed out. Without recovery enabled, keep waiting. */
	if (!*(u32 *)(config + *(u32 *)(device + 4) * 0xa4 + 0xa0)) {
		if (DEBUG(1))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: chn[%u] wait process done MillsecAfterTaskEnqueued[%u]\n\033[0m",
						 func, 0xcec, channel, MillsecAfterTaskEnqueued);
		goto pending;
	}
	*(u32 *)(state + 0x88c) = 5;

	if (*(u32 *)(config + *(u32 *)(device + 4) * 0xa4 + 0x1c)) {
		char command[128] = { 0 };
		char *argv[] = { "/bin/sh", "-c", command, NULL };
		char *envp[] = {
			"HOME=/",
			"PATH=/sbin:/usr/sbin:/bin:/usr/bin",
			"LD_LIBRARY_PATH=/lib",
			NULL
		};
		const char *path = (const char *)(config + *(u32 *)(device + 4) * 0xa4 + 0x20);
		int ret;

		memcpy(command, path, strlen(path) + 1);
		ret = call_usermodehelper("/bin/sh", argv, envp, UMH_WAIT_PROC);
		printk(KERN_DEBUG "[%s][%d] chn[%u] dump mhal venc status s32Ret[%d]\n",
		       func, 0xcff, channel, ret);
	}
	goto drop;

pending:
	mod_timer((struct timer_list *)(device + 0x2e8), jiffies + 55);
	up(sem);
	return 0;

drop_set_state:
	*(u32 *)(state + 0x88c) = 4;
drop:
	result = mi_sys_RingPool_CancelUnFinishedTailRecord(*(int **)(state + 0xc0), 0, 0);
	if (result) {
		if (DEBUG(0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn[%u] mi_sys_RingPool_CannelUnFinishedTailRecord ret=%d\n\033[0m",
						 func, 0xd07, channel, result);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xd08, "1");
		BUG();
	}
	up(sem);
	return 3;
#undef DEBUG
}

u32 MHAL_VENC_EncodeCancel(void *channel)
{
	const char *const func = "MHAL_VENC_EncodeCancel";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *ch = channel;
	u8 *device;
	u32 type;
	u32 *ops;
	u32 (*cancel)(void *);

	if (!ch || !(device = *(u8 **)(ch + 0x24))) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Null Pointer.\n\033[0m", func, 0x1726);
		return 0xa0022006;
	}
	type = *(u32 *)(ch + 0x120);
	if (type > 2) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m", func, 0x172c);
		return 0xa0022003;
	}
	ops = *(u32 **)(device + 0xdc + type * 4);
	if (!ops) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Null Pointer.\n\033[0m", func, 0x1731);
		return 0xa0022006;
	}
	cancel = (u32 (*)(void *))ops[10];
	return cancel ? cancel(*(void **)(ch + 0x1bc)) : 0xa002201f;
}

u32 MHAL_VENC_EncodeOneFrame(void *channel, void *frame)
{
 const char *const func = "MHAL_VENC_EncodeOneFrame";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *ch = channel, *device;
 u32 type, *ops, result;
 u32 (*encode)(void *, void *);
 if (!ch || !(device = *(u8 **)(ch + 0x24)) || !frame) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Null Pointer.\n\033[0m", func, 0x1746);
  return 0xa0022006;
 }
 type = *(u32 *)(ch + 0x120);
 if (type > 2) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m", func, 0x174d);
  return 0xa0022003;
 }
 ops = *(u32 **)(device + 0xdc + type * 4);
 if (!ops) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Null Pointer.\n\033[0m", func, 0x1753);
  return 0xa0022006;
 }
 encode = (u32 (*)(void *, void *))ops[8];
 if (!encode) return 0xa002201f;
 result = encode(*(void **)(ch + 0x1bc), frame);
 if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Returns :%d\n\033[0m", func, 0x175d, result);
 return result;
}

u32 MHAL_VENC_EncodeAddOutBuff(void *device, u32 type, void *buffer)
{
	const char *const func = "MHAL_VENC_EncodeAddOutBuff";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u32 *ops;
	u32 (*add_buffer)(void *, void *);

	if (!device || !buffer) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Null Pointer.\n\033[0m", func, 0x176b);
		return 0xa0022006;
	}
	if (type > 2) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m", func, 0x1770);
		return 0xa0022003;
	}
	ops = *(u32 **)((u8 *)device + 0xdc + type * 4);
	if (!ops) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Uninitialized drivers.\n\033[0m", func, 0x1775);
		return 0xa0022006;
	}
	add_buffer = (u32 (*)(void *, void *))ops[11];
	return add_buffer ? add_buffer(*(void **)((u8 *)device + 0xb4 + type * 4), buffer) : 0xa002201f;
}

u32 MHAL_VENC_WaitCmdQ(void *device, void *arg2)
{
	const char *const func = "MHAL_VENC_WaitCmdQ";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *ops;
	u32 type;
	u32 line;

	if (!device || !(ops = *(u8 **)((u8 *)device + 0x24)) || !arg2) {
		line = 0x178a;
	} else {
		type = *(u32 *)((u8 *)device + 0x120);
		if (type > 2) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m", func, 0x1791);
			return 0xa0022003;
		}
		if (*(u32 *)(ops + 0xdc + type * 4))
			return 0xa002201f;
		line = 0x1797;
	}
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Null Pointer.\n\033[0m", func, line);
	return 0xa0022006;
}

u32 _MI_VENC_BarrierInputTask(void *arg, int channel)
{
 const char *const func = "_MI_VENC_BarrierInputTask";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state, *context;
 struct semaphore *sem;
 if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", func, 0xc4f);
 if (channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 context = *(u8 **)(state + 0x2c);
 if (state[9] != 1) {
  if (MI_DEVICE_GetDebugLevel() > 2 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: chn[%u] Stopped\n\033[0m", func, 0xc5a, channel);
  up(sem); return 0x13;
 }
 if (*(u32 *)(context + 0xb0) != 1) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn[%u] venc state[%u] is wrong, please check\n\033[0m", func, 0xc62, channel, *(u32 *)(context + 0xb0));
  up(sem); return 0x1f;
 }
 MHAL_VENC_WaitCmdQ(state + 8, arg);
 *(u32 *)(state + 0x88c) = 2;
 *(u32 *)(context + 0xb0) = (*(u32 *)(context + 0xb0) & ~1U) | 2;
 up(sem);
 if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", func, 0xc70);
 return 0;
}

u32 MHAL_VENC_IsrProc(void *device, u32 type)
{
 const char *const func = "MHAL_VENC_IsrProc";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *dev = device;
 u32 *ops, result;
 u32 (*callback)(void *);
 if (type > 2) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m", func, 0x17b1);
  return 0xa0022003;
 }
 if (!dev || !(ops = *(u32 **)(dev + 0xdc + type * 4))) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Null Pointer.\n\033[0m", func, 0x17b7);
  return 0xa0022006;
 }
 callback = (u32 (*)(void *))ops[3];
 if (!callback) result = 0xa002201f;
 else {
  result = callback(*(void **)(dev + 0xb4 + type * 4));
  if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Returns :%d\n\033[0m", func, 0x17c0, result);
 }
 if (!mi_venc_RecSwEnd(dev + 0x160, 0, 0))
  mi_venc_RecSwStart(dev + 0x160, 0);
 return result;
}

/*
 * Encoder interrupt handler. cookie points at the codec type word that
 * _MI_VENC_CreateDevice stored at device + 0xc + type * 4.
 *
 * Layout used here. Device (g_bss_0458 + 0x9088, 0x300 bytes each): +8 mi_sys
 * device handle, +0x2d0 irq count, +0x2d4 frame done count, +0x2d8 buffer full
 * count, +0x2dc ring full count, +0x2e0 other status count, +0x2e4
 * u32ChnIdInJpegImi, +0x2e8 timer. Channel state (g_bss_0458, 0x908 bytes each,
 * the channel resource starts at +8): +0x2c device, +0xc0 ring pool, +0xc8
 * stNextFreeSpace (a ring pool content record: +0x18 u64, +0x20 u64 PA, +0x2c
 * u32Length), +0xfc bytes produced so far, +0x1b4 pool size, +0x6f0 sequence
 * number, +0x890 u64 matched against the engine status.
 *
 * Status 1 is "output buffer full": the channel that owns the buffer is looked
 * up, its filled record is appended to the ring pool and the next free space is
 * given to the engine. Status 0 is frame done, 3 is ignored, 4 is ring full.
 *
 * Vendor behaviour kept:
 * - a NULL device is only logged and is then used anyway (it cannot happen, the
 *   pointer is an offset into .bss);
 * - when EnsureTailSpaceInISR fails, the frame is marked to be dropped (4 at
 *   +0x88c) but the engine is still given the record left at +0xc8;
 * - mod_timer() gets an absolute expiry of 0, not jiffies, so it fires at once.
 *
 * Vendor bugs, fixed:
 * - only 0xa002201f from GetEngStatus is handled. After any other error the
 *   uninitialised status was used. It now counts as an unknown status;
 * - the range check on u32ChnIdInJpegImi is signed, so the initial value -1
 *   passed it and the code then wrote to the memory before the channel array.
 *
 * Uncertain: the meaning of the values at +0x88c and +0x8a0 beyond "4 means
 * drop the frame", and of the +0x890 word (it identifies the frame or buffer in
 * the engine status). The status buffer is typed as four u64 from the stack
 * frame: only +0 (u32) and +8 (u64) are read here, the HAL callback fills it.
 * mi_sys_NotifyWakeupISREvent gets two arguments in the binary; the last two
 * are only there to match the declaration the module already uses.
 */
irqreturn_t VENC_IP_ISR(int irq, void *cookie)
{
	const char *const func = "VENC_IP_ISR";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	int codec_type = *(int *)cookie;
	u32 dev_id;
	u64 out_buf[2];
	u64 status[4];
	u8 *device;
	u8 *state;
	int found = -1;
	int chn;
	int ret;

	_MI_VENC_GetDevIdByCodecType(codec_type, &dev_id);
	device = ((u8 *)((char *)mi_venc_bss + 0x458)) + 0x9088 + dev_id * 0x300;

	if (device && *(u32 *)(device + 0xc + codec_type * 4) > 2) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid eMiDevType %d\n\033[0m",
						 func, 0xa0b,
						 *(u32 *)(device + 0xc + codec_type * 4));
		return IRQ_HANDLED;
	}
	if (!device) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Null input pointer.\n\033[0m",
						 func, 0xa11);
	}

	++*(u32 *)(device + 0x2d0);
	memset(status, 0xff, sizeof(status));
	if (MHAL_VENC_GetEngStatus(device, codec_type, status) == 0xa002201f) {
		MHAL_VENC_IsrProc(device, codec_type);
		goto out;
	}

	switch (*(u32 *)status) {
	case 0:
		if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: eDevType[%u] frame done\n\033[0m",
						 func, 0xa1b, codec_type);
		++*(u32 *)(device + 0x2d4);
		break;

	case 1:
		for (chn = 0; chn != 16; chn++) {
			state = ((u8 *)((char *)mi_venc_bss + 0x458)) + chn * 0x908;
			if (*(u8 **)(state + 0x2c) != device ||
			    *(u64 *)(state + 0x890) != status[1])
				continue;
			if (found != -1) {
				if (MI_DEVICE_GetDebugLevel() ||
				    MI_DEVICE_IsDebugFuncMatch(func) ||
				    MI_DEVICE_IsDebugFileMatch(file))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: eDevType[%u] found twice channel[%u/%u] occurred ISR, must be wrong\n\033[0m",
								 func, 0xa2e, codec_type, found, chn);
				printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xa2f, "1");
				BUG();
			}
			if (MI_DEVICE_GetDebugLevel() > 2 ||
			    MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: eDevType[%u] chn[%u] buffer full occurred\n\033[0m",
							 func, 0xa32, codec_type, chn);
			found = chn;
		}
		if (found == -1) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xa35,
			       "u32FoundChnId == -1");
			BUG();
		}

		++*(u32 *)(device + 0x2d8);
		state = ((u8 *)((char *)mi_venc_bss + 0x458)) + found * 0x908;

		if (*(u32 *)(state + 0x8a0) == 4) {
			MHAL_VENC_EncodeCancel(state + 8);
			*(u32 *)(state + 0x88c) = 4;
			if (MI_DEVICE_GetDebugLevel() > 2 ||
			    MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: eDevType[%u] chn[%u] drop frame due to output buffer full\n\033[0m",
							 func, 0xa7f, codec_type, found);
			break;
		}

		*(u32 *)(state + 0xfc) += *(u32 *)(state + 0xf4);
		if (*(u32 *)(state + 0x88c) != 4) {
			*(u64 *)(state + 0xe0) = 0;
			if (!*(u32 *)(state + 0xf4)) {
				printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xa40,
				       "pstChnRes->stNextFreeSpace.u32Length == 0");
				BUG();
			}
			ret = mi_sys_RingPool_AppendTailContentTailRecord(*(void **)(state + 0xc0),
									  1, 0, state + 0xc8);
			if (ret) {
				if (MI_DEVICE_GetDebugLevel() ||
				    MI_DEVICE_IsDebugFuncMatch(func) ||
				    MI_DEVICE_IsDebugFileMatch(file))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: eDevType[%u] chn[%u] mi_sys_RingPool_AppendTailContentTailRecord ret=%d\n\033[0m",
								 func, 0xa45, codec_type, found, ret);
				printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xa46, "1");
				BUG();
			}
			printk(KERN_DEBUG "chn[%u]seq[%u]buffer[0x%x] full\n", found,
			       *(u32 *)(state + 0x6f0), *(u32 *)(state + 0xf4));

			if (mi_sys_RingPool_EnsureTailSpaceInISR(*(int **)(state + 0xc0),
								 state + 0xc8, 0)) {
				*(u32 *)(state + 0x88c) = 4;
				if (MI_DEVICE_GetDebugLevel() > 1 ||
				    MI_DEVICE_IsDebugFuncMatch(func) ||
				    MI_DEVICE_IsDebugFileMatch(file))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: chn[%u]seq[%u]drop frame because no buff\n\033[0m",
								 func, 0xa50, found,
								 *(u32 *)(state + 0x6f0));
			} else {
				if (*(u32 *)(state + 0xf4) >
				    ALIGN(*(u32 *)(state + 0x1b4), 0x1000)) {
					if (MI_DEVICE_GetDebugLevel() > 1 ||
					    MI_DEVICE_IsDebugFuncMatch(func) ||
					    MI_DEVICE_IsDebugFileMatch(file))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: length[%u] too large. pool size[%u]\n\033[0m",
									 func, 0xa70,
									 *(u32 *)(state + 0xf4),
									 *(u32 *)(state + 0x1b4));
				}
				MI_COMMON_Print(KERN_DEBUG "chn[%u]seq[%u]add buffer[0x%x]\n", found,
						*(u32 *)(state + 0x6f0), *(u32 *)(state + 0xf4));
			}
		}

		memset(out_buf, 0, sizeof(out_buf));
		*(u32 *)&out_buf[1] = *(u32 *)(state + 0xf4);
		out_buf[0] = *(u64 *)(state + 0xe8);
		MHAL_VENC_EncodeAddOutBuff(device, codec_type, out_buf);
		break;

	case 3:
		break;

	case 4:
		if (MI_DEVICE_GetDebugLevel() > 2 || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: eDevType[%u] status[%u] ring full!\n\033[0m",
						 func, 0xa87, codec_type, *(u32 *)status);
		++*(u32 *)(device + 0x2dc);
		if (codec_type != 2)
			break;

		chn = *(int *)(device + 0x2e4);
		if (chn < 0)
			break;
		if (chn >= 16) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xa8b,
			       "!_IS_VALID_VENC_CHANNEL(pstDevRes->u32ChnIdInJpegImi)");
			BUG();
		}
		state = ((u8 *)((char *)mi_venc_bss + 0x458)) + chn * 0x908;
		MHAL_VENC_EncodeCancel(state + 8);
		*(u32 *)(state + 0x88c) = 4;
		if (MI_DEVICE_GetDebugLevel() > 2 || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: eDevType[%u] chn[%u] drop frame due to jpeg imi overflow\n\033[0m",
						 func, 0xa8f, codec_type, *(u32 *)(state + 0xc));
		break;

	default:
		if (MI_DEVICE_GetDebugLevel() > 2 || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: eDevType[%u] status[%u]!\n\033[0m",
						 func, 0xa94, codec_type, *(u32 *)status);
		++*(u32 *)(device + 0x2e0);
		break;
	}

out:
	mod_timer((struct timer_list *)(device + 0x2e8), 0);
	mi_sys_NotifyWakeupISREvent(*(int **)(device + 8), 0, 0, 0);
	return IRQ_HANDLED;
}

int MHAL_VENC_EncDone(u8 *channel, u8 *info)
{
 const char *const func = "MHAL_VENC_EncDone";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *dev, *ops;
 int (*callback)(u32, u8 *);
 int result;
 u32 line;
 if (!channel || !*(u8 **)(channel + 0x24) || !info) {
  line = 0x17d5;
  goto null_pointer;
 }
 dev = *(u8 **)(channel + 0x24);
 if (*(u32 *)(channel + 0x120) > 2) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m", func, 0x17dc);
  return 0xa0022003;
 }
 ops = *(u8 **)(dev + 0xdc + *(u32 *)(channel + 0x120) * 4);
 if (!ops) {
  line = 0x17e2;
  goto null_pointer;
 }
 callback = *(int (**)(u32, u8 *))(ops + 0x24);
 if (!callback)
  result = 0xa002201f;
 else {
  result = callback(*(u32 *)(channel + 0x1bc), info);
  if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Returns :%d\n\033[0m", func, 0x17ec, result);
 }
 mi_venc_RecSwEnd(*(u8 **)(channel + 0x24) + 0x160, 1, 0);
 mi_venc_RecSwStart(channel + 0x718, 0);
 mi_venc_RecSwEnd(channel + 0x718, 0, *(u32 *)(info + 0x18));
 mi_venc_RecSwStart(channel + 0x7c8, 0);
 mi_venc_RecSwEnd(channel + 0x7c8, 0, *(u32 *)(info + 0x18));
 return result;
null_pointer:
 if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Null Pointer.\n\033[0m", func, line);
 return 0xa0022006;
}

/*
 * Collects the encode result of the input task of channel task[0]. Returns
 *   1  finished, the stream record has been handed on (task[3] is the input
 *      buffer info)
 *   2  the frame has to be encoded again
 *   3  dropped, the unfinished ring pool record is cancelled
 * Every other exit is a BUG().
 *
 * _MI_VENC_DoSuperFrame and _MI_VENC_DoFrameLost are inlined in the binary;
 * their names and line numbers come from the log calls. The offsets below are
 * from the channel state, g_bss_0458 + channel * 0x908:
 *   +0x5f8..0x604  super frame config: mode (2 = encode again), I and P limits
 *                  in bits, log level
 *   +0x608..0x614  frame lost config: log level (0 = off), bit rate limit, a
 *                  word that is not used here, frames to skip the check for
 *   +0x618..0x6ba  frame lost state: I and P limits, P frame count, GOP bytes,
 *                  last I size, last GOP bytes, re-encode count, window of
 *                  frame sizes at +0x634, its sum, index and the skip counter
 *   +0x704         source line of the last drop
 * result[2] bit 0 marks an I frame and result[6] is u32OutputBufUsed.
 *
 * Uncertain:
 * - Those field names. They follow from the log strings and the arithmetic.
 *   Of the words that gate the super frame check, +0x6e0 is the RC priority
 *   and +0x710 u32BitRate in other functions; +0x6c4 is taken as the target
 *   bit rate.
 * - The callback at arg1 + 0x34. Only its first argument is known, and its
 *   return value is not used.
 * - The bit at device + 0xb0 (2) and the values 4 and 5 of +0x88c; the latter
 *   are set by _MI_VENC_CheckInputTaskStatus.
 * - The third argument of mi_sys_RingPool_CancelUnFinishedTailRecord(). The
 *   binary sets only two and the callee does not read it, so 0 is passed.
 *
 * Vendor behaviour kept: the channel check is signed (mi_sys only passes 0 to
 * 15), "Big frame found" prints +0xfc and not the frame size, and the
 * window index is not checked against the 32 entries that fit before +0x6b4.
 */
u32 _MI_VENC_DequeueInputTask(void *arg1, u32 *task)
{
	const char *const func = "_MI_VENC_DequeueInputTask";
	const char *const super_func = "_MI_VENC_DoSuperFrame";
	const char *const lost_func = "_MI_VENC_DoFrameLost";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	struct semaphore *sem;
	u8 *state, *device;
	int channel, ret;
	u32 result[20];
	u32 cfg[5];
	u32 err, limit, max_size, byte_rate, offset;
	u8 reencode, lost_level;
	bool jpeg, super;

#define DEQUEUE_DEBUG_NAME(level, name) \
	(MI_DEVICE_GetDebugLevel() > (level) || MI_DEVICE_IsDebugFuncMatch(name) || \
	 MI_DEVICE_IsDebugFileMatch(file))
#define DEQUEUE_DEBUG(level) DEQUEUE_DEBUG_NAME(level, func)

	if (DEQUEUE_DEBUG(3))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", func, 0xd23);

	if (!task) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xd24, "!pstInputTask");
		BUG();
	}
	channel = task[0];
	if (channel > 15) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xd28, "1");
		BUG();
	}

	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	device = *(u8 **)(state + 0x2c);

	if (state[9] != 1) {
		if (DEQUEUE_DEBUG(1))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: chn[%u] Stopped\n\033[0m",
						 func, 0xd2f, channel);
		*(u32 *)(state + 0x704) = 0xd30;
		goto drop;
	}

	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x290)) + *(u32 *)(device + 4) * 0xa4 + 0xa4))
		*(ktime_t *)(state + 0x908) = ktime_get_boottime();

	if (!(*(u32 *)(device + 0xb0) & 2)) {
		if (DEQUEUE_DEBUG(0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn[%u] venc state[%u]\n\033[0m",
						 func, 0xd39, channel, *(u32 *)(device + 0xb0));
		*(u32 *)(state + 0x704) = 0xd3a;
		goto drop;
	}

	if (*(u32 *)(state + 0x888) == *(u32 *)(state + 0x6f0)) {
		if (DEQUEUE_DEBUG(0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: in deque task twice\n\033[0m",
						 func, 0xd40);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xd41, "1");
		BUG();
	}

	if (*(u32 *)(state + 0x88c) == 5) {
		if (DEQUEUE_DEBUG(1))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: chn[%u] InFrameCnt:%u DoneCnt:%u IsrCnt:frmDone%u bufFull%u ringFull%u other%u total%u\n\033[0m",
						 func, 0xd47, channel,
						 *(u32 *)(state + 0x6f0), *(u32 *)(state + 0x888),
						 *(u32 *)(device + 0x2d4), *(u32 *)(device + 0x2d8),
						 *(u32 *)(device + 0x2dc), *(u32 *)(device + 0x2e0),
						 *(u32 *)(device + 0x2d0));
		MHAL_VENC_EncodeCancel(state + 8);
		if (*(u32 *)(device + 4) == 1) {
			++*(u32 *)(state + 0x888);
			*(u32 *)(state + 0x704) = 0xd52;
			if (DEQUEUE_DEBUG(1))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: chn[%u] dropped\n\033[0m",
							 func, 0xd53, channel);
			goto drop;
		}
		(*(void (**)(void *))((u8 *)arg1 + 0x34))(arg1);
	}

	memset(result, 0, sizeof(result));
	ret = MHAL_VENC_EncDone(state + 8, (u8 *)result);
	++*(u32 *)(state + 0x888);
	if (*(u32 *)(state + 0xf4) != *(u32 *)(state + 0xf8) && !*(u32 *)(state + 0xfc) &&
	    DEQUEUE_DEBUG(1))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: ring size has changed, u32Length:%d, u32SpaceLength:%d\n\033[0m",
					 func, 0xd63, *(u32 *)(state + 0xf4), *(u32 *)(state + 0xf8));

	if (ret || *(u32 *)(state + 0x88c) - 4 <= 1) {
		printk(KERN_DEBUG "[%s][%d] chn[%u] eBufState[%u] s32Ret[%d], drop frame here\n",
		       func, 0xd6a, channel, *(u32 *)(state + 0x88c), ret);
		if (*(u32 *)(device + 4) != 1) {
			state[0x110] = 1;
			/* The I frame limit in bytes, at most the pool less a tenth of a frame. */
			limit = *(u32 *)(state + 0x5fc) >> 3;
			if (!limit)
				limit = *(u32 *)(state + 0x1b4) -
					*(u32 *)(state + 0x1b4) / *(u32 *)(state + 0x108) / 10;
			max_size = *(u32 *)(state + 0x1b4) -
				   *(u32 *)(state + 0x1b4) / *(u32 *)(state + 0x108) / 10;
			if (limit >= max_size)
				limit = max_size;
			if (result[6] > limit) {
				int qp = *(int *)(state + 0x8f4) + 6;

				if (qp >= 16)
					qp = 16;
				*(int *)(state + 0x8f4) = qp;
				if (DEQUEUE_DEBUG(0))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Big frame found %d(es pool size%d), recompress I with qp data%d\n\033[0m",
								 func, 0xd7c, *(u32 *)(state + 0xfc),
								 *(u32 *)(state + 0x1b4),
								 *(int *)(state + 0x8f4));
				memset(cfg, 0, sizeof(cfg));
				cfg[0] = sizeof(cfg);
				cfg[1] = 1;
				*(u8 *)&cfg[2] = *(int *)(state + 0x8f4);
				MHAL_VENC_SetParam(state + 8, 0x8003000c, cfg);
			}
		}
		*(u32 *)(state + 0x704) = 0xd83;
		if (DEQUEUE_DEBUG(1))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: chn[%u] dropped\n\033[0m",
						 func, 0xd84, channel);
		goto drop;
	}

	if (result[6] - *(u32 *)(state + 0xfc) > *(u32 *)(state + 0xf4)) {
		if (DEQUEUE_DEBUG(1))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: ring buff overflowed, u32OutputBufUsed:%u, u32HasEncodeSize:%d, u32Buffsize:%d\n\033[0m",
						 func, 0xd8b, result[6], *(u32 *)(state + 0xfc),
						 *(u32 *)(state + 0xf4));
		state[0x110] = 1;
		*(u32 *)(state + 0x704) = 0xd8d;
		goto drop;
	}

	if (state[0x113] == 1) {
		state[0x113] = 0;
		*(u32 *)(state + 0x704) = 0xd95;
		if (DEQUEUE_DEBUG(1))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: chn[%u] dropped by request IDR\n\033[0m",
						 func, 0xd96, channel);
		goto drop;
	}

	reencode = 0;
	super = false;
	jpeg = *(u32 *)(state + 0x12c) == 4;

	/* _MI_VENC_DoSuperFrame */
	if (*(u32 *)(state + 0x5f8) &&
	    (*(u32 *)(state + 0x6e0) != 1 ||
	     *(u32 *)(state + 0x710) * 1000 >= *(u32 *)(state + 0x6c4))) {
		if (jpeg || (result[2] & 1)) {
			if (*(u32 *)(state + 0x604) == 3)
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m`%s[%d]: CH%2d I_bit:%d\n\033[0m",
							 super_func, 0x93f, *(u32 *)(state + 0xc),
							 result[6] << 3);
			if (result[6] << 3 >= *(u32 *)(state + 0x5fc)) {
				super = true;
				if (*(u32 *)(state + 0x604) - 2 <= 1 && DEQUEUE_DEBUG_NAME(1, super_func))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Super I Frame: CH%02d bits:%d, thr:%d, times:%d\n\033[0m",
								 super_func, 0x944,
								 *(u32 *)(state + 0xc),
								 result[6] << 3,
								 *(u32 *)(state + 0x5fc),
								 state[0x630]);
			}
		} else {
			if (*(u32 *)(state + 0x604) == 3)
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m`%s[%d]: CH%2d P_bit:%d\n\033[0m",
							 super_func, 0x94b, *(u32 *)(state + 0xc),
							 result[6] << 3);
			if (result[6] << 3 >= *(u32 *)(state + 0x600)) {
				super = true;
				if (*(u32 *)(state + 0x604) - 2 <= 1 && DEQUEUE_DEBUG_NAME(1, super_func))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Super P Frame: CH%02d bits:%d, thr:%d, times:%d\n\033[0m",
								 super_func, 0x950,
								 *(u32 *)(state + 0xc),
								 result[6] << 3,
								 *(u32 *)(state + 0x600),
								 state[0x630]);
			}
		}
		if (super && *(u32 *)(state + 0x5f8) == 2)
			reencode = 1;
	}

	/* _MI_VENC_DoFrameLost */
	if (state[0x608] == 3) {
		if (result[2] & 1)
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m`%s[%d]: CH%2d I:%d\n\033[0m",
						 lost_func, 0x8ae, *(u32 *)(state + 0xc), result[6]);
		else
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m`%s[%d]: CH%2d P:%d\n\033[0m",
						 lost_func, 0x8b2, *(u32 *)(state + 0xc), result[6]);
	}
	lost_level = state[0x608];
	if (lost_level && !jpeg) {
		u32 *window = (u32 *)(state + 0x634);

		if (*(s16 *)(state + 0x6ba) >= 0) {
			--*(u16 *)(state + 0x6ba);
			if (lost_level == 3)
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m`%s[%d]: --\n\033[0m",
							 lost_func, 0x8d9);
		} else if (!(result[2] & 1) &&
			   (*(u32 *)(state + 0x6b4) + result[6] -
			    window[*(u16 *)(state + 0x6b8)]) / (u32)(*(int *)(char *)((char *)&mi_venc_data + 0x17c)) >
			   *(u32 *)(state + 0x61c)) {
			*(u16 *)(state + 0x6ba) = *(u32 *)(state + 0x614) - 1;
			if (lost_level - 2U <= 1 && DEQUEUE_DEBUG_NAME(1, lost_func))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: CH%2d Frame Lost\n\033[0m",
							 lost_func, 0x8d1, *(u32 *)(state + 0xc));
			goto abort_frame;
		}

		if (result[2] & 1) {
			u32 gop_bytes, last_bytes, count;
			int i, win;

			if (*(u32 *)(state + 0x624))
				*(u32 *)(state + 0x62c) = *(u32 *)(state + 0x624) +
							  *(u32 *)(state + 0x628);
			if (*(u32 *)(state + 0x62c))
				byte_rate = *(u32 *)(state + 0x62c) /
					    (*(u32 *)(state + 0x620) + 1) *
					    *(u32 *)(state + 0x6c8) / *(u32 *)(state + 0x6cc);
			else if (*(u32 *)(state + 0x6c4))
				byte_rate = *(u32 *)(state + 0x6c4) >> 3;
			else
				byte_rate = *(u32 *)(state + 0x60c) >> 4;
			if (!byte_rate) {
				if (DEQUEUE_DEBUG_NAME(0, lost_func))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: 0 byte rate\n\033[0m",
								 lost_func, 0x8f7);
				byte_rate = 1;
			}

			/* The 64-bit divisions are __aeabi_uldivmod calls in the binary. */
			*(u32 *)(state + 0x618) = (u64)(*(u32 *)(state + 0x60c) >> 3) *
						  result[6] / byte_rate;
			if (state[0x608] == 3) {
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m`%s[%d]: u32ByteRate:%d (bps:%d)\n\033[0m",
							 lost_func, 0x8fe, byte_rate, byte_rate << 3);
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m`%s[%d]: New I.thr:%d  (%d/%d)\n\033[0m",
							 lost_func, 0x900, *(u32 *)(state + 0x618),
							 byte_rate << 3, *(u32 *)(state + 0x60c));
			}

			last_bytes = *(u32 *)(state + 0x62c);
			count = *(u32 *)(state + 0x620);
			if (last_bytes && count) {
				gop_bytes = *(u32 *)(state + 0x624);
				*(u32 *)(state + 0x61c) = (u64)gop_bytes * 12 *
							  (*(u32 *)(state + 0x60c) >> 3) /
							  10 / byte_rate / count;
				if (state[0x608] == 3) {
					MI_SYS_LOG_IMPL_PrintLog("\033[1;32m`%s[%d]: GopBytes:%d Last:%d cnt:%d\n\033[0m",
								 lost_func, 0x909, gop_bytes,
								 last_bytes, count);
					MI_SYS_LOG_IMPL_PrintLog("\033[1;32m`%s[%d]: New P.thr:%d\n\033[0m",
								 lost_func, 0x90a,
								 *(u32 *)(state + 0x61c));
				}
			}

			*(u32 *)(state + 0x628) = result[6];
			*(u32 *)(state + 0x620) = 0;
			*(u32 *)(state + 0x624) = 0;
			win = (*(int *)(char *)((char *)&mi_venc_data + 0x17c));
			*(u32 *)(state + 0x6b4) = 0;
			for (i = 0; i != win; i++) {
				window[i] = *(u32 *)(state + 0x61c);
				*(u32 *)(state + 0x6b4) += *(u32 *)(state + 0x61c);
			}
			*(u16 *)(state + 0x6b8) = 0;
		} else {
			u16 index = *(u16 *)(state + 0x6b8);
			u32 oldest = window[index];

			*(u16 *)(state + 0x6b8) = index + 1;
			window[index] = result[6];
			*(u32 *)(state + 0x6b4) = *(u32 *)(state + 0x6b4) + result[6] - oldest;
			if (!(*(int *)(char *)((char *)&mi_venc_data + 0x17c))) {
				if (DEQUEUE_DEBUG_NAME(0, lost_func))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: frm_lost_win must > 0\n\033[0m",
								 lost_func, 0x920);
				(*(int *)(char *)((char *)&mi_venc_data + 0x17c)) = 1;
			}
			if (*(u16 *)(state + 0x6b8) >= (*(int *)(char *)((char *)&mi_venc_data + 0x17c)))
				*(u16 *)(state + 0x6b8) = 0;
			*(u32 *)(state + 0x624) += result[6];
			++*(u32 *)(state + 0x620);
		}
	}

	if (!super) {
		state[0x630] = reencode ? (*(u32 *)(char *)((char *)&mi_venc_data + 0x18c)) : (*(u32 *)(char *)((char *)&mi_venc_data + 0x180));

		/* Module parameter use_anti_tamper. */
		if ((*(bool *)((char *)mi_venc_bss + 0xb4d0)) && !*(u32 *)(state + 0xfc)) {
			if (!*(u8 **)(state + 0x11c))
				*(u8 **)(state + 0x11c) = kmalloc(0x2c, GFP_KERNEL);
			if (*(u8 **)(state + 0x11c)) {
				offset = MI_VENC_VAT_GetCFDOffset(*(u8 **)(state + 0xf0), result[6]);
				MI_VENC_VAT_GetAntiTamperBytes(*(u64 *)(state + 0xe8) + offset,
							       result[6] - offset,
							       *(u8 **)(state + 0x11c));
				*(u32 *)(state + 0x120) = 0x2c;
			}
		}

		_MI_VENC_ProcessTaskDone(channel, (u32 *)task[3], (u8 *)result);
		++*(u32 *)(state + 0x6fc);
		*(u64 *)(state + 0x890) = 0;
		if (*(u32 *)(state + 0x888) != *(u32 *)(state + 0x6f0)) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xde3,
			       "pstChnRes->u32DoneCnt != pstChnRes->u32InFrameCnt");
			BUG();
		}
		*(u32 *)(state + 0x88c) = 0;
		*(u32 *)(device + 0xb0) &= ~2;
		up(sem);
		if (DEQUEUE_DEBUG(3))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", func, 0xdea);
		*(int *)(state + 0x8f4) = max(*(int *)(state + 0x8f4) - 4, 0);
		return 1;
	}

abort_frame:
	if ((*(u32 *)(char *)((char *)&mi_venc_data + 0x178))) {
		memset(cfg, 0, sizeof(cfg));
		cfg[0] = sizeof(cfg);
		cfg[1] = 1;
		*(s8 *)&cfg[2] = ((*(u32 *)(char *)((char *)&mi_venc_data + 0x180)) + 1 - state[0x630]) * (*(u32 *)(char *)((char *)&mi_venc_data + 0x184));
		err = MHAL_VENC_SetParam(state + 8, 0x8003000c, cfg);
		if (err && DEQUEUE_DEBUG(0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to set frame cfg at CH%2d err:%X\n\033[0m",
						 func, 0xdb1, *(u32 *)(state + 0xc), err);
		state[0x110] = 1;
		if (state[0x630])
			state[0x630]--;
		if (DEQUEUE_DEBUG(1))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: chn[%u] drop super frame, Qpoffset[%u]\n\033[0m",
						 func, 0xdb6, channel, *(s8 *)&cfg[2]);
	} else {
		_MI_VENC_AbortFrame(state + 8, result, jpeg, &reencode);
		if (reencode == 1) {
			++*(u32 *)(state + 0x708);
			*(u32 *)(device + 0xb0) = 0;
			*(u32 *)(state + 0x88c) = 0;
			*(u64 *)(state + 0x890) = 0;
			up(sem);
			if (DEQUEUE_DEBUG(3))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", func, 0xe10);
			return 2;
		}
	}

drop:
	err = mi_sys_RingPool_CancelUnFinishedTailRecord(*(int **)(state + 0xc0), 0, 0);
	if (err) {
		if (DEQUEUE_DEBUG(0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn[%u] mi_sys_RingPool_CannelUnFinishedTailRecord ret=%d\n\033[0m",
						 func, 0xdf2, channel, err);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xdf3, "1");
		BUG();
	}

	if (*(u32 *)(state + 0x888) < *(u32 *)(state + 0x6f0)) {
		memset(result, 0, sizeof(result));
		MHAL_VENC_EncDone(state + 8, (u8 *)result);
		++*(u32 *)(state + 0x888);
		if (DEQUEUE_DEBUG(1))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: chn[%u] InFrameCnt:%u DoneCnt:%u IsrCnt:frmDone%u bufFull%u ringFull%u other%u total%u\n\033[0m",
						 func, 0xdfc, channel,
						 *(u32 *)(state + 0x6f0), *(u32 *)(state + 0x888),
						 *(u32 *)(device + 0x2d4), *(u32 *)(device + 0x2d8),
						 *(u32 *)(device + 0x2dc), *(u32 *)(device + 0x2e0),
						 *(u32 *)(device + 0x2d0));
	}
	if (*(u32 *)(state + 0x888) != *(u32 *)(state + 0x6f0)) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xdff,
		       "pstChnRes->u32DoneCnt != pstChnRes->u32InFrameCnt");
		BUG();
	}
	++*(u32 *)(state + 0x700);
	*(u32 *)(device + 0xb0) = 0;
	*(u32 *)(state + 0x88c) = 0;
	*(u64 *)(state + 0x890) = 0;
	up(sem);
	if (DEQUEUE_DEBUG(3))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", func, 0xe06);
	return 3;
#undef DEQUEUE_DEBUG
#undef DEQUEUE_DEBUG_NAME
}

/*
 * Creates encoder channel `channel` from the channel attribute attr (0x4c
 * bytes): word 0 is the mod type (2 H.264, 3 H.265, 4 the third codec, JPEG by
 * the strings elsewhere), words 1 and 2 the maximum width and height, word 10
 * the rate control mode. _MI_VENC_VerifyFps, the choice of the device and
 * _MI_VENC_FindAvailableDevChn are inlined in the binary.
 *
 * Layout used here. Device (g_bss_0458 + 0x9088, 0x300 bytes each): +8 mi_sys
 * handle, +0x18 total load, +0x1c number of channel slots, +0x8c pastChnRes[],
 * +0xb4 and +0xdc per codec HAL device and ops, +0xe8 per codec alignment config
 * (0x28 bytes). Channel state (g_bss_0458, 0x908 bytes each); the channel
 * resource `res` starts at +8 and its semaphore is at res + 8.
 *
 * Vendor behaviour kept:
 * - the frame rate is corrected in the caller's attr;
 * - a mode that does not belong to the codec selects device 2 and does not set
 *   the channel load at res + 0x704;
 * - on failure the final log shows the result of MHAL_VENC_DestroyInstance, not
 *   the original error;
 * - the "is it created" check drops the semaphore before the slot is taken.
 *
 * Uncertain: "load" is macroblocks per frame times words 13/14 (or 12/13), which
 * the strings call FPS; no string names the sum. The meaning of parameter
 * 0x80030012, of the 0x20 bytes at res + 0x8c8 and of most fields set at the end
 * is not in the binary.
 */
int MI_VENC_IMPL_CreateChn(u32 channel, u32 *attr)
{
	const char *const func = "MI_VENC_IMPL_CreateChn";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u32 codec_type;
	u32 dev_id, codec_dev_id;
	u32 *fps_num, *fps_den;
	u32 blocks;
	u32 param[4];
	u16 ext_conf[3];
	struct semaphore *sem;
	u8 *state;
	u8 *device;
	u8 *res;
	u8 **slot;
	u32 result;
	u32 i;

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Create Encode Chn :%d\n\033[0m",
					 func, 0x1802, channel);

	codec_type = _MI_VENC_MappingModType(attr[0]);
	if (codec_type == 3) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m",
						 func, 0x1807);
		return 0xa0022003;
	}
	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel >= 16) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid Channel\n\033[0m",
						 func, 0x180c);
		return 0xa0022002;
	}

	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	if (state[8]) {
		if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: CH%2d is already created.\n\033[0m",
						 func, 0x1814, channel);
		up(sem);
		return 0xa0022004;
	}
	up(sem);

	switch (attr[0]) {
	case 2:
	case 3:
		switch (attr[10]) {
		case 1:
		case 2:
		case 3:
		case 7:
		case 8:
			fps_num = &attr[13];
			fps_den = &attr[14];
			break;
		case 4:
		case 9:
			fps_num = &attr[12];
			fps_den = &attr[13];
			break;
		default:
			/*
			 * Vendor bug, fixed: an unknown rate control mode left both
			 * pointers NULL, and they were read anyway.
			 */
			return 0xa0022003;
		}
		if (!*fps_num || !*fps_den) {
			if (MI_DEVICE_GetDebugLevel() ||
			    MI_DEVICE_IsDebugFuncMatch("_MI_VENC_VerifyFps") ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Input invalid FPS:%d/%d. Overwrite it into 30/1\n\033[0m",
							 "_MI_VENC_VerifyFps", 0x7cf,
							 *fps_num, *fps_den);
			*fps_num = 30;
			*fps_den = 1;
		}

		_MI_VENC_GetDevIdByCodecType(attr[0] == 2 ? 0 : 1, &codec_dev_id);
		blocks = ((attr[1] + 15) >> 4) * ((attr[2] + 15) >> 4);
		dev_id = codec_dev_id;
		if (attr[0] == 2 ? attr[10] >= 1 && attr[10] <= 3 :
				   attr[10] == 7 || attr[10] == 8)
			*(u32 *)(state + 0x70c) = blocks * attr[13] / attr[14];
		else if (attr[10] == (attr[0] == 2 ? 4 : 9))
			*(u32 *)(state + 0x70c) = blocks * attr[12] / attr[13];
		else
			dev_id = 2;
		break;
	case 4:
		_MI_VENC_GetDevIdByCodecType(2, &dev_id);
		break;
	default:
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unsupported mod type %d\n\033[0m",
						 func, 0x1827, attr[0]);
		return 0xa0022003;
	}

	device = ((u8 *)((char *)mi_venc_bss + 0x458)) + 0x9088 + dev_id * 0x300;
	result = _MI_VENC_ValidateResolution(attr, device);
	if (result) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Currently H.264/H.265 W and H must be multiples of 32\n\033[0m",
						 func, 0x182f);
		return result;
	}

	if (!device) {
		result = 0xa0022006;
		goto no_channel;
	}
	slot = (u8 **)(device + 0x8c);
	for (i = 0; i != *(u32 *)(device + 0x1c); i++) {
		if (!slot[i])
			break;
	}
	if (i == *(u32 *)(device + 0x1c)) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_VENC_FindAvailableDevChn") ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to find any free channel\n\033[0m",
						 "_MI_VENC_FindAvailableDevChn", 0x79c);
		result = 0xa0022005;
		goto no_channel;
	}
	slot[i] = state + 8;
	if (!slot[i]) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file,
		       "_MI_VENC_FindAvailableDevChn", 0x794,
		       "pstDevRes->pastChnRes[i] == NULL");
		BUG();
	}
	*(u8 **)(state + 0x2c) = device;
	*(u32 *)(slot[i] + 4) = channel;
	res = slot[i];

	sem = (struct semaphore *)(res + 8);
	down(sem);
	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Create Instance\n\033[0m",
					 func, 0x183c);

	memcpy(res + 0x124, attr, 0x4c);
	*(u32 *)(res + 0x120) = codec_type;
	if (MHAL_VENC_CreateInstance(*(void **)(device + 0xdc + codec_type * 4),
				     *(void **)(device + 0xb4 + codec_type * 4),
				     (void **)(res + 0x1bc))) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: CreateInstance failed for ch%d\n\033[0m",
						 func, 0x1843, channel);
		goto destroy;
	}
	if (_MI_VENC_SetMaxResolution(res, attr)) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: CH%2d Failed to set max resolution\n\033[0m",
						 func, 0x184b, channel);
		goto destroy;
	}
	*(u32 *)(res + 0x11c) = 0xb;
	if (_MI_VENC_ConfigInstance(res, attr)) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: CH%2d Failed to config instance\n\033[0m",
						 func, 0x1853, channel);
		goto destroy;
	}

	/* res + 0x6b4 is bByFrame; only the third codec may turn it off. */
	if (attr[0] == 3) {
		*(u32 *)(res + 0x1ac) = attr[3];
		if (!*(u8 *)&attr[5] &&
		    (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) ||
		     MI_DEVICE_IsDebugFileMatch(file)))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: H.265 does not support Low Latency Mode. Please change bByFrame\n\033[0m",
						 func, 0x185d);
		res[0x6b4] = 1;
	} else if (attr[0] == 4) {
		*(u32 *)(res + 0x1ac) = attr[3];
		res[0x6b4] = *(u8 *)&attr[4];
	} else {
		*(u32 *)(res + 0x1ac) = attr[3];
		if (!*(u8 *)&attr[5] &&
		    (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) ||
		     MI_DEVICE_IsDebugFileMatch(file)))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: H.264 does not support Low Latency Mode. Please change bByFrame\n\033[0m",
						 func, 0x186a);
		res[0x6b4] = 1;
	}

	if (attr[0] == 4) {
		ext_conf[0] = *(u32 *)(device + codec_type * 0x28 + 0x108);
		ext_conf[1] = *(u32 *)(device + codec_type * 0x28 + 0x10c);
		/* Vendor bug, fixed: mi_sys also reads a flag from this word. */
		ext_conf[2] = 0;
		if (mi_sys_SetInputPortBufExtConf(*(int **)(device + 8), channel, 0, ext_conf)) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: mi_sys_SetInputPortBufExtConf\n\033[0m",
							 func, 0x1878);
			goto destroy;
		}
	}

	memset(res + 0x8c8, 0, 0x20);
	if (mi_sys_GetChnMMAConf(2, *(u32 *)(*(u8 **)(res + 0x24) + 4), *(u32 *)(res + 4),
				 res + 0x8c8, 0x20)) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: mi_sys_GetChnMMAConf\n\033[0m",
						 func, 0x1889);
		goto destroy;
	}

	memset(param, 0, sizeof(param));
	param[0] = sizeof(param);
	param[1] = 1;
	param[2] = 0;
	*(u8 *)&param[3] = 1;
	MHAL_VENC_SetParam(res, 0x80030012, param);

	*(u32 *)(device + 0x18) += *(u32 *)(res + 0x704);
	*(u32 *)(res + 0x878) = 1;
	res[0] = 1;
	*(u32 *)(res + 4) = channel;
	*(u64 *)(res + 0x6e0) = 0;
	res[0x1b8] = 1;
	*(u32 *)(res + 0x100) = 3;
	*(u32 *)(res + 0xfc) = 0;
	*(u32 *)(res + 0xf8) = 0;
	*(u32 *)(res + 0x104) = 0;
	*(u32 *)(res + 0xb8) = 0;
	*(u32 *)(res + 0x10c) = 0;
	*(u32 *)(res + 0x114) = 0;
	res[0x1a4] = 0;
	res[0x1a6] = 0;
	res[0x894] = 1;
	*(u32 *)(res + 0x8e8) = 0;
	*(u32 *)(res + 0x8ec) = 0;
	/* Report periods in microseconds, just under 1 s and 10 s. */
	mi_venc_InitSw((u32 *)(res + 0x718), 0, 997000, (u32)_MI_VENC_ReportChnFps, channel);
	mi_venc_InitSw((u32 *)(res + 0x7c8), 0, 9995000, (u32)_MI_VENC_ReportChnFps, channel);
	up(sem);
	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Encode Chn%d Created\n\033[0m",
					 func, 0x18ac, channel);
	return 0;

destroy:
	result = MHAL_VENC_DestroyInstance(res);
	if (result &&
	    (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
	     MI_DEVICE_IsDebugFileMatch(file)))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to destroy instance %X\n\033[0m",
					 func, 0x18b4, result);
	/*
	 * Vendor bug, fixed: the device slot stayed taken, so failed attempts used
	 * up all slots.
	 */
	slot[i] = NULL;
	up(sem);
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: [NG] Create Encode Chn :%d err:%X\n\033[0m",
					 func, 0x18b8, channel, result);
	return 0xa0022010;

no_channel:
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Failed to find channel\n\033[0m",
					 func, 0x1836);
	return result;
}

u32 MI_VENC_IMPL_ResetChn(u32 channel)
{
	return 0xa0022008;
}

/*
 * "state" is the channel's entry in the 0x908-byte array and "chn" is
 * state + 8, the pointer the _MI_VENC_* and MHAL calls take. From state:
 * +0x08 created, +0x09 started, +0x0c channel id, +0x10 semaphore, +0x2c
 * device (its id at +4, its mi_sys handle at +8), +0xc0 ring pool, +0x108
 * u32MaxStrmCnt, +0x12c channel attributes (codec first: 2 H264, 3 H265,
 * 4 JPEG), +0x1b4 stream buffer size, +0x1c0 set while the buffers and the
 * codec instance still have to be set up, +0x1c8 the block
 * _MI_VENC_AllocBuf fills in.
 *
 * _MI_VENC_SetRefMemRingMode, _MI_VENC_CreateRingPool and
 * _MI_VENC_ConfigureEarlyTerminate are inlined in stock. Their names are kept
 * in the log calls.
 *
 * Vendor behaviour kept:
 * - params is ignored: stock never reads r1.
 * - If enabling the input port or the channel fails, the channel is still
 *   marked started and the error is returned.
 *
 * Uncertain: the meaning of state + 0x128 (above 1 the ring block size is not
 * divided by 3) and of the last three ring pool words (always 0). state + 0x8d0
 * is passed as a string pointer only by its use as an optional, possibly empty
 * byte string, presumably the heap name.
 */
int MI_VENC_IMPL_StartRecvPicEx(int channel, u32 *params)
{
	const char *const func = "MI_VENC_IMPL_StartRecvPicEx";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *state;
	u8 *chn;
	struct semaphore *lock;
	u32 *attr;
	void *mi_sys_dev;
	int ret;
	u32 i;

	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022013;

	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	chn = state + 8;
	lock = (struct semaphore *)(state + 0x10);
	attr = (u32 *)(state + 0x12c);

	down(lock);
	if (!state[8]) {
		if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: CH%2d is not created.\n\033[0m",
						 func, 0x1916, channel);
		up(lock);
		return 0xa0022005;
	}
	if (state[9] == 1) {
		if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: CH%2d is already started.\n\033[0m",
						 func, 0x191d, channel);
		up(lock);
		return 0;
	}

	if (MI_DEVICE_GetDebugLevel() > 2 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: [%s]Chn %d\n\033[0m",
					 func, 0x1921, __func__, channel);

	if (state[0x1c0] == 1) {
		const char *const ref_func = "_MI_VENC_SetRefMemRingMode";
		u32 ring_mode[3];
		char name[32];
		u8 *heap_name;

		ret = _MI_VENC_SetMaxResolution(chn, attr);
		if (ret) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: _MI_VENC_SetMaxResolution\n\033[0m",
							 func, 0x1928);
			goto out;
		}

		memset(ring_mode, 0, sizeof(ring_mode));
		ring_mode[0] = sizeof(ring_mode);
		ring_mode[1] = 1;
		*(u8 *)&ring_mode[2] = (*(u32 *)(char *)((char *)&mi_venc_data + 0x178));
		/* A failure here is only logged. */
		ret = MHAL_VENC_SetParam(chn, 0x8003000f, ring_mode);
		if (ret && (MI_DEVICE_GetDebugLevel() ||
			    MI_DEVICE_IsDebugFuncMatch(ref_func) ||
			    MI_DEVICE_IsDebugFileMatch(file)))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m",
						 ref_func, 0x9c5, ret);

		if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: [%s][%d] alloc buffer\n\033[0m",
						 func, 0x192f, func, 0x192f);

		ret = _MI_VENC_AllocBuf(chn);
		if (ret) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: _MI_VENC_AllocBuf\n\033[0m",
							 func, 0x1933);
			goto out;
		}

		memset(name, 0, sizeof(name));
		heap_name = state[0x8d0] ? state + 0x8d0 : NULL;
		if (!*(u32 *)(state + 0xc0)) {
			u32 *buf_size = (u32 *)(state + 0x1b4);
			u32 max_strm_cnt;
			u32 ring_cfg[6];

			if (chn && !*buf_size) {
				if (attr[0] == 2 || attr[0] == 3)
					*buf_size = *(u32 *)(state + 0x144) *
						    *(u32 *)(state + 0x148) / 2;
				else if (attr[0] == 4)
					*buf_size = *(u32 *)(state + 0x140) *
						    *(u32 *)(state + 0x144) / 2;
				else
					*buf_size = 0x100000;
				if (*buf_size <= 0x25800)
					*buf_size *= 2;
			}

			max_strm_cnt = *(u32 *)(state + 0x108);
			ring_cfg[0] = *buf_size;
			/*
			 * Vendor bug, fixed: MI_VENC_SetMaxStreamCnt() accepts 0, and
			 * starting the channel then ended in BUG().
			 */
			if (!max_strm_cnt) {
				_MI_VENC_FreeChnMemory(chn);
				ret = 0xa0022003;
				goto out;
			}
			if (!max_strm_cnt) {
				printk("[%s][%s][%d]Case %s BUG ON!!!\n", file,
				       "_MI_VENC_CreateRingPool", 0x538,
				       "pstChnRes->u32MaxStrmCnt == 0");
				BUG();
			}
			if (*(u32 *)(state + 0x128) > 1)
				ring_cfg[1] = *buf_size / max_strm_cnt;
			else
				ring_cfg[1] = *buf_size / max_strm_cnt / 3;
			ring_cfg[2] = 0x20;
			ring_cfg[3] = 0;
			ring_cfg[4] = 0;
			ring_cfg[5] = 0;
			sprintf(name, "venc-ring-mem%d", *(u32 *)(state + 0xc));

			ret = mi_sys_RingPool_Create(2, *(u32 *)(*(u8 **)(state + 0x2c) + 4),
						     *(u32 *)(state + 0xc),
						     (u32)heap_name, (u32)name,
						     ring_cfg, (u32 *)(state + 0xc0));
			if (ret) {
				if (MI_DEVICE_GetDebugLevel() ||
				    MI_DEVICE_IsDebugFuncMatch(func) ||
				    MI_DEVICE_IsDebugFileMatch(file))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: _MI_VENC_CreateRingPool\n\033[0m",
								 func, 0x193b);
				/*
				 * Vendor bug, fixed here and below: the reference
				 * buffers leaked, as the next start allocates again.
				 */
				_MI_VENC_FreeChnMemory(chn);
				goto out;
			}
		}

		ret = _MI_VENC_ConfigInstance(chn, attr);
		if (ret) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: _MI_VENC_ConfigInstance\n\033[0m",
							 func, 0x1943);
			_MI_VENC_FreeChnMemory(chn);
			goto out;
		}
		state[0x1c0] = 0;
	}

	{
		u32 flush[3];

		memset(flush, 0, sizeof(flush));
		flush[0] = sizeof(flush);
		flush[1] = 1;
		flush[2] = (u32)mi_sys_VFlushInvCache;
		ret = MHAL_VENC_SetParam(chn, 0x8003000d, flush);
		if (ret) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: E_MHAL_VENC_FLUSH_FUNC, err:%d\n\033[0m",
							 func, 0x194f, ret);
			goto out;
		}
	}

	ret = MHAL_VENC_SetParam(chn, 0x80030004, state + 0x1c8);
	if (ret) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: E_MHAL_VENC_IDX_STREAM_ON, err:%d\n\033[0m",
						 func, 0x1957, ret);
		goto out;
	}

	for (i = 0; i < 8; i++) {
		ret = _MI_VENC_SetRoiCfg(chn, i);
		if (ret)
			goto out;
	}

	if (attr[0] == 3) {
		const char *const early_func = "_MI_VENC_ConfigureEarlyTerminate";
		u32 early[3];

		memset(early, 0, sizeof(early));
		early[0] = sizeof(early);
		early[1] = 1;
		*(u8 *)&early[2] = 1;
		if (MHAL_VENC_SetParam(chn, 0x8001000d, early)) {
			if (MI_DEVICE_GetDebugLevel() ||
			    MI_DEVICE_IsDebugFuncMatch(early_func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to open early terminate\n\033[0m",
							 early_func, 0x87b);
			ret = 0xa0022003;
			goto out;
		}
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(early_func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: successfully configured early terminate:[%u]\n\033[0m",
						 early_func, 0x87f, 1);
	}

	ret = 0;
	if (*(u8 **)(state + 0x2c) &&
	    (mi_sys_dev = *(void **)(*(u8 **)(state + 0x2c) + 8)) != NULL) {
		ret = mi_sys_EnableInputPort(mi_sys_dev, channel, 0, 0);
		if (ret) {
			if (MI_DEVICE_GetDebugLevel() > 1 ||
			    MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Unable to enable input port %X\n\033[0m",
							 func, 0x1972, ret);
		} else {
			ret = mi_sys_EnableChannel(*(void **)(*(u8 **)(state + 0x2c) + 8),
						   channel);
			if (ret && (MI_DEVICE_GetDebugLevel() > 1 ||
				    MI_DEVICE_IsDebugFuncMatch(func) ||
				    MI_DEVICE_IsDebugFileMatch(file)))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Unable to enable output Ch%d %X\033[0m",
							 func, 0x1980, channel, ret);
		}

		if (ret) {
			if (MI_DEVICE_GetDebugLevel() > 1 ||
			    MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Unable to enable ports for channel[%d] %X\n\033[0m",
							 func, 0x1985, channel, ret);
		} else {
			if (MI_DEVICE_GetDebugLevel() > 4 ||
			    MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: ports enabled Chn[%d].\n\033[0m",
							 func, 0x1989, channel);
		}
	}
	state[9] = 1;

out:
	up(lock);
	return ret;
}

int MI_VENC_IMPL_StartRecvPic(int channel)
{
	return MI_VENC_IMPL_StartRecvPicEx(channel, NULL);
}

int MI_VENC_IMPL_StopRecvPic(u32 channel)
{
 const char *const func = "MI_VENC_IMPL_StopRecvPic";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state, *dev; u32 info[36], value[3]; int result, refs;
 u16 a, b, c; struct semaphore *sem;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 if (!state[8]) return 0xa0022005;
 if (!state[9]) return 0;
 dev = *(u8 **)(state + 0x2c);
 if (dev && *(void **)(dev + 8)) {
  result = mi_sys_DisableChannel(*(void **)(dev + 8), channel);
  if (result && (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Unable to disable channel[%d] %X\n\033[0m", func, 0x19af, channel, result);
  dev = *(u8 **)(state + 0x2c);
  result = mi_sys_DisableInputPort(*(int **)(dev + 8), channel, 0, 0);
  if (result && (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Unable to disable input port %X\n\033[0m", func, 0x19b4, result);
  dev = *(u8 **)(state + 0x2c);
  result = mi_sys_GetChnBufInfo(*(u8 **)(dev + 8), channel, (u8 *)info);
  if (result) {
   if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to get ChnBufInfo(stChnBufInfo)\n\033[0m", func, 0x19c6);
   return 0xa0022010;
  }
  a = *(u16 *)((u8 *)info + 8); b = *(u16 *)((u8 *)info + 0x28); c = *(u16 *)((u8 *)info + 0x48);
  if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: au16InputPortBindConnectBufPendingCnt[%u] au16InputPortBufHoldByDrv[%u] au16InputPortUserBufPendingCnt[%u]\n\033[0m", func, 0x19cb, a, c, b);
  refs = *(int *)(state + 0x10c);
  if (refs > 0) {
   if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Chn %d working: %d, lock: %d, hold: %d refCnt:%d\n\033[0m", func, 0x19d9, *(u32 *)(state + 0xc), a, b, c, refs);
   return 0xa0022012;
  }
  if (a + b + c || *(u32 *)(state + 0x6f0) != *(u32 *)(state + 0x888)) return 0xa0022012;
 }
 sem = (struct semaphore *)(state + 0x10); down(sem);
 memset(value, 0, sizeof(value)); value[0] = 12; value[1] = 1;
 result = MHAL_VENC_SetParam(state + 8, 0x80030005, value);
 if (result) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: E_MHAL_VENC_IDX_STREAM_OFF\n\033[0m", func, 0x19e5);
 } else {
  if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: ports disabled Chn[%d]\n\033[0m", func, 0x19ea, channel);
  state[9] = 0;
 }
 up(sem); return result;
}

int MI_VENC_IMPL_DestroyChn(u32 channel)
{
 const char *const func = "MI_VENC_IMPL_DestroyChn";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state, *dev, *instance;
 struct semaphore *sem;
 int result, i;
 if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", func, 0x18c1);
 result = MI_VENC_IMPL_StopRecvPic(channel);
 if (result) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Unable to stop 0x%X\n\033[0m", func, 0x18c5, result);
  return result;
 }
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 instance = state + 8;
 if (!instance) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Unable to stop %X\n\033[0m", func, 0x18f4, 0);
  return 0xa0022014;
 }
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 dev = *(u8 **)(state + 0x2c);
 if (dev) {
  *(u32 *)(dev + 0x18) -= *(u32 *)(state + 0x70c);
  for (i = 0; i < 8; i++) {
   if (*(u8 **)(dev + 0x8c + i * 4) == instance) {
    *(u32 *)(dev + 0x8c + i * 4) = 0;
    break;
   }
  }
  if (i == 8 && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to find ch:%d to be destroyed.\n\033[0m", func, 0x18db, channel);
 }
 result = MHAL_VENC_DestroyInstance(instance);
 if (result) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to destroy ch%d instance %X\n\033[0m", func, 0x18e1, channel, result);
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Unable to stop %X\n\033[0m", func, 0x18f7, result);
  up(sem);
  return 0xa0022014;
 }
 if (*(void **)(state + 0x114)) kfree(*(void **)(state + 0x114));
 *(u32 *)(state + 0x118) = 0;
 if (*(void **)(state + 0x11c)) kfree(*(void **)(state + 0x11c));
 *(u32 *)(state + 0x120) = 0;
 _MI_VENC_FreeChnMemory(instance);
 if (*(u32 *)(state + 0xc0)) {
  dev = *(u8 **)(state + 0x2c);
  if (mi_sys_RingPool_Destroy(2, *(u32 *)(dev + 4), *(u32 *)(state + 0xc), *(u32 **)(state + 0xc0))) {
   printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, "_MI_VENC_FreeRingPool", 0x524, "mi_sys_RingPool_Destroy(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId , pstChnRes->u32ChnId,pstChnRes->hRingPoolHandle)");
   BUG();
  }
  *(u32 *)(state + 0xc0) = 0;
 }
 state[0x1c0] = 1;
 state[8] = 0; state[0x111] = 0; state[0x1ad] = 0; state[0x112] = 0;
 state[0x110] = 0; state[0x1ac] = 0; state[0x1ae] = 0; state[9] = 0;
 *(u32 *)(state + 0x6f0) = 0; *(u32 *)(state + 0x6f4) = 0;
 *(u32 *)(state + 0x6f8) = 0; *(u32 *)(state + 0x6fc) = 0;
 *(u32 *)(state + 0x700) = 0; *(u32 *)(state + 0x708) = 0;
 *(u32 *)(state + 0x888) = 0;
 memset(state + 0x2a0, 0, 0x140); memset(state + 0x570, 0, 0x80);
 *(u32 *)(state + 0x5f0) = 0; *(u32 *)(state + 0x5f4) = 0;
 *(u32 *)(state + 0x104) = 0; *(u32 *)(state + 0x100) = 0;
 *(u32 *)(state + 0xc0) = 0; *(u32 *)(state + 0xfc) = 0;
 up(sem);
 if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", func, 0x18f0);
 return 0;
}

/*
 * Starts encoding the input buffer task[3] on channel task[0]. Returns
 *   0  the frame was handed to the encoder and the device timer at +0x2e8 armed
 *   2  busy, the caller can try again (channel counter +0x6f8)
 *   3  the input frame is dropped (channel counter +0x6f4)
 * Every other exit is a BUG().
 *
 * _MI_VENC_InsertUserData, _MI_VENC_SetVui, _MI_VENC_ApplyPendingParam,
 * _MI_VENC_SetRefParam and _MI_VENC_EnableIdr are inlined in the binary; their
 * names and line numbers come from the log calls.
 *
 * cmdq is the MHAL command queue object ("pCmdQ" in the log).
 *
 * Input buffer (task[3]): +0x00 PTS, +0x10 buffer type (1 = frame), +0x14 end
 * of stream, +0x18 frame index, +0x24 pixel format, +0x34 ring mode, +0x38 and
 * +0x3a width and height, +0x3c mapping, +0x48 three physical addresses, +0x60
 * three strides, +0x6c size, +0x70 ring start line.
 *
 * frame is the 0xa0-byte argument of MHAL_VENC_EncodeOneFrame. The names of its
 * words follow from the 0xbc2 log call: +0x10 cmdq, +0x18 mode, +0x1c height,
 * +0x1e MHAL frame index, +0x20 start line, +0x22 source, +0x28, +0x30, +0x38,
 * +0x3c Y start, end, size and stride, +0x40, +0x48, +0x50, +0x54 the same for
 * UV, +0x58, +0x60, +0x64 a third plane, +0x68, +0x70, +0x78 output physical
 * and virtual address and size.
 *
 * Uncertain:
 * - The cmdq functions at +0x28 and +0x3c. The first takes 0x00132bfc, the MHAL
 *   frame index, 15 and a flag, which looks like a masked register write with
 *   15 as the mask; the second takes only the object and is used elsewhere as
 *   the kick-off. Their return values are not used.
 * - Input buffer +0x74 and +0x78 (the second is only passed on, as frame + 0x9c,
 *   when the first is 1), frame + 0x14 (set from the channel's request flag
 *   +0x110), and the last argument of mi_sys_RingPool_EnsureTailSpaceTimeout.
 * - The pending flags at state +0x1ac..+0x1b0 and +0x112 are named only by what
 *   they trigger.
 *
 * Vendor behaviour kept:
 * - The channel check is signed. mi_sys only passes 0 to 15.
 * - The user data length is cleared before the parameter is set, so the data
 *   is lost if that fails.
 * - A failure in _MI_VENC_SetRefParam destroys the channel.
 * - mi_sys_Vmap() is not checked, and mi_sys_UnVmap() gets its result.
 */
u32 _MI_VENC_EnqueueInputTask(void *arg1, u32 *task)
{
	const char *const func = "_MI_VENC_EnqueueInputTask";
	const char *const user_data_func = "_MI_VENC_InsertUserData";
	const char *const vui_func = "_MI_VENC_SetVui";
	const char *const pending_func = "_MI_VENC_ApplyPendingParam";
	const char *const ref_func = "_MI_VENC_SetRefParam";
	const char *const idr_func = "_MI_VENC_EnableIdr";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *cmdq = arg1;
	struct semaphore *sem;
	u8 *state, *chn, *device, *buf, *dump;
	int channel, ret;
	u64 frame_words[20];
	u8 *frame = (u8 *)frame_words;
	void *mmap_info;
	char path[128];
	u32 cfg[6];
	u32 frame_index, param, err, size, i;

#define ENQUEUE_DEBUG_NAME(level, name) \
	(MI_DEVICE_GetDebugLevel() > (level) || MI_DEVICE_IsDebugFuncMatch(name) || \
	 MI_DEVICE_IsDebugFileMatch(file))
#define ENQUEUE_DEBUG(level) ENQUEUE_DEBUG_NAME(level, func)
#define CMDQ_WRITE(flag) \
	(*(void (**)(void *, u32, u32, u32, u32))(cmdq + 0x28))(cmdq, 0x132bfc, frame_index, 15, flag)
#define CMDQ_KICK() \
	(*(void (**)(void *))(cmdq + 0x3c))(cmdq)

	if (ENQUEUE_DEBUG(3))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", func, 0xb03);

	if (!task) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xb04, "!pstInputTask");
		BUG();
	}
	channel = task[0];
	if (channel > 15) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xb09, "1");
		BUG();
	}

	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	chn = state + 8;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	device = *(u8 **)(state + 0x2c);

	if (state[9] != 1 || state[0x89c] != 1) {
		if (ENQUEUE_DEBUG(2))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: Chn[%u] bStart[%u] bBind[%u]\n\033[0m",
						 func, 0xb10, channel, state[9], state[0x89c]);
		goto drop;
	}

	buf = (u8 *)task[3];
	if (!buf) {
		if (ENQUEUE_DEBUG(0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Chn[%u] Invalid Input buffer, skip input frame\n\033[0m",
						 func, 0xb18, channel);
		goto drop;
	}
	if (*(u32 *)(buf + 0x10) != 1) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xb1c,
		       "pstInBuf->eBufType != E_MI_SYS_BUFDATA_FRAME");
		BUG();
	}
	if (buf[0x14] && ENQUEUE_DEBUG(4))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: EOS\n\033[0m", func, 0xb1e);

	if (*(u32 *)(device + 0xb0)) {
		if (ENQUEUE_DEBUG(4))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: chn[%u] u32StateMachineMask[%u]\n\033[0m",
						 func, 0xb22, channel, *(u32 *)(device + 0xb0));
		if (!*(u32 *)(buf + 0x34))
			goto drop;
		goto busy;
	}

	frame_index = (*(u32 *)(buf + 0x18) & 3) + 1;
	mi_sys_Ringpool_GetRecordUnreadNum(*(void **)(state + 0xc0), 0, (u32 *)(state + 0x104));
	if (*(u32 *)(state + 0x104))
		mi_venc_wake_up_client(chn);
	mi_sys_Ringpool_GetRecordTotalNum(*(int **)(state + 0xc0), 0, (int *)(state + 0x100));
	if (*(u32 *)(state + 0x100) >= *(u32 *)(state + 0x108)) {
		if (ENQUEUE_DEBUG(2))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: chn[%u] ring buffer frame count[%u] has exceeded %d\n\033[0m",
						 func, 0xb32, channel, *(u32 *)(state + 0x100),
						 *(u32 *)(state + 0x108));
		goto no_space;
	}

	memset(state + 0xc8, 0, 0x30);
	ret = mi_sys_RingPool_EnsureTailSpaceTimeout(*(int **)(state + 0xc0), 0,
						     (u32)(state + 0xc8),
						     *(u32 *)(state + 0x8a0) == 4);
	if (ret) {
		if (ENQUEUE_DEBUG(2))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: chn[%u] mi_sys_RingPool_EnsureTailSpaceTimeout ret=%d\n\033[0m",
						 func, 0xb47, channel, ret);
		if (ret != 0xa009200c)
			goto busy;
no_space:
		if (*(u32 *)(buf + 0x34) != 1)
			goto drop;
		CMDQ_WRITE(1);
		CMDQ_KICK();
		goto drop;
	}

	memset(frame, 0, sizeof(frame_words));
	*(u64 *)(frame + 0x58) = *(u64 *)(buf + 0x58);
	*(u64 *)(frame + 0x40) = *(u64 *)(buf + 0x50);
	*(u64 *)(frame + 0x28) = *(u64 *)(buf + 0x48);
	*(void **)(frame + 0x10) = cmdq;
	*(u32 *)(frame + 0x60) = 0;
	*(u32 *)(frame + 0x50) = 0;
	*(u32 *)(frame + 0x38) = *(u32 *)(buf + 0x60) * *(u16 *)(buf + 0x3a);
	*(u32 *)(frame + 0x3c) = *(u32 *)(buf + 0x60);
	*(u32 *)(frame + 0x54) = *(u32 *)(buf + 0x64);
	*(u32 *)(frame + 0x64) = *(u32 *)(buf + 0x68);
	*(u64 *)(frame + 0x68) = *(u64 *)(state + 0xe8);
	*(u64 *)(frame + 0x70) = *(u32 *)(state + 0xf0);
	*(int (**)(u32, u32))(frame + 0x94) = mi_sys_VFlushInvCache;
	*(u16 *)(frame + 0x1e) = frame_index;
	*(u16 *)(frame + 0x22) = *(u16 *)(state + 0x884);
	*(u32 *)(frame + 0x9c) = *(u32 *)(buf + 0x74) == 1 ? *(u32 *)(buf + 0x78) : 0;

	if (*(u32 *)(buf + 0x34) == 1) {
		*(u32 *)(frame + 0x18) = 2;
		*(u16 *)(frame + 0x20) = *(u16 *)(buf + 0x70);
		*(u16 *)(frame + 0x1c) = *(u16 *)(buf + 0x3a);
		size = *(u32 *)(buf + 0x60) * *(u16 *)(buf + 0x3a);
		*(u64 *)(frame + 0x30) = *(u64 *)(frame + 0x28) - 1 + size;
		*(u64 *)(frame + 0x48) = *(u64 *)(frame + 0x40) - 1 + (size >> 1);
	} else if (*(u32 *)(buf + 0x34) == 0) {
		if (*(u32 *)(buf + 0x24) == 11 && *(u16 *)(buf + 0x38) > 1856) {
			mmap_info = NULL;
			MI_SYSCFG_GetMmapInfo("E_MMAP_ID_EMI", &mmap_info);
			if (!mmap_info) {
				if (ENQUEUE_DEBUG(0))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn[%u] get emi mem from mmap.ini error\n\033[0m",
								 func, 0xb85, channel);
				printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xb86, "1");
				BUG();
			}
			if (ENQUEUE_DEBUG(4))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: chn[%u] MmapInfo:addr[0x%x] u32Size[0x%x]\n\033[0m",
							 func, 0xb81, channel,
							 *(u32 *)((u8 *)mmap_info + 4),
							 *(u32 *)((u8 *)mmap_info + 8));
			*(u32 *)(frame + 0x18) = 4;
			*(u64 *)(frame + 0x28) = *(u32 *)((u8 *)mmap_info + 4);
			*(u32 *)(frame + 0x38) = ALIGN(*(u16 *)(buf + 0x38) * 32U, 256);
			*(u64 *)(frame + 0x40) = *(u64 *)(frame + 0x28) + *(u32 *)(frame + 0x38);
			*(u32 *)(frame + 0x50) = ALIGN(*(u32 *)(frame + 0x38) >> 1, 256);
			if (*(u32 *)(frame + 0x38) + *(u32 *)(frame + 0x50) >
			    *(u32 *)((u8 *)mmap_info + 8)) {
				printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xb94,
				       "stEncBufs.u32InputYUVBuf1Size+stEncBufs.u32InputYUVBuf2Size > pstMmapInfo->u32Size");
				BUG();
			}
		} else {
			*(u32 *)(frame + 0x18) = 3;
			*(u64 *)(frame + 0x28) = 0;
			*(u64 *)(frame + 0x40) = 0;
			*(u32 *)(frame + 0x38) = 0;
			*(u32 *)(frame + 0x54) = 0;
			*(u32 *)(frame + 0x64) = 0;
		}
		if (*(u32 *)(buf + 0x24))
			*(u32 *)(frame + 0x3c) = *(u16 *)(buf + 0x38);
		else
			*(u32 *)(frame + 0x3c) = *(u16 *)(buf + 0x38) << 1;
	}

	if (!state[0x6bc]) {
		if (ENQUEUE_DEBUG(1))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: chn[%u] does not support low latency yet\n\033[0m",
						 func, 0xbb4, channel);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xbb5, "1");
		BUG();
	}

	*(u32 *)(state + 0xf8) = *(u32 *)(state + 0xf4);
	*(u32 *)(frame + 0x78) = *(u32 *)(state + 0xf4);
	if (*(u32 *)(frame + 0x78) > ALIGN(*(u32 *)(state + 0x1b4), 4096) && ENQUEUE_DEBUG(1))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: length[%u] too large. pool size[%u]\n\033[0m",
					 func, 0xbba, *(u32 *)(state + 0xf4), *(u32 *)(state + 0x1b4));

	if (ENQUEUE_DEBUG(4))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: chn[%u] frmIdx:sys(%u)->mhal(%u) ringBuf:startLine%u height%u source%u mode%u YBuf(0x%llx 0x%llx %u) UVBuf(0x%llx 0x%llx %u) pCmdQ:0x%p Output:p0x%llx v0x%llx s0x%x\n\033[0m",
					 func, 0xbc2, channel, *(u32 *)(buf + 0x18),
					 *(u16 *)(frame + 0x1e), *(u16 *)(frame + 0x20),
					 *(u16 *)(frame + 0x1c), *(u16 *)(frame + 0x22),
					 *(u32 *)(frame + 0x18), *(u64 *)(frame + 0x28),
					 *(u64 *)(frame + 0x30), *(u32 *)(frame + 0x3c),
					 *(u64 *)(frame + 0x40), *(u64 *)(frame + 0x48),
					 *(u32 *)(frame + 0x54), *(void **)(frame + 0x10),
					 *(u64 *)(frame + 0x68), *(u64 *)(frame + 0x70),
					 *(u32 *)(frame + 0x78));

	frame[0x14] = state[0x110];
	state[0x110] = 0;
	state[0x113] = 0;

	if (*(u32 *)(state + 0x124) != *(u32 *)(buf + 0x24)) {
		if (*(u32 *)(device + 4) == 1) {
			if (*(u32 *)(buf + 0x24) == 0 || *(u32 *)(buf + 0x24) == 11) {
				*(u32 *)(state + 0x124) = *(u32 *)(buf + 0x24);
				state[0x1ad] = 1;
				state[0x1ac] = 1;
			} else if (ENQUEUE_DEBUG(1)) {
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Dev:%d, yuv format(%d) not supported\n\033[0m",
							 func, 0xbd3, *(u32 *)(device + 4),
							 *(u32 *)(buf + 0x24));
			}
		} else if (ENQUEUE_DEBUG(1)) {
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Dev:%d, yuv format(%d) not supported\n\033[0m",
						 func, 0xbd8, *(u32 *)(device + 4),
						 *(u32 *)(buf + 0x24));
		}
	}

	/* Debug dump of the input frame, requested through proc. */
	dump = ((u8 *)((char *)mi_venc_bss + 0x8c18)) + *(u32 *)(state + 0xc) * 0x19c;
	if (*(int *)(dump + 0xee8) > 0) {
		memset(path, 0, sizeof(path));
		/* Vendor bug, fixed: a long dump path overran the buffer. */
		snprintf(path, sizeof(path), "%s/input_dev%dchn%02d_seq%03d_width%d_height%d_pixelFormat%u_circle%d.yuv",
			dump + 0xef0, *(u32 *)(*(u8 **)(state + 0x2c) + 4), *(u32 *)(state + 0xc),
			*(u32 *)(state + 0x6e8), *(u16 *)(buf + 0x38), *(u16 *)(buf + 0x3a),
			*(u32 *)(buf + 0x24), *(u32 *)(dump + 0xeec));
		*(void **)(buf + 0x3c) = mi_sys_Vmap(*(u64 *)(buf + 0x48), *(u32 *)(buf + 0x6c), 1);
		_MI_VENC_MapMemToFile(path, *(const char __user **)(buf + 0x3c),
				      *(u32 *)(buf + 0x6c));
		mi_sys_UnVmap(*(void **)(buf + 0x3c));
		*(void **)(buf + 0x3c) = NULL;
		dump = ((u8 *)((char *)mi_venc_bss + 0x8c18)) + *(u32 *)(state + 0xc) * 0x19c;
		if (--*(int *)(dump + 0xee8) == 0)
			++*(u32 *)(dump + 0xeec);
	}

	/* _MI_VENC_InsertUserData */
	if (*(u32 *)(state + 0x12c) - 2 <= 1 && *(u32 *)(state + 0x118)) {
		memset(cfg, 0, 16);
		cfg[0] = 16;
		cfg[1] = 1;
		cfg[2] = *(u32 *)(state + 0x114);
		cfg[3] = *(u32 *)(state + 0x118);
		*(u32 *)(state + 0x118) = 0;
		if (*(u32 *)(state + 0x12c) == 2)
			param = 0x8000000e;
		else if (*(u32 *)(state + 0x12c) == 3)
			param = 0x8001000c;
		else
			param = 0x8003000a;
		err = MHAL_VENC_SetParam(chn, param, cfg);
		if (err) {
			if (ENQUEUE_DEBUG_NAME(0, user_data_func))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m",
							 user_data_func, 0x37c, err);
			if (ENQUEUE_DEBUG(0))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn[%u] _MI_VENC_InsertUserData err\n\033[0m",
							 func, 0xbe7, channel);
			goto drop;
		}
	}

	if (_MI_VENC_InsertAntiTamperData(chn)) {
		if (ENQUEUE_DEBUG(0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn[%u] _MI_VENC_InsertAntiTamperData err\n\033[0m",
						 func, 0xbed, channel);
		goto drop;
	}

	/* _MI_VENC_SetVui */
	if (state[0x1af]) {
		u32 codec = *(u32 *)(state + 0x12c);

		if (codec == 2 || codec == 3) {
			if (codec == 2)
				err = MHAL_VENC_SetParam(chn, 0x80000003, state + 0x3e0);
			else
				err = MHAL_VENC_SetParam(chn, 0x80010003, state + 0x450);
			if (err) {
				if (ENQUEUE_DEBUG_NAME(0, vui_func))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m",
								 vui_func, 0x5c9, err);
				err = 0xa002201f;
			}
		} else {
			err = 0xa0022008;
		}
		state[0x1af] = 0;
		if (err) {
			if (ENQUEUE_DEBUG(0))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn[%u] _MI_VENC_SetVui err\n\033[0m",
							 func, 0xbf6, channel);
			goto drop;
		}
	}

	/* _MI_VENC_ApplyPendingParam */
	if (state[0x1ac]) {
		if (ENQUEUE_DEBUG_NAME(3, pending_func))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nChn %d\n\033[0m",
						 pending_func, 0x6cc, *(u32 *)(state + 0xc));

		if (state[9]) {
			memset(cfg, 0, 12);
			cfg[0] = 12;
			cfg[1] = 1;
			err = MHAL_VENC_SetParam(chn, 0x80030005, cfg);
			if (err) {
				if (ENQUEUE_DEBUG_NAME(0, pending_func))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to temp STREAM off at ch%2d err:%X\n\033[0m",
								 pending_func, 0x6d5, channel, err);
				goto pending_failed;
			}
		}

		if (state[0x1ad]) {
			if (_MI_VENC_ConfigInstance(chn, (u32 *)(state + 0x12c))) {
				if (ENQUEUE_DEBUG_NAME(0, pending_func))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: CH%2d Failed to config instance\n\033[0m",
								 pending_func, 0x6e0, channel);
				goto pending_failed;
			}
			state[0x1ad] = 0;
		}

		if (state[0x1b0]) {
			/* _MI_VENC_SetRefParam */
			if (*(u32 *)(state + 0x12c) == 2) {
				param = 0x80000002;
			} else if (*(u32 *)(state + 0x12c) == 3) {
				param = 0x80010002;
			} else {
				err = 0xa0022008;
				goto ref_done;
			}
			memset(cfg, 0, 24);
			cfg[0] = 24;
			cfg[1] = 1;
			cfg[2] = *(u32 *)(state + 0x1a0);
			cfg[3] = *(u32 *)(state + 0x1a4);
			*(u8 *)&cfg[4] = state[0x1a8];
			err = MHAL_VENC_SetParam(chn, param, cfg);
			if (err) {
				if (ENQUEUE_DEBUG_NAME(0, ref_func))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m",
								 ref_func, 0x5eb, err);
				goto ref_failed;
			}
			if (_MI_VENC_SetMaxResolution(chn, (u32 *)(state + 0x12c))) {
				if (ENQUEUE_DEBUG_NAME(0, ref_func))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: CH%2d Failed to set max resolution\n\033[0m",
								 ref_func, 0x5f3, *(u32 *)(state + 0xc));
				goto ref_failed;
			}
			_MI_VENC_FreeChnMemory(chn);
			if (ENQUEUE_DEBUG_NAME(2, ref_func))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]: %s[%d]: [%s][%d] alloc buffer\n\033[0m",
							 ref_func, 0x5fb, ref_func, 0x5fb);
			ret = _MI_VENC_AllocBuf(chn);
			if (ret) {
				_MI_VENC_FreeChnMemory(chn);
				if (ENQUEUE_DEBUG_NAME(0, ref_func))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: CH%2d Failed to re-allocate :%X\n\033[0m",
								 ref_func, 0x600, *(u32 *)(state + 0xc), ret);
				goto ref_failed;
			}
			err = _MI_VENC_ConfigInstance(chn, (u32 *)(state + 0x12c));
			state[0x1c0] = 0;
			if (!err)
				goto ref_done;
ref_failed:
			if (ENQUEUE_DEBUG_NAME(0, ref_func))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: fail\n\033[0m",
							 ref_func, 0x60e);
			up(sem);
			err = MI_VENC_IMPL_DestroyChn(*(u32 *)(state + 0xc));
			down(sem);
			/*
			 * Vendor bug, fixed: once the channel was destroyed the
			 * frame went on to the encoder without it.
			 */
			if (!err)
				err = 0xa002201f;
ref_done:
			if (err) {
				if (ENQUEUE_DEBUG_NAME(0, pending_func))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: CH%2d Failed to Set RefParam, err 0x%X.\n\033[0m",
								 pending_func, 0x6ec, channel, err);
				goto pending_failed;
			}
			state[0x1b0] = 0;
		}

		if (state[0x112]) {
			/* _MI_VENC_EnableIdr */
			memset(cfg, 0, 12);
			cfg[0] = 12;
			cfg[1] = 1;
			*(u8 *)&cfg[2] = state[0x111];
			err = MHAL_VENC_SetParam(chn, 0x80030007, cfg);
			if (err) {
				if (ENQUEUE_DEBUG_NAME(0, idr_func))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m",
								 idr_func, 0x6a7, err);
				if (ENQUEUE_DEBUG_NAME(0, pending_func))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: CH%2d Failed to Set EnableIdr, err 0x%X.\n\033[0m",
								 pending_func, 0x6f8, channel, err);
				goto pending_failed;
			}
			state[0x112] = 0;
		}

		err = 0;
		if (state[9]) {
			err = MHAL_VENC_SetParam(chn, 0x80030004, state + 0x1c8);
			if (err) {
				if (ENQUEUE_DEBUG_NAME(0, pending_func))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to temp STREAM on at ch%2d err:%X\n\033[0m",
								 pending_func, 0x705, channel, err);
				goto pending_failed;
			}
			for (i = 0; i < 8; i++) {
				err = _MI_VENC_SetRoiCfg(chn, i);
				if (err)
					break;
			}
		}
		goto pending_done;

pending_failed:
		err = 0xa002201f;
pending_done:
		state[0x1ac] = 0;
		if (err) {
			if (ENQUEUE_DEBUG(0))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn[%u] _MI_VENC_ApplyPendingParam err\n\033[0m",
							 func, 0xc00, channel);
			goto drop;
		}
	}

	if (state[0x1ae]) {
		err = _MI_VENC_SetRcParam(chn, (u32 *)(state + 0x178));
		state[0x1ae] = 0;
		if (err) {
			if (ENQUEUE_DEBUG(0))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn[%u] _MI_VENC_SetRcParam err\n\033[0m",
							 func, 0xc0a, channel);
			goto drop;
		}
	}

	mi_venc_RecSwStart(*(u8 **)(state + 0x2c) + 0x210, 0);
	mi_venc_RecSwEnd(*(u8 **)(state + 0x2c) + 0x210, 0, 0);

	/* The first frame in ring mode. */
	if (*(u32 *)(buf + 0x34) == 1 && !*(u64 *)(state + 0x6e8)) {
		CMDQ_WRITE(0);
		CMDQ_KICK();
	}

	if (MHAL_VENC_EncodeOneFrame(chn, frame)) {
		if (ENQUEUE_DEBUG(0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn[%u] MHAL_VENC_EncodeOneFrame err\n\033[0m",
						 func, 0xc1c, channel);
		goto drop;
	}

	if (*(u32 *)((u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x290)) + *(u32 *)(device + 4) * 0xa4 + 0xa4))
		*(ktime_t *)(state + 0x8f8) = ktime_get_boottime();
	mod_timer((struct timer_list *)(device + 0x2e8), jiffies + 55);

	*(u32 *)(state + 0xfc) = 0;
	++*(u32 *)(state + 0x6f0);
	*(u64 *)(state + 0xd0) = *(u64 *)buf;
	*(u64 *)(state + 0xd8) = *(u64 *)(state + 0x6e8);
	*(u64 *)(state + 0xc8) = 0;
	*(u64 *)(state + 0xe0) = buf[0x14];
	*(u16 *)(state + 0x8a4) = *(u16 *)(frame + 0x1e);
	*(u16 *)(state + 0x8a8) = *(u16 *)(frame + 0x1c);
	*(u16 *)(state + 0x8a6) = *(u16 *)(frame + 0x20);
	*(u64 *)(state + 0x890) = *(u64 *)(frame + 0x28);
	*(u32 *)(state + 0x898) = *(u32 *)(buf + 0x6c);
	*(u32 *)(state + 0x8f0) = *(u32 *)(frame + 0x9c);
	*(u32 *)(state + 0x88c) = 1;
	*(u32 *)(device + 0xb0) |= 1;
	up(sem);
	if (ENQUEUE_DEBUG(3))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", func, 0xc3b);
	return 0;

drop:
	++*(u32 *)(state + 0x6f4);
	up(sem);
	return 3;

busy:
	++*(u32 *)(state + 0x6f8);
	up(sem);
	return 2;
#undef CMDQ_KICK
#undef CMDQ_WRITE
#undef ENQUEUE_DEBUG
#undef ENQUEUE_DEBUG_NAME
}

/*
 * The comments on query[] use the field names of MI_VENC_ChnStat_t from a
 * SigmaStar SDK header, whose ten-word layout matches the ten
 * words written here.
 *
 * Uncertain: the meaning of the ring pool record's first word (2 gives one
 * pack, anything else two) and the names of the channel state fields. The
 * sizes of record and info come from the stack frame (0x34 and 0x90 bytes).
 *
 * The divisor at state + 0x6c8 is not checked for zero in the binary.
 */
u32 MI_VENC_IMPL_Query(int channel, u32 *query)
{
	const char *const func = "MI_VENC_IMPL_Query";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *state;
	struct semaphore *lock;
	u32 record[13];
	u32 info[36];

	if (!query)
		return 0xa0022006;
	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	lock = (struct semaphore *)(state + 0x10);
	down(lock);
	if (!state[8]) {
		up(lock);
		return 0xa0022005;
	}
	if (!*(int **)(state + 0xc0)) {
		up(lock);
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: pstChnRes->hRingPoolHandle == NULL\n\033[0m", func, 0x1a0b);
		return 0xa0022010;
	}
	if (mi_sys_GetChnBufInfo(*(u8 **)(*(u8 **)(state + 0x2c) + 8), channel, (u8 *)info)) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to get ChnBufInfo(stChnBufInfo)\n\033[0m", func, 0x1a12);
		up(lock);
		return 0xa0022010;
	}
	query[2] = *(u32 *)(state + 0x104);		/* u32LeftStreamFrames */
	query[0] = *(u16 *)((u8 *)info + 0x48);		/* u32LeftPics */
	if (!mi_sys_RingPool_GetHeadRecordTimeout(*(int **)(state + 0xc0), (int)record, 0, 0))
		query[4] = record[0] == 2 ? 1 : 2;	/* u32CurPacks */
	else
		query[4] = 0;
	query[6] = 0;					/* u32LeftEncPics */
	query[5] = 0;					/* u32LeftRecvPics */
	query[1] = *(u32 *)(state + 0x1bc);		/* u32LeftStreamBytes */
	/* u32LeftStreamMillisec */
	query[3] = query[2] * *(u32 *)(state + 0x6cc) * 1000 / *(u32 *)(state + 0x6c8);
	/* u32FrmRateNum: both terms use the halfword in each 16-bit half, and
	 * the division by 100 is signed. */
	query[7] = *(u16 *)(state + 0x714) * 0x10001u +
		   (int)(*(u16 *)(state + 0x716) * 0x10001u) / 100;
	query[8] = 0x10001;				/* u32FrmRateDen */
	query[9] = *(u32 *)(state + 0x710);		/* u32BitRate */
	up(lock);
	return 0;
}

u32 MI_VENC_IMPL_SetChnAttr(int channel, u32 *attr)
{
 u8 *state;
 struct semaphore *sem;
 u32 copy[10], result;
 const char *const func = "MI_VENC_IMPL_SetChnAttr";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 if (!attr) return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) { result = 0xa0022005; goto out; }
 memcpy(copy, attr, sizeof(copy));
 if (attr[0] == 2 || attr[0] == 3) {
  copy[6] = *(u32 *)(state + 0x144);
  copy[7] = *(u32 *)(state + 0x148);
 } else if (attr[0] == 4) {
  copy[5] = *(u32 *)(state + 0x140);
  copy[6] = *(u32 *)(state + 0x144);
 } else { result = 0xa0022008; goto out; }
 if (memcmp(copy, state + 300, 0x28)) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: stVeAttr allows only PicWidth/PicHeight change\n\033[0m", func, 0x1a6b);
  result = 0xa0022003;
  goto out;
 }
 result = _MI_VENC_ValidateResolution(attr, *(u8 **)(state + 0x2c));
 if (result) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid Video resolution\n\033[0m", func, 0x1a73);
  goto out;
 }
 memcpy(state + 300, attr, 0x4c);
 ++*(u32 *)(state + 0x880);
 state[0x1ac] = 1;
 state[0x1ad] = 1;
out:
 up(sem);
 return result;
}

u32 MI_VENC_IMPL_GetChnAttr(int channel, void *attr)
{
    u8 *state;
    struct semaphore *lock;

    if (!attr)
        return 0xa0022006;
    /* Vendor bug, fixed: negative channels passed this signed test. */
    if ((u32)channel > 0xf)
        return 0xa0022002;
    state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
    lock = (struct semaphore *)(state + 0x10);
    down(lock);
    if (!state[8]) {
        up(lock);
        return 0xa0022005;
    }
    memcpy(attr, state + 300, 0x4c);
    up(lock);
    return 0;
}

/*
 * The field names in the comments come from MI_VENC_Stream_t and
 * MI_VENC_Pack_t in a SigmaStar SDK header. The offsets written
 * here fit that layout: a 0x88-byte pack with u32Len at 0xc, and the codec
 * information at word 4 of the stream.
 *
 * state + 0x570 is a ring of eight 16-byte entries that
 * _MI_VENC_ProcessTaskDone fills: a 64-bit PTS, then one word from the encoder
 * result. 0x5f0 is its read index and 0x5f4 its write index.
 *
 * The binary ignores the timeout that the ioctl passes in r2.
 *
 * The module type goes into stream[14] last, over the u32UpdateAttrCnt just
 * stored for H.265. That is how _MI_VENC_ParseNalu() learns the codec, here and
 * in libmi_venc.so, so it has to stay.
 *
 * Uncertain: the meaning of the entry's third word, which is only known to land
 * in eRefType, and whether this driver version's stream layout is exactly the
 * header's.
 */
int MI_VENC_IMPL_GetStream(u32 channel, u32 *stream, u32 timeout)
{
	const char *const func = "MI_VENC_IMPL_GetStream";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *state;
	struct semaphore *lock;
	u32 pack[34];
	u32 frame[4];
	u32 *entry;
	u32 index;

	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	lock = (struct semaphore *)(state + 0x10);
	down(lock);
	if (!state[8]) {
		up(lock);
		return 0xa0022005;
	}
	if (!stream) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0x1ab7, "pstStream == NULL");
		BUG();
	}

	/* Vendor bug, fixed: a failed copy was ignored, and the frame taken. */
	if (copy_from_user(pack, (const void __user *)stream[0], sizeof(pack))) {
		up(lock);
		return 0xa0022003;
	}

	memset(frame, 0, sizeof(frame));
	index = *(u32 *)(state + 0x5f0);
	if (index == *(u32 *)(state + 0x5f4)) {
		if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: get stream too fast, tmp:%d\n\033[0m", func, 0x1ad9, index);
	} else {
		entry = (u32 *)(state + 0x570 + index * 0x10);
		frame[0] = entry[0];
		frame[1] = entry[1];
		frame[2] = entry[2];
		frame[3] = entry[3];
		entry[0] = 0;
		entry[1] = 0;
		*(u32 *)(state + 0x5f0) = (index + 1) & 7;
	}

	switch (*(u32 *)(state + 0x12c)) {
	case 2:		/* H.264 */
		stream[15] = frame[2];			/* eRefType */
		stream[16] = *(u32 *)(state + 0x880);	/* u32UpdateAttrCnt */
		break;
	case 3:		/* H.265 */
		stream[13] = frame[2];			/* eRefType */
		stream[14] = *(u32 *)(state + 0x880);	/* u32UpdateAttrCnt */
		break;
	case 4:		/* JPEG */
		stream[5] = *(u32 *)(state + 0x880);	/* u32UpdateAttrCnt */
		break;
	case 5:
		break;
	default:
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unknown channel module type %d\n\033[0m", func, 0x1af5, *(u32 *)(state + 0x12c));
		up(lock);
		return 0xa0022007;
	}

	stream[14] = *(u32 *)(state + 0x12c);
	atomic_inc((atomic_t *)(state + 0x10c));
	*(u32 *)(state + 0x1bc) -= pack[3];	/* u32Len */
	up(lock);
	return 0;
}

int MI_VENC_IMPL_ReleaseStream(u32 channel, u32 *stream)
{
 const char *const func = "MI_VENC_IMPL_ReleaseStream";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *lock;
 atomic_t *refcount;

 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 lock = (struct semaphore *)(state + 0x10);
 down(lock);
 if (!state[8]) {
  up(lock);
  return 0xa0022005;
 }
 if (!stream) {
  printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0x1b1d, "pstStream == NULL");
  BUG();
 }
 refcount = (atomic_t *)(state + 0x10c);
 if (!atomic_read(refcount)) {
  if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: pstRingPoolInfo->refCnt:%d\n\033[0m", func, 0x1b21, 0);
  up(lock);
  return 0xa002200d;
 }
 atomic_dec(refcount);
 up(lock);
 return 0;
}

/*
 * Uncertain: the names of the channel state fields. Only their offsets are
 * known: +0x12c is compared as a codec type, +0x114 is the lazily allocated
 * user data buffer and +0x118 the length stored with it.
 *
 * Vendor bugs, fixed:
 * - the kmalloc failure path returned without releasing the channel semaphore;
 * - a failed copy_from_user was ignored. The uncopied tail is zeroed, the full
 *   length was stored and 0 returned.
 */
int MI_VENC_IMPL_InsertUserData(u32 channel, u32 data, u32 length)
{
	const char *const func = "MI_VENC_IMPL_InsertUserData";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *state;
	struct semaphore *lock;
	unsigned long not_copied;

	if (length > 0x400)
		return 0xa0022003;
	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	lock = (struct semaphore *)(state + 0x10);
	down(lock);
	if (!state[8]) {
		up(lock);
		return 0xa0022005;
	}
	if (*(u32 *)(state + 0x12c) - 2 > 1) {
		up(lock);
		return 0xa0022008;
	}
	if (!*(void **)(state + 0x114)) {
		*(void **)(state + 0x114) = kmalloc(0x400, GFP_KERNEL);
		if (!*(void **)(state + 0x114)) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: kmalloc fail\n\033[0m", func, 0x1b53);
			up(lock);
			return 0xa002200d;
		}
	}
	not_copied = copy_from_user(*(void **)(state + 0x114), (const void __user *)data, length);
	if (not_copied) {
		*(u32 *)(state + 0x118) = 0;
		up(lock);
		return 0xa0022003;
	}
	*(u32 *)(state + 0x118) = length;
	up(lock);
	return 0;
}

u32 MI_VENC_IMPL_SetMaxStreamCnt(int channel, u32 max_stream_count)
{
    u8 *channel_state;
    struct semaphore *lock;

    /* Vendor bug, fixed: negative channels passed this signed test. */
    if ((u32)channel >= 0x10)
        return 0xa0022002;
    /* Vendor bug, fixed: only the function for other modules checked this. */
    if (max_stream_count < 2)
        return 0xa0022003;
    channel_state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
    lock = (struct semaphore *)(channel_state + 0x10);
    down(lock);
    if (!channel_state[8]) {
        up(lock);
        return 0xa0022005;
    }
    *(u32 *)(channel_state + 0x108) = max_stream_count;
    up(lock);
    return 0;
}

u32 MI_VENC_IMPL_GetMaxStreamCnt(int channel, u32 *count)
{
	u8 *state;
	struct semaphore *lock;

	if (!count)
		return 0xa0022006;
	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	lock = (struct semaphore *)(state + 0x10);
	down(lock);
	if (!state[8]) {
		up(lock);
		return 0xa0022005;
	}
	*count = *(u32 *)(state + 0x108);
	up(lock);
	return 0;
}

int MI_VENC_IMPL_RequestIdr(u32 channel, u8 enable)
{
	u8 *state;
	struct semaphore *sem;
	u32 unread = 0;
	int result;

	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	if (!state[8]) {
		result = 0xa0022005;
	} else if (!state[9]) {
		result = 0xa0022013;
	} else if (*(u32 *)(state + 0x12c) - 2 >= 2) {
		result = 0xa0022008;
	} else {
		state[0x113] = enable;
		state[0x110] = 1;
		if (enable) {
			do {
				mi_sys_Ringpool_GetRecordUnreadNum(*(void **)(state + 0xc0), 0, &unread);
				if (!unread)
					break;
				/* The finished release implementation does not read arg3. */
			} while (!mi_sys_RingPool_ReleaseTailRecord(*(int **)(state + 0xc0), 0, 0));
			memset(state + 0x570, 0, 0x80);
			*(u32 *)(state + 0x5f0) = 0;
			*(u32 *)(state + 0x5f4) = 0;
		}
		result = 0;
	}
	up(sem);
	return result;
}

int MI_VENC_IMPL_EnableIdr(int channel, u8 enable)
{
	const char *const func_name = "MI_VENC_IMPL_EnableIdr";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *state;
	struct semaphore *lock;

	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	lock = (struct semaphore *)(state + 0x10);
	down(lock);
	if (state[8]) {
		state[0x111] = enable;
		state[0x112] = 1;
		up(lock);
		return 0;
	}
	if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Ch%2d was not created.\n\033[0m",
					 func_name, 0x1bd1, channel);
	up(lock);
	return 0xa0022005;
}

u32 MI_VENC_IMPL_SetH264IdrPicId(u32 channel, void *id)
{
	return 0xa0022008;
}

u32 MI_VENC_IMPL_GetH264IdrPicId(u32 channel, void *id)
{
	return 0xa0022008;
}

/*
 * Returns the poll fd of a channel, kept at state + 0x8ac with its poll object at
 * state + 0x8cc. MI_COMMON_GetPollNamedFd leaves the word at +0x30 of the object
 * to its caller; it holds the tgid the fd belongs to.
 *
 * Vendor bug, fixed: a process that exited, or closed the fd, without
 * MI_VENC_CloseFd() left the number on the channel. Every later caller got it,
 * although it is not open in that process or is some other file. The object is now
 * dropped and a new fd made. While another running process has the fd open the
 * result is 0xa0022012, like that of MI_SYS_IMPL_GetFd(); the ioctl fails then.
 */
int MI_VENC_IMPL_GetFd(u32 channel)
{
 u8 *state;
 struct semaphore *lock, *poll_lock;
 int fd;
 u8 *poll;
 const char *name = "MI_VENC_IMPL_GetFd";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel >= 16)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 lock = (struct semaphore *)(state + 0x10);
 down(lock);
 poll = *(u8 **)(state + 0x8cc);
 if (poll) {
  struct file *open_file = fget(*(int *)(state + 0x8ac));
  bool ours = open_file && open_file->private_data == poll;
  bool busy;

  if (open_file)
   fput(open_file);
  rcu_read_lock();
  busy = !ours && *(struct file **)(poll + 0x1c) &&
         *(pid_t *)(poll + 0x30) != current->tgid &&
         pid_task(find_vpid(*(pid_t *)(poll + 0x30)), PIDTYPE_PID);
  rcu_read_unlock();
  if (busy) {
   up(lock);
   return 0xa0022012;
  }
  /* _MI_VENC_IMPL_ReleaseFd clears both words of the channel. */
  if (!ours)
   MI_COMMON_PollRelease((int *)&poll);
 }
 if (*(int *)(state + 0x8ac) < 0) {
  poll_lock = (struct semaphore *)(state + 0x8b0);
  down(poll_lock);
  MI_COMMON_GetPollNamedFd((u8 **)(state + 0x8cc), _MI_VENC_IMPL_PollFdState, (u32)_MI_VENC_IMPL_ReleaseFd, "venc_poll", (int *)(state + 0x8ac));
  /* Vendor bug, fixed: without a free fd there is no poll object. */
  poll = *(u8 **)(state + 0x8cc);
  if (poll) {
   *(u8 **)poll = state + 8;
   *(pid_t *)(poll + 0x30) = current->tgid;
  }
  up(poll_lock);
 }
 fd = *(int *)(state + 0x8ac);
 if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch%2d s32Fd = %d\n\033[0m", name, 0x1bfa, channel, fd);
 up(lock);
 return fd;
}

/*
 * Drops the channel's reference on its poll file (state + 0x8cc). The fd at
 * state + 0x8ac is only tested here: it and the poll pointer are cleared by
 * _MI_VENC_IMPL_ReleaseFd, which MI_VENC_IMPL_GetFd registers with the poll file
 * as its release callback. The PollRelease status is ignored.
 *
 * Both logs pass the constant -1 as s32Fd, not the stored fd.
 *
 * Uncertain: the r1 and r2 pushed on entry are taken as stack padding, as they
 * are never read and both callers pass only the channel.
 */
int MI_VENC_IMPL_CloseFd(u32 channel)
{
	const char *const func = "MI_VENC_IMPL_CloseFd";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *state;
	struct semaphore *lock;

	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;

	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	lock = (struct semaphore *)(state + 0x10);
	down(lock);

	if (*(int *)(state + 0x8ac) < 0) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Ch%2d s32Fd = %d\n\033[0m",
						 func, 0x1c0d, channel, -1);
		up(lock);
		return 0xa0022013;
	}

	if (*(int *)(state + 0x8cc))
		MI_COMMON_PollRelease((int *)(state + 0x8cc));

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ch%2d s32Fd = %d\n\033[0m",
					 func, 0x1c15, channel, -1);
	up(lock);
	return 0;
}

/*
 * Returns the status of the last teardown call made, not the first failure:
 * each StopRecvPic/DestroyChn/DestroyDevice call overwrites it, and a device
 * whose "created" byte is still set ends with the UnRegisterDev status alone.
 *
 * Vendor bugs, fixed: the slot index was passed to MI_VENC_IMPL_CloseFd instead
 * of the channel id. channels[slot] was read again to report a channel that
 * could not be destroyed, but MI_VENC_IMPL_DestroyChn clears that slot before it
 * can fail.
 *
 * Uncertain: the names of the device fields. +0xd0 is taken as the IRQ numbers
 * and +0xb4 as the per-codec device handles from the calls that consume them.
 * What the timer at +0x2e8 does, and why 10000 marks an unused IRQ, is unknown.
 */
int _MI_VENC_DestroyDevice(u32 dev_id)
{
	const char *const func = "_MI_VENC_DestroyDevice";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *device = ((u8 *)((char *)mi_venc_bss + 0x458)) + 0x9088 + dev_id * 0x300;
	u8 **channels = (u8 **)(device + 0x8c);
	u32 *irqs = (u32 *)(device + 0xd0);
	void **codec_devices = (void **)(device + 0xb4);
	u32 codec_dev_id;
	int attempt, slot, codec_type;
	int result = 0;
	bool retry;

	if (!*(void **)(device + 8) || !device[0])
		return 0;

	for (attempt = 0; attempt < 4; attempt++) {
		retry = false;
		for (slot = 0; slot < 8; slot++) {
			u8 *channel = channels[slot];

			if (!channel)
				continue;

			if (channel[1]) {
				if (MI_DEVICE_GetDebugLevel() > 1 ||
				    MI_DEVICE_IsDebugFuncMatch(func) ||
				    MI_DEVICE_IsDebugFileMatch(file))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: CH%d is still running!\n\033[0m",
								 func, 0x157b, *(u32 *)(channels[slot] + 4));
				result = MI_VENC_IMPL_StopRecvPic(*(u32 *)(channels[slot] + 4));
				if (result) {
					retry = true;
					if (MI_DEVICE_GetDebugLevel() ||
					    MI_DEVICE_IsDebugFuncMatch(func) ||
					    MI_DEVICE_IsDebugFileMatch(file))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to stop ch%d\n\033[0m",
									 func, 0x157f, *(u32 *)(channels[slot] + 4));
				}
			}

			if (channels[slot][0]) {
				if (MI_DEVICE_GetDebugLevel() > 1 ||
				    MI_DEVICE_IsDebugFuncMatch(func) ||
				    MI_DEVICE_IsDebugFileMatch(file))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: CH%d is still created!\n\033[0m",
								 func, 0x1585, *(u32 *)(channels[slot] + 4));
				result = MI_VENC_IMPL_DestroyChn(*(u32 *)(channels[slot] + 4));
				if (result) {
					retry = true;
					if (MI_DEVICE_GetDebugLevel() ||
					    MI_DEVICE_IsDebugFuncMatch(func) ||
					    MI_DEVICE_IsDebugFileMatch(file))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to destroy ch%d\n\033[0m",
									 func, 0x1589, *(u32 *)(channel + 4));
				}
			}

			if (*(int *)(channel + 0x8a4) >= 0 ||
			    *(void **)(channel + 0x8c4)) {
				if (MI_DEVICE_GetDebugLevel() ||
				    MI_DEVICE_IsDebugFuncMatch(func) ||
				    MI_DEVICE_IsDebugFileMatch(file))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: you need call MI_VENC_CloseFd for (Chn:%d Fd:%d pstPollFile:%p) before Deinit!!! \n\033[0m",
								 func, 0x1590, slot, *(int *)(channel + 0x8a4),
								 *(void **)(channel + 0x8c4));
				MI_VENC_IMPL_CloseFd(*(u32 *)(channel + 4));
			}
		}

		if (!retry)
			break;
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Sleep 1000\n\033[0m",
						 func, 0x159d);
		msleep(1000);
	}

	/* Stock ignores lookup status and reuses the same output slot. */
	for (codec_type = 0; codec_type < 3; codec_type++) {
		_MI_VENC_GetDevIdByCodecType(codec_type, &codec_dev_id);
		if (codec_dev_id == dev_id && irqs[codec_type] != 10000) {
			MI_VENC_FreeIrq(irqs[codec_type], device + 0xc + codec_type * 4);
			irqs[codec_type] = 0;
		}
	}

	for (codec_type = 0; codec_type < 3; codec_type++) {
		_MI_VENC_GetDevIdByCodecType(codec_type, &codec_dev_id);
		if (codec_dev_id != dev_id || !codec_devices[codec_type])
			continue;
		result = MHAL_VENC_DestroyDevice(device, codec_type);
		if (result && (MI_DEVICE_GetDebugLevel() ||
			       MI_DEVICE_IsDebugFuncMatch(func) ||
			       MI_DEVICE_IsDebugFileMatch(file)))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to destroy device type:d%d %X\n\033[0m",
						 func, 0x15bb, codec_type, result);
		codec_devices[codec_type] = NULL;
	}

	if (device[0]) {
		del_timer((struct timer_list *)(device + 0x2e8));
		result = mi_sys_UnRegisterDev(*(void **)(device + 8));
		if (result) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: mi_sys_UnRegisterDev :d%d %X\n\033[0m",
							 func, 0x15ca, dev_id, result);
			result = 0xa0022001;
		}
		device[0] = 0;
	}
	return result;
}

void MI_VENC_IMPL_Init(void)
{
	const char *const func = "MI_VENC_IMPL_Init";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	/*
	 * Three 0x1c-byte platform entries: a name pointer followed by three
	 * { codec type, device id } pairs. Codec type 3 ends the list.
	 */
	const u8 *platforms = (const u8 *)mi_venc_rodata_0a70;
	const u8 *entry;
	const char *platform;
	u8 *command;
	int i, dev;

	if (((u8 *)((char *)mi_venc_bss + 0x458))[0]) {
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Already Initialized.\n\033[0m",
						 func, 0x1515);
		return;
	}

	memset(((u8 *)((char *)mi_venc_bss + 0x458)), 0, 0x9688);

	for (i = 0; i < 16; i++) {
		u8 *state = ((u8 *)((char *)mi_venc_bss + 0x458)) + i * 0x908;

		sema_init((struct semaphore *)(state + 0x10), 1);
		sema_init((struct semaphore *)(state + 0x8b0), 1);
		*(int *)(state + 0x8ac) = -1;
		*(void **)(state + 0x8cc) = NULL;
	}

	platform = Chip_Get_Platform_Name();
	for (i = 0; i < 3; i++) {
		if (!strcmp(*(const char *const *)(platforms + i * 0x1c),
			    platform))
			break;
	}
	if (i == 3) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: This platform is not supported, %s\n\033[0m",
						 func, 0x1527, platform);
		return;
	}
	(*(u32 *)((char *)mi_venc_bss + 0x9ae0)) = i;

	entry = platforms + i * 0x1c;
	for (dev = 0; dev < 3; dev++) {
		int codec_type = *(const int *)(entry + dev * 8 + 4);

		if (codec_type == 3)
			break;
		MI_COMMON_Print("create dev:%d\n", codec_type);
		if (_MI_VENC_CreateDevice(*(const u32 *)(entry + dev * 8 + 8),
					  codec_type)) {
			/* Stock prints the codec type as the DEV number. */
			if (MI_DEVICE_GetDebugLevel() ||
			    MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to Create DEV%d.\n\033[0m",
							 func, 0x1532,
							 codec_type);
			goto error;
		}
	}

	/* 16-byte records: name, u8 argument, handler, back pointer slot. */
	for (command = ((u8 *)((char *)&mi_venc_data + 0x3dc)); command != ((u8 *)((char *)&mi_venc_data + 0x3dc)) + 0xe0;
	     command += 0x10) {
		for (dev = 0; dev < 2; dev++) {
			void **slot;

			mi_sys_RegistCommand(*(const char **)command,
					     command[4],
					     *(void **)(command + 8),
					     *(void **)(((u8 *)((char *)mi_venc_bss + 0x458)) + 0x9090 +
							dev * 0x300));
			slot = *(void ***)(command + 0xc);
			if (slot)
				*slot = command;
		}
	}
	((u8 *)((char *)mi_venc_bss + 0x458))[0] = 1;
	return;

error:
	/*
	 * Stock walks the whole list, not only the created devices, stops at
	 * the first destroy failure and reuses the "Create" message for it.
	 */
	for (dev = 0; dev < 3; dev++) {
		if (*(const int *)(platforms + (*(u32 *)((char *)mi_venc_bss + 0x9ae0)) * 0x1c + dev * 8 + 4) == 3)
			break;
		if (_MI_VENC_DestroyDevice(*(const u32 *)(platforms + (*(u32 *)((char *)mi_venc_bss + 0x9ae0)) * 0x1c + dev * 8 + 8))) {
			if (MI_DEVICE_GetDebugLevel() ||
			    MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to Create DEV%d.\n\033[0m",
							 func, 0x1559,
							 *(const int *)(platforms + (*(u32 *)((char *)mi_venc_bss + 0x9ae0)) * 0x1c + dev * 8 + 4));
			break;
		}
	}
	((u8 *)((char *)mi_venc_bss + 0x458))[0] = 0;
}

/*
 * Destroys the devices of the platform MI_VENC_IMPL_Init() selected, stops at
 * the first failure and clears the "initialized" byte either way.
 *
 * Stock returns void: r0 holds the leftover of the last log helper on every
 * path, and the only caller, mi_venc_process_exit(), ignores it.
 *
 * As in MI_VENC_IMPL_Init(), stock reuses the "Unable to Create" message for a
 * destroy failure and prints the codec type as the DEV number. A device id
 * shared by several codec types is destroyed once per entry.
 *
 * Uncertain: only the names. The { codec type, device id } reading of the
 * platform table is inherited from MI_VENC_IMPL_Init().
 */
void MI_VENC_IMPL_DeInit(void)
{
	const char *const func = "MI_VENC_IMPL_DeInit";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	/*
	 * Three 0x1c-byte platform entries: a name pointer followed by three
	 * { codec type, device id } pairs. Codec type 3 ends the list.
	 */
	const u8 *platforms = (const u8 *)mi_venc_rodata_0a70;
	int result = 0;
	int dev;

	if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m",
					 func, 0x15d8);

	for (dev = 0; dev < 3; dev++) {
		if (*(const int *)(platforms + (*(u32 *)((char *)mi_venc_bss + 0x9ae0)) * 0x1c + dev * 8 + 4) == 3)
			break;
		result = _MI_VENC_DestroyDevice(*(const u32 *)(platforms + (*(u32 *)((char *)mi_venc_bss + 0x9ae0)) * 0x1c + dev * 8 + 8));
		if (result) {
			if (MI_DEVICE_GetDebugLevel() ||
			    MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to Create DEV%d.\n\033[0m",
							 func, 0x15e1,
							 *(const int *)(platforms + (*(u32 *)((char *)mi_venc_bss + 0x9ae0)) * 0x1c + dev * 8 + 4));
			break;
		}
	}

	((u8 *)((char *)mi_venc_bss + 0x458))[0] = 0;

	if (result) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] err:0x%X\n\033[0m",
						 func, 0x15eb, result);
		return;
	}

	if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 func, 0x15e9);
}

int MI_VENC_IMPL_GetRingPoolHandle(int channel, int *handle)
{
	const char *const func = "MI_VENC_IMPL_GetRingPoolHandle";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *state;
	struct semaphore *sem;
	int result;

	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;
	if (!handle)
		return 0xa0022006;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	if (!state[8]) {
		if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Ch%2d was not created.\n\033[0m", func, 0x1c29, channel);
		result = 0xa0022005;
	} else {
		*handle = *(int *)(state + 0xc0);
		if (!*handle) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: ring pool handle is NULL\n\033[0m", func, 0x1c31);
			result = 0xa0022006;
		} else {
			result = 0;
		}
	}
	up(sem);
	return result;
}

u32 MI_VENC_IMPL_SetRoiCfg(int channel, u32 *config)
{
 u8 *state, *roi;
 struct semaphore *sem;
 u32 type, mask, result;
 const char *const func = "MI_VENC_IMPL_SetRoiCfg";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) { result = 0xa0022005; goto out; }
 if (!state[9]) { result = 0xa0022009; goto out; }
 result = 0xa0022003;
 if (config[0] >= 8) goto out;
 type = *(u32 *)(state + 300);
 if (type != 2 && type != 3) { result = 0xa0022008; goto out; }
 mask = type == 2 ? 15 : 31;
 /* The stock code accepts the rectangle if any one member is aligned. */
 if ((config[4] & mask) && (config[3] & mask) && (config[5] & mask) && (config[6] & mask)) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)) {
   if (type == 2)
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: All members in H.264 ROI RECT must be 16-aligned\n\033[0m", func, 0x1c5e);
   else
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: All members in H.265 ROI RECT must be 32-aligned\n\033[0m", func, 0x1c6a);
  }
  goto out;
 }
 roi = state + 0x2a0 + config[0] * 0x28;
 memset(roi, 0, 0x28);
 *(u32 *)(roi + 0) = 0x28;
 *(u32 *)(roi + 4) = 2;
 *(u32 *)(roi + 12) = config[0];
 roi[16] = ((u8 *)config)[4];
 roi[17] = ((u8 *)config)[5];
 *(u32 *)(roi + 20) = config[2];
 *(u32 *)(roi + 24) = config[3];
 *(u32 *)(roi + 28) = config[4];
 *(u32 *)(roi + 32) = config[5];
 *(u32 *)(roi + 36) = config[6];
 result = state[9] ? _MI_VENC_SetRoiCfg(state + 8, config[0]) : 0;
out:
 up(sem);
 return result;
}

int MI_VENC_IMPL_GetRoiCfg(u32 channel, u32 index, u32 *args)
{
 const char *const func = "MI_VENC_IMPL_GetRoiCfg";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 value[40], *state, *src; u32 param, result; struct semaphore *sem;
 if (!args) return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10); down(sem);
 if (!state[8]) { up(sem); return 0xa0022005; }
 if (index >= 8) { up(sem); return 0xa0022003; }
 if (!state[9]) {
  args[0] = index; src = state + 0x2b0 + index * 0x28;
 } else {
  memset(value, 0, sizeof(value));
  *(u32 *)(value + 0) = 0x28; *(u32 *)(value + 4) = 2; *(u32 *)(value + 12) = index;
  param = *(u32 *)(state + 0x12c) == 2 ? 0x8000000b :
          *(u32 *)(state + 0x12c) == 3 ? 0x80010009 : 0x80030009;
  result = MHAL_VENC_GetParam(state + 8, param, value);
  if (result) {
   if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x1cb7, result);
   up(sem); return 0xa002201f;
  }
  args[0] = *(u32 *)(value + 12); src = value + 16;
 }
 ((u8 *)args)[4] = src[0]; ((u8 *)args)[5] = src[1];
 args[2] = *(u32 *)(src + 4); args[3] = *(u32 *)(src + 8);
 args[4] = *(u32 *)(src + 12); args[5] = *(u32 *)(src + 16); args[6] = *(u32 *)(src + 20);
 up(sem); return 0;
}

int MI_VENC_IMPL_SetRoiBgFrameRate(u32 channel, u32 *args)
{
 const char *const func = "MI_VENC_IMPL_SetRoiBgFrameRate";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 union { u32 words[10]; u8 bytes[40]; } roi;
 u8 *state;
 struct semaphore *sem;
 u32 result, type, param;
 if (!args) return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 result = _MI_VENC_GetRoiCfg(state + 8, roi.words);
 if (result) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to get RoiCfg %X\n\033[0m", func, 0x1cea, result);
  up(sem); return result;
 }
 if (!state[9]) { up(sem); return 0xa0022009; }
 type = *(u32 *)(state + 0x12c);
 if (type == 2) param = 0x8000000b;
 else if (type == 3) param = 0x80010009;
 else {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Only H.264/H.265 are supported.\n\033[0m", func, 0x1cfe);
  up(sem); return 0xa0022009;
 }
 roi.words[5] = args[0]; roi.words[6] = args[1];
 result = MHAL_VENC_SetParam(state + 8, param, roi.words);
 if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x1d07, result);
 up(sem);
 return result ? 0xa002201f : 0;
}

u32 MI_VENC_IMPL_GetRoiBgFrameRate(int channel, u32 *rate)
{
	const char *const func = "MI_VENC_IMPL_GetRoiBgFrameRate";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	/* ROI settings: a byte view gives the stack guard. */
	union {
		u32 words[10];
		u8 bytes[10 * 4];
	} config_buf;
	u32 *config = config_buf.words;
	u8 *state;
	struct semaphore *sem;
	u32 result;

	if (!rate)
		return 0xa0022006;
	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel >= 16)
		return 0xa0022002;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	result = _MI_VENC_GetRoiCfg(state + 8, config);
	if (!result) {
		rate[0] = config[5];
		rate[1] = config[6];
	} else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)) {
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unable to get RoiCfg %X\n\033[0m", func, 0x1d24, result);
	}
	up(sem);
	return result;
}

/*
 * Uncertain: the field names of the slice split settings. The binary reads one
 * byte at +0 and one word at +4.
 *
 * `args` is not checked for NULL (MI_VENC_IMPL_GetH264SliceSplit does check
 * its pointer), as in the binary.
 */
int MI_VENC_IMPL_SetH264SliceSplit(u32 channel, u32 *args)
{
	const char *const func = "MI_VENC_IMPL_SetH264SliceSplit";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *state;
	struct semaphore *sem;
	u32 value[4], result;

	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	if (!state[8]) {
		up(sem);
		return 0xa0022005;
	}
	memset(value, 0, sizeof(value));
	value[0] = 0x10;
	value[1] = 1;
	*(u8 *)&value[2] = *(u8 *)args;
	value[3] = args[1];
	result = MHAL_VENC_SetParam(state + 8, 0x80000009, value);
	if (result) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x1d49, result);
		up(sem);
		return 0xa002201f;
	}
	up(sem);
	return 0;
}

u32 MI_VENC_IMPL_GetH264SliceSplit(int channel, u8 *split)
{
 const char *const func = "MI_VENC_IMPL_GetH264SliceSplit";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[4], result;
 if (!split) return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x10;
 value[1] = 1;
 result = MHAL_VENC_GetParam(state + 8, 0x80000009, value);
 if (!result) {
  split[0] = value[2];
  *(u32 *)(split + 4) = value[3];
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)) {
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x1d6d, result);
 }
 up(sem);
 return result ? 0xa002201f : 0;
}

u32 MI_VENC_IMPL_SetH264InterPred(int channel, u32 *input)
{
 const char *const func = "MI_VENC_IMPL_SetH264InterPred";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[6], result;
 int i;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) { up(sem); return 0xa0022005; }
 memset(value, 0, sizeof(value));
 value[0] = 0x18; value[1] = 1;
 value[2] = input[0]; value[3] = input[1];
 for (i = 0; i < 8; i++) ((u8 *)value)[16 + i] = ((u8 *)input)[8 + i];
 result = MHAL_VENC_SetParam(state + 8, 0x80000008, value);
 if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x1d9b, result);
 up(sem);
 return result ? 0xa002201f : 0;
}

u32 MI_VENC_IMPL_GetH264InterPred(int channel, u8 *pred)
{
 const char *const func = "MI_VENC_IMPL_GetH264InterPred";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[6], result;
 if (!pred) return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x18;
 value[1] = 1;
 result = MHAL_VENC_GetParam(state + 8, 0x80000008, value);
 if (!result) {
  *(u32 *)pred = value[2];
  *(u32 *)(pred + 4) = value[3];
  pred[8] = ((u8 *)value)[16];
  pred[9] = ((u8 *)value)[17];
  pred[10] = ((u8 *)value)[18];
  pred[11] = ((u8 *)value)[19];
  pred[12] = ((u8 *)value)[20];
  pred[13] = ((u8 *)value)[21];
  pred[14] = ((u8 *)value)[22];
  pred[15] = ((u8 *)value)[23];
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)) {
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x1dbf, result);
 }
 up(sem);
 return result ? 0xa002201f : 0;
}

u32 MI_VENC_IMPL_SetH264IntraPred(int channel, u8 *pred)
{
 const char *const func = "MI_VENC_IMPL_SetH264IntraPred";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state, *bytes;
 struct semaphore *sem;
 u32 value[6], result;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x18;
 value[1] = 1;
 bytes = (u8 *)value;
 bytes[8] = pred[0];
 bytes[9] = pred[1];
 bytes[10] = pred[2];
 bytes[11] = pred[3];
 value[3] = *(u32 *)(pred + 4);
 value[4] = *(u32 *)(pred + 8);
 bytes[20] = pred[12];
 result = MHAL_VENC_SetParam(state + 8, 0x80000007, value);
 if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x1df2, result);
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_GetH264IntraPred(u32 channel, u32 *pred)
{
 const char *const func = "MI_VENC_IMPL_GetH264IntraPred";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[6], result;
 if (!pred)
  return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x18;
 value[1] = 1;
 result = MHAL_VENC_GetParam(state + 8, 0x80000007, value);
 if (!result) {
  ((u8 *)pred)[0] = ((u8 *)value)[8];
  ((u8 *)pred)[1] = ((u8 *)value)[9];
  ((u8 *)pred)[2] = ((u8 *)value)[10];
  ((u8 *)pred)[3] = ((u8 *)value)[11];
  pred[1] = value[3];
  pred[2] = value[4];
  ((u8 *)pred)[12] = ((u8 *)value)[20];
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)) {
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x1e16, result);
 }
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_SetH264Trans(u32 channel, u32 *input)
{
 const char *const func = "MI_VENC_IMPL_SetH264Trans";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[5], result;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x14;
 value[1] = 1;
 value[2] = input[0];
 value[3] = input[1];
 value[4] = input[2];
 result = MHAL_VENC_SetParam(state + 8, 0x80000006, value);
 if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x1e43, result);
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_GetH264Trans(u32 channel, u32 *trans)
{
 const char *const func = "MI_VENC_IMPL_GetH264Trans";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[5], result;
 if (!trans)
  return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x14;
 value[1] = 1;
 result = MHAL_VENC_GetParam(state + 8, 0x80000006, value);
 if (!result) {
  trans[0] = value[2];
  trans[1] = value[3];
  trans[2] = value[4];
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)) {
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x1e68, result);
 }
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_SetH264Entropy(u32 channel, u32 *entropy)
{
 const char *const func = "MI_VENC_IMPL_SetH264Entropy";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[4], result;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x10;
 value[1] = 1;
 value[2] = entropy[0];
 value[3] = entropy[1];
 result = MHAL_VENC_SetParam(state + 8, 0x80000005, value);
 if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x1e90, result);
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_GetH264Entropy(u32 channel, u32 *args)
{
 const char *const func = "MI_VENC_IMPL_GetH264Entropy";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[4], result;
 if (!args)
  return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x10;
 value[1] = 1;
 result = MHAL_VENC_GetParam(state + 8, 0x80000005, value);
 if (!result) {
  args[0] = value[2];
  args[1] = value[3];
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)) {
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x1eb5, result);
 }
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_SetH264Dblk(u32 channel, u32 *args)
{
 const char *const func = "MI_VENC_IMPL_SetH264Dblk";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[5], result;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x14;
 value[1] = 1;
 value[2] = args[0];
 value[3] = args[1];
 value[4] = args[2];
 result = MHAL_VENC_SetParam(state + 8, 0x80000004, value);
 if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x1edd, result);
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_GetH264Dblk(u32 channel, u32 *args)
{
 const char *const func = "MI_VENC_IMPL_GetH264Dblk";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[5], result;
 if (!args)
  return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x14;
 value[1] = 1;
 result = MHAL_VENC_GetParam(state + 8, 0x80000004, value);
 if (!result) {
  args[0] = value[2];
  args[1] = value[3];
  args[2] = value[4];
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)) {
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x1f02, result);
 }
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_SetH264Vui(u32 channel, u32 *vui)
{
	u8 *state, *src = (u8 *)vui;
	struct semaphore *sem;
	int result;

	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	if (!state[8]) {
		result = 0xa0022005;
	} else if (*(int *)(state + 0x12c) != 2) {
		result = 0xa0022008;
	} else {
		memset(state + 0x3e0, 0, 0x70);
		*(u32 *)(state + 0x3e4) = 2;
		*(u32 *)(state + 0x3e0) = 0x70;
		*(u16 *)(state + 0x3ee) = *(u16 *)(src + 6);
		*(u16 *)(state + 0x3ec) = *(u16 *)(src + 4);
		state[0x3e9] = src[1]; state[0x3e8] = src[0];
		state[0x3eb] = src[3]; state[0x3ea] = src[2];
		*(u32 *)(state + 0x3f4) = *(u32 *)(src + 12);
		*(u32 *)(state + 0x3f8) = *(u32 *)(src + 16);
		state[0x3f1] = src[9]; state[0x3f0] = src[8];
		state[0x3fc] = src[20]; state[0x3fd] = src[21];
		state[0x3fe] = src[22]; state[0x3ff] = src[23];
		state[0x400] = src[24]; state[0x401] = src[25];
		state[0x402] = src[26]; state[0x1af] = 1;
		result = 0;
	}
	up(sem);
	return result;
}

int MI_VENC_IMPL_GetH264Vui(u32 channel, u32 *vui)
{
 const char *const func = "MI_VENC_IMPL_GetH264Vui";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u32 value[28], result;
 u8 *state, *src = (u8 *)value, *dst = (u8 *)vui;
 struct semaphore *sem;
 int i;
 if (!vui) return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) { up(sem); return 0xa0022005; }
 memset(value, 0, sizeof(value));
 value[0] = 0x70; value[1] = 2;
 result = MHAL_VENC_GetParam(state + 8, 0x80000003, value);
 if (!result) {
  for (i = 0; i < 10; i++) dst[i] = src[i + 8];
  vui[3] = value[5]; vui[4] = value[6];
  for (i = 20; i < 27; i++) dst[i] = src[i + 8];
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x1f5f, result);
 up(sem);
 return result ? 0xa002201f : 0;
}

/*
 * Copies the caller's two-field slice split setting (a byte at +0 and a word
 * at +4) into the 16-byte MHAL parameter 0x80010008, behind a header of
 * { size, 1 }, under the channel semaphore.
 *
 * Uncertain: the meaning of header word 1. The field names of the setting are
 * not in the binary, so the offsets are kept.
 */
int MI_VENC_IMPL_SetH265SliceSplit(u32 channel, u32 *args)
{
	const char *const func = "MI_VENC_IMPL_SetH265SliceSplit";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *state;
	struct semaphore *sem;
	u32 value[4];
	u32 result;

	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;

	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	if (!state[8]) {
		up(sem);
		return 0xa0022005;
	}

	memset(value, 0, sizeof(value));
	value[0] = sizeof(value);
	value[1] = 1;
	*(u8 *)&value[2] = *(u8 *)args;
	value[3] = args[1];
	result = MHAL_VENC_SetParam(state + 8, 0x80010008, value);
	if (result) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m",
						 func, 0x1f96, result);
		up(sem);
		return 0xa002201f;
	}
	up(sem);
	return 0;
}

u32 MI_VENC_IMPL_GetH265SliceSplit(int channel, u8 *split)
{
 const char *const func = "MI_VENC_IMPL_GetH265SliceSplit";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[4], result;
 if (!split) return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x10;
 value[1] = 1;
 result = MHAL_VENC_GetParam(state + 8, 0x80010008, value);
 if (!result) {
  split[0] = value[2];
  *(u32 *)(split + 4) = value[3];
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)) {
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x1fba, result);
 }
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_SetH265InterPred(u32 channel, u32 *pred)
{
 const char *const func = "MI_VENC_IMPL_SetH265InterPred";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[10], result;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x28;
 value[1] = 1;
 value[2] = pred[0];
 value[3] = pred[1];
 ((u8 *)value)[16] = ((u8 *)pred)[8];
 ((u8 *)value)[17] = ((u8 *)pred)[9];
 ((u8 *)value)[18] = ((u8 *)pred)[10];
 ((u8 *)value)[19] = ((u8 *)pred)[11];
 ((u8 *)value)[20] = ((u8 *)pred)[12];
 ((u8 *)value)[21] = ((u8 *)pred)[13];
 ((u8 *)value)[22] = ((u8 *)pred)[14];
 value[8] = pred[4];
 value[7] = pred[5];
 value[6] = pred[6];
 ((u8 *)value)[36] = ((u8 *)pred)[28];
 result = MHAL_VENC_SetParam(state + 8, 0x80010007, value);
 if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x1feb, result);
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_GetH265InterPred(u32 channel, u32 *pred)
{
 const char *const func = "MI_VENC_IMPL_GetH265InterPred";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[10], result;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x28;
 value[1] = 1;
 result = MHAL_VENC_GetParam(state + 8, 0x80010007, value);
 if (!result) {
  pred[0] = value[2];
  pred[1] = value[3];
  ((u8 *)pred)[8] = ((u8 *)value)[16];
  ((u8 *)pred)[9] = ((u8 *)value)[17];
  ((u8 *)pred)[10] = ((u8 *)value)[18];
  ((u8 *)pred)[11] = ((u8 *)value)[19];
  ((u8 *)pred)[12] = ((u8 *)value)[20];
  ((u8 *)pred)[13] = ((u8 *)value)[21];
  ((u8 *)pred)[14] = ((u8 *)value)[22];
  pred[4] = value[8];
  pred[5] = value[7];
  pred[6] = value[6];
  ((u8 *)pred)[28] = ((u8 *)value)[36];
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)) {
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x200b, result);
 }
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_SetH265IntraPred(u32 channel, u32 *pred)
{
 const char *const func = "MI_VENC_IMPL_SetH265IntraPred";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[6], result;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x18;
 value[1] = 1;
 ((u8 *)value)[8] = ((u8 *)pred)[0];
 ((u8 *)value)[9] = ((u8 *)pred)[1];
 ((u8 *)value)[10] = ((u8 *)pred)[2];
 ((u8 *)value)[11] = ((u8 *)pred)[3];
 value[3] = pred[1];
 value[4] = pred[2];
 value[5] = pred[3];
 result = MHAL_VENC_SetParam(state + 8, 0x80010006, value);
 if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x2041, result);
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_GetH265IntraPred(u32 channel, u32 *pred)
{
 const char *const func = "MI_VENC_IMPL_GetH265IntraPred";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[6], result;
 if (!pred)
  return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x18;
 value[1] = 1;
 result = MHAL_VENC_GetParam(state + 8, 0x80010006, value);
 if (!result) {
  ((u8 *)pred)[0] = ((u8 *)value)[8];
  ((u8 *)pred)[1] = ((u8 *)value)[9];
  ((u8 *)pred)[2] = ((u8 *)value)[10];
  pred[1] = value[3];
  pred[2] = value[4];
  pred[3] = value[5];
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)) {
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x2065, result);
 }
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_SetH265Trans(u32 channel, u32 *trans)
{
 const char *const func = "MI_VENC_IMPL_SetH265Trans";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[7], result;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x1c;
 value[1] = 1;
 value[2] = trans[0];
 value[3] = trans[1];
 value[4] = trans[2];
 value[5] = trans[2];
 value[6] = trans[2];
 result = MHAL_VENC_SetParam(state + 8, 0x80010005, value);
 if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x2092, result);
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_GetH265Trans(u32 channel, u32 *trans)
{
 const char *const func = "MI_VENC_IMPL_GetH265Trans";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[7], result;
 if (!trans)
  return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x1c;
 value[1] = 1;
 result = MHAL_VENC_GetParam(state + 8, 0x80010005, value);
 if (!result) {
  trans[0] = value[2];
  trans[1] = value[3];
  trans[2] = value[4];
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)) {
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x20b7, result);
 }
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_SetH265Dblk(u32 channel, u32 *dblk)
{
 const char *const func = "MI_VENC_IMPL_SetH265Dblk";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[5], result;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x14;
 value[1] = 1;
 value[2] = dblk[0];
 value[3] = dblk[1];
 value[4] = dblk[2];
 result = MHAL_VENC_SetParam(state + 8, 0x80010004, value);
 if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x20e0, result);
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_GetH265Dblk(u32 channel, u32 *args)
{
 const char *const func = "MI_VENC_IMPL_GetH265Dblk";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 u32 value[5], result;
 if (!args)
  return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15)
  return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) {
  up(sem);
  return 0xa0022005;
 }
 memset(value, 0, sizeof(value));
 value[0] = 0x14;
 value[1] = 1;
 result = MHAL_VENC_GetParam(state + 8, 0x80010004, value);
 if (!result) {
  args[0] = value[2];
  args[1] = value[3];
  args[2] = value[4];
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)) {
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x2105, result);
 }
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_SetH265Vui(u32 channel, u32 *vui)
{
	u8 *state, *src = (u8 *)vui;
	struct semaphore *sem;
	int result;

	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	if (!state[8]) {
		result = 0xa0022005;
	} else if (*(int *)(state + 0x12c) != 3) {
		result = 0xa0022008;
	} else {
		memset(state + 0x450, 0, 0x120);
		*(u32 *)(state + 0x454) = 1;
		*(u32 *)(state + 0x450) = 0x120;
		*(u16 *)(state + 0x45e) = *(u16 *)(src + 6);
		*(u16 *)(state + 0x45c) = *(u16 *)(src + 4);
		state[0x458] = src[0]; state[0x459] = src[1];
		state[0x45a] = src[2]; state[0x45b] = src[3];
		state[0x460] = src[8];
		*(u32 *)(state + 0x464) = *(u32 *)(src + 12);
		*(u32 *)(state + 0x468) = *(u32 *)(src + 16);
		state[0x478] = src[20]; state[0x479] = src[21];
		state[0x47a] = src[22]; state[0x47b] = src[23];
		state[0x47c] = src[24]; state[0x47d] = src[25];
		state[0x47e] = src[26]; state[0x1af] = 1;
		result = 0;
	}
	up(sem);
	return result;
}

int MI_VENC_IMPL_GetH265Vui(u32 channel, u32 *vui)
{
 const char *const func = "MI_VENC_IMPL_GetH265Vui";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u32 value[0x120/4], result, i;
 u8 *state, *src = (u8 *)value, *dst = (u8 *)vui;
 struct semaphore *sem;
 if (!vui) return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) { up(sem); return 0xa0022005; }
 memset(value, 0, sizeof(value));
 value[0] = 0x120; value[1] = 1;
 result = MHAL_VENC_GetParam(state + 8, 0x80010003, value);
 if (!result) {
  *(u16 *)(dst + 6) = *(u16 *)(src + 14);
  *(u16 *)(dst + 4) = *(u16 *)(src + 12);
  for (i = 0; i < 4; i++) dst[i] = src[8+i];
  dst[8] = src[16];
  vui[3] = value[5]; vui[4] = value[6];
  for (i = 0; i < 7; i++) dst[20+i] = src[40+i];
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x2161, result);
 up(sem);
 return result ? 0xa002201f : 0;
}

int MI_VENC_IMPL_SetJpegParam(u32 channel, u32 *param)
{
 const char *const func = "MI_VENC_IMPL_SetJpegParam";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state, *bytes = (u8 *)param;
 struct semaphore *sem;
 u32 result, i;
 /* Rate control block with two 64-byte JPEG tables: a byte view gives the stack guard. */
 union {
  u32 words[44];
  u8 bytes[44 * 4];
 } value_buf;
 u32 *value = value_buf.words;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) { up(sem); return 0xa0022005; }
 memset(value, 0, sizeof(value_buf));
 value[0] = 0xb0; value[1] = 1;
 result = MHAL_VENC_GetParam(state + 8, 0x80020003, value);
 if (result) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x2196, result);
  up(sem); return 0xa002201f;
 }
 if (value[2] != 7 && value[2] != 8) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Chn:%d RcMode:%d does not support GetJpegParam\n\033[0m", func, 0x21ae, channel, value[2]);
  /* Vendor bug, fixed: the semaphore was not released. */
  up(sem);
  return 0xa0022008;
 }
 if (value[2] == 7) value[3] = *param;
 for (i = 0; i < 64; i++) { ((u8 *)value)[16+i] = bytes[4+i]; ((u8 *)value)[80+i] = bytes[68+i]; }
 result = MHAL_VENC_SetParam(state + 8, 0x80020003, value);
 if (result) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x21b5, result);
  up(sem); return 0xa002201f;
 }
 if (value[2] == 7) *(u32 *)(state + 0x160) = *param;
 up(sem); return 0;
}

int MI_VENC_IMPL_GetJpegParam(u32 channel, u32 *param)
{
 const char *const func = "MI_VENC_IMPL_GetJpegParam";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state, *bytes;
 struct semaphore *sem;
 u8 value[0xb0];
 u32 result, i;
 if (!param) return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) { up(sem); return 0xa0022005; }
 memset(value, 0, sizeof(value));
 *(u32 *)value = 0xb0;
 *(u32 *)(value + 4) = 1;
 result = MHAL_VENC_GetParam(state + 8, 0x80020003, value);
 if (!result) {
  param[0] = *(u32 *)(value + 12);
  param[0x21] = 0;
  bytes = (u8 *)param;
  for (i = 0; i < 64; i++) { bytes[4+i] = value[16+i]; bytes[68+i] = value[80+i]; }
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x21de, result);
 up(sem);
 return result ? 0xa002201f : 0;
}

u32 MI_VENC_IMPL_SetRcParam(int channel, u32 *param)
{
	const char *const func = "MI_VENC_IMPL_SetRcParam";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *state;
	struct semaphore *lock;
	int i;

	if (!param)
		return 0xa0022006;
	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	lock = (struct semaphore *)(state + 0x10);
	down(lock);
	/*
	 * Vendor bug, fixed: both error paths returned without releasing the
	 * semaphore, and the next call for the channel never came back.
	 */
	if (!state[8]) {
		up(lock);
		return 0xa0022005;
	}
	if (*(u32 *)(state + 0x12c) - 2U >= 3) {
		if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Chn%d ModType:%d does not support SetRcParam\n\033[0m", func, 0x2207, *(u32 *)(state + 0xc), *(u32 *)(state + 0x12c));
		up(lock);
		return 0xa0022008;
	}
	for (i = 0; i < 10; i++)
		((u32 *)(state + 0x178))[i] = param[i];
	state[0x1ae] = 1;
	up(lock);
	return 0;
}

int MI_VENC_IMPL_GetRcParam(u32 channel, u32 *param)
{
 const char *func = "MI_VENC_IMPL_GetRcParam";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u32 rc[11] = {0}, mode, type, cmd, result;
 u8 large[0xb0] = {0};
 u32 *v = (u32 *)large;
 u8 *state;
 struct semaphore *sem;
 rc[0] = 0x2c; rc[1] = 1;
 if (!param) return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) { result = 0xa0022005; goto out; }
 type = *(u32 *)(state + 0x12c);
 if (type == 2) cmd = 0x8000000d;
 else if (type == 3) cmd = 0x8001000b;
 else if (type == 4) cmd = 0x80020003;
 else {
  if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Chn%d ModType:%d does not support GetRcParam\n\033[0m", func, 0x223b, *(u32 *)(state + 0xc), *(u32 *)(state + 0x12c));
  result = 0xa0022008; goto out;
 }
 mode = *(u32 *)(state + 0x154);
 if (mode == 5) {
  v[0] = 0xb0; v[1] = 1;
  result = MHAL_VENC_GetParam(state + 8, 0x80020003, v);
  if (result) {
   if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x2248, result);
   result = 0xa002201f; goto out;
  }
  param[3] = v[38]; param[4] = v[39]; result = 0; goto out;
 }
 if (mode == 1 || mode == 2) rc[2] = mode;
 else if (mode == 7) rc[2] = 3;
 else if (mode == 8) rc[2] = 4;
 else {
  if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Chn%d RcMode:%d does not support GetRcParam\n\033[0m", func, 0x225c, *(u32 *)(state + 0xc), *(u32 *)(state + 0x154));
  result = 0xa0022008; goto out;
 }
 result = MHAL_VENC_GetParam(state + 8, cmd, rc);
 if (result) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x2264, result);
  result = 0xa002201f; goto out;
 }
 mode = *(u32 *)(state + 0x154);
 if (mode == 1 || mode == 7) {
  param[3] = rc[3]; param[4] = rc[4]; param[5] = rc[5]; param[6] = rc[6]; param[7] = rc[7]; param[8] = rc[8];
 } else if (mode == 2 || mode == 8) {
  param[3] = rc[3]; param[4] = rc[4]; param[5] = rc[7]; param[6] = rc[5]; param[7] = rc[6];
 } else {
  if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Chn%d Rc Mode does not support GetRcParam:%d\n\033[0m", func, 0x228d, channel, *(u32 *)(state + 0x154));
  result = 0xa0022008; goto out;
 }
 result = 0;
out:
 up(sem); return result;
}

u32 MI_VENC_IMPL_SetModParam(void)
{
    return 0xa0022008;
}

u32 MI_VENC_IMPL_GetModParam(void)
{
    return 0xa0022008;
}

u32 MI_VENC_IMPL_SetRefParam(int channel, u32 *param)
{
	u8 *state;
	struct semaphore *lock;

	if (!param)
		return 0xa0022006;
	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	lock = (struct semaphore *)(state + 0x10);
	down(lock);
	if (!state[8]) {
		up(lock);
		return 0xa0022005;
	}
	if (*(u32 *)(state + 0x12c) - 2U < 2) {
		*(u32 *)(state + 0x1a0) = param[0];
		*(u32 *)(state + 0x1a4) = param[1];
		*(u32 *)(state + 0x1a8) = param[2];
		state[0x1ac] = 1;
		state[0x1b0] = 1;
		up(lock);
		return 0;
	}
	up(lock);
	return 0xa0022008;
}

u32 MI_VENC_IMPL_GetRefParam(int channel, u32 *param)
{
    u8 *state;
    struct semaphore *lock;

    if (!param)
        return 0xa0022006;
    /* Vendor bug, fixed: negative channels passed this signed test. */
    if ((u32)channel >= 0x10)
        return 0xa0022002;
    state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
    lock = (struct semaphore *)(state + 0x10);
    down(lock);
    if (!state[8]) {
        up(lock);
        return 0xa0022005;
    }
    if (*(u32 *)(state + 300) - 2U < 2) {
        param[0] = *(u32 *)(state + 0x1a0);
        param[1] = *(u32 *)(state + 0x1a4);
        *(u8 *)&param[2] = state[0x1a8];
        up(lock);
        return 0;
    }
    up(lock);
    return 0xa0022008;
}

int MI_VENC_IMPL_SetCrop(u32 channel, void *crop)
{
 const char *const func = "MI_VENC_IMPL_SetCrop";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state, *input = crop, *limits;
 u32 full[4], *rect, value[7], type, err, align, line;
 const char *format;
 struct semaphore *sem;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) { up(sem); return 0xa0022005; }
 if (state[9]) { up(sem); return 0xa0022009; }
 if (!*(u32 *)(state+0x2c)) { up(sem); return 0xa0022010; }
 type = _MI_VENC_MappingModType(*(u32 *)(state+0x12c));
 if (type == 3) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev type error.\n\033[0m", func, 0x230d);
  /* Vendor bug, fixed: the semaphore was not released. */
  up(sem);
  return 0xa0022003;
 }
 if (*input) rect = (u32 *)(input+4);
 else {
  full[0] = 0; full[1] = 0;
  full[2] = **(u32 **)(state+0x6d0); full[3] = **(u32 **)(state+0x6d4);
  rect = full;
 }
 limits = *(u8 **)(state+0x2c) + type * 0x28;
 if (!*(u32 *)(limits+0x100) || !*(u32 *)(limits+0x104) || !*(u32 *)(limits+0xf8) || !*(u32 *)(limits+0xfc)) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: The crop of this CH%d is not set\n\033[0m", func, 0x2321, channel);
  up(sem); return 0xa0022008;
 }
 if (rect[2] & (*(u32 *)(limits+0x100)-1)) { align = *(u32 *)(limits+0x100); line = 0x2327; format = "\033[1;31m[MI ERR ]: %s[%d]: u32Width should be a multiple of %d.\n\033[0m"; }
 else if (rect[3] & (*(u32 *)(limits+0x104)-1)) { align = *(u32 *)(limits+0x104); line = 0x232d; format = "\033[1;31m[MI ERR ]: %s[%d]: u32Height should be a multiple of %d.\n\033[0m"; }
 else if (rect[0] & (*(u32 *)(limits+0xf8)-1)) { align = *(u32 *)(limits+0xf8); line = 0x2333; format = "\033[1;31m[MI ERR ]: %s[%d]: u32Left should be a multiple of %d.\n\033[0m"; }
 else if (rect[1] & (*(u32 *)(limits+0xfc)-1)) { align = *(u32 *)(limits+0xfc); line = 0x2339; format = "\033[1;31m[MI ERR ]: %s[%d]: u32Top should be a multiple of %d.\n\033[0m"; }
 else {
  u32 param = mi_venc_rodata_1644[(*(u32 *)(state+0x12c) - 2) * 3 + 2];
  memset(value, 0, sizeof(value)); value[0] = 0x1c; value[1] = 1;
  ((u8 *)value)[8] = *input;
  value[3] = *(u32 *)(input+4); value[4] = *(u32 *)(input+8); value[5] = *(u32 *)(input+12); value[6] = *(u32 *)(input+16);
  err = MHAL_VENC_SetParam(state+8, param, value);
  if (err && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X. en:%d (%d,%d %dx%d)\n\033[0m", func, 0x234c, err, ((u8 *)value)[8], value[3], value[4], value[5], value[6]);
  up(sem); return err ? 0xa002201f : 0;
 }
 if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog(format, func, line, align);
 up(sem); return 0xa0022003;
}

int MI_VENC_IMPL_GetCrop(u32 channel, void *crop)
{
 const char *const func = "MI_VENC_IMPL_GetCrop";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state, *out = crop;
 struct semaphore *sem;
 u32 value[7], result, param;
 if (!crop) return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) { up(sem); return 0xa0022005; }
 param = mi_venc_rodata_1644[(*(int *)(state + 0x12c) - 2) * 3 + 2];
 memset(value, 0, sizeof(value));
 value[0] = 0x1c; value[1] = 1;
 result = MHAL_VENC_GetParam(state + 8, param, value);
 if (!result) {
  out[0] = 1;
  if (!value[3] && !value[4] && value[5] == **(u32 **)(state + 0x6d0) && value[6] == **(u32 **)(state + 0x6d4)) out[0] = 0;
  *(u32 *)(out + 4) = value[3]; *(u32 *)(out + 8) = value[4];
  *(u32 *)(out + 12) = value[5]; *(u32 *)(out + 16) = value[6];
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x2375, result);
 up(sem);
 return result ? 0xa002201f : 0;
}

u32 MI_VENC_IMPL_SetFrameLostStrategy(int channel, u32 *input)
{
 const char *const func = "MI_VENC_IMPL_SetFrameLostStrategy";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u8 *state;
 struct semaphore *sem;
 int count, i;
 u32 value;
 if (!input) return 0xa0022006;
 /* Vendor bug, fixed: negative channels passed this signed test. */
 if ((u32)channel > 15) return 0xa0022002;
 state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
 sem = (struct semaphore *)(state + 0x10);
 down(sem);
 if (!state[8]) { up(sem); return 0xa0022005; }
 if (input[2]) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Only E_MI_VENC_FRMLOST_NORMAL is supported\n\033[0m", func, 0x23a4);
  up(sem); return 0xa0022008;
 }
 if (*(int *)(state + 0x154) == 6) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: MJPEG FIX QP is unsupported\n\033[0m", func, 0x23ad);
  up(sem); return 0xa0022008;
 }
 memcpy(state + 0x608, input, 16);
 memset(state + 0x618, 0, 0xa4);
 *(u32 *)(state + 0x618) = 0xffffffff;
 *(u32 *)(state + 0x61c) = 0xffffffff;
 count = (*(int *)(char *)((char *)&mi_venc_data + 0x17c));
 value = 0xffffffffU / ((u32)count << 1);
 for (i = 0; i < count; i++) {
  *(u32 *)(state + 0x634 + i * 4) = value;
  *(u32 *)(state + 0x6b4) += value;
 }
 up(sem);
 return 0;
}

u32 MI_VENC_IMPL_GetFrameLostStrategy(int channel, u32 *strategy)
{
    u8 *state;
    struct semaphore *lock;

    if (!strategy)
        return 0xa0022006;
    /* Vendor bug, fixed: negative channels passed this signed test. */
    if ((u32)channel >= 0x10)
        return 0xa0022002;
    state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
    lock = (struct semaphore *)(state + 0x10);
    down(lock);
    strategy[0] = *(u32 *)(state + 0x608);
    strategy[1] = *(u32 *)(state + 0x60c);
    strategy[2] = *(u32 *)(state + 0x610);
    strategy[3] = *(u32 *)(state + 0x614);
    up(lock);
    return 0;
}

int MI_VENC_IMPL_SetSuperFrameCfg(u32 channel, u32 *config)
{
	const char *const func = "MI_VENC_IMPL_SetSuperFrameCfg";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *state;
	struct semaphore *sem;
	int result;

	if (!config)
		return 0xa0022006;
	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	if (!state[8]) {
		result = 0xa0022005;
	} else if (*config >= 3) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Unsupported mode :%X\n\033[0m", func, 0x23f3, *config);
		result = 0xa0022008;
	} else {
		*(u32 *)(state + 0x5f8) = config[0];
		*(u32 *)(state + 0x5fc) = config[1];
		*(u32 *)(state + 0x600) = config[2];
		*(u32 *)(state + 0x604) = config[3];
		result = 0;
	}
	up(sem);
	return result;
}

u32 MI_VENC_IMPL_GetSuperFrameCfg(int channel, u32 *config)
{
    u8 *state;
    struct semaphore *lock;

    if (!config)
        return 0xa0022006;
    /* Vendor bug, fixed: negative channels passed this signed test. */
    if ((u32)channel >= 0x10)
        return 0xa0022002;
    state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
    lock = (struct semaphore *)(state + 0x10);
    down(lock);
    config[0] = *(u32 *)(state + 0x5f8);
    config[1] = *(u32 *)(state + 0x5fc);
    config[2] = *(u32 *)(state + 0x600);
    config[3] = *(u32 *)(state + 0x604);
    up(lock);
    return 0;
}

int MI_VENC_IMPL_SetRcPriority(u32 channel, u32 *priority)
{
	const char *const func = "MI_VENC_IMPL_SetRcPriority";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
	u8 *state;
	struct semaphore *sem;

	if (!priority)
		return 0xa0022006;
	/* The stock signed comparison also accepts negative channel values. */
	/* Vendor bug, fixed: negative channels passed this signed test. */
	if ((u32)channel > 15)
		return 0xa0022002;
	state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
	sem = (struct semaphore *)(state + 0x10);
	down(sem);
	if (!state[8]) {
		up(sem);
		return 0xa0022005;
	}
	if (*priority - 1U > 1) {
		up(sem);
		return 0xa0022003;
	}
	if (!*(u32 *)(state + 0x6c4) &&
	    (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Set RC priority under Fixed QP!\n\033[0m", func, 0x242f);
	*(u32 *)(state + 0x6e0) = *priority;
	up(sem);
	return 0;
}

u32 MI_VENC_IMPL_GetRcPriority(int channel, u32 *priority)
{
    u8 *channel_state;
    struct semaphore *lock;

    if (!priority)
        return 0xa0022006;
    /* Vendor bug, fixed: negative channels passed this signed test. */
    if ((u32)channel >= 0x10)
        return 0xa0022002;
    channel_state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;
    lock = (struct semaphore *)(channel_state + 0x10);
    down(lock);
    *priority = *(u32 *)(channel_state + 0x6e0);
    up(lock);
    return 0;
}

u32 MI_VENC_IMPL_GetChnDevid(int channel, u32 *device_id)
{
    u8 *state = ((u8 *)((char *)mi_venc_bss + 0x458)) + channel * 0x908;

    /* Vendor bug, fixed: the channel was not checked at all. */
    if ((u32)channel > 15)
        return 0xa0022002;
    if (state[8] != 1)
        return 0xa0022005;
    state = *(u8 **)(state + 0x2c);
    if (!state)
        return 0xa0022006;
    *device_id = *(u32 *)(state + 4);
    return 0;
}

int __init init_module(void)
{
 u8 *data = (u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0));
 struct proc_dir_entry **dir = (struct proc_dir_entry **)(data + 0x158);
 INIT_LIST_HEAD((struct list_head *)(data + 0x150));
 *dir = proc_mkdir("mi_venc", (struct proc_dir_entry *)MI_DEVICE_GetProcModuleDir());
 *(struct proc_dir_entry **)(((char *)((char *)mi_venc_bss + 0x1c0)) + 0x200) = proc_create_data("debug_level", 0640, *dir, &mi_device_number_ops, data + 0x14c);
 *(struct proc_dir_entry **)(((char *)((char *)mi_venc_bss + 0x1c0)) + 0x204) = proc_create_data("debug_file", 0640, *dir, &mi_device_debug_file_ops, ((char *)((char *)mi_venc_bss + 0x1c0)));
 *(struct proc_dir_entry **)(((char *)((char *)mi_venc_bss + 0x1c0)) + 0x208) = proc_create_data("debug_func", 0640, *dir, &mi_device_debug_func_ops, ((char *)((char *)mi_venc_bss + 0x1c0)) + 0x100);
 *(struct proc_dir_entry **)(((char *)((char *)mi_venc_bss + 0x1c0)) + 0x20c) = proc_create_data("module_version_file", 0640, *dir, &mi_device_version_ops, "Sigmastar Module version: project_commit.e95b2e40 sdk_commit.7b7bb9706 build_time.20200730094019");
 MI_COMMON_Print("module [%s] init Jul 30 2020 09:40:20\n", "venc");
 return MI_DEVICE_Register((struct mi_device *)(data + 0x150));
}

void cleanup_module(void)
{
    u8 *bss = ((char *)((char *)mi_venc_bss + 0x1c0));
    u8 *data = (u8 *)&(*(u32 *)((char *)&mi_venc_data + 0x0));

    proc_remove(*(struct proc_dir_entry **)(bss + 0x200));
    proc_remove(*(struct proc_dir_entry **)(bss + 0x204));
    proc_remove(*(struct proc_dir_entry **)(bss + 0x208));
    proc_remove(*(struct proc_dir_entry **)(bss + 0x20c));
    proc_remove(*(struct proc_dir_entry **)(data + 0x158));
    MI_DEVICE_Unregister((struct mi_device *)(data + 0x150));
}

u32 _MI_VENC_SetRcParam(u8 *state, u32 *input)
{
 const char *func = "_MI_VENC_SetRcParam";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/venc/../../../impl/venc/mi_venc_impl.c";
 u32 rc[11] = {0}, mode, type, param, result;
 u8 large[0xb0] = {0};
 u32 *v = (u32 *)large;
 rc[0] = 0x2c; rc[1] = 1;
 type = *(u32 *)(state + 0x124);
 if (type == 2) param = 0x8000000d;
 else if (type == 3) param = 0x8001000b;
 else if (type == 4) param = 0x80020003;
 else {
  if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Dev%d does not support SetRcParam\n\033[0m", func, 0x62b, type);
  return 0xa0022008;
 }
 mode = *(u32 *)(state + 0x14c);
 if (mode == 5) {
  v[0] = 0xb0; v[1] = 1;
  result = MHAL_VENC_GetParam(state, 0x80020003, v);
  if (result) {
   if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x637, result);
   return 0xa002201f;
  }
  v[38] = input[3]; v[39] = input[4];
  result = MHAL_VENC_SetParam(state, 0x80020003, v);
  if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get Param err 0x%X.\n\033[0m", func, 0x641, result);
  return result;
 }
 if (mode == 1 || mode == 2) rc[2] = mode;
 else if (mode == 7) rc[2] = 3;
 else if (mode == 8) rc[2] = 4;
 else goto unsupported;
 result = MHAL_VENC_GetParam(state, param, rc);
 if (result) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Get RC_Advance Param err 0x%X.\n\033[0m", func, 0x65b, result);
  return 0xa002201f;
 }
 mode = *(u32 *)(state + 0x14c);
 if (mode != 1 && mode != 2 && mode != 7 && mode != 8) {
  if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Chn%d Rc Mode does not support SetRcParam:%d\n\033[0m", func, 0x68f, *(u32 *)(*(u8 **)(state + 0x24) + 4), mode);
  return 0xa0022008;
 }
 rc[2] = mode == 7 ? 3 : mode == 8 ? 4 : mode;
 rc[3] = input[3]; rc[4] = input[4];
 if (mode == 1 || mode == 7) {
  rc[5] = input[5]; rc[6] = input[6]; rc[7] = input[7]; rc[8] = input[8]; rc[10] = 0;
 } else { rc[5] = input[6]; rc[6] = input[7]; rc[7] = input[5]; rc[8] = 0; }
 rc[9] = 0;
 result = MHAL_VENC_SetParam(state, param, rc);
 if (!result) return 0;
 if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Set Param err 0x%X.\n\033[0m", func, 0x696, result);
 return 0xa002201f;
unsupported:
 if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Chn%d Rc Mode does not support SetRcParam:%d\n\033[0m", func, 0x655, *(u32 *)(*(u8 **)(state + 0x24) + 4), mode);
 return 0xa0022008;
}

module_param_string(debug_func, (char *)mi_venc_bss + 0x2c0, 256, 0644);
module_param_string(debug_file, (char *)mi_venc_bss + 0x1c0, 256, 0644);
module_param_named(debug_level, mi_venc_data.debug_level, uint, 0644);
module_param_named(use_ring_ref, mi_venc_data.use_ring_ref, int, 0644);
module_param_string(mock_out, (char *)mi_venc_bss + 0x3d0, 64, 0644);
module_param_string(mock_in, (char *)mi_venc_bss + 0x410, 64, 0644);
module_param_named(frm_lost_win, mi_venc_data.frm_lost_win, int, 0644);
module_param_named(discard_max_cnt, mi_venc_data.discard_max_cnt, int, 0644);
module_param_named(discard_dqp, mi_venc_data.discard_dqp, int, 0644);
module_param_named(discard_dqf, mi_venc_data.discard_dqf, int, 0644);
module_param_named(reencode_max_cnt, mi_venc_data.reencode_max_cnt, int, 0644);
module_param_named(reencode_dqp, mi_venc_data.reencode_dqp, int, 0644);
module_param_named(reencode_dqf, mi_venc_data.reencode_dqf, int, 0644);
module_param_named(thread_priority, mi_venc_data.thread_priority, int, 0644);
MODULE_PARM_DESC(thread_priority, "set venc work thread priority");
module_param_named(use_anti_tamper, *(bool *)(mi_venc_bss + 0xb4d0), bool, 0644);
MODULE_PARM_DESC(use_anti_tamper, "(0) Stop video anti-tamper, (1) Start video anti-tamper");
module_param_named(VENC_support_JPEIMI, mi_venc_data.VENC_support_JPEIMI, bool, 0644);
MODULE_PARM_DESC(VENC_support_JPEIMI, "0 (VENC does not support JPE IMI mode), 1 (VENC supports JPE IMI mode)");
module_param_named(VENC_support_HWRING, mi_venc_data.VENC_support_HWRING, bool, 0644);
MODULE_PARM_DESC(VENC_support_HWRING, "0 (VENC does not support VENC HWRING), 1 (VENC supports VENC HWRING)");

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Sigmastar");
