// SPDX-License-Identifier: GPL-2.0
/*
 * mi_ao.ko for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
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
#include <linux/err.h>
#include <linux/fcntl.h>
#include <linux/fs.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/ktime.h>
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/string.h>
#include <linux/time64.h>
#include <linux/timekeeping.h>
#include <linux/timer.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

#include "mi_common.h"

struct mi_device;

#define AO_SENDFRAME_DEBUG(name, level) \
	(MI_DEVICE_GetDebugLevel() > (level) || \
	 MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))

typedef void (*ao_attr_print_callback)(void *, u32, const char *, ...);
typedef void (*ao_dump_print_callback)(void *, u32, const char *, ...);
typedef void (*ao_print_callback)(void *, u32, const char *, ...);
typedef void (*help_callback)(void *, u32, const char *);

extern void MHAL_AUDIO_ClosePcmOut(u16 dev);
extern void MHAL_AUDIO_ConfigI2sOut(u16, void *);
extern void MHAL_AUDIO_ConfigPcmOut(u16, void *);
extern int MHAL_AUDIO_GetPcmOutCurrDataLen(u16 device, u32 *length);
extern int MHAL_AUDIO_Init(int arg);
extern u8 MHAL_AUDIO_IsPcmOutXrun(u16 device);
extern u32 MHAL_AUDIO_OpenPcmOut(u16);
extern int MHAL_AUDIO_PausePcmOut(u32 device);
extern int MHAL_AUDIO_PrepareToRestartPcmOut(u16 device);
extern void MHAL_AUDIO_ResumePcmOut(u16 device);
extern int MHAL_AUDIO_SetGainOut(u16 device, s16 gain, s8 channel);
extern int MHAL_AUDIO_SetSrcGain(u16 device, s16 gain, int channel);
extern int MHAL_AUDIO_StartPcmOut(u16 device);
extern void MHAL_AUDIO_StopPcmOut(u16 dev);
extern int MHAL_AUDIO_WriteDataOut(u16 device, void *buffer, u32 size, u32 arg4);
extern int MI_COMMON_Print(const char *fmt, ...);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *dir);
extern void MI_SYS_LOG_IMPL_PrintLog(const char *fmt, ...);
extern void mi_sys_DisableInputPort(u32 port, u32 channel, u32 port_id, u32 arg3);
extern u32 mi_sys_EnableInputPort(int *port, u32 arg2, u32 arg3, u32 arg4);
extern int mi_sys_PrivateDevChnHeapAlloc(u32 module, u32 dev, u32 chn, const char *name, u32 size, u64 *phyAddr, u8 flag);
extern u32 mi_sys_PrivateDevChnHeapFree(int, int, int, u32, u32, u32);
extern u32 mi_sys_RegistCommand(u32 arg0, u32 arg1, u32 arg2, int arg3);
extern void *mi_sys_RegisterDev(void *dev_info, void *arg1, void *proc_ops, struct proc_dir_entry *dir);
extern int mi_sys_UnRegisterDev(void *handle);
extern void mi_sys_UnVmap(const void *addr);
extern void *mi_sys_Vmap(u64 pa, u32 size, int cached);

int MI_AO_GetAoStartPts(void);
int MI_AO_ReadAoData(void);
int MI_AO_LseekAoData(int device, u64 arg2, u32 arg3);
u32 _MI_AO_QueueInsert(int *queue, void *buffer, u32 size);
u32 _MI_AO_QueueDraw(int *queue, void *buffer, u32 size);
int _MI_AO_DoSrc(int device, int channel, int *format, int *input_queue, int *output_queue);
int MI_AO_SetPubAttr(u32 device, u32 *attr);
int MI_AO_Enable(int device);
int MI_AO_Disable(int device);
u32 MI_AO_PauseChn(u32 device, u32 channel);
int MI_AO_ResumeChn(u32 device, u32 channel);
int MI_AO_QueryChnStat(u32 device, u32 channel, u32 *status);
int MI_AO_GetVolume(u32 device, u32 *volume);
int MI_AO_SetMute(u32 device, u8 mute);
int MI_AO_GetMute(u32 device, u8 *mute);
u32 MI_AO_ClrPubAttr(u32 device);
int MI_AO_SetVqeAttr(int device, int channel, void *attr);
int MI_AO_SetAdecAttr(int device, int channel, u32 *attr);
u32 MI_AO_Init(void);
int MI_AO_DeInit(void);
u32 _MI_AO_DoAdec(u32 device, u32 channel, int *input_queue, int *output_queue, const u32 *adec_type);
u32 MI_AO_GetVqeAttr(u32 ao_dev_id, u32 channel, void *attr);
u32 MI_AO_GetAdecAttr(int device, int channel, u32 *attr);
u32 MI_AO_GetPubAttr_NullPointer(void);
int MI_AO_GetPubAttr(u32 device, u32 *attr);
int MI_AO_SetVolume(u32 device, int volume_db);
int MI_AO_SetChnParam(u32 device, u32 channel, u32 *param);
int MI_AO_GetChnParam(u32 device, u32 channel, u32 *param);
int MI_AO_SetSrcGain(int device, int volume_db);
u32 _MI_AO_QueueDeinit(u32 *queue);
int MI_AO_DisableReSmp(u32 device, u32 channel);
int MI_AO_DisableChn(int device, int channel);
int MI_AO_DisableVqe(int device, int channel);
int MI_AO_DisableAdec(int device, int channel);
int _MI_AO_SendToChnInputPort(u32 device, u32 channel, u32 *queue, u32 *format);
int MI_AO_SendFrame(u32 device, u32 channel, int *frame, int timeout_ms);
u32 _MI_AO_QueueInit(u32 *queue);
int MI_AO_EnableAdec(int device, int channel);
int MI_AO_EnableVqe(u32 device, u32 channel);
int MI_AO_EnableReSmp(u32 device, u32 channel, u32 rate);
int MI_AO_EnableChn(u32 device, u32 channel);
int MI_AO_ClearChnBuf(u32 device, u32 channel);
u32 _MI_AO_G726Init(void *arg1, void *arg2);
u32 MI_AO_IOCTL_ReadAoData(u32 arg1, u32 *arg2);
u32 MI_AO_IOCTL_LseekAoData(void *context, const u32 *args);
u32 MI_AO_IOCTL_SendFrame(u32 context, const u32 *args);
int MI_AO_IOCTL_DeInit(void *context);
int MI_AO_IOCTL_Init(u32 context);
u32 MI_AO_IOCTL_SetSrcGain(u32 context, const u32 *arg);
u32 MI_AO_IOCTL_GetChnParam(u32 context, u32 *arg);
u32 MI_AO_IOCTL_SetChnParam(u32 context, u32 *arg);
u32 MI_AO_IOCTL_GetAoStartPts(u32 arg1, u32 *arg2);
u32 MI_AO_IOCTL_UpdateQueueStatus(void *context, const u32 *args);
u32 MI_AO_IOCTL_DisableAdec(u32 arg1, u32 *arg2);
u32 MI_AO_IOCTL_EnableAdec(u32 context, const u32 *args);
u32 MI_AO_IOCTL_SetAdecAttr(u32 arg1, u32 *arg2);
u32 MI_AO_IOCTL_DisableVqe(u32 arg1, u32 *arg2);
u32 MI_AO_IOCTL_EnableVqe(void *context, const u32 *args);
u32 MI_AO_IOCTL_SetVqeAttr(u32 arg1, u32 *arg2);
u32 MI_AO_IOCTL_ClrPubAttr(u32 context, u32 *arg);
u32 MI_AO_IOCTL_GetMute(u32 arg1, u32 *arg2);
int MI_AO_IOCTL_SetMute(u32 arg1, u32 *arg2);
u32 MI_AO_IOCTL_GetVolume(void *context, u32 *args);
u32 MI_AO_IOCTL_SetVolume(u32 arg1, u32 *arg2);
u32 MI_AO_IOCTL_QueryChnStat(u32 arg1, u32 *arg2, u32 arg3, u32 arg4);
int MI_AO_IOCTL_ClearChnBuf(u32 arg1, u32 *arg2);
u32 MI_AO_IOCTL_ResumeChn(u32 arg1, u32 *arg2);
u32 MI_AO_IOCTL_PauseChn(u32 arg1, u32 *arg2);
u32 MI_AO_IOCTL_DisableReSmp(u32 ioctl_context, const u32 *args);
u32 MI_AO_IOCTL_EnableReSmp(u32 arg1, u32 *arg2);
int MI_AO_IOCTL_DisableChn(u32 arg1, const u32 *arg2);
u32 MI_AO_IOCTL_EnableChn(u32 arg1, u32 *arg2);
u32 MI_AO_IOCTL_Disable(u32 context, const u32 *arg);
u32 MI_AO_IOCTL_Enable(u32 context, const u32 *arg);
u32 MI_AO_IOCTL_GetPubAttr(u32 arg1, u32 *arg2);
u32 MI_AO_IOCTL_SetPubAttr(u32 context, u32 *arg);
int mi_ao_process_exit(int *client, void *arg2, void *arg3, void *arg4);
int mi_ao_process_init(u32 *client);
u32 MI_DEVICE_WrapperFunction(u32 command);
u32 MI_DEVICE_GetDebugLevel(void);
int MI_DEVICE_IsDebugFileMatch(const char *path);
int MI_DEVICE_IsDebugFuncMatch(const char *func);
u32 MI_DEVICE_Instance(void);
u32 MI_DEVICE_GetSelfDir(void);
u32 _MI_AO_IMPL_OnDumpInputPortAttr(void);
u32 _MI_AO_IMPL_OnDumpOutputPortAttr(ao_attr_print_callback print, u32 arg2, u32 dev, u8 *attr);
u32 _MI_AO_CreateDevice(u32 dev_id);
u32 _MI_AO_IMPL_OnDumpDevAttr(ao_attr_print_callback print, u32 arg2, u32 dev, u8 *attr);
u32 _MI_AO_ProcDumpPcm(ao_dump_print_callback print, u32 arg2, u32 arg3, u32 argc, char **argv, u32 *context);
u32 _MI_AO_ProcCheckSize(ao_print_callback print, u32 arg2, u32 arg3, u32 argc, char **argv, u32 *context);
void _MI_AO_TimerFunc(unsigned long data);
u32 _MI_AO_ProcSetAoMute(ao_print_callback print, u32 arg2, u32 arg3, u32 argc, char **argv, u8 *context);
u32 _MI_AO_IMPL_OnDumpChannelAttr(ao_attr_print_callback print, u32 arg2, u32 arg3, u8 *attr);
u32 _MI_AO_IMPL_OnHelp(help_callback callback, u32 arg2);
int _MI_AO_ProcSetAoVolume(ao_print_callback print, u32 arg2, u32 arg3, u32 argc, char **argv, u8 *context);
u32 MI_AO_IMPL_UpdateQueueStatus(int device, int channel, const u32 *status);
int _MI_AO_Init(void);
u32 MI_AO_IMPL_SetPubAttr(u32 device, u32 *attr);
u32 MI_AO_IMPL_GetPubAttr(u32 device, u32 *attr);
u32 MI_AO_IMPL_Enable(u32 device);
u32 MI_AO_IMPL_EnableChn(u32 ao_dev_id, int channel);
int MI_AO_IMPL_DisableChn(u32 ao_dev_id, u32 channel);
u32 _MI_AO_IMPL_Disable(u32 ao_dev_id);
int _MI_AO_DeInit(void);
u32 MI_AO_IMPL_Disable(u32 ao_dev_id);
u32 MI_AO_IMPL_EnableReSmp(u32 ao_dev_id, int channel, int sample_rate);
u32 MI_AO_IMPL_DisableReSmp(u32 ao_dev_id, u32 channel);
u32 MI_AO_IMPL_PauseChn(u32 ao_dev_id, u32 ao_chn);
u32 MI_AO_IMPL_ResumeChn(u32 ao_dev_id, u32 ao_chn);
int MI_AO_IMPL_ClearChnBuf(u32 ao_dev_id, int ao_chn);
u32 MI_AO_IMPL_QueryChnStat(u32 ao_dev_id, u32 channel, u32 *stat);
u32 MI_AO_IMPL_SetVolume(u32 device, s32 volume);
u32 MI_AO_IMPL_GetVolume(u32 ao_dev_id, u32 *volume);
int MI_AO_IMPL_SetMute(u32 device, u8 mute);
u32 MI_AO_IMPL_GetMute(u32 ao_dev_id, u8 *mute);
u32 MI_AO_IMPL_ClrPubAttr(u32 ao_dev_id);
u32 MI_AO_IMPL_SendFrame(u32 ao_dev_id, u32 channel, u32 *frame);
u32 MI_AO_IMPL_SetVqeAttr(u32 ao_dev_id, int channel, const void *attr);
u32 MI_AO_IMPL_EnableVqe(u32 ao_dev_id, int ao_channel);
u32 MI_AO_IMPL_DisableVqe(u32 device, u32 channel);
u32 MI_AO_IMPL_SetAdecAttr(u32 device, u32 channel, u32 *attr);
u32 MI_AO_IMPL_EnableAdec(u32 ao_dev_id, int ao_chn);
u32 MI_AO_IMPL_DisableAdec(u32 ao_dev_id, u32 channel);
u32 MI_AO_IMPL_GetAoStartPts(u32 ao_dev_id, u32 *pts);
u32 MI_AO_IMPL_ReadAoData(u32 device, void *data, u32 arg3);
u32 MI_AO_IMPL_LseekAoData(u32 ao_dev_id);
u32 MI_AO_IMPL_SetChnParam(u32 dev, u32 channel, u32 *param);
u32 MI_AO_IMPL_GetChnParam(u32 ao_dev_id, u32 ao_chn, u32 *param);
u32 MI_AO_IMPL_SetSrcGain(u32 device, int gain);
int init_module(void);
void cleanup_module(void);

static u8 mi_ao_bss[0xbf0] __aligned(8);

/*
 * The initialised objects, one block so that it keeps the stock .data layout.
 * Members named after their offset had no symbol. The records in .bss have not
 * been typed; the functions reach them at their stock offsets.
 */
static struct {
	unsigned long words_0[696];                       /* 0x000 */
	struct mutex lock;                                /* 0xae0 */
	mi_ioctl_fn ioctls[33];                           /* 0xb04 */
	unsigned int debug_level;                         /* 0xb88 */
	struct mi_device dev;                             /* 0xb8c */
} mi_ao_data = {
	.words_0 = {
		[175] = 0x1,
		[349] = 0x2,
		[523] = 0x3,
	},
	.lock = __MUTEX_INITIALIZER(mi_ao_data.lock),
	.ioctls = {
		(mi_ioctl_fn)MI_AO_IOCTL_SetPubAttr,
		(mi_ioctl_fn)MI_AO_IOCTL_GetPubAttr,
		(mi_ioctl_fn)MI_AO_IOCTL_Enable,
		(mi_ioctl_fn)MI_AO_IOCTL_Disable,
		(mi_ioctl_fn)MI_AO_IOCTL_EnableChn,
		(mi_ioctl_fn)MI_AO_IOCTL_DisableChn,
		(mi_ioctl_fn)MI_AO_IOCTL_SendFrame,
		(mi_ioctl_fn)MI_AO_IOCTL_EnableReSmp,
		(mi_ioctl_fn)MI_AO_IOCTL_DisableReSmp,
		(mi_ioctl_fn)MI_AO_IOCTL_PauseChn,
		(mi_ioctl_fn)MI_AO_IOCTL_ResumeChn,
		(mi_ioctl_fn)MI_AO_IOCTL_ClearChnBuf,
		(mi_ioctl_fn)MI_AO_IOCTL_QueryChnStat,
		(mi_ioctl_fn)MI_AO_IOCTL_SetVolume,
		(mi_ioctl_fn)MI_AO_IOCTL_GetVolume,
		(mi_ioctl_fn)MI_AO_IOCTL_SetMute,
		(mi_ioctl_fn)MI_AO_IOCTL_GetMute,
		(mi_ioctl_fn)MI_AO_IOCTL_ClrPubAttr,
		(mi_ioctl_fn)MI_AO_IOCTL_SetVqeAttr,
		(mi_ioctl_fn)MI_AO_IOCTL_EnableVqe,
		(mi_ioctl_fn)MI_AO_IOCTL_DisableVqe,
		(mi_ioctl_fn)MI_AO_IOCTL_SetAdecAttr,
		(mi_ioctl_fn)MI_AO_IOCTL_EnableAdec,
		(mi_ioctl_fn)MI_AO_IOCTL_DisableAdec,
		(mi_ioctl_fn)MI_AO_IOCTL_UpdateQueueStatus,
		(mi_ioctl_fn)MI_AO_IOCTL_GetAoStartPts,
		(mi_ioctl_fn)MI_AO_IOCTL_ReadAoData,
		(mi_ioctl_fn)MI_AO_IOCTL_LseekAoData,
		(mi_ioctl_fn)MI_AO_IOCTL_Init,
		(mi_ioctl_fn)MI_AO_IOCTL_DeInit,
		(mi_ioctl_fn)MI_AO_IOCTL_SetChnParam,
		(mi_ioctl_fn)MI_AO_IOCTL_GetChnParam,
		(mi_ioctl_fn)MI_AO_IOCTL_SetSrcGain,
	},
	.debug_level = 2,
	.dev = {
		.name = "ao",
		.ioctls = mi_ao_data.ioctls,
		.nr_ioctls = 33,
		.open = (void (*)(void *))mi_ao_process_init,
		.release = (void (*)(void *))mi_ao_process_exit,
	},
};

_Static_assert(offsetof(typeof(mi_ao_data), words_0) == 0x0, "words_0");
_Static_assert(offsetof(typeof(mi_ao_data), lock) == 0xae0, "lock");
_Static_assert(offsetof(typeof(mi_ao_data), ioctls) == 0xb04, "ioctls");
_Static_assert(offsetof(typeof(mi_ao_data), debug_level) == 0xb88, "debug_level");
_Static_assert(offsetof(typeof(mi_ao_data), dev) == 0xb8c, "dev");
_Static_assert(sizeof(mi_ao_data) == 0xbb4, "data");

