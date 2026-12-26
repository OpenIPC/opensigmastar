// SPDX-License-Identifier: GPL-2.0
/*
 * mi_ai.ko for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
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
#include <linux/fs.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/ktime.h>
#include <linux/list.h>
#include <linux/math64.h>
#include <linux/mutex.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/time.h>
#include <linux/timekeeping.h>
#include <linux/timer.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

#include "mi_common.h"

struct mi_device;

#define AI_FRAME_LOG(level, name, line, format, ...)			\
	do {								\
		if (MI_DEVICE_GetDebugLevel() > (level) ||		\
		    MI_DEVICE_IsDebugFuncMatch(name) ||			\
		    MI_DEVICE_IsDebugFileMatch(file_name))		\
			MI_SYS_LOG_IMPL_PrintLog(format, name, line,	\
						##__VA_ARGS__);		\
	} while (0)
#define _MI_AI_CHECK_XRUN(device_id, file_name)					\
	do {									\
		const char *const xrun_name = "_MI_AI_CHECK_XRUN";		\
		u16 pcm_in = (device_id);					\
										\
		if (MHAL_AUDIO_IsPcmInXrun(pcm_in)) {				\
			int ret = MHAL_AUDIO_StartPcmIn(pcm_in);			\
										\
			if (ret && (MI_DEVICE_GetDebugLevel() >= 2 ||		\
				    MI_DEVICE_IsDebugFuncMatch(xrun_name) ||	\
				    MI_DEVICE_IsDebugFileMatch(file_name)))	\
				MI_SYS_LOG_IMPL_PrintLog(			\
					"\033[1;33m[MI WRN ]: %s[%d]: MHAL_AUDIO_StartPcmIn error=%d!!!\n\033[0m", \
					xrun_name, 0x9b, ret);			\
			if (MI_DEVICE_GetDebugLevel() >= 2 ||			\
			    MI_DEVICE_IsDebugFuncMatch(xrun_name) ||		\
			    MI_DEVICE_IsDebugFileMatch(file_name))		\
				MI_SYS_LOG_IMPL_PrintLog(			\
					"\033[1;33m[MI WRN ]: %s[%d]: XRUN!!!\n\033[0m",	\
					xrun_name, 0x9d);			\
		}								\
	} while (0)

extern int MHAL_AUDIO_ClosePcmIn(u16);
extern int MHAL_AUDIO_ConfigI2sIn(int ai_dev_id, u32 *config);
extern int MHAL_AUDIO_ConfigPcmIn(int ai_dev_id, u32 *config);
extern int MHAL_AUDIO_GetPcmInCurrDataLen(u16 device, u32 *length);
extern int MHAL_AUDIO_Init(int arg);
extern u8 MHAL_AUDIO_IsPcmInXrun(u16 device);
extern int MHAL_AUDIO_OpenPcmIn(int ai_dev_id);
extern int MHAL_AUDIO_ReadDataIn(u16 device, void *buffer, u32 size, u32 arg4);
extern int MHAL_AUDIO_SetAdcGain(int, int, int);
extern int MHAL_AUDIO_SetDmicGain(int, int, int);
extern int MHAL_AUDIO_SetGainIn(int, int, int);
extern int MHAL_AUDIO_StartPcmIn(u16 device);
extern int MHAL_AUDIO_StopPcmIn(u16);
extern int MI_COMMON_Print(const char *fmt, ...);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *dir);
extern int MI_SYS_ChnOutputPortPutBuf(u32 arg0);
extern void MI_SYS_LOG_IMPL_PrintLog(const char *format, ...);
extern int mi_sys_DisableChannel(void *hMiSys, u32 chn);
extern u32 mi_sys_DisableOutputPort(int *arg1, u32 arg2, u32 arg3, u32 arg4);
extern u32 mi_sys_EnableChannel(void *, u32);
extern u32 mi_sys_EnableOutputPort(u8 *, u32, int, u32);
extern int mi_sys_GetCurPts(u64 *pts);
extern void mi_sys_NotifyWakeupISREvent(int *device, u32 pass_id);
extern int mi_sys_PrivateDevChnHeapAlloc(u32 module, u32 dev, u32 chn, const char *name, u32 size, u64 *phyAddr, u8 flag);
extern u32 mi_sys_PrivateDevChnHeapFree(int, int, int, u32, u32, u32);
extern u32 mi_sys_RegistCommand(u32 arg0, u32 arg1, u32 arg2, int arg3);
extern void *mi_sys_RegisterDev(void *dev_info, void *arg1, void *proc_ops, struct proc_dir_entry *dir);
extern int mi_sys_UnRegisterDev(void *);
extern void mi_sys_UnVmap(const void *);
extern void *mi_sys_Vmap(u64 pa, u32 size, int cached);
extern int _MI_AI_IMPL_OnDumpDevAttr(int (*print)(void *, void *, const char *, ...), void *context, u32 dev, u8 *attr);

u32 MI_AI_ReleaseFrame(u32 device, u32 channel, u8 *frame, u8 *extra);
u32 MI_AI_GetMute(int device, int channel, u8 *mute);
u32 MI_AI_GetAedResult(int ai_dev_id, int ai_chn, u8 *result);
u32 _MI_AI_QueueInsert(u32 *queue, void *input, int size);
u32 _MI_AI_QueueDraw(u32 *queue, void *dest, int size);
int _MI_AI_DoAecAlgorithm(int ai_dev_id, u32 ai_chn, void *arg3, u32 *input_queue, u32 *output_queue);
int _MI_AI_DoVqe(int ai_dev_id, u32 ai_chn, u32 *input_queue, u32 *output_queue);
int _MI_AI_DoSrc(int ai_dev_id, int ai_chn, u32 *input_queue, u32 *output_queue);
int MI_AI_SaveFile(int ai_dev_id, int ai_chn, const u8 *info);
int MI_AI_SetPubAttr(int ai_dev_id, u32 *attr);
int MI_AI_GetPubAttr(u32 ai_dev_id, u32 *attr);
int MI_AI_Enable(int ai_dev_id);
int MI_AI_Disable(int ai_dev_id);
int MI_AI_SetChnParam(int ai_dev_id, u32 ai_chn, u32 *param);
int MI_AI_GetChnParam(int ai_dev_id, u32 ai_chn, u32 *param);
int MI_AI_SetVqeAttr(int ai_dev_id, u32 ai_chn, u32 arg3, u32 arg4, void *attr);
int MI_AI_SetAencAttr(int ai_dev_id, u32 ai_chn, u32 *attr);
u32 MI_AI_ClrPubAttr(u32 arg);
u32 MI_AI_Init(void);
u32 MI_AI_DeInit(void);
int MI_AI_SetAedAttr(int ai_dev_id, u32 ai_chn, u32 *attr);
u32 MI_AI_SetExtAecChn(int ai_dev_id, u32 ai_chn, u32 aec_snd_chn);
int MI_AI_SetMute(int ai_dev_id, int ai_chn, u8 mute);
int MI_AI_GetFrame(int ai_dev_id, u32 ai_chn, u32 *frame, u32 *aec_frame);
int MI_AI_GetVqeVolume(int ai_dev_id, int ai_chn, u32 *volume);
int MI_AI_GetVqeAttr(int ai_dev_id, int ai_chn, void *attr);
int MI_AI_GetAencAttr(int ai_dev_id, int ai_chn, u32 *attr);
u32 MI_AI_GetAedAttr(int ai_dev_id, int ai_chn, u32 *attr);
int MI_AI_SetVqeVolume(int ai_dev_id, int ai_chn, int volume_db);
u32 _MI_AI_QueueInit(u32 *queue, int size);
u32 _MI_AI_QueueDeinit(u32 *queue);
noinline int MI_AI_EnableChn(int ai_dev_id, u32 ai_chn);
int MI_AI_EnableReSmp(int ai_dev_id, u32 ai_chn, int output_rate);
int MI_AI_DisableChn(int ai_dev_id, int ai_chn);
int MI_AI_DisableReSmp(int ai_dev_id, u32 ai_chn);
int MI_AI_EnableAed(int ai_dev_id, u32 ai_chn);
int MI_AI_DisableAed(int ai_dev_id, u32 ai_chn);
int MI_AI_EnableVqe(int ai_dev_id, u32 ai_chn);
int MI_AI_DisableVqe(int ai_dev_id, u32 ai_chn);
int MI_AI_DisableAenc(int ai_dev_id, u32 ai_chn);
int MI_AI_EnableAenc(int ai_dev_id, u32 ai_chn);
int _MI_AI_G726Init(void *arg, int param);
u32 MI_AI_IOCLT_MuteChn(u32 context, u32 *args);
int MI_AI_IOCLT_SetExtAecChn(void *context, u32 *args);
int MI_AI_IOCTL_Deinit(void);
int MI_AI_IOCTL_Init(void);
u32 MI_AI_IOCTL_DisableAed(u32 arg1, u32 *arg2);
u32 MI_AI_IOCTL_EnableAed(u32 context, u32 *args);
u32 MI_AI_IOCTL_SetAedAttr(u32 context, u32 *args);
u32 MI_AI_IOCLT_SetVqeVolume(u32 arg1, u32 *arg2);
u32 MI_AI_IOCTL_DisableAenc(u32 context, u32 *args);
u32 MI_AI_IOCTL_EnableAenc(u32 context, u32 *args);
u32 MI_AI_IOCTL_SetAencAttr(u32 arg1, u32 *arg2);
u32 MI_AI_IOCTL_ClrPubAttr(u32 context, const u32 *args);
u32 MI_AI_IOCTL_DisableVqe(u32 arg1, u32 *arg2);
u32 MI_AI_IOCTL_EnableVqe(u32 context, const u32 *args);
u32 MI_AI_IOCTL_SetVqeAttr(u32 context, u32 *args);
u32 MI_AI_IOCTL_DisableReSmp(u32 arg1, u32 *arg2);
u32 MI_AI_IOCTL_EnableReSmp(u32 context, u32 *args);
u32 MI_AI_IOCTL_GetChnParam(u32 arg1, u32 *arg2);
int MI_AI_IOCTL_SetChnParam(u32 arg1, u32 *arg2);
u32 MI_AI_IOCTL_DisableChn(u32 arg1, const u32 *arg2);
u32 MI_AI_IOCTL_EnableChn(u32 context, u32 *args);
int MI_AI_IOCTL_Disable(u32 context, u32 *args);
u32 MI_AI_IOCTL_Enable(u32 context, const u32 *args);
u32 MI_AI_IOCTL_GetPubAttr(u32 context, u32 *args);
u32 MI_AI_IOCTL_SetPubAttr(u32 context, u32 *args);
int mi_ai_process_exit(const u32 *client);
int mi_ai_process_init(const u32 *client);
u32 MI_DEVICE_WrapperFunction(u32 command);
u32 MI_DEVICE_GetDebugLevel(void);
int MI_DEVICE_IsDebugFileMatch(const char *file_name);
int MI_DEVICE_IsDebugFuncMatch(const char *func_name);
struct mi_device *MI_DEVICE_Instance(void);
struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
int _MI_AI_IMPL_OnDumpInputPortAttr(void);
int _MI_AI_IMPL_OnDumpOutputPortAttr(void);
u32 _MI_AI_DequeueOutputTask(void);
u32 _MI_AI_CheckOutputTaskStatus(void);
s32 _MI_AI_BarrierAsyncOutputTask(void);
u32 _MI_AI_IMPL_DisableChn(u32 ai_dev_id, u32 ai_chn);
int _MI_AI_IMPL_Disable(u32 dev_id);
void mi_ai_timer_func(unsigned long data);
u32 _MI_AI_CreateDevice(u32 ai_dev_id);
int _MI_AI_ProcDumpPcm(int (*print)(void *, void *, const char *, ...), void *context, u32 arg3, unsigned int argc, char **argv, u8 *device);
int _MI_AI_IMPL_OnDumpChannelAttr(int (*print)(void *, void *, const char *, ...), void *context, u32 dev, u8 *attr);
int _MI_AI_IMPL_OnDumpDevAttr(int (*print)(void *, void *, const char *, ...), void *context, u32 dev, u8 *attr);
int _MI_AI_OnPollingAsyncOutputTaskConfig(u32 arg1, u32 *task, u32 arg3, u8 *device);
int _MI_AI_IMPL_OnHelp(int (*print)(void *, void *, const char *, ...), void *context);
int _MI_AI_DumpPcm(void *context, int channel, const char *buffer, size_t size);
int _MI_AI_EnqueueAsyncOutputTask(u32 arg1, u32 *task, u8 *device);
int _MI_AI_Init(void);
int _MI_AI_DeInit(void);
u32 MI_AI_IMPL_SetPubAttr(u32 ai_dev_id, u32 *attr);
u32 MI_AI_IMPL_GetPubAttr(u32 ai_dev_id, u32 *attr);
u32 MI_AI_IMPL_Enable(u32 ai_dev_id);
int MI_AI_IMPL_Disable(u32 ai_dev_id);
u32 MI_AI_IMPL_EnableChn(u32 ai_dev_id, u32 ai_chn);
u32 MI_AI_IMPL_DisableChn(u32 ai_dev_id, u32 ai_chn);
int MI_AI_IMPL_SetChnParam(u32 dev, u32 chn, u32 *param);
u32 MI_AI_IMPL_GetChnParam(u32 ai_dev_id, u32 ai_chn, u32 *param);
u32 MI_AI_IMPL_EnableReSmp(u32 ai_dev_id, u32 ai_chn, int sample_rate);
u32 MI_AI_IMPL_DisableReSmp(u32 device, u32 channel);
u32 MI_AI_IMPL_SetVqeAttr(u32 ai_dev_id, u32 ai_chn, u32 arg3, u32 arg4, void *attr);
u32 MI_AI_IMPL_EnableVqe(u32 ai_dev_id, u32 ai_chn);
u32 MI_AI_IMPL_DisableVqe(u32 ai_dev_id, u32 ai_chn);
u32 MI_AI_IMPL_ClrPubAttr(u32 ai_dev_id);
u32 MI_AI_IMPL_SetAencAttr(u32 ai_dev_id, u32 ai_chn, u32 *attr);
u32 MI_AI_IMPL_EnableAenc(u32 ai_dev_id, u32 ai_chn);
u32 MI_AI_IMPL_DisableAenc(u32 ai_dev_id, u32 ai_chn);
u32 MI_AI_IMPL_SetVqeVolume(u32 device, s8 channel, s16 gain);
u32 MI_AI_IMPL_SetAedAttr(u32 ai_dev_id, u32 ai_chn, u32 *attr);
u32 MI_AI_IMPL_EnableAed(u32 ai_dev_id, u32 ai_chn, u32 arg3, u32 arg4);
u32 MI_AI_IMPL_DisableAed(u32 ai_dev_id, u32 ai_chn, u32 arg3, u32 arg4);
int MI_AI_IMPL_SetExtAecChn(int ai_dev_id, int channel, int ext_channel);
u32 MI_AI_IMPL_MuteChn(int arg1, int arg2, u8 mute);
int init_module(void);
void cleanup_module(void);

static u8 mi_ai_bss[0x1800] __aligned(8);

/*
 * The initialised objects, one block so that it keeps the stock .data layout.
 * Members named after their offset had no symbol. The records in .bss have not
 * been typed; the functions reach them at their stock offsets.
 */
static struct {
	unsigned long words_0[2328];                      /* 0x000 */
	struct mutex lock;                                /* 0x2460 */
	mi_ioctl_fn ioctls[25];                           /* 0x2484 */
	unsigned int debug_level;                         /* 0x24e8 */
	struct mi_device dev;                             /* 0x24ec */
} mi_ai_data = {
	.words_0 = {
		[583] = 0x1,
		[1165] = 0x2,
		[1747] = 0x3,
	},
	.lock = __MUTEX_INITIALIZER(mi_ai_data.lock),
	.ioctls = {
		(mi_ioctl_fn)MI_AI_IOCTL_SetPubAttr,
		(mi_ioctl_fn)MI_AI_IOCTL_GetPubAttr,
		(mi_ioctl_fn)MI_AI_IOCTL_Enable,
		(mi_ioctl_fn)MI_AI_IOCTL_Disable,
		(mi_ioctl_fn)MI_AI_IOCTL_EnableChn,
		(mi_ioctl_fn)MI_AI_IOCTL_DisableChn,
		(mi_ioctl_fn)MI_AI_IOCTL_SetChnParam,
		(mi_ioctl_fn)MI_AI_IOCTL_GetChnParam,
		(mi_ioctl_fn)MI_AI_IOCTL_EnableReSmp,
		(mi_ioctl_fn)MI_AI_IOCTL_DisableReSmp,
		(mi_ioctl_fn)MI_AI_IOCTL_SetVqeAttr,
		(mi_ioctl_fn)MI_AI_IOCTL_EnableVqe,
		(mi_ioctl_fn)MI_AI_IOCTL_DisableVqe,
		(mi_ioctl_fn)MI_AI_IOCTL_ClrPubAttr,
		(mi_ioctl_fn)MI_AI_IOCTL_SetAencAttr,
		(mi_ioctl_fn)MI_AI_IOCTL_EnableAenc,
		(mi_ioctl_fn)MI_AI_IOCTL_DisableAenc,
		(mi_ioctl_fn)MI_AI_IOCLT_SetVqeVolume,
		(mi_ioctl_fn)MI_AI_IOCTL_SetAedAttr,
		(mi_ioctl_fn)MI_AI_IOCTL_EnableAed,
		(mi_ioctl_fn)MI_AI_IOCTL_DisableAed,
		(mi_ioctl_fn)MI_AI_IOCTL_Init,
		(mi_ioctl_fn)MI_AI_IOCTL_Deinit,
		(mi_ioctl_fn)MI_AI_IOCLT_SetExtAecChn,
		(mi_ioctl_fn)MI_AI_IOCLT_MuteChn,
	},
	.debug_level = 2,
	.dev = {
		.name = "ai",
		.ioctls = mi_ai_data.ioctls,
		.nr_ioctls = 25,
		.open = (void (*)(void *))mi_ai_process_init,
		.release = (void (*)(void *))mi_ai_process_exit,
	},
};

_Static_assert(offsetof(typeof(mi_ai_data), words_0) == 0x0, "words_0");
_Static_assert(offsetof(typeof(mi_ai_data), lock) == 0x2460, "lock");
_Static_assert(offsetof(typeof(mi_ai_data), ioctls) == 0x2484, "ioctls");
_Static_assert(offsetof(typeof(mi_ai_data), debug_level) == 0x24e8, "debug_level");
_Static_assert(offsetof(typeof(mi_ai_data), dev) == 0x24ec, "dev");
_Static_assert(sizeof(mi_ai_data) == 0x2514, "data");

u32 MI_AI_ReleaseFrame(u32 device, u32 channel, u8 *frame, u8 *extra)
{
	u8 *state = ((u8 *)((char *)&mi_ai_data + 0x0)) + device * 0x918;

	if (state[0] != 1 || state[0x38 + channel * 0x410] != 1)
		return 0xa0042017;
	*(u32 *)(frame + 8) = 0;
	*(u32 *)(frame + 0xc) = 0;
	*(u32 *)(frame + 0x1c) = 0;
	if (extra && extra[0x28] == 1) {
		*(u32 *)(extra + 8) = 0;
		*(u32 *)(extra + 0xc) = 0;
		*(u32 *)(extra + 0x1c) = 0;
	}
	return 0;
}

EXPORT_SYMBOL(MI_AI_ReleaseFrame);

u32 MI_AI_GetMute(int device, int channel, u8 *mute)
{
	u32 offset = (u32)device * 0x918 + (u32)channel * 0x410;

	*mute = ((u8 *)((char *)&mi_ai_data + 0x0))[offset + 0x444];
	return 0;
}

EXPORT_SYMBOL(MI_AI_GetMute);

u32 MI_AI_GetAedResult(int ai_dev_id, int ai_chn, u8 *result)
{
	const char *const func_name = "MI_AI_GetAedResult";
	const char *const file_name =
		"/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
	const u8 *channel;

	if (!result) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m",
				func_name, 0x15f3);
		return 0xa0042006;
	}

	channel = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918 + ai_chn * 0x410;
	if (!channel[0x358]) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: Dev%d Chn%d Aed attr is not set!!!\n\033[0m",
				func_name, 0x15fa, ai_dev_id, ai_chn);
		return 0xa0042007;
	}

	if (!channel[0x359]) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: Dev%d Chn%d Aed is not enabled!!!\n\033[0m",
				func_name, 0x1601, ai_dev_id, ai_chn);
		return 0xa0042017;
	}

	result[0] = channel[0x370];
	result[1] = channel[0x371];
	return 0;
}

EXPORT_SYMBOL(MI_AI_GetAedResult);

u32 _MI_AI_QueueInsert(u32 *queue, void *input, int size)
{
	const char *const func_name = "_MI_AI_QueueInsert";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
	const u8 *src = input;
	u8 *dest;
	int line = 0;
	int capacity;
	int write_pos;
	size_t copy_size;
	u32 next_write_pos;

	if (!queue)
		line = 0x4b6;
	else if (!queue[4])
		line = 0x4b7;
	else if (!input)
		line = 0x4b8;

	if (line) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m",
						 func_name, line);
		return 0xa0042006;
	}

	if (size < 0)
		size = 0;
	capacity = (s32)queue[2];
	if ((s32)(queue[3] + size) > capacity) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Queue does not have enough space\n\033[0m",
						 func_name, 0x4c2);
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Input Size:%d, Max Size:%d,Remain Size:%d\n\033[0m",
						 func_name, 0x4c3, size, (s32)queue[2],
						 (s32)(queue[2] - queue[3]));
		return 0xa004200d;
	}

	write_pos = (s32)queue[0];
	dest = (u8 *)queue[4] + write_pos;
	copy_size = size;
	if ((s32)((u32)write_pos + size) > capacity) {
		size_t first_size = (u32)capacity - (u32)write_pos;

		memcpy(dest, src, first_size);
		dest = (u8 *)queue[4];
		src += first_size;
		copy_size -= first_size;
	}
	memcpy(dest, src, copy_size);
	next_write_pos = (s32)(queue[0] + size) % (s32)queue[2];
	queue[3] += size;
	queue[0] = next_write_pos;
	return 0;
}

