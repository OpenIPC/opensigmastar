// SPDX-License-Identifier: GPL-2.0
/*
 * mi_shadow.ko for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * 4.9.84 module. Builds against OpenIPC's sigmastar-infinity6 kernel with
 * infinity6-ssc009a.config.
 *
 * "Stock" in the comments means SigmaStar's binary. "Vendor bug" comments mark
 * its faults; docs/infinity6-vendor-bugs.md lists them.
 *
 * Struct and field names are inferred from use. Unused members are unknown.
 */
#include <linux/bug.h>
#include <linux/compiler.h>
#include <linux/delay.h>
#include <linux/errno.h>
#include <linux/gfp.h>
#include <linux/idr.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/lockdep.h>
#include <linux/mutex.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/semaphore.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

#include "mi_common.h"

struct mi_device;

#define INFO (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))

extern void MI_COMMON_Print(const char *, ...);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *dir);
extern void MI_SYS_LOG_IMPL_PrintLog(const char *format, ...);
extern int mi_sys_DisableChannel(void *, u32);
extern int mi_sys_DisableInputPort(void *, u32, u32, u32);
extern int mi_sys_DisableOutputPort(void *, u32, u32, u32);
extern int mi_sys_EnableChannel(void *, u32);
extern int mi_sys_EnableInputPort(void *, u32, u32, u32);
extern int mi_sys_EnableOutputPort(void *, u32, u32, u32);
extern u32 mi_sys_MmapBufToMultiUserVirAddr(u32 dev_id, int buf_info, u32 *mapping, u32 cached);
extern void mi_sys_NotifyWakeupISREvent(u32, u32);
extern u32 mi_sys_RegistCommand(u32 arg0, u32 arg1, u32 arg2, int arg3);
extern void *mi_sys_RegisterDev(void *dev_info, void *arg1, void *proc_ops, struct proc_dir_entry *dir);
extern u32 mi_sys_SetInputPortBufExtConf(int *handle, u32 channel, u32 port, u16 *config);
extern u32 mi_sys_SetOutputPortBufExtConf(int *handle, u32 channel, u32 port, u16 *config);
extern int mi_sys_UnRegisterDev(void *handle);
extern u32 mi_sys_UnmapBufToMultiUserVirAddr(int sys_drv_handle, int *buf_handle_data, int *buf_info);
extern u32 _MI_SHADOW_OnDumpDevAttr(void (*print)(void *, void *, const char *, ...), void *seq, u32 unused, void *device);

u32 MI_SHADOW_UnRegisterDev(u32 device);
u32 MI_SHADOW_FinishBuf(u32 arg1, u32 arg2);
u32 MI_SHADOW_RewindBuf(u32 arg1, u32 arg2);
u32 MI_SHADOW_WaitOnInputTaskAvailable(u32 arg1, u32 arg2);
u32 MI_SHADOW_EnableChannel(u32 device, u32 channel);
u32 MI_SHADOW_EnableOutputPort(u32 device, u32 channel, u32 port);
u32 MI_SHADOW_EnableInputPort(u32 dev_id, u32 channel, u32 port);
int MI_SHADOW_RegisterDev(u32 *config, u32 *device);
u32 MI_SHADOW_SetInputPortBufExtConf(int *handle, u32 channel, u32 port, u16 *config);
u32 MI_SHADOW_SetOutputPortBufExtConf(int *handle, u32 channel, u32 port, u16 *config);
int MI_SHADOW_GetOutputPortBuf(u32 arg1, u32 arg2, u32 arg3, u32 *config, u8 *flag, void *buffer, u32 *handle);
u32 MI_SHADOW_GetInputPortBuf(u32 dev_id, u32 channel, u32 port, void *buffer, u32 *handle);
int MI_SHADOW_DisableChannel(u32 dev_id, u32 channel);
int MI_SHADOW_DisableOutputPort(u32 dev_id, u32 channel, u32 port);
u32 MI_SHADOW_DisableInputPort(u32 dev_id, u32 channel, u32 port);
u32 _MI_SHADOW_SetCallbackResult(u32 arg1, u32 arg2);
u32 MI_SHADOW_IOCTL_RegisterDev(void *context, u8 *args);
u32 MI_SHADOW_IOCTL_UnRegisterDev(void *context, u32 *args);
u32 MI_SHADOW_IOCTL_GetOutputPortBuf(void *context, u32 *args);
u32 MI_SHADOW_IOCTL_GetInputPortBuf(void *context, u32 *args);
u32 MI_SHADOW_IOCTL_FinishBuf(void *context, u32 *args);
u32 MI_SHADOW_IOCTL_RewindBuf(void *context, u32 *args);
u32 MI_SHADOW_IOCTL_WaitOnInputTaskAvailable(void *context, u32 *args);
u32 MI_SHADOW_IOCTL_WaitCallback(void *context, u32 *args);
int MI_SHADOW_IOCTL_SetCallbackResult(void *context, u32 *args);
u32 MI_SHADOW_IOCTL_SetChannelStatus(void *context, u32 *args);
u32 MI_SHADOW_IOCTL_SetInputPortBufExtConf(void *context, u32 *args);
u32 MI_SHADOW_IOCTL_SetOutputPortBufExtConf(void *context, u32 *args);
u32 MI_SHADOW_IOCTL_ExitEventThread(void *context, u32 *args);
u32 MI_SHADOW_IOCTL_CopyDumpBufFromUser(void *context, u32 *args);
void mi_shadow_process_exit(u32 *arg1, u32 arg2, u32 arg3, u32 arg4);
void mi_shadow_process_init(u32 *arg1, u32 arg2, u32 arg3, u32 arg4);
void *MI_DEVICE_WrapperFunction(u32 cmd);
u32 MI_DEVICE_GetDebugLevel(void);
bool MI_DEVICE_IsDebugFileMatch(const char *file);
bool MI_DEVICE_IsDebugFuncMatch(const char *name);
u32 MI_DEVICE_Instance(void);
u32 MI_DEVICE_GetSelfDir(void);
u32 _MI_SHADOW_BarrierInputTask(void);
u32 _MI_SHADOW_BarrierAsyncOutputTask(void);
u32 _MI_SHADOW_BufQueue_GetStatus(u8 *queue, u32 key);
u32 _MI_SHADOW_GetSysBufInfo(u32 sys_drv_handle, u32 handle);
int _MI_SHADOW_SetTraceLevel(int (*print)(void *, void *, const char *, ...), void *seq, u32 dev_id, u32 argc, char **argv, u8 *device);
void _MI_SHADOW_BufQueue_Deinit(u32 dev_id, u8 *queue);
u8 *_MI_SHADOW_GetDevInfo(u32 dev_id);
int _MI_SHADOW_BufQueue_Reset(u32 dev_id, u8 *queue);
bool _MI_SHADOW_IMPL_CheckDevExist(void *dev_info);
int _MI_SHADOW_BufQueue_GetStl_Num(void *queue, u32 value);
u32 _MI_SHADOW_OnPreProcessInputTask(u32 arg1, u32 *input_task, u8 *buf_config, void *user_data);
int _MI_SHADOW_OnGetOutputPortBindCapability(u32 arg1, u32 arg2, u32 arg3, u32 *capability);
u32 _MI_SHADOW_OnGetInputPortBindCapability(u32 arg1, u32 arg2, u32 arg3, u32 *caps);
int _MI_SHADOW_CheckOutputTaskStatus(u32 arg1, u32 *output_task, u32 elapsed_ms, u8 *user_data);
u32 _MI_SHADOW_CheckInputTaskStatus(void *arg1, u32 *input_task, u32 arg3, u8 *user_data);
int _MI_SHADOW_BufQueue_Init(u8 *queue);
void *_MI_SHADOW_BufQueue_GetStl(u8 *queue, u32 status, u32 value);
int _MI_SHADOW_BufQueue_SetStl(u8 *queue, u32 *entry, u32 status, u32 *data, u32 value);
u32 _MI_SHADOW_DequeueOutputTask(u32 arg1, u32 *task, u8 *context);
u32 _MI_SHADOW_EnqueueAsyncOutputTask_Impl(u32 *task, u8 *context);
u32 _MI_SHADOW_EnqueueAsyncOutputTask(u32 arg1, u32 *task, u8 *context);
u32 _MI_SHADOW_OnPollingAsyncOutputTaskConfig(u32 arg1, u32 *out_buf_config, u32 arg3, u8 *context);
u32 _MI_SHADOW_DequeueInputTask(u32 arg1, u32 *task, u8 *context);
u32 _MI_SHADOW_EnqueueInputTask(u32 arg1, u32 *task, u32 arg3, u8 *user_data);
u32 MI_SHADOW_IMPL_WaitCallBack(u32 device, u32 arg2, u32 *source, u32 *dest, u32 *count, u32 *user_strings, u32 *event);
u32 _MI_SHADOW_IMPL_SetWakeUpDevCallback(void *device, u32 event, const u32 *source, const u32 *dest, u8 flags, u32 value);
u32 _MI_SHADOW_OnDumpDevAttr(void (*print)(void *, void *, const char *, ...), void *seq, u32 unused, void *device);
int _MI_SHADOW_OnDumpChannelAttr(u32 arg1, u32 arg2, u32 arg3, void *pstDevInfo);
int _MI_SHADOW_OnDumpInputPortAttr(u32 arg1, u32 arg2, u32 arg3, void *pstDevInfo);
int _MI_SHADOW_OnDumpOutPortAttr(u32 arg1, u32 arg2, u32 arg3, void *pstDevInfo);
u32 _MI_SHADOW_CmdDebugLevel(u32 arg1, u32 arg2, u32 arg3, u8 flags, u32 value, void *device);
u32 _MI_SHADOW_CmdCheckPoint(u32 arg1, u32 arg2, u32 arg3, u8 flags, u32 value, void *device);
u32 _MI_SHADOW_CmdSelfChecking(u32 arg1, u32 arg2, u32 arg3, u8 flags, u32 value, void *device);
u32 _MI_SHADOW_CmdWorkModeEnable(u32 arg1, u32 arg2, u32 arg3, u8 flags, u32 value, void *device);
u32 _MI_SHADOW_CmdChnEnable(u32 arg1, u32 arg2, u32 arg3, u8 flags, u32 value, void *device);
u32 _MI_SHADOW_CmdDumpAllEnable(u32 arg1, u32 arg2, u32 arg3, u8 flags, u32 value, void *device);
u32 _MI_SHADOW_CmdDumpImage(u32 arg1, u32 arg2, u32 arg3, u8 flags, u32 value, void *device);
u32 _MI_SHADOW_IMPL_OnUnBindOutputPort(void *context, const u32 *source, const u32 *dest, void *device);
u32 _MI_SHADOW_IMPL_OnUnBindInputPort(void *context, const u32 *source, const u32 *dest, void *device);
u32 _MI_SHADOW_IMPL_OnBindOutputPort(void *arg1, const u32 *source, const u32 *dest, u32 arg4, void *device);
u32 _MI_SHADOW_IMPL_OnBindInputPort(void *arg1, const u32 *source, const u32 *dest, u32 arg4, void *device);
void MI_SHADOW_IMPL_SetCallbackResult(u32 id, u32 result);
u32 MI_SHADOW_IMPL_SetChannelStatus(u32 dev_id, u32 channel, u32 port, u8 enable, u8 channel_disable, u8 input);
u32 _MI_SHADOW_IMPL_GetPortBuf(u32 dev_id, u32 channel, u32 port, u32 *config, u32 *info, u32 *arg6, u32 *handle);
u32 MI_SHADOW_IMPL_CopyDumpBufFromUser(int device, const void __user *buffer);
size_t _MI_SHADOW_StrReadLine(char *str, void *sub_str, int size);
int _MI_SHADOW_OnHelp(u32 arg1, struct seq_file *m, u32 arg3, void *device);
void MI_SHADOW_IMPL_Init(void);
void MI_SHADOW_IMPL_DeInit(void);
u32 MI_SHADOW_IMPL_RegisterDev(u8 *config, u8 *arg2);
u32 MI_SHADOW_IMPL_UnRegisterDev(int device);
u32 MI_SHADOW_IMPL_ExitEventThread(int device);
u32 MI_SHADOW_IMPL_SetInputPortBufExtConf(int *handle, u32 channel, u32 port, u16 *config);
u32 MI_SHADOW_IMPL_SetOutputPortBufExtConf(int *handle, u32 channel, u32 port, u16 *config);
u32 MI_SHADOW_IMPL_GetOutputPortBuf(u32 dev_id, u32 channel, u32 port, u32 *config, u32 *info, u32 *arg6, u32 *handle);
u32 MI_SHADOW_IMPL_GetInputPortBuf(u32 dev_id, u32 channel, u32 port, u32 *info, u32 *handle);
u32 MI_SHADOW_IMPL_DoneBuf(u32 device, u32 buffer, int finish);
u32 MI_SHADOW_IMPL_FinishBuf(u32 device, u32 buffer);
u32 MI_SHADOW_IMPL_RewindBuf(u32 device, u32 buffer);
u32 MI_SHADOW_IMPL_WaitOnInputTaskAvailable(u32 arg1, u32 arg2);
int __init init_module(void);
void cleanup_module(void);

static u8 mi_shadow_bss[0x2c0] __aligned(8);

/*
 * The initialised objects, one block so that it keeps the stock .data layout.
 * Members named after their offset had no symbol. The records in .bss have not
 * been typed; the functions reach them at their stock offsets.
 */
/* Buffer states, for the dump in _MI_SHADOW_SetTraceLevel(). */
static const char *const mi_shadow_rodata_00a4[9] = {
	"min", "unconfig", "configed", "prepared", "using",
	"done", "retry", "polling", "max",
};