int MI_AO_GetAoStartPts(void)
{
	const char *const func = "MI_AO_GetAoStartPts";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";

	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: This chip is not supported!!!\n\033[0m", func, 0xde8);
	return 0xa0052008;
}

EXPORT_SYMBOL(MI_AO_GetAoStartPts);

int MI_AO_ReadAoData(void)
{
	const char *const func = "MI_AO_ReadAoData";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";

	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: This chip is not supported!!!\n\033[0m", func, 0xdee);
	return 0xa0052008;
}

EXPORT_SYMBOL(MI_AO_ReadAoData);

int MI_AO_LseekAoData(int device, u64 arg2, u32 arg3)
{
	const char *const func = "MI_AO_LseekAoData";
	const char *const file =
		"/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";

	if (MI_DEVICE_GetDebugLevel() ||
	    MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: This chip is not supported!!!\n\033[0m",
					 func, 0xdf4);
	return 0xa0052008;
}

EXPORT_SYMBOL(MI_AO_LseekAoData);

u32 _MI_AO_QueueInsert(int *queue, void *buffer, u32 size)
{
	const char *const func = "_MI_AO_QueueInsert";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";
	u8 *storage = queue ? (u8 *)queue[4] : NULL;
	int line;

	if (!queue) {
		line = 0x445;
	} else if (!storage) {
		line = 0x446;
	} else if (!buffer) {
		line = 0x447;
	} else {
		const u8 *src = buffer;
		int capacity = queue[2];
		int write_offset;
		int next_offset;
		u8 *dst;
		size_t copy_size;

		if ((s32)size < 0)
			size = 0;
		if ((s32)(queue[3] + size) > capacity)
			return 0xa005200d;

		write_offset = queue[0];
		dst = storage + write_offset;
		copy_size = size;
		if ((s32)(write_offset + size) > capacity) {
			size_t tail_size = (u32)capacity - write_offset;

			memcpy(dst, src, tail_size);
			dst = (u8 *)queue[4];
			src += tail_size;
			copy_size -= tail_size;
		}
		memcpy(dst, src, copy_size);

		next_offset = (s32)(queue[0] + size) % queue[2];
		queue[3] += size;
		queue[0] = next_offset;
		return 0;
	}

	if (MI_DEVICE_GetDebugLevel() ||
	    MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m",
			func, line);
	return 0xa0052006;
}

u32 _MI_AO_QueueDraw(int *queue, void *buffer, u32 size)
{
	const char *const func = "_MI_AO_QueueDraw";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";
	const u8 *src;
	u8 *dst = buffer;
	size_t copy_size;
	int capacity;
	int read_offset;
	int next_offset;

	if (!queue || !buffer) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m",
				func, queue ? 0x46c : 0x46b);
		return 0xa0052006;
	}

	if ((s32)size < 0)
		size = 0;
	if ((s32)(queue[3] - size) < 0) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;33m[MI WRN ]: %s[%d]: Queue does not have enough data\n\033[0m",
				func, 0x476);
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;33m[MI WRN ]: %s[%d]: Input Size:%d, Remain data Size:%d\n\033[0m",
				func, 0x477, (s32)size, queue[3]);
		return 0xa005200e;
	}

	read_offset = queue[1];
	capacity = queue[2];
	src = (const u8 *)queue[4] + read_offset;
	copy_size = size;
	if ((s32)(read_offset + size) > capacity) {
		size_t tail_size = (u32)capacity - read_offset;

		memcpy(dst, src, tail_size);
		dst += tail_size;
		src = (const u8 *)queue[4];
		copy_size -= tail_size;
	}
	memcpy(dst, src, copy_size);

	next_offset = (s32)(queue[1] + size) % queue[2];
	queue[3] -= size;
	queue[1] = next_offset;
	return 0;
}

int _MI_AO_DoSrc(int device, int channel, int *format, int *input_queue, int *output_queue)
{
    const char *name = "_MI_AO_DoSrc";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";
    u8 *state = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + channel * 0x220 + device * 0x2b8;
    void *input = *(void **)(state + 0x234);
    void *output = *(void **)(state + 0x238);
    int width, channels, size, result;
    u32 samples;
    if (!input || !output) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", name, input ? 0x592 : 0x591);
        return 0xa0052006;
    }
    if (format[0] == 0)
        width = 2;
    else if (format[0] == 1)
        width = 4;
    else {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m", name, 0x593, format[0]);
        width = 0;
    }
    if (format[1] == 1)
        channels = 2;
    else if (format[1] == 0 || format[1] == 2)
        channels = 1;
    else {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: eSoundmode is illegal = %u.\n\033[0m", name, 0x594, format[1]);
        channels = 0;
    }
    samples = *(u32 *)(&(*(u8 *)((char *)&mi_ao_data + 0x0)) + device * 0x2b8 + 0x1c);
    size = (samples < 0x200 ? 0x100 : samples < 0x400 ? 0x200 : 0x400) * channels * width;
    while (input_queue[3] > size) {
        memset(input, 0, 0x6400);
        memset(output, 0, 0x6400);
        result = _MI_AO_QueueDraw(input_queue, input, size);
        if (result)
            return result;
        /* The stock code inserts zero bytes after a successful draw. */
        result = _MI_AO_QueueInsert(output_queue, output, 0);
        if (result)
            return result;
    }
    return 0;
}

int MI_AO_SetPubAttr(u32 device, u32 *attr)
{
    const char *func = "MI_AO_SetPubAttr";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";
    const char *message;
    u32 line, context[4], args[12] = { 0 };
    int result;
    int (*callback)(void *, void *);

    if (!attr) {
        message = "\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m";
        line = 0x7ad;
    } else if (attr[0] != 8000 && attr[0] != 16000 && attr[0] != 32000 && attr[0] != 48000) {
        message = "\033[1;31m[MI ERR ]: %s[%d]: Invalid sample rate!!!\n\033[0m"; line = 0x7b8;
    } else if (attr[1] != 0) {
        message = "\033[1;31m[MI ERR ]: %s[%d]: Invalid bit width!!!\n\033[0m"; line = 0x7bf;
    } else if (attr[3] >= 2) {
        message = "\033[1;31m[MI ERR ]: %s[%d]: Invalid sound mode!!!\n\033[0m"; line = 0x7c7;
    } else if (attr[7] != (attr[3] ? 2 : 1)) {
        message = "\033[1;31m[MI ERR ]: %s[%d]: Sound mode and channel count do not match!!!\n\033[0m"; line = 0x7d3;
    } else if (!attr[5] || attr[5] > attr[0]) {
        message = "\033[1;31m[MI ERR ]: %s[%d]: Invalid PtNum!!!\n\033[0m"; line = 0x7da;
    } else if (attr[2] >= 3) {
        message = "\033[1;31m[MI ERR ]: %s[%d]: Invalid I2S Mode!!!\n\033[0m"; line = 0x7e4;
    } else {
        args[0] = device;
        memcpy(&args[1], attr, 44);
        memset(context, 0, sizeof(context));
        callback = (void *)MI_DEVICE_WrapperFunction(0x40306900);
        result = callback(context, args);
        if (context[2])
            mutex_unlock((struct mutex *)context[2]);
        if (!result) {
            *(&(*(u8 *)((char *)&mi_ao_data + 0x0)) + device * 0x2b8 + 1) = 1;
            memcpy(&(*(u8 *)((char *)&mi_ao_data + 0x0)) + device * 0x2b8 + 8, attr, 44);
        }
        return result;
    }
    if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
        MI_SYS_LOG_IMPL_PrintLog(message, func, line);
    return attr ? 0xa0052003 : 0xa0052006;
}

EXPORT_SYMBOL(MI_AO_SetPubAttr);

int MI_AO_Enable(int device)
{
    u32 context[4];
    int result;
    int (*callback)(void *, void *);

    memset(context, 0, sizeof(context));
    callback = (void *)MI_DEVICE_WrapperFunction(0x40046902);
    result = callback(context, &device);
    if (context[2])
        mutex_unlock((struct mutex *)context[2]);
    if (!result)
        *(&(*(u8 *)((char *)&mi_ao_data + 0x0)) + device * 0x2b8) = 1;
    return result;
}

EXPORT_SYMBOL(MI_AO_Enable);

int MI_AO_Disable(int device)
{
    u32 context[4];
    int result;
    int (*callback)(void *, void *);

    memset(context, 0, sizeof(context));
    callback = (void *)MI_DEVICE_WrapperFunction(0x40046903);
    result = callback(context, &device);
    if (context[2])
        mutex_unlock((struct mutex *)context[2]);
    if (!result)
        *(&(*(u8 *)((char *)&mi_ao_data + 0x0)) + device * 0x2b8) = 0;
    return result;
}

EXPORT_SYMBOL(MI_AO_Disable);

u32 MI_AO_PauseChn(u32 device, u32 channel)
{
    u32 request[2] = {device, channel};
    u32 callback_context[4] = {0};
    u32 (*callback)(u32 *, u32 *);
    u32 result;

    callback = (void *)MI_DEVICE_WrapperFunction(0x40086909);
    result = callback(callback_context, request);
    if (callback_context[2])
        mutex_unlock((struct mutex *)callback_context[2]);
    return result;
}

EXPORT_SYMBOL(MI_AO_PauseChn);

int MI_AO_ResumeChn(u32 device, u32 channel)
{
    u32 callback_context[4] = {0};
    u32 request[2] = { device, channel };
    int result;

    ((void (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x4008690a))(
        callback_context, request);
    result = (int)callback_context[2];
    if (callback_context[2])
        mutex_unlock((struct mutex *)callback_context[2]);
    return result;
}

EXPORT_SYMBOL(MI_AO_ResumeChn);

int MI_AO_QueryChnStat(u32 device, u32 channel, u32 *status)
{
    u32 callback_context[4] = {0};
    u32 request[5] = {0};
    int result;

    request[0] = device;
    request[1] = channel;
    ((void (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0xc014690c))(
        callback_context, request);
    result = (int)callback_context[2];
    if (callback_context[2])
        mutex_unlock((struct mutex *)callback_context[2]);
    if (result == 0) {
        status[0] = request[2];
        status[1] = request[3];
        status[2] = request[4];
    }
    return result;
}

EXPORT_SYMBOL(MI_AO_QueryChnStat);

int MI_AO_GetVolume(u32 device, u32 *volume)
{
	u32 args[2];
	void *context[4];
	int (*callback)(void *, void *);
	int status;

	memset(args, 0, sizeof(args));
	args[0] = device;
	memset(context, 0, sizeof(context));
	callback = (void *)MI_DEVICE_WrapperFunction(0xc008690e);
	status = callback(context, args);
	if (context[2])
		mutex_unlock(context[2]);
	if (!status)
		*volume = args[1];
	return status;
}

EXPORT_SYMBOL(MI_AO_GetVolume);

int MI_AO_SetMute(u32 device, u8 mute)
{
    u32 callback_context[4] = {0};
    u32 request[2] = {0};

    request[0] = device;
    ((u8 *)request)[4] = mute;
    ((void (*)(u32 *, u32 *))MI_DEVICE_WrapperFunction(0x4008690f))(
        callback_context, request);
    if (callback_context[2])
        mutex_unlock((struct mutex *)callback_context[2]);
    return (int)callback_context[2];
}

EXPORT_SYMBOL(MI_AO_SetMute);

int MI_AO_GetMute(u32 device, u8 *mute)
{
    u32 request[2] = { device, 0 };
    u32 context[4] = { 0 };
    int (*callback)(u32 *context, u32 *request);
    int result;

    callback = (void *)MI_DEVICE_WrapperFunction(0xc0086910);
    result = callback(context, request);
    if (context[2])
        mutex_unlock((struct mutex *)context[2]);
    if (!result)
        *mute = ((u8 *)request)[4];
    return result;
}

EXPORT_SYMBOL(MI_AO_GetMute);

u32 MI_AO_ClrPubAttr(u32 device)
{
    u32 context[4];
    u32 result;
    u32 (*callback)(void *, void *);

    memset(context, 0, sizeof(context));
    callback = (void *)MI_DEVICE_WrapperFunction(0x40046911);
    result = callback(context, &device);
    if (context[2])
        mutex_unlock((struct mutex *)context[2]);
    return result;
}

EXPORT_SYMBOL(MI_AO_ClrPubAttr);

int MI_AO_SetVqeAttr(int device, int channel, void *attr)
{
    const char *name = "MI_AO_SetVqeAttr";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";
    u32 args[0x170 / 4], context[4];
    u8 *state;
    int (*callback)(void *, void *);
    int result;
    if (!attr) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", name, 0xc50);
        return 0xa0052006;
    }
    state = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + channel * 0x220 + device * 0x2b8;
    if (state[0x50])
        return 0xa0052009;
    if (state[0x38] != 1)
        return 0xa0052017;
    memset(args, 0, sizeof(args));
    args[0] = device;
    args[1] = channel;
    memcpy(args + 2, attr, 0x168);
    memset(context, 0, sizeof(context));
    callback = (void *)MI_DEVICE_WrapperFunction(0x41706912);
    result = callback(context, args);
    if (context[2])
        mutex_unlock((struct mutex *)context[2]);
    if (!result) {
        state[0x51] = 1;
        memcpy(state + 0x54, attr, 0x168);
    }
    return result;
}

EXPORT_SYMBOL(MI_AO_SetVqeAttr);

int MI_AO_SetAdecAttr(int device, int channel, u32 *attr)
{
    const char *name = "MI_AO_SetAdecAttr";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";
    u8 *state;
    u32 args[6], context[4];
    int (*callback)(void *, void *);
    int result;
    if (!attr) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", name, 0xd2d);
        return 0xa0052006;
    }
    state = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + channel * 0x220 + device * 0x2b8;
    if (state[0x1bd]) {
        if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Dev%d Chn%d Adec is already enabled\n\033[0m", name, 0xd35, device, channel);
        return 0xa0052009;
    }
    if (state[0x38] != 1) {
        if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Dev%d Chn%d is not enabled\n\033[0m", name, 0xd3d, device, channel);
        return 0xa0052017;
    }
    memset(args, 0, sizeof(args));
    args[0] = device;
    args[1] = channel;
    memcpy(args + 2, attr, 16);
    memset(context, 0, sizeof(context));
    callback = (void *)MI_DEVICE_WrapperFunction(0x40186915);
    result = callback(context, args);
    if (context[2])
        mutex_unlock((struct mutex *)context[2]);
    if (!result) {
        state[0x1bc] = 1;
        memcpy(state + 0x1c0, attr, 16);
    }
    return result;
}

EXPORT_SYMBOL(MI_AO_SetAdecAttr);

u32 MI_AO_Init(void)
{
	u32 (*callback)(void *, void *);
	void *context[4];
	u32 status;

	memset(context, 0, sizeof(context));
	callback = (void *)MI_DEVICE_WrapperFunction(0x691c);
	status = callback(context, NULL);
	if (context[2])
		mutex_unlock(context[2]);
	return status;
}

EXPORT_SYMBOL(MI_AO_Init);

int MI_AO_DeInit(void)
{
	u32 context[4];
	int (*callback)(u32 *, u32 *);
	int result;

	/* The stock wrapper calls memset directly for the callback context. */
	(memset)(context, 0, sizeof(context));
	callback = (void *)MI_DEVICE_WrapperFunction(0x691d);
	result = callback(context, NULL);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_AO_DeInit);

u32 _MI_AO_DoAdec(u32 device, u32 channel, int *input_queue,
		  int *output_queue, const u32 *adec_type)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";
	const char *decoder;
	u32 type = *adec_type;
	u8 *state;
	void *input, *output;
	u32 size, result;
	bool g726;
	int line;

	if (type > 2) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_AO_DoAdec") ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;33m[MI WRN ]: %s[%d]: AdecType is not found:%d\n\033[0m",
				"_MI_AO_DoAdec", 0x57b, (s32)*adec_type);
		return 0xa0052009;
	}

	g726 = type == 2;
	decoder = g726 ? "_MI_AO_G726Decoder" : "_MI_AO_G711Decoder";
	state = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + device * 0x2b8 + channel * 0x220;
	input = *(void **)(state + 0x234);
	output = *(void **)(state + 0x238);
	if (!input || !output) {
		line = g726 ? 0x520 : 0x4db;
		if (input)
			line++;
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(decoder) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m",
				decoder, line);
		return 0xa0052006;
	}

	if (g726) {
		size = input_queue[3];
		if (size < 0x3c)
			return 0;
		if (size > 0x4b0)
			size = 0x4b0;
		else
			size -= size % 0x3c;
	}

	memset(input, 0, 0x6400);
	memset(output, 0, 0x6400);
	if (!g726) {
		s32 available = input_queue[3];

		size = available >= 0x3200 ? 0x3200 : available;
	}
	result = _MI_AO_QueueDraw(input_queue, input, size);
	if (result)
		return result;

	/* The stock paths leave the output buffer zeroed after drawing input. */
	if (!g726)
		return _MI_AO_QueueInsert(output_queue, output, size << 1);

	if (MI_DEVICE_GetDebugLevel() > 1 ||
	    MI_DEVICE_IsDebugFuncMatch(decoder) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;33m[MI WRN ]: %s[%d]: s32WriteSize:%d\n\033[0m",
			decoder, 0x557, 0);
	return 0x121;
}