u32 _MI_AI_QueueDraw(u32 *queue, void *dest, int size)
{
	const char *const func_name = "_MI_AI_QueueDraw";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
	u32 count;
	u32 read_offset;
	u32 capacity;
	const u8 *src;
	size_t copy_size;
	int next_offset;

	if (!queue || !dest) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m",
						 func_name, queue ? 0x4dd : 0x4dc);
		return 0xa0042006;
	}

	count = size < 0 ? 0 : size;
	if ((int)(queue[3] - count) < 0) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Queue does not have enough data\n\033[0m",
						 func_name, 0x4e7);
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Input Size:%d, Remain data Size:%d\n\033[0m",
						 func_name, 0x4e8, (int)count,
						 (int)queue[3]);
		return 0xa004200e;
	}

	read_offset = queue[1];
	capacity = queue[2];
	src = (const u8 *)queue[4] + read_offset;
	copy_size = count;
	if ((int)(read_offset + count) > (int)capacity) {
		size_t tail_size = capacity - read_offset;

		memcpy(dest, src, tail_size);
		dest = (u8 *)dest + tail_size;
		src = (const u8 *)queue[4];
		copy_size = count - tail_size;
	}
	memcpy(dest, src, copy_size);

	next_offset = (int)(queue[1] + count) % (int)queue[2];
	queue[3] -= count;
	queue[1] = next_offset;
	return 0;
}

int _MI_AI_DoAecAlgorithm(int ai_dev_id, u32 ai_chn, void *arg3,
			  u32 *input_queue, u32 *output_queue)
{
	const char *const func_name = "_MI_AI_DoAecAlgorithm";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
	u8 *device = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;
	u32 block_size, count, mode;
	u8 *channel;
	void *input_buf, *ref_buf;

	switch (*(u32 *)(device + 0xc)) {
	case 0:
		block_size = 2 * 128;
		break;
	case 1:
		block_size = 4 * 128;
		break;
	default:
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m",
						func_name, 0x790, *(u32 *)(device + 0xc));
		block_size = 0;
		break;
	}
	count = input_queue[3];
	if (count < block_size)
		return 0;
	if ((s32)count >= 0x6400)
		count = 0x6400;
	/* Stock passes a zero divisor to the ARM division helper for invalid widths. */
	OPTIMIZER_HIDE_VAR(block_size);
	count -= count % block_size;

	mode = *(u32 *)(device + 0x14);
	if (mode == 2) {
		u32 num_channels = *(u32 *)(device + 0x24);

		for (ai_chn = 0; ai_chn != num_channels; ai_chn++) {
			if (input_queue == (u32 *)(device + ai_chn * 0x410 + 0x388))
				break;
		}
		if (ai_chn == num_channels) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
			    MI_DEVICE_IsDebugFileMatch(file_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Can't find Aec Channel.\n\033[0m",
							func_name, 0x7b2);
			return 0xa0042003;
		}
	} else if (mode > 2) {
		ai_chn = 0;
	}
	channel = device + ai_chn * 0x410;
	input_buf = *(void **)(channel + 0x404);
	ref_buf = *(void **)(channel + 0x408);
	if (!input_buf || !ref_buf) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m",
						func_name, input_buf ? 0x7ba : 0x7b9);
		return 0xa0042006;
	}

	memset(ref_buf, 0, 0x6400);
	if (_MI_AI_QueueDraw((u32 *)(channel + 0x39c), ref_buf, count)) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AEC Ref Queue does not have enough data!!!!\n\033[0m",
						func_name, 0x7c1);
		return 0;
	}
	memset(input_buf, 0, 0x6400);
	if (_MI_AI_QueueDraw(input_queue, input_buf, count)) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AEC Queue does not have enough data!!!!\n\033[0m",
						func_name, 0x7cb);
		return 0;
	}
	_MI_AI_QueueInsert(output_queue, input_buf, count);
	return 0;
}

int _MI_AI_DoVqe(int ai_dev_id, u32 ai_chn, u32 *input_queue, u32 *output_queue)
{
	const char *const func_name = "_MI_AI_DoVqe";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
	u8 *device = ((u8 *)((char *)&mi_ai_data + 0x0)) + (u32)ai_dev_id * 0x918;
	u32 mode = *(u32 *)(device + 0x14);
	u32 bit_width;
	int block_bytes;
	int ret = 0;
	void *buffer;

	if (mode == 2) {
		u32 channel_count = *(u32 *)(device + 0x24);
		u8 *channel_queue = device + 0x3b0;

		for (ai_chn = 0; ai_chn != channel_count; ai_chn++) {
			if ((u8 *)input_queue == channel_queue)
				break;
			channel_queue += 0x410;
		}
		if (ai_chn == channel_count) {
			if (MI_DEVICE_GetDebugLevel() > 1 ||
			    MI_DEVICE_IsDebugFuncMatch(func_name) ||
			    MI_DEVICE_IsDebugFileMatch(file_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Can't find Vqe Channel.\n\033[0m",
							 func_name, 0x8c5);
			return 0xa0042003;
		}
	} else if (mode > 1) {
		ai_chn = 0;
	}

	bit_width = *(u32 *)(device + 0xc);
	if (bit_width == 0) {
		block_bytes = 0x100;
	} else if (bit_width == 1) {
		block_bytes = 0x200;
	} else {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m",
						 func_name, 0x8cf, *(u32 *)(device + 0xc));
		/* A zero-byte draw can leave the stock loop without progress. */
		block_bytes = 0;
	}

	if ((s32)input_queue[3] < block_bytes)
		return 0;
	buffer = *(void **)(device + ai_chn * 0x410 + 0x404);
	if (!buffer) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m",
						 func_name, 0x8d8);
		return 0xa0042006;
	}

	while ((s32)input_queue[3] >= block_bytes) {
		memset(buffer, 0, 0x6400);
		ret = _MI_AI_QueueDraw(input_queue, buffer, block_bytes);
		if (ret)
			return ret;
		ret = _MI_AI_QueueInsert(output_queue, buffer, block_bytes);
	}
	return ret;
}

int _MI_AI_DoSrc(int ai_dev_id, int ai_chn, u32 *input_queue, u32 *output_queue)
{
	const char *const func_name = "_MI_AI_DoSrc";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
	u8 *device = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;
	u32 mode = *(u32 *)(device + 0x14);
	u8 *channel;
	void *input, *output;
	u32 bit_width, samples;
	int sample_bytes, block_bytes, ret;

	if (mode == 2) {
		int channel_count = *(int *)(device + 0x24);

		for (ai_chn = 0; ai_chn != channel_count; ai_chn++) {
			if ((u8 *)input_queue == device + ai_chn * 0x410 + 0x374)
				break;
		}
		if (ai_chn == channel_count) {
			if (MI_DEVICE_GetDebugLevel() > 1 ||
			    MI_DEVICE_IsDebugFuncMatch(func_name) ||
			    MI_DEVICE_IsDebugFileMatch(file_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Can't find Src Channel.\n\033[0m",
							 func_name, 0x718);
			return 0xa0042003;
		}
	} else if (mode > 1) {
		ai_chn = 0;
	}

	channel = device + ai_chn * 0x410;
	input = *(void **)(channel + 0x404);
	output = *(void **)(channel + 0x408);
	if (!input || !output) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m",
						 func_name, input ? 0x725 : 0x724);
		return 0xa0042006;
	}

	bit_width = *(u32 *)(device + 0xc);
	if (bit_width == 0) {
		sample_bytes = 2;
	} else if (bit_width == 1) {
		sample_bytes = 4;
	} else {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m",
						 func_name, 0x727, *(u32 *)(device + 0xc));
		/* A zero-byte draw can leave the stock loop without progress. */
		sample_bytes = 0;
	}

	samples = *(u32 *)(device + 0x1c);
	if (samples >= 0x400)
		block_bytes = sample_bytes * 0x400;
	else if (samples >= 0x200)
		block_bytes = sample_bytes * 0x200;
	else
		block_bytes = sample_bytes * 0x100;

	while ((int)input_queue[3] >= block_bytes) {
		memset(input, 0, 0x6400);
		memset(output, 0, 0x6400);
		ret = _MI_AI_QueueDraw(input_queue, input, block_bytes);
		if (ret)
			return ret;
		/* The successful draw's zero result is also the insertion size. */
		ret = _MI_AI_QueueInsert(output_queue, output, 0);
		if (ret)
			return ret;
	}
	return 0;
}

int MI_AI_SaveFile(int ai_dev_id, int ai_chn, const u8 *info)
{
 const char *func_name = "MI_AI_SaveFile";
 const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
 u8 *channel;
 if (!info) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func_name, 0x142d);
  return 0xa0042006;
 }
 channel = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918 + ai_chn * 0x410;
 if (channel[0x4c] != 1)
  return 0xa0042009;
 if (channel[0x1fc] == (info[0] != 0)) {
  if (MI_DEVICE_GetDebugLevel() >= 2 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: save file info function already %s.\n\033[0m", func_name, 0x143b, channel[0x1fc] ? "enable" : "disable");
 } else {
  memcpy(channel + 0x1fc, info, 0x108);
  channel[0x1fc] = info[0] != 0;
 }
 return 0;
}

EXPORT_SYMBOL(MI_AI_SaveFile);

int MI_AI_SetPubAttr(int ai_dev_id, u32 *attr)
{
 const char *const name = "MI_AI_SetPubAttr";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
 const char *error; int line, ret; u32 rate, args[12], context[4], i; u8 *dev;
 int (*wrapper)(void *, void *);
 if (!attr) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", name, 0xa5c);
  return (int)0xa0042006;
 }
 rate = attr[0];
 if (rate != 8000 && rate != 16000 && rate != 32000 && rate != 48000) { error = "\033[1;31m[MI ERR ]: %s[%d]: Invalid sample rate!!!\n\033[0m"; line = 0xa67; }
 else if (attr[1]) { error = "\033[1;31m[MI ERR ]: %s[%d]: Invalid bit width!!!\n\033[0m"; line = 0xa6e; }
 else if (attr[3] >= 3) { error = "\033[1;31m[MI ERR ]: %s[%d]: Invalid sound mode!!!\n\033[0m"; line = 0xa77; }
 else if (!attr[5] || attr[5] > rate) { error = "\033[1;31m[MI ERR ]: %s[%d]: Invalid PtNum!!!\n\033[0m"; line = 0xa7e; }
 else if (attr[2] >= 3) { error = "\033[1;31m[MI ERR ]: %s[%d]: Invalid I2S Mode!!!\n\033[0m"; line = 0xa88; }
 else {
  memset(args, 0, sizeof(args));
  args[0] = ai_dev_id;
  for (i = 0; i < 11; i++) args[i + 1] = attr[i];
  memset(context, 0, sizeof(context));
  wrapper = (void *)MI_DEVICE_WrapperFunction(0x40306900);
  ret = wrapper(context, args);
  if (context[2]) mutex_unlock((struct mutex *)context[2]);
  if (ret) return ret;
  dev = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;
  dev[1] = 1;
  for (i = 0; i < 11; i++) ((u32 *)(dev + 8))[i] = attr[i];
  return 0;
 }
 if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog(error, name, line);
 return (int)0xa0042003;
}

EXPORT_SYMBOL(MI_AI_SetPubAttr);

int MI_AI_GetPubAttr(u32 ai_dev_id, u32 *attr)
{
	u32 context[4];
	u32 args[12];
	int (*wrapper)(void *, u32 *);
	int ret, i;

	memset(args, 0, sizeof(args));
	args[0] = ai_dev_id;
	memset(context, 0, sizeof(context));
	wrapper = (void *)MI_DEVICE_WrapperFunction(0xc0306901);
	ret = wrapper(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!ret)
		for (i = 0; i < 11; i++)
			attr[i] = args[i + 1];
	return ret;
}

EXPORT_SYMBOL(MI_AI_GetPubAttr);

int MI_AI_Enable(int ai_dev_id)
{
	u32 context[4];
	int i, ret;
	int (*wrapper)(void *, int *);
	const char *name = "MI_AI_USR_CHECK_DEV_ENABLE";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";

	for (i = 0; i < 4; i++) {
		if (((u8 *)((char *)&mi_ai_data + 0x0))[i * 0x918] && ((u8 *)((char *)&mi_ai_data + 0x0))[i * 0x918 + 1]) {
			if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: AiDevId[%d] is enable!!!\033[0m", name, 0x342, i);
			return (int)0xa0042012;
		}
	}
	memset(context, 0, sizeof(context));
	wrapper = (void *)MI_DEVICE_WrapperFunction(0x40046902);
	ret = wrapper(context, &ai_dev_id);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!ret)
		((u8 *)((char *)&mi_ai_data + 0x0))[ai_dev_id * 0x918] = 1;
	return ret;
}

EXPORT_SYMBOL(MI_AI_Enable);

int MI_AI_Disable(int ai_dev_id)
{
	u32 context[4];
	int (*wrapper)(void *, int *);
	int ret;

	memset(context, 0, sizeof(context));
	wrapper = (void *)MI_DEVICE_WrapperFunction(0x40046903);
	ret = wrapper(context, &ai_dev_id);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!ret) {
		u8 *device = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;

		device[0] = 0;
		if (*(u32 *)(device + 0x24)) {
			device[0x444] = 0;
			if (*(u32 *)(device + 0x24) > 1)
				device[0x854] = 0;
		}
	}
	return ret;
}

EXPORT_SYMBOL(MI_AI_Disable);

int MI_AI_SetChnParam(int ai_dev_id, u32 ai_chn, u32 *param)
{
 const char *func = "MI_AI_SetChnParam";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
 const char *error = NULL;
 unsigned int line = 0;
 u8 *bytes = (u8 *)param;
 u32 args[5], context[4];
 int result;
 int (*wrapper)(void *, u32 *);
 if (!param) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func, 0x1057);
  return 0xa0042006;
 }
 if (((u8 *)((char *)&mi_ai_data + 0x0))[ai_dev_id * 0x918] != 1) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Device is not enabled!!!\n\033[0m", func, 0x105e);
  return 0xa0042017;
 }
 if (bytes[0] == 1) {
  if ((u16)(*(u16 *)(bytes + 4) + 60) > 90) {
   error = "\033[1;31m[MI ERR ]: %s[%d]: Rear Gain only supports -60 ~ 30 dB!!!\n\033[0m"; line = 0x1068;
  } else if (ai_dev_id == 0 && *(u16 *)(bytes + 2) > 21) {
   error = "\033[1;31m[MI ERR ]: %s[%d]: Amic Front Gain only supports 0~21!!!\n\033[0m"; line = 0x1072;
  } else if (ai_dev_id == 1 && (u16)(*(u16 *)(bytes + 2) + 60) > 90) {
   error = "\033[1;31m[MI ERR ]: %s[%d]: Dmic Front Gain only supports -60~30dB!!!\n\033[0m"; line = 0x107c;
  } else if (ai_dev_id == 3 && *(u16 *)(bytes + 2) > 7) {
   error = "\033[1;31m[MI ERR ]: %s[%d]: Linein Front Gain only supports 0~7!!!\n\033[0m"; line = 0x1086;
  } else if (ai_dev_id == 2) {
   error = "\033[1;31m[MI ERR ]: %s[%d]: Device I2S Rx does not support gain setting!!!\n\033[0m"; line = 0x108d;
  }
 } else if (!bytes[0]) {
  error = "\033[1;31m[MI ERR ]: %s[%d]: No parameters need to be set!!!\n\033[0m"; line = 0x1095;
 }
 if (error) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog(error, func, line);
  return 0xa0042003;
 }
 memset(args, 0, sizeof(args));
 args[0] = ai_dev_id; args[1] = ai_chn;
 args[2] = param[0]; args[3] = param[1]; args[4] = param[2];
 memset(context, 0, sizeof(context));
 wrapper = (void *)MI_DEVICE_WrapperFunction(0x40146906);
 result = wrapper(context, args);
 if (context[2]) mutex_unlock((struct mutex *)context[2]);
 return result;
}

EXPORT_SYMBOL(MI_AI_SetChnParam);

int MI_AI_GetChnParam(int ai_dev_id, u32 ai_chn, u32 *param)
{
 const char *const func_name = "MI_AI_GetChnParam";
 const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
 u32 context[4], args[5];
 u32 command = 0xc0146907;
 int (*wrapper)(void *, u32 *);
 int ret;
 if (!param) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func_name, 0x10b1);
  return (int)0xa0042006;
 }
 if (((u8 *)((char *)&mi_ai_data + 0x0))[ai_dev_id * 0x918] != 1) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Device is not enabled!!!\n\033[0m", func_name, 0x10b8);
  return (int)0xa0042017;
 }
 memset(args, 0, sizeof(args));
 args[0] = ai_dev_id;
 args[1] = ai_chn;
 memset(context, 0, sizeof(context));
 wrapper = (void *)MI_DEVICE_WrapperFunction(command);
 ret = wrapper(context, args);
 if (context[2])
  mutex_unlock((struct mutex *)context[2]);
 if (!ret) {
  param[0] = args[2];
  param[1] = args[3];
  param[2] = args[4];
 }
 return ret;
}

EXPORT_SYMBOL(MI_AI_GetChnParam);

int MI_AI_SetVqeAttr(int ai_dev_id, u32 ai_chn, u32 arg3, u32 arg4, void *attr)
{
 const char *const name = "MI_AI_SetVqeAttr";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
 u32 context[4], args[110], start, end, mode, i;
 u8 *dev = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;
 u8 *state = dev + ai_chn * 0x410;
 int (*wrapper)(void *, void *);
 int ret;
 if (!attr) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", name, 0x1198);
  return (int)0xa0042006;
 }
 if (state[0x4c]) return (int)0xa0042009;
 if (state[0x38] != 1) return (int)0xa0042017;
 memset(args, 0, sizeof(args));
 args[0] = ai_dev_id; args[1] = ai_chn; args[2] = arg3; args[3] = arg4;
 memcpy(args + 4, attr, 0x1a8);
 memset(context, 0, sizeof(context));
 wrapper = (void *)MI_DEVICE_WrapperFunction(0x41b8690a);
 ret = wrapper(context, args);
 if (context[2]) mutex_unlock((struct mutex *)context[2]);
 if (!ret) {
  state[0x4d] = 1;
  mode = *(u32 *)(dev + 0x14);
  if (mode < 2) { start = ai_chn; end = ai_chn + 1; }
  else { start = 0; end = mode == 2 ? *(u32 *)(dev + 0x24) : 0; }
  for (i = start; i < end; i++) memcpy(dev + i * 0x410 + 0x54, attr, 0x1a8);
  *(u32 *)(state + 0x308) = arg3; *(u32 *)(state + 0x30c) = arg4;
 }
 return ret;
}

EXPORT_SYMBOL(MI_AI_SetVqeAttr);