static struct {
	struct mutex lock;                                /* 0x000 */
	mi_ioctl_fn ioctls[14];                           /* 0x024 */
	unsigned int debug_level;                         /* 0x05c */
	struct mi_device dev;                             /* 0x060 */
} mi_shadow_data = {
	.lock = __MUTEX_INITIALIZER(mi_shadow_data.lock),
	.ioctls = {
		(mi_ioctl_fn)MI_SHADOW_IOCTL_RegisterDev,
		(mi_ioctl_fn)MI_SHADOW_IOCTL_UnRegisterDev,
		(mi_ioctl_fn)MI_SHADOW_IOCTL_GetOutputPortBuf,
		(mi_ioctl_fn)MI_SHADOW_IOCTL_GetInputPortBuf,
		(mi_ioctl_fn)MI_SHADOW_IOCTL_FinishBuf,
		(mi_ioctl_fn)MI_SHADOW_IOCTL_RewindBuf,
		(mi_ioctl_fn)MI_SHADOW_IOCTL_WaitOnInputTaskAvailable,
		(mi_ioctl_fn)MI_SHADOW_IOCTL_WaitCallback,
		(mi_ioctl_fn)MI_SHADOW_IOCTL_SetCallbackResult,
		(mi_ioctl_fn)MI_SHADOW_IOCTL_SetChannelStatus,
		(mi_ioctl_fn)MI_SHADOW_IOCTL_SetInputPortBufExtConf,
		(mi_ioctl_fn)MI_SHADOW_IOCTL_SetOutputPortBufExtConf,
		(mi_ioctl_fn)MI_SHADOW_IOCTL_ExitEventThread,
		(mi_ioctl_fn)MI_SHADOW_IOCTL_CopyDumpBufFromUser,
	},
	.debug_level = 2,
	.dev = {
		.name = "shadow",
		.ioctls = mi_shadow_data.ioctls,
		.nr_ioctls = 14,
		.open = (void (*)(void *))mi_shadow_process_init,
		.release = (void (*)(void *))mi_shadow_process_exit,
	},
};

_Static_assert(offsetof(typeof(mi_shadow_data), lock) == 0x0, "lock");
_Static_assert(offsetof(typeof(mi_shadow_data), ioctls) == 0x24, "ioctls");
_Static_assert(offsetof(typeof(mi_shadow_data), debug_level) == 0x5c, "debug_level");
_Static_assert(offsetof(typeof(mi_shadow_data), dev) == 0x60, "dev");
_Static_assert(sizeof(mi_shadow_data) == 0x88, "data");

u32 MI_SHADOW_UnRegisterDev(u32 device)
{
	u32 args[1] = { device };
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	*(u8 *)&((u32 *)((char *)mi_shadow_bss + 0x0))[0x58 / sizeof(u32)] = 0;
	memset(context, 0, sizeof(context));
	callback = MI_DEVICE_WrapperFunction(0xc018690c);
	callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	memset(context, 0, sizeof(context));
	callback = MI_DEVICE_WrapperFunction(0x40046901);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_SHADOW_UnRegisterDev);

u32 MI_SHADOW_FinishBuf(u32 arg1, u32 arg2)
{
	u32 args[2] = { arg1, arg2 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *) = MI_DEVICE_WrapperFunction(0x40086904);
	u32 result = callback(context, args);

	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_SHADOW_FinishBuf);

u32 MI_SHADOW_RewindBuf(u32 arg1, u32 arg2)
{
	u32 args[2] = { arg1, arg2 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *) = MI_DEVICE_WrapperFunction(0x40086905);
	u32 result = callback(context, args);

	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_SHADOW_RewindBuf);

u32 MI_SHADOW_WaitOnInputTaskAvailable(u32 arg1, u32 arg2)
{
	u32 args[2] = { arg1, arg2 };
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *) = MI_DEVICE_WrapperFunction(0x40086906);
	u32 result = callback(context, args);

	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_SHADOW_WaitOnInputTaskAvailable);

u32 MI_SHADOW_EnableChannel(u32 device, u32 channel)
{
	u32 context[4] = { 0 };
	u32 args[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 status;

	context[0] = device;
	context[1] = channel;
	((u8 *)context)[12] = 1;
	((u8 *)context)[13] = 1;
	callback = MI_DEVICE_WrapperFunction(0x40106909);
	status = callback(args, context);
	if (args[2])
		mutex_unlock((struct mutex *)args[2]);
	return status;
}

EXPORT_SYMBOL(MI_SHADOW_EnableChannel);

u32 MI_SHADOW_EnableOutputPort(u32 device, u32 channel, u32 port)
{
	u32 context[4] = { 0 };
	u32 args[4] = { 0 };
	u32 (*callback)(u32 *, u32 *);
	u32 status;

	context[0] = device;
	context[1] = channel;
	context[2] = port;
	((u8 *)context)[12] = 1;
	callback = MI_DEVICE_WrapperFunction(0x40106909);
	status = callback(args, context);
	if (args[2])
		mutex_unlock((struct mutex *)args[2]);
	return status;
}

EXPORT_SYMBOL(MI_SHADOW_EnableOutputPort);

u32 MI_SHADOW_EnableInputPort(u32 dev_id, u32 channel, u32 port)
{
	u32 args[4] = { dev_id, channel, port, 0 };
	u8 *arg_bytes = (u8 *)args;
	u32 context[4] = { 0 };
	u32 (*callback)(u32 *, u32 *) = MI_DEVICE_WrapperFunction(0x40106909);
	u32 result;

	arg_bytes[0x0c] = 1;
	arg_bytes[0x0e] = 1;
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_SHADOW_EnableInputPort);

int MI_SHADOW_RegisterDev(u32 *config, u32 *device)
{
 u32 args[6], context[4];
 int (*callback)(u32 *, u32 *);
 int result;
 unsigned int i;
 bool has_callback = false;
 memset(args, 0, sizeof(args));
 if (!config || !device) return 0x1f;
 __memzero(args, sizeof(args));
 for (i = 0; i < 5; i++) args[i] = config[i];
 memset(context, 0, sizeof(context));
 callback = MI_DEVICE_WrapperFunction(0xc0186900);
 result = callback(context, args);
 if (context[2]) mutex_unlock((struct mutex *)context[2]);
 if (result) {
  *device = 0x12345687;
  return result;
 }
 *device = args[5];
 for (i = 0; i < 16; i++) {
  unsigned int index = i + 1 + (i >= 4) + (i >= 9);
  ((u32 *)((char *)mi_shadow_bss + 0x0))[index] = config[i + 5];
  if (config[i + 5]) has_callback = true;
 }
 ((u32 *)((char *)mi_shadow_bss + 0x0))[20] = config[21];
 ((u32 *)((char *)mi_shadow_bss + 0x0))[21] = config[22];
 if (has_callback) {
  *(u8 *)&((u32 *)((char *)mi_shadow_bss + 0x0))[22] = 1;
  ((u32 *)((char *)mi_shadow_bss + 0x0))[0] = args[5];
 }
 return result;
}

EXPORT_SYMBOL(MI_SHADOW_RegisterDev);

u32 MI_SHADOW_SetInputPortBufExtConf(int *handle, u32 channel, u32 port,
                                    u16 *config)
{
	u32 args[5];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	memset(args, 0, sizeof(args));
	if (!config)
		return 0x1f;
	__memzero(args, sizeof(args));
	args[0] = (u32)handle;
	args[1] = channel;
	args[2] = port;
	memcpy(&args[3], config, 6);
	memset(context, 0, sizeof(context));
	callback = MI_DEVICE_WrapperFunction(0xc014690a);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_SHADOW_SetInputPortBufExtConf);

u32 MI_SHADOW_SetOutputPortBufExtConf(int *handle, u32 channel, u32 port,
                                    u16 *config)
{
	u32 args[5];
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	memset(args, 0, sizeof(args));
	if (!config)
		return 0x1f;
	__memzero(args, sizeof(args));
	args[0] = (u32)handle;
	args[1] = channel;
	args[2] = port;
	memcpy(&args[3], config, 6);
	memset(context, 0, sizeof(context));
	callback = MI_DEVICE_WrapperFunction(0xc014690b);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_SHADOW_SetOutputPortBufExtConf);

int MI_SHADOW_GetOutputPortBuf(u32 arg1, u32 arg2, u32 arg3, u32 *config,
                               u8 *flag, void *buffer, u32 *handle)
{
	u32 args[50], context[4];
	int (*callback)(u32 *, u32 *);
	int result;
	unsigned int i;

	memset(args, 0, sizeof(args));
	if (!config || !buffer) {
		result = 0x1f;
	} else {
		__memzero(args, sizeof(args));
		for (i = 0; i < 10; i++)
			args[38 + i] = config[i];
		args[0] = arg1;
		args[1] = arg2;
		args[2] = arg3;
		memset(context, 0, sizeof(context));
		callback = MI_DEVICE_WrapperFunction(0xc0c86902);
		result = callback(context, args);
		if (context[2])
			mutex_unlock((struct mutex *)context[2]);
		if (!result) {
			memcpy(buffer, &args[4], 0x80);
			*handle = args[36];
		} else {
			memset(buffer, 0x1a, 0x80);
		}
	}
	if (flag)
		*flag = ((u8 *)args)[192];
	return result;
}

EXPORT_SYMBOL(MI_SHADOW_GetOutputPortBuf);

u32 MI_SHADOW_GetInputPortBuf(u32 dev_id, u32 channel, u32 port,
			     void *buffer, u32 *handle)
{
	u32 args[38], context[4], result;
	u32 (*callback)(u32 *, u32 *);

	memset(args, 0, sizeof(args));
	if (!buffer)
		return 0x1f;
	__memzero(args, sizeof(args));
	args[0] = dev_id;
	args[1] = channel;
	args[2] = port;
	memset(context, 0, sizeof(context));
	callback = MI_DEVICE_WrapperFunction(0xc0986903);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		memcpy(buffer, &args[4], 0x80);
		*handle = args[36];
	} else {
		memset(buffer, 0xf1, 0x80);
	}
	return result;
}

EXPORT_SYMBOL(MI_SHADOW_GetInputPortBuf);

int MI_SHADOW_DisableChannel(u32 dev_id, u32 channel)
{
	u32 args[4] = { dev_id, channel, 0, 0 };
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	int result;
	int attempts = 1001;

	((u8 *)args)[13] = 1;
	do {
		memset(context, 0, sizeof(context));
		callback = MI_DEVICE_WrapperFunction(0x40106909);
		result = callback(context, args);
		if (context[2])
			mutex_unlock((struct mutex *)context[2]);
		if ((u32)result != 0xa0092012)
			break;
		msleep(5);
	} while (--attempts);
	return result;
}

EXPORT_SYMBOL(MI_SHADOW_DisableChannel);

int MI_SHADOW_DisableOutputPort(u32 dev_id, u32 channel, u32 port)
{
	u32 args[4] = { dev_id, channel, port, 0 };
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	int result;
	int attempts = 10001;

	do {
		memset(context, 0, sizeof(context));
		callback = MI_DEVICE_WrapperFunction(0x40106909);
		result = callback(context, args);
		if (context[2])
			mutex_unlock((struct mutex *)context[2]);
		if ((u32)result != 0xa0092012)
			break;
		msleep(5);
	} while (--attempts);
	return result;
}

EXPORT_SYMBOL(MI_SHADOW_DisableOutputPort);

u32 MI_SHADOW_DisableInputPort(u32 dev_id, u32 channel, u32 port)
{
	u32 args[4], context[4], result;
	u32 (*callback)(u32 *, u32 *);
	int retries = 10001;

	memset(args, 0, sizeof(args));
	args[0] = dev_id;
	args[1] = channel;
	args[2] = port;
	((u8 *)args)[14] = 1;
	do {
		memset(context, 0, sizeof(context));
		callback = MI_DEVICE_WrapperFunction(0x40106909);
		result = callback(context, args);
		if (context[2])
			mutex_unlock((struct mutex *)context[2]);
		if (result != 0xa0092012)
			break;
		msleep(5);
	} while (--retries);
	return result;
}

EXPORT_SYMBOL(MI_SHADOW_DisableInputPort);