u32 MI_AO_GetVqeAttr(u32 ao_dev_id, u32 channel, void *attr)
{
	if (attr) {
		memcpy(attr, ((u8 *)((char *)&mi_ao_data + 0x54)) + channel * 0x220 + ao_dev_id * 0x2b8, 0x168);
		return 0;
	}
	if (MI_DEVICE_GetDebugLevel() ||
	    MI_DEVICE_IsDebugFuncMatch("MI_AO_GetVqeAttr") ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", "MI_AO_GetVqeAttr", 0xc80);
	return 0xa0052006;
}

EXPORT_SYMBOL(MI_AO_GetVqeAttr);

u32 MI_AO_GetAdecAttr(int device, int channel, u32 *attr)
{
	const char *func = "MI_AO_GetAdecAttr";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";
	u8 *entry;
	int i;

	if (!attr) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func, 0xd5d);
		return 0xa0052006;
	}
	entry = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + channel * 0x220 + device * 0x2b8;
	if (entry[0x1bc] == 1) {
		for (i = 0; i < 4; i++)
			attr[i] = ((u32 *)(entry + 0x1c0))[i];
		return 0;
	}
	if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Dev%d Chn%d Adec Attr is not set\n\033[0m", func, 0xd64, device, channel);
	return 0xa0052009;
}

EXPORT_SYMBOL(MI_AO_GetAdecAttr);

u32 MI_AO_GetPubAttr_NullPointer(void)
{
    if (MI_DEVICE_GetDebugLevel() ||
        MI_DEVICE_IsDebugFuncMatch("MI_AO_GetPubAttr") ||
        MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c"))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", "MI_AO_GetPubAttr", 0x806);
    return 0xa0052006;
}

int MI_AO_GetPubAttr(u32 device, u32 *attr)
{
    u32 context[4];
    u32 args[12];
    int result;
    int (*callback)(void *, void *);

    if (!attr)
        return MI_AO_GetPubAttr_NullPointer();
    memset(args, 0, sizeof(args));
    args[0] = device;
    memset(context, 0, sizeof(context));
    callback = (void *)MI_DEVICE_WrapperFunction(0xc0306901);
    result = callback(context, args);
    if (context[2])
        mutex_unlock((struct mutex *)context[2]);
    if (!result)
        memcpy(attr, &args[1], 44);
    return result;
}

EXPORT_SYMBOL(MI_AO_GetPubAttr);

int MI_AO_SetVolume(u32 device, int volume_db)
{
	u32 args[2];
	u32 context[4];
	int (*callback)(u32 *, u32 *);
	int result;
	const char *func = "MI_AO_SetVolume";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";

	if ((u32)volume_db + 0x3c < 0x5b) {
		__memzero(args, sizeof(args));
		args[0] = device;
		args[1] = volume_db;
		(memset)(context, 0, sizeof(context));
		callback = (void *)MI_DEVICE_WrapperFunction(0x4008690d);
		result = callback(context, args);
		if (context[2])
			mutex_unlock((struct mutex *)context[2]);
		return result;
	}
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: s32VolumeDb is out of range!!!\n Ao [-60, 30].\n\033[0m", func, 0xbec);
	return 0xa0052003;
}

EXPORT_SYMBOL(MI_AO_SetVolume);

int MI_AO_SetChnParam(u32 device, u32 channel, u32 *param)
{
    const char *const func = "MI_AO_SetChnParam";
    const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";
    u32 args[4] = { 0 }, context[4];
    int (*callback)(u32 *, u32 *);
    int result;

    if (channel >= 2) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoChn is invalid! AoChn = %u.\n\033[0m", func, 0xe03, channel);
        return 0xa0052002;
    }
    if (!param) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func, 0xe0a);
        return 0xa0052006;
    }
    if (*(&(*(u8 *)((char *)&mi_ao_data + 0x0)) + device * 0x2b8) != 1) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Device is not enabled!!!\n\033[0m", func, 0xe11);
        return 0xa0052017;
    }
    if (*(u8 *)param == 1 && (u16)(*(u16 *)((u8 *)param + 2) + 60) > 90) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Gain only supports -60~30dB!!!\n\033[0m", func, 0xe1c);
        return 0xa0052003;
    }
    args[0] = device; args[1] = channel; args[2] = param[0]; args[3] = param[1];
    memset(context, 0, sizeof(context));
    callback = (void *)MI_DEVICE_WrapperFunction(0x4010691e);
    result = callback(context, args);
    if (context[2])
        mutex_unlock((struct mutex *)context[2]);
    return result;
}

EXPORT_SYMBOL(MI_AO_SetChnParam);

int MI_AO_GetChnParam(u32 device, u32 channel, u32 *param)
{
    const char *const func = "MI_AO_GetChnParam";
    const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";
    u32 args[4] = { 0 };
    u32 context[4];
    int (*callback)(u32 *, u32 *);
    int result;

    if (channel >= 2) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoChn is invalid! AoChn = %u.\n\033[0m", func, 0xe39, channel);
        return 0xa0052002;
    }
    if (!param) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func, 0xe40);
        return 0xa0052006;
    }
    args[0] = device;
    args[1] = channel;
    memset(context, 0, sizeof(context));
    callback = (void *)MI_DEVICE_WrapperFunction(0xc010691f);
    result = callback(context, args);
    if (context[2])
        mutex_unlock((struct mutex *)context[2]);
    if (!result) {
        param[0] = args[2];
        param[1] = args[3];
    }
    return result;
}

EXPORT_SYMBOL(MI_AO_GetChnParam);

int MI_AO_SetSrcGain(int device, int volume_db)
{
	const char *const func = "MI_AO_SetSrcGain";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";
	u32 args[2];
	u32 context[4];
	int (*callback)(u32 *, u32 *);
	int result;

	if (volume_db < -60 || volume_db > 30) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: s32VolumeDb is out of range!!!\n Ao [-60, 30].\n\033[0m",
				func, 0xe5e);
		return (s32)0xa0052003;
	}

	memset(args, 0, sizeof(args));
	args[0] = device;
	args[1] = volume_db;
	memset(context, 0, sizeof(context));
	callback = (void *)MI_DEVICE_WrapperFunction(0x40086920);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (result && (MI_DEVICE_GetDebugLevel() ||
		       MI_DEVICE_IsDebugFuncMatch(func) ||
		       MI_DEVICE_IsDebugFileMatch(file)))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;31m[MI ERR ]: %s[%d]: Dev%d failed to set src gain!!! error number:0x%x!!!\n\033[0m",
			func, 0xe6a, device, (u32)result);
	return result;
}

EXPORT_SYMBOL(MI_AO_SetSrcGain);

u32 _MI_AO_QueueDeinit(u32 *queue)
{
    u32 line;

    if (!queue)
        line = 0x427;
    else if (!queue[4])
        line = 0x428;
    else {
        vfree((void *)queue[4]);
        queue[4] = 0;
        queue[0] = 0;
        queue[1] = 0;
        queue[3] = 0;
        queue[2] = 0;
        return 0;
    }
    if (MI_DEVICE_GetDebugLevel() ||
        MI_DEVICE_IsDebugFuncMatch("_MI_AO_QueueDeinit") ||
        MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c"))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", "_MI_AO_QueueDeinit", line);
    return 0xa0052006;
}

int MI_AO_DisableReSmp(u32 device, u32 channel)
{
    u32 request[2] = { device, channel };
    u32 callback_context[4] = { 0 };
    int (*callback)(u32 *, u32 *);
    int result;

    callback = (void *)MI_DEVICE_WrapperFunction(0x40086908);
    result = callback(callback_context, request);
    if (callback_context[2])
        mutex_unlock((struct mutex *)callback_context[2]);
    if (!result) {
        u8 *state = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + channel * 0x220 + device * 0x2b8;

        _MI_AO_QueueDeinit((u32 *)(state + 0x1f8));
        state[0x49] = 0;
    }
    return result;
}

EXPORT_SYMBOL(MI_AO_DisableReSmp);

int MI_AO_DisableChn(int device, int channel)
{
    u32 args[2] = { 0, 0 };
    u32 context[4];
    int (*callback)(u32 *, u32 *);
    u8 *state = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + channel * 0x220 + device * 0x2b8;
    int result = 0;

    args[0] = device;
    args[1] = channel;
    if (state[0x38]) {
        memset(context, 0, sizeof(context));
        callback = (void *)MI_DEVICE_WrapperFunction(0x40086905);
        result = callback(context, args);
        if (context[2])
            mutex_unlock((struct mutex *)context[2]);
        if (!result) {
            _MI_AO_QueueDeinit((u32 *)(state + 0x220));
            if (*(void **)(state + 0x234)) {
                vfree(*(void **)(state + 0x234));
                *(void **)(state + 0x234) = NULL;
            }
            if (*(void **)(state + 0x238)) {
                vfree(*(void **)(state + 0x238));
                *(void **)(state + 0x238) = NULL;
            }
            state[0x38] = 0;
            state[0x39] = 0;
            state[0x50] = 0;
            state[0x49] = 0;
        }
    }
    return result;
}

EXPORT_SYMBOL(MI_AO_DisableChn);

int MI_AO_DisableVqe(int device, int channel)
{
	u8 *state = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + device * 0x2b8 + channel * 0x220;
	u32 payload[2] = { device, channel };
	u32 context[4] = { 0 };
	int (*callback)(void *, void *);
	int status = 0;

	if (state[0x50]) {
		callback = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40086914);
		status = callback(context, payload);
		if (context[2])
			mutex_unlock((struct mutex *)context[2]);
		if (status == 0) {
			_MI_AO_QueueDeinit((u32 *)(state + 0x20c));
			state[0x50] = 0;
		}
	}
	return status;
}

EXPORT_SYMBOL(MI_AO_DisableVqe);