int MI_AI_SetAencAttr(int ai_dev_id, u32 ai_chn, u32 *attr)
{
 const char *func = "MI_AI_SetAencAttr";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
 u8 *device, *channel;
 u32 args[6], context[4], start, end, i, j;
 int result;
 int (*wrapper)(void *, u32 *);
 if (!attr) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func, 0x1319);
  return 0xa0042006;
 }
 if (*attr >= 3) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid AencType[%d], Dev[%d]Chn[%d]!!!\n\033[0m", func, 0x1323, *attr, ai_dev_id, ai_chn);
  return 0xa0042003;
 }
 device = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;
 channel = device + ai_chn * 0x410;
 if (channel[0x342]) {
  if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Dev%d Chn%d Aenc is already enabled\n\033[0m", func, 0x132b, ai_dev_id, ai_chn);
  return 0xa0042009;
 }
 if (channel[0x38] != 1) {
  if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Dev%d Chn%d is not enabled\n\033[0m", func, 0x1333, ai_dev_id, ai_chn);
  return 0xa0042017;
 }
 memset(args, 0, sizeof(args));
 args[0] = ai_dev_id; args[1] = ai_chn;
 for (i = 0; i < 4; i++) args[i + 2] = attr[i];
 memset(context, 0, sizeof(context));
 wrapper = (void *)MI_DEVICE_WrapperFunction(0x4018690e);
 result = wrapper(context, args);
 if (context[2]) mutex_unlock((struct mutex *)context[2]);
 if (!result) {
  if (*(u32 *)(device + 0x14) < 2) { start = ai_chn; end = ai_chn + 1; }
  else { start = 0; end = *(u32 *)(device + 0x14) == 2 ? *(u32 *)(device + 0x24) : 0; }
  for (i = start; i < end; i++)
   for (j = 0; j < 4; j++) ((u32 *)(device + i * 0x410 + 0x344))[j] = attr[j];
  channel[0x341] = 1;
 }
 return result;
}

EXPORT_SYMBOL(MI_AI_SetAencAttr);

u32 MI_AI_ClrPubAttr(u32 arg)
{
	void *context[4];
	u32 result;
	u32 mutex;
	u32 (*callback)(void *, u32 *);

	memset(context, 0, sizeof(context));
	callback = (void *)MI_DEVICE_WrapperFunction(0x4004690d);
	result = callback(context, &arg);
	mutex = (u32)context[2];
	if (mutex)
		mutex_unlock((struct mutex *)mutex);
	return result;
}

EXPORT_SYMBOL(MI_AI_ClrPubAttr);

u32 MI_AI_Init(void)
{
	u32 (*handler)(void *, void *);
	void *context[4];
	u32 result;

	memset(context, 0, sizeof(context));
	handler = (void *)MI_DEVICE_WrapperFunction(0x6915);
	result = handler(context, NULL);
	if (context[2])
		mutex_unlock(context[2]);
	return result;
}

EXPORT_SYMBOL(MI_AI_Init);

u32 MI_AI_DeInit(void)
{
	u32 (*handler)(void *, void *);
	void *context[4];
	u32 result;

	memset(context, 0, sizeof(context));
	handler = (void *)MI_DEVICE_WrapperFunction(0x6916);
	result = handler(context, NULL);
	if (context[2])
		mutex_unlock(context[2]);
	return result;
}

EXPORT_SYMBOL(MI_AI_DeInit);

int MI_AI_SetAedAttr(int ai_dev_id, u32 ai_chn, u32 *attr)
{
 const char *const name = "MI_AI_SetAedAttr";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
 u32 context[4], args[7], start, end, mode, i;
 u8 *dev;
 int (*wrapper)(void *, void *), ret;
 if (!attr) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", name, 0x14e2);
  return (int)0xa0042006;
 }
 if (attr[1] >= 3) {
  if (MI_DEVICE_GetDebugLevel() >= 2 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: eSensitivity is invalid!!!\n\033[0m", name, 0x14ea);
  return (int)0xa0042003;
 }
 if (attr[3] + 80 > 80 || attr[4] + 80 > 80) {
  if (MI_DEVICE_GetDebugLevel() >= 2 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: ThresholdDb is out of range!!!!ThresholdDb[%d,%d].\n\033[0m", name, 0x14f6, -80, 0);
  return (int)0xa0042003;
 }
 if (attr[2] + 10 > 20) {
  if (MI_DEVICE_GetDebugLevel() >= 2 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Operating point is out of range!!!!Operating point[%d,%d].\n\033[0m", name, 0x14ff, -10, 10);
  return (int)0xa0042003;
 }
 args[0] = ai_dev_id; args[1] = ai_chn;
 for (i = 0; i < 5; i++) args[i + 2] = attr[i];
 memset(context, 0, sizeof(context));
 wrapper = (void *)MI_DEVICE_WrapperFunction(0x401c6912);
 ret = wrapper(context, args);
 if (context[2]) mutex_unlock((struct mutex *)context[2]);
 if (ret) return ret;
 dev = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;
 mode = *(u32 *)(dev + 0x14);
 if (mode < 2) { start = ai_chn; end = ai_chn + 1; }
 else { start = 0; end = mode == 2 ? *(u32 *)(dev + 0x24) : 0; }
 for (i = start; i < end; i++) {
  u32 j; u8 *state = dev + i * 0x410 + 0x35c;
  for (j = 0; j < 5; j++) ((u32 *)state)[j] = attr[j];
  state[-4] = 1;
 }
 return 0;
}

EXPORT_SYMBOL(MI_AI_SetAedAttr);

u32 MI_AI_SetExtAecChn(int ai_dev_id, u32 ai_chn, u32 aec_snd_chn)
{
 const char *func = "MI_AI_SetExtAecChn";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
 u8 *device;
 u32 args[3], context[4], result;
 u32 (*wrapper)(void *, u32 *);

 if (aec_snd_chn > 1) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiAECSndChn is invalid! AiAECSndChn = %u.\n\033[0m", func, 0x161a, aec_snd_chn);
  return 0xa0042003;
 }
 device = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;
 if (aec_snd_chn >= *(u32 *)(device + 0x24) || ai_chn >= *(u32 *)(device + 0x24)) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiAECSndChn or AiChn is invalid!\n\033[0m", func, 0x1622);
  return 0xa0042003;
 }
 if (*(u32 *)(device + 0x14)) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Ext Aec function only supports mono mode!\n\033[0m", func, 0x1629);
  return 0xa0042003;
 }
 if (device[ai_chn * 0x410 + 0x38]) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev%d Chn%d is enabled, does not support Ext Aec!!!\n\033[0m", func, 0x1630, ai_dev_id, ai_chn);
  return 0xa0042003;
 }
 args[0] = ai_dev_id;
 args[1] = ai_chn;
 args[2] = aec_snd_chn;
 memset(context, 0, sizeof(context));
 wrapper = (void *)MI_DEVICE_WrapperFunction(0x400c6917);
 result = wrapper(context, args);
 if (context[2])
  mutex_unlock((struct mutex *)context[2]);
 return result;
}

EXPORT_SYMBOL(MI_AI_SetExtAecChn);

int MI_AI_SetMute(int ai_dev_id, int ai_chn, u8 mute)
{
	u32 args[3];
	u32 context[4];
	u32 (*wrapper)(void *, u32 *);
	u32 result;

	memset(args, 0, sizeof(args));
	args[0] = ai_dev_id;
	args[1] = ai_chn;
	((u8 *)args)[8] = mute;
	memset(context, 0, sizeof(context));
	wrapper = (void *)MI_DEVICE_WrapperFunction(0x400c6918);
	result = wrapper(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!result) {
		u32 offset = (u32)ai_dev_id * 0x918 + (u32)ai_chn * 0x410;

		((u8 *)((char *)&mi_ai_data + 0x0))[offset + 0x444] = mute;
	}
	return result;
}

EXPORT_SYMBOL(MI_AI_SetMute);

/*
 * Exported, but no MI module calls it and no ioctl reaches it. Unlike
 * MI_AI_GetFrame() of libmi_ai it never fetches a buffer: the length is the
 * constant 0, so there is no data to mute and no buffer to give back, and the
 * bugs fixed in the library copy (channel 0 left out of muting, a buffer kept
 * after an AED error) have no effect here.
 *
 * Vendor bug, fixed: with AED enabled and a sample rate or bit width it does
 * not know, the block size is 0 and the AED loop never ended.
 */
int MI_AI_GetFrame(int ai_dev_id, u32 ai_chn, u32 *frame, u32 *aec_frame)
{
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
	const char *const null_pointer =
		"\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m";
	const char *const insert_failed =
		"\033[1;33m[MI WRN ]: %s[%d]: _MI_AI_QueueInsert failed\n\033[0m";
	u8 *device, *channel;
	u32 mode, channels = 0, ref_channels = 0, plane_size = 0;
	u32 first_chn, end_chn, index;
	bool resample, vqe, aec, aenc, aed;
	u8 flag_444;
	struct timespec ts;
	u64 previous_us, start_us, buffer_us, previous_pts, delta_pts;
	unsigned long input = 0;
	u32 *ref_queue = NULL;
	int ret = 0;

	if (!frame) {
		AI_FRAME_LOG(0, __func__, 0xe23, null_pointer);
		return 0xa0042006;
	}

	device = ((u8 *)((char *)&mi_ai_data + 0x0)) + (u32)ai_dev_id * 0x918;
	channel = device + ai_chn * 0x410;
	if (device[0] != 1 || channel[0x38] != 1)
		return 0xa0042017;

	resample = channel[0x44] != 0;
	vqe = channel[0x4c] != 0;
	aec = channel[0x55] && vqe;
	aenc = channel[0x342] != 0;
	flag_444 = channel[0x444];
	aed = channel[0x359] != 0;

	previous_us = *(u64 *)(channel + 0x428);
	ts = ktime_to_timespec(ktime_get_boottime());
	start_us = (u32)ts.tv_sec * 1000000U + ts.tv_nsec / 1000;
	*(u64 *)(channel + 0x428) = start_us;
	memset(frame, 0, 0x28);

	ts = ktime_to_timespec(ktime_get_boottime());
	*(u32 *)(channel + 0x304) = 0;
	buffer_us = (u32)ts.tv_sec * 1000000U + ts.tv_nsec / 1000;
	frame[0] = *(u32 *)(device + 0xc);
	mode = *(u32 *)(device + 0x14);
	frame[4] = 0;
	frame[5] = 0;
	frame[1] = mode;
	frame[6] = *(u32 *)(channel + 0x440);
	frame[7] = 0;
	frame[2] = 0;
	frame[3] = 0;

	/* Stock derives the plane sizes from zero bytes and never fetches a buffer. */
	mode = *(u32 *)(device + 0x14);
	if (mode < 2) {
		channels = 1;
		ref_channels = ai_dev_id != 2;
	} else if (mode == 2) {
		u32 bytes = 0;
		u32 divisor;

		if (ai_dev_id == 2) {
			divisor = *(u32 *)(((u8 *)((char *)&mi_ai_data + 0x0)) + 0x1254);
		} else {
			divisor = *(u32 *)(device + 0x24);
			ref_channels = divisor == 1 ? 1 : 2;
			divisor += ref_channels;
		}
		/* Preserve the ARM division helper's zero-divisor behavior. */
		OPTIMIZER_HIDE_VAR(bytes);
		plane_size = bytes / divisor;
		channels = *(u32 *)(device + 0x24);
		for (index = 1; index < *(u32 *)(device + 0x24); index++) {
			u32 addr = frame[2] + index * plane_size;

			frame[2 + index] = addr;
			if (flag_444 == 1 && plane_size)
				memset((void *)addr, 0, plane_size);
		}
	}

	if (aec_frame) {
		aec_frame[0] = *(u32 *)(device + 0xc);
		aec_frame[1] = *(u32 *)(device + 0x14);
		aec_frame[4] = 0;
		aec_frame[5] = 0;
		aec_frame[6] = *(u32 *)(channel + 0x440);
		aec_frame[2] = 0;
		aec_frame[3] = 0;
		aec_frame[7] = ref_channels * plane_size;
		((u8 *)aec_frame)[0x28] = ai_dev_id != 2;
		for (index = 0; index != ref_channels; index++) {
			u32 bytes = 0;

			OPTIMIZER_HIDE_VAR(bytes);
			aec_frame[2 + index] = bytes / (channels + ref_channels) *
					      (index + channels);
		}
	}

	++*(u32 *)(channel + 0x440);
	previous_pts = *(u64 *)(channel + 0x338);
	delta_pts = -previous_pts;
	if (2000000ULL * *(u32 *)(device + 0x1c) /
	    *(u32 *)(device + 0x8) <= delta_pts && previous_pts) {
		AI_FRAME_LOG(1, __func__, 0xef2,
			     "\033[1;33m[MI WRN ]: %s[%d]: Ai Current pts: %lluus, Previous pts: %lluus , Delta-pts: %lldus !!!\n\033[0m",
			     0ULL, *(u64 *)(channel + 0x338), (s64)delta_pts);
		AI_FRAME_LOG(1, __func__, 0xef3,
			     "\033[1;33m[MI WRN ]: %s[%d]: Time interval of Getting Frame is %lluus.\n\033[0m",
			     start_us - previous_us);
		AI_FRAME_LOG(1, __func__, 0xef6,
			     "\033[1;33m[MI WRN ]: %s[%d]: Last getting frame: Time of getting buffer %lluus, Algorithmic use %lluus.\n\033[0m",
			     *(u64 *)(channel + 0x430), *(u64 *)(channel + 0x438));
	}
	*(u64 *)(channel + 0x430) = buffer_us - start_us;
	*(u64 *)(channel + 0x338) = 0;

	mode = *(u32 *)(device + 0x14);
	first_chn = mode < 2 ? ai_chn : 0;
	if (mode < 2)
		end_chn = ai_chn + 1;
	else
		end_chn = mode == 2 ? *(u32 *)(device + 0x24) : 0;

	for (index = first_chn; index < end_chn; index++) {
		u8 *queue_base = device + index * 0x410 + 0x374;
		u32 *src_queue = (u32 *)queue_base;
		u32 *aec_queue = (u32 *)(queue_base + 0x14);
		u32 *vqe_queue = (u32 *)(queue_base + 0x3c);
		u32 *aenc_queue = (u32 *)(queue_base + 0x50);
		u32 *aed_queue = (u32 *)(queue_base + 0x64);
		u32 *output_queue = (u32 *)(queue_base + 0x78);
		u32 *next_queue;
		unsigned int line;

		if (*(u32 *)(device + 0x14) == 2)
			input = frame[2 + index];
		if (ai_dev_id != 2)
			ref_queue = (u32 *)(queue_base + 0x28);

		if (aed) {
			ret = _MI_AI_QueueInsert(aed_queue, (void *)input, plane_size);
			if (ret) {
				AI_FRAME_LOG(1, __func__, 0xf23, insert_failed);
				AI_FRAME_LOG(1, __func__, 0xf25,
					     "\033[1;33m[MI WRN ]: %s[%d]: Aed Queue does not have enough size!!!current size[%d] max size[%d].\n\033[0m",
					     aed_queue[3], aed_queue[2]);
			}
		}

		if (aec) {
			ret = _MI_AI_QueueInsert(aec_queue, (void *)input, plane_size);
			if (ret) {
				AI_FRAME_LOG(1, __func__, 0xf2e, insert_failed);
				goto put_buffer;
			}
			if (ai_dev_id != 2) {
				unsigned long reference = input + plane_size;

				mode = *(u32 *)(device + 0x14);
				if (mode == 2)
					reference = plane_size *
						(index % ref_channels + *(u32 *)(device + 0x24));
				if (mode <= 2) {
					ret = _MI_AI_QueueInsert(ref_queue, (void *)reference,
								 plane_size);
					if (ret) {
						AI_FRAME_LOG(1, __func__, 0xf48, insert_failed);
						goto put_buffer;
					}
				}
			}
		} else if (vqe || resample || aenc) {
			if (vqe) {
				next_queue = vqe_queue;
				line = 0xf53;
			} else if (resample) {
				next_queue = src_queue;
				line = 0xf5d;
			} else {
				next_queue = aenc_queue;
				line = 0xf67;
			}
			ret = _MI_AI_QueueInsert(next_queue, (void *)input, plane_size);
			if (ret) {
				AI_FRAME_LOG(1, __func__, line, insert_failed);
				goto put_buffer;
			}
		}

		if (aed) {
			const char *const aed_func = "_MI_AI_DoAed";
			u32 sample_rate = *(u32 *)(device + 0x8);
			u32 bit_width = *(u32 *)(device + 0xc);
			u32 sample_bytes, block_size, aed_chn;
			u8 *aed_channel;
			void *buffer;

			if (bit_width < 2) {
				sample_bytes = 2 << bit_width;
			} else {
				AI_FRAME_LOG(0, aed_func, 0x847,
					     "\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m",
					     *(u32 *)(device + 0xc));
				sample_bytes = 0;
			}

			mode = *(u32 *)(device + 0x14);
			if (mode == 2) {
				u32 count = *(u32 *)(device + 0x24);

				for (aed_chn = 0; aed_chn != count; aed_chn++)
					if (aed_queue == (u32 *)(device + aed_chn * 0x410 + 0x3d8))
						break;
				if (aed_chn == count) {
					AI_FRAME_LOG(1, aed_func, 0x85a,
						     "\033[1;33m[MI WRN ]: %s[%d]: Can't find Aed Channel.\n\033[0m");
					ret = 0xa0042003;
					goto aed_failed;
				}
			} else {
				aed_chn = mode < 2 ? ai_chn : 0;
			}

			aed_channel = device + aed_chn * 0x410;
			buffer = *(void **)(aed_channel + 0x404);
			if (!buffer) {
				AI_FRAME_LOG(0, aed_func, 0x860, null_pointer);
				ret = 0xa0042006;
				goto aed_failed;
			}
			switch (sample_rate) {
			case 8000:
				block_size = sample_bytes << 8;
				break;
			case 16000:
				block_size = sample_bytes << 9;
				break;
			case 32000:
				block_size = sample_bytes << 10;
				break;
			case 48000:
				block_size = sample_bytes * 0x600;
				break;
			default:
				block_size = 0;
				break;
			}
			while (block_size && block_size <= aed_queue[3]) {
				memset(buffer, 0, 0x6400);
				_MI_AI_QueueDraw(aed_queue, buffer, block_size);
			}
			aed_channel[0x370] = 0;
			aed_channel[0x371] = 0;
			ret = 0;
			goto aed_done;
aed_failed:
			AI_FRAME_LOG(1, __func__, 0xf79,
				     "\033[1;33m[MI WRN ]: %s[%d]: _MI_AI_DoAed failed\n\033[0m");
aed_done:
			;
		}

		if (aec) {
			u32 scratch[0x80 / sizeof(u32)];

			scratch[0] = 0;
			scratch[1] = 0;
			scratch[0x20 / sizeof(u32)] = 0;
			scratch[0x30 / sizeof(u32)] = 0;
			if (vqe) {
				next_queue = vqe_queue;
				line = 0xf83;
			} else if (resample) {
				next_queue = src_queue;
				line = 0xf8d;
			} else if (aenc) {
				next_queue = aenc_queue;
				line = 0xf97;
			} else {
				next_queue = output_queue;
				line = 0xfa1;
			}
			ret = _MI_AI_DoAecAlgorithm(ai_dev_id, ai_chn, scratch,
						   aec_queue, next_queue);
			if (ret) {
				AI_FRAME_LOG(1, __func__, line,
					     "\033[1;33m[MI WRN ]: %s[%d]: _MI_AI_DoAEC failed\n\033[0m");
				goto put_buffer;
			}
		}

		if (vqe) {
			if (resample) {
				next_queue = src_queue;
				line = 0xfad;
			} else if (aenc) {
				next_queue = aenc_queue;
				line = 0xfb7;
			} else {
				next_queue = output_queue;
				line = 0xfc1;
			}
			ret = _MI_AI_DoVqe(ai_dev_id, ai_chn, vqe_queue, next_queue);
			if (ret) {
				AI_FRAME_LOG(1, __func__, line,
					     "\033[1;33m[MI WRN ]: %s[%d]: _MI_AI_DoVqe failed\n\033[0m");
				goto put_buffer;
			}
		}

		if (resample) {
			ret = _MI_AI_DoSrc(ai_dev_id, ai_chn, src_queue,
					   aenc ? aenc_queue : output_queue);
			if (ret) {
				AI_FRAME_LOG(1, __func__, aenc ? 0xfcd : 0xfd7,
					     "\033[1;33m[MI WRN ]: %s[%d]: _MI_AI_DoSrc failed\n\033[0m");
				goto put_buffer;
			}
		}

		if (aenc) {
			u32 encoder = *(u32 *)(channel + 0x344);
			const char *encoder_func;
			u32 aenc_chn, size;
			u8 *aenc_channel;
			void *input_buf, *encoded_buf;

			if (encoder > 2) {
				AI_FRAME_LOG(1, "_MI_AI_DoAenc", 0xa04,
					     "\033[1;33m[MI WRN ]: %s[%d]: AencType is not find:%d\n\033[0m",
					     *(u32 *)(channel + 0x344));
				ret = 0xa0042009;
				goto aenc_failed;
			}

			encoder_func = encoder == 2 ? "_MI_AI_G726Encoder" :
						      "_MI_AI_G711Encoder";
			mode = *(u32 *)(device + 0x14);
			if (mode == 2) {
				u32 count = *(u32 *)(device + 0x24);

				for (aenc_chn = 0; aenc_chn != count; aenc_chn++)
					if (aenc_queue == (u32 *)(device + aenc_chn * 0x410 + 0x3c4))
						break;
				if (aenc_chn == count) {
					AI_FRAME_LOG(1, encoder_func, encoder == 2 ? 0x9ab : 0x94d,
						     "\033[1;33m[MI WRN ]: %s[%d]: Can't find Aenc Channel.\n\033[0m");
					ret = 0xa0042003;
					goto aenc_failed;
				}
			} else {
				aenc_chn = mode < 2 ? ai_chn : 0;
			}

			if (encoder == 2) {
				size = aenc_queue[3];
				if ((s32)size < 16)
					goto aenc_done;
				size &= ~0xfU;
			}
			aenc_channel = device + aenc_chn * 0x410;
			input_buf = *(void **)(aenc_channel + 0x404);
			encoded_buf = *(void **)(aenc_channel + 0x408);
			if (!input_buf || !encoded_buf) {
				if (encoder == 2)
					line = input_buf ? 0x9c4 : 0x9c3;
				else
					line = input_buf ? 0x95a : 0x959;
				AI_FRAME_LOG(0, encoder_func, line, null_pointer);
				ret = 0xa0042006;
				goto aenc_failed;
			}
			memset(input_buf, 0, 0x6400);
			memset(encoded_buf, 0, 0x6400);
			if (encoder != 2) {
				size = aenc_queue[3];
				if (size - 1U >= 0x63ff) {
					AI_FRAME_LOG(0, encoder_func, 0x98b,
						     "\033[1;31m[MI ERR ]: %s[%d]: Input queue size[%d] is out of range.\n\033[0m",
						     aenc_queue[3]);
					goto aenc_done;
				}
			}
			ret = _MI_AI_QueueDraw(aenc_queue, input_buf, size);
			if (ret)
				goto aenc_failed;
			if (encoder == 2) {
				AI_FRAME_LOG(1, encoder_func, 0x9e8,
					     "\033[1;33m[MI WRN ]: %s[%d]: s32WriteSize:%d\n\033[0m",
					     0);
				ret = 0xa0042101;
				goto aenc_failed;
			}
			ret = _MI_AI_QueueInsert(output_queue, encoded_buf, size >> 1);
			if (ret)
				goto aenc_failed;
aenc_done:
			ret = 0;
		}

		ts = ktime_to_timespec(ktime_get_boottime());
		*(u64 *)(channel + 0x438) =
			(u64)((u32)ts.tv_sec * 1000000U + ts.tv_nsec / 1000) - buffer_us;

		if (resample || aec || vqe || aenc) {
			mode = *(u32 *)(device + 0x14);
			if (mode <= 2) {
				void *out = *(void **)(queue_base + 0x98);
				u32 size = output_queue[3];

				if (size - 1U < 0x63ff) {
					memset(out, 0, 0x6400);
					size = output_queue[3];
					ret = _MI_AI_QueueDraw(output_queue, out, size);
					if (ret) {
						AI_FRAME_LOG(1, mode == 2 ?
							     "_MI_AI_SendToChnOutputPortForQueueMode" :
							     "_MI_AI_SendToChnOutputPort",
							     mode == 2 ? 0xa3a : 0xa1a,
							     "\033[1;33m[MI WRN ]: %s[%d]: _MI_AI_QueueDraw failed\n\033[0m");
						goto send_failed;
					}
					if (mode == 2) {
						if (!index)
							frame[7] = 0;
						frame[7] += size;
						frame[2 + index] = (u32)out;
					} else {
						frame[7] = size;
						frame[2] = (u32)out;
						frame[3] = 0;
					}
				}
				ret = 0;
			} else if (ret) {
				goto send_failed;
			}
		}
	}

	if (!resample && !aec && !vqe && !aenc && ai_dev_id != 2)
		frame[7] -= ref_channels * plane_size;
	return ret;

aenc_failed:
	AI_FRAME_LOG(1, __func__, 0xfe3,
		     "\033[1;33m[MI WRN ]: %s[%d]: _MI_AI_DoAenc failed\n\033[0m");
	goto put_buffer;
send_failed:
	AI_FRAME_LOG(1, __func__, 0x1000,
		     "\033[1;33m[MI WRN ]: %s[%d]: _MI_AI_SendToChnOutputPort failed\n\033[0m");
put_buffer:
	MI_SYS_ChnOutputPortPutBuf(0);
	return ret;
}

EXPORT_SYMBOL(MI_AI_GetFrame);

int MI_AI_GetVqeVolume(int ai_dev_id, int ai_chn, u32 *volume)
{
 const char *const name = "MI_AI_GetVqeVolume";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
 if (volume) {
  *volume = *(u32 *)(((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918 + ai_chn * 0x410 + 0x50);
  return 0;
 }
 if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", name, 0x14bc);
 return (int)0xa0042006;
}

EXPORT_SYMBOL(MI_AI_GetVqeVolume);

int MI_AI_GetVqeAttr(int ai_dev_id, int ai_chn, void *attr)
{
	const char *const func_name = "MI_AI_GetVqeAttr";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";

	if (attr) {
		u32 offset = (u32)ai_dev_id * 0x918 + (u32)ai_chn * 0x410;

		memcpy(attr, ((u8 *)((char *)&mi_ai_data + 0x0)) + offset + 0x54, 0x1a8);
		return 0;
	}
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func_name, 0x11de);
	return (int)0xa0042006;
}

EXPORT_SYMBOL(MI_AI_GetVqeAttr);

int MI_AI_GetAencAttr(int ai_dev_id, int ai_chn, u32 *attr)
{
 const char *func_name = "MI_AI_GetAencAttr";
 const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
 u8 *channel;
 u32 *src;
 int i;
 if (!attr) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func_name, 0x1363);
  return 0xa0042006;
 }
 channel = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918 + ai_chn * 0x410;
 if (channel[0x341] != 1) {
  if (MI_DEVICE_GetDebugLevel() >= 2 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Dev%d Chn%d Aenc Attr is not set\n\033[0m", func_name, 0x136a, ai_dev_id, ai_chn);
  return 0xa0042009;
 }
 src = (u32 *)(channel + 0x344);
 for (i = 0; i < 4; i += 2) {
  u32 a = src[i], b = src[i + 1];
  attr[i] = a;
  attr[i + 1] = b;
 }
 return 0;
}

EXPORT_SYMBOL(MI_AI_GetAencAttr);

u32 MI_AI_GetAedAttr(int ai_dev_id, int ai_chn, u32 *attr)
{
	if (attr) {
		u32 offset = (u32)ai_dev_id * 0x918 + (u32)ai_chn * 0x410;

		memcpy(attr, ((u8 *)((char *)&mi_ai_data + 0x0)) + offset + 0x35c, 5 * sizeof(*attr));
		return 0;
	}

	if (MI_DEVICE_GetDebugLevel() ||
	    MI_DEVICE_IsDebugFuncMatch("MI_AI_GetAedAttr") ||
	    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", "MI_AI_GetAedAttr", 0x152e);
	return 0xa0042006;
}

EXPORT_SYMBOL(MI_AI_GetAedAttr);

int MI_AI_SetVqeVolume(int ai_dev_id, int ai_chn, int volume_db)
{
	const char *const func_name = "MI_AI_SetVqeVolume";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
	u32 context[4];
	int args[3];
	int (*wrapper)(void *, int *);
	int ret;

	if ((ai_dev_id == 0 && (u32)volume_db > 21) ||
	    (ai_dev_id == 3 && (u32)volume_db > 9) ||
	    (ai_dev_id == 1 && (u32)volume_db + 60 > 90)) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: s32VolumeDb is out of range!!!\n Amic [0, 21], Line in [0, 9], Dmic [-60, 30].\n\033[0m",
						 func_name, 0x149c);
		return 0xa0042003;
	}

	memset(args, 0, sizeof(args));
	args[0] = ai_dev_id;
	args[1] = ai_chn;
	args[2] = volume_db;
	memset(context, 0, sizeof(context));
	wrapper = (void *)MI_DEVICE_WrapperFunction(0x400c6911);
	ret = wrapper(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!ret) {
		u32 offset = (u32)ai_dev_id * 0x918 + (u32)ai_chn * 0x410;

		*(int *)(((u8 *)((char *)&mi_ai_data + 0x0)) + offset + 0x50) = volume_db;
	}
	return ret;
}

EXPORT_SYMBOL(MI_AI_SetVqeVolume);

u32 _MI_AI_QueueInit(u32 *queue, int size)
{
	const char *func_name = "_MI_AI_QueueInit";
	const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
	unsigned int line;

	if (!queue) {
		line = 0x493;
	} else {
		if (size < 1)
			return 0xa0042003;
		queue[4] = (u32)vmalloc(size);
		if (queue[4]) {
			queue[2] = size;
			queue[0] = 0;
			queue[1] = 0;
			queue[3] = 0;
			return 0;
		}
		line = 0x499;
	}
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func_name, line);
	return 0xa0042006;
}

u32 _MI_AI_QueueDeinit(u32 *queue)
{
	const char *func_name = "_MI_AI_QueueDeinit";
	const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
	u32 line;

	if (!queue)
		line = 0x4a5;
	else if (!queue[4])
		line = 0x4a6;
	else {
		vfree((void *)queue[4]);
		queue[4] = 0;
		queue[0] = 0;
		queue[1] = 0;
		queue[3] = 0;
		queue[2] = 0;
		return 0;
	}
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func_name, line);
	return 0xa0042006;
}

noinline int MI_AI_EnableChn(int ai_dev_id, u32 ai_chn)
{
	const char *const func_name = "MI_AI_EnableChn";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
	u8 *device = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;
	u8 *channel = device + ai_chn * 0x410;
	u32 mode, channels, width, samples, first, end, i;
	u32 args[2], context[4];
	int (*wrapper)(void *, u32 *);
	int ret;

	/* Stock code leaves the queue bounds in incoming r10/r11 for mode > 2. */
	asm volatile("mov %0, r10\n\tmov %1, r11"
		     : "=&r" (first), "=&r" (end) : : "r10", "r11");
	mode = *(u32 *)(device + 0x14);
	if (mode == 1) {
		channels = 2;
	} else if (mode == 0 || mode == 2) {
		channels = 1;
	} else {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: eSoundmode is illegal = %u.\n\033[0m",
						func_name, 0xd08, *(u32 *)(device + 0x14));
		channels = 0;
	}
	width = *(u32 *)(device + 0xc);
	if (width == 0) {
		width = 2;
	} else if (width == 1) {
		width = 4;
	} else {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m",
						func_name, 0xd09, *(u32 *)(device + 0xc));
		width = 0;
	}
	samples = *(u32 *)(device + 0x1c);
	if (*(u32 *)(device + 0x14) == 2 && ai_chn != 0) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Queue mode only supports channel 0!!!\n\033[0m",
						func_name, 0xd0f);
		return 0xa0042003;
	}
	if (channel[0x38] == 1)
		return 0;

	memset(args, 0, sizeof(args));
	args[0] = ai_dev_id;
	args[1] = ai_chn;
	/* Stock calls memset directly for this context. */
	(memset)(context, 0, sizeof(context));
	wrapper = (void *)MI_DEVICE_WrapperFunction(0x40086904);
	ret = wrapper(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (ret)
		return ret;

	mode = *(u32 *)(device + 0x14);
	if (mode < 2) {
		first = ai_chn;
		end = ai_chn + 1;
	} else if (mode == 2) {
		first = 0;
		end = *(u32 *)(device + 0x24);
	}
	for (i = first; i < end; i++) {
		ret = _MI_AI_QueueInit((u32 *)(device + i * 0x410 + 0x3ec),
				       width * samples * 8 * channels);
		if (ret) {
			for (i = first; i < end; i++)
				_MI_AI_QueueDeinit((u32 *)(device + i * 0x410 + 0x3ec));
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
			    MI_DEVICE_IsDebugFileMatch(file_name))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Enable channel fail!!!\n\033[0m",
							func_name, 0xd59);
			return ret;
		}
	}
	channel[0x38] = 1;
	channel[0x39] = 1;
	*(u32 *)(channel + 0x3c) = ai_chn;
	*(u32 *)(channel + 0x338) = 0;
	*(u32 *)(channel + 0x33c) = 0;
	return 0;
}

EXPORT_SYMBOL(MI_AI_EnableChn);

int MI_AI_EnableReSmp(int ai_dev_id, u32 ai_chn, int output_rate)
{
	const char *const func = "MI_AI_EnableReSmp";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
	const char *const resample_init = "_MI_AI_ReSmpInit";
	const char *const convert_mode = "_MI_AI_GetSrcConvertMode";
	const char *const invalid_mode =
		"\033[1;31m[MI ERR ]: %s[%d]: eSoundmode is illegal = %u.\n\033[0m";
	u32 context[4], args[3];
	u32 sound_mode, bit_width, sample_bytes, channels, samples_per_frame;
	u32 start, end, i, queue_size;
	u8 *dev, *channel, *queue;
	int (*wrapper)(void *, u32 *);
	int ret;

	if (output_rate != 8000 && output_rate != 16000 &&
	    output_rate != 32000 && output_rate != 48000) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: Sample Rate is illegal = %u.\n\033[0m",
				func, 0x10de, (u32)output_rate);
		return 0xa0042003;
	}

	dev = ((u8 *)((char *)&mi_ai_data + 0x0)) + (u32)ai_dev_id * 0x918;
	if (output_rate == *(int *)(dev + 8)) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: Don't need to resample!!!\n\033[0m",
				func, 0x10e5);
		return 0xa0042003;
	}
	channel = dev + ai_chn * 0x410;
	if (dev[0] != 1 || channel[0x38] != 1)
		return 0xa0042017;

	memset(args, 0, sizeof(args));
	args[0] = ai_dev_id;
	args[1] = ai_chn;
	args[2] = output_rate;
	memset(context, 0, sizeof(context));
	wrapper = (void *)MI_DEVICE_WrapperFunction(0x400c6908);
	ret = wrapper(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);

	sound_mode = *(u32 *)(dev + 0x14);
	if (sound_mode == 1) {
		channels = 2;
	} else if (sound_mode == 0 || sound_mode == 2) {
		channels = 1;
	} else {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(invalid_mode, func, 0x10fd,
						 *(u32 *)(dev + 0x14));
		channels = 0;
	}
	bit_width = *(u32 *)(dev + 0x0c);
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
				func, 0x10fe, *(u32 *)(dev + 0x0c));
		sample_bytes = 0;
	}
	samples_per_frame = READ_ONCE(*(u32 *)(dev + 0x1c));
	if (ret)
		return ret;

	sound_mode = *(u32 *)(dev + 0x14);
	if (sound_mode < 2) {
		start = ai_chn;
		end = ai_chn + 1;
	} else {
		start = 0;
		end = sound_mode == 2 ? *(u32 *)(dev + 0x24) : 0;
	}
	queue_size = sample_bytes * samples_per_frame * 8 * channels;
	for (i = start; i < end; i++) {
		u32 output_samples, line;
		int input_rate;

		queue = dev + i * 0x410 + 0x374;
		sound_mode = *(u32 *)(dev + 0x14);
		input_rate = *(int *)(dev + 8);
		if (sound_mode > 2 &&
		    (MI_DEVICE_GetDebugLevel() ||
		     MI_DEVICE_IsDebugFuncMatch(resample_init) ||
		     MI_DEVICE_IsDebugFileMatch(file)))
			MI_SYS_LOG_IMPL_PrintLog(invalid_mode, resample_init, 0x3e9,
						 *(u32 *)(dev + 0x14));
		samples_per_frame = *(u32 *)(dev + 0x1c);
		if (input_rate > output_rate)
			output_samples = samples_per_frame / (input_rate / output_rate);
		else if (input_rate < output_rate)
			output_samples = samples_per_frame * (output_rate / input_rate);
		else
			output_samples = 0xa0042009;
		*(u32 *)(dev + 0x860) = output_samples;

		/* The requested rate has already been checked against these four rates. */
		switch (input_rate) {
		case 8000:
			line = 0x384;
			break;
		case 16000:
			line = 0x396;
			break;
		case 32000:
			line = 0x3a8;
			break;
		case 48000:
			line = 0x3ba;
			break;
		default:
			line = 0x3c0;
			break;
		}
		if ((input_rate == output_rate || line == 0x3c0) &&
		    (MI_DEVICE_GetDebugLevel() ||
		     MI_DEVICE_IsDebugFuncMatch(convert_mode) ||
		     MI_DEVICE_IsDebugFileMatch(file)))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: Can't find correct mode for sample rate %d to %d\n\033[0m",
				convert_mode, line, input_rate, output_rate);

		if (!*(u32 *)(queue - 0x60)) {
			if (MI_DEVICE_GetDebugLevel() ||
			    MI_DEVICE_IsDebugFuncMatch(resample_init) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog(
					"\033[1;31m[MI ERR ]: %s[%d]: _MI_AI_ReSmpInit Fail !!!!!\n\033[0m",
					resample_init, 0x427);
			ret = 0xa0042006;
			goto cleanup;
		}
		ret = _MI_AI_QueueInit((u32 *)queue, queue_size);
		if (ret)
			goto cleanup;
	}

	*(int *)(channel + 0x48) = output_rate;
	channel[0x44] = 1;
	return 0;