u32 _MI_SHADOW_SetCallbackResult(u32 arg1, u32 arg2)
{
	u32 args[2] = { arg1, arg2 };
	u32 context[4];
	u32 (*callback)(u32 *, u32 *);
	u32 result;

	memset(context, 0, sizeof(context));
	callback = MI_DEVICE_WrapperFunction(0x40086908);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

u32 MI_SHADOW_IOCTL_RegisterDev(void *context, u8 *args)
{
	mutex_lock(&(*(struct mutex *)((char *)&mi_shadow_data + 0x0)));
	*(struct mutex **)((u8 *)context + 8) = &(*(struct mutex *)((char *)&mi_shadow_data + 0x0));
	return MI_SHADOW_IMPL_RegisterDev(args, args + 0x14);
}

u32 MI_SHADOW_IOCTL_UnRegisterDev(void *context, u32 *args)
{
	mutex_lock(&(*(struct mutex *)((char *)&mi_shadow_data + 0x0)));
	*(struct mutex **)((u8 *)context + 8) = &(*(struct mutex *)((char *)&mi_shadow_data + 0x0));
	return MI_SHADOW_IMPL_UnRegisterDev(args[0]);
}

u32 MI_SHADOW_IOCTL_GetOutputPortBuf(void *context, u32 *args)
{
	mutex_lock(&(*(struct mutex *)((char *)&mi_shadow_data + 0x0)));
	*(struct mutex **)((u8 *)context + 8) = &(*(struct mutex *)((char *)&mi_shadow_data + 0x0));
	return MI_SHADOW_IMPL_GetOutputPortBuf(args[0], args[1], args[2], args + 0x26,
					       args + 4, args + 0x30, args + 0x24);
}

u32 MI_SHADOW_IOCTL_GetInputPortBuf(void *context, u32 *args)
{
	mutex_lock(&(*(struct mutex *)((char *)&mi_shadow_data + 0x0)));
	*(struct mutex **)((u8 *)context + 8) = &(*(struct mutex *)((char *)&mi_shadow_data + 0x0));
	return MI_SHADOW_IMPL_GetInputPortBuf(args[0], args[1], args[2],
					      &args[4], &args[0x24]);
}

u32 MI_SHADOW_IOCTL_FinishBuf(void *context, u32 *args)
{
	mutex_lock(&(*(struct mutex *)((char *)&mi_shadow_data + 0x0)));
	*(struct mutex **)((u8 *)context + 8) = &(*(struct mutex *)((char *)&mi_shadow_data + 0x0));
	return MI_SHADOW_IMPL_FinishBuf(args[0], args[1]);
}

u32 MI_SHADOW_IOCTL_RewindBuf(void *context, u32 *args)
{
	mutex_lock(&(*(struct mutex *)((char *)&mi_shadow_data + 0x0)));
	*(struct mutex **)((u8 *)context + 8) = &(*(struct mutex *)((char *)&mi_shadow_data + 0x0));
	return MI_SHADOW_IMPL_RewindBuf(args[0], args[1]);
}

u32 MI_SHADOW_IOCTL_WaitOnInputTaskAvailable(void *context, u32 *args)
{
	return MI_SHADOW_IMPL_WaitOnInputTaskAvailable(args[0], args[1]);
}

u32 MI_SHADOW_IOCTL_WaitCallback(void *context, u32 *args)
{
	return MI_SHADOW_IMPL_WaitCallBack(args[0], args[0x20], args + 3, args + 7,
					  args + 0xb, args + 0xc, args + 2);
}

int MI_SHADOW_IOCTL_SetCallbackResult(void *context, u32 *args)
{
	MI_SHADOW_IMPL_SetCallbackResult(args[0], args[1]);
	return 0;
}

u32 MI_SHADOW_IOCTL_SetChannelStatus(void *context, u32 *args)
{
	const u8 *bytes = (const u8 *)args;

	return MI_SHADOW_IMPL_SetChannelStatus(args[0], args[1], args[2],
					       bytes[12], bytes[13], bytes[14]);
}

u32 MI_SHADOW_IOCTL_SetInputPortBufExtConf(void *context, u32 *args)
{
	return MI_SHADOW_IMPL_SetInputPortBufExtConf((int *)args[0], args[1],
						    args[2], (u16 *)(args + 3));
}

u32 MI_SHADOW_IOCTL_SetOutputPortBufExtConf(void *context, u32 *args)
{
	return MI_SHADOW_IMPL_SetOutputPortBufExtConf((int *)args[0], args[1],
						     args[2], (u16 *)(args + 3));
}

u32 MI_SHADOW_IOCTL_ExitEventThread(void *context, u32 *args)
{
	mutex_lock(&(*(struct mutex *)((char *)&mi_shadow_data + 0x0)));
	*(struct mutex **)((u8 *)context + 8) = &(*(struct mutex *)((char *)&mi_shadow_data + 0x0));
	return MI_SHADOW_IMPL_ExitEventThread(args[0]);
}

u32 MI_SHADOW_IOCTL_CopyDumpBufFromUser(void *context, u32 *args)
{
	mutex_lock(&(*(struct mutex *)((char *)&mi_shadow_data + 0x0)));
	*(struct mutex **)((u8 *)context + 8) = &(*(struct mutex *)((char *)&mi_shadow_data + 0x0));
	return MI_SHADOW_IMPL_CopyDumpBufFromUser(args[0], (const void __user *)args[1]);
}

void mi_shadow_process_exit(u32 *arg1, u32 arg2, u32 arg3, u32 arg4)
{
	MI_COMMON_Print("client [%d] disconnected, module:%s\n", arg1[1],
			*(const char **)(arg1[0] + 0x0c), arg1, arg4);
	MI_SHADOW_IMPL_DeInit();
}

void mi_shadow_process_init(u32 *arg1, u32 arg2, u32 arg3, u32 arg4)
{
	MI_COMMON_Print("client [%d] connected, module:%s\n", arg1[1],
			*(const char **)(arg1[0] + 0x0c), arg1, arg4);
	MI_SHADOW_IMPL_Init();
}

void *MI_DEVICE_WrapperFunction(u32 cmd)
{
	u32 index = cmd & 0xff;

	if (index < 0xe)
		return ((void * *)((char *)&mi_shadow_data + 0x24))[index];
	return NULL;
}

u32 MI_DEVICE_GetDebugLevel(void)
{
	return (*(u32 *)((char *)&mi_shadow_data + 0x5c));
}

bool MI_DEVICE_IsDebugFileMatch(const char *file)
{
    const char *base;

    if (((char *)((char *)mi_shadow_bss + 0x5c))[0] == '\0')
        return false;
    base = strrchr(file, '/');
    if (base)
        file = base + 1;
    return strstr(((char *)((char *)mi_shadow_bss + 0x5c)), file) != NULL;
}

bool MI_DEVICE_IsDebugFuncMatch(const char *name)
{
	const char *pattern = ((char *)((char *)mi_shadow_bss + 0x5c)) + 0x100;

	if (*pattern == '\0')
		return false;
	return strstr(pattern, name) != NULL;
}

u32 MI_DEVICE_Instance(void)
{
	return (u32)&(*(u32 *)((char *)&mi_shadow_data + 0x60));
}

u32 MI_DEVICE_GetSelfDir(void)
{
	return (*(u32 *)((char *)&mi_shadow_data + 0x68));
}

u32 _MI_SHADOW_BarrierInputTask(void)
{
	return 0;
}

u32 _MI_SHADOW_BarrierAsyncOutputTask(void)
{
	return 0;
}

u32 _MI_SHADOW_BufQueue_GetStatus(u8 *queue, u32 key)
{
	const char *const name = "_MI_SHADOW_BufQueue_GetStatus";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	u8 *node, *head;
	unsigned int line;

	if (!queue)
		line = 0x2c3;
	else if (!*queue)
		line = 0x2c4;
	else if (!key)
		line = 0x2c5;
	else {
		up((struct semaphore *)(queue + 4));
		head = queue + 0x20;
		node = *(u8 **)head;
		while (node != head) {
			if (*(u32 *)(node - 8) == key)
				return *(u32 *)(node - 0x38);
			node = *(u8 **)node;
		}
		down((struct semaphore *)(queue + 4));
		return 0;
	}
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Param Err\n\033[0m", name, line);
	return 0;
}

u32 _MI_SHADOW_GetSysBufInfo(u32 sys_drv_handle, u32 handle)
{
	const char *const name = "_MI_SHADOW_GetSysBufInfo";
	const char *const file =
		"/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/"
		"sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	struct semaphore *sem = (struct semaphore *)((u8 *)((char *)mi_shadow_bss + 0x26c));
	int *buf_handle_data;
	int buf_info = 0;

	down(sem);
	buf_handle_data = idr_find(&(*(struct idr *)((char *)mi_shadow_bss + 0x290)), handle);
	if (!buf_handle_data) {
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;32m[MI INFO]:%s[%d]: Can't find, hBufHandle:0x%x\n\033[0m",
				name, 0x49d, handle);
		up(sem);
		return 0;
	}

	idr_remove(&(*(struct idr *)((char *)mi_shadow_bss + 0x290)), handle);
	up(sem);
	if (!mi_sys_UnmapBufToMultiUserVirAddr(sys_drv_handle, buf_handle_data,
					      &buf_info))
		return buf_info;

	if (MI_DEVICE_GetDebugLevel() ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;31m[MI ERR ]: %s[%d]: Can't Find Unmap Buf To User\n\033[0m",
			name, 0x4a7);
	return 0;
}

int _MI_SHADOW_SetTraceLevel(int (*print)(void *, void *, const char *, ...),
			    void *seq, u32 dev_id, u32 argc, char **argv,
			    u8 *device)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	const char *const dump_name = "_MI_SHADOW_IMPL_ShowBufStl";
	const char *const assert_fmt = "[%s][%s][%d]Case %s BUG ON!!!\n";
	unsigned long value;
	u32 channel_count, channel_id;

	printk(KERN_DEBUG " _MI_SHADOW_SetTraceLevel pstDevInfo:[0x%p]\n",
	       device);
	if (argc > 1) {
		value = simple_strtol(argv[1], NULL, 10);
		if (value <= 7)
			*(u32 *)(device + 0x4) = value;
		if (argc > 2) {
			value = simple_strtol(argv[2], NULL, 10);
			if (value <= 1)
				*(u32 *)device = value;
		}
	}

	/* Stock code reads the trace level before asserting that device exists. */
	if (*(u32 *)(device + 0x4) == 7) {
		if (!device) {
			printk(assert_fmt, file, dump_name, 1518, "!pstDevInfo");
			BUG();
		}
		channel_count = *(u32 *)(device + 0x20);
		printk(KERN_DEBUG "--------------------- %s %d dump stl -----------------------\n",
		       dump_name, 1521);

		for (channel_id = 0; channel_id < channel_count; channel_id++) {
			u8 *channel = *(u8 **)(device + 0xa4) + channel_id * 0x64;
			u32 direction;

			if (!*channel)
				continue;
			printk(KERN_DEBUG "\nChannel[%d] Queue List >>>>\n", channel_id);

			for (direction = 0; direction < 2; direction++) {
				unsigned long queue_addr = (unsigned long)channel +
							   (direction ? 0x34 : 0x4);
				u8 *queue = (u8 *)queue_addr;
				struct semaphore *sem;
				u32 index;

				if (!queue) {
					printk(assert_fmt, file, dump_name,
					       direction ? 1540 : 1529, "!q");
					BUG();
				}
				sem = (struct semaphore *)(queue + 0x4);
				up(sem);
				if (!direction)
					printk(KERN_DEBUG " %6s %5s %5s %8s %8s %6s\n",
					       "Queue", "ChnId", "index", "status",
					       "bufinfo", "inlist");

				for (index = 0; index < *(u32 *)(queue + 0x2c); index++) {
					u8 *entry = *(u8 **)(queue + 0x28) + index * 0x48;
					u32 status = *(u32 *)entry;
					struct list_head *link = (struct list_head *)(entry + 0x38);

					printk(KERN_DEBUG " %6s %5d %5d %8s %8p %6s\n",
					       direction ? "Output" : "Input", channel_id,
					       index, status < 9 ? mi_shadow_rodata_00a4[status] : "unknown",
					       *(void **)(entry + 0x30),
					       link->next == link ? "no" : "yes");
				}
				down(sem);
			}
		}
		printk(KERN_DEBUG "--------------------- %s %d dump end -----------------------\n",
		       dump_name, 1550);
	}

	printk(KERN_DEBUG "_MI_SHADOW_SetTraceLevel Dev[%d] level[%d] mode[%d]\n",
	       *(u32 *)(device + 0x14), *(u32 *)(device + 0x4), *(u32 *)device);
	return 0;
}

void _MI_SHADOW_BufQueue_Deinit(u32 dev_id, u8 *queue)
{
	const char *const name = "_MI_SHADOW_BufQueue_Deinit";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	struct semaphore *sem;
	int i;

	if (!queue || !*queue) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Param Err\n\033[0m",
						name, queue ? 0x1d5 : 0x1d4);
		return;
	}

	sem = (struct semaphore *)(queue + 4);
	up(sem);
	INIT_LIST_HEAD((struct list_head *)(queue + 0x20));

	for (i = 0; i < *(int *)(queue + 0x2c); i++) {
		u8 *entry = *(u8 **)(queue + 0x28) + i * 0x48;

		if (*(u32 *)entry == 4) {
			_MI_SHADOW_GetSysBufInfo(dev_id, *(u32 *)(entry + 0x34));
			*(u32 *)(entry + 0x34) = 0;
			*(u32 *)entry = 5;
		}
	}

	kfree(*(void **)(queue + 0x28));
	*(int *)(queue + 0x2c) = 0;
	*queue = 0;
	down(sem);
}

u8 *_MI_SHADOW_GetDevInfo(u32 dev_id)
{
	const char *name = "_MI_SHADOW_GetDevInfo";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	struct semaphore *lock = (struct semaphore *)((u8 *)((char *)mi_shadow_bss + 0x26c));
	struct list_head *head = (struct list_head *)(((u8 *)((char *)mi_shadow_bss + 0x26c)) + 0x1c);
	struct list_head *node, *next;
	u8 *entry;

	if (!((u8 *)((char *)mi_shadow_bss + 0x26c))[0x4c]) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: MI SHADOW not initialized\n\033[0m", name, 0x3c6);
		return NULL;
	}
	down(lock);
	list_for_each_safe(node, next, head) {
		entry = (u8 *)node - 8;
		if (entry && *(u32 *)(entry + 0x24) == dev_id) {
			up(lock);
			return entry;
		}
	}
	up(lock);
	return NULL;
}