int MI_AO_DisableAdec(int device, int channel)
{
	u32 offset = (u32)device * 0x2b8 + (u32)channel * 0x220;
	u8 *state = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + offset;
	u32 args[2];
	u32 context[4];
	int (*callback)(u32 *, u32 *);
	int result;

	if (!state[0x1bd])
		return 0;

	__memzero(args, sizeof(args));
	args[0] = device;
	args[1] = channel;
	/* The stock wrapper calls memset directly for the callback context. */
	(memset)(context, 0, sizeof(context));
	callback = (void *)MI_DEVICE_WrapperFunction(0x40086917);
	result = callback(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (result)
		return result;

	_MI_AO_QueueDeinit((u32 *)(state + 0x1e4));
	state[0x1bd] = 0;
	return 0;
}

EXPORT_SYMBOL(MI_AO_DisableAdec);

int _MI_AO_SendToChnInputPort(u32 device, u32 channel, u32 *queue, u32 *format)
{
    const char *func = "_MI_AO_SendToChnInputPort";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";
    u8 *state = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + device * 0x2b8 + channel * 0x220;
    u32 buffer = *(u32 *)(state + 0x238), channels, size, threshold;
    u32 status[3], context[4], frame_args[14], stat_args[8];
    s64 start, total;
    struct timespec64 now;
    bool first = true;
    int result = 0;
    int (*callback)(void *, void *);

    if (format[0] > 1 && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m", func, 0x5f9, format[0]);
    if (format[1] == 1)
        channels = 2;
    else if (format[1] == 0 || format[1] == 2)
        channels = 1;
    else {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: eSoundmode is illegal = %u.\n\033[0m", func, 0x5fa, format[1]);
        channels = 0;
    }
    while ((int)queue[3] > 0) {
        size = (int)queue[3] >= 0x6400 ? 0x6400 : queue[3];
        threshold = channels == 1 ? (size + 0x40) * 2 : size + 0x80;
        for (;;) {
            result = MI_AO_QueryChnStat(device, channel, status);
            if (result)
                return result;
            if (threshold < status[1])
                break;
            if (!first)
                return 0xa005200d;
            first = false;
        }
        result = _MI_AO_QueueDraw((int *)queue, (void *)buffer, size);
        if (result) {
            if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
                MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Input Queue does not have enough data!!!!\n\033[0m", func, 0x653);
            return result;
        }
        memset(frame_args, 0, sizeof(frame_args));
        frame_args[0] = device; frame_args[1] = channel;
        frame_args[4] = buffer; frame_args[9] = size;
        memset(context, 0, sizeof(context));
        callback = (void *)MI_DEVICE_WrapperFunction(0x40386906);
        result = callback(context, frame_args);
        if (context[2])
            mutex_unlock((struct mutex *)context[2]);
        if (result)
            return result;
        start = *(s64 *)(state + 0x240);
        memset(stat_args, 0, sizeof(stat_args));
        stat_args[0] = device; stat_args[1] = channel;
        stat_args[2] = queue[2]; stat_args[3] = queue[3];
        total = *(s64 *)(state + 0x248) + (s32)size;
        *(s64 *)(state + 0x248) = total;
        *(s64 *)&stat_args[6] = total;
        ktime_get_ts64(&now);
        *(s64 *)&stat_args[4] = (s64)(s32)now.tv_sec - start;
        memset(context, 0, sizeof(context));
        callback = (void *)MI_DEVICE_WrapperFunction(0x40206918);
        result = callback(context, stat_args);
        if (context[2])
            mutex_unlock((struct mutex *)context[2]);
    }
    return result;
}

int MI_AO_SendFrame(u32 device, u32 channel, int *frame, int timeout_ms)
{
	const char *const func = "MI_AO_SendFrame";
	const char *const vqe_func = "_MI_AO_DoVqe";
	const char *const file =
		"/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";
	const char *const null_pointer =
		"\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m";
	const char *const bad_width =
		"\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m";
	const char *const bad_mode =
		"\033[1;31m[MI ERR ]: %s[%d]: eSoundmode is illegal = %u.\n\033[0m";
	const int buffer_full = 0xa005200d;
	u8 *dev_state, *chn_state;
	int *src_queue, *vqe_queue, *output_queue;
	bool adec_enabled, src_enabled, vqe_enabled;
	bool queue_full = false;
	u32 chn_offset, frame_len, needed, channels, queued, threshold;
	int sound_mode;
	u32 status[3];
	int polls = 0;
	int result;

	if (!frame) {
		if (AO_SENDFRAME_DEBUG(func, 0))
			MI_SYS_LOG_IMPL_PrintLog(null_pointer, func, 0x8f5);
		return 0xa0052006;
	}

	dev_state = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + device * 0x2b8;
	if (dev_state[0] != 1) {
		if (AO_SENDFRAME_DEBUG(func, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev is disabled!!!\n\033[0m",
						 func, 0x8fd);
		return 0xa0052017;
	}

	chn_offset = device * 0x2b8 + channel * 0x220;
	chn_state = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + chn_offset;
	if (chn_state[0x38] != 1) {
		if (AO_SENDFRAME_DEBUG(func, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Chn is disabled!!!\n\033[0m",
						 func, 0x904);
		return 0xa0052017;
	}

	frame_len = frame[7];
	if (frame_len - 1 >= 0x6400) {
		if (AO_SENDFRAME_DEBUG(func, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: pstData->u32Len is error, pstData->u32Len[%d], range(0,%d].\n\033[0m",
						 func, 0x90a, frame[7], 0x6400);
		return 0xa0052003;
	}
	if (timeout_ms < -1) {
		if (AO_SENDFRAME_DEBUG(func, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: The timeout param is illegal!!!!\n\033[0m",
						 func, 0x911);
		return 0xa0052003;
	}

	frame[0] = *(int *)(dev_state + 0xc);
	sound_mode = *(int *)(dev_state + 0x14);
	frame[1] = sound_mode;
	src_enabled = chn_state[0x49] != 0;
	adec_enabled = chn_state[0x1bd] != 0;
	vqe_enabled = chn_state[0x50] != 0;
	output_queue = (int *)(chn_state + 0x220);
	src_queue = (int *)(chn_state + 0x1f8);
	vqe_queue = (int *)(chn_state + 0x20c);
	if (timeout_ms != -1)
		polls = timeout_ms < 5 ? 1 : timeout_ms / 5;

	if (sound_mode == 1) {
		channels = 2;
	} else if (sound_mode == 0 || sound_mode == 2) {
		channels = 1;
	} else {
		if (AO_SENDFRAME_DEBUG(func, 0))
			MI_SYS_LOG_IMPL_PrintLog(bad_mode, func, 0x93b, frame[1]);
		channels = 0;
	}

	needed = frame_len;
	if (adec_enabled) {
		u32 adec_type;
		u32 bytes;

		queued = *(u32 *)(chn_state + 0x1f0);
		bytes = queued + frame_len;
		if (bytes > *(u32 *)(chn_state + 0x1ec)) {
			queue_full = true;
			bytes = queued;
		}

		adec_type = *(u32 *)(chn_state + 0x1c0);
		if (adec_type < 2) {
			needed = bytes < 0x3200 ? bytes * 2 : 0x6400;
		} else if (adec_type == 2) {
			if (bytes < 0x3c) {
				needed = 0;
			} else {
				if (bytes > 0x4b0)
					bytes = 0x4b0;
				else
					bytes -= bytes % 0x3c;
				switch (*(u32 *)(&(*(u8 *)((char *)&mi_ao_data + 0x1c8)) + chn_offset + 4)) {
				case 0:
					needed = (bytes / 2) * 16;
					break;
				case 1:
					needed = (bytes / 3) * 16;
					break;
				case 2:
					needed = (bytes / 4) * 16;
					break;
				case 3:
					needed = (bytes / 5) * 16;
					break;
				}
			}
		}
	}

	if (src_enabled) {
		u32 samples = *(u32 *)(dev_state + 0x1c);
		u32 block_samples, sample_bytes, block_bytes;

		queued = *(u32 *)(chn_state + 0x204);
		needed += queued;
		if (needed > *(u32 *)(chn_state + 0x200)) {
			queue_full = true;
			needed = queued;
		}

		if (frame[0] == 0) {
			sample_bytes = 2;
		} else if (frame[0] == 1) {
			sample_bytes = 4;
		} else {
			if (AO_SENDFRAME_DEBUG(func, 0))
				MI_SYS_LOG_IMPL_PrintLog(bad_width, func, 0x986, frame[0]);
			sample_bytes = 0;
		}
		if (frame[1] == 1) {
			channels = 2;
		} else if (frame[1] == 0 || frame[1] == 2) {
			channels = 1;
		} else {
			if (AO_SENDFRAME_DEBUG(func, 0))
				MI_SYS_LOG_IMPL_PrintLog(bad_mode, func, 0x987, frame[1]);
			channels = 0;
		}

		if (samples >= 0x400)
			block_samples = 0x400;
		else if (samples >= 0x200)
			block_samples = 0x200;
		else
			block_samples = 0x100;
		block_bytes = block_samples * sample_bytes * channels;
		if (needed < block_bytes) {
			needed = 0;
		} else {
			u32 device_rate = *(u32 *)(dev_state + 8);
			u32 src_rate = *(u32 *)(chn_state + 0x4c);

			/* The stock path can reach the divide with a zero block size. */
			needed = ((needed / block_bytes) * block_bytes * device_rate) / src_rate;
		}
	}

	if (vqe_enabled) {
		u8 *vqe_fields = &(*(u8 *)((char *)&mi_ao_data + 0x210)) + chn_offset;
		u32 sample_bytes, block_bytes;

		queued = *(u32 *)(vqe_fields + 8);
		needed += queued;
		if (needed > *(u32 *)(vqe_fields + 4)) {
			queue_full = true;
			needed = queued;
		}

		if (frame[0] == 0) {
			sample_bytes = 2;
		} else if (frame[0] == 1) {
			sample_bytes = 4;
		} else {
			if (AO_SENDFRAME_DEBUG(func, 0))
				MI_SYS_LOG_IMPL_PrintLog(bad_width, func, 0x9ab, frame[0]);
			sample_bytes = 0;
		}
		if (frame[1] == 1) {
			channels = 2;
		} else if (frame[1] == 0 || frame[1] == 2) {
			channels = 1;
		} else {
			if (AO_SENDFRAME_DEBUG(func, 0))
				MI_SYS_LOG_IMPL_PrintLog(bad_mode, func, 0x9ac, frame[1]);
			channels = 0;
		}

		/* The stock code divides by this block size even for invalid formats. */
		block_bytes = channels * sample_bytes * 0x80;
		needed = (needed / block_bytes) * block_bytes;
	}

	queued = *(u32 *)(chn_state + 0x22c);
	needed += queued;
	if (needed > *(u32 *)(chn_state + 0x228)) {
		queue_full = true;
		needed = queued;
	}
	threshold = channels == 1 ? (needed + 0x40) * 2 : needed + 0x80;
	do {
		if (timeout_ms != -1 && polls-- < 0)
			return buffer_full;
		result = MI_AO_QueryChnStat(device, channel, status);
		if (result)
			return result;
		if (status[0] <= threshold) {
			if (AO_SENDFRAME_DEBUG(func, 0))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Need size[%d] > total Dma buffer size[%d].\n\033[0m",
							 func, channels == 1 ? 0x9cb : 0x9e3,
							 (int)threshold, (int)status[0]);
			return buffer_full;
		}
	} while (status[1] <= threshold);

	if (adec_enabled) {
		int *adec_queue = (int *)(chn_state + 0x1e4);
		int *next_queue = src_enabled ? src_queue :
				  vqe_enabled ? vqe_queue : output_queue;

		if (_MI_AO_QueueInsert(adec_queue, (void *)frame[2], frame_len) == buffer_full)
			queue_full = true;
		result = _MI_AO_DoAdec(device, channel, adec_queue, next_queue,
				       (u32 *)(chn_state + 0x1c0));
		if (result) {
			if (AO_SENDFRAME_DEBUG(func, 1))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: _MI_AO_DoAdec failed\n\033[0m",
							 func, src_enabled ? 0xa3a :
							 vqe_enabled ? 0xa43 : 0xa4c);
			return result;
		}
	} else {
		int *first_queue = src_enabled ? src_queue :
				   vqe_enabled ? vqe_queue : output_queue;

		if (_MI_AO_QueueInsert(first_queue, (void *)frame[2], frame_len) == buffer_full)
			queue_full = true;
	}

	if (src_enabled) {
		result = _MI_AO_DoSrc(device, channel, frame, src_queue,
				      vqe_enabled ? vqe_queue : output_queue);
		if (result) {
			if (AO_SENDFRAME_DEBUG(func, 1))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: _MI_AO_DoSrc failed\n\033[0m",
							 func, vqe_enabled ? 0xa56 : 0xa5f);
			return result;
		}
	}

	if (vqe_enabled) {
		void *scratch = *(void **)(chn_state + 0x234);
		u32 sample_bytes;
		int block_bytes;

		if (!scratch) {
			if (AO_SENDFRAME_DEBUG(vqe_func, 0))
				MI_SYS_LOG_IMPL_PrintLog(null_pointer, vqe_func, 0x495);
			result = 0xa0052006;
			goto vqe_failed;
		}
		if (frame[0] == 0) {
			sample_bytes = 2;
		} else if (frame[0] == 1) {
			sample_bytes = 4;
		} else {
			if (AO_SENDFRAME_DEBUG(vqe_func, 0))
				MI_SYS_LOG_IMPL_PrintLog(bad_width, vqe_func, 0x496, frame[0]);
			sample_bytes = 0;
		}
		if (frame[1] == 1) {
			channels = 2;
		} else if (frame[1] == 0 || frame[1] == 2) {
			channels = 1;
		} else {
			if (AO_SENDFRAME_DEBUG(vqe_func, 0))
				MI_SYS_LOG_IMPL_PrintLog(bad_mode, vqe_func, 0x497, frame[1]);
			channels = 0;
		}

		block_bytes = channels * sample_bytes * 0x80;
		if (READ_ONCE(vqe_queue[3]) >= block_bytes) {
			/* The stock path checks the queue again before the first draw. */
			while (READ_ONCE(vqe_queue[3]) >= block_bytes) {
				memset(scratch, 0, 0x6400);
				result = _MI_AO_QueueDraw(vqe_queue, scratch, block_bytes);
				if (result)
					goto vqe_failed;
				result = _MI_AO_QueueInsert(output_queue, scratch, block_bytes);
			}
			if (result)
				goto vqe_failed;
		}
	}

	result = _MI_AO_SendToChnInputPort(device, channel, (u32 *)output_queue,
					   (u32 *)frame);
	if (result)
		return result;
	return queue_full ? buffer_full : 0;

vqe_failed:
	if (AO_SENDFRAME_DEBUG(func, 1))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: _MI_AO_DoVqe failed\n\033[0m",
					 func, 0xa69);
	return result;
}

EXPORT_SYMBOL(MI_AO_SendFrame);

u32 _MI_AO_QueueInit(u32 *queue)
{
    u32 line;
    const char *const name = "_MI_AO_QueueInit";
    const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";

    if (!queue) {
        line = 0x415;
    } else {
        queue[4] = (u32)vmalloc(0x6400);
        if (queue[4]) {
            queue[0] = 0;
            queue[1] = 0;
            queue[3] = 0;
            queue[2] = 0x6400;
            return 0;
        }
        line = 0x41b;
    }
    if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", name, line);
    return 0xa0052006;
}

int MI_AO_EnableAdec(int device, int channel)
{
    const char *name = "MI_AO_EnableAdec";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";
    u8 *state = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + channel * 0x220 + device * 0x2b8;
    u32 args[2], context[4];
    int (*callback)(void *, void *);
    int result;

    if (state[0x1bc] != 1) {
        if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Dev%d Chn%d Adec Attr is not set\n\033[0m", name, 0xd7c, device, channel);
        return 0xa0052009;
    }
    if (state[0x38] != 1) {
        if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Dev%d Chn%d is not enabled\n\033[0m", name, 0xd83, device, channel);
        return 0xa0052017;
    }
    if (state[0x1bd] == 1)
        return 0;
    memset(args, 0, sizeof(args));
    args[0] = device;
    args[1] = channel;
    memset(context, 0, sizeof(context));
    callback = (void *)MI_DEVICE_WrapperFunction(0x40086916);
    result = callback(context, args);
    if (context[2])
        mutex_unlock((struct mutex *)context[2]);
    if (result)
        return result;
    if (*(u32 *)(state + 0x1c0) == 2) {
        const char *init_name = "_MI_AO_AdecInit";
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(init_name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", init_name, 0x3f0);
        result = 0xa0052006;
    } else {
        *(u32 *)(state + 0x1e0) = 0;
        result = _MI_AO_QueueInit((u32 *)(state + 0x1e4));
        if (!result) {
            state[0x1bd] = 1;
            return 0;
        }
    }
    if (*(u32 *)(state + 0x1e0)) {
        vfree(*(void **)(state + 0x1e0));
        *(u32 *)(state + 0x1e0) = 0;
    }
    _MI_AO_QueueDeinit((u32 *)(state + 0x1e4));
    return result;
}

EXPORT_SYMBOL(MI_AO_EnableAdec);

int MI_AO_EnableVqe(u32 device, u32 channel)
{
    u8 *state = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + device * 0x2b8 + channel * 0x220;
    u32 args[2] = { 0 }, context[4];
    int (*callback)(u32 *, u32 *);
    void (*free_apc)(void *);
    int result;

    if (state[0x51] != 1)
        return 0xa0052009;
    if (state[0x38] != 1)
        return 0xa0052017;
    if (state[0x50] == 1)
        return 0;
    args[0] = device; args[1] = channel;
    memset(context, 0, sizeof(context));
    callback = (void *)MI_DEVICE_WrapperFunction(0x40086913);
    result = callback(context, args);
    if (context[2])
        mutex_unlock((struct mutex *)context[2]);
    if (result)
        return result;
    result = _MI_AO_QueueInit((u32 *)(state + 0x20c));
    if (!result) {
        state[0x50] = 1;
        return 0;
    }
    if (*(u32 *)(state + 0x1d8)) {
        free_apc = *(void (**)(void *))(&(*(u8 *)((char *)&mi_ao_data + 0x0)) + device * 0x2b8 + 0x274);
        if (!free_apc) {
            if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch("MI_AO_EnableVqe") || MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c"))
                MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: IaaApc_Free function pointer is NULL!!!\n\033[0m", "MI_AO_EnableVqe", 0xcd1);
            return 0xa0052006;
        }
        free_apc((void *)*(u32 *)(state + 0x1d8));
        *(u32 *)(state + 0x1d8) = 0;
    }
    if (*(u32 *)(state + 0x1dc)) {
        vfree((void *)*(u32 *)(state + 0x1dc));
        *(u32 *)(state + 0x1dc) = 0;
    }
    _MI_AO_QueueDeinit((u32 *)(state + 0x20c));
    return result;
}

EXPORT_SYMBOL(MI_AO_EnableVqe);

int MI_AO_EnableReSmp(u32 device, u32 channel, u32 rate)
{
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c";
    const char *func = "MI_AO_EnableReSmp";
    const char *init = "_MI_AO_ReSmpInit";
    const char *convert = "_MI_AO_GetSrcConvertMode";
    u8 *dev = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + device * 0x2b8;
    u8 *state = dev + channel * 0x220;
    u32 args[3] = { 0 }, context[4], output_rate, line;
    int (*callback)(void *, void *);
    void (*release)(void *);
    int result;

    if (rate != 8000 && rate != 16000 && rate != 32000 && rate != 48000) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Sample Rate is illegal = %u.\n\033[0m", func, 0xafe, rate);
        return 0xa0052003;
    }
    if (rate == *(u32 *)(dev + 8)) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Don't need to resample!!!\n\033[0m", func, 0xb05);
        return 0xa0052003;
    }
    if (*dev != 1 || state[0x38] != 1)
        return 0xa0052017;
    args[0] = device; args[1] = channel; args[2] = rate;
    memset(context, 0, sizeof(context));
    callback = (void *)MI_DEVICE_WrapperFunction(0x400c6907);
    result = callback(context, args);
    if (context[2])
        mutex_unlock((struct mutex *)context[2]);
    if (result)
        return result;
    output_rate = *(u32 *)(dev + 8);
    if (*(u32 *)(dev + 0x14) > 2 &&
        (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(init) || MI_DEVICE_IsDebugFileMatch(file)))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: eSoundmode is illegal = %u.\n\033[0m", init, 0x29b, *(u32 *)(dev + 0x14));
    if (output_rate != 8000 && output_rate != 16000 && output_rate != 32000 && output_rate != 48000) {
        line = rate == 8000 ? 0x23e : rate == 16000 ? 0x250 : rate == 32000 ? 0x262 : 0x274;
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(convert) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Can't find correct mode for sample rate %d to %d\n\033[0m", convert, line, rate, output_rate);
    } else if (output_rate == rate) {
        line = rate == 8000 ? 0x23e : rate == 16000 ? 0x250 : rate == 32000 ? 0x262 : 0x274;
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(convert) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Can't find correct mode for sample rate %d to %d\n\033[0m", convert, line, rate, output_rate);
    }
    if (!*(u32 *)(state + 0x1d0)) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(init) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: _MI_AO_ReSmpInit Fail !!!!! \n\033[0m", init, 0x2d6);
        result = 0xa0052006;
    } else {
        result = _MI_AO_QueueInit((u32 *)(state + 0x1f8));
        if (!result) {
            *(u32 *)(state + 0x4c) = rate;
            state[0x49] = 1;
            return 0;
        }
    }
    if (*(u32 *)(state + 0x1d0)) {
        release = *(void (**)(void *))(dev + 0x294);
        if (!release) {
            if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
                MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: IaaSrc_Release function pointer is NULL!!!\n\033[0m", func, 0xb39);
            return 0xa0052006;
        }
        release(*(void **)(state + 0x1d0));
        *(u32 *)(state + 0x1d0) = 0;
    }
    if (*(u32 *)(state + 0x1d4)) {
        vfree(*(void **)(state + 0x1d4));
        *(u32 *)(state + 0x1d4) = 0;
    }
    _MI_AO_QueueDeinit((u32 *)(state + 0x1f8));
    return result;
}

EXPORT_SYMBOL(MI_AO_EnableReSmp);

int MI_AO_EnableChn(u32 device, u32 channel)
{
    u8 *state = &(*(u8 *)((char *)&mi_ao_data + 0x0)) + device * 0x2b8 + channel * 0x220;
    u32 args[2] = { 0 }, context[4];
    struct timespec64 now;
    int (*callback)(u32 *, u32 *);
    int result;

    if (state[0x38] == 1)
        return 0;
    args[0] = device; args[1] = channel;
    memset(context, 0, sizeof(context));
    callback = (void *)MI_DEVICE_WrapperFunction(0x40086904);
    result = callback(context, args);
    if (context[2])
        mutex_unlock((struct mutex *)context[2]);
    if (result)
        return result;
    result = _MI_AO_QueueInit((u32 *)(state + 0x220));
    *(u32 *)(state + 0x234) = (u32)vmalloc(0x6400);
    *(u32 *)(state + 0x238) = (u32)vmalloc(0x6400);
    if (!*(u32 *)(state + 0x234) || !*(u32 *)(state + 0x238) || result) {
        _MI_AO_QueueDeinit((u32 *)(state + 0x220));
        if (*(u32 *)(state + 0x234)) {
            vfree((void *)*(u32 *)(state + 0x234));
            *(u32 *)(state + 0x234) = 0;
        }
        if (*(u32 *)(state + 0x238)) {
            vfree((void *)*(u32 *)(state + 0x238));
            *(u32 *)(state + 0x238) = 0;
        }
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch("MI_AO_EnableChn") || MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c"))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Enable chn fail!!!\n\033[0m", "MI_AO_EnableChn", 0x87f);
        return 0xa005200c;
    }
    ktime_get_ts64(&now);
    *(u32 *)(state + 0x250) = device;
    *(u32 *)(state + 0x254) = channel;
    *(u32 *)(state + 0x3c) = channel;
    *(u32 *)(state + 0x240) = (u32)now.tv_sec;
    *(u32 *)(state + 0x244) = (s32)now.tv_sec >> 31;
    state[0x38] = 1;
    *(u32 *)(state + 0x248) = 0;
    *(u32 *)(state + 0x24c) = 0;
    state[0x39] = 1;
    return 0;
}

EXPORT_SYMBOL(MI_AO_EnableChn);

int MI_AO_ClearChnBuf(u32 device, u32 channel)
{
    u32 args[2], context[4];
    u32 base, address;
    int result;
    int (*callback)(void *, void *);

    memset(args, 0, sizeof(args));
    args[0] = device;
    args[1] = channel;
    memset(context, 0, sizeof(context));
    callback = (void *)MI_DEVICE_WrapperFunction(0x4008690b);
    result = callback(context, args);
    if (context[2])
        mutex_unlock((struct mutex *)context[2]);
    if (result)
        return result;

    base = (u32)&(*(u8 *)((char *)&mi_ao_data + 0x0)) + channel * 0x220 + device * 0x2b8;
    address = base + 0x1e4;
    if (address) {
        *(u32 *)address = 0;
        *(u32 *)(address + 4) = 0;
        *(u32 *)(address + 12) = 0;
    }
    address = base + 0x220;
    if (address) {
        *(u32 *)address = 0;
        *(u32 *)(address + 4) = 0;
        *(u32 *)(address + 12) = 0;
    }
    address = base + 0x1f8;
    if (address) {
        *(u32 *)address = 0;
        *(u32 *)(address + 4) = 0;
        *(u32 *)(address + 12) = 0;
    }
    address = base + 0x20c;
    if (address) {
        *(u32 *)address = 0;
        *(u32 *)(address + 4) = 0;
        *(u32 *)(address + 12) = 0;
    }
    return result;
}

EXPORT_SYMBOL(MI_AO_ClearChnBuf);

u32 _MI_AO_G726Init(void *arg1, void *arg2)
{
	if (arg2)
		return 0;
	if (MI_DEVICE_GetDebugLevel() ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_AO_G726Init") ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/ao_api.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", "_MI_AO_G726Init", 0x3d5);
	return 0xa0052006;
}

u32 MI_AO_IOCTL_ReadAoData(u32 arg1, u32 *arg2)
{
    u32 mutex = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 device_id = arg2[0], arg3 = arg2[2];
    void *data = (void *)arg2[1];

    mutex_lock((struct mutex *)mutex);
    *(u32 *)(arg1 + 8) = mutex;
    return MI_AO_IMPL_ReadAoData(device_id, data, arg3);
}

u32 MI_AO_IOCTL_LseekAoData(void *context, const u32 *args)
{
	struct mutex *mutex = (struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
	u32 ao_dev_id;

	/*
	 * The stock wrapper loads these words before locking, even though
	 * the implementation only uses the device ID.
	 */
	(void)READ_ONCE(args[2]);
	(void)READ_ONCE(args[3]);
	ao_dev_id = READ_ONCE(args[0]);
	(void)READ_ONCE(args[4]);

	mutex_lock(mutex);
	*(struct mutex **)((u8 *)context + 8) = mutex;
	return MI_AO_IMPL_LseekAoData(ao_dev_id);
}

u32 MI_AO_IOCTL_SendFrame(u32 context, const u32 *args)
{
    u32 device_id = args[0];
    u32 channel = args[1];
    u32 frame[10];
    u32 i;

    memset(frame, 0, sizeof(frame));
    for (i = 0; i < ARRAY_SIZE(frame); i++)
        frame[i] = args[i + 2];
    mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)));
    *(u32 *)(context + 8) = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    return MI_AO_IMPL_SendFrame(device_id, channel, frame);
}

int MI_AO_IOCTL_DeInit(void *context)
{
    struct mutex *lock = (struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0));

    mutex_lock(lock);
    *(struct mutex **)((u8 *)context + 8) = lock;
    return _MI_AO_DeInit();
}

int MI_AO_IOCTL_Init(u32 context)
{
    mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)));
    *(u32 *)(context + 8) = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    return _MI_AO_Init();
}

u32 MI_AO_IOCTL_SetSrcGain(u32 context, const u32 *arg)
{
    u32 mutex = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 device_id = arg[0];
    int gain = arg[1];

    mutex_lock((struct mutex *)mutex);
    *(u32 *)(context + 8) = mutex;
    return MI_AO_IMPL_SetSrcGain(device_id, gain);
}

u32 MI_AO_IOCTL_GetChnParam(u32 context, u32 *arg)
{
    u32 mutex = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 device_id = arg[0];
    u32 channel = arg[1];

    mutex_lock((struct mutex *)mutex);
    *(u32 *)(context + 8) = mutex;
    return MI_AO_IMPL_GetChnParam(device_id, channel, arg + 2);
}

u32 MI_AO_IOCTL_SetChnParam(u32 context, u32 *arg)
{
    u32 mutex = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 device_id = arg[0];
    u32 channel = arg[1];

    mutex_lock((struct mutex *)mutex);
    *(u32 *)(context + 8) = mutex;
    return MI_AO_IMPL_SetChnParam(device_id, channel, arg + 2);
}

u32 MI_AO_IOCTL_GetAoStartPts(u32 arg1, u32 *arg2)
{
    mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)));
    *(u32 *)(arg1 + 8) = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    return MI_AO_IMPL_GetAoStartPts(arg2[0], (u32 *)arg2[1]);
}

u32 MI_AO_IOCTL_UpdateQueueStatus(void *context, const u32 *args)
{
	struct mutex *lock = (struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
	int device = args[0], channel = args[1];
	u32 status[6];

	memcpy(status, args + 2, sizeof(status));
	mutex_lock(lock);
	*(struct mutex **)((u8 *)context + 8) = lock;
	return MI_AO_IMPL_UpdateQueueStatus(device, channel, status);
}

u32 MI_AO_IOCTL_DisableAdec(u32 arg1, u32 *arg2)
{
    mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)));
    *(u32 *)(arg1 + 8) = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    return MI_AO_IMPL_DisableAdec(arg2[0], arg2[1]);
}

u32 MI_AO_IOCTL_EnableAdec(u32 context, const u32 *args)
{
    u32 device_id = args[0];
    int channel = args[1];

    mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)));
    *(u32 *)(context + 8) = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    return MI_AO_IMPL_EnableAdec(device_id, channel);
}

u32 MI_AO_IOCTL_SetAdecAttr(u32 arg1, u32 *arg2)
{
    mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)));
    *(u32 *)(arg1 + 8) = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    return MI_AO_IMPL_SetAdecAttr(arg2[0], arg2[1], &arg2[2]);
}