cleanup:
	/* The stock error path deinitializes the whole selected range. */
	for (i = start; i < end; i++)
		_MI_AI_QueueDeinit((u32 *)(dev + i * 0x410 + 0x374));
	return ret;
}

EXPORT_SYMBOL(MI_AI_EnableReSmp);

int MI_AI_DisableChn(int ai_dev_id, int ai_chn)
{
	u32 context[4];
	int args[2];
	u8 *state = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918 + ai_chn * 0x410;
	int (*wrapper)(void *, int *);
	int ret;

	if (!state[0x38])
		return 0;
	memset(args, 0, sizeof(args));
	args[0] = ai_dev_id;
	args[1] = ai_chn;
	memset(context, 0, sizeof(context));
	wrapper = (void *)MI_DEVICE_WrapperFunction(0x40086905);
	ret = wrapper(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (!ret) {
		state[0x38] = 0;
		state[0x39] = 0;
		state[0x4c] = 0;
		state[0x44] = 0;
		*(u32 *)(state + 0x330) = 0;
		*(u32 *)(state + 0x334) = 0;
		state[0x444] = 0;
	}
	return ret;
}

EXPORT_SYMBOL(MI_AI_DisableChn);

int MI_AI_DisableReSmp(int ai_dev_id, u32 ai_chn)
{
 u32 context[4], args[2], mode, start, end, i;
 u8 *device = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;
 int (*wrapper)(void *, u32 *);
 int ret;

 memset(args, 0, sizeof(args));
 args[0] = ai_dev_id;
 args[1] = ai_chn;
 memset(context, 0, sizeof(context));
 wrapper = (void *)MI_DEVICE_WrapperFunction(0x40086909);
 ret = wrapper(context, args);
 if (context[2])
  mutex_unlock((struct mutex *)context[2]);
 if (!ret) {
  mode = *(u32 *)(device + 0x14);
  if (mode < 2) {
   start = ai_chn;
   end = ai_chn + 1;
  } else {
   start = 0;
   end = mode == 2 ? *(u32 *)(device + 0x24) : 0;
  }
  for (i = start; i < end; i++)
   _MI_AI_QueueDeinit((u32 *)(device + i * 0x410 + 0x374));
  device[ai_chn * 0x410 + 0x44] = 0;
 }
 return ret;
}

EXPORT_SYMBOL(MI_AI_DisableReSmp);

int MI_AI_EnableAed(int ai_dev_id, u32 ai_chn)
{
 const char *name = "MI_AI_EnableAed";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
 u8 *device = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;
 u8 *channel = device + ai_chn * 0x410;
 u32 args[2], context[4], mode, width, channels, first, end, i, samples;
 int (*wrapper)(void *, u32 *);
 int ret;

 if (channel[0x358] != 1)
  return 0xa0042009;
 if (channel[0x38] != 1)
  return 0xa0042017;
 if (channel[0x359] == 1)
  return 0;
 mode = *(u32 *)(device + 0x14);
 if (mode == 1)
  channels = 2;
 else if (mode == 0 || mode == 2)
  channels = 1;
 else {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: eSoundmode is illegal = %u.\n\033[0m", name, 0x155b, *(u32 *)(device + 0x14));
  channels = 0;
 }
 width = *(u32 *)(device + 0xc);
 if (width == 0)
  width = 2;
 else if (width == 1)
  width = 4;
 else {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m", name, 0x155c, *(u32 *)(device + 0xc));
  width = 0;
 }
 samples = *(u32 *)(device + 0x1c);
 memset(args, 0, sizeof(args));
 args[0] = ai_dev_id;
 args[1] = ai_chn;
 memset(context, 0, sizeof(context));
 wrapper = (void *)MI_DEVICE_WrapperFunction(0x40086913);
 ret = wrapper(context, args);
 if (context[2])
  mutex_unlock((struct mutex *)context[2]);
 if (ret)
  return ret;
 mode = *(u32 *)(device + 0x14);
 if (mode < 2) {
  first = ai_chn;
  end = ai_chn + 1;
 } else {
  first = 0;
  end = mode == 2 ? *(u32 *)(device + 0x24) : 0;
 }
 for (i = first; i < end; i++) {
  ret = _MI_AI_QueueInit((u32 *)(device + i * 0x410 + 0x3d8), width * samples * 8 * channels);
  if (ret) {
   for (i = first; i < end; i++) {
    u8 *base = device + i * 0x410;
    void *state = *(void **)(base + 0x354);
    if (state) {
     void (*uninit)(void *) = *(void (**)(void *))(device + 0x8f0);
     if (!uninit) {
      if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
       MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: MI_AED_Uninit function pointer is NULL!!!\n\033[0m", name, 0x158d);
      return 0xa0042006;
     }
     uninit(state);
     *(u32 *)(base + 0x354) = 0;
    }
    _MI_AI_QueueDeinit((u32 *)(base + 0x3d8));
   }
   return ret;
  }
 }
 for (i = first; i < end; i++)
  device[i * 0x410 + 0x359] = 1;
 return ret;
}

EXPORT_SYMBOL(MI_AI_EnableAed);

int MI_AI_DisableAed(int ai_dev_id, u32 ai_chn)
{
 u32 context[4], args[2], mode, start, end, i;
 u8 *device = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;
 int (*wrapper)(void *, u32 *);
 int ret;

 if (!device[ai_chn * 0x410 + 0x359])
  return 0;
 memset(args, 0, sizeof(args));
 args[0] = ai_dev_id;
 args[1] = ai_chn;
 memset(context, 0, sizeof(context));
 wrapper = (void *)MI_DEVICE_WrapperFunction(0x40086914);
 ret = wrapper(context, args);
 if (context[2])
  mutex_unlock((struct mutex *)context[2]);
 if (!ret) {
  mode = *(u32 *)(device + 0x14);
  if (mode < 2) {
   start = ai_chn;
   end = ai_chn + 1;
  } else {
   start = 0;
   end = mode == 2 ? *(u32 *)(device + 0x24) : 0;
  }
  for (i = start; i < end; i++) {
   u8 *queue = device + i * 0x410 + 0x3d8;
   _MI_AI_QueueDeinit((u32 *)queue);
   queue[-0x7f] = 0;
   queue[-0x80] = 0;
  }
 }
 return ret;
}

EXPORT_SYMBOL(MI_AI_DisableAed);

int MI_AI_EnableVqe(int ai_dev_id, u32 ai_chn)
{
 const char *name = "MI_AI_EnableVqe";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
 u8 *device = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;
 u8 *channel = device + ai_chn * 0x410;
 u32 args[2], context[4], mode, width, channels, first, end, i, samples;
 int (*wrapper)(void *, u32 *);
 int ret;

 if (channel[0x4d] != 1)
  return 0xa0042009;
 if (channel[0x38] != 1)
  return 0xa0042017;
 if (channel[0x4c] == 1)
  return 0;
 memset(args, 0, sizeof(args));
 args[0] = ai_dev_id;
 args[1] = ai_chn;
 memset(context, 0, sizeof(context));
 wrapper = (void *)MI_DEVICE_WrapperFunction(0x4008690b);
 ret = wrapper(context, args);
 if (context[2])
  mutex_unlock((struct mutex *)context[2]);
 mode = *(u32 *)(device + 0x14);
 if (mode == 1)
  channels = 2;
 else if (mode == 0 || mode == 2)
  channels = 1;
 else {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: eSoundmode is illegal = %u.\n\033[0m", name, 0x1217, *(u32 *)(device + 0x14));
  channels = 0;
 }
 width = *(u32 *)(device + 0xc);
 if (width == 0)
  width = 2;
 else if (width == 1)
  width = 4;
 else {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m", name, 0x1218, *(u32 *)(device + 0xc));
  width = 0;
 }
 if (ret)
  return ret;
 samples = *(u32 *)(device + 0x1c);
 mode = *(u32 *)(device + 0x14);
 if (mode < 2) {
  first = ai_chn;
  end = ai_chn + 1;
 } else {
  first = 0;
  end = mode == 2 ? *(u32 *)(device + 0x24) : 0;
 }
 for (i = first; i < end; i++) {
  ret = _MI_AI_QueueInit((u32 *)(device + i * 0x410 + 0x3b0), width * samples * 8 * channels);
  if (ret) {
   for (i = first; i < end; i++) {
    u8 *base = device + i * 0x410;
    void *state;
    void (*free_fn)(void *);
    _MI_AI_QueueDeinit((u32 *)(base + 0x3b0));
    state = *(void **)(base + 0x31c);
    if (state) {
     free_fn = *(void (**)(void *))(device + 0x8a4);
     if (!free_fn) {
      if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
       MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: IaaApc_Free function pointer is NULL!!!\n\033[0m", name, 0x1244);
      return 0xa0042006;
     }
     free_fn(state);
     *(u32 *)(base + 0x31c) = 0;
    }
    state = *(void **)(base + 0x320);
    if (state) {
     vfree(state);
     *(u32 *)(base + 0x320) = 0;
    }
   }
   return ret;
  }
 }
 if (channel[0x55] == 1) {
  for (i = first; i < end; i++) {
   u8 *base = device + i * 0x410;
   ret = _MI_AI_QueueInit((u32 *)(base + 0x388), width * samples * 8 * channels);
   if (!ret && ai_dev_id != 2)
    ret = _MI_AI_QueueInit((u32 *)(base + 0x39c), width * samples * 8 * channels);
   if (ret) {
    for (i = first; i < end; i++) {
     void *state;
     void (*free_fn)(void *);
     base = device + i * 0x410;
     _MI_AI_QueueDeinit((u32 *)(base + 0x388));
     if (ai_dev_id != 2)
      _MI_AI_QueueDeinit((u32 *)(base + 0x39c));
     state = *(void **)(base + 0x324);
     if (state) {
      free_fn = *(void (**)(void *))(device + 0x878);
      if (!free_fn) {
       if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: IaaAec_Free function pointer is NULL!!!\n\033[0m", name, 0x1288);
       return 0xa0042006;
      }
      free_fn(state);
      *(u32 *)(base + 0x324) = 0;
     }
     state = *(void **)(base + 0x328);
     if (state) {
      vfree(state);
      *(u32 *)(base + 0x328) = 0;
     }
    }
    return ret;
   }
  }
 }
 channel[0x4c] = 1;
 return ret;
}

EXPORT_SYMBOL(MI_AI_EnableVqe);

int MI_AI_DisableVqe(int ai_dev_id, u32 ai_chn)
{
 const char *name = "MI_AI_DisableVqe";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
 u8 *device = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;
 u8 *channel = device + ai_chn * 0x410;
 u32 args[2], context[4], mode, first, end, i;
 int (*wrapper)(void *, u32 *);
 int ret;

 if (!channel[0x4c])
  return 0;
 memset(args, 0, sizeof(args));
 args[0] = ai_dev_id;
 args[1] = ai_chn;
 memset(context, 0, sizeof(context));
 wrapper = (void *)MI_DEVICE_WrapperFunction(0x4008690c);
 ret = wrapper(context, args);
 if (context[2])
  mutex_unlock((struct mutex *)context[2]);
 if (ret)
  return ret;
 mode = *(u32 *)(device + 0x14);
 if (mode < 2) {
  first = ai_chn;
  end = ai_chn + 1;
 } else {
  first = 0;
  end = mode == 2 ? *(u32 *)(device + 0x24) : 0;
 }
 for (i = first; i < end; i++) {
  u8 *base = device + i * 0x410 + 0x39c;
  void **apc = (void **)(base - 0x80);
  void **aec = (void **)(base - 0x78);
  void (*free_fn)(void *);

  if (*apc) {
   free_fn = *(void (**)(void *))(device + 0x8a4);
   if (!free_fn) {
    if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
     MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: IaaApc_Free function pointer is NULL!!!\n\033[0m", name, 0x12d0);
    return 0xa0042006;
   }
   free_fn(*apc);
   *apc = NULL;
  }
  if (*(void **)(base - 0x7c)) {
   vfree(*(void **)(base - 0x7c));
   *(void **)(base - 0x7c) = NULL;
  }
  if (*aec) {
   free_fn = *(void (**)(void *))(device + 0x878);
   if (!free_fn) {
    if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
     MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: IaaAec_Free function pointer is NULL!!!\n\033[0m", name, 0x12e3);
    return 0xa0042006;
   }
   free_fn(*aec);
   *aec = NULL;
  }
  if (*(void **)(base - 0x74)) {
   vfree(*(void **)(base - 0x74));
   *(void **)(base - 0x74) = NULL;
  }
  _MI_AI_QueueDeinit((u32 *)(base + 0x14));
  if (channel[0x55] == 1) {
   _MI_AI_QueueDeinit((u32 *)(base - 0x14));
   if (ai_dev_id != 2)
    _MI_AI_QueueDeinit((u32 *)base);
  }
 }
 channel[0x4c] = 0;
 channel[0x55] = 0;
 channel[0x4d] = 0;
 return ret;
}

EXPORT_SYMBOL(MI_AI_DisableVqe);

int MI_AI_DisableAenc(int ai_dev_id, u32 ai_chn)
{
 u8 *device = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;
 u8 *channel = device + ai_chn * 0x410;
 u32 args[2], context[4], mode, first, end, i;
 int (*wrapper)(void *, u32 *);
 int ret = 0;

 if (!channel[0x342])
  return 0;
 memset(args, 0, sizeof(args));
 args[0] = ai_dev_id;
 args[1] = ai_chn;
 memset(context, 0, sizeof(context));
 wrapper = (void *)MI_DEVICE_WrapperFunction(0x40086910);
 ret = wrapper(context, args);
 if (context[2])
  mutex_unlock((struct mutex *)context[2]);
 if (ret)
  return ret;
 mode = *(u32 *)(device + 0x14);
 if (mode < 2) {
  first = ai_chn;
  end = ai_chn + 1;
 } else {
  first = 0;
  end = mode == 2 ? *(u32 *)(device + 0x24) : 0;
 }
 for (i = first; i < end; i++) {
  u8 *queue = device + 0x3c4 + i * 0x410;
  _MI_AI_QueueDeinit((u32 *)queue);
  if (*(u32 *)(queue + 0x3c)) {
   vfree((void *)*(u32 *)(queue + 0x3c));
   *(u32 *)(queue + 0x3c) = 0;
  }
 }
 channel[0x342] = 0;
 return ret;
}

EXPORT_SYMBOL(MI_AI_DisableAenc);

int MI_AI_EnableAenc(int ai_dev_id, u32 ai_chn)
{
 const char *name = "MI_AI_EnableAenc";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
 u8 *device = ((u8 *)((char *)&mi_ai_data + 0x0)) + ai_dev_id * 0x918;
 u8 *channel = device + ai_chn * 0x410;
 u32 args[2], context[4], mode, width, channels, first, end, i, samples;
 int (*wrapper)(void *, u32 *);
 int ret;

 if (channel[0x341] != 1) {
  if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Dev%d Chn%d Aenc Attr is not set\n\033[0m", name, 0x1386, ai_dev_id, ai_chn);
  return 0xa0042009;
 }
 if (channel[0x38] != 1) {
  if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Dev%d Chn%d is not enabled\n\033[0m", name, 0x138d, ai_dev_id, ai_chn);
  return 0xa0042017;
 }
 if (channel[0x342] == 1)
  return 0;
 mode = *(u32 *)(device + 0x14);
 if (mode == 1)
  channels = 2;
 else if (mode == 0 || mode == 2)
  channels = 1;
 else {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: eSoundmode is illegal = %u.\n\033[0m", name, 0x1398, *(u32 *)(device + 0x14));
  channels = 0;
 }
 width = *(u32 *)(device + 0xc);
 if (width == 0)
  width = 2;
 else if (width == 1)
  width = 4;
 else {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m", name, 0x1399, *(u32 *)(device + 0xc));
  width = 0;
 }
 samples = *(u32 *)(device + 0x1c);
 memset(args, 0, sizeof(args));
 args[0] = ai_dev_id;
 args[1] = ai_chn;
 memset(context, 0, sizeof(context));
 wrapper = (void *)MI_DEVICE_WrapperFunction(0x4008690f);
 ret = wrapper(context, args);
 if (context[2])
  mutex_unlock((struct mutex *)context[2]);
 if (ret)
  return ret;
 mode = *(u32 *)(device + 0x14);
 if (mode < 2) {
  first = ai_chn;
  end = ai_chn + 1;
 } else {
  first = 0;
  end = mode == 2 ? *(u32 *)(device + 0x24) : 0;
 }
 for (i = first; i < end; i++) {
  u8 *queue = device + i * 0x410 + 0x3c4;
  if (*(u32 *)(queue - 0x80) == 2) {
   if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch("_MI_AI_AencInit") || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", "_MI_AI_AencInit", 0x51a);
   ret = 0xa0042006;
   break;
  }
  *(u32 *)(queue + 0x3c) = 0;
  ret = _MI_AI_QueueInit((u32 *)queue, width * samples * 8 * channels);
  if (ret)
   break;
 }
 if (ret) {
  for (i = first; i < end; i++) {
   u8 *queue = device + i * 0x410 + 0x3c4;
   void *buffer = *(void **)(queue + 0x3c);
   if (buffer) {
    vfree(buffer);
    *(u32 *)(queue + 0x3c) = 0;
   }
   _MI_AI_QueueDeinit((u32 *)queue);
  }
  return ret;
 }
 channel[0x342] = 1;
 return 0;
}

EXPORT_SYMBOL(MI_AI_EnableAenc);

int _MI_AI_G726Init(void *arg, int param)
{
 const char *const name = "_MI_AI_G726Init";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/ai_api.c";
 if (param) return 0;
 if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", name, 0x4ff);
 return (int)0xa0042006;
}

u32 MI_AI_IOCLT_MuteChn(u32 context, u32 *args)
{
	int arg1 = (int)args[0];
	int arg2 = (int)args[1];
	u8 mute = *(u8 *)&args[2];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ai_data + 0x2460)));
	*(u32 *)(context + 8) = (u32)&(*(u32 *)((char *)&mi_ai_data + 0x2460));
	return MI_AI_IMPL_MuteChn(arg1, arg2, mute);
}

int MI_AI_IOCLT_SetExtAecChn(void *context, u32 *args)
{
	struct mutex *lock = (struct mutex *)&(*(u32 *)((char *)&mi_ai_data + 0x2460));
	int ai_dev_id = args[0];
	int channel = args[1];
	int ext_channel = args[2];

	mutex_lock(lock);
	*(struct mutex **)((u8 *)context + 8) = lock;
	return MI_AI_IMPL_SetExtAecChn(ai_dev_id, channel, ext_channel);
}

int MI_AI_IOCTL_Deinit(void)
{
	return _MI_AI_DeInit();
}

int MI_AI_IOCTL_Init(void)
{
	return _MI_AI_Init();
}

u32 MI_AI_IOCTL_DisableAed(u32 arg1, u32 *arg2)
{
	u32 ai_dev_id = arg2[0];
	u32 ai_chn = arg2[1];
	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ai_data + 0x2460)));
	*(u32 *)(arg1 + 8) = (u32)&(*(u32 *)((char *)&mi_ai_data + 0x2460));
	return MI_AI_IMPL_DisableAed(ai_dev_id, ai_chn, 0, 0);
}

u32 MI_AI_IOCTL_EnableAed(u32 context, u32 *args)
{
	u32 ai_dev_id = args[0];
	u32 ai_chn = args[1];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ai_data + 0x2460)));
	*(u32 *)(context + 8) = (u32)&(*(u32 *)((char *)&mi_ai_data + 0x2460));
	return MI_AI_IMPL_EnableAed(ai_dev_id, ai_chn, 0, 0);
}

u32 MI_AI_IOCTL_SetAedAttr(u32 context, u32 *args)
{
	u32 ai_dev_id = args[0];
	u32 ai_chn = args[1];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ai_data + 0x2460)));
	*(u32 *)(context + 8) = (u32)&(*(u32 *)((char *)&mi_ai_data + 0x2460));
	return MI_AI_IMPL_SetAedAttr(ai_dev_id, ai_chn, args + 2);
}