int _MI_SHADOW_BufQueue_Reset(u32 dev_id, u8 *queue)
{
 const char *const name = "_MI_SHADOW_BufQueue_Reset";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
 static const char *const statuses[] = { "min", "unconfig", "configed", "prepared", "using", "done", "retry", "polling", "max" };
 u8 *entry, *node, *head;
 int i, count, line;
 u32 status;
 if (!queue || !*queue) {
  line = queue ? 0x213 : 0x212;
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Param Err\n\033[0m", name, line);
  return -22;
 }
 if (!_MI_SHADOW_GetDevInfo(dev_id) && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Cannot find DevInfo\n\033[0m", name, 0x218);
 up((struct semaphore *)(queue + 4));
 for (i = 0; i < *(int *)(queue + 0x2c); i++) {
  entry = *(u8 **)(queue + 0x28) + i * 0x48;
  if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file)) {
   status = *(u32 *)entry;
   MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: index: %5d status:%8s bufInfo:0x%8p inlist:%6s\n\033[0m", name, 0x222, i, status < 9 ? statuses[status] : "unknown", *(void **)(entry + 0x30), *(u8 **)(entry + 0x38) == entry + 0x38 ? "no" : "yes");
  }
  if (*(u8 **)(entry + 0x38) != entry + 0x38) {
   status = *(u32 *)entry;
   if (status == 4) {
    _MI_SHADOW_GetSysBufInfo(dev_id, *(u32 *)(entry + 0x34));
    *(u32 *)(entry + 0x34) = 0;
   }
   *(u32 *)entry = (status == 4 || status == 3 || status == 5 || status == 6) ? 5 : 1;
  }
 }
 count = 0;
 head = queue + 0x20;
 for (node = *(u8 **)head; node != head; node = *(u8 **)node)
  if (*(u32 *)(node - 0x38) == 1) count++;
 i = count == *(int *)(queue + 0x2c) ? 0 : -22;
 down((struct semaphore *)(queue + 4));
 return i;
}

bool _MI_SHADOW_IMPL_CheckDevExist(void *dev_info)
{
 void *head = ((u8 *)((char *)mi_shadow_bss + 0x26c)) + 0x1c;
 void *node, *next;
 bool found = false;

 if (!((u8 *)((char *)mi_shadow_bss + 0x26c))[0x4c])
  return false;
 down((struct semaphore *)((u8 *)((char *)mi_shadow_bss + 0x26c)));
 if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch("_MI_SHADOW_IMPL_CheckDevExist") ||
     MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c"))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: DevInfo: 0x%p\n\033[0m", "_MI_SHADOW_IMPL_CheckDevExist", 0x980, dev_info);
 node = *(void **)head;
 next = *(void **)node;
 while (node != head) {
  if ((u8 *)node - 8 == (u8 *)dev_info) {
   found = true;
   break;
  }
  node = next;
  next = *(void **)node;
 }
 up((struct semaphore *)((u8 *)((char *)mi_shadow_bss + 0x26c)));
 return found;
}

int _MI_SHADOW_BufQueue_GetStl_Num(void *queue, u32 value)
{
	char *base = queue;
	void *node, *head;
	int count = 0;

	if (!queue) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c", "_MI_SHADOW_BufQueue_GetStl_Num", 0x303, "!queue");
		BUG();
	}
	up((struct semaphore *)(base + 4));
	head = base + 0x20;
	for (node = *(void **)head; node != head; node = *(void **)node)
		if (*(u32 *)((char *)node - 0x38) == value)
			count++;
	down((struct semaphore *)(base + 4));
	return count;
}

u32 _MI_SHADOW_OnPreProcessInputTask(u32 arg1, u32 *input_task,
				   u8 *buf_config, void *user_data)
{
	const char *const name = "_MI_SHADOW_OnPreProcessInputTask";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	const char *condition;
	int line;
	u32 channel_id, result;
	u8 *channels, *channel;

	if (!input_task) {
		line = 0x6af;
		condition = "!pstInputTask";
		goto invalid;
	}
	if (!buf_config) {
		line = 0x6b0;
		condition = "!pstBufConfig";
		goto invalid;
	}
	if (!user_data) {
		line = 0x6b1;
		condition = "!pUsrData";
		goto invalid;
	}
	if (!_MI_SHADOW_IMPL_CheckDevExist(user_data))
		return 2;

	channel_id = *input_task;
	channels = *(u8 **)((u8 *)user_data + 0xa4);
	if (!channels) {
		line = 0x6b9;
		condition = "!pstDevInfo->pstChnRes";
		goto invalid;
	}
	channel = (u8 *)((unsigned long)channels + channel_id * 100);
	if (!channel) {
		line = 0x6ba;
		condition = "!pstChnRes";
		goto invalid;
	}
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;32m[MI INFO]:%s[%d]: u32ChnId:%u bChnEnable:%u\n\033[0m",
			name, 0x6bd, channel_id, (unsigned int)*channel);
	if (!*channel)
		return 2;

	result = _MI_SHADOW_BufQueue_GetStl_Num(channel + 4, 2) <= 0;
	if (!result)
		buf_config[4] = 0;
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;32m[MI INFO]:%s[%d]: ret[0x%x]\n\033[0m",
			name, 0x6cc, result);
	return result;

invalid:
	printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, condition);
	BUG();
}

int _MI_SHADOW_OnGetOutputPortBindCapability(u32 arg1, u32 arg2,
						      u32 arg3, u32 *capability)
{
	if (capability == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c",
		       "_MI_SHADOW_OnGetOutputPortBindCapability", 0x8a6,
		       "pstPortBindCaps == NULL");
		BUG();
	}
	*(u32 *)((u8 *)capability + 12) = 0x1f;
	return 0;
}

u32 _MI_SHADOW_OnGetInputPortBindCapability(u32 arg1, u32 arg2, u32 arg3, u32 *caps)
{
    if (!caps) {
        printk("[%s][%s][%d]Case %s BUG ON!!!\n",
               "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c",
               "_MI_SHADOW_OnGetInputPortBindCapability", 0x897,
               "pstPortBindCaps == NULL");
        BUG();
    }
    *(u32 *)((u8 *)caps + 0xc) = 0x1f;
    return 0;
}

int _MI_SHADOW_CheckOutputTaskStatus(u32 arg1, u32 *output_task,
				     u32 elapsed_ms, u8 *user_data)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	const char *const name = "_MI_SHADOW_CheckOutputTaskStatus";
	const char *condition;
	u8 *channel;
	u32 channel_id, status;
	int line, result;

	if (!output_task) {
		condition = "!pstOutputTask";
		line = 0x816;
		goto fail;
	}
	if (!user_data) {
		condition = "!pUsrData";
		line = 0x817;
		goto fail;
	}
	if (!_MI_SHADOW_IMPL_CheckDevExist(user_data))
		return 3;

	channel_id = output_task[0];
	channel = *(u8 **)(user_data + 0xa4) + channel_id * 0x64;
	if (!output_task[4]) {
		condition = "!pstOutputTask->pastOutputPortBufInfo[0]";
		line = 0x820;
		goto fail;
	}

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;32m[MI INFO]:%s[%d]: u32ChnId:%u bChnEnable:%u BufInfo0x%p\n\033[0m",
			name, 0x823, channel_id, (unsigned int)*channel,
			(void *)output_task[4]);

	status = _MI_SHADOW_BufQueue_GetStatus(channel + 0x34, output_task[4]);
	if (status == 5)
		result = 1;
	else if (status == 6)
		result = 3;
	else
		result = 0;

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;32m[MI INFO]:%s[%d]: Stl Status:%d ret:0x%x\n\033[0m",
			name, 0x837, (s32)status, (unsigned int)result);
	return result;

fail:
	printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, condition);
	BUG();
}

u32 _MI_SHADOW_CheckInputTaskStatus(void *arg1, u32 *input_task, u32 arg3,
				   u8 *user_data)
{
	const char *const name = "_MI_SHADOW_CheckInputTaskStatus";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	const char *condition;
	int line;
	u8 *channel;
	u32 channel_id, status, result;

	if (!input_task) {
		condition = "!pstInputTask";
		line = 0x718;
		goto fail;
	}
	if (!user_data) {
		condition = "!pUsrData";
		line = 0x719;
		goto fail;
	}
	if (!_MI_SHADOW_IMPL_CheckDevExist(user_data))
		return 3;

	channel_id = input_task[0];
	channel = *(u8 **)(user_data + 0xa4) + channel_id * 100;
	if (!input_task[3]) {
		condition = "!pstInputTask->pastInputPortBufInfo[0]";
		line = 0x722;
		goto fail;
	}

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;32m[MI INFO]:%s[%d]: u32ChnId:%u bChnEnable:%u BufInfo0x%p\n\033[0m",
			name, 0x724, channel_id, (unsigned int)*channel,
			(void *)input_task[3]);

	status = _MI_SHADOW_BufQueue_GetStatus(channel + 4, input_task[3]);
	if (status == 5)
		result = 1;
	else if (status == 6)
		result = 2;
	else
		result = 0;

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;32m[MI INFO]:%s[%d]: ret[0x%x], stl_status[%d]\n\033[0m",
			name, 0x738, result, (s32)status);
	return result;

fail:
	printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, condition);
	BUG();
}

int _MI_SHADOW_BufQueue_Init(u8 *queue)
{
 const char *name = "_MI_SHADOW_BufQueue_Init";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
 u32 line; u8 *entries; struct list_head *head;
 if (!queue) line = 0x1b9;
 else if (*queue) line = 0x1bb;
 else {
  sema_init((struct semaphore *)(queue + 4), 1);
  head = (struct list_head *)(queue + 0x20);
  INIT_LIST_HEAD(head);
  up((struct semaphore *)(queue + 4));
  entries = kzalloc(0x90, GFP_KERNEL);
  *(u8 **)(queue + 0x28) = entries;
  *(u32 *)entries = 1;
  *(u8 **)(entries + 0x40) = queue;
  list_add_tail((struct list_head *)(entries + 0x38), head);
  *(u32 *)(entries + 0x48) = 1;
  *(u8 **)(entries + 0x88) = queue;
  list_add_tail((struct list_head *)(entries + 0x80), head);
  *(u32 *)(queue + 0x2c) = 2;
  *queue = 1;
  down((struct semaphore *)(queue + 4));
  return 0;
 }
 if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Param Err\n\033[0m", name, line);
 return -EINVAL;
}

void *_MI_SHADOW_BufQueue_GetStl(u8 *queue, u32 status, u32 value)
{
	const char *name = "_MI_SHADOW_BufQueue_GetStl";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	struct list_head *head, *node, *next;
	u8 *entry = NULL;
	u32 line;

	if (!queue) line = 0x2e4;
	else if (!*queue) line = 0x2e5;
	else if (!status && !value) line = 0x2e6;
	else {
		up((struct semaphore *)(queue + 4));
		head = (struct list_head *)(queue + 0x20);
		list_for_each_safe(node, next, head) {
			u8 *item = (u8 *)node - 0x38;
			if (status ? *(u32 *)item == status : *(u32 *)(item + 0x30) == value) {
				entry = item;
				list_del(node);
				break;
			}
		}
		down((struct semaphore *)(queue + 4));
		return entry;
	}
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Param Err\n\033[0m", name, line, 0);
	return NULL;
}

int _MI_SHADOW_BufQueue_SetStl(u8 *queue, u32 *entry, u32 status, u32 *data, u32 value)
{
	const char *name = "_MI_SHADOW_BufQueue_SetStl";
	char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	struct list_head *head, *node;
	u32 line = 0, old;
	bool valid = false;

	if (!queue) line = 0x263;
	else if (!entry) line = 0x264;
	else if (!*queue) line = 0x265;
	else if (!status) line = 0x266;
	if (line) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Param Err\n\033[0m", name, line, 0);
		return -EINVAL;
	}
	up((struct semaphore *)(queue + 4));
	old = *entry;
	if (old == status) valid = true;
	else switch (status) {
	case 1:
		if (old == 5 || old == 6) {
			memset(entry + 2, 0, 0x28);
			entry[12] = 0;
			valid = true;
		}
		break;
	case 2:
		if (old == 1) {
			if (data) memcpy(entry + 2, data, 0x28);
			valid = true;
		}
		break;
	case 3:
		if (old == 2 || old == 7) {
			if (!value) {
				memset(entry + 2, 0, 0x28);
				entry[12] = 0;
			} else entry[12] = value;
			valid = true;
		}
		break;
	case 4: valid = old == 3; break;
	case 5: valid = old == 3 || old == 4; break;
	case 6: valid = old == 4; break;
	case 7: valid = old == 2; break;
	}
	if (valid) {
		*entry = status;
		head = (struct list_head *)(queue + 0x20);
		list_for_each(node, head) {
			if ((u8 *)node - 0x38 == (u8 *)entry) {
				if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch("BufQueue_PutStl") || MI_DEVICE_IsDebugFileMatch(file))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Buf already exists\n\033[0m", "BufQueue_PutStl", 0x13a, 0);
				goto invalid;
			}
		}
		list_add_tail((struct list_head *)(entry + 14), head);
		down((struct semaphore *)(queue + 4));
		return 0;
	}
invalid:
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: status:%d stl_status:%d ret:%d\n\033[0m", name, 0x2b7, status, *entry, -EINVAL);
	down((struct semaphore *)(queue + 4));
	return -EINVAL;
}

u32 _MI_SHADOW_DequeueOutputTask(u32 arg1, u32 *task, u8 *context)
{
	const char *const name = "_MI_SHADOW_DequeueOutputTask";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	const char *condition;
	u8 *channel, *queue;
	u32 *entry;
	u32 channel_id, line, result;

	if (!task) {
		line = 0x7dd;
		condition = "!pstOutputTask";
		goto invalid;
	}
	if (!context) {
		line = 0x7de;
		condition = "!pUsrData";
		goto invalid;
	}
	if (!_MI_SHADOW_IMPL_CheckDevExist(context))
		return 3;

	channel_id = task[0];
	channel = *(u8 **)(context + 0xa4) + channel_id * 100;
	queue = channel + 0x34;
	if (!task[4]) {
		line = 0x7e8;
		condition = "!pstOutputTask->pastOutputPortBufInfo[0]";
		goto invalid;
	}
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;32m[MI INFO]:%s[%d]: u32ChnId:%u bChnEnable:%u BufInfo0x%p\n\033[0m",
			name, 0x7eb, channel_id, *channel, (void *)task[4]);

	entry = _MI_SHADOW_BufQueue_GetStl(queue, 0, task[4]);
	if (entry) {
		result = *entry == 5 ? 1 : 3;
		_MI_SHADOW_BufQueue_SetStl(queue, entry, 1, NULL, 0);
	} else {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: lost the Stl\n\033[0m",
				name, 0x7ff);
		result = 3;
	}
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: ret[0x%x]\n\033[0m",
					 name, 0x803, result);
	return result;

invalid:
	printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, condition);
	BUG();
}

u32 _MI_SHADOW_EnqueueAsyncOutputTask_Impl(u32 *task, u8 *context)
{
	const char *name = "_MI_SHADOW_EnqueueAsyncOutputTask";
	char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	u8 *channel = *(u8 **)(context + 0xa4) + task[0] * 100;
	u8 *queue = channel + 0x34;
	u32 *entry, *buffer;
	struct list_head *head, *node;
	int entry_size, buffer_size;
	u32 result;

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: u32ChnId:%u bChnEnable:%u\n\033[0m", name, 0x7ae, task[0], *channel);
	if (!*channel) return 3;
	entry = _MI_SHADOW_BufQueue_GetStl(queue, 7, 0);
	if (!entry) result = 2;
	else {
		entry_size = entry[2] == 0 ? entry[6] : entry[2] == 1 ? 0 : -EINVAL;
		buffer = (u32 *)task[4];
		buffer_size = buffer[4] == 0 ? buffer[12] : buffer[4] == 1 ? buffer[27] : -EINVAL;
		if (entry_size != buffer_size) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Drop Stl For Unsuitable BufSize, conf[%d] Buf[%d]\n\033[0m", name, 0x7bb, entry_size, buffer_size);
			if (!queue) {
				if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch("_MI_SHADOW_BufQueue_ResetStl") || MI_DEVICE_IsDebugFileMatch(file))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Param Err\n\033[0m", "_MI_SHADOW_BufQueue_ResetStl", 0x1fd, 0);
			} else {
				up((struct semaphore *)(channel + 0x38));
				head = (struct list_head *)(channel + 0x54);
				list_for_each(node, head) {
					if ((u8 *)node - 0x38 == (u8 *)entry) goto found;
				}
				*entry = 1;
				list_add_tail((struct list_head *)(entry + 14), head);
found:
				down((struct semaphore *)(channel + 0x38));
			}
			return 3;
		}
		if (_MI_SHADOW_BufQueue_SetStl(queue, entry, 3, NULL, (u32)buffer) &&
		    (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file)))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: %s %d Failed to queue a prepared buf\n\033[0m", name, 0x7c2, name, 0x7c2);
		result = 0;
	}
	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: ret[0x%x]\n\033[0m", name, 0x7ca, result);
	return result;
}

u32 _MI_SHADOW_EnqueueAsyncOutputTask(u32 arg1, u32 *task, u8 *context)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	const char *const name = "_MI_SHADOW_EnqueueAsyncOutputTask";

	if (!task || !context) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name,
		       task ? 0x7a3 : 0x7a2, task ? "!pUsrData" : "!pstOutputTask");
		BUG();
	}

	if (!_MI_SHADOW_IMPL_CheckDevExist(context))
		return 3;

	return _MI_SHADOW_EnqueueAsyncOutputTask_Impl(task, context);
}

u32 _MI_SHADOW_OnPollingAsyncOutputTaskConfig(u32 arg1, u32 *out_buf_config,
					     u32 arg3, u8 *context)
{
	const char *const name = "_MI_SHADOW_OnPollingAsyncOutputTaskConfig";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	u32 *channel_count;
	u8 *queue = NULL;
	u32 *entry = NULL;
	u32 channel_id, result;

	if (!context || !out_buf_config) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, __func__,
		       context ? 0x84d : 0x84c,
		       context ? "!pstOutBufConfig" : "!pUsrData");
		BUG();
	}

	if (!_MI_SHADOW_IMPL_CheckDevExist(context))
		return 0x1c;

	channel_count = (u32 *)(context + 0x20);
	for (channel_id = 0; channel_id < READ_ONCE(*channel_count); channel_id++) {
		u8 *channel = *(u8 **)(context + 0xa4) + channel_id * 0x64;

		if (!*channel)
			continue;
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: u32ChnId:%u\n\033[0m",
						 name, 0x85b, channel_id);

		queue = channel + 0x34;
		if (_MI_SHADOW_BufQueue_GetStl_Num(queue, 7))
			continue;
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: No Polling Buf\n\033[0m",
						 name, 0x864);
		if (_MI_SHADOW_BufQueue_GetStl_Num(queue, 2) <= 0)
			continue;

		entry = _MI_SHADOW_BufQueue_GetStl(queue, 2, 0);
		if (!entry)
			continue;
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Get A Configured Buf\n\033[0m",
						 name, 0x86f);
		break;
	}

	/* Stock rechecks the count here, so a concurrent change can leave entry NULL. */
	if (channel_id == READ_ONCE(*channel_count))
		return 0x1c;

	out_buf_config[0] = channel_id;
	*(u8 *)(out_buf_config + 1) = 1;
	memcpy(out_buf_config + 4, entry + 2, 0x28);

	result = _MI_SHADOW_BufQueue_SetStl(queue, entry, 7, NULL, 0) ? 0x1c : 0;
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: ret[0x%x]\n\033[0m",
					 name, 0x884, result);
	return result;
}