u32 MI_AO_IOCTL_DisableVqe(u32 arg1, u32 *arg2)
{
    mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)));
    *(u32 *)(arg1 + 8) = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    return MI_AO_IMPL_DisableVqe(arg2[0], arg2[1]);
}

u32 MI_AO_IOCTL_EnableVqe(void *context, const u32 *args)
{
    u32 ao_dev_id = args[0];
    int ao_channel = args[1];

    mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)));
    *(struct mutex **)((u8 *)context + 8) = (struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    return MI_AO_IMPL_EnableVqe(ao_dev_id, ao_channel);
}

u32 MI_AO_IOCTL_SetVqeAttr(u32 arg1, u32 *arg2)
{
    u32 mutex = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 device_id = arg2[0];
    u32 channel = arg2[1];
    mutex_lock((struct mutex *)mutex);
    *(u32 *)(arg1 + 8) = mutex;
    return MI_AO_IMPL_SetVqeAttr(device_id, channel, arg2 + 2);
}

u32 MI_AO_IOCTL_ClrPubAttr(u32 context, u32 *arg)
{
    u32 ao_dev_id = arg[0];

    mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)));
    *(u32 *)(context + 8) = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    return MI_AO_IMPL_ClrPubAttr(ao_dev_id);
}

u32 MI_AO_IOCTL_GetMute(u32 arg1, u32 *arg2)
{
    u32 device = arg2[0];
    u32 status;
    u8 mute;

    mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)));
    *(u32 *)(arg1 + 8) = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    status = MI_AO_IMPL_GetMute(device, &mute);
    *(u8 *)(arg2 + 1) = mute;
    return status;
}

int MI_AO_IOCTL_SetMute(u32 arg1, u32 *arg2)
{
    u32 mutex = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 device_id = arg2[0];
    u8 mute = *(u8 *)&arg2[1];
    mutex_lock((struct mutex *)mutex);
    *(u32 *)(arg1 + 8) = mutex;
    return MI_AO_IMPL_SetMute(device_id, mute);
}

u32 MI_AO_IOCTL_GetVolume(void *context, u32 *args)
{
    u32 ao_dev_id = args[0];
    u32 volume = args[1];
    u32 result;

    mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)));
    *(struct mutex **)((u8 *)context + 8) = (struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    result = MI_AO_IMPL_GetVolume(ao_dev_id, &volume);
    args[1] = volume;
    return result;
}

u32 MI_AO_IOCTL_SetVolume(u32 arg1, u32 *arg2)
{
    u32 mutex = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 device_id = arg2[0];
    s32 volume = arg2[1];
    mutex_lock((struct mutex *)mutex);
    *(u32 *)(arg1 + 8) = mutex;
    return MI_AO_IMPL_SetVolume(device_id, volume);
}

u32 MI_AO_IOCTL_QueryChnStat(u32 arg1, u32 *arg2, u32 arg3, u32 arg4)
{
    u32 device = arg2[0], channel = arg2[1];
    u32 stat[3];
    u32 result;

    memset(stat, 0, 0xc);
    mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)));
    *(u32 *)(arg1 + 8) = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    result = MI_AO_IMPL_QueryChnStat(device, channel, stat);
    arg2[2] = stat[0]; arg2[3] = stat[1]; arg2[4] = stat[2];
    return result;
}

int MI_AO_IOCTL_ClearChnBuf(u32 arg1, u32 *arg2)
{
    u32 mutex = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 device_id = arg2[0], channel = arg2[1];
    mutex_lock((struct mutex *)mutex);
    *(u32 *)(arg1 + 8) = mutex;
    return MI_AO_IMPL_ClearChnBuf(device_id, channel);
}

u32 MI_AO_IOCTL_ResumeChn(u32 arg1, u32 *arg2)
{
    u32 mutex = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 device_id = arg2[0], channel = arg2[1];
    mutex_lock((struct mutex *)mutex);
    *(u32 *)(arg1 + 8) = mutex;
    return MI_AO_IMPL_ResumeChn(device_id, channel);
}

u32 MI_AO_IOCTL_PauseChn(u32 arg1, u32 *arg2)
{
    u32 mutex = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 device_id = arg2[0], channel = arg2[1];
    mutex_lock((struct mutex *)mutex);
    *(u32 *)(arg1 + 8) = mutex;
    return MI_AO_IMPL_PauseChn(device_id, channel);
}

u32 MI_AO_IOCTL_DisableReSmp(u32 ioctl_context, const u32 *args)
{
    struct mutex *mutex = (struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 device_id = args[0], channel = args[1];

    mutex_lock(mutex);
    *(u32 *)(ioctl_context + 8) = (u32)mutex;
    return MI_AO_IMPL_DisableReSmp(device_id, channel);
}

u32 MI_AO_IOCTL_EnableReSmp(u32 arg1, u32 *arg2)
{
    u32 device = arg2[0];
    u32 arg_b = arg2[1];
    u32 arg_c = arg2[2];

    mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)));
    *(u32 *)(arg1 + 8) = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    return MI_AO_IMPL_EnableReSmp(device, arg_b, arg_c);
}

int MI_AO_IOCTL_DisableChn(u32 arg1, const u32 *arg2)
{
    u32 mutex = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 device_id = arg2[0], channel = arg2[1];
    mutex_lock((struct mutex *)mutex);
    *(u32 *)(arg1 + 8) = mutex;
    return MI_AO_IMPL_DisableChn(device_id, channel);
}

u32 MI_AO_IOCTL_EnableChn(u32 arg1, u32 *arg2)
{
    u32 mutex = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 device_id = arg2[0], channel = arg2[1];
    mutex_lock((struct mutex *)mutex);
    *(u32 *)(arg1 + 8) = mutex;
    return MI_AO_IMPL_EnableChn(device_id, channel);
}

u32 MI_AO_IOCTL_Disable(u32 context, const u32 *arg)
{
    u32 mutex = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 device = *arg;

    mutex_lock((struct mutex *)mutex);
    *(u32 *)(context + 8) = mutex;
    return MI_AO_IMPL_Disable(device);
}

u32 MI_AO_IOCTL_Enable(u32 context, const u32 *arg)
{
    u32 mutex = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 enable = *arg;

    mutex_lock((struct mutex *)mutex);
    *(u32 *)(context + 8) = mutex;
    return MI_AO_IMPL_Enable(enable);
}

u32 MI_AO_IOCTL_GetPubAttr(u32 arg1, u32 *arg2)
{
    u32 attr[12];
    u32 result, i;

    memset(attr, 0, 0x2c);
    mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)));
    *(u32 *)(arg1 + 8) = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    result = MI_AO_IMPL_GetPubAttr(arg2[0], attr);
    for (i = 0; i < 11; i++) arg2[i + 1] = attr[i];
    return result;
}

u32 MI_AO_IOCTL_SetPubAttr(u32 context, u32 *arg)
{
    u32 mutex = (u32)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u32 device_id = arg[0];

    mutex_lock((struct mutex *)mutex);
    *(u32 *)(context + 8) = mutex;
    return MI_AO_IMPL_SetPubAttr(device_id, arg + 1);
}

int mi_ao_process_exit(int *client, void *arg2, void *arg3, void *arg4)
{
	MI_COMMON_Print("client [%d] disconnected, module:%s\n", client[1],
		       *(const char **)(*client + 0xc));
	return _MI_AO_DeInit();
}

int mi_ao_process_init(u32 *client)
{
    MI_COMMON_Print("client [%d] connected, module:%s\n", client[1],
                    *(const char **)(client[0] + 0xc));
    return _MI_AO_Init();
}

u32 MI_DEVICE_WrapperFunction(u32 command)
{
    u8 index = command;

    if (index < 0x21)
        return *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)) + (u32)index * 4 + 0x24);
    return 0;
}

u32 MI_DEVICE_GetDebugLevel(void)
{
    return *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)) + 0xa8);
}

int MI_DEVICE_IsDebugFileMatch(const char *path)
{
	const char *base;

	if (!(*(u8 *)((char *)mi_ao_bss + 0x0)))
		return 0;
	base = strrchr(path, '/');
	if (base)
		path = base + 1;
	return strstr((const char *)&(*(u8 *)((char *)mi_ao_bss + 0x0)), path) != NULL;
}

int MI_DEVICE_IsDebugFuncMatch(const char *func)
{
    if (!((char *)((char *)mi_ao_bss + 0x100))[0])
        return 0;
    return strstr(((char *)((char *)mi_ao_bss + 0x100)), func) != NULL;
}

u32 MI_DEVICE_Instance(void)
{
    return (*(u32 *)((char *)&mi_ao_data + 0xb8c));
}

u32 MI_DEVICE_GetSelfDir(void)
{
    return *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_ao_data + 0xae0)) + 0xb4);
}

u32 _MI_AO_IMPL_OnDumpInputPortAttr(void)
{
    return 0;
}

u32 _MI_AO_IMPL_OnDumpOutputPortAttr(ao_attr_print_callback print, u32 arg2,
				     u32 dev, u8 *attr)
{
	return 0;
}

u32 _MI_AO_CreateDevice(u32 dev_id)
{
	const char *const func = "_MI_AO_CreateDevice";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
	u8 *device = ((u8 *)((char *)mi_ao_bss + 0x210)) + dev_id * 0x240;
	u32 dev_info[0x1ac / sizeof(u32)];
	void *proc_ops[5];
	struct proc_dir_entry *dir;
	void *handle;
	u64 *dma_phys = (u64 *)(device + 0x1f0);
	u64 *tmp_phys = (u64 *)(device + 0x200);
	u32 bytes_per_sample;
	u32 sample_rate;
	u32 size;

	/* The stock code reads the device state before validating the index. */
	if (device[0] == 1)
		return 0;
	if (dev_id >= 4) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m",
				func, 0x316, dev_id);
		return 0xa0052001;
	}

	switch (*(u32 *)(device + 0xc)) {
	case 0:
		bytes_per_sample = 2;
		break;
	case 1:
		bytes_per_sample = 4;
		break;
	default:
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m",
				func, 0x317, *(u32 *)(device + 0xc));
		bytes_per_sample = 0;
		break;
	}

	memset(dev_info, 0, sizeof(dev_info));
	dev_info[0] = 5;
	dev_info[1] = dev_id;
	dev_info[5] = 1;
	memset(proc_ops, 0, sizeof(proc_ops));
	proc_ops[0] = _MI_AO_IMPL_OnDumpDevAttr;
	proc_ops[1] = _MI_AO_IMPL_OnDumpChannelAttr;
	proc_ops[2] = _MI_AO_IMPL_OnDumpInputPortAttr;
	proc_ops[3] = _MI_AO_IMPL_OnDumpOutputPortAttr;
	proc_ops[4] = _MI_AO_IMPL_OnHelp;

	dir = MI_COMMON_RealGetSelfDir((struct proc_dir_entry *)MI_DEVICE_GetSelfDir());
	handle = mi_sys_RegisterDev(dev_info, device, proc_ops, dir);
	*(void **)(device + 0x20c) = handle;
	if (!handle && (MI_DEVICE_GetDebugLevel() ||
			MI_DEVICE_IsDebugFuncMatch(func) ||
			MI_DEVICE_IsDebugFileMatch(file)))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;31m[MI ERR ]: %s[%d]: MI AO device %d failed to register dev.\n\033[0m",
			func, 0x33f, (int)dev_id);

	/* Stock code registers commands even when device registration fails. */
	mi_sys_RegistCommand((u32)"setaomute", 1, (u32)_MI_AO_ProcSetAoMute, (int)handle);
	mi_sys_RegistCommand((u32)"setaovolume", 1, (u32)_MI_AO_ProcSetAoVolume, (int)handle);
	mi_sys_RegistCommand((u32)"checksize", 1, (u32)_MI_AO_ProcCheckSize, (int)handle);
	mi_sys_RegistCommand((u32)"dump", 2, (u32)_MI_AO_ProcDumpPcm, (int)handle);

	sample_rate = *(u32 *)(device + 8);
	*dma_phys = 0;
	*tmp_phys = 0;
	size = (((sample_rate * bytes_per_sample) >> 1) & ~7U) + 8;
	*(u32 *)(device + 0x1fc) = size;
	mi_sys_PrivateDevChnHeapAlloc(5, 0, 0, "ao-dma", size, dma_phys, 0);
	*(void **)(device + 0x1f8) = mi_sys_Vmap(*dma_phys, size, 0);
	mi_sys_PrivateDevChnHeapAlloc(5, 0, 0, "ao-tmp", size, tmp_phys, 0);
	*(void **)(device + 0x208) = mi_sys_Vmap(*tmp_phys, size, 0);
	printk("[%s:%d] u64DMAPhyBufAddr=%llu, u64TmpPhyBufAddr=%llu.\n",
	       func, 0x35a, *dma_phys, *tmp_phys);
	return 0;
}