u32 MI_AI_IOCLT_SetVqeVolume(u32 arg1, u32 *arg2)
{
	u32 ai_dev_id = arg2[0];
	s8 channel = arg2[1];
	s16 gain = arg2[2];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ai_data + 0x2460)));
	*(u32 *)(arg1 + 8) = (u32)&(*(u32 *)((char *)&mi_ai_data + 0x2460));
	return MI_AI_IMPL_SetVqeVolume(ai_dev_id, channel, gain);
}

u32 MI_AI_IOCTL_DisableAenc(u32 context, u32 *args)
{
	u32 ai_dev_id = args[0];
	u32 ai_chn = args[1];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ai_data + 0x2460)));
	*(u32 *)(context + 8) = (u32)&(*(u32 *)((char *)&mi_ai_data + 0x2460));
	return MI_AI_IMPL_DisableAenc(ai_dev_id, ai_chn);
}

u32 MI_AI_IOCTL_EnableAenc(u32 context, u32 *args)
{
	u32 ai_dev_id = args[0];
	u32 ai_chn = args[1];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ai_data + 0x2460)));
	*(u32 *)(context + 8) = (u32)&(*(u32 *)((char *)&mi_ai_data + 0x2460));
	return MI_AI_IMPL_EnableAenc(ai_dev_id, ai_chn);
}

u32 MI_AI_IOCTL_SetAencAttr(u32 arg1, u32 *arg2)
{
	u32 *lock = &(*(u32 *)((char *)&mi_ai_data + 0x2460));
	u32 arg0 = arg2[0];
	u32 arg3 = arg2[1];
	u32 *attr = &arg2[2];

	mutex_lock((struct mutex *)lock);
	*(u32 *)(arg1 + 8) = (u32)lock;
	return MI_AI_IMPL_SetAencAttr(arg0, arg3, attr);
}

u32 MI_AI_IOCTL_ClrPubAttr(u32 context, const u32 *args)
{
	u32 *lock = &(*(u32 *)((char *)&mi_ai_data + 0x2460));
	u32 arg0 = args[0];

	mutex_lock((struct mutex *)lock);
	*(u32 *)(context + 8) = (u32)lock;
	return MI_AI_IMPL_ClrPubAttr(arg0);
}

u32 MI_AI_IOCTL_DisableVqe(u32 arg1, u32 *arg2)
{
	u32 *lock = &(*(u32 *)((char *)&mi_ai_data + 0x2460));
	u32 arg0 = arg2[0];
	u32 arg3 = arg2[1];

	mutex_lock((struct mutex *)lock);
	*(u32 *)(arg1 + 8) = (u32)lock;
	return MI_AI_IMPL_DisableVqe(arg0, arg3);
}

u32 MI_AI_IOCTL_EnableVqe(u32 context, const u32 *args)
{
	struct mutex *lock = (struct mutex *)&(*(u32 *)((char *)&mi_ai_data + 0x2460));
	u32 device_id = args[0];
	u32 channel = args[1];

	mutex_lock(lock);
	*(u32 *)(context + 8) = (u32)lock;
	return MI_AI_IMPL_EnableVqe(device_id, channel);
}

u32 MI_AI_IOCTL_SetVqeAttr(u32 context, u32 *args)
{
	u32 ai_dev_id = args[0];
	u32 ai_chn = args[1];
	u32 arg3 = args[2];
	u32 arg4 = args[3];
	struct mutex *lock = (struct mutex *)&(*(u32 *)((char *)&mi_ai_data + 0x2460));

	mutex_lock(lock);
	*(u32 *)(context + 8) = (u32)lock;
	return MI_AI_IMPL_SetVqeAttr(ai_dev_id, ai_chn, arg3, arg4, args + 4);
}

u32 MI_AI_IOCTL_DisableReSmp(u32 arg1, u32 *arg2)
{
	u32 *lock = &(*(u32 *)((char *)&mi_ai_data + 0x2460));
	u32 arg0 = arg2[0];
	u32 arg3 = arg2[1];

	mutex_lock((struct mutex *)lock);
	*(u32 *)(arg1 + 8) = (u32)lock;
	return MI_AI_IMPL_DisableReSmp(arg0, arg3);
}

u32 MI_AI_IOCTL_EnableReSmp(u32 context, u32 *args)
{
	u32 ai_dev_id = args[0];
	u32 ai_chn = args[1];
	u32 sample_rate = args[2];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ai_data + 0x2460)));
	*(u32 *)(context + 8) = (u32)&(*(u32 *)((char *)&mi_ai_data + 0x2460));
	return MI_AI_IMPL_EnableReSmp(ai_dev_id, ai_chn, sample_rate);
}

u32 MI_AI_IOCTL_GetChnParam(u32 arg1, u32 *arg2)
{
	u32 *lock = &(*(u32 *)((char *)&mi_ai_data + 0x2460));
	u32 arg0 = arg2[0];
	u32 arg3 = arg2[1];
	u32 *attr = &arg2[2];

	mutex_lock((struct mutex *)lock);
	*(u32 *)(arg1 + 8) = (u32)lock;
	return MI_AI_IMPL_GetChnParam(arg0, arg3, attr);
}

int MI_AI_IOCTL_SetChnParam(u32 arg1, u32 *arg2)
{
    u32 *lock = &(*(u32 *)((char *)&mi_ai_data + 0x2460));
    u32 arg0 = arg2[0];
    u32 arg3 = arg2[1];

    mutex_lock((struct mutex *)lock);
    *(u32 *)(arg1 + 8) = (u32)lock;
    return MI_AI_IMPL_SetChnParam(arg0, arg3, arg2 + 2);
}

u32 MI_AI_IOCTL_DisableChn(u32 arg1, const u32 *arg2)
{
	u32 *lock = &(*(u32 *)((char *)&mi_ai_data + 0x2460));
	u32 arg0 = arg2[0];
	u32 arg3 = arg2[1];

	mutex_lock((struct mutex *)lock);
	*(u32 *)(arg1 + 8) = (u32)lock;
	return MI_AI_IMPL_DisableChn(arg0, arg3);
}

u32 MI_AI_IOCTL_EnableChn(u32 context, u32 *args)
{
	u32 ai_dev_id = args[0];
	u32 ai_chn = args[1];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ai_data + 0x2460)));
	*(u32 *)(context + 8) = (u32)&(*(u32 *)((char *)&mi_ai_data + 0x2460));
	return MI_AI_IMPL_EnableChn(ai_dev_id, ai_chn);
}

int MI_AI_IOCTL_Disable(u32 context, u32 *args)
{
	u32 ai_dev_id = args[0];

	mutex_lock((struct mutex *)&(*(u32 *)((char *)&mi_ai_data + 0x2460)));
	*(u32 *)(context + 8) = (u32)&(*(u32 *)((char *)&mi_ai_data + 0x2460));
	return MI_AI_IMPL_Disable(ai_dev_id);
}

u32 MI_AI_IOCTL_Enable(u32 context, const u32 *args)
{
	u32 *lock = &(*(u32 *)((char *)&mi_ai_data + 0x2460));
	u32 arg0 = args[0];

	mutex_lock((struct mutex *)lock);
	*(u32 *)(context + 8) = (u32)lock;
	return MI_AI_IMPL_Enable(arg0);
}

u32 MI_AI_IOCTL_GetPubAttr(u32 context, u32 *args)
{
	u32 *lock = &(*(u32 *)((char *)&mi_ai_data + 0x2460));
	u32 arg0 = args[0];

	mutex_lock((struct mutex *)lock);
	*(u32 *)(context + 8) = (u32)lock;
	return MI_AI_IMPL_GetPubAttr(arg0, args + 1);
}

u32 MI_AI_IOCTL_SetPubAttr(u32 context, u32 *args)
{
	u32 *lock = &(*(u32 *)((char *)&mi_ai_data + 0x2460));
	u32 arg0 = args[0];

	mutex_lock((struct mutex *)lock);
	*(u32 *)(context + 8) = (u32)lock;
	return MI_AI_IMPL_SetPubAttr(arg0, args + 1);
}

int mi_ai_process_exit(const u32 *client)
{
	MI_COMMON_Print("client [%d] disconnected, module:%s\n", (int)client[1],
			*(const char **)(client[0] + 0xc));
	return _MI_AI_DeInit();
}

int mi_ai_process_init(const u32 *client)
{
	MI_COMMON_Print("client [%d] connected, module:%s\n", (int)client[1],
		       *(const char **)(client[0] + 0xc));
	return _MI_AI_Init();
}

u32 MI_DEVICE_WrapperFunction(u32 command)
{
    u8 index = command;

    if (index < 0x19)
        return *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_ai_data + 0x2460)) + 0x24 + index * sizeof(u32));
    return 0;
}

u32 MI_DEVICE_GetDebugLevel(void)
{
	return *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_ai_data + 0x2460)) + 0x88);
}

int MI_DEVICE_IsDebugFileMatch(const char *file_name)
{
    const char *configured = (const char *)&(*(u32 *)((char *)mi_ai_bss + 0x0));
    const char *base;

    if (!*configured)
        return 0;
    base = strrchr(file_name, '/');
    if (base)
        file_name = base + 1;
    return strstr(configured, file_name) != NULL;
}

int MI_DEVICE_IsDebugFuncMatch(const char *func_name)
{
	char *debug_functions = (char *)&(*(u32 *)((char *)mi_ai_bss + 0x100));

	if (!*debug_functions)
		return 0;
	return strstr(debug_functions, func_name) != NULL;
}

struct mi_device *MI_DEVICE_Instance(void)
{
	return (struct mi_device *)&(*(u32 *)((char *)&mi_ai_data + 0x24ec));
}

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
{
	return *(struct proc_dir_entry **)((u8 *)&(*(u32 *)((char *)&mi_ai_data + 0x2460)) + 0x94);
}

int _MI_AI_IMPL_OnDumpInputPortAttr(void)
{
	return 0;
}

int _MI_AI_IMPL_OnDumpOutputPortAttr(void)
{
	return 0;
}

u32 _MI_AI_DequeueOutputTask(void)
{
    return 1;
}

u32 _MI_AI_CheckOutputTaskStatus(void)
{
    return 1;
}

s32 _MI_AI_BarrierAsyncOutputTask(void)
{
	return 0;
}

u32 _MI_AI_IMPL_DisableChn(u32 ai_dev_id, u32 ai_chn)
{
 const char *func_name = "_MI_AI_IMPL_DisableChn";
 const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
 u8 *dev, *channel;
 if (ai_dev_id > 3) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", func_name, 0x77e, ai_dev_id);
  return 0xa0042001;
 }
 if (ai_chn > 1) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aichn is invalid! Aichn = %u.\n\033[0m", func_name, 0x77f, ai_chn);
  return 0xa0042002;
 }
 dev = ((u8 *)((char *)mi_ai_bss + 0x210)) + ai_dev_id * 0x568;
 channel = dev + ai_chn * 0x218;
 if (channel[0x38]) {
  channel[0x38] = 0;
  channel[0x39] = 0;
  mi_sys_DisableChannel(*(void **)(dev + 0x48c), ai_chn);
  mi_sys_DisableOutputPort(*(int **)(dev + 0x48c), ai_chn, 0, 0);
 }
 return 0;
}