u32 _MI_SHADOW_DequeueInputTask(u32 arg1, u32 *task, u8 *context)
{
	const char *const name = "_MI_SHADOW_DequeueInputTask";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	const char *condition;
	u8 *channel, *queue;
	u32 *entry;
	u32 channel_id, line, result;

	if (!task) {
		line = 0x74c;
		condition = "!pstInputTask";
		goto invalid;
	}
	if (!context) {
		line = 0x74d;
		condition = "!pUsrData";
		goto invalid;
	}
	if (!_MI_SHADOW_IMPL_CheckDevExist(context))
		return 3;

	channel_id = task[0];
	channel = *(u8 **)(context + 0xa4) + channel_id * 100;
	queue = channel + 4;
	if (!task[3]) {
		line = 0x757;
		condition = "!pstInputTask->pastInputPortBufInfo[0]";
		goto invalid;
	}
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;32m[MI INFO]:%s[%d]: u32ChnId:%u bChnEnable:%u, BufInfo0x%p\n\033[0m",
			name, 0x75a, channel_id, *channel, (void *)task[3]);

	entry = _MI_SHADOW_BufQueue_GetStl(queue, 0, task[3]);
	if (entry) {
		switch (*entry) {
		case 5:
			result = 1;
			break;
		case 6:
			result = 2;
			break;
		default:
			result = 3;
			break;
		}
		_MI_SHADOW_BufQueue_SetStl(queue, entry, 1, NULL, 0);
	} else {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: lost the Stl\n\033[0m",
				name, 0x770);
		result = 3;
	}
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: ret[0x%x]\n\033[0m",
					 name, 0x773, result);
	return result;

invalid:
	printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, condition);
	BUG();
}

u32 _MI_SHADOW_EnqueueInputTask(u32 arg1, u32 *task, u32 arg3, u8 *user_data)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	const char *const name = "_MI_SHADOW_EnqueueInputTask";
	u8 *channel, *queue;
	u32 *entry;
	u32 channel_id, result;

	if (!task || !user_data) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name,
		       task ? 0x6e1 : 0x6e0, task ? "!pUsrData" : "!pstInputTask");
		BUG();
	}

	if (!_MI_SHADOW_IMPL_CheckDevExist(user_data))
		return 3;

	channel_id = task[0];
	channel = *(u8 **)(user_data + 0xa4) + channel_id * 0x64;
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: u32ChnId:%u bChnEnable:%u\n\033[0m",
					name, 0x6ec, channel_id, (u32)*channel);
	if (!*channel)
		return 3;

	queue = channel + 4;
	entry = _MI_SHADOW_BufQueue_GetStl(queue, 2, 0);
	if (!entry) {
		result = 2;
	} else {
		if (_MI_SHADOW_BufQueue_SetStl(queue, entry, 3, NULL, task[3]) &&
		    (MI_DEVICE_GetDebugLevel() > 1 ||
		     MI_DEVICE_IsDebugFuncMatch(name) ||
		     MI_DEVICE_IsDebugFileMatch(file)))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Failed to queue prepared\n\033[0m",
						name, 0x6f5);
		/* The stock callback returns success even if SetStl fails. */
		result = 0;
	}

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: ret[0x%x]\n\033[0m",
					name, 0x6fd, result);
	return result;
}

u32 MI_SHADOW_IMPL_WaitCallBack(u32 device, u32 arg2, u32 *source,
			       u32 *dest, u32 *count, u32 *user_strings,
			       u32 *event)
{
	const char *const name = "MI_SHADOW_IMPL_WaitCallBack";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	struct semaphore *lock = (struct semaphore *)((u8 *)((char *)mi_shadow_bss + 0x26c));
	struct list_head *head = (struct list_head *)(((u8 *)((char *)mi_shadow_bss + 0x26c)) + 0x1c);
	struct list_head *node, *next;
	wait_queue_head_t *wait;
	u8 *dev_info;
	u32 status = 0x1f;
	unsigned int i;

	if (!((u8 *)((char *)mi_shadow_bss + 0x26c))[0x4c]) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: MI SHADOW not initialized\n\033[0m",
						 name, 0x31c);
		return 0x1f;
	}

	down(lock);
	list_for_each_safe(node, next, head) {
		dev_info = (u8 *)node - 8;
		if (dev_info && *(u32 *)(dev_info + 0x24) == device)
			break;
	}
	up(lock);
	if (node == head) {
		*event = 0x13;
		return 0x1f;
	}

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: wait_event_interruptible:bReceiveEevnt=%d\n\033[0m",
					 name, 0x333, *(u32 *)(dev_info + 0x5c));

	wait = (wait_queue_head_t *)(dev_info + 0x28);
	/* The stock caller continues after an interrupted wait. */
	wait_event_interruptible(*wait, *(u32 *)(dev_info + 0x5c));

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: wait_event_interruptible:bReceiveEevnt=%d lastexent%d\n\033[0m",
					 name, 0x335, *(u32 *)(dev_info + 0x5c),
					 *(u32 *)(dev_info + 0xa8));
	if (*(u32 *)(dev_info + 0xa8) == 0x13) {
		*event = 0x13;
		return 0;
	}

	down(lock);
	*(u32 *)(dev_info + 0x5c) = 0;
	list_for_each_safe(node, next, head) {
		dev_info = (u8 *)node - 8;
		if (!dev_info || *(u32 *)(dev_info + 0x24) != device)
			continue;

		*event = *(u32 *)(dev_info + 0xa8);
		if (*(u32 *)(dev_info + 0xa8) < 4) {
			for (i = 0; i < 4; i++)
				source[i] = ((u32 *)(dev_info + 0x7c))[i];
			for (i = 0; i < 4; i++)
				dest[i] = ((u32 *)(dev_info + 0x8c))[i];
		} else if (*(u32 *)(dev_info + 0xa8) - 10 < 8) {
			*(u8 *)count = dev_info[0x9c];
			for (i = 0; i < dev_info[0x9c]; i++) {
				void __user *to = (void __user *)user_strings[i];
				const char *from = (*(char ***)(dev_info + 0xa0))[i];
				unsigned long uncopied;

				uncopied = copy_to_user(to, from, strlen(from));
				(void)uncopied;
			}
		}
		status = 0;
		break;
	}
	up(lock);
	return status;
}

u32 _MI_SHADOW_IMPL_SetWakeUpDevCallback(void *device, u32 event, const u32 *source, const u32 *dest, u8 flags, u32 value)
{
 u8 *dev = device;
 const char *name = "_MI_SHADOW_IMPL_SetWakeUpDevCallback";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
 long remaining;
 *(u32 *)(dev + 0x58) = 0x1f;
 *(u32 *)(dev + 0xa8) = event;
 if (source) { *(u32 *)(dev + 0x7c) = source[0]; *(u32 *)(dev + 0x80) = source[1]; *(u32 *)(dev + 0x84) = source[2]; *(u32 *)(dev + 0x88) = source[4]; }
 if (dest) { *(u32 *)(dev + 0x8c) = dest[0]; *(u32 *)(dev + 0x90) = dest[1]; *(u32 *)(dev + 0x94) = dest[2]; *(u32 *)(dev + 0x98) = dest[4]; }
 if (value) { *(u32 *)(dev + 0xa0) = value; *(dev + 0x9c) = flags; }
 if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: wake_up_interruptible pstDevInfo->stWaitCallback:before, event:(%d)\n\033[0m", name, 0x387, event);
 *(u32 *)(dev + 0x5c) = 1;
 wake_up_interruptible((wait_queue_head_t *)(dev + 0x28));
 if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: wake_up_interruptible pstDevInfo->stWaitCallback:after, event:(%d)\n\033[0m", name, 0x38a, event);
 if (event == 0x13) *(u32 *)(dev + 0x58) = 0;
 else {
  if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: wait_event_interruptible:bResultEevnt=%d\n\033[0m", name, 0x38e, *(u32 *)(dev + 0x60));
  remaining = wait_event_interruptible_timeout(*(wait_queue_head_t *)(dev + 0x40), *(u32 *)(dev + 0x60), 100);
  if (!remaining) {
   *(u32 *)(dev + 0x58) = 0x1f;
   if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: wait_event_interruptible_timeout:bResultEevnt=%d, timeout!!!\n\033[0m", name, 0x393, *(u32 *)(dev + 0x60));
  }
  if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: wait_event_interruptible:bResultEevnt=%d\n\033[0m", name, 0x395, *(u32 *)(dev + 0x60));
  *(u32 *)(dev + 0x60) = 0;
 }
 if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: hShadow:0x%x callback_result:%d\n\033[0m", name, 0x39d, *(u32 *)(dev + 0x24), *(u32 *)(dev + 0x58));
 return *(u32 *)(dev + 0x58);
}

u32 _MI_SHADOW_OnDumpDevAttr(void (*print)(void *, void *, const char *, ...),
			    void *seq, u32 unused, void *device)
{
	const char *name = "_MI_SHADOW_OnDumpDevAttr";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	const char *dump;

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m", name, 0x570, device);
	_MI_SHADOW_IMPL_SetWakeUpDevCallback(device, 5, NULL, NULL, 0, 0);
	dump = *(const char **)((u8 *)device + 0x64);
	if (!dump) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x574, "!pstDevInfo->pDumpBuf");
		BUG();
	}
	print(print, seq, "%s", dump);
	return 0;
}

int _MI_SHADOW_OnDumpChannelAttr(u32 arg1, u32 arg2, u32 arg3, void *pstDevInfo)
{
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_SHADOW_OnDumpChannelAttr") ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m", "_MI_SHADOW_OnDumpChannelAttr", 0x57d, pstDevInfo);
	_MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, 6, NULL, NULL, 0, 0);
	return 0;
}

int _MI_SHADOW_OnDumpInputPortAttr(u32 arg1, u32 arg2, u32 arg3, void *pstDevInfo)
{
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_SHADOW_OnDumpInputPortAttr") ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m", "_MI_SHADOW_OnDumpInputPortAttr", 0x588, pstDevInfo);
	_MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, 7, NULL, NULL, 0, 0);
	return 0;
}