u32 _MI_AO_IMPL_OnDumpDevAttr(ao_attr_print_callback print, u32 arg2, u32 dev, u8 *attr)
{
    char work[15] = {0}, bits[15] = {0}, sound[15] = {0}, fmt[15] = {0}, clock[15] = {0};
    u32 volume = *(u32 *)(attr + 0x1e8), rate = *(u32 *)(attr + 8);
    u32 frame = *(u32 *)(attr + 0x1c);
    u8 mute = attr[0x1ec], started = attr[0x228], sync = attr[0x30];
    u32 v;
    v = *(u32 *)(attr + 0x28);
    strcpy(fmt, v == 0 ? "I2S-MSB" : v == 1 ? "LEFT-MSB" : "not-set");
    v = *(u32 *)(attr + 0x2c);
    strcpy(clock, v == 0 ? "disable" : v == 1 ? "12.228M" : v == 2 ? "16.384M" : v == 3 ? "18.432M" : v == 4 ? "24.576M" : "not-set");
    v = *(u32 *)(attr + 0x10);
    strcpy(work, v == 0 ? "i2s-mas" : v == 1 ? "i2s-sla" : v == 2 ? "tdm-mas" : "not-set");
    v = *(u32 *)(attr + 0xc);
    strcpy(bits, v == 0 ? "16bit" : v == 1 ? "24bit" : "not-set");
    v = *(u32 *)(attr + 0x14);
    strcpy(sound, v == 0 ? "mono" : v == 1 ? "stereo" : "not-set");
    print(print, arg2, "\n======================================Private AO%d Info ======================================\n", dev);
    print(print, arg2, "-----Start AO Dev%d Attr------------------------------------------------------------------------\n", dev);
    print(print, arg2, "AoDev  WorkMode  SampR  BitWidth  SondMod  PtNumPerFrm\n");
    print(print, arg2, "%5d  %8s  %5d  %8s  %7s  %11d \n", *(u32 *)(attr + 4), work, rate, bits, sound, frame);
    print(print, arg2, "I2sMclk    I2sFmt  bI2sSync  bMute  VolumeDb  bStartPcmOut\n");
    print(print, arg2, "%7s  %8s  %8d  %5d  %8d  %12d\n", clock, fmt, sync, mute, volume, started);
    print(print, arg2, "-----End AO Dev%d Attr--------------------------------------------------------------------------\n", dev);
    print(print, arg2, "\n");
    return 0;
}

u32 _MI_AO_ProcDumpPcm(ao_dump_print_callback print, u32 arg2, u32 arg3, u32 argc, char **argv, u32 *context)
{
    u32 dev = context[1], channel = context[2];
    u8 *entry = ((u8 *)((char *)mi_ao_bss + 0x210)) + dev * 0x14;
    char mode[15] = {0};
    char path[64] = {0};
    struct file *file;
    const char *format;

    if (!print) {
        printk("[%s][%s][%d]Case %s BUG ON!!!\n", "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c", "_MI_AO_ProcDumpPcm", 0x2c4, "handle.OnPrintOut == NULL");
        BUG();
    }
    if (((u8 *)((char *)mi_ao_bss + 0x210))[dev * 0x240] != 1) {
        print(print, arg2, "MI_AO Dev%d is not enable. \n", dev);
        return 0xa0052017;
    }
    if (entry[0x90c] == 1) {
        print(print, arg2, "MI_AO Dev%d dump is running. \n", dev);
        return 0;
    }
    if (context[5] == 0) strcpy(mode, "MONO");
    else if (context[5] == 1) strcpy(mode, "STERO");
    if (argc < 2) {
        print(print, arg2, "Unsupport command \n");
        print(print, arg2, "dump [Path] [Count] ; Dump pcm data .\n");
        return 0xa0052008;
    }
    format = argv[1][strlen(argv[1]) - 1] == '/' ? "%sDev%d_%d_%s.pcm" : "%s/Dev%d_%d_%s.pcm";
    /* Vendor bug, fixed: a path longer than the buffer overran the stack. */
    snprintf(path, sizeof(path), format, argv[1], dev, channel, mode);
    kstrtouint(argv[2], 0, (u32 *)(entry + 0x904));
    print(print, arg2, "MaxCount:%d\n", *(u32 *)(entry + 0x904));
    print(print, arg2, "Path:%s\n", path);
    file = filp_open(path, 0x42, 0644);
    *(struct file **)(entry + 0x910) = file;
    if (IS_ERR(file)) {
        print(print, arg2, "Open Failed:%s\n", path);
        return 0xa0052003;
    }
    entry[0x90c] = 1;
    return 0;
}

u32 _MI_AO_ProcCheckSize(ao_print_callback print, u32 arg2, u32 arg3, u32 argc, char **argv, u32 *context)
{
    u32 dev = context[1];
    u8 *entry = ((u8 *)((char *)mi_ao_bss + 0x210)) + dev * 0x24;
    struct timer_list *timer = (struct timer_list *)(entry + 0x950);
    const char *message;

    if (!print) {
        printk("[%s][%s][%d]Case %s BUG ON!!!\n", "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c", "_MI_AO_ProcCheckSize", 0x24e, "handle.OnPrintOut == NULL");
        BUG();
    }
    if (((u8 *)((char *)mi_ao_bss + 0x210))[dev * 0x240] != 1) {
        print(print, arg2, "MI_AO Dev%d is not enable. \n", dev);
        return 0xa0052017;
    }
    if (argc < 2) {
        print(print, arg2, "Unsupport command \n");
        goto usage;
    }
    if (!strncmp(argv[1], "ON", 2)) {
        if (!entry[0x970]) {
            *(u32 *)(entry + 0x968) = 0;
            *(u32 *)(entry + 0x96c) = 0;
            entry[0x970] = 1;
            init_timer_key(timer, 0, NULL, NULL);
            timer->function = _MI_AO_TimerFunc;
            timer->data = dev;
            mod_timer(timer, jiffies + 100);
            message = "MI_AO Dev%d check size ON success. \n";
        } else message = "MI_AO Dev%d check size is running. \n";
    } else if (!strncmp(argv[1], "OFF", 3)) {
        if (entry[0x970] == 1) {
            entry[0x970] = 0;
            *(u32 *)(entry + 0x968) = 0;
            *(u32 *)(entry + 0x96c) = 0;
            del_timer(timer);
            message = "MI_AO Dev%d check size OFF success. \n";
        } else message = "MI_AO Dev%d check size is not running. \n";
    } else goto usage;
    print(print, arg2, message, dev);
    return 0;
usage:
    print(print, arg2, "checkszie [ON/OFF]; Enable/Disable  Check data size per second .\n");
    return 0xa0052008;
}

void _MI_AO_TimerFunc(unsigned long data)
{
	u8 *device = ((u8 *)((char *)mi_ao_bss + 0x210)) + data * 0x240;
	u8 *entry = ((u8 *)((char *)mi_ao_bss + 0x210)) + data * 0x24;
	struct timer_list *timer = (struct timer_list *)(entry + 0x950);
	u32 previous_size = *(u32 *)(entry + 0x96c);
	s32 size_delta = (s32)(*(u32 *)(entry + 0x968) - previous_size);

	printk("MI_AO Dev%d Size Per Second Time:%lld, %d\n",
	       (int)data, *(s64 *)(device + 0x1d8), size_delta);
	*(u32 *)(entry + 0x96c) = *(u32 *)(entry + 0x968);
	mod_timer(timer, jiffies + 100);
}

u32 _MI_AO_ProcSetAoMute(ao_print_callback print, u32 arg2, u32 arg3,
                         u32 argc, char **argv, u8 *context)
{
    if (!print) {
        printk("[%s][%s][%d]Case %s BUG ON!!!\n", "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c", "_MI_AO_ProcSetAoMute", 0x1ff, "handle.OnPrintOut == NULL");
        BUG();
    }
    if (argc < 2) {
        print(print, arg2, "Unsupport command count: %d.\n", argc);
        print(print, arg2, "setaomute [ON, OFF];              Enable/Disable AO mute.\n");
    } else if (!strcmp(argv[1], "ON")) {
        context[0x1ec] = 1;
        return 0;
    } else if (!strcmp(argv[1], "OFF")) {
        context[0x1ec] = 0;
        return 0;
    } else {
        print(print, arg2, "Unsupport command: %s \n", argv[0]);
    }
    return 0xa0052008;
}

u32 _MI_AO_IMPL_OnDumpChannelAttr(ao_attr_print_callback print, u32 arg2,
				  u32 arg3, u8 *attr)
{
	u32 channel_snapshot[0x1b0 / sizeof(u32)];
	u32 vqe_snapshot[0x168 / sizeof(u32)];
	u8 *channel = (u8 *)channel_snapshot;
	const u8 *vqe = (const u8 *)vqe_snapshot;
	char speed[15], codec[15], codec_mode[15], sound_mode[15];
	const char *speed_name, *codec_name, *mode_name, *sound_name;
	struct timespec64 now;
	const s16 *eq_gain, *input_ratio, *output_ratio;
	s32 dev, chn, in_rate, out_rate, adec_rate;
	s32 frame_count, queue_max, queue_remain;
	s64 queue_size, queue_runtime, total_size, runtime;
	u32 adec_type, adec_mode, adec_sound_mode;
	u8 resample, vqe_enabled, adec_enabled;
	unsigned int i;

	memcpy(channel_snapshot, attr + 0x38, sizeof(channel_snapshot));

	/* Refresh the VQE flags and scalar fields after taking the snapshot. */
	for (i = 0x54; i < 0x58; i++)
		channel[i - 0x38] = attr[i];
	for (i = 0x58; i <= 0x90; i += sizeof(u32))
		*(u32 *)(channel + i - 0x38) = *(u32 *)(attr + i);
	for (i = 0xa8; i <= 0xb4; i += sizeof(u32))
		*(u32 *)(channel + i - 0x38) = *(u32 *)(attr + i);

	adec_type = *(u32 *)(attr + 0x1bc);
	adec_rate = *(s32 *)(attr + 0x1c0);
	adec_sound_mode = *(u32 *)(attr + 0x1c4);
	adec_mode = *(u32 *)(attr + 0x1c8);
	chn = *(s32 *)(attr + 0x3c);
	queue_max = *(s32 *)(attr + 0x1d0);
	queue_remain = *(s32 *)(attr + 0x1d4);
	queue_runtime = *(s64 *)(attr + 0x1d8);
	queue_size = *(s64 *)(attr + 0x1e0);
	resample = attr[0x49];
	in_rate = *(s32 *)(attr + 0x4c);
	vqe_enabled = attr[0x50];
	adec_enabled = attr[0x52];
	out_rate = *(s32 *)(attr + 8);
	dev = *(s32 *)(attr + 4);

	memset(speed, 0, sizeof(speed));
	memset(codec_mode, 0, sizeof(codec_mode));
	memset(codec, 0, sizeof(codec));
	memset(sound_mode, 0, sizeof(sound_mode));
	memcpy(vqe_snapshot, channel + 0x1c, sizeof(vqe_snapshot));

	switch (*(const u32 *)(vqe + 0x20)) {
	case 0:
		speed_name = "speed-low";
		break;
	case 1:
		speed_name = "speed-mid";
		break;
	case 2:
		speed_name = "speed-high";
		break;
	default:
		speed_name = "speed-notset";
		break;
	}
	strcpy(speed, speed_name);

	switch (adec_type) {
	case 0:
		codec_name = "g711a";
		break;
	case 1:
		codec_name = "g711u";
		break;
	case 2:
		codec_name = "g726";
		break;
	default:
		codec_name = "notset";
		break;
	}
	strcpy(codec, codec_name);
	if (adec_type == 2) {
		switch (adec_mode) {
		case 0:
			mode_name = "g726_16";
			break;
		case 1:
			mode_name = "g726_24";
			break;
		case 2:
			mode_name = "g726_32";
			break;
		case 3:
			mode_name = "g726_40";
			break;
		default:
			mode_name = "notset";
			break;
		}
		strcpy(codec_mode, mode_name);
	}

	switch (adec_sound_mode) {
	case 0:
		sound_name = "mono";
		break;
	case 1:
		sound_name = "stero";
		break;
	default:
		sound_name = "notset";
		break;
	}
	strcpy(sound_mode, sound_name);

	ktime_get_ts64(&now);
	frame_count = *(s32 *)(attr + 0x214);
	runtime = (s64)(s32)now.tv_sec - *(s64 *)(attr + 0x218);
	total_size = *(s64 *)(attr + 0x220);

	print(print, arg2, "-----Start AO CHN%d STATUS----------------------------------------------------------------------\n", chn);
	print(print, arg2, "AoDev  AoChn  bReSmp  InSampR  OutSampR \n");
	print(print, arg2, "%5d  %5d  %6d  %7d  %8d \n",
	      dev, chn, resample, in_rate, out_rate);
	print(print, arg2, "AoDev  AoChn    TotalFrmCnt      TotalSize        RunTime\n");
	print(print, arg2, "%5d  %5d  %13d  %13lld  %13lld\n",
	      dev, chn, frame_count, total_size, runtime);
	print(print, arg2, "-----Start AO CHN%d Usr Queue STATUS------------------------------------------------------------\n", chn);
	print(print, arg2, "AoDev  AoChn  MaxSize  RemainSize      TotalSize        RunTime\n");
	print(print, arg2, "%5d  %5d  %7d  %10d  %13lld  %13lld\n",
	      dev, chn, queue_max, queue_remain, queue_size, queue_runtime);

	print(print, arg2, "-----AO CHN%d Vqe STATUS------------------------------------------------------------------------\n", chn);
	print(print, arg2, "AoDev  AoChn  bVqe  WorkRate  PoiNum \n");
	print(print, arg2, "%5d  %5d  %4d  %8d  %6d \n",
	      dev, chn, vqe_enabled, *(const s32 *)(vqe + 4),
	      *(const s32 *)(vqe + 8));

	print(print, arg2, "-----AO CHN%d Anr STATUS------------------------------------------------------------------------\n", chn);
	print(print, arg2, "AoDev  AoChn  bAnr  AlgorithmMode       Speed  Intensity  SmoothLevel\n");
	print(print, arg2, "%5d  %5d  %4d  %13d  %10s  %9d  %11d\n",
	      dev, chn, vqe[1], *(const s32 *)(vqe + 0x14), speed,
	      *(const s32 *)(vqe + 0x18), *(const s32 *)(vqe + 0x1c));

	print(print, arg2, "-----AO CHN%d Eq TATUS--------------------------------------------------------------------------\n", chn);
	print(print, arg2, "AoDev  AoChn  bEq  AlgorithmMode  \n");
	print(print, arg2, "%5d  %5d  %3d  %13d  \n",
	      dev, chn, vqe[3], *(const s32 *)(vqe + 0x60));
	print(print, arg2, "EqGainDb:");
	eq_gain = (const s16 *)(vqe + 0x64);
	for (i = 0; i < 129; i++) {
		if (i && i % 10 == 0)
			print(print, arg2, "\n");
		print(print, arg2, "%5d  ", eq_gain[i]);
	}
	print(print, arg2, "\n");

	print(print, arg2, "-----AO CHN%d Hpf STATUS------------------------------------------------------------------------\n", chn);
	print(print, arg2, "AoDev  AoChn  bHpf  AlgorithmMode  HpfFreq  \n");
	print(print, arg2, "%5d  %5d  %4d  %13d  %7d  \n",
	      dev, chn, vqe[0], *(const s32 *)(vqe + 0xc),
	      *(const s32 *)(vqe + 0x10));

	print(print, arg2, "-----AO CHN%d Agc STATUS------------------------------------------------------------------------\n", chn);
	print(print, arg2, "AoDev  AoChn  bAgc  AlgorithmMode  AttackTime  ReleaseTime  DropGainMax  \n");
	print(print, arg2, "%5d  %5d  %4d  %13d  %10d  %11d  %11d   \n",
	      dev, chn, vqe[2], *(const s32 *)(vqe + 0x24),
	      *(const s32 *)(vqe + 0x38), *(const s32 *)(vqe + 0x3c),
	      *(const s32 *)(vqe + 0x34));
	print(print, arg2, "Input Compression ratio:\n");
	input_ratio = (const s16 *)(vqe + 0x40);
	for (i = 0; i < 5; i++)
		print(print, arg2, "%5d  ", input_ratio[i]);
	print(print, arg2, "\n");
	print(print, arg2, "Output Compression ratio:\n");
	output_ratio = (const s16 *)(vqe + 0x4a);
	for (i = 0; i < 5; i++)
		print(print, arg2, "%5d  ", output_ratio[i]);
	print(print, arg2, "\n");
	print(print, arg2, "GainInit  GainMin  GainMax  NoiseGateAttenuationDb  NoiseGateDb  TargetLevelDb  \n");
	print(print, arg2, "%8d  %7d  %7d  %22d  %11d  %13d  \n",
	      *(const s32 *)(vqe + 0x30), *(const s32 *)(vqe + 0x2c),
	      *(const s32 *)(vqe + 0x28), *(const s32 *)(vqe + 0x5c),
	      *(const s32 *)(vqe + 0x58), *(const s32 *)(vqe + 0x54));

	print(print, arg2, "-----AO CHN%d Adec STATUS-----------------------------------------------------------------------\n", chn);
	if (adec_type == 2) {
		print(print, arg2, "AoDev  AoChn    Type       Mode    SondMod      SampR \n");
		print(print, arg2, "%5d  %5d    %4s    %4s    %7s      %5d \n",
		      dev, chn, codec, codec_mode, sound_mode, adec_rate);
	} else {
		print(print, arg2, "AoDev  AoChn  bAdec     Type    SondMod    SampR\n");
		print(print, arg2, "%5d  %5d  %5d    %4s    %7s    %5d\n",
		      dev, chn, adec_enabled, codec, sound_mode, adec_rate);
	}
	print(print, arg2, "-----End AO Chn%d STATUS------------------------------------------------------------------------\n", chn);
	return 0;
}

u32 _MI_AO_IMPL_OnHelp(help_callback callback, u32 arg2)
{
    const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    if (callback == NULL) {
        printk("[%s][%s][%d]Case %s BUG ON!!!\n", file_name, "_MI_AO_IMPL_OnHelp", 0x1f2, "handle.OnPrintOut == NULL");
        BUG();
    }
    callback(callback, arg2, "setaomute [ON, OFF];         Enable/Disable AO mute.\n");
    callback(callback, arg2, "setaovolume [-114 ~ +12dB];  set AO volume.\n");
    callback(callback, arg2, "checksize [ON, OFF];         checksize pcm size per second\n");
    callback(callback, arg2, "dump [Path] [Count];         dump pcm data\n");
    return 0;
}