int _MI_AI_IMPL_Disable(u32 dev_id)
{
 const char *const name = "_MI_AI_IMPL_Disable";
 const char *const destroy = "_MI_AI_DestroyDevice";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
 u8 *dev, *dump;
 struct mutex *lock;
 u32 low, high;
 int ret = 0;
 if (dev_id > 3) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", name, 0x73e, dev_id);
  return (int)0xa0042001;
 }
 dev = ((u8 *)((char *)mi_ai_bss + 0x210)) + dev_id * 0x568;
 if (!dev[0]) return 0;
 if (dev[0x38] == 1 || dev[0x250] == 1) return (int)0xa0042012;
 lock = (struct mutex *)(dev + 0x534);
 mutex_lock(lock);
 if (dev[0x530] == 1) MHAL_AUDIO_StopPcmIn((u16)dev_id);
 MHAL_AUDIO_ClosePcmIn((u16)dev_id);
 dev[0x530] = 0;
 mutex_unlock(lock);
 if (dev[0]) {
  del_timer((struct timer_list *)(dev + 0x4a8));
  del_timer((struct timer_list *)(dev + 0x4d0));
  del_timer((struct timer_list *)(dev + 0x4f8));
  mi_sys_UnVmap(*(void **)(dev + 0x478));
  low = *(u32 *)(dev + 0x470); high = *(u32 *)(dev + 0x474);
  mi_sys_PrivateDevChnHeapFree(4, 0, 0, high, low, high);
  if (*(void **)(dev + 0x480)) kfree(*(void **)(dev + 0x480));
  ret = mi_sys_UnRegisterDev(*(void **)(dev + 0x48c));
  if (ret) {
   if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(destroy) || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: MI AI device %d failed to unregister dev.\n\033[0m", destroy, 0x5f7, dev_id);
   if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Dev%d DestroyDevice failed\n\033[0m", name, 0x75e, dev_id);
  }
 }
 if (!ret) dev[0] = 0;
 dump = ((u8 *)((char *)mi_ai_bss + 0x17b8)) + dev_id * 0x14;
 if (*dump) {
  if (*(struct file **)(dump + 4)) filp_close(*(struct file **)(dump + 4), NULL);
  if (*(struct file **)(dump + 8)) filp_close(*(struct file **)(dump + 8), NULL);
  *(u32 *)(dump - 4) = 0; *(u32 *)(dump - 8) = 0; *dump = 0;
 }
 dev[0x494] = 0; *(u32 *)(dev + 0x498) = 0; *(u32 *)(dev + 0x49c) = 0;
 return ret;
}

void mi_ai_timer_func(unsigned long data)
{
	struct timer_list *timer = (struct timer_list *)data;
	u8 *timer_slot = (u8 *)data;
	unsigned long first_timer;
	u8 *device;
	u64 now_pts, period_us, delay_ms;
	u64 *device_sequence, *timer_sequence;
	unsigned long now_jiffies;

	mi_sys_GetCurPts(&now_pts);
	if (!timer)
		BUG();

	/* Each timer slot stores its index after the timer and sequence. */
	first_timer = data - *(u32 *)(timer_slot + 0x20) * 0x28;
	device = (u8 *)(first_timer - 0x4a8);
	if (!first_timer || !device)
		BUG();
	if (!device[1] || !device[0])
		return;

	device_sequence = (u64 *)(device + 0x528);
	timer_sequence = (u64 *)(timer_slot + 0x18);
	if (*device_sequence == *timer_sequence) {
		++*device_sequence;
		mi_sys_NotifyWakeupISREvent(*(int **)(device + 0x48c), 0);
		*(u64 *)(device + 0x520) = now_pts;
	}

	now_jiffies = jiffies;
	period_us = div_u64(*(u64 *)(device + 0x560), 1000);
	/* Preserve the unsigned wrap if the callback is past its deadline. */
	delay_ms = div_u64(period_us - now_pts + *(u64 *)(device + 0x520),
			   1000);
	mod_timer(timer, now_jiffies + msecs_to_jiffies((unsigned int)delay_ms));
	*timer_sequence = *device_sequence;
}

u32 _MI_AI_CreateDevice(u32 ai_dev_id)
{
	const char *const func_name = "_MI_AI_CreateDevice";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
	u32 dev_info[0x1ac / sizeof(u32)];
	void *proc_ops[5];
	struct proc_dir_entry *dir;
	u8 *device;
	void *handle;
	u64 *dma_phys;
	u32 bit_width, sample_bytes, dma_size;

	if (ai_dev_id >= 4) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m",
						 func_name, 0x586, ai_dev_id);
		return 0xa0042001;
	}

	device = ((u8 *)((char *)mi_ai_bss + 0x210)) + ai_dev_id * 0x568;
	if (device[0] == 1)
		return 0;

	bit_width = *(u32 *)(device + 0xc);
	switch (bit_width) {
	case 0:
		sample_bytes = 2;
		break;
	case 1:
		sample_bytes = 4;
		break;
	default:
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m",
						 func_name, 0x58d, *(u32 *)(device + 0xc));
		sample_bytes = 0;
		break;
	}

	memset(dev_info, 0, sizeof(dev_info));
	dev_info[0] = 4;
	dev_info[1] = ai_dev_id;
	dev_info[3] = 1;
	dev_info[4] = 2;
	dev_info[5] = 1;
	dev_info[12] = (u32)_MI_AI_EnqueueAsyncOutputTask;
	dev_info[13] = (u32)_MI_AI_BarrierAsyncOutputTask;
	dev_info[16] = (u32)_MI_AI_CheckOutputTaskStatus;
	dev_info[17] = (u32)_MI_AI_DequeueOutputTask;
	dev_info[18] = (u32)_MI_AI_OnPollingAsyncOutputTaskConfig;
	dev_info[29] = 1;

	memset(proc_ops, 0, sizeof(proc_ops));
	proc_ops[0] = _MI_AI_IMPL_OnDumpDevAttr;
	proc_ops[1] = _MI_AI_IMPL_OnDumpChannelAttr;
	proc_ops[2] = _MI_AI_IMPL_OnDumpInputPortAttr;
	proc_ops[3] = _MI_AI_IMPL_OnDumpOutputPortAttr;
	proc_ops[4] = _MI_AI_IMPL_OnHelp;

	dir = MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir());
	handle = mi_sys_RegisterDev(dev_info, device, proc_ops, dir);
	*(void **)(device + 0x48c) = handle;
	if (!handle && (MI_DEVICE_GetDebugLevel() ||
			MI_DEVICE_IsDebugFuncMatch(func_name) ||
			MI_DEVICE_IsDebugFileMatch(file_name)))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: MI AI device %d failed to register dev.\n\033[0m",
					 func_name, 0x5b7, (int)ai_dev_id);

	/* The stock path continues with command registration even for a NULL handle. */
	mi_sys_RegistCommand((u32)"dump", 2, (u32)_MI_AI_ProcDumpPcm, (int)handle);
	dma_phys = (u64 *)(device + 0x470);
	dma_size = (*(u32 *)(device + 0x24) * *(u32 *)(device + 8) * 2 * sample_bytes & ~7U) + 8;
	*(u32 *)(device + 0x47c) = dma_size;
	mi_sys_PrivateDevChnHeapAlloc(4, 0, 0, "ai-dma", dma_size, dma_phys, 0);
	*(void **)(device + 0x478) = mi_sys_Vmap(*dma_phys, dma_size, 0);

	if (MI_DEVICE_GetDebugLevel() > 1 ||
	    MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name)) {
		u64 phys = *dma_phys;
		void *virt = *(void **)(device + 0x478);

		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: ai mma buffer addr, phy addr[%llu] vir addr[%p], phy[%llu] vir[%d].\n\033[0m",
					 func_name, 0x5cc, phys, virt, phys & 7,
					 (int)((unsigned long)virt & 7));
	}
	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", func_name, 0x5cd);
	return 0;
}

int _MI_AI_ProcDumpPcm(int (*print)(void *, void *, const char *, ...), void *context,
                       u32 arg3, unsigned int argc, char **argv, u8 *device)
{
 int dev = *(int *)(device + 4), id = *(int *)(device + 8);
 u8 *dump = ((u8 *)((char *)mi_ai_bss + 0x17b8)) + dev * 0x14;
 unsigned int ch;
 char path[64];
 struct file **files = (struct file **)(dump + 4);
 memset(path, 0, sizeof(path));
 if (!print) {
  printk("[%s][%s][%d]Case %s BUG ON!!!\n", "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c", "_MI_AI_ProcDumpPcm", 0x230, "handle.OnPrintOut == NULL");
  BUG();
 }
 if (((u8 *)((char *)mi_ai_bss + 0x210))[dev * 0x568] != 1) {
  print(print, context, "MI_AI Dev%d is not enable. \n", dev);
  return 0xa0042017;
 }
 if (argc < 3) {
  print(print, context, "Unsupport command \n", argc);
  goto usage;
 }
 if (!strncmp(argv[2], "ON", 2)) {
  if (*dump == 1) {
   print(print, context, "MI_AI Dev%d dump is running. \n", dev);
   return 0;
  }
  for (ch = 0; ch < 2; ch++) {
   u32 mode = *(u32 *)(device + 0x14);
   if ((device[0x38 + ch * 0x218] && mode < 2) ||
       (mode == 2 && device[0x38] && ch < *(u32 *)(device + 0x24))) {
    char *dir = argv[1];
    /* Vendor bug, fixed: a path longer than the buffer overran the stack. */
    snprintf(path, sizeof(path), dir[strlen(dir) - 1] == '/' ? "%sDev%d_Chn%d_%d.pcm" : "%s/Dev%d_Chn%d_%d.pcm", dir, dev, ch, id);
    print(print, context, "File:%s\n", path);
    files[ch] = filp_open(path, 0x42, 0x1a4);
    if (IS_ERR(files[ch])) {
     print(print, context, "Open Failed:%s\n", path);
     return 0xa0042003;
    }
   }
  }
  *dump = 1;
  return 0;
 }
 if (!strncmp(argv[2], "OFF", 3)) {
  if (!*dump) {
   print(print, context, "MI_AI Dev%d dump is not running. \n", dev);
   return 0;
  }
  for (ch = 0; ch < 2; ch++) {
   u32 mode = *(u32 *)(device + 0x14);
   if ((device[0x38 + ch * 0x218] && mode < 2) ||
       (mode == 2 && device[0x38] && ch < *(u32 *)(device + 0x24)))
    filp_close(files[ch], NULL);
  }
  *(u32 *)(dump - 4) = 0;
  *(u32 *)(dump - 8) = 0;
  *dump = 0;
  return 0;
 }
usage:
 print(print, context, "dump [Path] [ON/OFF] ; Dump pcm data .\n");
 return 0xa0042008;
}

int _MI_AI_IMPL_OnDumpChannelAttr(int (*print)(void *, void *, const char *, ...),
				 void *context, u32 dev, u8 *attr)
{
	u32 channel_snapshot[0x218 / sizeof(u32)];
	u32 vqe_snapshot[0x1a8 / sizeof(u32)];
	const u8 *vqe = (const u8 *)vqe_snapshot;
	char speed_name[15], encoder_name[15], sensitivity_name[15];
	int ai_dev = *(s32 *)(attr + 4);
	int input_sample_rate = *(s32 *)(attr + 8);
	unsigned int channel, i;

	memset(speed_name, 0, sizeof(speed_name));
	memset(encoder_name, 0, sizeof(encoder_name));
	memset(sensitivity_name, 0, sizeof(sensitivity_name));

	for (channel = 0; channel < 2; channel++, attr += 0x218) {
		const char *name;
		int ai_chn, output_sample_rate, volume, read_frame_count;
		int hpf_mode, hpf_frequency, anr_mode, anr_intensity, anr_smooth;
		int anr_speed, eq_mode, agc_mode, attack_time, release_time;
		int drop_gain_max, gain_init, gain_min, gain_max;
		int noise_gate_attenuation, noise_gate, target_level;
		int aec_delay_samples, encoder_type, g726_bitrate;
		int sensitivity, operating_point, vad_threshold, lsd_threshold;
		u8 resample, mute, vqe_enabled, hpf_enabled, aec_enabled;
		u8 anr_enabled, agc_enabled, eq_enabled, aec_noise;
		u8 encoder_enabled, aed_enabled, aed_nr;

		memcpy(channel_snapshot, attr + 0x38, sizeof(channel_snapshot));
		ai_chn = *(s32 *)(attr + 0x3c);
		resample = attr[0x50];
		output_sample_rate = *(s32 *)(attr + 0x54);
		volume = *(s32 *)(attr + 0x58);
		vqe_enabled = attr[0x5c];
		hpf_enabled = attr[0x60];
		aec_enabled = attr[0x61];
		anr_enabled = attr[0x62];
		agc_enabled = attr[0x63];
		eq_enabled = attr[0x64];
		hpf_mode = *(s32 *)(attr + 0x70);
		hpf_frequency = *(s32 *)(attr + 0x74);
		aec_noise = attr[0x78];
		aec_delay_samples = *(s16 *)(attr + 0x7a);
		anr_mode = *(s32 *)(attr + 0xb4);
		anr_intensity = *(s32 *)(attr + 0xb8);
		anr_smooth = *(s32 *)(attr + 0xbc);
		anr_speed = *(s32 *)(attr + 0xc0);
		agc_mode = *(s32 *)(attr + 0xc4);
		gain_max = *(s32 *)(attr + 0xc8);
		gain_min = *(s32 *)(attr + 0xcc);
		gain_init = *(s32 *)(attr + 0xd0);
		drop_gain_max = *(s32 *)(attr + 0xd4);
		attack_time = *(s32 *)(attr + 0xd8);
		release_time = *(s32 *)(attr + 0xdc);
		target_level = *(s32 *)(attr + 0xf4);
		noise_gate = *(s32 *)(attr + 0xf8);
		noise_gate_attenuation = *(s32 *)(attr + 0xfc);
		eq_mode = *(s32 *)(attr + 0x100);
		read_frame_count = *(s32 *)(attr + 0x208);
		encoder_enabled = attr[0x20d];
		encoder_type = *(s32 *)(attr + 0x210);
		g726_bitrate = *(s32 *)(attr + 0x21c);
		aed_enabled = attr[0x221];
		aed_nr = attr[0x224];
		sensitivity = *(s32 *)(attr + 0x228);
		operating_point = *(s32 *)(attr + 0x22c);
		vad_threshold = *(s32 *)(attr + 0x230);
		lsd_threshold = *(s32 *)(attr + 0x234);
		mute = attr[0x249];

		if (attr[0x38] != 1)
			continue;

		/* The VQE tables are printed from the channel snapshot. */
		memcpy(vqe_snapshot, (const u8 *)channel_snapshot + 0x28,
		       sizeof(vqe_snapshot));

		print(print, context,
		      "-----Start AI CHN%d STATUS------------------------------------------------------------\n",
		      ai_chn);
		print(print, context,
		      "AiDev  AiChn  bReSmp  InSampR  OutSampR  Volume  ReadFrmCnt  bMute\n");
		print(print, context, "%5d  %5d  %6d  %7d  %8d  %6d  %10d  %5d\n",
		      ai_dev, ai_chn, resample, input_sample_rate,
		      output_sample_rate, volume, read_frame_count, mute);
		print(print, context,
		      "-----AI CHN%d VQE STATUS--------------------------------------------------------------\n",
		      ai_chn);
		print(print, context, "AiDev  AiChn  bVqe\n");
		print(print, context, "%5d  %5d  %4d\n", ai_dev, ai_chn, vqe_enabled);

		switch (anr_speed) {
		case 0:
			name = "speed-low";
			break;
		case 1:
			name = "speed-mid";
			break;
		case 2:
			name = "speed-high";
			break;
		default:
			name = "speed-notset";
			break;
		}
		strcpy(speed_name, name);

		name = "aenc-notset";
		if (encoder_type == 0) {
			name = "g711a";
		} else if (encoder_type == 1) {
			name = "g711u";
		} else if (encoder_type == 2) {
			switch (g726_bitrate) {
			case 0:
				name = "g726_16";
				break;
			case 1:
				name = "g726_24";
				break;
			case 2:
				name = "g726_32";
				break;
			case 3:
				name = "g726_40";
				break;
			}
		}
		strcpy(encoder_name, name);

		print(print, context,
		      "-----AI CHN%d ANR STATUS------------------------------------------------------\n",
		      ai_chn);
		print(print, context,
		      "AiDev  AiChn  bAnr  AlgorithmMode       Speed  Intensity  SmoothLevel\n");
		print(print, context, "%5d  %5d  %4d  %13d  %10s  %9d  %11d\n",
		      ai_dev, ai_chn, anr_enabled, anr_mode, speed_name,
		      anr_intensity, anr_smooth);
		print(print, context,
		      "-----AI CHN%d Eq TATUS------------------------------------------------------\n",
		      ai_chn);
		print(print, context, "AiDev  AiChn  bEq  AlgorithmMode\n");
		print(print, context, "%5d  %5d  %3d  %13d\n",
		      ai_dev, ai_chn, eq_enabled, eq_mode);
		print(print, context, "EqGainDb:");
		for (i = 0; i < 129; i++) {
			if (i && i % 10 == 0)
				print(print, context, "\n");
			print(print, context, "%5d  ", ((const s16 *)(vqe + 0xa4))[i]);
		}
		print(print, context, "\n");

		print(print, context,
		      "-----AI CHN%d Hpf STATUS-------------------------------------------------------\n",
		      ai_chn);
		print(print, context, "AiDev  AiChn  bHpf  AlgorithmMode  HpfFreq  \n");
		print(print, context, "%5d  %5d  %4d  %13d  %7d  \n",
		      ai_dev, ai_chn, hpf_enabled, hpf_mode, hpf_frequency);
		print(print, context,
		      "-----AI CHN%d Agc STATUS------------------------------------------------------\n",
		      ai_chn);
		print(print, context,
		      "AiDev  AiChn  bAgc  AlgorithmMode  AttackTime  ReleaseTime  DropGainMax  \n");
		print(print, context, "%5d  %5d  %4d  %13d  %10d  %11d  %11d   \n",
		      ai_dev, ai_chn, agc_enabled, agc_mode, attack_time,
		      release_time, drop_gain_max);
		print(print, context, "Input Compression ratio:\n");
		for (i = 0; i < 5; i++)
			print(print, context, "%5d  ", ((const s16 *)(vqe + 0x80))[i]);
		print(print, context, "\n");
		print(print, context, "Output Compression ratio:\n");
		for (i = 0; i < 5; i++)
			print(print, context, "%5d  ", ((const s16 *)(vqe + 0x8a))[i]);
		print(print, context, "\n");
		print(print, context,
		      "GainInit  GainMin  GainMax  NoiseGateAttenuationDb  NoiseGateDb  TargetLevelDb  \n");
		print(print, context, "%8d  %7d  %7d  %22d  %11d  %13d  \n",
		      gain_init, gain_min, gain_max, noise_gate_attenuation,
		      noise_gate, target_level);

		print(print, context,
		      "-----AI CHN%d AEC STATUS-------------------------------------------------------\n",
		      ai_chn);
		print(print, context, "AiDev  AiChn  bAec  bNoise  DelaySample\n");
		print(print, context, "%5d  %5d  %4d  %6d  %11d\n",
		      ai_dev, ai_chn, aec_enabled, aec_noise, aec_delay_samples);
		print(print, context, "Aec freq:");
		for (i = 0; i < 6; i++)
			print(print, context, "%4d", ((const s32 *)(vqe + 0x1c))[i]);
		print(print, context, "\n");
		print(print, context, "Aec Intensity:");
		for (i = 0; i < 7; i++)
			print(print, context, "%4d", ((const s32 *)(vqe + 0x34))[i]);
		print(print, context, "\n");

		print(print, context,
		      "-----AI CHN%d Aenc STATUS------------------------------------------------------\n",
		      ai_chn);
		print(print, context, "AiDev  AiChn  bAenc  AencType\n");
		print(print, context, "%5d  %5d  %5d  %8s\n",
		      ai_dev, ai_chn, encoder_enabled, encoder_name);

		switch (sensitivity) {
		case 0:
			name = "sen-low";
			break;
		case 1:
			name = "sen-mid";
			break;
		case 2:
			name = "sen-high";
			break;
		default:
			name = "sen-notset";
			break;
		}
		strcpy(sensitivity_name, name);
		print(print, context,
		      "-----AI CHN%d Aed STATUS------------------------------------------------------\n",
		      ai_chn);
		print(print, context,
		      "AiDev  AiChn  bAed  EnableNr  Sensitivity  OperatingPoint  VadThresholdDb  LsdThresholdDb  \n");
		print(print, context, "%5d  %5d  %4d  %8d  %11s  %14d  %14d  %14d  \n",
		      ai_dev, ai_chn, aed_enabled, aed_nr, sensitivity_name,
		      operating_point, vad_threshold, lsd_threshold);
		print(print, context,
		      "-----End AI Chn%d STATUS-------------------------------------------------------------\n\n",
		      ai_chn);
	}

	return 0;
}

int _MI_AI_IMPL_OnDumpDevAttr(int (*print)(void *, void *, const char *, ...),
			     void *context, u32 dev, u8 *attr)
{
	char work_mode[15], bit_width[15], sound_mode[15], i2s_fmt[15], mclk[15];
	const char *name;
	u32 sample_rate = *(u32 *)(attr + 8);
	u32 points = *(u32 *)(attr + 0x1c);
	u32 value, total = 0;
	u8 sync;

	memset(work_mode, 0, sizeof(work_mode));
	memset(bit_width, 0, sizeof(bit_width));
	memset(sound_mode, 0, sizeof(sound_mode));
	memset(i2s_fmt, 0, sizeof(i2s_fmt));
	memset(mclk, 0, sizeof(mclk));
	value = *(u32 *)(attr + 0x10);
	name = value == 0 ? "i2s-mas" : value == 1 ? "i2s-sla" : value == 2 ? "tdm-mas" : "not-set";
	strcpy(work_mode, name);
	value = *(u32 *)(attr + 0xc);
	name = value == 0 ? "16bit" : value == 1 ? "24bit" : "not-set";
	strcpy(bit_width, name);
	value = *(u32 *)(attr + 0x14);
	name = value == 0 ? "mono" : value == 1 ? "stereo" : value == 2 ? "queue" : "not-set";
	strcpy(sound_mode, name);
	if (attr[0x38])
		total = *(u32 *)(attr + 0x208);
	if (attr[0x250])
		total += *(u32 *)(attr + 0x420);
	value = *(u32 *)(attr + 0x28);
	name = value == 0 ? "I2S-MSB" : value == 1 ? "LEFT-MSB" : "not-set";
	strcpy(i2s_fmt, name);
	switch (*(u32 *)(attr + 0x2c)) {
	case 0: name = "disable"; break;
	case 1: name = "12.228M"; break;
	case 2: name = "16.384M"; break;
	case 3: name = "18.432M"; break;
	case 4: name = "24.576M"; break;
	default: name = "not-set"; break;
	}
	strcpy(mclk, name);
	sync = attr[0x30];
	print(print, context, "\n======================================Private AI%d Info ======================================\n", dev);
	print(print, context, "-----Start AI Dev%d Attr---------------------------------------------------------------\n", dev);
	print(print, context, "AiDev  WorkMode  SampR  BitWidth  SondMod  PtNumPerFrm  TotalReadFrmCnt\n");
	print(print, context, "%5d  %8s  %5d  %8s  %7s  %11d  %15d\n", dev, work_mode, sample_rate, bit_width, sound_mode, points, total);
	print(print, context, "I2sMclk    I2sFmt  bI2sSync\n");
	print(print, context, "%7s  %8s  %8d\n", mclk, i2s_fmt, sync);
	print(print, context, "\n");
	return 0;
}