int _MI_SHADOW_OnDumpOutPortAttr(u32 arg1, u32 arg2, u32 arg3, void *pstDevInfo)
{
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_SHADOW_OnDumpOutPortAttr") ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m", "_MI_SHADOW_OnDumpOutPortAttr", 0x593, pstDevInfo);
	_MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, 8, NULL, NULL, 0, 0);
	return 0;
}

u32 _MI_SHADOW_CmdDebugLevel(u32 arg1, u32 arg2, u32 arg3, u8 flags,
				u32 value, void *device)
{
	const char *const name = "_MI_SHADOW_CmdDebugLevel";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m",
					name, 0x634, device);
	return _MI_SHADOW_IMPL_SetWakeUpDevCallback(device, 0xb, NULL, NULL, flags, value);
}

u32 _MI_SHADOW_CmdCheckPoint(u32 arg1, u32 arg2, u32 arg3, u8 flags,
				u32 value, void *device)
{
	const char *const name = "_MI_SHADOW_CmdCheckPoint";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m",
					name, 0x63d, device);
	return _MI_SHADOW_IMPL_SetWakeUpDevCallback(device, 0xc, NULL, NULL, flags, value);
}

u32 _MI_SHADOW_CmdSelfChecking(u32 arg1, u32 arg2, u32 arg3, u8 flags,
				u32 value, void *device)
{
	const char *const name = "_MI_SHADOW_CmdSelfChecking";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m",
					name, 0x646, device);
	return _MI_SHADOW_IMPL_SetWakeUpDevCallback(device, 0xd, NULL, NULL, flags, value);
}

u32 _MI_SHADOW_CmdWorkModeEnable(u32 arg1, u32 arg2, u32 arg3, u8 flags,
				u32 value, void *device)
{
	const char *const name = "_MI_SHADOW_CmdWorkModeEnable";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m",
					name, 0x64f, device);
	return _MI_SHADOW_IMPL_SetWakeUpDevCallback(device, 0xe, NULL, NULL, flags, value);
}

u32 _MI_SHADOW_CmdChnEnable(u32 arg1, u32 arg2, u32 arg3, u8 flags, u32 value, void *device)
{
	const char *const name = "_MI_SHADOW_CmdChnEnable";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m", name, 0x658, device);
	return _MI_SHADOW_IMPL_SetWakeUpDevCallback(device, 0xf, NULL, NULL, flags, value);
}

u32 _MI_SHADOW_CmdDumpAllEnable(u32 arg1, u32 arg2, u32 arg3, u8 flags, u32 value, void *device)
{
	const char *name = "_MI_SHADOW_CmdDumpAllEnable";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m", name, 0x661, device);
	return _MI_SHADOW_IMPL_SetWakeUpDevCallback(device, 0x10, NULL, NULL, flags, value);
}

u32 _MI_SHADOW_CmdDumpImage(u32 arg1, u32 arg2, u32 arg3, u8 flags, u32 value, void *device)
{
	const char *name = "_MI_SHADOW_CmdDumpImage";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m", name, 0x66a, device);
	return _MI_SHADOW_IMPL_SetWakeUpDevCallback(device, 0x11, NULL, NULL, flags, value);
}

u32 _MI_SHADOW_IMPL_OnUnBindOutputPort(void *context, const u32 *source,
				const u32 *dest, void *device)
{
	const char *const name = "_MI_SHADOW_IMPL_OnUnBindOutputPort";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m",
					name, 0x471, device);
	return _MI_SHADOW_IMPL_SetWakeUpDevCallback(device, 3, source, dest, 0, 0);
}

u32 _MI_SHADOW_IMPL_OnUnBindInputPort(void *context, const u32 *source,
				const u32 *dest, void *device)
{
	const char *const name = "_MI_SHADOW_IMPL_OnUnBindInputPort";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m",
					name, 0x460, device);
	return _MI_SHADOW_IMPL_SetWakeUpDevCallback(device, 2, source, dest, 0, 0);
}

u32 _MI_SHADOW_IMPL_OnBindOutputPort(void *arg1, const u32 *source,
	const u32 *dest, u32 arg4, void *device)
{
	const char *const name = "_MI_SHADOW_IMPL_OnBindOutputPort";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m",
			name, 0x44e, device);
	return _MI_SHADOW_IMPL_SetWakeUpDevCallback(device, 1, source, dest, 0, 0);
}

u32 _MI_SHADOW_IMPL_OnBindInputPort(void *arg1, const u32 *source,
	const u32 *dest, u32 arg4, void *device)
{
	const char *const name = "_MI_SHADOW_IMPL_OnBindInputPort";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m",
			name, 0x43c, device);
	return _MI_SHADOW_IMPL_SetWakeUpDevCallback(device, 0, source, dest, 0, 0);
}

void MI_SHADOW_IMPL_SetCallbackResult(u32 id, u32 result)
{
	const char *name = "MI_SHADOW_IMPL_SetCallbackResult";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	u8 *base = ((u8 *)((char *)mi_shadow_bss + 0x26c));
	struct list_head *head = (struct list_head *)(base + 0x1c), *node, *next;
	u8 *dev;

	if (!base[0x4c]) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: MI SHADOW not initialized\n\033[0m", name, 0x3a8);
		return;
	}
	down((struct semaphore *)((u8 *)((char *)mi_shadow_bss + 0x26c)));
	list_for_each_safe(node, next, head) {
		dev = (u8 *)node - 8;
		if (dev && *(u32 *)(dev + 0x24) == id) {
			if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: wake_up_interruptible pstDevInfo->stWaitCallbackResult:before, s32CallbackResult:%d\n\033[0m", name, 0x3b4, result);
			*(u32 *)(dev + 0x60) = 1;
			*(u32 *)(dev + 0x58) = result;
			wake_up_interruptible((wait_queue_head_t *)(dev + 0x40));
			if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: wake_up_interruptible pstDevInfo->stWaitCallbackResult:after, s32CallbackResult:%d\n\033[0m", name, 0x3b8, result);
			break;
		}
	}
	up((struct semaphore *)((u8 *)((char *)mi_shadow_bss + 0x26c)));
}

u32 MI_SHADOW_IMPL_SetChannelStatus(u32 dev_id, u32 channel, u32 port, u8 enable, u8 channel_disable, u8 input)
{
 const char *const name = "MI_SHADOW_IMPL_SetChannelStatus";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
 const char *message;
 u8 *dev = _MI_SHADOW_GetDevInfo(dev_id), *channels, *record;
 int result, line;
 if (!dev) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Cannot find DevInfo\n\033[0m", name, 0x3ea);
  return 0x1f;
 }
 if (INFO) MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: ChnID %d ,PortId %d ChnDis%d ,Enable%d\n\033[0m", name, 0x3ee, channel, port, channel_disable, enable);
 /* Vendor bug, fixed: the channel number was not checked. */
 if (channel >= *(u32 *)(dev + 0x20))
  return 0x1f;
 channels = *(u8 **)(dev + 0xa4); record = channels + channel * 100;
 if (channel_disable) {
  if (enable) result = mi_sys_EnableChannel((void *)dev_id, channel);
  else if (!_MI_SHADOW_BufQueue_Reset(dev_id, record + 4) && !_MI_SHADOW_BufQueue_Reset(dev_id, record + 0x34)) {
   if (INFO) MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Has Dequeue all Buf, Chn%d InOutPort%d\n\033[0m", name, 0x402, channel, port);
   result = mi_sys_DisableChannel((void *)dev_id, channel);
  } else { message = "\033[1;32m[MI INFO]:%s[%d]: Has Buf No Dequeue Chn%d InOutPort%d\n\033[0m"; line = 0x3fe; goto busy; }
  *record = enable != 0; return result;
 }
 if (input) {
  if (enable) return mi_sys_EnableInputPort((void *)dev_id, channel, 0, port);
  if (!_MI_SHADOW_BufQueue_Reset(dev_id, record + 4)) {
   if (INFO) MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Has Dequeue all Buf, Chn%d InPort%d\n\033[0m", name, 0x419, channel, port);
   return mi_sys_DisableInputPort((void *)dev_id, channel, 0, port);
  }
  message = "\033[1;32m[MI INFO]:%s[%d]: Has Buf No Dequeue Chn%d InPort%d\n\033[0m"; line = 0x415;
 } else {
  if (enable) return mi_sys_EnableOutputPort((void *)dev_id, channel, 0, port);
  if (!_MI_SHADOW_BufQueue_Reset(dev_id, record + 0x34)) {
   if (INFO) MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Has Buf has Dequeue all Chn%d OutPort%d\n\033[0m", name, 0x42c, channel, port);
   return mi_sys_DisableOutputPort((void *)dev_id, channel, 0, port);
  }
  message = "\033[1;32m[MI INFO]:%s[%d]: Has Buf No Dequeue Chn%d OutPort%d\n\033[0m"; line = 0x428;
 }
 busy:
 if (INFO) MI_SYS_LOG_IMPL_PrintLog(message, name, line, channel, port);
 mi_sys_NotifyWakeupISREvent(dev_id, 0); return 0x12;
}

u32 _MI_SHADOW_IMPL_GetPortBuf(u32 dev_id, u32 channel, u32 port,
			       u32 *config, u32 *info, u32 *arg6, u32 *handle)
{
	const char *const name = "_MI_SHADOW_IMPL_GetPortBuf";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	struct semaphore *lock = (struct semaphore *)((u8 *)((char *)mi_shadow_bss + 0x26c));
	u8 *dev_info, *channel_info, *queue;
	u32 *entry, *sys_info;
	u32 mapping = 0;
	bool output = config != NULL;

	dev_info = _MI_SHADOW_GetDevInfo(dev_id);
	if (!dev_info) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Cannot find DevInfo\n\033[0m",
						 name, 0x4cf);
		return 0x1f;
	}
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: ChnId%u\n\033[0m",
					 name, 0x4d3, channel);

	/* Vendor bug, fixed: the channel number was not checked. */
	if (channel >= *(u32 *)(dev_info + 0x20))
		return 0x1f;
	channel_info = *(u8 **)(dev_info + 0xa4) + channel * 0x64;
	if (!handle || !info) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: phBufHandle:%p, pstBufInfo:%p\n\033[0m",
						 name, 0x4d9, handle, info);
		return 0x1f;
	}
	if (!*channel_info) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Chn[%d] is not enabled\n\033[0m",
						 name, 0x4df, channel);
		return 0x1f;
	}
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Chn[%d] bGetOutputPortBuf%d\n\033[0m",
					 name, 0x4e8, channel, output);

	queue = channel_info + (output ? 0x34 : 4);
	if (_MI_SHADOW_BufQueue_GetStl_Num(queue, 3) <= 0) {
		if (_MI_SHADOW_BufQueue_GetStl_Num(queue, 2) > 0 ||
		    _MI_SHADOW_BufQueue_GetStl_Num(queue, 7) > 0 ||
		    _MI_SHADOW_BufQueue_GetStl_Num(queue, 1) <= 0)
			goto notify;
		entry = _MI_SHADOW_BufQueue_GetStl(queue, 1, 0);
		if (!entry)
			goto notify;
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Get an unconfigured Stl\n\033[0m",
						 name, 0x506);
		if (_MI_SHADOW_BufQueue_SetStl(queue, entry, 2, config, 0) &&
		    (MI_DEVICE_GetDebugLevel() ||
		     MI_DEVICE_IsDebugFuncMatch(name) ||
		     MI_DEVICE_IsDebugFileMatch(file)))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Failed to queue Out Configured Buf\n\033[0m",
						 name, 0x509);
		goto notify;
	}

	entry = _MI_SHADOW_BufQueue_GetStl(queue, 3, 0);
	if (!entry) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Cannot Get Prepared Buf\n\033[0m",
						 name, 0x4f4);
		goto notify;
	}
	sys_info = (u32 *)entry[12];
	if (!sys_info)
		goto notify;

	if (mi_sys_MmapBufToMultiUserVirAddr(dev_id, (int)sys_info, &mapping, 1)) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Failed to Mmap Buf, Chn[%u], phy[0x%llx] size[%u]\n\033[0m",
						 name, 0x518, channel,
						 *(u64 *)(sys_info + 10), sys_info[12]);
	} else {
		int unmapped_info;

		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: phMapToUserBuf:%p\n\033[0m",
						 name, 0x51c, (void *)mapping);

		down(lock);
		*handle = idr_alloc(&(*(struct idr *)((char *)mi_shadow_bss + 0x290)), (void *)mapping,
				    output ? 0x4000 : 0x40,
				    output ? 0x7fff : 0x3fff, GFP_KERNEL);
		if ((s32)*handle >= 0) {
			entry[13] = *handle;
			up(lock);
			memcpy(info, sys_info, 0x80);
			if (MI_DEVICE_GetDebugLevel() > 4 ||
			    MI_DEVICE_IsDebugFuncMatch(name) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: 0x%x, %p\n\033[0m",
							 name, 0x537, *handle, info);
			if (MI_DEVICE_GetDebugLevel() > 4 ||
			    MI_DEVICE_IsDebugFuncMatch(name) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Stl Status: %d\n\033[0m",
							 name, 0x541, *entry);
			if (_MI_SHADOW_BufQueue_SetStl(queue, entry, 4, NULL, 0) &&
			    (MI_DEVICE_GetDebugLevel() ||
			     MI_DEVICE_IsDebugFuncMatch(name) ||
			     MI_DEVICE_IsDebugFileMatch(file)))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Failed to Set Buf status to Using\n\033[0m",
							 name, 0x544);
			if (MI_DEVICE_GetDebugLevel() > 4 ||
			    MI_DEVICE_IsDebugFuncMatch(name) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ret[0x0]\n\033[0m",
							 name, 0x546);
			return 0;
		}
		up(lock);
		unmapped_info = (int)info;
		mi_sys_UnmapBufToMultiUserVirAddr(dev_id, (int *)mapping,
						  &unmapped_info);
		info = (u32 *)unmapped_info;
		if (info != sys_info) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name,
			       0x52f, "pstBufInfo != pstSysBufInfo");
			BUG();
		}
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: idr alloc failed, Chn%u\n\033[0m",
						 name, 0x530, channel);
	}

	/* After an IDR failure the stock code clears the unmapped buffer info. */
	__memzero(info, 0x80);
	__memzero(handle, sizeof(*handle));
	if (_MI_SHADOW_BufQueue_SetStl(queue, entry, 5, NULL, 0) &&
	    (MI_DEVICE_GetDebugLevel() ||
	     MI_DEVICE_IsDebugFuncMatch(name) ||
	     MI_DEVICE_IsDebugFileMatch(file)))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Failed to Set Buf status to Done\n\033[0m",
					 name, 0x54e);
	if (MI_DEVICE_GetDebugLevel() ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Done This Stl For Unexpected Err, ret: %d\n\033[0m",
					 name, 0x550, 0);
	return 0x1f;

notify:
	mi_sys_NotifyWakeupISREvent(dev_id, 0);
	return 0x1c;
}

u32 MI_SHADOW_IMPL_CopyDumpBufFromUser(int device, const void __user *buffer)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	const char *const name = "MI_SHADOW_IMPL_CopyDumpBufFromUser";
	struct semaphore *lock = (struct semaphore *)((u8 *)((char *)mi_shadow_bss + 0x26c));
	struct list_head *head = (struct list_head *)(((u8 *)((char *)mi_shadow_bss + 0x26c)) + 0x1c);
	struct list_head *node, *next;

	if (!buffer) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name,
		       0x559, "!pDumpBuf");
		BUG();
	}

	down(lock);
	list_for_each_safe(node, next, head) {
		u8 *dev_info = (u8 *)node - 8;
		void *dump_buf;
		unsigned long uncopied;

		if (!dev_info || *(int *)(dev_info + 0x24) != device)
			continue;

		dump_buf = *(void **)(dev_info + 0x64);
		if (!dump_buf) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name,
			       0x562, "!pstDevInfo->pDumpBuf");
			BUG();
		}

		/* The stock function zero-fills the uncopied bytes and keeps walking. */
		uncopied = copy_from_user(dump_buf, buffer, 0x3000);
		(void)uncopied;
	}
	up(lock);

	return 0;
}