int _MI_AO_ProcSetAoVolume(ao_print_callback print, u32 arg2, u32 arg3,
			   u32 argc, char **argv, u8 *context)
{
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
	int result;
	s16 gain;

	if (print == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file_name,
		       "_MI_AO_ProcSetAoVolume", 0x221,
		       "handle.OnPrintOut == NULL");
		BUG();
	}
	if (argc < 2) {
		print(print, arg2, "Unsupport command count: %d.\n", argc,
		      print, arg2);
		print(print, arg2,
		      "setaovolume [-114 ~ +12dB];            set AO volume.\n");
		return 0xa0052008;
	}
	gain = (s16)simple_strtol(argv[1], NULL, 10);
	*(u32 *)(context + 0x1e8) = (u32)(s32)gain;
	result = MHAL_AUDIO_SetGainOut(*(u16 *)(context + 4), gain, 0);
	if (result == 0)
		result = MHAL_AUDIO_SetGainOut(*(u16 *)(context + 4), gain, 1);
	return result;
}

u32 MI_AO_IMPL_UpdateQueueStatus(int device, int channel, const u32 *status)
{
	u32 offset = (u32)device * 0x240 + (u32)channel * 0x1b0;

	/* Vendor bug, fixed: the numbers were not checked. */
	if ((u32)device > 3)
		return 0xa0052001;
	if (channel)
		return 0xa0052002;
	memcpy(((u8 *)((char *)mi_ao_bss + 0x210)) + offset + 0x1d0, status, 6 * sizeof(*status));
	return 0;
}

int _MI_AO_Init(void)
{
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    int i, result;

    for (i = 0; i != 4; i++) {
        u8 *device = ((u8 *)((char *)mi_ao_bss + 0x210)) + i * 0x240;
        memset(device, 0, 0x240);
        *(u32 *)(device + 4) = i;
        *(u32 *)(device + 0x1e8) = 0;
    }
    result = MHAL_AUDIO_Init(0);
    memset(((u8 *)((char *)mi_ao_bss + 0xb60)), 0, 0x90);
    memset(((u8 *)((char *)mi_ao_bss + 0xb10)), 0, 0x50);
    if (MI_DEVICE_GetDebugLevel() >= 5 ||
        MI_DEVICE_IsDebugFuncMatch("_MI_AO_Init") ||
        MI_DEVICE_IsDebugFileMatch(file)) {
        if (!result)
            MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: MI_AO init success. \n\033[0m", "_MI_AO_Init", 0x40a);
        else
            MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: MI_AO init fail. \n\033[0m", "_MI_AO_Init", 0x40c);
    }
    return result;
}

u32 MI_AO_IMPL_SetPubAttr(u32 device, u32 *attr)
{
    const char *func = "MI_AO_IMPL_SetPubAttr";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    const char *message;
    u32 line, i;
    u8 *entry;

    if (device > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x43c, device);
        return 0xa0052001;
    }
    if (!attr) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func, 0x43d);
        return 0xa0052006;
    }
    entry = ((u8 *)((char *)mi_ao_bss + 0x210)) + device * 0x240;
    if (entry[0])
        return 0xa0052009;
    if (attr[0] != 8000 && attr[0] != 16000 && attr[0] != 32000 && attr[0] != 48000) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Sample Rate is illegal = %u.\n\033[0m", func, 0x444, attr[0]);
        return 0xa0052003;
    }
    if (attr[7] > 2 || attr[3] > 2 || attr[1] > 1 || attr[2] > 2) {
        message = "\033[1;31m[MI ERR ]: %s[%d]: Attribute of AO is illegal. \n\033[0m";
        line = 0x44a;
    } else if ((attr[7] == 2 && attr[3] == 0) || (attr[7] == 1 && attr[3] == 1)) {
        message = "\033[1;31m[MI ERR ]: %s[%d]: Error channel configure of AO . \n\033[0m";
        line = 0x451;
    } else {
        *(u32 *)(entry + 4) = device;
        entry[1] = 1;
        for (i = 0; i < 11; i++)
            ((u32 *)(entry + 8))[i] = attr[i];
        return 0;
    }
    if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
        MI_SYS_LOG_IMPL_PrintLog(message, func, line);
    return 0xa0052003;
}

u32 MI_AO_IMPL_GetPubAttr(u32 device, u32 *attr)
{
	const char *func = "MI_AO_IMPL_GetPubAttr";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
	u8 *entry;
	int i;

	if (device > 3) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x46c, device);
		return 0xa0052001;
	}
	if (!attr) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func, 0x46d);
		return 0xa0052006;
	}
	entry = ((u8 *)((char *)mi_ao_bss + 0x210)) + device * 0x240;
	if (entry[1] != 1)
		return 0xa0052007;
	for (i = 0; i < 11; i++)
		attr[i] = ((u32 *)(entry + 8))[i];
	return 0;
}

u32 MI_AO_IMPL_Enable(u32 device)
{
    const char *func = "MI_AO_IMPL_Enable";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    u32 pcm[10], i2s[7], width, channels, result;
    u8 *entry;
    struct timespec64 now;

    if (device > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x48c, device);
        return 0xa0052001;
    }
    entry = ((u8 *)((char *)mi_ao_bss + 0x210)) + device * 0x240;
    if (entry[1] != 1)
        return 0xa0052007;
    if (entry[0] == 1)
        return 0;
    if (_MI_AO_CreateDevice(device)) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Create Dev:%d failed\n\033[0m", func, 0x499, device);
        return 0xa0052012;
    }
    entry[0] = 1;
    memset(pcm, 0, sizeof(pcm));
    pcm[0] = *(u32 *)(entry + 8);
    pcm[1] = *(u32 *)(entry + 12);
    channels = (u16)*(u32 *)(entry + 0x24);
    *(u16 *)&pcm[2] = channels;
    ((u8 *)pcm)[10] = 1;
    if (pcm[1] == 0)
        width = 2;
    else if (pcm[1] == 1)
        width = 4;
    else {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m", func, 0x4aa, pcm[1]);
        width = 0;
    }
    pcm[3] = *(u32 *)(entry + 0x1f8);
    pcm[4] = *(u32 *)(entry + 0x1f0);
    pcm[5] = *(u32 *)(entry + 0x1f4);
    pcm[6] = *(u32 *)(entry + 0x1fc);
    pcm[7] = width * channels * *(u32 *)(entry + 0x1c);
    pcm[8] = channels * 150 * ((s32)pcm[0] / 1000) * width;
    MHAL_AUDIO_ConfigPcmOut((u16)device, pcm);
    memset(i2s, 0, sizeof(i2s));
    i2s[0] = *(u32 *)(entry + 0x10);
    i2s[1] = *(u32 *)(entry + 0xc);
    i2s[2] = *(u32 *)(entry + 0x28);
    i2s[3] = *(u32 *)(entry + 8);
    i2s[5] = 1;
    channels = *(u32 *)(entry + 0x24);
    *(u16 *)&i2s[6] = channels < 2 ? 2 : channels;
    if (device == 1)
        MHAL_AUDIO_ConfigI2sOut(1, i2s);
    result = MHAL_AUDIO_OpenPcmOut((u16)device);
    ktime_get_ts64(&now);
    *(s64 *)(entry + 0x218) = (s32)now.tv_sec;
    if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: MI_AO IMPL Enable success. \n\033[0m", func, 0x4cf);
    return result;
}

u32 MI_AO_IMPL_EnableChn(u32 ao_dev_id, int channel)
{
    const char *func = "MI_AO_IMPL_EnableChn";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    u8 *device;

    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x4f5, ao_dev_id);
        return 0xa0052001;
    }
    if (channel) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m", func, 0x4f6, channel);
        return 0xa0052002;
    }
    device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
    if (device[0] != 1)
        return 0xa0052017;
    device[0x38] = 1;
    *(u32 *)(device + 0x3c) = 0;
    device[0x39] = 1;
    *(u32 *)(device + 0x40) = 0;
    if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: MI_AO Enable Chn success. \n\033[0m", func, 0x51c);
    return 0;
}

int MI_AO_IMPL_DisableChn(u32 ao_dev_id, u32 channel)
{
	const char *const func = "MI_AO_IMPL_DisableChn";
	const char *const file =
		"/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/"
		"sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
	u8 *device;

	if (ao_dev_id > 3) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m",
				func, 0x52e, ao_dev_id);
		return (int)0xa0052001;
	}
	if (channel != 0) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m",
				func, 0x52f, channel);
		return (int)0xa0052002;
	}

	device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
	device[0x38] = 0;
	*(u32 *)(device + 0x3c) = 0;
	device[0x39] = 0;
	*(u32 *)(device + 0x40) = 0;

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;32m[MI INFO]:%s[%d]: MI_AO Disable Chn success. \n\033[0m",
			func, 0x544);
	return 0;
}

u32 _MI_AO_IMPL_Disable(u32 ao_dev_id)
{
	const char *func = "_MI_AO_IMPL_Disable";
	const char *destroy = "_MI_AO_DestroyDevice";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
	u8 *device, *timer_entry;
	u32 low, high;
	int ret;

	if (ao_dev_id > 3) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x3a3, ao_dev_id);
		return 0xa0052001;
	}
	device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
	if (!device[0])
		return 0;
	if (device[0x38] == 1 && MI_AO_IMPL_DisableChn(ao_dev_id, 0)) {
		if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Disable Chn failed\n\033[0m", func, 0x3b0);
		return 0xa0052012;
	}
	MHAL_AUDIO_StopPcmOut((u16)ao_dev_id);
	MHAL_AUDIO_ClosePcmOut((u16)ao_dev_id);
	timer_entry = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x24;
	if (timer_entry[0x970] == 1) {
		timer_entry[0x970] = 0;
		*(u32 *)(timer_entry + 0x968) = 0;
		*(u32 *)(timer_entry + 0x96c) = 0;
		del_timer((struct timer_list *)(timer_entry + 0x950));
	}
	if (device[0]) {
		printk("[%s:%d] u64DMAPhyBufAddr = %llu, u64TmpPhyBufAddr = %llu.\n", destroy, 0x371,
		       *(unsigned long long *)(device + 0x1f0), *(unsigned long long *)(device + 0x200));
		mi_sys_UnVmap(*(void **)(device + 0x1f8));
		low = *(u32 *)(device + 0x1f0);
		high = *(u32 *)(device + 0x1f4);
		mi_sys_PrivateDevChnHeapFree(5, 0, 0, high, low, high);
		mi_sys_UnVmap(*(void **)(device + 0x208));
		low = *(u32 *)(device + 0x200);
		high = *(u32 *)(device + 0x204);
		mi_sys_PrivateDevChnHeapFree(5, 0, 0, high, low, high);
		ret = mi_sys_UnRegisterDev(*(void **)(device + 0x20c));
		if (ret) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(destroy) || MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: MI AO device %d failed to unregister dev.\n\033[0m", destroy, 0x37d, ao_dev_id);
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev%d DestroyDevice failed\n\033[0m", func, 0x3c6, ao_dev_id);
			return ret;
		}
	}
	device[0] = 0;
	*(u32 *)(device + 0x210) = 0;
	*(u32 *)(device + 0x220) = 0;
	*(u32 *)(device + 0x224) = 0;
	device[0x228] = 0;
	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: MI_AO IMPL Disable success. \n\033[0m", func, 0x3d1);
	return 0;
}

int _MI_AO_DeInit(void)
{
	const char *func = "_MI_AO_DeInit";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
	int device, ret = 0;

	for (device = 0; device < 4; device++) {
		if (((u8 *)((char *)mi_ao_bss + 0x210))[device * 0x240] == 1) {
			ret = _MI_AO_IMPL_Disable(device);
			if (ret && (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Dev%d _MI_AO_IMPL_Disable Failed\n\033[0m", func, 0x41d, device);
		}
	}
	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file)) {
		if (ret)
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: MI_AO Deinit fail. \n\033[0m", func, 0x424);
		else
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: MI_AO Deinit success. \n\033[0m", func, 0x422);
	}
	return ret;
}

u32 MI_AO_IMPL_Disable(u32 ao_dev_id)
{
	/* Vendor bug, fixed: the number was not checked. */
	if (ao_dev_id > 3)
		return 0xa0052001;
	if (((u8 *)((char *)mi_ao_bss + 0x210))[ao_dev_id * 0x240] == 1)
		return _MI_AO_IMPL_Disable(ao_dev_id);
	return 0;
}

u32 MI_AO_IMPL_EnableReSmp(u32 ao_dev_id, int channel, int sample_rate)
{
    const char *func = "MI_AO_IMPL_EnableReSmp";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    u8 *device;

    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x54f, ao_dev_id);
        return 0xa0052001;
    }
    if (channel) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m", func, 0x550, channel);
        return 0xa0052002;
    }
    if (sample_rate != 8000 && sample_rate != 16000 && sample_rate != 32000 && sample_rate != 48000) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Sample Rate is illegal = %u.\n\033[0m", func, 0x551, sample_rate);
        return 0xa0052003;
    }
    device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
    if (device[0] != 1 || device[0x38] != 1)
        return 0xa0052017;
    device[0x49] = 1;
    *(int *)(device + 0x4c) = sample_rate;
    return 0;
}

u32 MI_AO_IMPL_DisableReSmp(u32 ao_dev_id, u32 channel)
{
    const char *name = "MI_AO_IMPL_DisableReSmp";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";

    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
            MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", name, 0x565, ao_dev_id);
        return 0xa0052001;
    }
    if (channel) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
            MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m", name, 0x566, channel);
        return 0xa0052002;
    }
    ((u8 *)((char *)mi_ao_bss + 0x210))[ao_dev_id * 0x240 + 0x49] = 0;
    return 0;
}

u32 MI_AO_IMPL_PauseChn(u32 ao_dev_id, u32 ao_chn)
{
    u8 *device;
    const char *const function_name = "MI_AO_IMPL_PauseChn";
    const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";

    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(function_name) || MI_DEVICE_IsDebugFileMatch(file_name))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", function_name, 0x57c, ao_dev_id);
        return 0xa0052001;
    }
    if (ao_chn) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(function_name) || MI_DEVICE_IsDebugFileMatch(file_name))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m", function_name, 0x57d, ao_chn);
        return 0xa0052002;
    }
    device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
    if (device[0x38] != 1)
        return 0xa0052017;
    mi_sys_DisableInputPort(*(u32 *)(device + 0x20c), 0, 0, 0);
    device[0x48] = 1;
    MHAL_AUDIO_PausePcmOut(ao_dev_id & 0xffff);
    return 0;
}

u32 MI_AO_IMPL_ResumeChn(u32 ao_dev_id, u32 ao_chn)
{
    const char *func = "MI_AO_IMPL_ResumeChn";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    u8 *device;

    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x59a, ao_dev_id);
        return 0xa0052001;
    }
    if (ao_chn == 0) {
        device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
        if (device[0x38] == 1 && device[0x48] == 1) {
            device[0x48] = 0;
            mi_sys_EnableInputPort(*(int **)(device + 0x20c), 0, 0, 0);
            MHAL_AUDIO_ResumePcmOut((u16)ao_dev_id);
            return 0;
        }
        return 0xa0052017;
    }
    if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m", func, 0x59b, ao_chn);
    return 0xa0052002;
}

int MI_AO_IMPL_ClearChnBuf(u32 ao_dev_id, int ao_chn)
{
    const char *func = "MI_AO_IMPL_ClearChnBuf";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    u8 *device;
    int result;

    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
            MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x5bb, ao_dev_id);
        return 0xa0052001;
    }
    if (ao_chn) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
            MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m", func, 0x5bc, ao_chn);
        return 0xa0052002;
    }
    result = MHAL_AUDIO_PrepareToRestartPcmOut((u16)ao_dev_id);
    if (result) {
        if (MI_DEVICE_GetDebugLevel() >= 2 || MI_DEVICE_IsDebugFuncMatch(func) ||
            MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Ao:%d clear failed\n\033[0m", func, 0x5c5, ao_dev_id);
        return result;
    }
    device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
    *(u32 *)(device + 0x210) = 0;
    device[0x228] = 0;
    if (MI_DEVICE_GetDebugLevel() >= 2 || MI_DEVICE_IsDebugFuncMatch(func) ||
        MI_DEVICE_IsDebugFileMatch(file))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Clear\n\033[0m", func, 0x5cc);
    return 0;
}

u32 MI_AO_IMPL_QueryChnStat(u32 ao_dev_id, u32 channel, u32 *stat)
{
    const char *const func = "MI_AO_IMPL_QueryChnStat";
    const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    u8 *device;
    int result;

    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x5de, ao_dev_id);
        return 0xa0052001;
    }
    if (channel) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m", func, 0x5df, channel);
        return 0xa0052002;
    }
    if (!stat) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func, 0x5e0);
        return 0xa0052006;
    }
    device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
    if (device[0x38] != 1)
        return 0xa0052017;
    memset(stat, 0, 12);
    result = MHAL_AUDIO_GetPcmOutCurrDataLen((u16)ao_dev_id, &stat[2]);
    if (result < 0) {
        if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: s32Ret:%d\n\033[0m", func, 0x5e9, result);
        return 0xa0052008;
    }
    stat[0] = *(u32 *)(device + 0x1fc);
    stat[1] = stat[0] - stat[2];
    return 0;
}

u32 MI_AO_IMPL_SetVolume(u32 device, s32 volume)
{
    const char *func = "MI_AO_IMPL_SetVolume";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    u8 *entry;
    s16 gain;

    if (device > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x604, device);
        return 0xa0052001;
    }
    entry = ((u8 *)((char *)mi_ao_bss + 0x210)) + device * 0x240;
    if (entry[0] != 1)
        return 0xa0052017;
    *(s32 *)(entry + 0x1e8) = volume;
    gain = (s16)volume;
    device = (u16)device;
    if (MHAL_AUDIO_SetGainOut(device, gain, 0) || MHAL_AUDIO_SetGainOut(device, gain, 1))
        return 0xa0052012;
    return 0;
}