int _MI_AI_OnPollingAsyncOutputTaskConfig(u32 arg1, u32 *task, u32 arg3, u8 *device)
{
	const char *const name = "_MI_AI_OnPollingAsyncOutputTaskConfig";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
	u32 channels = READ_ONCE(*(u32 *)(device + 0x24));
	u32 samples_per_frame = READ_ONCE(*(u32 *)(device + 0x1c));
	u32 bit_width = READ_ONCE(*(u32 *)(device + 0xc));
	void *buffer = READ_ONCE(*(void **)(device + 0x480));
	struct mutex *lock = (struct mutex *)(device + 0x534);
	u32 *next_channel = (u32 *)(device + 0x490);
	u32 *channel_buffer_size = (u32 *)(device + 0x558);
	u32 sample_bytes, channel, device_id, sound_mode;
	u32 stride, read_size, available = 0;
	u8 *channel_state, *dump_state;
	int actual_size;

	if (bit_width == 0) {
		sample_bytes = 2;
	} else if (bit_width == 1) {
		sample_bytes = 4;
	} else {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m",
				name, 0x48f, bit_width);
		sample_bytes = 0;
		OPTIMIZER_HIDE_VAR(sample_bytes);
	}

	if (!device[1] || !device[0])
		return 0x1c;

	channel = *next_channel;
	if (channel > 1) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: The processing channel currently[%d] error.\n\033[0m",
				name, 0x49d, (int)channel);
		return 0x1c;
	}

	if (channel == 0 && !device[0x494]) {
		mutex_lock(lock);
		if (!device[0x530]) {
			int ret = MHAL_AUDIO_StartPcmIn(*(u16 *)(device + 4));

			if (!ret) {
				device[0x530] = 1;
				device[0x494] = 1;
			} else {
				device[0x530] = 0;
				if (MI_DEVICE_GetDebugLevel() ||
				    MI_DEVICE_IsDebugFuncMatch(name) ||
				    MI_DEVICE_IsDebugFileMatch(file))
					MI_SYS_LOG_IMPL_PrintLog(
						"\033[1;31m[MI ERR ]: %s[%d]: Start Pcm In error num:%d.\n\033[0m",
						name, 0x4af, ret);
			}
		}
		mutex_unlock(lock);
		if (!device[0x530])
			return 0x1c;
	}

	mutex_lock(lock);
	if (!device[0x530]) {
		mutex_unlock(lock);
		return 0x1c;
	}
	mutex_unlock(lock);
	if (channel != 0)
		goto configure_task;

	stride = channels * sample_bytes;
	read_size = samples_per_frame * stride;
	device_id = *(u32 *)(device + 4);
	if (device_id != 2) {
		stride *= 2;
		read_size *= 2;
	}
	_MI_AI_CHECK_XRUN((u16)device_id, file);
	if (MHAL_AUDIO_GetPcmInCurrDataLen(*(u16 *)(device + 4), &available) ||
	    available == 0) {
		*channel_buffer_size = 0;
		_MI_AI_CHECK_XRUN(*(u16 *)(device + 4), file);
		return 0x1c;
	}
	if (available < read_size + stride)
		goto reset_channel;

	if (device[0x494]) {
		u32 aec_channels = 0;
		u64 pts, delay;

		if (*(u32 *)(device + 4) != 2)
			aec_channels = *(u32 *)(device + 0x24) == 1 ? 1 : 2;
		mi_sys_GetCurPts(&pts);
		/* The stock object uses ARM EABI division for these three quotients. */
		delay = (u64)(available - read_size) * 1000000;
		delay /= sample_bytes;
		delay /= channels + aec_channels;
		delay /= *(u32 *)(device + 8);
		*(u64 *)(device + 0x498) = pts - delay;
	}

	mutex_lock(lock);
	if (device[0x530])
		_MI_AI_CHECK_XRUN(*(u16 *)(device + 4), file);

	if (!device[0x530]) {
		actual_size = 0;
		device[0x4a0] = 0;
	} else {
		actual_size = MHAL_AUDIO_ReadDataIn(*(u16 *)(device + 4),
						    buffer, read_size, 1);
		if (actual_size <= 0) {
			_MI_AI_CHECK_XRUN(*(u16 *)(device + 4), file);
			device[0x4a0] = 0;
			if (MI_DEVICE_GetDebugLevel() >= 2 ||
			    MI_DEVICE_IsDebugFuncMatch(name) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog(
					"\033[1;33m[MI WRN ]: %s[%d]: s32ReadActualSize = %d.\n\033[0m",
					name, 0x514, actual_size);
		} else {
			device[0x4a0] = 1;
			if ((u32)actual_size != read_size &&
			    (MI_DEVICE_GetDebugLevel() >= 2 ||
			     MI_DEVICE_IsDebugFuncMatch(name) ||
			     MI_DEVICE_IsDebugFileMatch(file)))
				MI_SYS_LOG_IMPL_PrintLog(
					"\033[1;33m[MI WRN ]: %s[%d]: s32ReadActualSize:%d, s32ReadChnDataActualSize:%d.\n\033[0m",
					name, 0x50d, actual_size, (int)read_size);
		}
	}
	mutex_unlock(lock);
	if (!device[0x4a0])
		goto reset_channel;

	device_id = READ_ONCE(*(u32 *)(device + 4));
	dump_state = ((u8 *)((char *)mi_ai_bss + 0x1308)) + device_id * 0x14;
	if (dump_state[0x4b0] == 1) {
		u32 count;

		++*(u32 *)(dump_state + 0x4ac);
		device_id = READ_ONCE(*(u32 *)(device + 4));
		if (device_id == 2) {
			*(u32 *)(((u8 *)((char *)mi_ai_bss + 0x1308)) + 0x4d0) += (u32)actual_size / channels;
		} else {
			dump_state = ((u8 *)((char *)mi_ai_bss + 0x1308)) + device_id * 0x14;
			*(u32 *)(dump_state + 0x4a8) += (u32)actual_size / (channels * 2);
		}
		device_id = READ_ONCE(*(u32 *)(device + 4));
		dump_state = ((u8 *)((char *)mi_ai_bss + 0x1308)) + device_id * 0x14;
		count = *(u32 *)(dump_state + 0x4ac);
		if (count % 100 == 0)
			printk("MI AI Dump, Count:%d, TotalSize:%d\n",
			       (int)count, *(int *)(dump_state + 0x4a8));
	}

	sound_mode = READ_ONCE(*(u32 *)(device + 0x14));
	if (sound_mode < 2) {
		*channel_buffer_size = (u32)actual_size / channels;
	} else if (sound_mode == 2) {
		device_id = *(u32 *)(device + 4);
		if (device_id == 2) {
			*channel_buffer_size = actual_size;
		} else {
			u8 *device_state = ((u8 *)((char *)mi_ai_bss + 0x210)) + device_id * 0x568;
			u32 aec_channels = *(u32 *)(device_state + 0x24) == 1 ? 1 : 2;

			*channel_buffer_size = (channels + aec_channels) *
					       ((u32)actual_size / (channels * 2));
		}
	}

configure_task:
	sound_mode = READ_ONCE(*(u32 *)(device + 0x14));
	if (sound_mode < 2) {
		u32 next = *next_channel + 1;

		*next_channel = next;
		if (next == *(u32 *)(device + 0x24))
			*next_channel = 0;
	} else if (sound_mode == 2) {
		*next_channel = 0;
	}

	channel_state = device + channel * 0x218;
	if (!channel_state[0x38] || !channel_state[0x39] || channel_state[0x248])
		return 0x1c;

	task[0] = channel;
	task[4] = 0;
	*(u8 *)(task + 1) = 1;
	task[5] = 0x80000000;
	task[8] = *channel_buffer_size;
	*(u64 *)(task + 6) = *(u64 *)(device + 0x498);
	return 0;

reset_channel:
	*next_channel = 0;
	return 0x1c;
}

int _MI_AI_IMPL_OnHelp(int (*print)(void *, void *, const char *, ...),
		       void *context)
{
	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c",
		       __func__, 547, "handle.OnPrintOut == NULL");
		BUG();
	}

	print(print, context, "dump [Path] [ON/OFF];         dump pcm data\n");
	return 0;
}

int _MI_AI_DumpPcm(void *context, int channel, const char *buffer, size_t size)
{
	struct file *file = *(struct file **)((char *)context + channel * 4 + 0xc);
	mm_segment_t old_fs;

	if (!file) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c", "_MI_AI_DumpPcm", 0x28c, "NULL == pstWriteFile");
		BUG();
	}
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	vfs_write(file, (const char __user *)buffer, size, &file->f_pos);
	set_fs(old_fs);
	return 0;
}

int _MI_AI_EnqueueAsyncOutputTask(u32 arg1, u32 *task, u8 *device)
{
	const char *const name = "_MI_AI_EnqueueAsyncOutputTask";
	const char *const deinterleave = "_MI_AI_DeinterleaveData";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
	const char *const bit_width_error =
		"\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m";
	u32 bit_width = *(u32 *)(device + 0xc);
	u32 dump_channels = *(u32 *)(device + 0x24);
	/* The stock code reads the channel before checking the task pointer. */
	u32 channel = READ_ONCE(task[0]);
	u8 *frame;
	u8 *channel_state, *device_state, *aec_state, *dump_state;
	u32 device_id, sound_mode, channels, input_stride, sample_bytes;
	u32 frame_bytes, samples, plane_bytes, aec_planes, aec_base, aec_source;
	u32 dump_size;
	u64 pts;
	bool interleaved;

	if (bit_width > 1 &&
	    (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
	     MI_DEVICE_IsDebugFileMatch(file)))
		MI_SYS_LOG_IMPL_PrintLog(bit_width_error, name, 0x3c5, bit_width);

	if (!task)
		return 3;
	frame = (u8 *)task[4];
	if (!frame)
		return 3;
	channel_state = device + channel * 0x218;
	if (!channel_state[0x38] || !channel_state[0x39])
		return 3;
	if (*(u32 *)(device + 0x558) != *(u32 *)(frame + 0x30)) {
		if (MI_DEVICE_GetDebugLevel() >= 2 ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;33m[MI WRN ]: %s[%d]: u32ChnBufferSize:%d, u32BufSize:%d.\n\033[0m",
				name, 0x3d9, *(int *)(device + 0x558),
				*(int *)((u8 *)task[4] + 0x30));
		return 3;
	}
	if (channel_state[0x248]) {
		if (MI_DEVICE_GetDebugLevel() >= 5 ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;32m[MI INFO]:%s[%d]: [%s:%d] Channel is Ext Aec Sound Chn.\n\033[0m",
				name, 0x3e0, name, 0x3e0);
		return 3;
	}
	if (channel_state[0x38] != 1)
		return 1;
	sound_mode = *(u32 *)(device + 0x14);
	if (sound_mode > 1 && (sound_mode != 2 || channel != 0))
		return 1;

	++*(u32 *)(channel_state + 0x208);
	frame = (u8 *)task[4];
	device_id = *(u32 *)(device + 4);
	device_state = ((u8 *)((char *)mi_ai_bss + 0x210)) + device_id * 0x568;
	aec_state = device_state + channel * 0x218;
	if (READ_ONCE(aec_state[0x240]))
		aec_source = *(u32 *)(aec_state + 0x244);
	else
		/* Stock leaves this stack slot unwritten without an override. */
		asm("" : "=m" (aec_source));

	bit_width = *(u32 *)(device + 0xc);
	interleaved = device[0x468] != 0;
	channels = *(u32 *)(device + 0x24);
	if (bit_width == 0) {
		sample_bytes = 2;
	} else if (bit_width == 1) {
		sample_bytes = 4;
	} else {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(deinterleave) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(bit_width_error, deinterleave,
						 0x309, *(u32 *)(device + 0xc));
		/* The stock division still runs for an illegal bit width. */
		sample_bytes = 0;
		OPTIMIZER_HIDE_VAR(sample_bytes);
	}
	frame_bytes = *(u32 *)(frame + 0x30);
	samples = frame_bytes / sample_bytes;

	sound_mode = READ_ONCE(*(u32 *)(device_state + 0x14));
	if (sound_mode < 2) {
		if (device_id == 2) {
			plane_bytes = frame_bytes;
			aec_planes = 0;
		} else {
			samples >>= 1;
			plane_bytes = frame_bytes >> 1;
			aec_planes = 1;
		}
	} else if (sound_mode == 2) {
		u32 total_planes;

		aec_planes = 0;
		if (device_id != 2)
			aec_planes = READ_ONCE(*(u32 *)(device_state + 0x24)) == 1 ? 1 : 2;
		total_planes = READ_ONCE(*(u32 *)(device_state + 0x24)) + aec_planes;
		samples /= total_planes;
		plane_bytes = frame_bytes / total_planes;
	} else {
		plane_bytes = 0;
		aec_planes = 0;
	}

	aec_base = 0;
	input_stride = channels;
	if (device_id != 2) {
		input_stride = channels * 2;
		if (input_stride == 2)
			aec_base = 1;
		else if (input_stride == 4)
			aec_base = 2;
		else if (MI_DEVICE_GetDebugLevel() ||
			 MI_DEVICE_IsDebugFuncMatch(deinterleave) ||
			 MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: MI AI channel count is illegal, count:%d.\n\033[0m",
				deinterleave, 0x342, (int)(input_stride >> 1));
	}

	if (!interleaved) {
		size_t bytes = 0;

		sound_mode = READ_ONCE(*(u32 *)(device_state + 0x14));
		if (sound_mode < 2)
			bytes = plane_bytes;
		else if (sound_mode == 2)
			bytes = *(u32 *)(device_state + 0x24) * plane_bytes;
		memcpy(*(u8 **)(frame + 0x20),
		       *(u8 **)(device + 0x480) + channel * plane_bytes, bytes);
		if (device_id != 2) {
			u32 source_plane = READ_ONCE(aec_state[0x240]) ?
					   aec_source : aec_base;

			memcpy(*(u8 **)(frame + 0x20) + bytes,
			       *(u8 **)(device + 0x480) + source_plane * plane_bytes,
			       aec_planes * plane_bytes);
		}
	} else {
		const u16 *input = *(const u16 **)(device + 0x480);
		u16 *output = *(u16 **)(frame + 0x20);
		u32 i, plane;

		sound_mode = READ_ONCE(*(u32 *)(device_state + 0x14));
		/* The stock deinterleaving uses halfword loads and stores for both widths. */
		if (sound_mode < 2) {
			u16 *aec_output = output + (plane_bytes >> 1);
			u32 pos = 0;

			for (i = 0; i != samples; ++i, pos += input_stride) {
				output[i] = input[channel + pos];
				if (device_id != 2) {
					u32 source = READ_ONCE(aec_state[0x240]) ?
						     aec_source : aec_base + channel % aec_planes;

					aec_output[i] = input[source + pos];
				}
			}
		} else if (sound_mode == 2) {
			u32 plane_words = plane_bytes >> 1;

			for (i = 0; i != samples; ++i, input += input_stride) {
				for (plane = 0;
				     plane < READ_ONCE(*(u32 *)(device_state + 0x24));
				     ++plane)
					output[plane_words * plane + i] = input[plane];
				if (device_id != 2) {
					for (plane = 0; plane != aec_planes; ++plane) {
						u32 source = READ_ONCE(aec_state[0x240]) ?
							     aec_source : aec_base + plane;
						u16 sample = input[source];
						u32 first_aec_plane = READ_ONCE(*(u32 *)(device_state + 0x24));

						output[plane_words * (first_aec_plane + plane) + i] = sample;
					}
				}
			}
		}
	}

	*(u32 *)(frame + 0x34) = frame_bytes;
	sound_mode = READ_ONCE(*(u32 *)(device + 0x14));
	if (sound_mode < 2) {
		dump_size = *(u32 *)((u8 *)task[4] + 0x34);
		if (*(u32 *)(device + 4) != 2)
			dump_size >>= 1;
	} else if (sound_mode == 2) {
		u32 dump_device_id = *(u32 *)(device + 4);

		dump_size = *(u32 *)((u8 *)task[4] + 0x34);
		if (dump_device_id != 2) {
			u32 active_channels = *(u32 *)(device + 0x24);
			u8 *dump_device = ((u8 *)((char *)mi_ai_bss + 0x210)) + dump_device_id * 0x568;
			u32 reference_channels = *(u32 *)(dump_device + 0x24) == 1 ? 1 : 2;

			dump_size = active_channels *
				    (dump_size / (active_channels + reference_channels));
		}
	} else {
		/* An invalid mode on the second read leaves the stock slot unwritten. */
		asm("" : "=m" (dump_size));
	}

	mi_sys_GetCurPts(&pts);
	*(u64 *)task[4] = *(u64 *)(device + 0x498);
	*(u64 *)(channel_state + 0x238) = pts;
	device_id = *(u32 *)(device + 4);
	dump_state = ((u8 *)((char *)mi_ai_bss + 0x1308)) + device_id * 0x14;
	if (dump_state[0x4b0] == 1) {
		sound_mode = *(u32 *)(((u8 *)((char *)mi_ai_bss + 0x210)) + device_id * 0x568 + 0x14);
		if (sound_mode < 2) {
			_MI_AI_DumpPcm(dump_state + 0x4a8, channel,
				       *(const char **)((u8 *)task[4] + 0x20), dump_size);
		} else if (sound_mode == 2) {
			u32 i;

			for (i = 0; i != dump_channels; ++i) {
				u32 bytes = dump_size / dump_channels;
				const char *data = *(const char **)((u8 *)task[4] + 0x20);
				u32 id = *(u32 *)(device + 4);

				_MI_AI_DumpPcm(((u8 *)((char *)mi_ai_bss + 0x1308)) + id * 0x14 + 0x4a8,
					       i, data + bytes * i, bytes);
			}
		}
	}
	return 1;
}

int _MI_AI_Init(void)
{
 const char *func_name = "_MI_AI_Init";
 const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
 int i, ret;
 for (i = 0; i != 4; i++) {
  u8 *dev = ((u8 *)((char *)mi_ai_bss + 0x210)) + i * 0x568;
  memset(dev, 0, 0x568);
  *(int *)(dev + 4) = i;
  __mutex_init((struct mutex *)(dev + 0x534), "&pstData->stLock", &(*(struct lock_class_key *)((char *)mi_ai_bss + 0x1800)));
 }
 ret = MHAL_AUDIO_Init(0);
 if (MI_DEVICE_GetDebugLevel() >= 5 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name)) {
  if (!ret)
   MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: MI_AI init success. \n\033[0m", func_name, 0x730);
  else
   MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: MI_AI init fail. \n\033[0m", func_name, 0x732);
 }
 return ret;
}

int _MI_AI_DeInit(void)
{
 const char *func_name = "_MI_AI_DeInit";
 const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
 int i, ret = 0;

 for (i = 0; i < 4; i++) {
  u8 *dev = ((u8 *)((char *)mi_ai_bss + 0x210)) + i * 0x568;
  if (dev[0x38] == 1)
   _MI_AI_IMPL_DisableChn(i, 0);
  if (dev[0x250] == 1)
   _MI_AI_IMPL_DisableChn(i, 1);
  if (dev[0] == 1) {
   ret = _MI_AI_IMPL_Disable(i);
   if (ret && (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name)))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Dev%d _MI_AI_IMPL_Disable failed\n\033[0m", func_name, 0x7a6, i);
  }
 }
 if (MI_DEVICE_GetDebugLevel() >= 5 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name)) {
  if (!ret)
   MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: MI_AI Deinit success. \n\033[0m", func_name, 0x7ab);
  else
   MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: MI_AI Deinit fail. \n\033[0m", func_name, 0x7ad);
 }
 return ret;
}

u32 MI_AI_IMPL_SetPubAttr(u32 ai_dev_id, u32 *attr)
{
 const char *const name = "MI_AI_IMPL_SetPubAttr";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
 const char *error; u32 line, extra = 0, rate, count, i; bool has_extra = false; u8 *dev;
 if (ai_dev_id > 3) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", name, 0x7c6, ai_dev_id);
  return 0xa0042001;
 }
 if (!attr) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", name, 0x7c7);
  return 0xa0042006;
 }
 dev = ((u8 *)((char *)mi_ai_bss + 0x210)) + ai_dev_id * 0x568;
 if (dev[0]) return 0xa0042009;
 rate = attr[0]; count = attr[7];
 if (rate != 8000 && rate != 16000 && rate != 32000 && rate != 48000) { error = "\033[1;31m[MI ERR ]: %s[%d]: Sample Rate is illegal = %u.\n\033[0m"; line = 0x7ce; extra = rate; has_extra = true; }
 else if (count > 16 || attr[3] >= 3 || attr[1] >= 2 || attr[2] >= 3) { error = "\033[1;31m[MI ERR ]: %s[%d]: Attribute of AI is illegal. \n\033[0m"; line = 0x7d4; }
 else if (!count) { error = "\033[1;31m[MI ERR ]: %s[%d]: Error channel count:%d\n\033[0m"; line = 0x7da; extra = count; has_extra = true; }
 else if (count == 1 && attr[3] == 1) { error = "\033[1;31m[MI ERR ]: %s[%d]: Error channel configure of AI. \n\033[0m"; line = 0x7df; }
 else if (count > 2) { error = "\033[1;31m[MI ERR ]: %s[%d]: The max channel count is %d.\n\033[0m"; line = 0x7e5; extra = 2; has_extra = true; }
 else if (ai_dev_id == 1 && rate == 48000) { error = "\033[1;31m[MI ERR ]: %s[%d]: Dmic does not support 48k sample rate!!!!\n\033[0m"; line = 0x7eb; }
 else if (ai_dev_id == 2 && count != 2) { error = "\033[1;31m[MI ERR ]: %s[%d]: I2S only supports 2 channel!!!\n\033[0m"; line = 0x7f1; }
 else {
  *(u32 *)(dev + 4) = ai_dev_id; dev[1] = 1;
  for (i = 0; i < 11; i++) ((u32 *)(dev + 8))[i] = attr[i];
  return 0;
 }
 if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file)) {
  if (has_extra) MI_SYS_LOG_IMPL_PrintLog(error, name, line, extra);
  else MI_SYS_LOG_IMPL_PrintLog(error, name, line);
 }
 return 0xa0042003;
}

u32 MI_AI_IMPL_GetPubAttr(u32 ai_dev_id, u32 *attr)
{
 const char *const func_name = "MI_AI_IMPL_GetPubAttr";
 const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
 u8 *dev;
 u32 *source;
 int i;
 if (ai_dev_id > 3) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", func_name, 0x80b, ai_dev_id);
  return 0xa0042001;
 }
 if (!attr) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func_name, 0x80c);
  return 0xa0042006;
 }
 dev = ((u8 *)((char *)mi_ai_bss + 0x210)) + ai_dev_id * 0x568;
 if (dev[1] != 1)
  return 0xa0042007;
 source = (u32 *)(dev + 8);
 for (i = 0; i < 11; i++)
  attr[i] = source[i];
 return 0;
}