size_t _MI_SHADOW_StrReadLine(char *str, void *sub_str, int size)
{
	size_t length, index, count;
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";

	if (!str) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, "_MI_SHADOW_StrReadLine", 0x5a0, "!str");
		BUG();
	}
	if (!sub_str) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, "_MI_SHADOW_StrReadLine", 0x5a1, "!subStr");
		BUG();
	}
	length = strlen(str);
	if (!length)
		return 0;
	index = 0;
	for (;;) {
		unsigned char ch = str[index];
		count = index + 1;
		/* The original examines and copies the terminating NUL when no newline occurs. */
		if (ch == 0xff || ch == '\n' || (int)index >= (int)length)
			break;
		index = count;
	}
	if ((int)count >= (int)((u32)size - 1))
		count = (u32)size - 1;
	memcpy(sub_str, str, count);
	((char *)sub_str)[count] = 0;
	return count;
}

int _MI_SHADOW_OnHelp(u32 arg1, struct seq_file *m, u32 arg3, void *device)
{
	const char *const name = "_MI_SHADOW_OnHelp";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	char line[256];
	char *dump;
	size_t count;

	memset(line, 0, sizeof(line));
	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:%p\n\033[0m",
					name, 0x5bb, device);

	_MI_SHADOW_IMPL_SetWakeUpDevCallback(device, 9, NULL, NULL, 0, 0);
	dump = *(char **)((u8 *)device + 0x64);
	if (!dump) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x5bf,
		       "!pstDevInfo->pDumpBuf");
		BUG();
	}

	while ((count = _MI_SHADOW_StrReadLine(dump, line, sizeof(line))) != 0) {
		dump += count;
		/* Vendor bug, fixed: each line of the dump was the format string. */
		printk("%s", line);
	}
	return 0;
}

void MI_SHADOW_IMPL_Init(void)
{
	const char *const name = "MI_SHADOW_IMPL_Init";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	u8 *state = ((u8 *)((char *)mi_shadow_bss + 0x26c));
	struct kmem_cache *cache;

	if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", name, 0x674);

	memset(state, 0, 0x54);
	INIT_LIST_HEAD((struct list_head *)(state + 0x1c));
	sema_init((struct semaphore *)state, 1);
	idr_init((struct idr *)(state + 0x24));
	cache = kmem_cache_create("mi_shadow_devinfo_cacheheap", 0xac, 0,
				  SLAB_HWCACHE_ALIGN, NULL);
	state[0x4c] = 1;
	*(struct kmem_cache **)(state + 0x50) = cache;
}

void MI_SHADOW_IMPL_DeInit(void)
{
	const char *const name = "MI_SHADOW_IMPL_DeInit";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	struct semaphore *lock = (struct semaphore *)((u8 *)((char *)mi_shadow_bss + 0x26c));
	struct list_head *head = (struct list_head *)(((u8 *)((char *)mi_shadow_bss + 0x26c)) + 0x1c);
	struct list_head *node, *next;

	if (!((u8 *)((char *)mi_shadow_bss + 0x26c))[0x4c]) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: MI SHADOW not initialized\n\033[0m",
				name, 0x689);
		return;
	}
	if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m",
					name, 0x68c);

	down(lock);
	list_for_each_safe(node, next, head) {
		u8 *dev = (u8 *)node - 8;
		void *handle;
		u32 channel_id;

		list_del(node);
		if (!dev)
			continue;

		up(lock);
		*(u32 *)(dev + 0xa8) = 0x13;
		handle = *(void **)(dev + 0x24);
		wake_up_interruptible((wait_queue_head_t *)(dev + 0x28));
		wake_up_interruptible((wait_queue_head_t *)(dev + 0x40));
		for (channel_id = 0; channel_id < *(u32 *)(dev + 0x20); channel_id++) {
			u8 *channel = *(u8 **)(dev + 0xa4) + channel_id * 100;

			_MI_SHADOW_BufQueue_Deinit((u32)handle, channel + 4);
			_MI_SHADOW_BufQueue_Deinit((u32)handle, channel + 0x34);
			if (*channel)
				mi_sys_DisableChannel(handle, channel_id);
		}
		kfree(*(void **)(dev + 0xa4));
		mi_sys_UnRegisterDev(handle);
		kmem_cache_free(*(struct kmem_cache **)(((u8 *)((char *)mi_shadow_bss + 0x26c)) + 0x50), dev);
		down(lock);
	}
	idr_destroy((struct idr *)(((u8 *)((char *)mi_shadow_bss + 0x26c)) + 0x24));
	((u8 *)((char *)mi_shadow_bss + 0x26c))[0x4c] = 0;
	up(lock);
}

u32 MI_SHADOW_IMPL_RegisterDev(u8 *config, u8 *arg2)
{
	const char *const name = "MI_SHADOW_IMPL_RegisterDev";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	struct semaphore *lock = (struct semaphore *)((u8 *)((char *)mi_shadow_bss + 0x26c));
	struct list_head *head = (struct list_head *)(((u8 *)((char *)mi_shadow_bss + 0x26c)) + 0x1c);
	struct kmem_cache **dev_cache = (struct kmem_cache **)(((u8 *)((char *)mi_shadow_bss + 0x26c)) + 0x50);
	struct proc_dir_entry *dir;
	const u32 *mod = (const u32 *)config;
	void **handle = (void **)arg2;
	const char *condition;
	int line;
	u8 *dev;
	void *dump;
	u32 module_info[0x1ac / sizeof(u32)];
	u32 proc_ops[5];
	u32 chn;

	if (!((u8 *)((char *)mi_shadow_bss + 0x26c))[0x4c]) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: MI SHADOW not initialized\n\033[0m",
				name, 0x8bd);
		return 0x1f;
	}
	if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", name, 0x8be);
	if (!config) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: pstModDevInfo Is Null\n\033[0m",
				name, 0x8c1);
		return 0x1f;
	}

	dev = kmem_cache_alloc(*dev_cache, GFP_KERNEL);
	if (!dev) {
		line = 0x8c6;
		condition = "!pstDevInfo";
		goto bug;
	}
	memset(dev, 0, 0xac);
	*(u8 **)(dev + 0xa4) = kzalloc(mod[4] * 100, GFP_KERNEL);
	if (!*(u8 **)(dev + 0xa4)) {
		line = 0x8cb;
		condition = "!pstDevInfo->pstChnRes";
		goto bug;
	}
	for (chn = 0; chn < mod[4]; chn++) {
		_MI_SHADOW_BufQueue_Init(*(u8 **)(dev + 0xa4) + chn * 100 + 4);
		_MI_SHADOW_BufQueue_Init(*(u8 **)(dev + 0xa4) + chn * 100 + 0x34);
	}
	memcpy(dev + 0x10, mod, 0x14);
	memset(module_info, 0, sizeof(module_info));
	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;32m[MI INFO]:%s[%d]: Register Device Info:eModuleId%d, u32DevId:%d, u32DevChnNum:%d, u32InputPortNum:%d, u32OutputPortNum:%d\n\033[0m",
			name, 0x8e0, mod[0], mod[1], mod[4], mod[2], mod[3]);

	/* Five device words, the pass count, priority, then the pass ops. */
	memcpy(module_info, mod, 0x14);
	module_info[5] = 1;
	module_info[7] = (u32)_MI_SHADOW_OnPreProcessInputTask;
	module_info[9] = (u32)_MI_SHADOW_EnqueueInputTask;
	module_info[10] = (u32)_MI_SHADOW_BarrierInputTask;
	module_info[12] = (u32)_MI_SHADOW_EnqueueAsyncOutputTask;
	module_info[13] = (u32)_MI_SHADOW_BarrierAsyncOutputTask;
	module_info[14] = (u32)_MI_SHADOW_CheckInputTaskStatus;
	module_info[15] = (u32)_MI_SHADOW_DequeueInputTask;
	module_info[16] = (u32)_MI_SHADOW_CheckOutputTaskStatus;
	module_info[17] = (u32)_MI_SHADOW_DequeueOutputTask;
	module_info[18] = (u32)_MI_SHADOW_OnPollingAsyncOutputTaskConfig;
	module_info[21] = (u32)_MI_SHADOW_OnGetInputPortBindCapability;
	module_info[22] = (u32)_MI_SHADOW_OnGetOutputPortBindCapability;
	module_info[23] = (u32)_MI_SHADOW_IMPL_OnBindInputPort;
	module_info[24] = (u32)_MI_SHADOW_IMPL_OnUnBindInputPort;
	module_info[25] = (u32)_MI_SHADOW_IMPL_OnBindOutputPort;
	module_info[26] = (u32)_MI_SHADOW_IMPL_OnUnBindOutputPort;
	module_info[29] = 1;
	module_info[30] = 2;

	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;32m[MI INFO]:%s[%d]: pstDevInfo:[%p], pstDevInfo->pstChnRes[%p]\n\033[0m",
			name, 0x92e, dev, *(u8 **)(dev + 0xa4));

	proc_ops[0] = (u32)_MI_SHADOW_OnDumpDevAttr;
	proc_ops[1] = (u32)_MI_SHADOW_OnDumpChannelAttr;
	proc_ops[2] = (u32)_MI_SHADOW_OnDumpInputPortAttr;
	proc_ops[3] = (u32)_MI_SHADOW_OnDumpOutPortAttr;
	proc_ops[4] = (u32)_MI_SHADOW_OnHelp;
	dump = kmalloc(0x3000, GFP_KERNEL);
	if (!dump) {
		line = 0x939;
		condition = "!pDumpBuf";
		goto bug;
	}

	dir = MI_COMMON_RealGetSelfDir((struct proc_dir_entry *)MI_DEVICE_GetSelfDir());
	*handle = mi_sys_RegisterDev(module_info, dev, proc_ops, dir);
	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;32m[MI INFO]:%s[%d]: Register:%d, hShadow:0x%x, stModBindOps.OnBindInputPort:%p pstDevInfo:%p\n\033[0m",
			name, 0x94b, module_info[0], (u32)*handle, NULL, dev);

	/* The stock path registers commands before testing the handle. */
	mi_sys_RegistCommand((u32)"trace", 2, (u32)_MI_SHADOW_SetTraceLevel, (int)*handle);
	mi_sys_RegistCommand((u32)"log_level", 2, (u32)_MI_SHADOW_CmdDebugLevel, (int)*handle);
	mi_sys_RegistCommand((u32)"sem_check", 2, (u32)_MI_SHADOW_CmdCheckPoint, (int)*handle);
	mi_sys_RegistCommand((u32)"auto_check", 2, (u32)_MI_SHADOW_CmdSelfChecking, (int)*handle);
	mi_sys_RegistCommand((u32)"en_workmode", 3, (u32)_MI_SHADOW_CmdWorkModeEnable, (int)*handle);
	mi_sys_RegistCommand((u32)"en_chn", 3, (u32)_MI_SHADOW_CmdChnEnable, (int)*handle);
	mi_sys_RegistCommand((u32)"dump_all", 2, (u32)_MI_SHADOW_CmdDumpAllEnable, (int)*handle);
	mi_sys_RegistCommand((u32)"dump_image", 4, (u32)_MI_SHADOW_CmdDumpImage, (int)*handle);

	if (*handle) {
		down(lock);
		memcpy(dev + 0x68, mod, 0x14);
		*(void **)(dev + 0x24) = *handle;
		/* Both stock wait queues use the same lock class key. */
		__init_waitqueue_head((wait_queue_head_t *)(dev + 0x28),
				      "&(pstDevInfo->stWaitCallback)", &(*(struct lock_class_key *)((char *)mi_shadow_bss + 0x2c0)));
		__init_waitqueue_head((wait_queue_head_t *)(dev + 0x40),
				      "&(pstDevInfo->stWaitCallbackResult)", &(*(struct lock_class_key *)((char *)mi_shadow_bss + 0x2c0)));
		list_add_tail((struct list_head *)(dev + 8), head);
		*(void **)(dev + 0x64) = dump;
		up(lock);
		return 0;
	}

	for (chn = 0; chn < *(u32 *)(dev + 0x20); chn++) {
		_MI_SHADOW_BufQueue_Deinit(*(u32 *)(dev + 0x24),
					  *(u8 **)(dev + 0xa4) + chn * 100 + 4);
		_MI_SHADOW_BufQueue_Deinit(*(u32 *)(dev + 0x24),
					  *(u8 **)(dev + 0xa4) + chn * 100 + 0x34);
	}
	/* The stock failure path leaves the dump buffer allocated. */
	kfree(*(u8 **)(dev + 0xa4));
	kmem_cache_free(*dev_cache, dev);
	return 0x1f;