u32 MI_AO_IMPL_GetVolume(u32 ao_dev_id, u32 *volume)
{
    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() ||
            MI_DEVICE_IsDebugFuncMatch("MI_AO_IMPL_GetVolume") ||
            MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c"))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", "MI_AO_IMPL_GetVolume", 0x628, ao_dev_id);
        return 0xa0052001;
    }
    if (volume) {
        u8 *device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
        if (*device == 1) {
            *volume = *(u32 *)(device + 0x1e8);
            return 0;
        }
        return 0xa0052017;
    }
    if (MI_DEVICE_GetDebugLevel() ||
        MI_DEVICE_IsDebugFuncMatch("MI_AO_IMPL_GetVolume") ||
        MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c"))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", "MI_AO_IMPL_GetVolume", 0x629);
    return 0xa0052006;
}

int MI_AO_IMPL_SetMute(u32 device, u8 mute)
{
    const char *const func = "MI_AO_IMPL_SetMute";
    const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";

    if (device < 4) {
        u8 *state = ((u8 *)((char *)mi_ao_bss + 0x210)) + device * 0x240;
        if (state[0] == 1) {
            state[0x1ec] = mute;
            return 0;
        }
        return 0xa0052017;
    }
    if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
        MI_DEVICE_IsDebugFileMatch(file))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x642, device);
    return 0xa0052001;
}

u32 MI_AO_IMPL_GetMute(u32 ao_dev_id, u8 *mute)
{
    const char *func = "MI_AO_IMPL_GetMute";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    u8 *device;

    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x664, ao_dev_id);
        return 0xa0052001;
    }
    if (!mute) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func, 0x665);
        return 0xa0052006;
    }
    device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
    if (*device != 1)
        return 0xa0052017;
    *mute = device[0x1ec];
    return 0;
}

u32 MI_AO_IMPL_ClrPubAttr(u32 ao_dev_id)
{
    u8 *device;
    const char *const func = "MI_AO_IMPL_ClrPubAttr";
    const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";

    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) ||
            MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x67c, ao_dev_id);
        return 0xa0052001;
    }
    device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
    if (*device)
        return 0xa0052012;
    device[1] = 0;
    memset(device + 8, 0, 0x2c);
    return 0;
}

u32 MI_AO_IMPL_SendFrame(u32 ao_dev_id, u32 channel, u32 *frame)
{
	const char *const func = "MI_AO_IMPL_SendFrame";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
	u8 *device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
	u8 *monitor, *dump;
	void *buffer;
	const void *samples;
	u32 bit_width, sample_bytes, channels, samples_per_frame;
	u32 size, start_threshold;
	u32 *queued_for_start;
	int written;
	u16 pcm_device = (u16)ao_dev_id;

	if (ao_dev_id > 3) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m",
				func, 0x698, ao_dev_id);
		return 0xa0052001;
	}
	if (channel) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m",
				func, 0x699, channel);
		return 0xa0052002;
	}
	buffer = READ_ONCE(*(void **)(device + 0x208));
	bit_width = READ_ONCE(*(u32 *)(device + 0xc));
	if (bit_width == 0) {
		sample_bytes = 2;
	} else if (bit_width == 1) {
		sample_bytes = 4;
	} else {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m",
				func, 0x695, *(u32 *)(device + 0xc));
		sample_bytes = 0;
	}

	channels = READ_ONCE(*(u32 *)(device + 0x24));
	samples_per_frame = READ_ONCE(*(u32 *)(device + 0x1c));
	if (!device[0] || !device[0x38])
		return 0xa0052017;
	if (!buffer) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: NULL Pointer\n\033[0m",
				func, 0x6a7);
		return 0xa0052006;
	}

	samples = (const void *)frame[2];
	size = frame[7];
	/* Vendor bug, fixed: a frame larger than the buffer overran it. */
	if (size > *(u32 *)(device + 0x1fc))
		return 0xa0052003;
	if ((unsigned long)samples < 0xc0000000UL) {
		/* Playback continues with the tail zeroed on a short copy. */
		unsigned long uncopied __maybe_unused =
			copy_from_user(buffer, (const void __user *)samples, size);
	} else {
		memcpy(buffer, samples, size);
	}

	queued_for_start = (u32 *)(device + 0x210);
	if (MHAL_AUDIO_IsPcmOutXrun(pcm_device) == 1) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;33m[MI WRN ]: %s[%d]: Device %d is empty !\n\033[0m",
				func, 0x6bd, (s32)ao_dev_id);
		*queued_for_start = 0;
		device[0x228] = 0;
	}

	if (device[0x1ec] == 1 && frame[7])
		memset(buffer, 0, frame[7]);
	written = MHAL_AUDIO_WriteDataOut(pcm_device, buffer, frame[7], 0);
	if (written < 0) {
		if (written == -2)
			return 0xa005200d;
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: s32WriteActualSize < 0, s32WriteActualSize: %d \n\033[0m",
				func, 0x701, written);
		/* The stock routine returns success for other write errors. */
		return 0;
	}

	start_threshold = sample_bytes * channels * samples_per_frame;
	*(u64 *)(device + 0x220) += written;
	if (*queued_for_start < start_threshold) {
		*queued_for_start += written;
		if (*queued_for_start >= start_threshold) {
			while (MHAL_AUDIO_StartPcmOut(pcm_device)) {
				if (MI_DEVICE_GetDebugLevel() ||
				    MI_DEVICE_IsDebugFuncMatch(func) ||
				    MI_DEVICE_IsDebugFileMatch(file))
					MI_SYS_LOG_IMPL_PrintLog(
						"\033[1;31m[MI ERR ]: %s[%d]: Try to start pcm out again!!!\n\033[0m",
						func, 0x6df);
				device[0x228] = 0;
			}
			device[0x228] = 1;
			if (MI_DEVICE_GetDebugLevel() > 1 ||
			    MI_DEVICE_IsDebugFuncMatch(func) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog(
					"\033[1;33m[MI WRN ]: %s[%d]: Start pcm out success!!!\n\033[0m",
					func, 0x6da);
		}
	}

	++*(u32 *)(device + 0x214);
	monitor = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x24;
	if (monitor[0x970] == 1)
		*(u32 *)(monitor + 0x968) = *(u32 *)(device + 0x220);

	dump = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x14;
	if (dump[0x90c] == 1) {
		struct file *dump_file = *(struct file **)(dump + 0x910);
		u32 *dump_count = (u32 *)(dump + 0x900);
		u32 *dump_size = (u32 *)(dump + 0x908);
		mm_segment_t old_fs;

		if (!dump_file) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n", file,
			       "_MI_AO_WriteFilePcm", 0x2a3, "NULL == pstWriteFile");
			BUG();
		}
		old_fs = get_fs();
		set_fs(KERNEL_DS);
		vfs_write(dump_file, (const char __user *)buffer, written,
			  &dump_file->f_pos);
		set_fs(old_fs);

		++*dump_count;
		*dump_size += written;
		printk("Count:%d, Size: %d, TotalSize:%d\n",
		       (s32)*dump_count, written, (s32)*dump_size);
		if (*dump_count >= *(u32 *)(dump + 0x904)) {
			dump[0x90c] = 0;
			*dump_count = 0;
			*dump_size = 0;
			filp_close(*(struct file **)(dump + 0x910), NULL);
		}
	}
	return 0;
}

u32 MI_AO_IMPL_SetVqeAttr(u32 ao_dev_id, int channel, const void *attr)
{
    const char *func = "MI_AO_IMPL_SetVqeAttr";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    u8 *device;

    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x70b, ao_dev_id);
        return 0xa0052001;
    }
    if (channel) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m", func, 0x70c, channel);
        return 0xa0052002;
    }
    if (!attr) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func, 0x70d);
        return 0xa0052006;
    }
    device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
    if (device[0x50])
        return 0xa0052009;
    if (device[0x38] != 1)
        return 0xa0052017;
    device[0x51] = 1;
    memcpy(device + 0x54, attr, 0x168);
    return 0;
}

u32 MI_AO_IMPL_EnableVqe(u32 ao_dev_id, int ao_channel)
{
    const char *func = "MI_AO_IMPL_EnableVqe";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    u8 *device;
    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x724, ao_dev_id);
        return 0xa0052001;
    }
    if (ao_channel != 0) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m", func, 0x725, ao_channel);
        return 0xa0052002;
    }
    device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
    if (device[0x51] != 1) return 0xa0052009;
    if (device[0x38] != 1) return 0xa0052017;
    if (device[0x50] != 1) device[0x50] = 1;
    return 0;
}

u32 MI_AO_IMPL_DisableVqe(u32 device, u32 channel)
{
	const char *const name = "MI_AO_IMPL_DisableVqe";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";

	if (device > 3) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m",
						 name, 0x73b, device);
		return 0xa0052001;
	}
	if (channel) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m",
						 name, 0x73c, channel);
		return 0xa0052002;
	}
	((u8 *)((char *)mi_ao_bss + 0x210))[device * 0x240 + 0x50] = 0;
	return 0;
}

u32 MI_AO_IMPL_SetAdecAttr(u32 device, u32 channel, u32 *attr)
{
    const char *name = "MI_AO_IMPL_SetAdecAttr";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    u8 *state;
    u32 *dest;
    int i;
    if (device > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", name, 0x74a, device);
        return 0xa0052001;
    }
    if (channel != 0) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m", name, 0x74b, channel);
        return 0xa0052002;
    }
    if (!attr) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", name, 0x74c);
        return 0xa0052006;
    }
    state = ((u8 *)((char *)mi_ao_bss + 0x210)) + device * 0x240;
    if (state[0x52])
        return 0xa0052009;
    if (state[0x38] != 1)
        return 0xa0052017;
    state[0x53] = 1;
    dest = (u32 *)(state + 0x1bc);
    for (i = 0; i < 4; i += 2) {
        dest[i] = attr[i];
        dest[i + 1] = attr[i + 1];
    }
    return 0;
}

u32 MI_AO_IMPL_EnableAdec(u32 ao_dev_id, int ao_chn)
{
    u8 *device;
    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() ||
            MI_DEVICE_IsDebugFuncMatch("MI_AO_IMPL_EnableAdec") ||
            MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c"))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", "MI_AO_IMPL_EnableAdec", 0x760, ao_dev_id);
        return 0xa0052001;
    }
    if (ao_chn != 0) {
        if (MI_DEVICE_GetDebugLevel() ||
            MI_DEVICE_IsDebugFuncMatch("MI_AO_IMPL_EnableAdec") ||
            MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c"))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m", "MI_AO_IMPL_EnableAdec", 0x761, ao_chn);
        return 0xa0052002;
    }
    device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
    if (device[0x53] != 1)
        return 0xa0052009;
    if (device[0x38] != 1)
        return 0xa0052017;
    if (device[0x52] != 1)
        device[0x52] = 1;
    return 0;
}

u32 MI_AO_IMPL_DisableAdec(u32 ao_dev_id, u32 channel)
{
    u8 *device;

    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() ||
            MI_DEVICE_IsDebugFuncMatch("MI_AO_IMPL_DisableAdec") ||
            MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c"))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", "MI_AO_IMPL_DisableAdec", 0x77b, ao_dev_id);
        return 0xa0052001;
    }
    if (!channel) {
        device = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240;
        if (device[0x52])
            device[0x52] = 0;
        return 0;
    }
    if (MI_DEVICE_GetDebugLevel() ||
        MI_DEVICE_IsDebugFuncMatch("MI_AO_IMPL_DisableAdec") ||
        MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c"))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m", "MI_AO_IMPL_DisableAdec", 0x77c, channel);
    return 0xa0052002;
}

u32 MI_AO_IMPL_GetAoStartPts(u32 ao_dev_id, u32 *pts)
{
    const char *const func = "MI_AO_IMPL_GetAoStartPts";
    const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";

    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x78c, ao_dev_id);
        return 0xa0052001;
    }
    if (pts)
        return 0;
    if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func, 0x78d);
    return 0xa0052006;
}

u32 MI_AO_IMPL_ReadAoData(u32 device, void *data, u32 arg3)
{
    const char *func = "MI_AO_IMPL_ReadAoData";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";

    if (device > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x796, device);
        return 0xa0052001;
    }
    if (data)
        return 0;
    if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func, 0x797);
    return 0xa0052006;
}

u32 MI_AO_IMPL_LseekAoData(u32 ao_dev_id)
{
	if (ao_dev_id < 4)
		return 0;
	if (MI_DEVICE_GetDebugLevel() ||
	    MI_DEVICE_IsDebugFuncMatch("MI_AO_IMPL_LseekAoData") ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", "MI_AO_IMPL_LseekAoData", 0x7a0, ao_dev_id);
	return 0xa0052001;
}

u32 MI_AO_IMPL_SetChnParam(u32 dev, u32 channel, u32 *param)
{
    const char *name = "MI_AO_IMPL_SetChnParam";
    const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    u8 *p = (u8 *)param;
    u8 *entry;
    if (dev > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", name, 0x7b5, dev);
        return 0xa0052001;
    }
    if (channel > 1) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m", name, 0x7b8, channel);
        return 0xa0052002;
    }
    if (!p) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", name, 0x7bb);
        return 0xa0052006;
    }
    if (*p == 1) {
        if (MHAL_AUDIO_SetGainOut((u16)dev, *(s16 *)(p + 2), (s8)channel)) {
            if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
                MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Failure to set rear gain!!!\n\033[0m", name, 0x7c2);
            return 0xa0052012;
        }
    } else if (*p == 0) {
        return 0;
    }
    entry = ((u8 *)((char *)mi_ao_bss + 0x210)) + (dev * 0x48 + channel + 0x45) * 8;
    entry[4] = *p;
    *(u16 *)(entry + 6) = *(u16 *)(p + 2);
    return 0;
}

u32 MI_AO_IMPL_GetChnParam(u32 ao_dev_id, u32 ao_chn, u32 *param)
{
    u8 *entry;
    const char *const name = "MI_AO_IMPL_GetChnParam";
    const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";

    if (ao_dev_id > 3) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", name, 0x7df, ao_dev_id);
        return 0xa0052001;
    }
    if (ao_chn > 1) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aochn is invalid! Aochn = %u.\n\033[0m", name, 0x7e2, ao_chn);
        return 0xa0052002;
    }
    if (!param) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", name, 0x7e5);
        return 0xa0052006;
    }
    entry = ((u8 *)((char *)mi_ao_bss + 0x210)) + ao_dev_id * 0x240 + ao_chn * 8;
    param[0] = *(u32 *)(entry + 0x22c);
    param[1] = *(u32 *)(entry + 0x230);
    return 0;
}

u32 MI_AO_IMPL_SetSrcGain(u32 device, int gain)
{
    const char *const func = "MI_AO_IMPL_SetSrcGain";
    const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ao/../../../impl/ao/mi_ao_impl.c";
    int result, channel;

    if (device >= 4) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AoDevId is invalid! AoDevId = %u.\n\033[0m", func, 0x7fc, device);
        return 0xa0052001;
    }
    if ((u32)gain + 60 > 90) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: s32VolumeDb is out of range!!!\n Ao [-60, 30].\n\033[0m", func, 0x800);
        return 0xa0052003;
    }
    if (((u8 *)((char *)mi_ao_bss + 0x210))[device * 0x240] != 1) {
        if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
            MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev%d has not been enabled.\n\033[0m", func, 0x806, device);
        return 0xa0052017;
    }
    channel = 0;
    result = MHAL_AUDIO_SetSrcGain((u16)device, (s16)gain, channel);
    if (!result) {
        channel = 1;
        result = MHAL_AUDIO_SetSrcGain((u16)device, (s16)gain, channel);
        if (!result)
            return 0;
    }
    if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev%d Chn%d failed to call MHAL_AUDIO_SetGainOut!!!, error number:%d.\n\033[0m", func, 0x810, device, channel, result);
    return 0xa0052012;
}

int init_module(void)
{
    u8 *device = (u8 *)&(*(u32 *)((char *)&mi_ao_data + 0xae0));
    u8 *state = &(*(u8 *)((char *)mi_ao_bss + 0x0));
    struct proc_dir_entry *dir;
    struct list_head *list = (struct list_head *)(device + 0xac);

    INIT_LIST_HEAD(list);
    dir = proc_mkdir("mi_ao", (struct proc_dir_entry *)MI_DEVICE_GetProcModuleDir());
    *(struct proc_dir_entry **)(device + 0xb4) = dir;
    *(struct proc_dir_entry **)(state + 0x200) = proc_create_data("debug_level", 0640, dir, &mi_device_number_ops, device + 0xa8);
    *(struct proc_dir_entry **)(state + 0x204) = proc_create_data("debug_file", 0640, *(struct proc_dir_entry **)(device + 0xb4), &mi_device_debug_file_ops, state);
    *(struct proc_dir_entry **)(state + 0x208) = proc_create_data("debug_func", 0640, *(struct proc_dir_entry **)(device + 0xb4), &mi_device_debug_func_ops, state + 0x100);
    *(struct proc_dir_entry **)(state + 0x20c) = proc_create_data("module_version_file", 0640, *(struct proc_dir_entry **)(device + 0xb4), &mi_device_version_ops, "Sigmastar Module version: project_commit.e95b2e40 sdk_commit.7b7bb9706 build_time.20200730093933");
    MI_COMMON_Print("module [%s] init\n", "ao");
    return MI_DEVICE_Register((struct mi_device *)list);
}

void cleanup_module(void)
{
    u8 *state = &(*(u8 *)((char *)mi_ao_bss + 0x0));
    u8 *device = (u8 *)&(*(u32 *)((char *)&mi_ao_data + 0xae0));

    proc_remove(*(struct proc_dir_entry **)(state + 0x200));
    proc_remove(*(struct proc_dir_entry **)(state + 0x204));
    proc_remove(*(struct proc_dir_entry **)(state + 0x208));
    proc_remove(*(struct proc_dir_entry **)(state + 0x20c));
    proc_remove(*(struct proc_dir_entry **)(device + 0xb4));
    MI_DEVICE_Unregister((void *)(device + 0xac));
}

module_param_string(debug_func, (char *)mi_ao_bss + 0x100, 256, 0644);
module_param_string(debug_file, (char *)mi_ao_bss + 0x0, 256, 0644);
module_param_named(debug_level, mi_ao_data.debug_level, uint, 0644);

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Sigmastar");