u32 MI_AI_IMPL_Enable(u32 ai_dev_id)
{
	const char *const func = "MI_AI_IMPL_Enable";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
	const char *const invalid_width =
		"\033[1;31m[MI ERR ]: %s[%d]: BitWidth is illegal = %u.\n\033[0m";
	u8 *dev = ((u8 *)((char *)mi_ai_bss + 0x210)) + ai_dev_id * 0x568;
	u32 pcm[10], i2s[7];
	u32 samples_per_frame, bit_width, sample_bytes, buffer_size;
	u32 sound_mode, result, i;
	u16 channels;
	u64 *period = (u64 *)(dev + 0x560);
	void *temp_buffer;

	/* The stock code snapshots these fields before validating the ID. */
	samples_per_frame = READ_ONCE(*(u32 *)(dev + 0x1c));
	bit_width = READ_ONCE(*(u32 *)(dev + 0x0c));
	if (ai_dev_id > 3) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m",
				func, 0x82e, ai_dev_id);
		return 0xa0042001;
	}
	if (dev[1] != 1)
		return 0xa0042007;
	if (dev[0] == 1)
		return 0;
	if (_MI_AI_CreateDevice(ai_dev_id)) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: Create Dev:%d failed\n\033[0m",
				func, 0x83b, ai_dev_id);
		return 0xa0042012;
	}

	dev[0] = 1;
	memset(pcm, 0, sizeof(pcm));
	pcm[0] = *(u32 *)(dev + 8);
	pcm[1] = *(u32 *)(dev + 0x0c);
	dev[0x468] = 1;
	channels = *(u32 *)(dev + 0x24);
	*(u16 *)&pcm[2] = channels;
	((u8 *)pcm)[0x0a] = 1;
	if (pcm[1] == 0) {
		sample_bytes = 2;
	} else if (pcm[1] == 1) {
		sample_bytes = 4;
	} else {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(invalid_width, func, 0x851, pcm[1]);
		sample_bytes = 0;
	}
	pcm[7] = channels * *(u32 *)(dev + 0x1c) * sample_bytes;
	pcm[4] = *(u32 *)(dev + 0x470);
	pcm[5] = *(u32 *)(dev + 0x474);
	pcm[6] = *(u32 *)(dev + 0x47c);
	pcm[3] = *(u32 *)(dev + 0x478);
	MHAL_AUDIO_ConfigPcmIn((u16)ai_dev_id, pcm);

	memset(i2s, 0, sizeof(i2s));
	i2s[0] = *(u32 *)(dev + 0x10);
	i2s[1] = *(u32 *)(dev + 0x0c);
	i2s[2] = *(u32 *)(dev + 0x28);
	i2s[3] = *(u32 *)(dev + 8);
	i2s[5] = 1;
	*(u16 *)&i2s[6] = *(u32 *)(dev + 0x24);
	MHAL_AUDIO_ConfigI2sIn((u16)ai_dev_id, i2s);
	result = MHAL_AUDIO_OpenPcmIn((u16)ai_dev_id);

	*(u32 *)(dev + 0x490) = 0;
	dev[0x494] = 0;
	if (bit_width == 0) {
		sample_bytes = 2;
	} else if (bit_width == 1) {
		sample_bytes = 4;
	} else {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(invalid_width, func, 0x86e, bit_width);
		sample_bytes = 0;
	}
	buffer_size = *(u32 *)(dev + 0x24) * samples_per_frame * 2 * sample_bytes;
	*(u32 *)(dev + 0x484) = buffer_size;
	temp_buffer = kmalloc(buffer_size, GFP_KERNEL);
	*(void **)(dev + 0x480) = temp_buffer;
	if (!temp_buffer) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(
				"\033[1;31m[MI ERR ]: %s[%d]: kmalloc tmp buffer failed.\n\033[0m",
				func, 0x876);
		if (!*(void **)(dev + 0x480)) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func,
			       0x877, "!_gastAiDevInfo[AiDevId].pu8TempBufAddr");
			BUG();
		}
	}

	sound_mode = *(u32 *)(dev + 0x14);
	if (sound_mode <= 2) {
		u64 frame_ns = (u64)*(u32 *)(dev + 0x1c) * 1000000000;

		frame_ns /= (u64)*(u32 *)(dev + 8);
		if (sound_mode < 2)
			frame_ns /= (u64)*(u32 *)(dev + 0x24);
		*period = frame_ns >> 1;
	}
	if (!*period)
		*period = 10000000;
	mi_sys_GetCurPts((u64 *)(dev + 0x520));
	*(u64 *)(dev + 0x528) = 0;
	for (i = 0; i < 3; i++) {
		u8 *slot = dev + 0x4a8 + i * 0x28;
		struct timer_list *timer = (struct timer_list *)slot;
		unsigned long expires;

		*(u32 *)(slot + 0x20) = i;
		*(u64 *)(slot + 0x18) = 0;
		init_timer(timer);
		expires = jiffies + 1;
		timer->function = mi_ai_timer_func;
		timer->data = (unsigned long)timer;
		timer->expires = expires;
		add_timer(timer);
	}
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(
			"\033[1;32m[MI INFO]:%s[%d]: MI_AI IMPL Enable success. \n\033[0m",
			func, 0x8a8);
	return result;
}

int MI_AI_IMPL_Disable(u32 ai_dev_id)
{
	/* Vendor bug, fixed: the number was not checked, here and below. */
	if (ai_dev_id > 3)
		return 0xa0042001;
	if (((u8 *)((char *)mi_ai_bss + 0x210))[ai_dev_id * 0x568] == 1)
		return _MI_AI_IMPL_Disable(ai_dev_id);

	return 0;
}

u32 MI_AI_IMPL_EnableChn(u32 ai_dev_id, u32 ai_chn)
{
 const char *const func_name = "MI_AI_IMPL_EnableChn";
 const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
 u8 *dev, *channel;
 if (ai_dev_id > 3) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", func_name, 0x8d1, ai_dev_id);
  return 0xa0042001;
 }
 if (ai_chn > 1) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aichn is invalid! Aichn = %u.\n\033[0m", func_name, 0x8d2, ai_chn);
  return 0xa0042002;
 }
 dev = ((u8 *)((char *)mi_ai_bss + 0x210)) + ai_dev_id * 0x568;
 if (dev[0] != 1)
  return 0xa0042017;
 channel = dev + ai_chn * 0x218;
 channel[0x38] = 1;
 channel[0x39] = 1;
 *(u32 *)(channel + 0x3c) = ai_chn;
 *(u32 *)(channel + 0x40) = 0;
 *(u32 *)(channel + 0x208) = 0;
 mi_sys_EnableChannel(*(void **)(dev + 0x48c), ai_chn);
 mi_sys_EnableOutputPort(*(u8 **)(dev + 0x48c), ai_chn, 0, 0);
 if (MI_DEVICE_GetDebugLevel() >= 5 || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: MI_AI Enable chn success. \n\033[0m", func_name, 0x8e2);
 return 0;
}

u32 MI_AI_IMPL_DisableChn(u32 ai_dev_id, u32 ai_chn)
{
	if (ai_dev_id > 3)
		return 0xa0042001;
	if (ai_chn > 1)
		return 0xa0042002;
	if (((u8 *)((char *)mi_ai_bss + 0x210))[ai_dev_id * 0x568 + ai_chn * 0x218 + 0x38] == 1)
		return _MI_AI_IMPL_DisableChn(ai_dev_id, ai_chn);
	return 0;
}

int MI_AI_IMPL_SetChnParam(u32 dev, u32 chn, u32 *param)
{
 const char *const name = "MI_AI_IMPL_SetChnParam";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
 u8 *p = (u8 *)param, *state;
 int ret = 0;
 if (dev > 3) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", name, 0x976, dev);
  return (int)0xa0042001;
 }
 if (chn > 1) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aichn is invalid! Aichn = %u.\n\033[0m", name, 0x977, chn);
  return (int)0xa0042002;
 }
 if (!p) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", name, 0x978);
  return (int)0xa0042006;
 }
 if (!p[0]) return 0;
 if (p[0] == 1) {
  if (dev == 0 || dev == 3) ret = MHAL_AUDIO_SetAdcGain(dev, *(s16 *)(p + 2), (s8)chn);
  else if (dev == 1) ret = MHAL_AUDIO_SetDmicGain(1, *(s16 *)(p + 2), (s8)chn);
  if (ret) {
   if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Failure to set front gain!!!\n\033[0m", name, 0x98e);
   return (int)0xa0042012;
  }
  if (MHAL_AUDIO_SetGainIn((u16)dev, *(s16 *)(p + 4), (s8)chn)) {
   if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Failure to set rear gain!!!\n\033[0m", name, 0x996);
   return (int)0xa0042012;
  }
 }
 state = ((u8 *)((char *)mi_ai_bss + 0x250)) + dev * 0x568 + chn * 0x218;
 state[4] = p[0]; *(u16 *)(state + 6) = *(u16 *)(p + 2); *(u16 *)(state + 8) = *(u16 *)(p + 4);
 return 0;
}

u32 MI_AI_IMPL_GetChnParam(u32 ai_dev_id, u32 ai_chn, u32 *param)
{
	const char *func_name = "MI_AI_IMPL_GetChnParam";
	const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
	u32 *source;

	if (ai_dev_id > 3) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", func_name, 0x9b6, ai_dev_id);
		return 0xa0042001;
	}
	if (ai_chn > 1) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aichn is invalid! Aichn = %u.\n\033[0m", func_name, 0x9b7, ai_chn);
		return 0xa0042002;
	}
	if (!param) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func_name, 0x9b8);
		return 0xa0042006;
	}
	source = (u32 *)(((u8 *)((char *)mi_ai_bss + 0x254)) + ai_dev_id * 0x568 + ai_chn * 0x218);
	param[0] = source[0];
	param[1] = source[1];
	param[2] = source[2];
	return 0;
}

u32 MI_AI_IMPL_EnableReSmp(u32 ai_dev_id, u32 ai_chn, int sample_rate)
{
	const char *func_name = "MI_AI_IMPL_EnableReSmp";
	const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
	u8 *dev, *channel;

	if (ai_dev_id > 3) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", func_name, 0x9cf, ai_dev_id);
		return 0xa0042001;
	}
	if (ai_chn > 1) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aichn is invalid! Aichn = %u.\n\033[0m", func_name, 0x9d0, ai_chn);
		return 0xa0042002;
	}
	if (sample_rate != 8000 && sample_rate != 16000 && sample_rate != 32000 && sample_rate != 48000) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Sample Rate is illegal = %u.\n\033[0m", func_name, 0x9d1, sample_rate);
		return 0xa0042003;
	}
	dev = ((u8 *)((char *)mi_ai_bss + 0x210)) + ai_dev_id * 0x568;
	channel = dev + ai_chn * 0x218;
	if (dev[0] != 1 || channel[0x38] != 1)
		return 0xa0042017;
	channel[0x50] = 1;
	*(int *)(channel + 0x54) = sample_rate;
	return 0;
}

u32 MI_AI_IMPL_DisableReSmp(u32 device, u32 channel)
{
	const char *func_name = "MI_AI_IMPL_DisableReSmp";
	const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";

	if (device > 3) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", func_name, 0x9ee, device);
		return 0xa0042001;
	}
	if (channel > 1) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aichn is invalid! Aichn = %u.\n\033[0m", func_name, 0x9ef, channel);
		return 0xa0042002;
	}
	((u8 *)((char *)mi_ai_bss + 0x210))[device * 0x568 + channel * 0x218 + 0x50] = 0;
	return 0;
}

u32 MI_AI_IMPL_SetVqeAttr(u32 ai_dev_id, u32 ai_chn, u32 arg3, u32 arg4, void *attr)
{
 const char *func_name = "MI_AI_IMPL_SetVqeAttr";
 const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
 u8 *channel;
 if (ai_dev_id > 3) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", func_name, 0xa0b, ai_dev_id);
  return 0xa0042001;
 }
 if (ai_chn > 1) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aichn is invalid! Aichn = %u.\n\033[0m", func_name, 0xa0c, ai_chn);
  return 0xa0042002;
 }
 if (!attr) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func_name, 0xa0d);
  return 0xa0042006;
 }
 channel = ((u8 *)((char *)mi_ai_bss + 0x210)) + ai_dev_id * 0x568 + ai_chn * 0x218;
 if (channel[0x5c]) return 0xa0042009;
 if (channel[0x38] != 1) return 0xa0042017;
 if (ai_dev_id == 2 && ((u8 *)attr)[1] == 1) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: I2S In does not support AEC!!!\n\033[0m", func_name, 0xa20);
  return 0xa0042003;
 }
 channel[0x5d] = 1;
 memcpy(channel + 0x60, attr, 0x1a8);
 return 0;
}

u32 MI_AI_IMPL_EnableVqe(u32 ai_dev_id, u32 ai_chn)
{
 const char *func_name = "MI_AI_IMPL_EnableVqe";
 const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
 u8 *channel;
 if (ai_dev_id > 3) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", func_name, 0xa37, ai_dev_id);
  return 0xa0042001;
 }
 if (ai_chn > 1) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aichn is invalid! Aichn = %u.\n\033[0m", func_name, 0xa38, ai_chn);
  return 0xa0042002;
 }
 channel = ((u8 *)((char *)mi_ai_bss + 0x210)) + ai_dev_id * 0x568 + ai_chn * 0x218;
 if (channel[0x5d] != 1)
  return 0xa0042009;
 if (channel[0x38] != 1)
  return 0xa0042017;
 if (channel[0x5c] != 1)
  channel[0x5c] = 1;
 return 0;
}

u32 MI_AI_IMPL_DisableVqe(u32 ai_dev_id, u32 ai_chn)
{
 const char *func_name = "MI_AI_IMPL_DisableVqe";
 const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
 u8 *channel;
 if (ai_dev_id > 3) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", func_name, 0xa57, ai_dev_id);
  return 0xa0042001;
 }
 if (ai_chn > 1) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aichn is invalid! Aichn = %u.\n\033[0m", func_name, 0xa58, ai_chn);
  return 0xa0042002;
 }
 channel = ((u8 *)((char *)mi_ai_bss + 0x268)) + ai_dev_id * 0x568 + ai_chn * 0x218;
 channel[4] = 0;
 return 0;
}

u32 MI_AI_IMPL_ClrPubAttr(u32 ai_dev_id)
{
	const char *func_name = "MI_AI_IMPL_ClrPubAttr";
	const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
	u8 *device;

	if (ai_dev_id > 3) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", func_name, 0xa6e, ai_dev_id);
		return 0xa0042001;
	}
	device = ((u8 *)((char *)mi_ai_bss + 0x210)) + ai_dev_id * 0x568;
	if (!device[0]) {
		device[1] = 0;
		memset(device + 8, 0, 0x2c);
		return 0;
	}
	return 0xa0042012;
}

u32 MI_AI_IMPL_SetAencAttr(u32 ai_dev_id, u32 ai_chn, u32 *attr)
{
 const char *func_name = "MI_AI_IMPL_SetAencAttr";
 const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
 u8 *channel;
 u32 *dst;
 unsigned int i;
 if (ai_dev_id > 3) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", func_name, 0xa7f, ai_dev_id);
  return 0xa0042001;
 }
 if (ai_chn > 1) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aichn is invalid! Aichn = %u.\n\033[0m", func_name, 0xa80, ai_chn);
  return 0xa0042002;
 }
 if (!attr) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func_name, 0xa81);
  return 0xa0042006;
 }
 channel = ((u8 *)((char *)mi_ai_bss + 0x210)) + ai_dev_id * 0x568 + ai_chn * 0x218;
 if (channel[0x20d]) return 0xa0042009;
 if (channel[0x38] != 1) return 0xa0042017;
 channel[0x20c] = 1;
 dst = (u32 *)(channel + 0x210);
 for (i = 0; i < 4; i += 2) {
  u32 a = attr[i], b = attr[i + 1];
  dst[i] = a; dst[i + 1] = b;
 }
 return 0;
}

u32 MI_AI_IMPL_EnableAenc(u32 ai_dev_id, u32 ai_chn)
{
	const char *func_name = "MI_AI_IMPL_EnableAenc";
	const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
	u8 *channel;

	if (ai_dev_id > 3) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", func_name, 0xa97, ai_dev_id);
		return 0xa0042001;
	}
	if (ai_chn > 1) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aichn is invalid! Aichn = %u.\n\033[0m", func_name, 0xa98, ai_chn);
		return 0xa0042002;
	}
	channel = ((u8 *)((char *)mi_ai_bss + 0x210)) + ai_chn * 0x218 + ai_dev_id * 0x568;
	if (channel[0x20c] != 1)
		return 0xa0042009;
	if (channel[0x38] != 1)
		return 0xa0042017;
	if (channel[0x20d] != 1)
		channel[0x20d] = 1;
	return 0;
}

u32 MI_AI_IMPL_DisableAenc(u32 ai_dev_id, u32 ai_chn)
{
 const char *func_name = "MI_AI_IMPL_DisableAenc";
 const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
 u8 *channel;
 if (ai_dev_id > 3) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", func_name, 0xaad, ai_dev_id);
  return 0xa0042001;
 }
 if (ai_chn > 1) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aichn is invalid! Aichn = %u.\n\033[0m", func_name, 0xaae, ai_chn);
  return 0xa0042002;
 }
 channel = ((u8 *)((char *)mi_ai_bss + 0x418)) + ai_dev_id * 0x568 + ai_chn * 0x218;
 channel[5] = 0;
 return 0;
}

u32 MI_AI_IMPL_SetVqeVolume(u32 device, s8 channel, s16 gain)
{
	if (device == 0 || device == 3)
		return MHAL_AUDIO_SetAdcGain(device, gain, channel);
	if (device == 1)
		return MHAL_AUDIO_SetDmicGain(device, gain, channel);
	return 0;
}

u32 MI_AI_IMPL_SetAedAttr(u32 ai_dev_id, u32 ai_chn, u32 *attr)
{
 const char *func_name = "MI_AI_IMPL_SetAedAttr";
 const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
 u8 *channel;
 u32 *dst;
 unsigned int i;
 if (ai_dev_id > 3) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", func_name, 0xad9, ai_dev_id);
  return 0xa0042001;
 }
 if (ai_chn > 1) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aichn is invalid! Aichn = %u.\n\033[0m", func_name, 0xada, ai_chn);
  return 0xa0042002;
 }
 if (!attr) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) || MI_DEVICE_IsDebugFileMatch(file_name))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m", func_name, 0xadb);
  return 0xa0042006;
 }
 channel = ((u8 *)((char *)mi_ai_bss + 0x210)) + ai_dev_id * 0x568 + ai_chn * 0x218;
 if (channel[0x221]) return 0xa0042009;
 if (channel[0x38] != 1) return 0xa0042017;
 channel[0x220] = 1;
 dst = (u32 *)(channel + 0x224);
 for (i = 0; i < 4; i += 2) {
  u32 a = attr[i], b = attr[i + 1];
  dst[i] = a; dst[i + 1] = b;
 }
 dst[4] = attr[4];
 return 0;
}

u32 MI_AI_IMPL_EnableAed(u32 ai_dev_id, u32 ai_chn, u32 arg3, u32 arg4)
{
	const char *func_name = "MI_AI_IMPL_EnableAed";
	const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";
	u8 *channel;

	if (ai_dev_id > 3) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m", func_name, 0xafe, ai_dev_id);
		return 0xa0042001;
	}
	if (ai_chn > 1) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aichn is invalid! Aichn = %u.\n\033[0m", func_name, 0xaff, ai_chn);
		return 0xa0042002;
	}
	channel = ((u8 *)((char *)mi_ai_bss + 0x210)) + ai_chn * 0x218 + ai_dev_id * 0x568;
	if (channel[0x220] != 1)
		return 0xa0042009;
	if (channel[0x38] != 1)
		return 0xa0042017;
	if (channel[0x221] != 1)
		channel[0x221] = 1;
	return 0;
}

u32 MI_AI_IMPL_DisableAed(u32 ai_dev_id, u32 ai_chn, u32 arg3, u32 arg4)
{
	int debug;
	u8 *enabled = (u8 *)&(*(u32 *)((char *)mi_ai_bss + 0x430)) + ai_chn * 0x218 + ai_dev_id * 0x568 + 1;
	const char *func_name = "MI_AI_IMPL_DisableAed";
	const char *file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/ai/../../../impl/ai/mi_ai_impl.c";

	if (ai_dev_id > 3) {
		debug = MI_DEVICE_GetDebugLevel();
		if (debug || MI_DEVICE_IsDebugFuncMatch(func_name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: AiDevId is invalid! AiDevId = %u.\n\033[0m",
					 func_name, 0xb22, ai_dev_id, arg4);
		return 0xa0042001;
	}
	if (ai_chn < 2) {
		if (!*enabled)
			return 0;
		*enabled = 0;
		return 0;
	}
	debug = MI_DEVICE_GetDebugLevel();
	if (debug || MI_DEVICE_IsDebugFuncMatch(func_name) ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Aichn is invalid! Aichn = %u.\n\033[0m",
				 func_name, 0xb23, ai_chn);
	return 0xa0042002;
}

int MI_AI_IMPL_SetExtAecChn(int ai_dev_id, int channel, int ext_channel)
{
	u8 *device = ((u8 *)((char *)mi_ai_bss + 0x210)) + (u32)ai_dev_id * 0x568;
	u8 *input = device + (u32)channel * 0x218;
	u8 *external = device + (u32)ext_channel * 0x218;

	if ((u32)ai_dev_id > 3)
		return 0xa0042001;
	if ((u32)channel > 1 || (u32)ext_channel > 1)
		return 0xa0042002;
	*(int *)(input + 0x244) = ext_channel;
	input[0x240] = 1;
	external[0x248] = 1;
	return 0;
}

u32 MI_AI_IMPL_MuteChn(int arg1, int arg2, u8 mute)
{
    if ((u32)arg1 > 3)
        return 0xa0042001;
    if ((u32)arg2 > 1)
        return 0xa0042002;
    *(u8 *)((unsigned long)&(*(u8 *)((char *)mi_ai_bss + 0x458)) + arg2 * 0x218 + arg1 * 0x568 + 1) = mute;
    return 0;
}

int init_module(void)
{
	char *data = (char *)&(*(u32 *)((char *)&mi_ai_data + 0x2460));
	struct list_head *node = (struct list_head *)(data + 0x8c);
	struct proc_dir_entry **dir = (struct proc_dir_entry **)(data + 0x94);

	INIT_LIST_HEAD(node);
	*dir = proc_mkdir("mi_ai", (struct proc_dir_entry *)MI_DEVICE_GetProcModuleDir());
	(*(struct proc_dir_entry * *)((char *)mi_ai_bss + 0x200)) = proc_create_data("debug_level", 0640, *dir, &mi_device_number_ops, data + 0x88);
	(*(struct proc_dir_entry * *)((char *)mi_ai_bss + 0x204)) = proc_create_data("debug_file", 0640, *dir, &mi_device_debug_file_ops, &(*(u32 *)((char *)mi_ai_bss + 0x0)));
	(*(struct proc_dir_entry * *)((char *)mi_ai_bss + 0x208)) = proc_create_data("debug_func", 0640, *dir, &mi_device_debug_func_ops, &(*(u32 *)((char *)mi_ai_bss + 0x100)));
	(*(struct proc_dir_entry * *)((char *)mi_ai_bss + 0x20c)) = proc_create_data("module_version_file", 0640, *dir, &mi_device_version_ops,
		"Sigmastar Module version: project_commit.e95b2e40 sdk_commit.7b7bb9706 build_time.20200730093940");
	MI_COMMON_Print("module [%s] init\n", "ai");
	return MI_DEVICE_Register((struct mi_device *)node);
}

void cleanup_module(void)
{
	u8 *bss = (u8 *)&(*(u32 *)((char *)mi_ai_bss + 0x0));
	u8 *data = (u8 *)&(*(u32 *)((char *)&mi_ai_data + 0x2460));

	proc_remove(*(struct proc_dir_entry **)(bss + 0x200));
	proc_remove(*(struct proc_dir_entry **)(bss + 0x204));
	proc_remove(*(struct proc_dir_entry **)(bss + 0x208));
	proc_remove(*(struct proc_dir_entry **)(bss + 0x20c));
	proc_remove(*(struct proc_dir_entry **)(data + 0x94));
	MI_DEVICE_Unregister((void *)(data + 0x8c));
}

module_param_string(debug_func, (char *)mi_ai_bss + 0x100, 256, 0644);
module_param_string(debug_file, (char *)mi_ai_bss + 0x0, 256, 0644);
module_param_named(debug_level, mi_ai_data.debug_level, uint, 0644);

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Sigmastar");