bug:
	printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, condition);
	BUG();
}

u32 MI_SHADOW_IMPL_UnRegisterDev(int device)
{
	const char *const name = "MI_SHADOW_IMPL_UnRegisterDev";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	struct semaphore *lock = (struct semaphore *)((u8 *)((char *)mi_shadow_bss + 0x26c));
	struct list_head *head = (struct list_head *)(((u8 *)((char *)mi_shadow_bss + 0x26c)) + 0x1c);
	struct list_head *node, *next;
	u32 result = 0x1f;

	if (!((u8 *)((char *)mi_shadow_bss + 0x26c))[0x4c]) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: MI SHADOW not initialized\n\033[0m",
				name, 0x9ae);
		return 0x1f;
	}
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;32m[MI INFO]:%s[%d]: hShadow:0x%x\n\033[0m",
			name, 0x9b0, (unsigned int)device);

	down(lock);
	list_for_each_safe(node, next, head) {
		u8 *dev = (u8 *)node - 8;
		void *handle;
		u32 chn;

		/* Vendor code unlinks each visited device before checking its handle. */
		list_del(node);
		if (*(int *)(dev + 0x24) != device)
			continue;

		up(lock);
		*(u32 *)(dev + 0xa8) = 0x13;
		handle = *(void **)(dev + 0x24);
		wake_up_interruptible((wait_queue_head_t *)(dev + 0x28));
		wake_up_interruptible((wait_queue_head_t *)(dev + 0x40));
		for (chn = 0; chn < *(u32 *)(dev + 0x20); chn++) {
			u8 *channels = *(u8 **)(dev + 0xa4);
			u8 *channel = channels + chn * 100;

			_MI_SHADOW_BufQueue_Deinit((u32)handle, channel + 4);
			_MI_SHADOW_BufQueue_Deinit((u32)handle, channel + 0x34);
			if (*channel)
				mi_sys_DisableChannel(handle, chn);
		}
		kfree(*(void **)(dev + 0xa4));
		mi_sys_UnRegisterDev(handle);
		kmem_cache_free(*(struct kmem_cache **)(((u8 *)((char *)mi_shadow_bss + 0x26c)) + 0x50), dev);
		down(lock);
		result = 0;
		break;
	}
	up(lock);
	return result;
}

u32 MI_SHADOW_IMPL_ExitEventThread(int device)
{
	const char *name = "MI_SHADOW_IMPL_ExitEventThread";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	struct semaphore *lock = (struct semaphore *)((u8 *)((char *)mi_shadow_bss + 0x26c));
	struct list_head *head = (struct list_head *)(((u8 *)((char *)mi_shadow_bss + 0x26c)) + 0x1c), *node, *next;
	u8 *dev;

	if (!((u8 *)((char *)mi_shadow_bss + 0x26c))[0x4c]) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: MI SHADOW not initialized\n\033[0m", name, 0x9c7);
		return 0x1f;
	}
	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: hShadow:0x%x\n\033[0m", name, 0x9c8, device);
	down(lock);
	list_for_each_safe(node, next, head) {
		dev = (u8 *)node - 8;
		if (dev && *(int *)(dev + 0x24) == device) {
			if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: wake_up_interruptible pstDevInfo->stWaitCallback:before\n\033[0m", name, 0x9d1);
			*(u32 *)(dev + 0xa8) = 0x13;
			*(u32 *)(dev + 0x5c) = 1;
			*(u32 *)(dev + 0x60) = 1;
			wake_up_interruptible((wait_queue_head_t *)(dev + 0x28));
			wake_up_interruptible((wait_queue_head_t *)(dev + 0x40));
			if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: wake_up_interruptible pstDevInfo->stWaitCallback:after\n\033[0m", name, 0x9d7);
			*(u32 *)(dev + 0x58) = 0;
			break;
		}
	}
	up(lock);
	return 0;
}

u32 MI_SHADOW_IMPL_SetInputPortBufExtConf(int *handle, u32 channel, u32 port,
				       u16 *config)
{
	return mi_sys_SetInputPortBufExtConf(handle, channel, port, config);
}

u32 MI_SHADOW_IMPL_SetOutputPortBufExtConf(int *handle, u32 channel, u32 port,
					u16 *config)
{
	return mi_sys_SetOutputPortBufExtConf(handle, channel, port, config);
}

u32 MI_SHADOW_IMPL_GetOutputPortBuf(u32 dev_id, u32 channel, u32 port,
                                    u32 *config, u32 *info, u32 *arg6, u32 *handle)
{
 const char *name = "MI_SHADOW_IMPL_GetOutputPortBuf";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
 const char *message;
 int line;

 if (!((u8 *)((char *)mi_shadow_bss + 0x26c))[0x4c]) {
  message = "\033[1;31m[MI ERR ]: %s[%d]: MI SHADOW not initialized\n\033[0m";
  line = 0x9f8;
 } else if (!config) {
  message = "\033[1;31m[MI ERR ]: %s[%d]: BufConfig Is Null\n\033[0m";
  line = 0x9fb;
 } else if (!_MI_SHADOW_GetDevInfo(dev_id)) {
  message = "\033[1;31m[MI ERR ]: %s[%d]: Cannot find DevInfo\n\033[0m";
  line = 0xa02;
 } else {
  return _MI_SHADOW_IMPL_GetPortBuf(dev_id, channel, port, config, info, arg6, handle);
 }
 if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
     MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog(message, name, line);
 return 0x1f;
}

u32 MI_SHADOW_IMPL_GetInputPortBuf(u32 dev_id, u32 channel, u32 port,
                                   u32 *info, u32 *handle)
{
 const char *name = "MI_SHADOW_IMPL_GetInputPortBuf";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
 const char *message;
 int line;

 if (!((u8 *)((char *)mi_shadow_bss + 0x26c))[0x4c]) {
  message = "\033[1;31m[MI ERR ]: %s[%d]: MI SHADOW not initialized\n\033[0m";
  line = 0xa1c;
 } else if (!_MI_SHADOW_GetDevInfo(dev_id)) {
  message = "\033[1;31m[MI ERR ]: %s[%d]: Cannot find DevInfo\n\033[0m";
  line = 0xa21;
 } else {
  return _MI_SHADOW_IMPL_GetPortBuf(dev_id, channel, port, 0, info, 0, handle);
 }
 if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
     MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog(message, name, line);
 return 0x1f;
}

u32 MI_SHADOW_IMPL_DoneBuf(u32 device, u32 buffer, int finish)
{
	const char *const name = "MI_SHADOW_IMPL_DoneBuf";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/shadow/../../../impl/shadow/mi_shadow_impl.c";
	u8 *dev, *queue = NULL;
	u32 *channel_count, *entry = NULL;
	u32 sys_buf_info, channel_id;

	if (!((u8 *)((char *)mi_shadow_bss + 0x26c))[0x4c]) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: MI SHADOW not initialized\n\033[0m",
						 name, 0xa3f);
		return 0x1f;
	}

	dev = _MI_SHADOW_GetDevInfo(device);
	if (!dev) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Cannot find DevInfo\n\033[0m",
						 name, 0xa44);
		return 0x1f;
	}

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: hBufHandle[0x%x]\n\033[0m",
					 name, 0xa48, buffer);

	sys_buf_info = _MI_SHADOW_GetSysBufInfo(device, buffer);
	if (!sys_buf_info) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Cannot find pstSysBufInfo\n\033[0m",
						 name, 0xa69);
		return 0x1f;
	}

	channel_count = (u32 *)(dev + 0x20);
	for (channel_id = 0; channel_id < READ_ONCE(*channel_count); channel_id++) {
		u8 *channel = *(u8 **)(dev + 0xa4) + channel_id * 0x64;

		queue = channel + 0x34;
		entry = _MI_SHADOW_BufQueue_GetStl(queue, 0, sys_buf_info);
		if (entry)
			break;

		queue = channel + 4;
		entry = _MI_SHADOW_BufQueue_GetStl(queue, 0, sys_buf_info);
		if (entry)
			break;
	}

	/* Stock rechecks the count here, so a concurrent change can leave entry NULL. */
	if (channel_id >= READ_ONCE(*channel_count)) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Cannot find pStl, pstSysBufInfo:%p\n\033[0m",
						 name, 0xa63, (void *)sys_buf_info);
		return 0x1f;
	}

	/* The stock message names mi_sys_FinishBuf, but this path only logs it. */
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Exec mi_sys_FinishBuf s32Ret:0 pstSysBufInfo:%p\n\033[0m",
					 name, 0xa66, (void *)sys_buf_info);

	entry[0x34 / sizeof(*entry)] = 0;
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Cannot Set Status %d, %d\n\033[0m",
					 name, 0xa6e, finish, (int)*entry);
	if (_MI_SHADOW_BufQueue_SetStl(queue, entry, finish ? 5 : 6, NULL, 0) < 0)
		return 0x1f;

	mi_sys_NotifyWakeupISREvent(device, 0);
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Ret[0x0]\n\033[0m",
					 name, 0xa7b);
	return 0;
}

u32 MI_SHADOW_IMPL_FinishBuf(u32 device, u32 buffer)
{
	return MI_SHADOW_IMPL_DoneBuf(device, buffer, 1);
}

u32 MI_SHADOW_IMPL_RewindBuf(u32 device, u32 buffer)
{
	return MI_SHADOW_IMPL_DoneBuf(device, buffer, 0);
}

u32 MI_SHADOW_IMPL_WaitOnInputTaskAvailable(u32 arg1, u32 arg2)
{
	return 0;
}

int __init init_module(void)
{
	struct proc_dir_entry **dir = (void *)((char *)&(*(u32 *)((char *)&mi_shadow_data + 0x60)) + 8);
	INIT_LIST_HEAD((struct list_head *)&(*(u32 *)((char *)&mi_shadow_data + 0x60)));
	*dir = proc_mkdir("mi_shadow", (struct proc_dir_entry *)MI_DEVICE_GetProcModuleDir());
	*(struct proc_dir_entry **)(((char *)((char *)mi_shadow_bss + 0x5c)) + 0x200) = proc_create_data("debug_level", 0640, *dir, &mi_device_number_ops, &(*(u32 *)((char *)&mi_shadow_data + 0x5c)));
	*(struct proc_dir_entry **)(((char *)((char *)mi_shadow_bss + 0x5c)) + 0x204) = proc_create_data("debug_file", 0640, *dir, &mi_device_debug_file_ops, ((char *)((char *)mi_shadow_bss + 0x5c)));
	*(struct proc_dir_entry **)(((char *)((char *)mi_shadow_bss + 0x5c)) + 0x208) = proc_create_data("debug_func", 0640, *dir, &mi_device_debug_func_ops, ((char *)((char *)mi_shadow_bss + 0x5c)) + 0x100);
	*(struct proc_dir_entry **)(((char *)((char *)mi_shadow_bss + 0x5c)) + 0x20c) = proc_create_data("module_version_file", 0640, *dir, &mi_device_version_ops, "Sigmastar Module version: project_commit.e95b2e40 sdk_commit.7b7bb9706 build_time.20200730093948");
	MI_COMMON_Print("module [%s] init\n", "shadow");
	return MI_DEVICE_Register((struct mi_device *)&(*(u32 *)((char *)&mi_shadow_data + 0x60)));
}

void cleanup_module(void)
{
	proc_remove(*(struct proc_dir_entry **)(((char *)((char *)mi_shadow_bss + 0x5c)) + 0x200));
	proc_remove(*(struct proc_dir_entry **)(((char *)((char *)mi_shadow_bss + 0x5c)) + 0x204));
	proc_remove(*(struct proc_dir_entry **)(((char *)((char *)mi_shadow_bss + 0x5c)) + 0x208));
	proc_remove(*(struct proc_dir_entry **)(((char *)((char *)mi_shadow_bss + 0x5c)) + 0x20c));
	proc_remove(*(struct proc_dir_entry **)((char *)&(*(u32 *)((char *)&mi_shadow_data + 0x60)) + 8));
	MI_DEVICE_Unregister((struct mi_device *)&(*(u32 *)((char *)&mi_shadow_data + 0x60)));
}

module_param_string(debug_func, (char *)mi_shadow_bss + 0x15c, 256, 0644);
module_param_string(debug_file, (char *)mi_shadow_bss + 0x5c, 256, 0644);
module_param_named(debug_level, mi_shadow_data.debug_level, uint, 0644);

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("colin.hu <colin.hu@sigmastar.com.cn>");
